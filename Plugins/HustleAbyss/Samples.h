#pragma once
#include "Params.h"
#include <juce_audio_formats/juce_audio_formats.h>

// =====================================================================================
//  HUSTLE ABYSS — motor de samples
//  Los 20 instrumentos "grabados" se generan para este proyecto (sintesis aditiva, FM, modelado de
//  cuerda y formantes), en varias zonas de nota y dos capas de velocity, con puntos de loop
//  y crossfade. Se generan en un hilo aparte la primera vez que un preset los usa (nunca en el hilo
//  de audio) y quedan en memoria. Tambien se puede cargar un WAV propio por capa.
// =====================================================================================
namespace ab
{
    struct Zone
    {
        int root = 60, velLayer = 0;
        std::vector<float> data;
        int loopStart = -1, loopEnd = -1;   // -1 = sin loop propio
        double rate = 32000.0;
    };
    struct Instrument
    {
        juce::String name;
        std::vector<Zone> zones;
        bool sustained = false;
        const Zone* pick (int note, float vel) const
        {
            const Zone* best = nullptr; int bd = 1000;
            const int vl = vel > 0.62f ? 1 : 0;
            for (auto& z : zones)
            {
                const int d = std::abs (z.root - note) * 2 + (z.velLayer == vl ? 0 : 1);
                if (d < bd) { bd = d; best = &z; }
            }
            return best;
        }
    };

    namespace gen
    {
        constexpr double SR = 32000.0;
        inline float frand (juce::Random& r) { return r.nextFloat() * 2.0f - 1.0f; }

        // loop con crossfade (el final del loop se funde con lo anterior al inicio)
        inline void makeLoop (Zone& z, double startSec, double endSec, double xfSec = 0.12)
        {
            const int ls = (int) (startSec * SR), le = juce::jmin ((int) z.data.size() - 1, (int) (endSec * SR));
            const int xf = juce::jmin ((int) (xfSec * SR), ls);
            for (int i = 0; i < xf; ++i)
            {
                const float a = (float) i / (float) xf;
                const float w1 = std::sqrt (1.0f - a), w2 = std::sqrt (a);
                z.data[(size_t) (le - xf + i)] = z.data[(size_t) (le - xf + i)] * w1 + z.data[(size_t) (ls - xf + i)] * w2;
            }
            z.loopStart = ls; z.loopEnd = le;
            z.data.resize ((size_t) le + 1);
        }

        inline void normalise (std::vector<float>& d, float target)
        {
            float m = 0; for (float x : d) m = juce::jmax (m, std::abs (x));
            if (m > 0) { const float g = target / m; for (auto& x : d) x *= g; }
        }

        struct BP   // resonador / pasabanda simple
        {
            float b0 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
            void set (double f, double q) { const double w = juce::MathConstants<double>::twoPi * juce::jlimit (20.0, SR * 0.45, f) / SR, al = std::sin (w) / (2 * q), a0 = 1 + al;
                                            b0 = (float) (al / a0); b2 = -b0; a1 = (float) (-2 * std::cos (w) / a0); a2 = (float) ((1 - al) / a0); }
            float p (float x) { const float y = b0 * x + z1; z1 = -a1 * y + z2; z2 = b2 * x - a2 * y; return y; }
        };
        struct LP1 { float a = 0.5f, y = 0; void set (double f) { a = (float) (1.0 - std::exp (-juce::MathConstants<double>::twoPi * f / SR)); } float p (float x) { y += a * (x - y); return y; } };

        // suma de parciales con decaimiento propio (cada parcial: razon, amplitud, decaimiento por segundo)
        inline void partials (std::vector<float>& out, double f, const std::vector<std::array<double, 3>>& p, double attackSec, juce::Random& r, double detuneCents = 0)
        {
            for (auto& pr : p)
            {
                const double fr = f * pr[0] * std::pow (2.0, (r.nextFloat() - 0.5) * detuneCents / 1200.0);
                if (fr > SR * 0.45) continue;
                const double w = juce::MathConstants<double>::twoPi * fr / SR;
                double c = std::cos (w), s = std::sin (w), x = std::cos (r.nextFloat() * 6.28), y = std::sin (r.nextFloat() * 6.28);
                const double dk = std::exp (-pr[2] / SR);
                double amp = pr[1];
                const int atk = (int) (attackSec * SR);
                for (size_t i = 0; i < out.size(); ++i)
                {
                    const double nx = x * c - y * s; y = x * s + y * c; x = nx;
                    const double a = (int) i < atk ? (double) i / atk : 1.0;
                    out[i] += (float) (y * amp * a);
                    amp *= dk;
                    if (amp < 1e-6) break;
                }
            }
        }

        inline std::vector<float> renderTone (int inst, int note, float vel, juce::Random& r, double& loopA, double& loopB)
        {
            const double f = 440.0 * std::pow (2.0, (note - 69) / 12.0);
            const bool sus = (inst >= 8 && inst <= 14) || inst == 16 || inst == 19;
            const double dur = sus ? 2.4 : (inst == 17 ? 2.2 : 2.6);
            std::vector<float> o ((size_t) (dur * SR), 0.0f);
            loopA = loopB = -1;
            const double tp = juce::MathConstants<double>::twoPi;
            const double hiDamp = juce::jmax (0.2, 1.0 - (note - 40) / 80.0);   // las notas agudas decaen mas rapido
            switch (inst)
            {
                case 0:   // Rhodes: FM de pua + "bark"
                {
                    double ph = 0, pm = 0, pt = 0;
                    for (size_t i = 0; i < o.size(); ++i)
                    {
                        const double t = i / SR;
                        const double idx = (0.35 + 2.4 * vel) * std::exp (-t * 3.2) + 0.25;
                        pm += f / SR; ph += f / SR; pt += f * 7.02 / SR;
                        const double tine = 0.28 * vel * std::exp (-t * 28.0) * std::sin (tp * pt);
                        const double env = std::exp (-t * (0.55 / hiDamp)) * juce::jmin (1.0, t / 0.002);
                        o[i] = (float) ((std::sin (tp * ph + idx * std::sin (tp * pm)) + tine) * env);
                    }
                    break;
                }
                case 1:   // Dark EP (lengüeta, impar y saturado)
                {
                    double ph = 0, pm = 0;
                    for (size_t i = 0; i < o.size(); ++i)
                    {
                        const double t = i / SR;
                        pm += f * 3.0 / SR; ph += f / SR;
                        const double idx = (0.4 + 1.3 * vel) * std::exp (-t * 2.0);
                        const double x = std::sin (tp * ph + idx * std::sin (tp * pm));
                        const double env = std::exp (-t * (0.9 / hiDamp)) * juce::jmin (1.0, t / 0.003);
                        o[i] = (float) (std::tanh (x * (1.2 + 2.0 * vel)) * env * 0.8);
                    }
                    break;
                }
                case 2: case 3:   // Felt / Grand piano (parciales inarmonicos, dos cuerdas)
                {
                    const bool felt = inst == 2;
                    const double B = 0.00035 + (note - 21) * 0.000004;
                    std::vector<std::array<double, 3>> p;
                    for (int k = 1; k <= (felt ? 14 : 24); ++k)
                    {
                        const double ratio = k * std::sqrt (1.0 + B * k * k);
                        double a = std::pow ((double) k, felt ? -1.7 : -1.05) * (felt ? std::exp (-(k - 1) * (0.35 - 0.15 * vel)) : (0.6 + 0.4 * vel) * std::exp (-(k - 1) * (0.12 - 0.08 * vel)));
                        p.push_back ({ ratio, a, (0.45 + 0.22 * k) / hiDamp * (felt ? 1.6 : 1.0) });
                    }
                    partials (o, f, p, felt ? 0.006 : 0.0015, r, 0.0);
                    if (! felt) partials (o, f * std::pow (2.0, 1.1 / 1200.0), p, 0.0015, r, 0.0);   // segunda cuerda (batido)
                    // golpe del martillo
                    LP1 lp; lp.set (felt ? 600 : 2500);
                    for (size_t i = 0; i < (size_t) (0.04 * SR); ++i) o[i] += lp.p (frand (r)) * (float) (0.25 * vel * (1.0 - i / (0.04 * SR)));
                    break;
                }
                case 4: partials (o, f, { { 1, 1, 1.4 / hiDamp }, { 5.4, 0.35, 4.0 }, { 11.2, 0.12, 9.0 }, { 2.0, 0.08, 2.5 } }, 0.0008, r, 2.0); break;     // Music box
                case 5: partials (o, f, { { 1, 1, 1.6 / hiDamp }, { 2.0, 0.45, 2.5 }, { 3.98, 0.3, 4.5 }, { 6.2, 0.18, 7.0 }, { 9.1, 0.08, 10.0 } }, 0.001, r, 4.0); break;   // Celesta
                case 6: partials (o, f, { { 0.56, 0.5, 0.6 }, { 0.92, 0.7, 0.9 }, { 1.19, 0.9, 1.0 }, { 1.71, 0.55, 1.6 }, { 2.0, 0.8, 1.3 }, { 2.74, 0.4, 2.2 }, { 3.0, 0.35, 2.4 }, { 3.76, 0.25, 3.0 }, { 4.07, 0.2, 3.5 } }, 0.0015, r, 3.0); break;   // campana
                case 7:   // marimba de madera
                {
                    partials (o, f, { { 1, 1, 3.2 / hiDamp }, { 3.93, 0.35 * vel + 0.1, 12 }, { 9.2, 0.15 * vel, 25 } }, 0.0012, r, 0.0);
                    LP1 lp; lp.set (3000);
                    for (size_t i = 0; i < (size_t) (0.012 * SR); ++i) o[i] += lp.p (frand (r)) * 0.3f * vel;
                    break;
                }
                case 8:   // organo de catedral (registros) — sostenido
                {
                    const double reg[][2] = { { 0.5, 0.55 }, { 1, 1.0 }, { 1.5, 0.35 }, { 2, 0.7 }, { 3, 0.45 }, { 4, 0.35 }, { 6, 0.22 }, { 8, 0.18 } };
                    for (int c = 0; c < 2; ++c)
                        for (auto& rg : reg)
                        {
                            const double fr = f * rg[0] * std::pow (2.0, (c ? 3.5 : -3.5) / 1200.0); if (fr > SR * 0.45) continue;
                            double ph = r.nextFloat();
                            for (size_t i = 0; i < o.size(); ++i) { ph += fr / SR; o[i] += (float) (std::sin (tp * ph) * rg[1] * juce::jmin (1.0, i / (0.06 * SR))); }
                        }
                    loopA = 0.6; loopB = 2.3; break;
                }
                case 9: case 12:   // cuerdas / drone: sierras desafinadas con vibrato y filtro oscuro
                {
                    const int nv = 7;
                    for (int v = 0; v < nv; ++v)
                    {
                        const double det = (v - (nv - 1) * 0.5) / ((nv - 1) * 0.5) * (inst == 9 ? 11.0 : 18.0);
                        const double mult = (inst == 12 && v >= 5) ? 1.5 : (inst == 12 && v == 4 ? 0.5 : 1.0);
                        double ph = r.nextFloat(), vph = r.nextFloat(); const double vr = 4.6 + r.nextFloat() * 1.2;
                        for (size_t i = 0; i < o.size(); ++i)
                        {
                            vph += (inst == 9 ? vr : 0.18 + v * 0.05) / SR;
                            const double fr = f * mult * std::pow (2.0, (det + (inst == 9 ? 6.0 : 3.0) * std::sin (tp * vph)) / 1200.0);
                            ph += fr / SR; ph -= std::floor (ph);
                            o[i] += (float) ((2 * ph - 1) * 0.25);
                        }
                    }
                    LP1 a, b; a.set (inst == 9 ? juce::jmin (9000.0, f * 7) : juce::jmin (3000.0, f * 3)); b.set (inst == 9 ? juce::jmin (12000.0, f * 10) : juce::jmin (4500.0, f * 4));
                    for (size_t i = 0; i < o.size(); ++i) o[i] = b.p (a.p (o[i])) * (float) juce::jmin (1.0, i / ((inst == 9 ? 0.28 : 0.6) * SR));
                    loopA = 0.8; loopB = 2.3; break;
                }
                case 10: case 11:   // coro "aah" / voz fantasma "ooh" (pulso glotal por formantes)
                {
                    const bool aah = inst == 10;
                    const double F[3] = { aah ? 780.0 : 320.0, aah ? 1150.0 : 860.0, aah ? 2850.0 : 2300.0 };
                    const double A[3] = { 1.0, aah ? 0.55 : 0.3, aah ? 0.25 : 0.12 };
                    const int nv = aah ? 4 : 2;
                    for (int v = 0; v < nv; ++v)
                    {
                        BP fb[3]; for (int k = 0; k < 3; ++k) fb[k].set (F[k] * (1.0 + 0.03 * v), 9.0 + k * 3);
                        double ph = r.nextFloat(), vph = r.nextFloat();
                        const double det = (v - (nv - 1) * 0.5) * 9.0;
                        for (size_t i = 0; i < o.size(); ++i)
                        {
                            const double t = i / SR;
                            vph += (5.0 + v * 0.3) / SR;
                            const double fr = f * std::pow (2.0, (det + (aah ? 14.0 : 22.0) * std::sin (tp * vph) * juce::jmin (1.0, t / 0.5) - (aah ? 0.0 : 30.0 * std::exp (-t * 4))) / 1200.0);
                            ph += fr / SR;
                            float src = 0;
                            if (ph >= 1.0) { ph -= 1.0; src = 1.0f; }
                            src += frand (r) * (aah ? 0.04f : 0.22f);
                            float y = 0; for (int k = 0; k < 3; ++k) y += fb[k].p (src) * (float) A[k];
                            o[i] += y * (float) juce::jmin (1.0, t / (aah ? 0.18 : 0.35));
                        }
                    }
                    loopA = 0.7; loopB = 2.3; break;
                }
                case 13:   // aire: ruido por resonadores en los armonicos
                {
                    BP res[6]; for (int k = 0; k < 6; ++k) res[k].set (f * (k + 1), 60.0 + k * 10);
                    LP1 lp; lp.set (6000);
                    for (size_t i = 0; i < o.size(); ++i)
                    {
                        const float n = frand (r);
                        float y = 0; for (int k = 0; k < 6; ++k) y += res[k].p (n) / (float) (k + 1);
                        o[i] = (lp.p (n) * 0.08f + y * 3.0f) * (float) juce::jmin (1.0, i / (0.5 * SR));
                    }
                    loopA = 0.7; loopB = 2.3; break;
                }
                case 14:   // metal frotado (inarmonico, sostenido con pulsos del arco)
                {
                    const double rat[] = { 1, 2.32, 4.25, 6.63, 9.38 }, amp[] = { 1, 0.6, 0.38, 0.22, 0.12 };
                    for (int k = 0; k < 5; ++k)
                    {
                        const double fr = f * rat[k]; if (fr > SR * 0.45) continue;
                        double ph = r.nextFloat(), mph = r.nextFloat(); const double mr = 0.3 + r.nextFloat() * 0.6;
                        for (size_t i = 0; i < o.size(); ++i) { ph += fr / SR; mph += mr / SR; o[i] += (float) (std::sin (tp * ph) * amp[k] * (0.7 + 0.3 * std::sin (tp * mph)) * juce::jmin (1.0, i / (0.4 * SR))); }
                    }
                    loopA = 0.8; loopB = 2.3; break;
                }
                case 15:   // reverse swell: campana + piano dados vuelta (crece hasta el final)
                {
                    partials (o, f, { { 1, 1, 1.4 }, { 2.0, 0.5, 2.0 }, { 3.0, 0.3, 2.8 }, { 4.07, 0.2, 3.6 }, { 5.4, 0.15, 4.5 } }, 0.001, r, 6.0);
                    std::reverse (o.begin(), o.end());
                    const size_t fadeN = (size_t) (0.01 * SR);
                    for (size_t i = 0; i < fadeN; ++i) o[o.size() - 1 - i] *= (float) i / fadeN;
                    break;
                }
                case 16:   // sub profundo
                {
                    double ph = 0;
                    for (size_t i = 0; i < o.size(); ++i) { ph += f / SR; const double s = std::sin (tp * ph) + 0.12 * std::sin (2 * tp * ph); o[i] = (float) std::tanh (s * (1.1 + 0.5 * vel)) * (float) juce::jmin (1.0, i / (0.004 * SR)); }
                    loopA = 0.5; loopB = 2.3; break;
                }
                case 17:   // 808 tonal
                {
                    double ph = 0;
                    for (size_t i = 0; i < o.size(); ++i)
                    {
                        const double t = i / SR;
                        const double fr = f * std::pow (2.0, (10.0 * std::exp (-t * 30.0)) / 12.0);
                        ph += fr / SR;
                        const double env = std::exp (-t * 0.75) * juce::jmin (1.0, t / 0.0015);
                        o[i] = (float) (std::tanh (std::sin (tp * ph) * (1.3 + 1.7 * vel)) * env);
                    }
                    break;
                }
                case 18:   // arpa oscura (Karplus-Strong)
                {
                    const int N = juce::jmax (2, (int) std::round (SR / f));
                    std::vector<float> line ((size_t) N);
                    LP1 ex; ex.set (1500 + 5000 * vel);
                    for (auto& x : line) x = ex.p (frand (r));
                    size_t p = 0; float last = 0;
                    const float damp = 0.4f + 0.1f * vel, fb = (float) (0.9985 - (note - 40) * 0.00004);
                    for (size_t i = 0; i < o.size(); ++i)
                    {
                        const float cur = line[p];
                        const float y = (cur * (1 - damp) + last * damp) * fb;
                        last = cur; line[p] = y; p = (p + 1) % (size_t) N;
                        o[i] = cur;
                    }
                    break;
                }
                case 19:   // glass pad (FM lento)
                {
                    double ph = 0, pm = 0, l = r.nextFloat();
                    for (size_t i = 0; i < o.size(); ++i)
                    {
                        const double t = i / SR;
                        l += 0.3 / SR; pm += f * 2.0 / SR; ph += f / SR;
                        const double idx = 0.8 + 0.6 * std::sin (tp * l);
                        o[i] = (float) (std::sin (tp * ph + idx * std::sin (tp * pm)) * juce::jmin (1.0, t / 0.45) * 0.7);
                    }
                    double ph2 = 0;
                    for (size_t i = 0; i < o.size(); ++i) { ph2 += f * std::pow (2.0, 6.0 / 1200.0) / SR; o[i] += (float) (std::sin (tp * ph2) * 0.35 * juce::jmin (1.0, i / (0.45 * SR))); }
                    loopA = 0.8; loopB = 2.3; break;
                }
                default: break;
            }
            return o;
        }

        inline std::unique_ptr<Instrument> build (int inst)
        {
            auto in = std::make_unique<Instrument>();
            in->name = instruments()[inst];
            in->sustained = (inst >= 8 && inst <= 14) || inst == 16 || inst == 19;
            const int roots[] = { 36, 50, 64, 78 };
            juce::Random r (1000 + inst * 77);
            for (int root : roots)
                for (int vl = 0; vl < 2; ++vl)
                {
                    Zone z; z.root = root; z.velLayer = vl; z.rate = SR;
                    double la, lb;
                    z.data = renderTone (inst, root, vl ? 1.0f : 0.45f, r, la, lb);
                    normalise (z.data, vl ? 0.9f : 0.55f);
                    if (la > 0) makeLoop (z, la, lb);
                    in->zones.push_back (std::move (z));
                }
            return in;
        }

        // WAV / AIFF del usuario: una zona, mono, se remuestrea a 32 kHz
        inline std::unique_ptr<Instrument> loadUser (const juce::File& f, juce::String& err)
        {
            if (! f.existsAsFile()) { err = "Falta el sample: " + f.getFullPathName(); return {}; }
            juce::AudioFormatManager fm; fm.registerBasicFormats();
            std::unique_ptr<juce::AudioFormatReader> rd (fm.createReaderFor (f));
            if (! rd) { err = "No se pudo leer: " + f.getFileName(); return {}; }
            const int n = (int) juce::jmin ((juce::int64) (rd->sampleRate * 20), rd->lengthInSamples);
            juce::AudioBuffer<float> b ((int) rd->numChannels, n);
            rd->read (&b, 0, n, 0, true, true);
            std::vector<float> mono ((size_t) n);
            for (int c = 0; c < b.getNumChannels(); ++c) for (int i = 0; i < n; ++i) mono[(size_t) i] += b.getSample (c, i) / (float) b.getNumChannels();
            auto in = std::make_unique<Instrument>();
            in->name = f.getFileNameWithoutExtension();
            Zone z; z.root = 60; z.rate = SR;
            const double ratio = rd->sampleRate / SR;
            z.data.resize ((size_t) (n / ratio));
            juce::LagrangeInterpolator li; li.process (ratio, mono.data(), z.data.data(), (int) z.data.size());
            normalise (z.data, 0.9f);
            // loop por defecto: el ultimo 40 % con crossfade
            if (z.data.size() > (size_t) SR) makeLoop (z, z.data.size() / SR * 0.55, z.data.size() / SR - 0.01, 0.08);
            in->zones.push_back (std::move (z));
            in->sustained = true;
            return in;
        }
    }

    // banco de instrumentos: genera en un hilo aparte y publica con punteros atomicos
    class SampleBank : private juce::Thread
    {
    public:
        SampleBank() : juce::Thread ("ABYSS samples") { for (auto& p : ptr) p.store (nullptr); for (auto& p : userPtr) p.store (nullptr); startThread (juce::Thread::Priority::low); }
        ~SampleBank() override { stopThread (4000); }

        const Instrument* get (int i) const { return juce::isPositiveAndBelow (i, numInstruments) ? ptr[(size_t) i].load (std::memory_order_acquire) : nullptr; }
        const Instrument* user (int layer) const { return userPtr[(size_t) layer].load (std::memory_order_acquire); }

        void request (int i) { if (juce::isPositiveAndBelow (i, numInstruments) && ! ptr[(size_t) i].load() && ! wanted[(size_t) i].exchange (true)) notify(); }
        void requestUser (int layer, const juce::File& f)
        {
            { const juce::ScopedLock sl (lock); userFile[(size_t) layer] = f; userWanted[(size_t) layer] = true; userErrorStr[(size_t) layer] = {}; }
            notify();
        }
        juce::String userError (int layer) const { const juce::ScopedLock sl (lock); return userErrorStr[(size_t) layer]; }
        juce::File userPath (int layer) const { const juce::ScopedLock sl (lock); return userFile[(size_t) layer]; }
        bool busy() const { for (auto& w : wanted) if (w.load()) return true; return false; }
        // generar todo de una (para el test / validacion)
        void buildAllNow() { for (int i = 0; i < numInstruments; ++i) if (! ptr[(size_t) i].load()) store (i, gen::build (i)); }

    private:
        std::array<std::atomic<const Instrument*>, numInstruments> ptr;
        std::array<std::atomic<bool>, numInstruments> wanted {};
        std::vector<std::unique_ptr<Instrument>> owned;          // nunca se liberan mientras vive el plugin
        std::array<std::atomic<const Instrument*>, 3> userPtr;
        juce::CriticalSection lock;
        std::array<juce::File, 3> userFile; std::array<bool, 3> userWanted {}; std::array<juce::String, 3> userErrorStr;

        void store (int i, std::unique_ptr<Instrument> in)
        {
            const juce::ScopedLock sl (lock);
            ptr[(size_t) i].store (in.get(), std::memory_order_release);
            owned.push_back (std::move (in));
        }
        void run() override
        {
            while (! threadShouldExit())
            {
                wait (200);
                for (int i = 0; i < numInstruments && ! threadShouldExit(); ++i)
                    if (wanted[(size_t) i].load())
                    {
                        if (! ptr[(size_t) i].load()) store (i, gen::build (i));
                        wanted[(size_t) i] = false;
                    }
                for (int l = 0; l < 3; ++l)
                {
                    juce::File f; bool want;
                    { const juce::ScopedLock sl (lock); want = userWanted[(size_t) l]; f = userFile[(size_t) l]; userWanted[(size_t) l] = false; }
                    if (! want) continue;
                    juce::String err;
                    auto in = gen::loadUser (f, err);
                    const juce::ScopedLock sl (lock);
                    userErrorStr[(size_t) l] = err;
                    if (in) { userPtr[(size_t) l].store (in.get(), std::memory_order_release); owned.push_back (std::move (in)); }
                    else userPtr[(size_t) l].store (nullptr);
                }
            }
        }
    };
}
