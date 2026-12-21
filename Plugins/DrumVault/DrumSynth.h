#pragma once
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_dsp/juce_dsp.h>
#include "ZFSynth.h"
#include <map>
#include <mutex>
#include <set>

// =====================================================================================
//  ZF DRUMVAULT - motor de sintesis de bateria y biblioteca de sonidos originales.
//  Cada sonido de la biblioteca es una receta (tipo + caracter + genero + semilla) que el motor
//  convierte en audio la primera vez que se usa. Nada se copia de grabaciones ajenas.
// =====================================================================================
namespace dv
{
    constexpr double kRate = 48000.0;

    // tipos de instrumento que sabe sintetizar el motor
    enum Inst { iKick, iSnare, iHat, iClap, iOpenHat, iRim, iTom, iConga, iShaker, iCowbell, iWood, iMetal, iRide, iCrash, iFxRiser, iFxImpact, iFxZap, iFxNoise, iBrush, iNumInst };
    inline const juce::StringArray& instNames()
    {
        static const juce::StringArray s { "Kick", "Snare", "Hi-Hat", "Clap", "Open Hat", "Rim", "Tom", "Conga", "Shaker", "Cowbell", "Wood", "Metal Perc", "Ride", "Crash", "FX Riser", "FX Impact", "FX Zap", "FX Noise", "Brush" };
        return s;
    }
    // las 8 ranuras del mixer
    inline const juce::StringArray& slotNames() { static const juce::StringArray s { "KICK", "SNARE", "HIHAT", "CLAP", "PERC", "PERC", "FX", "OH" }; return s; }
    inline const juce::StringArray& genres()
    {
        static const juce::StringArray s { "Boom Bap", "Soul", "Jazz", "Trap", "Dark Trap", "Drill", "R&B", "New Jazz", "Afrobeat", "Reggaeton", "Lo-Fi", "Acoustic",
                                           "Electronic", "Industrial", "Experimental", "Cinematic", "Vintage Analog", "Modern Digital" };
        return s;
    }
    constexpr int kGenres = 18;

    // parametros de sintesis (todos 0..1 salvo indicado)
    struct DrumParams
    {
        int inst = iKick, genre = 0, character = 0;
        float pitch = 0.5f, attack = 0.1f, decay = 0.5f, body = 0.5f, transient = 0.5f, tone = 0.5f,
              saturation = 0.1f, distortion = 0.0f, noise = 0.2f, room = 0.1f, texture = 0.0f, dynamics = 0.5f;
        juce::uint32 seed = 1;
    };

    struct Sample
    {
        std::vector<float> L, R; double rate = kRate;
        int size() const { return (int) L.size(); }
    };

    // ------------------------------------------------------------------ utilidades
    struct Rng { juce::uint32 s; explicit Rng (juce::uint32 x) : s (x * 2654435761u + 12345u) {} float u() { s = s * 1664525u + 1013904223u; return (float) (s >> 8) / 16777216.0f; } float b() { return u() * 2.0f - 1.0f; } };
    struct OnePole { float a = 0, y = 0; void lp (double f) { a = (float) (1.0 - std::exp (-juce::MathConstants<double>::twoPi * f / kRate)); } float p (float x) { y += a * (x - y); return y; } };
    struct BQ
    {
        float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
        void bp (double f, double q) { const double w = juce::MathConstants<double>::twoPi * juce::jlimit (20.0, kRate * 0.45, f) / kRate, al = std::sin (w) / (2 * q), a0 = 1 + al;
                                       b0 = (float) (al / a0); b1 = 0; b2 = (float) (-al / a0); a1 = (float) (-2 * std::cos (w) / a0); a2 = (float) ((1 - al) / a0); }
        void hp (double f, double q) { const double w = juce::MathConstants<double>::twoPi * juce::jlimit (20.0, kRate * 0.45, f) / kRate, c = std::cos (w), al = std::sin (w) / (2 * q), a0 = 1 + al;
                                       b0 = (float) ((1 + c) / 2 / a0); b1 = (float) (-(1 + c) / a0); b2 = b0; a1 = (float) (-2 * c / a0); a2 = (float) ((1 - al) / a0); }
        void lpf (double f, double q) { const double w = juce::MathConstants<double>::twoPi * juce::jlimit (20.0, kRate * 0.45, f) / kRate, c = std::cos (w), al = std::sin (w) / (2 * q), a0 = 1 + al;
                                        b0 = (float) ((1 - c) / 2 / a0); b1 = (float) ((1 - c) / a0); b2 = b0; a1 = (float) (-2 * c / a0); a2 = (float) ((1 - al) / a0); }
        float p (float x) { const float y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; }
    };
    inline float sat (float x, float d) { if (d <= 0.001f) return x; const float g = 1.0f + d * 6.0f; return std::tanh (x * g) / std::tanh (g) ; }

    // ------------------------------------------------------------------ sintesis
    inline Sample render (const DrumParams& P)
    {
        Rng r (P.seed);
        const int inst = P.inst;
        // duracion segun tipo y decay
        float len = 0.6f;
        switch (inst)
        {
            case iKick: len = 0.25f + P.decay * 1.6f; break;
            case iSnare: case iClap: len = 0.2f + P.decay * 0.9f; break;
            case iHat: case iShaker: len = 0.05f + P.decay * 0.35f; break;
            case iOpenHat: len = 0.3f + P.decay * 1.4f; break;
            case iRide: case iCrash: len = 1.2f + P.decay * 3.0f; break;
            case iFxRiser: case iFxNoise: len = 1.0f + P.decay * 3.0f; break;
            case iFxImpact: len = 1.0f + P.decay * 2.5f; break;
            case iTom: case iConga: len = 0.25f + P.decay * 1.0f; break;
            default: len = 0.12f + P.decay * 0.7f; break;
        }
        len += P.room * 0.5f;
        const int N = (int) (len * kRate);
        Sample s; s.L.assign ((size_t) N, 0.0f); s.R.assign ((size_t) N, 0.0f);
        std::vector<float> x ((size_t) N, 0.0f);
        const float inv = 1.0f / (float) kRate;
        const float atk = 0.0005f + P.attack * P.attack * 0.03f;
        auto aenv = [&] (float t, float tau) { const float a = t < atk ? t / atk : 1.0f; return a * std::exp (-t / juce::jmax (0.001f, tau)); };
        float noiseState = 0;

        switch (inst)
        {
            case iKick:
            {
                const float f0 = 32.0f + P.pitch * 48.0f;                 // fundamental 32..80 Hz
                const float sweep = 1.5f + P.transient * 5.0f + r.u();     // cuanto arriba arranca
                const float sweepT = 0.012f + (1.0f - P.transient) * 0.06f + P.body * 0.02f;
                const float tau = 0.08f + P.decay * 0.9f;
                double ph = 0; float clickLp = 0;
                const int clickType = (int) (r.u() * 3.0f);
                for (int i = 0; i < N; ++i)
                {
                    const float t = i * inv;
                    const float f = f0 * (1.0f + (sweep - 1.0f) * std::exp (-t / sweepT));
                    ph += f * inv;
                    float y = std::sin ((float) (juce::MathConstants<double>::twoPi * ph));
                    y += P.body * 0.35f * std::sin ((float) (juce::MathConstants<double>::twoPi * ph * 2.0)) * std::exp (-t / (tau * 0.3f));
                    y *= aenv (t, tau);
                    // click / beater
                    float cl = 0;
                    if (t < 0.02f)
                    {
                        const float nz = r.b();
                        clickLp += (0.15f + 0.6f * P.tone) * (nz - clickLp);
                        cl = (clickType == 0 ? clickLp : clickType == 1 ? std::sin (t * 2.0f * 3.1416f * (1800.0f + 2500.0f * P.tone)) : nz) * std::exp (-t / (0.002f + 0.004f * (1.0f - P.transient)));
                    }
                    x[(size_t) i] = y + cl * P.transient * 0.6f;
                }
                break;
            }
            case iSnare: case iBrush:
            {
                const float f0 = 150.0f + P.pitch * 170.0f;
                const float tauT = 0.03f + P.body * 0.15f, tauN = 0.06f + P.decay * 0.45f;
                double p1 = 0, p2 = 0;
                BQ bp1, hp; bp1.bp (2500.0 + P.tone * 5500.0, 0.7); hp.hp (900.0 + P.tone * 1500.0, 0.7);
                const float wire = inst == iBrush ? 1.0f : (0.4f + P.noise * 0.6f);
                for (int i = 0; i < N; ++i)
                {
                    const float t = i * inv;
                    const float f = f0 * (1.0f + 0.6f * std::exp (-t / 0.008f));
                    p1 += f * inv; p2 += f * 1.62 * inv;
                    float tone = (std::sin ((float) (6.2831853 * p1)) + 0.45f * std::sin ((float) (6.2831853 * p2))) * aenv (t, tauT);
                    float nz = r.b();
                    float n = hp.p (bp1.p (nz) * 2.0f + nz * 0.3f) * (inst == iBrush ? (1.0f - std::exp (-t / 0.015f)) * std::exp (-t / tauN) : aenv (t, tauN));
                    x[(size_t) i] = (inst == iBrush ? 0.1f : 0.8f) * tone * (0.3f + P.body) + n * wire * 1.2f;
                }
                break;
            }
            case iClap:
            {
                BQ bp; bp.bp (900.0 + P.tone * 1800.0, 0.9 + P.body);
                const int bursts = 3 + (int) (r.u() * 3.0f);
                const float gap = 0.006f + r.u() * 0.008f;
                const float tau = 0.05f + P.decay * 0.5f;
                for (int i = 0; i < N; ++i)
                {
                    const float t = i * inv;
                    float e = 0;
                    for (int b = 0; b < bursts; ++b) { const float tb = t - b * gap * (1.0f + 0.3f * (b % 2)); if (tb >= 0) e = juce::jmax (e, std::exp (-tb / 0.004f) * (b == bursts - 1 ? 0.0f : 0.8f)); }
                    const float tl = t - (bursts - 1) * gap; if (tl >= 0) e = juce::jmax (e, std::exp (-tl / tau));
                    x[(size_t) i] = bp.p (r.b()) * e * 2.2f;
                }
                break;
            }
            case iHat: case iOpenHat: case iRide: case iCrash: case iMetal: case iCowbell:
            {
                // 6 osciladores cuadrados inharmonicos (estilo 808) + ruido, filtrados
                static const float ratios[6] = { 1.0f, 1.304f, 1.465f, 1.627f, 1.855f, 2.181f };
                const float base = inst == iCowbell ? 540.0f + P.pitch * 300.0f : (inst == iMetal ? 300.0f + P.pitch * 900.0f : 280.0f + P.pitch * 260.0f);
                double ph[6] {};
                float detune[6]; for (auto& d : detune) d = 1.0f + r.b() * 0.03f;
                BQ hp, bp, hp2; hp.hp (inst == iCowbell ? 400.0 : (5500.0 + P.tone * 3500.0), 0.7); bp.bp (inst == iCowbell ? 800.0 + P.pitch * 300.0 : 8000.0 + P.tone * 3000.0, inst == iCowbell ? 2.0 : 0.6); hp2.hp (3000.0, 0.5);
                float tau = inst == iHat ? 0.015f + P.decay * 0.12f : inst == iOpenHat ? 0.15f + P.decay * 0.7f : inst == iRide ? 0.5f + P.decay * 1.6f : inst == iCrash ? 0.8f + P.decay * 1.8f : inst == iCowbell ? 0.06f + P.decay * 0.25f : 0.05f + P.decay * 0.5f;
                const int nOsc = inst == iCowbell ? 2 : 6;
                const float bell = inst == iRide ? 0.35f : 0.0f;
                double bph = 0;
                for (int i = 0; i < N; ++i)
                {
                    const float t = i * inv;
                    float sq = 0;
                    for (int k = 0; k < nOsc; ++k) { ph[k] += base * ratios[k] * detune[k] * inv * (inst == iCowbell && k == 1 ? 1.48f / ratios[1] : 1.0f); if (ph[k] >= 1) ph[k] -= 1; sq += ph[k] < 0.5 ? 1.0f : -1.0f; }
                    sq /= (float) nOsc;
                    const float nz = r.b() * P.noise;
                    float y = inst == iCowbell ? bp.p (sq) * 1.5f : hp.p (bp.p (sq + nz) * 1.4f + (sq + nz) * 0.4f);
                    if (bell > 0) { bph += (base * 3.1f) * inv; y += bell * std::sin ((float) (6.2831853 * bph)) * std::exp (-t / 0.9f) * 0.5f; }
                    if (inst == iCrash) y = hp2.p (y + r.b() * 0.4f * std::exp (-t / tau));
                    x[(size_t) i] = y * aenv (t, tau) * 1.6f;
                }
                break;
            }
            case iShaker:
            {
                BQ bp; bp.bp (5000.0 + P.tone * 5000.0, 1.0);
                const float tau = 0.03f + P.decay * 0.12f;
                const float atkS = 0.008f + P.attack * 0.04f;
                for (int i = 0; i < N; ++i)
                {
                    const float t = i * inv;
                    const float e = (t < atkS ? t / atkS : std::exp (-(t - atkS) / tau));
                    // granos: el ruido llega en pulsos como semillas
                    const float grain = 0.6f + 0.4f * (r.u() > 0.7f ? 1.0f : 0.3f);
                    x[(size_t) i] = bp.p (r.b()) * e * grain * 1.8f;
                }
                break;
            }
            case iRim: case iWood:
            {
                const float f = inst == iRim ? 1600.0f + P.pitch * 1200.0f : 500.0f + P.pitch * 1400.0f;
                const float tau = inst == iRim ? 0.008f + P.decay * 0.03f : 0.02f + P.decay * 0.08f;
                BQ bp; bp.bp (f, inst == iRim ? 6.0 : 12.0);
                double ph = 0;
                for (int i = 0; i < N; ++i)
                {
                    const float t = i * inv; ph += f * inv;
                    const float exc = i < 40 ? r.b() : 0.0f;
                    x[(size_t) i] = (bp.p (exc) * 6.0f + std::sin ((float) (6.2831853 * ph)) * 0.5f) * aenv (t, tau) + (inst == iRim ? r.b() * std::exp (-t / 0.002f) * 0.4f : 0.0f);
                }
                break;
            }
            case iTom: case iConga:
            {
                const float f0 = inst == iTom ? 70.0f + P.pitch * 180.0f : 180.0f + P.pitch * 260.0f;
                const float tau = inst == iTom ? 0.12f + P.decay * 0.6f : 0.08f + P.decay * 0.35f;
                double p1 = 0, p2 = 0;
                const float bend = inst == iTom ? 0.35f + P.transient * 0.5f : 0.15f;
                for (int i = 0; i < N; ++i)
                {
                    const float t = i * inv;
                    const float f = f0 * (1.0f + bend * std::exp (-t / 0.03f));
                    p1 += f * inv; p2 += f * (inst == iConga ? 1.59 : 1.5) * inv;
                    const float slap = inst == iConga ? r.b() * std::exp (-t / 0.004f) * P.transient : r.b() * std::exp (-t / 0.003f) * 0.3f;
                    x[(size_t) i] = (std::sin ((float) (6.2831853 * p1)) + 0.3f * P.body * std::sin ((float) (6.2831853 * p2)) * std::exp (-t / (tau * 0.4f))) * aenv (t, tau) + slap;
                }
                break;
            }
            case iFxRiser: case iFxNoise:
            {
                BQ bp; double ph = 0;
                for (int i = 0; i < N; ++i)
                {
                    const float t = i * inv, u = (float) i / (float) N;
                    const float f = inst == iFxRiser ? 300.0f + 6000.0f * u * u * (0.5f + P.tone) : 800.0f + 2500.0f * P.tone * (0.5f + 0.5f * std::sin (t * 3.0f));
                    if ((i & 15) == 0) bp.bp (f, 1.5 + P.body * 4.0);
                    ph += (60.0f + P.pitch * 400.0f) * (1.0f + 3.0f * u) * inv;
                    const float e = inst == iFxRiser ? std::pow (u, 1.5f) * (1.0f - std::exp (-(1.0f - u) * 40.0f)) : std::sin (u * 3.1416f);
                    x[(size_t) i] = (bp.p (r.b()) * 2.0f * P.noise + std::sin ((float) (6.2831853 * ph)) * (1.0f - P.noise) * 0.5f) * e;
                }
                break;
            }
            case iFxImpact:
            {
                double ph = 0; OnePole lp; lp.lp (400.0 + P.tone * 3000.0);
                for (int i = 0; i < N; ++i)
                {
                    const float t = i * inv;
                    ph += (30.0f + P.pitch * 50.0f) * (1.0f + 3.0f * std::exp (-t / 0.05f)) * inv;
                    x[(size_t) i] = (std::sin ((float) (6.2831853 * ph)) * 0.9f + lp.p (r.b()) * P.noise * 1.5f) * aenv (t, 0.3f + P.decay * 1.2f);
                }
                break;
            }
            default: // zap
            {
                double ph = 0;
                for (int i = 0; i < N; ++i)
                {
                    const float t = i * inv;
                    const float f = (200.0f + P.pitch * 3000.0f) * std::exp (-t / (0.01f + P.decay * 0.08f)) + 40.0f;
                    ph += f * inv;
                    const float y = (std::fmod ((float) ph, 1.0f) < 0.5f ? 1.0f : -1.0f) * (1.0f - P.tone) + std::sin ((float) (6.2831853 * ph)) * P.tone;
                    x[(size_t) i] = y * aenv (t, 0.05f + P.decay * 0.3f) * 0.7f;
                }
                break;
            }
        }
        juce::ignoreUnused (noiseState);

        // ---- color: saturacion, distorsion, bits/tape (textura), dinamica
        float peak = 1e-6f; for (auto v : x) peak = juce::jmax (peak, std::abs (v));
        const float norm = 0.9f / peak;
        OnePole tapeLp; tapeLp.lp (16000.0 - P.texture * 11000.0);
        const float bits = P.texture > 0.55f ? 16.0f - (P.texture - 0.55f) * 22.0f : 24.0f;
        const float q = std::pow (2.0f, juce::jlimit (4.0f, 24.0f, bits) - 1.0f);
        Rng rn (P.seed ^ 0x5bd1e995u);
        for (int i = 0; i < N; ++i)
        {
            float v = x[(size_t) i] * norm;
            v = sat (v, P.saturation);
            if (P.distortion > 0.01f) { const float g = 1.0f + P.distortion * 18.0f; v = std::tanh (v * g + 0.2f * P.distortion * v * v * g) / std::tanh (g) ; }
            if (P.texture > 0.05f)
            {
                v = tapeLp.p (v);
                if (bits < 23.0f) v = std::round (v * q) / q;
                // crackle / hiss suave
                if (rn.u() < 0.0006f * P.texture) v += rn.b() * 0.25f * P.texture;
                v += rn.b() * 0.004f * P.texture;
            }
            // dinamica: >0.5 aplasta (compresion), <0.5 deja la cola mas abierta
            const float d = P.dynamics;
            if (d > 0.5f) { const float c = (d - 0.5f) * 2.0f; v = std::copysign (std::pow (std::abs (v), 1.0f - 0.45f * c), v) * (1.0f - 0.2f * c); }
            x[(size_t) i] = v;
        }

        // ---- sala corta estereo (reflexiones tempranas + cola difusa)
        const float room = P.room;
        const int taps = 7; int dl[taps]; float gl[taps], gr[taps];
        for (int k = 0; k < taps; ++k) { dl[k] = (int) ((0.006f + 0.008f * k + r.u() * 0.006f) * (0.6f + room) * kRate); gl[k] = (0.6f - 0.07f * k) * (r.u() * 0.5f + 0.5f); gr[k] = (0.6f - 0.07f * k) * (r.u() * 0.5f + 0.5f); }
        float tailL = 0, tailR = 0; const float tailFb = 0.75f + room * 0.2f;
        std::vector<float> combL ((size_t) (0.037 * kRate)), combR ((size_t) (0.041 * kRate)); int cw = 0, cw2 = 0;
        float peak2 = 1e-6f;
        for (int i = 0; i < N; ++i)
        {
            float l = x[(size_t) i], rr = l;
            if (room > 0.01f)
            {
                float el = 0, er = 0;
                for (int k = 0; k < taps; ++k) if (i - dl[k] >= 0) { el += x[(size_t) (i - dl[k])] * gl[k]; er += x[(size_t) (i - dl[k])] * gr[k]; }
                const float cl = combL[(size_t) cw], cr = combR[(size_t) cw2];
                tailL += 0.4f * (cl - tailL); tailR += 0.4f * (cr - tailR);
                combL[(size_t) cw] = (l + el * 0.3f) * 0.3f + tailL * tailFb; combR[(size_t) cw2] = (l + er * 0.3f) * 0.3f + tailR * tailFb;
                if (++cw >= (int) combL.size()) cw = 0; if (++cw2 >= (int) combR.size()) cw2 = 0;
                l += (el * 0.35f + cl * 0.5f) * room; rr += (er * 0.35f + cr * 0.5f) * room;
            }
            s.L[(size_t) i] = l; s.R[(size_t) i] = rr;
            peak2 = juce::jmax (peak2, juce::jmax (std::abs (l), std::abs (rr)));
        }
        // fade final y normalizado a -1 dBFS
        const float g2 = 0.89f / peak2;
        const int fadeN = juce::jmin (N, (int) (0.02 * kRate));
        for (int i = 0; i < N; ++i) { const float f = i > N - fadeN ? (float) (N - i) / (float) fadeN : 1.0f; s.L[(size_t) i] *= g2 * f; s.R[(size_t) i] *= g2 * f; }
        // recorta el silencio del final
        int last = N - 1; while (last > (int) (0.05 * kRate) && std::abs (s.L[(size_t) last]) < 2e-4f && std::abs (s.R[(size_t) last]) < 2e-4f) --last;
        s.L.resize ((size_t) last + 1); s.R.resize ((size_t) last + 1);
        return s;
    }

    // ------------------------------------------------------------------ biblioteca
    struct LibEntry
    {
        int id = 0; juce::String name, genre, instrument, character, source, tempo, tags; int slot = 0;
        DrumParams params;
    };

    // caracteres por familia: cada uno mueve los parametros a otra zona (no son variaciones de una perilla)
    struct Char { const char* name; float pitch, attack, decay, body, transient, tone, sat, dist, noise, room, texture, dyn; };
    inline const std::vector<Char>& kickChars()
    {
        static const std::vector<Char> c = {
            { "Deep Sub", 0.15f, 0.1f, 0.85f, 0.3f, 0.25f, 0.3f, 0.1f, 0, 0.1f, 0, 0, 0.4f }, { "Short Punchy", 0.55f, 0.0f, 0.2f, 0.6f, 0.85f, 0.6f, 0.25f, 0, 0.2f, 0, 0, 0.7f },
            { "Long Acoustic", 0.45f, 0.05f, 0.55f, 0.7f, 0.5f, 0.4f, 0.05f, 0, 0.3f, 0.45f, 0, 0.45f }, { "Vintage Sampled", 0.4f, 0.05f, 0.4f, 0.5f, 0.55f, 0.35f, 0.3f, 0, 0.2f, 0.15f, 0.6f, 0.6f },
            { "Saturated", 0.35f, 0.0f, 0.5f, 0.6f, 0.6f, 0.5f, 0.75f, 0.1f, 0.2f, 0, 0.1f, 0.75f }, { "Soft", 0.5f, 0.25f, 0.35f, 0.4f, 0.15f, 0.2f, 0.0f, 0, 0.05f, 0.1f, 0.1f, 0.3f },
            { "Distorted", 0.3f, 0.0f, 0.6f, 0.5f, 0.7f, 0.6f, 0.5f, 0.6f, 0.2f, 0, 0, 0.8f }, { "Tight", 0.6f, 0.0f, 0.12f, 0.4f, 0.75f, 0.7f, 0.2f, 0, 0.2f, 0, 0, 0.65f },
            { "Roomy", 0.45f, 0.05f, 0.45f, 0.6f, 0.45f, 0.4f, 0.1f, 0, 0.25f, 0.75f, 0, 0.5f }, { "Analog Machine", 0.3f, 0.0f, 0.65f, 0.25f, 0.35f, 0.25f, 0.15f, 0, 0.0f, 0, 0, 0.5f } };
        return c;
    }
    inline const std::vector<Char>& snareChars()
    {
        static const std::vector<Char> c = {
            { "Dry", 0.5f, 0, 0.3f, 0.5f, 0.6f, 0.5f, 0.1f, 0, 0.6f, 0, 0, 0.6f }, { "Wide", 0.45f, 0, 0.5f, 0.4f, 0.5f, 0.6f, 0.1f, 0, 0.7f, 0.55f, 0, 0.5f },
            { "Crack", 0.65f, 0, 0.25f, 0.3f, 0.9f, 0.8f, 0.3f, 0, 0.8f, 0.1f, 0, 0.75f }, { "Warm", 0.35f, 0.05f, 0.4f, 0.7f, 0.35f, 0.3f, 0.3f, 0, 0.5f, 0.15f, 0.2f, 0.5f },
            { "Acoustic", 0.5f, 0, 0.45f, 0.6f, 0.6f, 0.55f, 0.05f, 0, 0.75f, 0.4f, 0, 0.45f }, { "Metallic", 0.8f, 0, 0.35f, 0.8f, 0.7f, 0.9f, 0.2f, 0.1f, 0.4f, 0.1f, 0, 0.6f },
            { "Vintage", 0.45f, 0, 0.35f, 0.5f, 0.5f, 0.4f, 0.35f, 0, 0.6f, 0.2f, 0.7f, 0.65f }, { "Distorted", 0.5f, 0, 0.45f, 0.5f, 0.7f, 0.6f, 0.5f, 0.55f, 0.6f, 0.1f, 0, 0.8f },
            { "Soft Ghost", 0.5f, 0.1f, 0.2f, 0.3f, 0.2f, 0.3f, 0, 0, 0.5f, 0.1f, 0.1f, 0.3f }, { "Layered", 0.4f, 0, 0.55f, 0.75f, 0.8f, 0.65f, 0.3f, 0.1f, 0.85f, 0.3f, 0, 0.7f } };
        return c;
    }
    inline const std::vector<Char>& hatChars()
    {
        static const std::vector<Char> c = {
            { "Tight", 0.6f, 0, 0.1f, 0.3f, 0.8f, 0.7f, 0.1f, 0, 0.4f, 0, 0, 0.6f }, { "Crisp", 0.75f, 0, 0.2f, 0.3f, 0.9f, 0.9f, 0.1f, 0, 0.5f, 0, 0, 0.6f },
            { "Vinyl", 0.5f, 0, 0.25f, 0.3f, 0.5f, 0.4f, 0.2f, 0, 0.6f, 0.1f, 0.75f, 0.5f }, { "Natural", 0.45f, 0.05f, 0.35f, 0.4f, 0.5f, 0.5f, 0, 0, 0.8f, 0.3f, 0, 0.4f },
            { "Dark", 0.25f, 0, 0.3f, 0.5f, 0.4f, 0.2f, 0.2f, 0, 0.5f, 0.1f, 0.1f, 0.5f }, { "Metallic", 0.9f, 0, 0.3f, 0.7f, 0.6f, 0.8f, 0.2f, 0.2f, 0.2f, 0, 0, 0.6f },
            { "Soft", 0.4f, 0.15f, 0.2f, 0.3f, 0.2f, 0.3f, 0, 0, 0.6f, 0.1f, 0.1f, 0.3f }, { "Textured", 0.5f, 0, 0.3f, 0.4f, 0.6f, 0.6f, 0.4f, 0.3f, 0.7f, 0, 0.5f, 0.6f },
            { "Analog 808", 0.35f, 0, 0.25f, 0.3f, 0.6f, 0.5f, 0.1f, 0, 0.1f, 0, 0, 0.5f }, { "Roomy", 0.5f, 0, 0.35f, 0.4f, 0.5f, 0.5f, 0, 0, 0.6f, 0.6f, 0, 0.4f } };
        return c;
    }
    inline const std::vector<Char>& genericChars()
    {
        static const std::vector<Char> c = {
            { "Dry", 0.5f, 0, 0.35f, 0.5f, 0.6f, 0.5f, 0.1f, 0, 0.4f, 0, 0, 0.55f }, { "Roomy", 0.5f, 0, 0.45f, 0.5f, 0.5f, 0.5f, 0.05f, 0, 0.4f, 0.65f, 0, 0.45f },
            { "Vintage", 0.45f, 0, 0.4f, 0.5f, 0.5f, 0.4f, 0.3f, 0, 0.4f, 0.15f, 0.65f, 0.6f }, { "Hard", 0.55f, 0, 0.35f, 0.6f, 0.85f, 0.65f, 0.4f, 0.1f, 0.5f, 0, 0, 0.75f },
            { "Dark", 0.3f, 0, 0.5f, 0.6f, 0.4f, 0.2f, 0.2f, 0, 0.4f, 0.2f, 0.1f, 0.5f }, { "Bright", 0.7f, 0, 0.3f, 0.4f, 0.7f, 0.9f, 0.1f, 0, 0.5f, 0.1f, 0, 0.55f },
            { "Distorted", 0.5f, 0, 0.45f, 0.5f, 0.7f, 0.6f, 0.5f, 0.55f, 0.5f, 0.05f, 0, 0.8f }, { "Soft", 0.45f, 0.2f, 0.35f, 0.4f, 0.2f, 0.3f, 0, 0, 0.4f, 0.15f, 0.1f, 0.3f },
            { "Organic", 0.5f, 0.05f, 0.45f, 0.65f, 0.5f, 0.45f, 0.05f, 0, 0.6f, 0.35f, 0.15f, 0.45f }, { "Digital", 0.6f, 0, 0.3f, 0.3f, 0.8f, 0.8f, 0, 0.2f, 0.3f, 0, 0, 0.6f } };
        return c;
    }
    // como colorea cada genero (sesgo sumado al caracter)
    struct GenreBias { float pitch, decay, sat, dist, room, texture, tone, transient; };
    inline const GenreBias& genreBias (int g)
    {
        static const GenreBias b[kGenres] = {
            { -0.05f, 0, 0.2f, 0, 0.05f, 0.35f, -0.1f, 0 },       // boom bap
            { 0, 0.05f, 0.1f, 0, 0.15f, 0.2f, -0.1f, -0.1f },     // soul
            { 0.05f, 0.05f, 0, 0, 0.35f, 0.1f, 0, -0.15f },       // jazz
            { -0.1f, 0.2f, 0.1f, 0, 0, 0, 0.1f, 0.1f },           // trap
            { -0.15f, 0.2f, 0.3f, 0.3f, 0.1f, 0.1f, -0.15f, 0.1f },// dark trap
            { -0.05f, 0.05f, 0.2f, 0.05f, 0, 0, 0.15f, 0.2f },    // drill
            { 0.05f, 0, 0, 0, 0.15f, 0.05f, -0.1f, -0.2f },       // r&b
            { 0, 0.1f, 0.2f, 0.25f, 0.1f, 0.3f, 0.1f, 0.1f },     // new jazz
            { 0.1f, -0.05f, 0, 0, 0.2f, 0, 0, 0 },                // afrobeat
            { 0, 0, 0.1f, 0, 0, 0, 0.1f, 0.15f },                 // reggaeton
            { -0.05f, -0.05f, 0.15f, 0, 0.1f, 0.6f, -0.25f, -0.15f },// lo-fi
            { 0.05f, 0.05f, 0, 0, 0.45f, 0, 0, 0 },               // acoustic
            { 0.05f, 0, 0, 0.05f, 0, 0, 0.2f, 0.15f },            // electronic
            { -0.1f, 0.1f, 0.4f, 0.5f, 0.2f, 0.2f, 0.1f, 0.2f },  // industrial
            { 0.1f, 0.1f, 0.2f, 0.2f, 0.25f, 0.3f, 0.2f, 0 },     // experimental
            { -0.1f, 0.3f, 0.1f, 0.05f, 0.6f, 0, -0.1f, 0.1f },   // cinematic
            { 0, 0.05f, 0.15f, 0, 0.05f, 0.25f, -0.05f, 0 },      // vintage analog
            { 0.05f, 0, 0, 0.05f, 0, 0, 0.2f, 0.2f } };           // modern digital
        return b[juce::jlimit (0, kGenres - 1, g)];
    }

    // contenido de cada genero: cuantos de cada tipo (total 112 por genero -> 2016 sonidos)
    struct Count { int inst; int n; int slot; };
    inline std::vector<Count> genreContent (int g)
    {
        // percusion y fx cambian de instrumento segun el genero
        std::vector<int> perc;
        switch (g)
        {
            case 2: perc = { iRim, iRide, iBrush, iTom, iShaker, iConga }; break;               // jazz
            case 8: perc = { iConga, iShaker, iTom, iWood, iCowbell, iRim }; break;            // afrobeat
            case 9: perc = { iTom, iConga, iRim, iShaker, iWood, iCowbell }; break;            // reggaeton
            case 11: perc = { iTom, iRim, iRide, iCrash, iShaker, iBrush }; break;             // acoustic
            case 4: case 13: case 7: perc = { iMetal, iRim, iWood, iCowbell, iMetal, iTom }; break;
            default: perc = { iRim, iShaker, iWood, iCowbell, iConga, iTom }; break;
        }
        std::vector<Count> c = { { iKick, 20, 0 }, { iSnare, 20, 1 }, { iHat, 16, 2 }, { iClap, 12, 3 }, { iOpenHat, 10, 7 } };
        for (int k = 0; k < 6; ++k) c.push_back ({ perc[(size_t) k], 3, k < 3 ? 4 : 5 });
        c.push_back ({ iCrash, 2, 5 }); c.push_back ({ iRide, 2, 5 }); c.push_back ({ iBrush, 2, 4 }); // = 112 - 10
        c.push_back ({ iFxRiser, 3, 6 }); c.push_back ({ iFxImpact, 3, 6 }); c.push_back ({ iFxZap, 2, 6 }); c.push_back ({ iFxNoise, 2, 6 });
        return c;
    }

    inline const std::vector<LibEntry>& library()
    {
        static const std::vector<LibEntry> lib = []
        {
            std::vector<LibEntry> v; v.reserve (2100);
            for (int g = 0; g < kGenres; ++g)
            {
                std::map<int, int> numbering;
                const auto& gb = genreBias (g);
                for (auto& c : genreContent (g))
                {
                    const auto& chars = c.inst == iKick ? kickChars() : c.inst == iSnare ? snareChars() : (c.inst == iHat || c.inst == iOpenHat) ? hatChars() : genericChars();
                    for (int k = 0; k < c.n; ++k)
                    {
                        LibEntry e; e.id = (int) v.size(); e.slot = c.slot;
                        const int ci = (k * 3 + g * 7) % (int) chars.size();
                        const auto& ch = chars[(size_t) ci];
                        Rng r ((juce::uint32) (g * 7919 + c.inst * 104729 + k * 31337 + 17));
                        auto j = [&r] (float base, float amt) { return juce::jlimit (0.0f, 1.0f, base + r.b() * amt); };
                        auto& p = e.params;
                        p.inst = c.inst; p.genre = g; p.character = ci; p.seed = (juce::uint32) (e.id * 2246822519u + 3266489917u);
                        p.pitch = j (ch.pitch + gb.pitch, 0.15f); p.attack = j (ch.attack, 0.05f); p.decay = j (ch.decay + gb.decay, 0.12f); p.body = j (ch.body, 0.15f);
                        p.transient = j (ch.transient + gb.transient, 0.12f); p.tone = j (ch.tone + gb.tone, 0.15f); p.saturation = j (ch.sat + gb.sat, 0.1f);
                        p.distortion = j (ch.dist + gb.dist * (ch.dist > 0 || gb.dist > 0.2f ? 1.0f : 0.0f), 0.05f); p.noise = j (ch.noise, 0.15f);
                        p.room = j (ch.room + gb.room, 0.08f); p.texture = j (ch.texture + gb.texture, 0.08f); p.dynamics = j (ch.dyn, 0.1f);
                        e.genre = genres()[g]; e.instrument = instNames()[c.inst]; e.character = ch.name;
                        e.name = e.genre + " " + e.character + " " + e.instrument + " " + juce::String (++numbering[c.inst]).paddedLeft ('0', 2);
                        e.source = p.texture > 0.45f ? "Sintesis + textura de cinta" : (p.room > 0.4f ? "Sintesis + sala" : (p.distortion > 0.3f ? "Sintesis saturada" : "Sintesis analogica"));
                        const int g0 = g;
                        e.tempo = (g0 == 3 || g0 == 4 || g0 == 5) ? "130-160 BPM" : (g0 == 0 || g0 == 10) ? "80-95 BPM" : (g0 == 9 ? "88-100 BPM" : (g0 == 8 ? "100-115 BPM" : "70-130 BPM"));
                        e.tags = e.genre.toLowerCase() + " " + e.instrument.toLowerCase() + " " + juce::String (ch.name).toLowerCase() + (p.texture > 0.4f ? " dusty lofi" : "") + (p.distortion > 0.3f ? " distorted dark" : "") + (p.room > 0.4f ? " room live" : "") + (p.decay > 0.65f ? " long" : (p.decay < 0.25f ? " short" : ""));
                        v.push_back (std::move (e));
                    }
                }
            }
            return v;
        }();
        return lib;
    }

    // ------------------------------------------------------------------ cache + hilo de carga
    // Los sonidos ya hechos nunca se liberan mientras vive el plugin: el hilo de audio usa punteros crudos.
    class SoundCache : private juce::Thread
    {
    public:
        SoundCache() : juce::Thread ("DRUMVAULT sounds") { startThread (juce::Thread::Priority::low); }
        ~SoundCache() override { stopThread (4000); }
        // key: "lib:<id>", "file:<path>", "gen:<hash>"
        const Sample* get (const juce::String& key)
        {
            std::lock_guard<std::mutex> l (m);
            auto it = done.find (key); return it != done.end() ? it->second.get() : nullptr;
        }
        void request (const juce::String& key, const DrumParams* p = nullptr)
        {
            {
                std::lock_guard<std::mutex> l (m);
                if (done.count (key) || pendingKeys.count (key)) return;
                pendingKeys.insert (key);
                Job j; j.key = key; if (p) { j.params = *p; j.hasParams = true; }
                jobs.push_back (j);
            }
            notify();
        }
        const Sample* getNow (const juce::String& key, const DrumParams* p = nullptr)
        {
            if (auto* s = get (key)) return s;
            auto smp = build (key, p);
            std::lock_guard<std::mutex> l (m);
            auto* raw = smp.get(); done[key] = std::move (smp); pendingKeys.erase (key);
            return raw;
        }
        void storeGenerated (const juce::String& key, Sample s)
        {
            std::lock_guard<std::mutex> l (m); done[key] = std::make_unique<Sample> (std::move (s));
        }
        bool busy() { std::lock_guard<std::mutex> l (m); return ! jobs.empty(); }
        static std::unique_ptr<Sample> build (const juce::String& key, const DrumParams* p)
        {
            auto out = std::make_unique<Sample>();
            if (key.startsWith ("lib:"))
            {
                const int id = key.substring (4).getIntValue();
                const auto& lib = library();
                if (juce::isPositiveAndBelow (id, (int) lib.size())) *out = render (lib[(size_t) id].params);
            }
            else if (key.startsWith ("gen:") && p != nullptr) *out = render (*p);
            else if (key.startsWith ("file:"))
            {
                juce::AudioFormatManager fm; fm.registerBasicFormats();
                std::unique_ptr<juce::AudioFormatReader> rd (fm.createReaderFor (juce::File (key.substring (5))));
                if (rd != nullptr)
                {
                    const int n = (int) std::min<juce::int64> (rd->lengthInSamples, (juce::int64) (rd->sampleRate * 30.0));
                    juce::AudioBuffer<float> b ((int) juce::jmax (1u, rd->numChannels), n);
                    rd->read (&b, 0, n, 0, true, true);
                    out->rate = rd->sampleRate; out->L.assign (b.getReadPointer (0), b.getReadPointer (0) + n);
                    const float* r = b.getReadPointer (b.getNumChannels() > 1 ? 1 : 0); out->R.assign (r, r + n);
                }
            }
            if (out->L.empty()) { out->L.assign (64, 0.0f); out->R.assign (64, 0.0f); }
            return out;
        }
    private:
        struct Job { juce::String key; DrumParams params; bool hasParams = false; };
        std::mutex m;
        std::map<juce::String, std::unique_ptr<Sample>> done;
        std::set<juce::String> pendingKeys;
        std::vector<Job> jobs;
        void run() override
        {
            while (! threadShouldExit())
            {
                wait (100);
                for (;;)
                {
                    Job j;
                    { std::lock_guard<std::mutex> l (m); if (jobs.empty()) break; j = jobs.front(); jobs.erase (jobs.begin()); }
                    auto s = build (j.key, j.hasParams ? &j.params : nullptr);
                    std::lock_guard<std::mutex> l (m); done[j.key] = std::move (s); pendingKeys.erase (j.key);
                    if (threadShouldExit()) return;
                }
            }
        }
    };

    inline bool writeWav (const Sample& s, const juce::File& f)
    {
        f.getParentDirectory().createDirectory(); f.deleteFile();
        juce::WavAudioFormat w;
        std::unique_ptr<juce::AudioFormatWriter> wr (w.createWriterFor (new juce::FileOutputStream (f), s.rate, 2, 24, {}, 0));
        if (wr == nullptr) return false;
        juce::AudioBuffer<float> b (2, s.size());
        b.copyFrom (0, 0, s.L.data(), s.size()); b.copyFrom (1, 0, s.R.data(), s.size());
        return wr->writeFromAudioSampleBuffer (b, 0, s.size());
    }
}
