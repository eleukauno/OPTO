#pragma once
#include "HustleKit.h"
#include <juce_dsp/juce_dsp.h>

// =====================================================================================
//  HUSTLE AUDIO TO MIDI — motor de analisis (corre en un hilo aparte, nunca en el de audio)
//   Una nota:  YIN (11 kHz) + energia + estabilidad de altura -> notas sin falsos cortes por vibrato
//   Acordes:   FFT 8192 (22 kHz), saliencia armonica, estimacion multi-altura con resta de armonicos,
//              flujo espectral para los ataques
//   Despues:   nombres de acordes, tonalidad/escala (perfiles de Krumhansl + modos) y correccion opcional
// =====================================================================================
namespace a2m
{
    struct Params
    {
        int mode = 0;                         // 0 una nota, 1 acordes
        float pitchSens = 0.85f, chordSens = 0.75f, noiseRej = 0.45f, onsetSens = 0.6f, minNoteMs = 70, smooth = 0.4f, noteSep = 0.5f;
        float gateDb = -55;
    };
    struct DNote { int pitch = 60; float raw = 60; double t0 = 0, t1 = 0.1; int vel = 100; bool vibrato = false, slide = false; };
    struct ChordSeg { double t0 = 0, t1 = 0; juce::String name; std::vector<int> pitches; float conf = 0; };
    struct KeyResult
    {
        int key = -1, scale = 1; float conf = 0, compat = 0;
        std::vector<std::tuple<int, int, float>> alts;
    };

    struct BQ
    {
        float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
        void lp (double fs, double f, double q = 0.707)
        {
            const double w = juce::MathConstants<double>::twoPi * f / fs, c = std::cos (w), al = std::sin (w) / (2 * q), a0 = 1 + al;
            b0 = (float) ((1 - c) / 2 / a0); b1 = (float) ((1 - c) / a0); b2 = b0; a1 = (float) (-2 * c / a0); a2 = (float) ((1 - al) / a0);
        }
        inline float p (float x) { const float y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; }
    };

    // remuestreo con filtro antialias (para alimentar el analisis de a pedazos)
    struct Decimator
    {
        double ratio = 4; double pos = 0; float prev = 0; BQ f[3];
        void reset (double inRate, double outRate) { ratio = inRate / outRate; pos = 0; prev = 0; for (auto& x : f) { x = BQ(); x.lp (inRate, outRate * 0.42, 0.6 + 0.1 * (&x - f)); } }
        void feed (const float* x, int n, std::vector<float>& out)
        {
            for (int i = 0; i < n; ++i)
            {
                float y = x[i]; for (auto& b : f) y = b.p (y);
                // posiciones de salida que caen entre prev (i-1) e y (i)
                while (pos <= 1.0) { out.push_back (prev + (y - prev) * (float) pos); pos += ratio; }
                pos -= 1.0; prev = y;
            }
        }
    };

    class Analyzer
    {
    public:
        static constexpr double loRate = 11025.0, midRate = 22050.0;
        static constexpr int yinW = 1024, yinTauMax = 300, yinHop = 128;
        static constexpr int fftOrder = 13, fftN = 1 << fftOrder, polyHop = 512;
        static constexpr int lowNote = 28, numNotes = 70;   // E1 .. C#7

        struct MF { float midi = 0, conf = 0, rms = -100; };
        struct PF { std::array<float, numNotes> sal {}, fund {}; float flux = 0, energy = 0; };

        std::vector<float> lo, mid;
        std::vector<MF> mf;
        std::vector<PF> pf;
        double rawRate = 48000;

        void reset (double fs)
        {
            rawRate = fs; lo.clear(); mid.clear(); mf.clear(); pf.clear();
            dLo.reset (fs, loRate); dMid.reset (fs, midRate);
            prevMag.assign (fftN / 2, 0.0f); globalMaxSal = 1e-6f;
        }
        void feed (const float* x, int n) { dLo.feed (x, n, lo); dMid.feed (x, n, mid); }

        // calcula los cuadros que falten (incremental)
        void computeMono (const std::function<bool()>& cancel)
        {
            std::vector<float> d (yinTauMax + 2), cm (yinTauMax + 2);
            while (true)
            {
                const size_t start = mf.size() * yinHop;
                if (start + yinW + yinTauMax >= lo.size()) break;
                if ((mf.size() & 63) == 0 && cancel && cancel()) return;
                const float* x = lo.data() + start;
                double e = 0; for (int j = 0; j < yinW; ++j) e += x[j] * x[j];
                MF f; f.rms = (float) juce::Decibels::gainToDecibels (std::sqrt (e / yinW) + 1e-9, -120.0);
                if (f.rms > -75)
                {
                    for (int tau = 1; tau <= yinTauMax; ++tau)
                    {
                        float s = 0; const float* y = x + tau;
                        for (int j = 0; j < yinW; ++j) { const float t = x[j] - y[j]; s += t * t; }
                        d[(size_t) tau] = s;
                    }
                    float run = 0; cm[0] = 1;
                    for (int tau = 1; tau <= yinTauMax; ++tau) { run += d[(size_t) tau]; cm[(size_t) tau] = run > 0 ? d[(size_t) tau] * tau / run : 1.0f; }
                    const int tauMin = (int) (loRate / 1400.0);
                    int best = -1;
                    for (int tau = tauMin; tau < yinTauMax; ++tau)
                        if (cm[(size_t) tau] < 0.18f) { while (tau + 1 < yinTauMax && cm[(size_t) tau + 1] < cm[(size_t) tau]) ++tau; best = tau; break; }
                    if (best < 0) { float m = 2; for (int tau = tauMin; tau < yinTauMax; ++tau) if (cm[(size_t) tau] < m) { m = cm[(size_t) tau]; best = tau; } }
                    if (best > 1 && best < yinTauMax)
                    {
                        const float a = cm[(size_t) best - 1], b = cm[(size_t) best], c = cm[(size_t) best + 1];
                        const float den = a - 2 * b + c;
                        const float off = std::abs (den) > 1e-9f ? 0.5f * (a - c) / den : 0.0f;
                        const double period = best + juce::jlimit (-1.0f, 1.0f, off);
                        const double f0 = loRate / period;
                        f.midi = (float) (69.0 + 12.0 * std::log2 (f0 / 440.0));
                        f.conf = juce::jlimit (0.0f, 1.0f, 1.0f - b);
                    }
                }
                mf.push_back (f);
            }
        }

        void computePoly (const std::function<bool()>& cancel)
        {
            if (! fft) { fft = std::make_unique<juce::dsp::FFT> (fftOrder); win.resize (fftN); for (int i = 0; i < fftN; ++i) win[(size_t) i] = 0.5f - 0.5f * std::cos (juce::MathConstants<float>::twoPi * i / (fftN - 1)); }
            std::vector<float> buf ((size_t) fftN * 2);
            std::vector<float> mag (fftN / 2);
            while (true)
            {
                const size_t start = pf.size() * polyHop;
                if (start + fftN >= mid.size()) break;
                if ((pf.size() & 15) == 0 && cancel && cancel()) return;
                std::fill (buf.begin(), buf.end(), 0.0f);
                for (int i = 0; i < fftN; ++i) buf[(size_t) i] = mid[start + (size_t) i] * win[(size_t) i];
                fft->performFrequencyOnlyForwardTransform (buf.data());
                PF f; float flux = 0, en = 0;
                for (int k = 0; k < fftN / 2; ++k)
                {
                    const float m = std::pow (buf[(size_t) k] / (fftN * 0.25f), 0.6f);
                    mag[(size_t) k] = m; en += m;
                    const float dlt = m - prevMag[(size_t) k]; if (dlt > 0 && k > 4 && k < fftN / 3) flux += dlt;
                    prevMag[(size_t) k] = m;
                }
                f.flux = flux; f.energy = en;
                auto peakAt = [&] (double hz)
                {
                    const double bin = hz * fftN / midRate; if (bin >= fftN / 2 - 3) return 0.0f;
                    const int b0 = juce::jmax (1, (int) std::floor (bin * 0.985)), b1 = juce::jmin (fftN / 2 - 1, (int) std::ceil (bin * 1.015));
                    float m = 0; for (int b = b0; b <= b1; ++b) m = juce::jmax (m, mag[(size_t) b]); return m;
                };
                for (int p = 0; p < numNotes; ++p)
                {
                    const double f0 = 440.0 * std::pow (2.0, (lowNote + p - 69) / 12.0);
                    float s = 0, w = 1;
                    for (int h = 1; h <= 8; ++h) { s += w * peakAt (f0 * h); w *= 0.84f; }
                    f.sal[(size_t) p] = s; f.fund[(size_t) p] = peakAt (f0);
                    globalMaxSal = juce::jmax (globalMaxSal, s);
                }
                pf.push_back (f);
            }
        }

        double monoTime (size_t frame) const { return (frame * yinHop + yinW * 0.5) / loRate; }
        double polyTime (size_t frame) const { return (frame * polyHop + fftN * 0.5) / midRate; }
        double duration() const { return lo.size() / loRate; }

        // --------------------------------------------------------- una nota
        std::vector<DNote> segmentMono (const Params& P) const
        {
            std::vector<DNote> out;
            const int N = (int) mf.size(); if (N < 4) return out;
            const float confThr = 0.88f - 0.38f * P.pitchSens;                  // mas sensible = acepta menos claridad
            const float gate = juce::jmax (P.gateDb, -70.0f + 40.0f * P.noiseRej);
            // altura suavizada (mediana)
            const int half = 1 + (int) std::round (P.smooth * 4.0f);
            std::vector<float> pm ((size_t) N, 0.0f); std::vector<char> voiced ((size_t) N, 0);
            for (int i = 0; i < N; ++i) voiced[(size_t) i] = mf[(size_t) i].conf > confThr && mf[(size_t) i].rms > gate && mf[(size_t) i].midi > 25 && mf[(size_t) i].midi < 100;
            std::vector<float> tmp;
            for (int i = 0; i < N; ++i)
            {
                if (! voiced[(size_t) i]) continue;
                tmp.clear();
                for (int k = juce::jmax (0, i - half); k <= juce::jmin (N - 1, i + half); ++k) if (voiced[(size_t) k]) tmp.push_back (mf[(size_t) k].midi);
                std::nth_element (tmp.begin(), tmp.begin() + (long) tmp.size() / 2, tmp.end());
                pm[(size_t) i] = tmp[tmp.size() / 2];
            }
            const float splitSemis = 0.95f - 0.4f * P.noteSep;                   // salto para considerar nota nueva
            const int stableFrames = juce::jmax (2, (int) std::round ((0.07 - 0.03 * P.noteSep) * loRate / yinHop));
            const int gapFrames = 2 + (int) std::round ((1.0f - P.noteSep) * 3.0f);
            const float onsetDb = 9.0f - 5.0f * P.onsetSens;
            const int minFrames = juce::jmax (2, (int) std::round (P.minNoteMs / 1000.0 * loRate / yinHop));

            int start = -1, lastVoiced = -1; std::vector<float> seg; float peak = -100;
            int devCount = 0; float devPitch = 0;
            auto close = [&] (int endFrame)
            {
                if (start < 0) return;
                if (endFrame - start >= minFrames && ! seg.empty())
                {
                    // altura: mediana sin el primer 15 % (la entrada/slide)
                    std::vector<float> body (seg.begin() + (long) (seg.size() * 0.15), seg.end());
                    if (body.empty()) body = seg;
                    std::vector<float> s2 = body; std::nth_element (s2.begin(), s2.begin() + (long) s2.size() / 2, s2.end());
                    const float med = s2[s2.size() / 2];
                    float var = 0; for (float x : body) var += (x - med) * (x - med); var /= (float) body.size();
                    DNote n; n.raw = med; n.pitch = (int) std::round (med); n.t0 = monoTime ((size_t) start) - yinW * 0.5 / loRate; n.t1 = monoTime ((size_t) endFrame) - yinW * 0.5 / loRate;
                    n.t0 = juce::jmax (0.0, n.t0);
                    n.vel = juce::jlimit (25, 127, (int) juce::jmap (peak, -48.0f, -6.0f, 40.0f, 127.0f));
                    n.vibrato = std::sqrt (var) > 0.18f; n.slide = std::abs (seg.front() - med) > 1.0f;
                    out.push_back (n);
                }
                start = -1; seg.clear(); peak = -100; devCount = 0;
            };
            for (int i = 0; i < N; ++i)
            {
                if (! voiced[(size_t) i])
                {
                    if (start >= 0 && i - lastVoiced > gapFrames) close (lastVoiced + 1);
                    continue;
                }
                const float p = pm[(size_t) i];
                if (start < 0) { start = i; seg.clear(); seg.push_back (p); peak = mf[(size_t) i].rms; lastVoiced = i; continue; }
                // referencia: mediana de lo que va de la nota
                std::vector<float> r (seg.end() - (long) juce::jmin ((size_t) 12, seg.size()), seg.end());
                std::nth_element (r.begin(), r.begin() + (long) r.size() / 2, r.end());
                const float ref = r[r.size() / 2];
                bool split = false;
                if (std::abs (p - ref) > splitSemis)
                {
                    if (devCount == 0 || std::abs (p - devPitch) > 0.6f) { devCount = 1; devPitch = p; } else ++devCount;
                    // el vibrato vuelve enseguida: solo corta si se queda estable en la altura nueva
                    if (devCount >= stableFrames) split = true;
                }
                else devCount = 0;
                // ataque nuevo en la misma altura (notas repetidas)
                if (! split && i >= 3 && (int) seg.size() > minFrames)
                {
                    const float rise = mf[(size_t) i].rms - juce::jmin (mf[(size_t) i - 2].rms, mf[(size_t) i - 3].rms);
                    if (rise > onsetDb && mf[(size_t) i].rms > gate + 6) split = true;
                }
                if (split)
                {
                    const int cut = devCount >= stableFrames ? i - devCount + 1 : i;
                    // las muestras del desvio pasan a la nota nueva
                    const int moved = i - cut;
                    std::vector<float> carry; for (int k = 0; k < moved && ! seg.empty(); ++k) { carry.insert (carry.begin(), seg.back()); seg.pop_back(); }
                    close (cut);
                    start = cut; seg = carry; seg.push_back (p); peak = mf[(size_t) i].rms;
                }
                else { seg.push_back (p); peak = juce::jmax (peak, mf[(size_t) i].rms); }
                lastVoiced = i;
            }
            close (lastVoiced + 1);
            return out;
        }

        // --------------------------------------------------------- acordes / polifonico
        std::vector<DNote> segmentPoly (const Params& P) const
        {
            std::vector<DNote> out;
            const int N = (int) pf.size(); if (N < 3) return out;
            // ataques: picos del flujo espectral sobre un umbral adaptativo
            std::vector<char> onset ((size_t) N, 0);
            {
                const int w = 8;
                for (int i = 1; i < N - 1; ++i)
                {
                    std::vector<float> loc;
                    for (int k = juce::jmax (0, i - w); k <= juce::jmin (N - 1, i + w); ++k) loc.push_back (pf[(size_t) k].flux);
                    std::nth_element (loc.begin(), loc.begin() + (long) loc.size() / 2, loc.end());
                    const float thr = loc[loc.size() / 2] * (1.6f + 1.6f * (1.0f - P.onsetSens)) + 0.002f;
                    if (pf[(size_t) i].flux > thr && pf[(size_t) i].flux >= pf[(size_t) i - 1].flux && pf[(size_t) i].flux > pf[(size_t) i + 1].flux) onset[(size_t) i] = 1;
                }
            }
            const float rel = 0.62f - 0.42f * P.chordSens;
            const float absFloor = globalMaxSal * (0.03f + 0.20f * P.noiseRej);
            const int maxPoly = 3 + (int) std::round (P.chordSens * 4.0f);
            std::vector<std::array<char, numNotes>> act ((size_t) N);
            std::vector<std::array<float, numNotes>> strength ((size_t) N);
            for (int i = 0; i < N; ++i)
            {
                auto s = pf[(size_t) i].sal; act[(size_t) i].fill (0); strength[(size_t) i].fill (0);
                float fmax = 0; for (float x : s) fmax = juce::jmax (fmax, x);
                float fundMax = 0; for (float x : pf[(size_t) i].fund) fundMax = juce::jmax (fundMax, x);
                for (int k = 0; k < maxPoly; ++k)
                {
                    int p = -1; float v = 0;
                    for (int q = 0; q < numNotes; ++q) if (s[(size_t) q] > v) { v = s[(size_t) q]; p = q; }
                    if (p < 0 || v < juce::jmax (absFloor, rel * fmax)) break;
                    // sin fundamental real no hay nota (evita notas fantasma una octava abajo)
                    if (pf[(size_t) i].fund[(size_t) p] > 0.12f * fundMax)
                    { act[(size_t) i][(size_t) p] = 1; strength[(size_t) i][(size_t) p] = v; }
                    s[(size_t) p] = 0;
                    if (p > 0) s[(size_t) p - 1] *= 0.3f; if (p < numNotes - 1) s[(size_t) p + 1] *= 0.3f;
                    // los armonicos de la nota elegida se restan, salvo que su fundamental sea demasiado fuerte
                    // para ser solo un armonico (entonces es una nota real: octavas, quintas en el voicing)
                    static const int harm[] = { 12, 19, 24, 28, 31, 34, 36 };
                    static const float maxRatio[] = { 0.72f, 0.55f, 0.48f, 0.4f, 0.36f, 0.32f, 0.3f };
                    const float fp = pf[(size_t) i].fund[(size_t) p];
                    for (int k2 = 0; k2 < 7; ++k2)
                    {
                        const int q = p + harm[k2]; if (q >= numNotes) continue;
                        if (pf[(size_t) i].fund[(size_t) q] < maxRatio[k2] * fp) s[(size_t) q] *= 0.3f;
                        else s[(size_t) q] *= 0.85f;
                    }
                }
            }
            const int minFrames = juce::jmax (3, (int) std::round (juce::jmax (110.0f, P.minNoteMs) / 1000.0 * midRate / polyHop));
            for (int p = 0; p < numNotes; ++p)
            {
                int on = -1, offCount = 0; float pk = 0;
                for (int i = 0; i <= N; ++i)
                {
                    const bool a = i < N && act[(size_t) i][(size_t) p] && (i + 1 >= N || act[(size_t) i + 1][(size_t) p] || (i > 0 && act[(size_t) i - 1][(size_t) p]));
                    const bool reAttack = on >= 0 && i < N && onset[(size_t) i] && a && i - on >= minFrames && strength[(size_t) i][(size_t) p] > 1.25f * strength[(size_t) juce::jmax (0, i - 2)][(size_t) p];
                    if (on >= 0 && (reAttack || (! a && ++offCount >= 3) || i == N))
                    {
                        const int end = reAttack ? i : i - offCount + 1;
                        if (end - on >= minFrames)
                        {
                            DNote n; n.pitch = lowNote + p; n.raw = (float) n.pitch;
                            n.t0 = snapOnset (onset, on); n.t1 = juce::jmax (n.t0 + 0.05, polyTime ((size_t) end));
                            n.vel = juce::jlimit (30, 127, (int) (40 + 87 * std::sqrt (pk / globalMaxSal)));
                            out.push_back (n);
                        }
                        on = -1; offCount = 0; pk = 0;
                        if (reAttack) { on = i; pk = strength[(size_t) i][(size_t) p]; }
                        continue;
                    }
                    if (a) { offCount = 0; if (on < 0) { on = i; pk = 0; } pk = juce::jmax (pk, strength[(size_t) i][(size_t) p]); }
                }
            }
            std::sort (out.begin(), out.end(), [] (const DNote& a, const DNote& b) { return a.pitch < b.pitch || (a.pitch == b.pitch && a.t0 < b.t0); });
            std::vector<DNote> merged;
            for (auto& n : out)
            {
                if (! merged.empty() && merged.back().pitch == n.pitch && n.t0 - merged.back().t1 < 0.06 && ! nearOnset (onset, n.t0)) { merged.back().t1 = n.t1; merged.back().vel = juce::jmax (merged.back().vel, n.vel); }
                else merged.push_back (n);
            }
            out = merged;
            // fantasmas de octava en los ataques: notas cortas cuya misma nota (otra octava) suena larga a la vez
            {
                std::vector<DNote> keep;
                for (auto& n : out)
                {
                    bool ghost = false;
                    if (n.t1 - n.t0 < 0.2)
                        for (auto& m : out)
                            if (&m != &n && m.pitch % 12 == n.pitch % 12 && m.pitch != n.pitch && (m.t1 - m.t0) > 0.4 && m.t0 < n.t1 && m.t1 > n.t0) { ghost = true; break; }
                    if (! ghost) keep.push_back (n);
                }
                out = keep;
            }
            std::sort (out.begin(), out.end(), [] (const DNote& a, const DNote& b) { return a.t0 < b.t0 || (a.t0 == b.t0 && a.pitch < b.pitch); });
            return out;
        }

        // nombres de acordes a partir de las notas (en modo una nota: armonia implicita por compas)
        static std::vector<ChordSeg> chords (const std::vector<DNote>& notes, int mode, double secondsPerBar)
        {
            std::vector<ChordSeg> segs;
            if (notes.empty()) return segs;
            std::vector<double> bounds;
            if (mode == 1)
            {
                for (auto& n : notes) if (bounds.empty() || n.t0 - bounds.back() > 0.09) bounds.push_back (n.t0);
            }
            else
            {
                double end = 0; for (auto& n : notes) end = juce::jmax (end, n.t1);
                for (double t = 0; t < end; t += secondsPerBar) bounds.push_back (t);
            }
            double endAll = 0; for (auto& n : notes) endAll = juce::jmax (endAll, n.t1);
            bounds.push_back (endAll);
            for (size_t b = 0; b + 1 < bounds.size(); ++b)
            {
                const double s = bounds[b], e = bounds[b + 1]; if (e - s < 0.08) continue;
                std::vector<int> ps; std::vector<double> cover;
                for (auto& n : notes)
                {
                    const double ov = juce::jmin (e, n.t1) - juce::jmax (s, n.t0);
                    if (ov > (mode == 1 ? 0.5 : 0.15) * (e - s) || (mode == 0 && ov > 0.05))
                        if (std::find (ps.begin(), ps.end(), n.pitch) == ps.end()) ps.push_back (n.pitch);
                }
                if (ps.size() < 2) continue;
                auto g = hk::detectChord (ps, true);
                if (g.quality < 0) continue;
                int pcs = 0, mask = 0; for (int p : ps) mask |= 1 << (p % 12); for (int k = 0; k < 12; ++k) pcs += (mask >> k) & 1;
                ChordSeg c; c.t0 = s; c.t1 = e; c.name = g.name; c.pitches = ps;
                c.conf = juce::jlimit (0.05f, 0.99f, g.score / (2.0f * (float) pcs + 1.1f));
                if (! segs.empty() && segs.back().name == c.name && std::abs (segs.back().t1 - s) < 0.05) { segs.back().t1 = e; segs.back().conf = juce::jmax (segs.back().conf, c.conf); }
                else segs.push_back (c);
            }
            // segmentos muy cortos se suman al anterior (evita que una nota suelta cambie el nombre)
            for (size_t i = 1; i < segs.size();)
            {
                if (segs[i].t1 - segs[i].t0 < 0.3)
                {
                    for (int p : segs[i].pitches) if (std::find (segs[i - 1].pitches.begin(), segs[i - 1].pitches.end(), p) == segs[i - 1].pitches.end()) segs[i - 1].pitches.push_back (p);
                    segs[i - 1].t1 = segs[i].t1;
                    auto g = hk::detectChord (segs[i - 1].pitches, true); if (g.quality >= 0) segs[i - 1].name = g.name;
                    segs.erase (segs.begin() + (long) i);
                }
                else ++i;
            }
            return segs;
        }

        // tonalidad y escala
        static KeyResult detectKey (const std::vector<DNote>& notes, const std::vector<ChordSeg>& segs)
        {
            KeyResult r;
            double h[12] {}; double tot = 0;
            for (auto& n : notes) { const double w = (n.t1 - n.t0) * (0.5 + n.vel / 127.0); h[n.pitch % 12] += w; tot += w; }
            if (tot <= 0) return r;
            // la ultima nota y la mas grave suelen ser la tonica: un poco de peso extra
            {
                const auto* last = &notes.front(); const auto* low = &notes.front();
                for (auto& n : notes) { if (n.t1 >= last->t1) last = &n; if (n.pitch < low->pitch) low = &n; }
                h[last->pitch % 12] += tot / notes.size() * 0.8; h[low->pitch % 12] += tot / notes.size() * 0.5;
            }
            static const double maj[12] = { 6.35, 2.23, 3.48, 2.33, 4.38, 4.09, 2.52, 5.19, 2.39, 3.66, 2.29, 2.88 };
            static const double mnr[12] = { 6.33, 2.68, 3.52, 5.38, 2.60, 3.53, 2.54, 4.75, 3.98, 2.69, 3.34, 3.17 };
            auto corr = [&] (const double* prof, int key)
            {
                double mx = 0, my = 0; for (int i = 0; i < 12; ++i) { mx += h[i]; my += prof[i]; } mx /= 12; my /= 12;
                double sxy = 0, sxx = 0, syy = 0;
                for (int i = 0; i < 12; ++i) { const double x = h[(i + key) % 12] - mx, y = prof[i] - my; sxy += x * y; sxx += x * x; syy += y * y; }
                return (sxx > 0 && syy > 0) ? sxy / std::sqrt (sxx * syy) : 0.0;
            };
            struct C { int k, s; double v; };
            std::vector<C> all;
            for (int s = 0; s < 9; ++s)
            {
                double prof[12];
                if (s == 0) std::copy (maj, maj + 12, prof);
                else if (s == 1) std::copy (mnr, mnr + 12, prof);
                else
                {
                    const auto& st = hk::scaleSteps (s);
                    for (int i = 0; i < 12; ++i) prof[i] = 2.2;
                    for (int d = 0; d < 7; ++d) prof[st[(size_t) d]] = 3.6;
                    prof[0] = 6.3; prof[st[2]] = 4.4; prof[st[4]] = 5.0;
                }
                for (int k = 0; k < 12; ++k) all.push_back ({ k, s, corr (prof, k) - (s == 8 ? 0.2 : s >= 2 ? 0.12 : 0.0) });
            }
            std::sort (all.begin(), all.end(), [] (const C& a, const C& b) { return a.v > b.v; });
            r.key = all[0].k; r.scale = all[0].s;
            const double gap = all[0].v - all[1].v;
            r.conf = (float) juce::jlimit (0.0, 1.0, juce::jmax (0.0, all[0].v) * (0.6 + 0.4 * juce::jlimit (0.0, 1.0, gap * 10.0)));
            for (size_t i = 1; i < all.size() && r.alts.size() < 3; ++i) r.alts.emplace_back (all[i].k, all[i].s, (float) juce::jmax (0.0, all[i].v));
            if (! segs.empty())
            {
                int okc = 0;
                for (auto& c : segs) { bool in = true; for (int p : c.pitches) in &= hk::inScale (p, r.key, r.scale); okc += in; }
                r.compat = okc / (float) segs.size();
            }
            return r;
        }

        float globalMaxSal = 1e-6f;
    private:
        Decimator dLo, dMid;
        bool nearOnset (const std::vector<char>& onset, double t) const
        {
            for (size_t i = 0; i < onset.size(); ++i) if (onset[i] && std::abs ((i * polyHop + fftN * 0.8) / midRate - 0.05 - t) < 0.06) return true;
            return false;
        }
        std::unique_ptr<juce::dsp::FFT> fft;
        std::vector<float> win, prevMag;
        double snapOnset (const std::vector<char>& onset, int frame) const
        {
            // el ataque real esta en el pico de flujo mas cercano (la ventana grande lo corre)
            const int range = 6;
            int best = -1;
            for (int d = 0; d <= range; ++d)
            {
                if (frame - d >= 0 && onset[(size_t) (frame - d)]) { best = frame - d; break; }
                if (frame + d < (int) onset.size() && d <= 2 && onset[(size_t) (frame + d)]) { best = frame + d; break; }
            }
            const int f = best >= 0 ? best : frame;
            // el flujo sube cuando el ataque entra en el ultimo cuarto de la ventana
            return juce::jmax (0.0, (f * polyHop + fftN * 0.8) / midRate - 0.05);
        }
    };

    // correccion de escala: corrige las notas fuera de escala que esten a menos de "fuerza" semitonos de una nota de la escala
    inline int correct (const DNote& n, int key, int scale, float strength, bool& changed)
    {
        changed = false;
        if (hk::inScale (n.pitch, key, scale) || strength <= 0.0f) return n.pitch;
        int best = n.pitch; float bd = 99;
        for (int d = -2; d <= 2; ++d) if (hk::inScale (n.pitch + d, key, scale)) { const float dist = std::abs (n.raw - (float) (n.pitch + d)); if (dist < bd) { bd = dist; best = n.pitch + d; } }
        if (bd <= strength * 1.0f + 0.5f * (strength >= 0.999f ? 2.0f : 0.0f)) { changed = best != n.pitch; return best; }
        return n.pitch;
    }
}
