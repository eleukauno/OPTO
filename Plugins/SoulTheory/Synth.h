#pragma once
#include "ZFSynth.h"
#include <array>

// =====================================================================================
//  SOUL THEORY — instrumentos de escucha (sintesis, sin samples) + textura de salida
// =====================================================================================
namespace st
{
    enum Inst { iPiano = 0, iRhodes, iWurli, iGuitar, iStrings, iPad, iOrgan, iSoftLead, iUpright, iEBass, iSub, iCount };
    inline const juce::StringArray& instNames()
    {
        static juce::StringArray s { "Piano", "Rhodes", "Electric EP", "Guitar", "Strings", "Pad", "Organ", "Soft Lead", "Upright Bass", "Electric Bass", "Sub Bass" };
        return s;
    }
    static constexpr int numLayers = 7;   // 0 acordes, 1 melodia, 2 secundaria, 3 contramelodia, 4 bajo, 5 strum, 6 arpegio
    inline int layerOfPart (int part) { if (part >= 10) return 0; return juce::jlimit (0, 6, part); }
    inline const juce::StringArray& layerNames() { static juce::StringArray s { "Chords", "Melody", "Secondary", "Counter", "Bass", "Strum", "Arpeggio" }; return s; }

    class Engine
    {
    public:
        static constexpr int NV = 64, KS = 4096;
        struct V
        {
            bool active = false, rel = false; int inst = 0, note = -1, layer = 0; float vel = 0, env = 0, t = 0;
            double f = 440, ph[6] {}, pm = 0, pt = 0; float idx = 0, tine = 0, hammer = 0, cut = 0, pan = 0.5f;
            zf::SVF filt; float lpz = 0, bodyA = 0, bodyB = 0; int ksLen = 0, ksPos = 0; float ksFrac = 0; float ksDamp = 0.5f; juce::uint32 age = 0;
            std::array<float, KS> ks {};
        };

        void prepare (double sampleRate)
        {
            fs = sampleRate;
            for (auto& v : voices) { v.active = false; v.env = 0; }
            for (auto& d : tapeBuf) d.assign ((size_t) (fs * 0.05) + 8, 0.0f);
            for (int i = 0; i < 4; ++i) { fdn[i].assign ((size_t) (fs * 0.2) + 8, 0.0f); fdnPos[i] = 0; fdnLp[i] = 0; }
            satLp[0] = satLp[1] = 0;
        }

        void noteOn (int layer, int inst, int note, int vel)
        {
            V* t = nullptr;
            for (auto& v : voices) if (v.active && v.note == note && v.layer == layer) { t = &v; break; }
            if (! t) for (auto& v : voices) if (! v.active) { t = &v; break; }
            if (! t) { t = &voices[0]; for (auto& v : voices) if (v.age < t->age) t = &v; }
            V& v = *t;
            v.active = true; v.rel = false; v.inst = inst; v.note = note; v.layer = layer; v.vel = juce::jlimit (0.0f, 1.0f, vel / 127.0f);
            v.f = 440.0 * std::pow (2.0, (note - 69) / 12.0); v.t = 0; v.age = ++counter; v.env = (inst == iGuitar || inst == iUpright) ? 1.0f : 0.0001f;
            for (auto& p : v.ph) p = rnd.nextFloat(); v.pm = 0; v.pt = 0;
            v.idx = 1.6f + 1.8f * v.vel; v.tine = 0.6f * v.vel; v.hammer = 1.0f; v.cut = 1.0f; v.filt.reset(); v.lpz = 0; v.bodyA = v.bodyB = 0;
            v.pan = juce::jlimit (0.1f, 0.9f, 0.5f + (note - 62) / 60.0f * 0.7f);
            if (inst == iGuitar || inst == iUpright)
            {
                const double len = fs / v.f; v.ksLen = juce::jlimit (8, KS - 2, (int) len); v.ksFrac = (float) (len - (int) len); v.ksPos = 0;
                v.ksDamp = inst == iUpright ? 0.38f : 0.52f + 0.1f * v.vel;
                float lp = 0; const float bright = inst == iUpright ? 0.25f : 0.35f + 0.5f * v.vel;
                for (int i = 0; i < v.ksLen; ++i) { const float n = rnd.nextFloat() * 2 - 1; lp += (n - lp) * bright; v.ks[(size_t) i] = lp * (0.6f + 0.6f * v.vel); }
            }
        }
        void noteOff (int layer, int note) { for (auto& v : voices) if (v.active && v.note == note && v.layer == layer && ! v.rel) v.rel = true; }
        void allOff() { for (auto& v : voices) if (v.active) v.rel = true; }
        // apagado total: corta voces, cola de sala, cinta y ruido de vinilo
        void kill()
        {
            for (auto& v : voices) v.active = false;
            for (auto& b : fdn) std::fill (b.begin(), b.end(), 0.0f);
            for (auto& b : tapeBuf) std::fill (b.begin(), b.end(), 0.0f);
            for (auto& f : fdnLp) f = 0; satLp[0] = satLp[1] = 0; crackle = 0; hissLp = 0; noiseGate = 0; idle = 1 << 30;
        }
        bool anyVoice() const { for (auto& v : voices) if (v.active) return true; return false; }
        float noiseGate = 0, gateTarget = 0; int idle = 1 << 30;

        std::array<float, numLayers> layerGain {}; std::array<float, numLayers> layerPan {};
        float bend = 0, mod = 0;   // semitonos, 0..1
        float sat = 0, tape = 0, vinyl = 0, room = 0, master = 1;

        bool noteActive (int n) const { for (auto& v : voices) if (v.active && ! v.rel && v.note == n) return true; return false; }

        void render (float* L, float* R, int n)
        {
            const double tp = juce::MathConstants<double>::twoPi;
            const double bendF = std::pow (2.0, bend / 12.0);
            for (int i = 0; i < n; ++i) { L[i] = 0; R[i] = 0; }
            // el ruido de vinilo solo existe mientras hay notas (y un poco despues): en silencio no suena nada
            if (anyVoice()) idle = 0; else idle = idle > (1 << 29) ? idle : idle + n;
            gateTarget = idle < (int) (fs * 0.8) ? 1.0f : 0.0f;
            for (auto& v : voices)
            {
                if (! v.active) continue;
                const float g = layerGain[(size_t) v.layer];
                if (g <= 0.0001f && v.rel) { v.active = false; continue; }
                const double f = v.f * bendF;
                const float pl = std::sqrt (1.0f - v.pan), pr = std::sqrt (v.pan);
                for (int i = 0; i < n; ++i)
                {
                    v.t += (float) (1.0 / fs);
                    const float vib = mod > 0.01f ? (float) std::sin (tp * vibPh) * mod * 0.006f : 0.0f;
                    const double ff = f * (1.0 + vib);
                    float s = 0;
                    switch (v.inst)
                    {
                        case iPiano:
                        {
                            const float dec = (float) std::exp (-1.0 / (fs * juce::jlimit (0.8, 6.0, 5.5 - (v.note - 40) * 0.07)));
                            if (v.rel) v.env *= (float) std::exp (-1.0 / (fs * 0.18)); else { v.env = juce::jmin (1.0f, v.env + 0.02f); v.env *= dec; }
                            const double B = 0.00035;
                            float acc = 0;
                            for (int k = 0; k < 6; ++k)
                            {
                                const double fk = ff * (k + 1) * std::sqrt (1.0 + B * (k + 1) * (k + 1));
                                if (fk > fs * 0.45) break;
                                v.ph[k] += fk / fs; if (v.ph[k] > 1) v.ph[k] -= 1;
                                const float amp = (k == 0 ? 1.0f : 0.55f / (float) (k + 0.6f)) * (float) std::exp (-v.t * (k * 1.4f) * (0.5f + (1 - v.vel)));
                                acc += (float) std::sin (tp * v.ph[k]) * amp;
                            }
                            v.hammer *= 0.985f;
                            s = (acc * 0.55f + (rnd.nextFloat() * 2 - 1) * v.hammer * 0.12f * v.vel) * v.env * (0.35f + 0.65f * v.vel);
                            break;
                        }
                        case iRhodes: case iWurli:
                        {
                            const bool wur = v.inst == iWurli;
                            const float decay = (float) std::exp (-1.0 / (fs * (wur ? 1.8 : 2.8)));
                            if (v.rel) v.env *= (float) std::exp (-1.0 / (fs * 0.25)); else { v.env = juce::jmin (1.0f, v.env + 0.006f); if (v.env >= 0.999f) v.env = 0.999f; v.env *= decay; }
                            v.idx = (wur ? 0.9f : 0.35f) + (v.idx - (wur ? 0.9f : 0.35f)) * (float) std::exp (-1.0 / (fs * 0.4)); v.tine *= (float) std::exp (-1.0 / (fs * 0.05));
                            v.pm += ff / fs; if (v.pm > 1) v.pm -= 1;
                            v.pt += ff * 14.0 / fs; if (v.pt > 1) v.pt -= 1;
                            const double m = std::sin (tp * v.pm) * v.idx * (wur ? 1.6 : 1.0);
                            v.ph[0] += ff / fs; if (v.ph[0] > 1) v.ph[0] -= 1;
                            float x = (float) std::sin (tp * v.ph[0] + m) + (wur ? 0.0f : v.tine * (float) std::sin (tp * v.pt));
                            if (wur) x = std::tanh (x * 1.6f + 0.25f) - 0.24f;
                            const float trem = 1.0f - (wur ? 0.18f : 0.07f) * (float) (0.5 + 0.5 * std::sin (tp * tremPh));
                            s = x * v.env * v.vel * trem * 0.7f;
                            break;
                        }
                        case iGuitar: case iUpright:
                        {
                            // Karplus-Strong con cuerpo
                            const int a = v.ksPos, b = (v.ksPos + 1) % v.ksLen;
                            const float y = v.ks[(size_t) a] * (1 - v.ksFrac) + v.ks[(size_t) b] * v.ksFrac;
                            const float fb = 0.5f * (v.ks[(size_t) a] + v.ks[(size_t) b]);
                            const float keep = v.rel ? (v.inst == iUpright ? 0.97f : 0.985f) : (v.inst == iUpright ? 0.9965f : 0.9985f);
                            v.ks[(size_t) a] = (fb * v.ksDamp + v.ks[(size_t) a] * (1 - v.ksDamp)) * keep;
                            v.ksPos = b;
                            v.bodyA += (y - v.bodyA) * (v.inst == iUpright ? 0.18f : 0.45f);
                            s = v.bodyA * (v.inst == iUpright ? 1.25f : 0.9f);
                            if (v.inst == iUpright) { v.hammer *= 0.996f; s += (float) std::sin (tp * v.t * 70.0) * v.hammer * 0.25f * v.vel; }
                            v.env = std::abs (s) > 0.0004f || v.t < 0.05f ? 1.0f : v.env * 0.999f;
                            if (v.t > 6.0f) v.env = 0;
                            break;
                        }
                        case iStrings: case iPad:
                        {
                            const bool pad = v.inst == iPad;
                            const float att = (float) (1.0 / (fs * (pad ? 0.9 : 0.28))), rl = (float) std::exp (-1.0 / (fs * (pad ? 1.3 : 0.55)));
                            if (v.rel) v.env *= rl; else v.env = juce::jmin (0.9f, v.env + att);
                            float acc = 0; const double det[3] = { 0.996, 1.0, 1.0045 };
                            const float dvib = juce::jmin (1.0f, v.t * 1.2f) * 0.003f * (float) std::sin (tp * vibPh * 0.95);
                            for (int k = 0; k < 3; ++k)
                            {
                                const float dt = (float) (ff * det[k] * (1 + dvib) / fs);
                                float ph = (float) v.ph[k]; acc += zf::sawBlep (ph, dt); v.ph[k] = ph;
                            }
                            v.filt.set (fs, pad ? 900 + 700 * v.vel : 1800 + 2400 * v.vel, 0.7f);
                            s = v.filt.lp (acc * 0.28f) * v.env * (0.5f + 0.5f * v.vel);
                            break;
                        }
                        case iOrgan:
                        {
                            if (v.rel) v.env *= (float) std::exp (-1.0 / (fs * 0.06)); else v.env = juce::jmin (0.8f, v.env + 0.01f);
                            static const double mult[5] = { 0.5, 1.0, 1.5, 2.0, 4.0 }; static const float amp[5] = { 0.55f, 1.0f, 0.45f, 0.6f, 0.25f };
                            float acc = 0; const double les = 1.0 + 0.0025 * std::sin (tp * lesPh);
                            for (int k = 0; k < 5; ++k) { v.ph[k] += ff * mult[k] * les / fs; if (v.ph[k] > 1) v.ph[k] -= 1; acc += (float) std::sin (tp * v.ph[k]) * amp[k]; }
                            v.hammer *= 0.97f;
                            s = (acc * 0.28f + (rnd.nextFloat() * 2 - 1) * v.hammer * 0.05f) * v.env * (0.6f + 0.4f * v.vel);
                            break;
                        }
                        case iSoftLead:
                        {
                            if (v.rel) v.env *= (float) std::exp (-1.0 / (fs * 0.22)); else v.env = juce::jmin (0.85f, v.env + 0.0025f);
                            const float lv = juce::jmax (0.0f, v.t - 0.35f) * 0.6f; const double fv = ff * (1.0 + juce::jmin (1.0f, lv) * 0.004 * std::sin (tp * vibPh));
                            v.ph[0] += fv / fs; if (v.ph[0] > 1) v.ph[0] -= 1;
                            const float tri = 1.0f - 4.0f * std::abs ((float) v.ph[0] - 0.5f);
                            const float sn = (float) std::sin (tp * v.ph[0]);
                            v.filt.set (fs, 2600, 0.6f);
                            s = v.filt.lp (sn * 0.7f + tri * 0.35f) * v.env * (0.5f + 0.5f * v.vel);
                            break;
                        }
                        case iEBass:
                        {
                            if (v.rel) v.env *= (float) std::exp (-1.0 / (fs * 0.07)); else { v.env = juce::jmin (1.0f, v.env + 0.05f); v.env *= (float) std::exp (-1.0 / (fs * 3.0)); }
                            v.cut *= (float) std::exp (-1.0 / (fs * 0.18));
                            float ph = (float) v.ph[0]; const float sw = zf::sawBlep (ph, (float) (ff / fs)); v.ph[0] = ph;
                            v.ph[1] += ff / fs; if (v.ph[1] > 1) v.ph[1] -= 1;
                            v.filt.set (fs, 220 + 1600 * v.cut * v.vel, 0.9f);
                            s = (v.filt.lp (sw) * 0.6f + (float) std::sin (tp * v.ph[1]) * 0.6f) * v.env * (0.55f + 0.45f * v.vel);
                            break;
                        }
                        case iSub: default:
                        {
                            if (v.rel) v.env *= (float) std::exp (-1.0 / (fs * 0.1)); else v.env = juce::jmin (1.0f, v.env + 0.01f);
                            v.ph[0] += ff / fs; if (v.ph[0] > 1) v.ph[0] -= 1;
                            s = std::tanh ((float) std::sin (tp * v.ph[0]) * 1.4f) * v.env * (0.6f + 0.4f * v.vel) * 0.8f;
                            break;
                        }
                    }
                    s *= g;
                    L[i] += s * pl; R[i] += s * pr;
                    if (v.env < 0.00002f && (v.rel || v.t > 0.2f)) { v.active = false; break; }
                }
            }
            // LFOs globales
            vibPh += 5.2 * n / fs; if (vibPh > 1) vibPh -= 1;
            tremPh += 4.8 * n / fs; if (tremPh > 1) tremPh -= 1;
            lesPh += 6.3 * n / fs; if (lesPh > 1) lesPh -= 1;
            if (idle > (int) (fs * 6.0)) { for (int i = 0; i < n; ++i) { L[i] = 0; R[i] = 0; } return; }   // 6 s sin notas: silencio absoluto
            texture (L, R, n);
        }

    private:
        double fs = 48000; juce::Random rnd { 4242 }; juce::uint32 counter = 0;
        std::array<V, NV> voices;
        double vibPh = 0, tremPh = 0, lesPh = 0, wowPh = 0, flutPh = 0;
        std::vector<float> tapeBuf[2]; int tapeW = 0; float satLp[2] {};
        std::vector<float> fdn[4]; int fdnPos[4] {}; float fdnLp[4] {}; float crackle = 0, hissLp = 0;

        void texture (float* L, float* R, int n)
        {
            const double tp = juce::MathConstants<double>::twoPi;
            static const int lens[4] = { 1427, 1913, 2333, 2851 };
            for (int i = 0; i < n; ++i)
            {
                float x[2] = { L[i], R[i] };
                // saturacion (tibia, cinta)
                if (sat > 0.001f)
                    for (int c = 0; c < 2; ++c)
                    {
                        const float d = 1.0f + sat * 5.0f;
                        const float bias = 0.04f * sat; const float y = (std::tanh (x[c] * d + bias) - std::tanh (bias)) / std::tanh (d);   // sin offset de continua
                        x[c] = x[c] + (y - x[c]) * juce::jmin (1.0f, sat * 1.3f);
                    }
                // cinta: wow & flutter + paso bajo
                if (tape > 0.001f && ! tapeBuf[0].empty())
                {
                    wowPh += 0.55 / fs; if (wowPh > 1) wowPh -= 1; flutPh += 7.0 / fs; if (flutPh > 1) flutPh -= 1;
                    const int N = (int) tapeBuf[0].size();
                    const double d = fs * (0.006 + tape * (0.0012 * std::sin (tp * wowPh) + 0.0002 * std::sin (tp * flutPh)));
                    for (int c = 0; c < 2; ++c)
                    {
                        tapeBuf[c][(size_t) tapeW] = x[c];
                        double rp = tapeW - d; while (rp < 0) rp += N;
                        const int a = (int) rp, b = (a + 1) % N; const float fr = (float) (rp - a);
                        const float y = tapeBuf[c][(size_t) a] * (1 - fr) + tapeBuf[c][(size_t) b] * fr;
                        satLp[c] += (y - satLp[c]) * (0.55f - tape * 0.3f);
                        x[c] = x[c] + (satLp[c] - x[c]) * juce::jmin (1.0f, tape * 1.5f);
                    }
                    tapeW = (tapeW + 1) % N;
                }
                // vinilo: crujidos + soplido
                if (vinyl > 0.001f)
                {
                    if (rnd.nextFloat() < 0.00012f * (0.4f + vinyl)) crackle = (rnd.nextFloat() * 0.5f + 0.5f) * (rnd.nextBool() ? 1 : -1);
                    crackle *= 0.82f;
                    hissLp += ((rnd.nextFloat() * 2 - 1) - hissLp) * 0.25f;
                    noiseGate += (gateTarget - noiseGate) * 0.0004f;
                    const float v = (crackle * 0.35f + hissLp * 0.012f) * vinyl * noiseGate;
                    x[0] += v; x[1] += v * 0.9f;
                }
                // sala: FDN de 4 lineas
                if (room > 0.001f && ! fdn[0].empty())
                {
                    float o[4];
                    for (int k = 0; k < 4; ++k) { const int N = (int) fdn[k].size(); int rp = fdnPos[k] - lens[k]; while (rp < 0) rp += N; o[k] = fdn[k][(size_t) rp]; }
                    const float h = 0.5f;
                    const float m[4] = { h * (o[0] + o[1] + o[2] + o[3]), h * (o[0] - o[1] + o[2] - o[3]), h * (o[0] + o[1] - o[2] - o[3]), h * (o[0] - o[1] - o[2] + o[3]) };
                    const float fb = 0.62f + room * 0.25f;
                    for (int k = 0; k < 4; ++k)
                    {
                        fdnLp[k] += (m[k] - fdnLp[k]) * 0.45f;
                        const int N = (int) fdn[k].size();
                        fdn[k][(size_t) fdnPos[k]] = (k < 2 ? x[0] : x[1]) * 0.35f + fdnLp[k] * fb;
                        fdnPos[k] = (fdnPos[k] + 1) % N;
                    }
                    x[0] += (o[0] + o[2]) * room * 0.45f; x[1] += (o[1] + o[3]) * room * 0.45f;
                }
                // salida protegida
                L[i] = std::tanh (x[0] * master * 0.9f) * 0.98f; R[i] = std::tanh (x[1] * master * 0.9f) * 0.98f;
            }
        }
    };
}
