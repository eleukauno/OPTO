#pragma once
#include "Params.h"
#include <juce_dsp/juce_dsp.h>

// =====================================================================================
//  HUSTLE ABYSS — rack de 15 efectos en serie (el orden se cambia arrastrando en la interfaz)
//  Cada uno: encendido, mezcla (wet/dry) y nivel de salida. Apagado no gasta CPU.
// =====================================================================================
namespace ab
{
    struct FxParams
    {
        bool on[numFx] {}; float mix[numFx] {}, out[numFx] {};
        float distDrive = 0, distTone = 5000, satAmount = 0, tapeDrive = 0, tapeWow = 0, bits = 10, down = 4,
              chRate = 0.6f, chDepth = 0.4f, phRate = 0.3f, phDepth = 0.6f, phFb = 0.4f, flRate = 0.2f, flDepth = 0.5f, flFb = 0.45f,
              dlyBeats = 0.75f, dlyFb = 0.35f, dlyTone = 4500, ppBeats = 0.5f, ppFb = 0.4f, rvSize = 0.7f, rvDamp = 0.45f,
              width = 1.3f, eqLow = 0, eqMid = 0, eqMidF = 900, eqHigh = 0, compThr = -14, compRatio = 3, trAtk = 0.2f, trSus = 0;
        double bpm = 120;
    };

    class FxRack
    {
    public:
        std::array<int, numFx> order;
        FxRack() { for (int i = 0; i < numFx; ++i) order[(size_t) i] = i; }

        void prepare (double sampleRate, int maxBlock)
        {
            fs = sampleRate;
            const int maxDelay = (int) (fs * 4.5) + 4;
            for (auto& d : dly) d.assign ((size_t) maxDelay, 0.0f);
            for (auto& d : pp) d.assign ((size_t) maxDelay, 0.0f);
            for (auto& d : modDl) d.assign ((size_t) (fs * 0.06) + 4, 0.0f);
            for (auto& d : flDl) d.assign ((size_t) (fs * 0.02) + 4, 0.0f);
            for (auto& d : tapeDl) d.assign ((size_t) (fs * 0.03) + 4, 0.0f);
            dw = 0; ppw = 0; mw = 0; tw = 0; fw = 0;
            verb.setSampleRate (fs);
            juce::dsp::ProcessSpec spec { fs, (juce::uint32) juce::jmax (16, maxBlock), 2 };
            conv.prepare (spec);
            tmp.setSize (2, juce::jmax (16, maxBlock));
            wet.setSize (2, juce::jmax (16, maxBlock));
            reset();
            loadIR (irIndex, true);
        }
        void reset()
        {
            for (auto& d : dly) std::fill (d.begin(), d.end(), 0.0f);
            for (auto& d : pp) std::fill (d.begin(), d.end(), 0.0f);
            for (auto& d : modDl) std::fill (d.begin(), d.end(), 0.0f);
            for (auto& d : flDl) std::fill (d.begin(), d.end(), 0.0f);
            for (auto& d : tapeDl) std::fill (d.begin(), d.end(), 0.0f);
            verb.reset(); conv.reset();
            for (auto& a : ap) for (auto& x : a) x = 0;
            env = 0; envF = envS = 0; crushHold[0] = crushHold[1] = 0; crushCount = 0;
            for (auto& z : lp) z = 0;
            for (auto& b : eqs) for (auto& x : b) x.z1 = x.z2 = 0;
        }

        // carga una respuesta de impulso generada (llamar desde la interfaz o prepare, nunca desde el audio)
        void loadIR (int idx, bool force = false)
        {
            if (idx == irIndex && ! force) return;
            irIndex = idx;
            conv.loadImpulseResponse (makeIR (idx, fs), fs, juce::dsp::Convolution::Stereo::yes, juce::dsp::Convolution::Trim::no, juce::dsp::Convolution::Normalise::yes);
        }
        int currentIR() const { return irIndex; }

        void process (juce::AudioBuffer<float>& b, int n, const FxParams& p, const float* sendD[2], const float* sendR[2])
        {
            auto* L = b.getWritePointer (0); auto* R = b.getWritePointer (1);
            for (int k = 0; k < numFx; ++k)
            {
                const int f = order[(size_t) k];
                if (! p.on[f]) continue;
                const float mix = p.mix[f], og = juce::Decibels::decibelsToGain (p.out[f]);
                float* WL = wet.getWritePointer (0); float* WR = wet.getWritePointer (1);
                for (int i = 0; i < n; ++i) { WL[i] = L[i]; WR[i] = R[i]; }
                switch (f)
                {
                    case 0: distortion (WL, WR, n, p); break;
                    case 1: saturation (WL, WR, n, p); break;
                    case 2: tape (WL, WR, n, p); break;
                    case 3: crusher (WL, WR, n, p); break;
                    case 4: chorus (WL, WR, n, p); break;
                    case 5: phaser (WL, WR, n, p); break;
                    case 6: flanger (WL, WR, n, p); break;
                    case 7: delay (WL, WR, n, p, mix, sendD); break;
                    case 8: pingpong (WL, WR, n, p); break;
                    case 9: reverb (WL, WR, n, p, mix, sendR); break;
                    case 10: convolution (WL, WR, n); break;
                    case 11: widthFx (WL, WR, n, p); break;
                    case 12: eq (WL, WR, n, p); break;
                    case 13: comp (WL, WR, n, p); break;
                    case 14: transient (WL, WR, n, p); break;
                    default: break;
                }
                if (f == 7 || f == 9)
                {
                    // delay y reverb: la mezcla ya se aplico adentro (asi tambien funcionan como envios)
                    for (int i = 0; i < n; ++i) { L[i] = (L[i] + WL[i]) * og; R[i] = (R[i] + WR[i]) * og; }
                }
                else
                    for (int i = 0; i < n; ++i) { L[i] = (L[i] + (WL[i] - L[i]) * mix) * og; R[i] = (R[i] + (WR[i] - R[i]) * mix) * og; }
            }
        }

    private:
        double fs = 48000;
        std::array<std::vector<float>, 2> dly, pp, modDl, tapeDl, flDl;
        int dw = 0, ppw = 0, mw = 0, tw = 0, fw = 0;
        double lfo[6] {};
        float ap[2][6] {};
        float apLast[2] {};
        float lp[8] {};
        float env = 0, envF = 0, envS = 0;
        float crushHold[2] {}; int crushCount = 0;
        juce::Reverb verb;
        juce::dsp::Convolution conv;
        int irIndex = 0;
        juce::AudioBuffer<float> tmp, wet;
        struct BQ { float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0; inline float p (float x) { const float y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; } };
        BQ eqs[3][2];
        float lastEq[4] { -99, -99, -99, -99 };

        static float readFrac (const std::vector<float>& d, int w, double delaySamples)
        {
            const int N = (int) d.size();
            double rp = w - delaySamples; while (rp < 0) rp += N;
            int i0 = (int) rp; const float fr = (float) (rp - i0); if (i0 >= N) i0 -= N;
            const int i1 = (i0 + 1) % N;
            return d[(size_t) i0] + (d[(size_t) i1] - d[(size_t) i0]) * fr;
        }

        void distortion (float* L, float* R, int n, const FxParams& p)
        {
            const float g = 1.0f + p.distDrive * 30.0f, comp = 1.0f / std::pow (g, 0.6f);
            const float a = (float) (1.0 - std::exp (-juce::MathConstants<double>::twoPi * p.distTone / fs));
            for (int i = 0; i < n; ++i)
            {
                float x = std::tanh (L[i] * g + 0.15f * L[i] * L[i] * g) * comp, y = std::tanh (R[i] * g + 0.15f * R[i] * R[i] * g) * comp;
                lp[0] += a * (x - lp[0]); lp[1] += a * (y - lp[1]);
                L[i] = lp[0]; R[i] = lp[1];
            }
        }
        void saturation (float* L, float* R, int n, const FxParams& p)
        {
            const float g = 1.0f + p.satAmount * 6.0f;
            for (int i = 0; i < n; ++i) { const float x = L[i] * g, y = R[i] * g; L[i] = x / (1.0f + std::abs (x)) * 1.2f / std::sqrt (g); R[i] = y / (1.0f + std::abs (y)) * 1.2f / std::sqrt (g); }
        }
        void tape (float* L, float* R, int n, const FxParams& p)
        {
            const float g = 1.0f + p.tapeDrive * 4.0f;
            const float a = (float) (1.0 - std::exp (-juce::MathConstants<double>::twoPi * (14000.0 - p.tapeDrive * 8000.0) / fs));
            const int N = (int) tapeDl[0].size();
            for (int i = 0; i < n; ++i)
            {
                lfo[0] += 0.55 / fs; lfo[1] += 6.3 / fs; if (lfo[0] > 1) lfo[0] -= 1; if (lfo[1] > 1) lfo[1] -= 1;
                const double d = (0.004 + p.tapeWow * (0.0025 * std::sin (juce::MathConstants<double>::twoPi * lfo[0]) + 0.0004 * std::sin (juce::MathConstants<double>::twoPi * lfo[1]))) * fs;
                tapeDl[0][(size_t) tw] = std::tanh (L[i] * g) / std::sqrt (g); tapeDl[1][(size_t) tw] = std::tanh (R[i] * g) / std::sqrt (g);
                float x = readFrac (tapeDl[0], tw, d), y = readFrac (tapeDl[1], tw, d);
                lp[2] += a * (x - lp[2]); lp[3] += a * (y - lp[3]);
                L[i] = lp[2]; R[i] = lp[3];
                if (++tw >= N) tw = 0;
            }
        }
        void crusher (float* L, float* R, int n, const FxParams& p)
        {
            const float q = std::pow (2.0f, p.bits - 1.0f); const int hold = juce::jmax (1, (int) p.down);
            for (int i = 0; i < n; ++i)
            {
                if (crushCount++ % hold == 0) { crushHold[0] = std::round (L[i] * q) / q; crushHold[1] = std::round (R[i] * q) / q; }
                L[i] = crushHold[0]; R[i] = crushHold[1];
            }
        }
        void chorus (float* L, float* R, int n, const FxParams& p)
        {
            const int N = (int) modDl[0].size();
            for (int i = 0; i < n; ++i)
            {
                lfo[2] += p.chRate / fs; if (lfo[2] > 1) lfo[2] -= 1;
                const double s = std::sin (juce::MathConstants<double>::twoPi * lfo[2]);
                const double dL = (0.012 + 0.008 * p.chDepth * s) * fs, dR = (0.012 - 0.008 * p.chDepth * s) * fs;
                modDl[0][(size_t) mw] = L[i]; modDl[1][(size_t) mw] = R[i];
                const float a = readFrac (modDl[0], mw, dL), b = readFrac (modDl[1], mw, dR);
                L[i] = a; R[i] = b;
                if (++mw >= N) mw = 0;
            }
        }
        void phaser (float* L, float* R, int n, const FxParams& p)
        {
            for (int i = 0; i < n; ++i)
            {
                lfo[3] += p.phRate / fs; if (lfo[3] > 1) lfo[3] -= 1;
                const double m = 0.5 + 0.5 * std::sin (juce::MathConstants<double>::twoPi * lfo[3]);
                const double fc = 200.0 * std::pow (2.0, m * p.phDepth * 5.0);
                const float c = (float) ((std::tan (juce::MathConstants<double>::pi * fc / fs) - 1) / (std::tan (juce::MathConstants<double>::pi * fc / fs) + 1));
                float* io[2] = { &L[i], &R[i] };
                for (int ch = 0; ch < 2; ++ch)
                {
                    float x = *io[ch] + apLast[ch] * p.phFb;
                    for (int k = 0; k < 6; ++k) { const float y = c * x + ap[ch][k]; ap[ch][k] = x - c * y; x = y; }
                    apLast[ch] = x; *io[ch] = x;
                }
            }
        }
        void flanger (float* L, float* R, int n, const FxParams& p)
        {
            const int N = (int) flDl[0].size();
            for (int i = 0; i < n; ++i)
            {
                lfo[4] += p.flRate / fs; if (lfo[4] > 1) lfo[4] -= 1;
                const double s = 0.5 + 0.5 * std::sin (juce::MathConstants<double>::twoPi * lfo[4]);
                const double d = (0.0005 + 0.005 * p.flDepth * s) * fs;
                const float a = readFrac (flDl[0], fw, d), b = readFrac (flDl[1], fw, d);
                flDl[0][(size_t) fw] = L[i] + a * p.flFb; flDl[1][(size_t) fw] = R[i] + b * p.flFb;
                L[i] = a; R[i] = b;
                if (++fw >= N) fw = 0;
            }
        }
        void delay (float* L, float* R, int n, const FxParams& p, float mix, const float* send[2])
        {
            const int N = (int) dly[0].size();
            const double d = juce::jlimit (16.0, N - 8.0, p.dlyBeats * 60.0 / p.bpm * fs);
            const double dR = juce::jlimit (16.0, N - 8.0, d * 1.012);
            const float a = (float) (1.0 - std::exp (-juce::MathConstants<double>::twoPi * p.dlyTone / fs));
            for (int i = 0; i < n; ++i)
            {
                const float inL = L[i] * mix + (send ? send[0][i] : 0.0f), inR = R[i] * mix + (send ? send[1][i] : 0.0f);
                float x = readFrac (dly[0], dw, d), y = readFrac (dly[1], dw, dR);
                lp[4] += a * (x - lp[4]); lp[5] += a * (y - lp[5]);
                dly[0][(size_t) dw] = inL + lp[4] * p.dlyFb; dly[1][(size_t) dw] = inR + lp[5] * p.dlyFb;
                L[i] = x; R[i] = y;
                if (++dw >= N) dw = 0;
            }
        }
        void pingpong (float* L, float* R, int n, const FxParams& p)
        {
            const int N = (int) pp[0].size();
            const double d = juce::jlimit (16.0, N - 8.0, p.ppBeats * 60.0 / p.bpm * fs);
            for (int i = 0; i < n; ++i)
            {
                const float x = readFrac (pp[0], ppw, d), y = readFrac (pp[1], ppw, d);
                pp[0][(size_t) ppw] = (L[i] + R[i]) * 0.5f + y * p.ppFb;   // entra por la izquierda
                pp[1][(size_t) ppw] = x * p.ppFb;                          // y rebota a la derecha
                L[i] = x; R[i] = y;
                if (++ppw >= N) ppw = 0;
            }
        }
        void reverb (float* L, float* R, int n, const FxParams& p, float mix, const float* send[2])
        {
            juce::Reverb::Parameters rp; rp.roomSize = 0.3f + 0.69f * p.rvSize; rp.damping = p.rvDamp; rp.wetLevel = 1.0f; rp.dryLevel = 0.0f; rp.width = 1.0f;
            verb.setParameters (rp);
            for (int i = 0; i < n; ++i) { L[i] = L[i] * mix + (send ? send[0][i] : 0.0f); R[i] = R[i] * mix + (send ? send[1][i] : 0.0f); }
            verb.processStereo (L, R, n);
            for (int i = 0; i < n; ++i) { L[i] *= 0.5f; R[i] *= 0.5f; }
        }
        void convolution (float* L, float* R, int n)
        {
            float* ch[2] = { L, R };
            juce::dsp::AudioBlock<float> blk (ch, 2, (size_t) n);
            conv.process (juce::dsp::ProcessContextReplacing<float> (blk));
        }
        void widthFx (float* L, float* R, int n, const FxParams& p)
        {
            for (int i = 0; i < n; ++i) { const float m = (L[i] + R[i]) * 0.5f, s = (L[i] - R[i]) * 0.5f * p.width; L[i] = m + s; R[i] = m - s; }
        }
        void design (BQ& b, int type, double f, double gainDb, double q)
        {
            const double A = std::pow (10.0, gainDb / 40.0), w = juce::MathConstants<double>::twoPi * f / fs, c = std::cos (w), sn = std::sin (w);
            double b0, b1, b2, a0, a1, a2;
            if (type == 1)   // peak
            {
                const double al = sn / (2 * q);
                b0 = 1 + al * A; b1 = -2 * c; b2 = 1 - al * A; a0 = 1 + al / A; a1 = -2 * c; a2 = 1 - al / A;
            }
            else
            {
                const double al = sn / 2 * std::sqrt (2.0), sq = 2 * std::sqrt (A) * al;
                if (type == 0) { b0 = A * ((A + 1) - (A - 1) * c + sq); b1 = 2 * A * ((A - 1) - (A + 1) * c); b2 = A * ((A + 1) - (A - 1) * c - sq); a0 = (A + 1) + (A - 1) * c + sq; a1 = -2 * ((A - 1) + (A + 1) * c); a2 = (A + 1) + (A - 1) * c - sq; }
                else { b0 = A * ((A + 1) + (A - 1) * c + sq); b1 = -2 * A * ((A - 1) + (A + 1) * c); b2 = A * ((A + 1) + (A - 1) * c - sq); a0 = (A + 1) - (A - 1) * c + sq; a1 = 2 * ((A - 1) - (A + 1) * c); a2 = (A + 1) - (A - 1) * c - sq; }
            }
            b.b0 = (float) (b0 / a0); b.b1 = (float) (b1 / a0); b.b2 = (float) (b2 / a0); b.a1 = (float) (a1 / a0); b.a2 = (float) (a2 / a0);
        }
        void eq (float* L, float* R, int n, const FxParams& p)
        {
            if (p.eqLow != lastEq[0] || p.eqMid != lastEq[1] || p.eqMidF != lastEq[2] || p.eqHigh != lastEq[3])
            {
                for (int ch = 0; ch < 2; ++ch) { design (eqs[0][ch], 0, 120, p.eqLow, 0.7); design (eqs[1][ch], 1, p.eqMidF, p.eqMid, 0.9); design (eqs[2][ch], 2, 7500, p.eqHigh, 0.7); }
                lastEq[0] = p.eqLow; lastEq[1] = p.eqMid; lastEq[2] = p.eqMidF; lastEq[3] = p.eqHigh;
            }
            for (int i = 0; i < n; ++i)
            {
                float x = L[i], y = R[i];
                for (int k = 0; k < 3; ++k) { x = eqs[k][0].p (x); y = eqs[k][1].p (y); }
                L[i] = x; R[i] = y;
            }
        }
        void comp (float* L, float* R, int n, const FxParams& p)
        {
            const float at = (float) std::exp (-1.0 / (fs * 0.006)), rl = (float) std::exp (-1.0 / (fs * 0.15));
            const float makeup = juce::Decibels::decibelsToGain (-p.compThr * (1.0f - 1.0f / p.compRatio) * 0.5f);
            for (int i = 0; i < n; ++i)
            {
                const float x = juce::jmax (std::abs (L[i]), std::abs (R[i]));
                env = x > env ? at * env + (1 - at) * x : rl * env + (1 - rl) * x;
                const float db = juce::Decibels::gainToDecibels (env + 1e-9f);
                const float over = db - p.compThr;
                const float gr = over > 0 ? over * (1.0f - 1.0f / p.compRatio) : 0.0f;
                const float g = juce::Decibels::decibelsToGain (-gr) * makeup;
                L[i] *= g; R[i] *= g;
            }
        }
        void transient (float* L, float* R, int n, const FxParams& p)
        {
            const float kf = (float) std::exp (-1.0 / (fs * 0.002)), ks = (float) std::exp (-1.0 / (fs * 0.06));
            for (int i = 0; i < n; ++i)
            {
                const float x = std::abs (L[i]) + std::abs (R[i]);
                envF = kf * envF + (1 - kf) * x; envS = ks * envS + (1 - ks) * x;
                const float tr = juce::jlimit (0.0f, 4.0f, (envF + 1e-6f) / (envS + 1e-6f) - 1.0f);
                const float g = juce::jlimit (0.1f, 4.0f, 1.0f + p.trAtk * tr * 1.5f + p.trSus * (1.0f - juce::jmin (1.0f, tr)) * 0.6f);
                L[i] *= g; R[i] *= g;
            }
        }

        // respuestas de impulso originales (ruido decayendo y filtrado, con primeras reflexiones)
        static juce::AudioBuffer<float> makeIR (int idx, double fs)
        {
            const double lens[] = { 5.5, 1.6, 0.6, 4.0, 1.2, 2.5 };
            const int n = (int) (lens[juce::jlimit (0, 5, idx)] * fs);
            juce::AudioBuffer<float> b (2, n); b.clear();
            juce::Random r (55 + idx);
            for (int ch = 0; ch < 2; ++ch)
            {
                auto* d = b.getWritePointer (ch); float lpz = 0, lpz2 = 0;
                const double T = lens[idx] * 0.32;
                for (int i = 0; i < n; ++i)
                {
                    const double t = i / fs;
                    double e = std::exp (-t / T * 2.3);
                    if (idx == 5) e = std::pow (t / lens[idx], 2.0) * std::exp (-std::pow (t / lens[idx] - 0.8, 2) * 20);   // crece y corta
                    float x = (r.nextFloat() * 2 - 1) * (float) e;
                    if (idx == 4) x *= (float) (0.6 + 0.4 * std::sin (t * 2 * juce::MathConstants<double>::pi * 34.0) * std::exp (-t * 2));   // resorte
                    const float cut = idx == 0 ? 0.08f : idx == 1 ? 0.35f : idx == 2 ? 0.25f : idx == 3 ? 0.05f : 0.2f;
                    lpz += (cut + 0.25f * (float) std::exp (-t * 3)) * (x - lpz); lpz2 += 0.5f * (lpz - lpz2);
                    d[i] = lpz2;
                }
                // primeras reflexiones
                for (int k = 0; k < 9; ++k) { const int at = (int) ((0.008 + k * 0.011 + r.nextFloat() * 0.01) * fs * (idx == 2 ? 0.5 : 1.0)); if (at < n) d[at] += (0.5f - k * 0.04f) * (ch ? 0.9f : 1.0f); }
            }
            return b;
        }
    };
}
