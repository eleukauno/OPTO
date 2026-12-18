#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <atomic>
#include <cmath>

// =====================================================================================
//  ZF - LOUDMETER: medicion segun ITU-R BS.1770-4 / EBU R128 / EBU Tech 3341-3342
//   - filtro K (pre-filtro + RLB) calculado para cualquier frecuencia de muestreo
//   - momentaneo 400 ms, short-term 3 s, integrado con compuerta absoluta (-70) y relativa (-10 LU)
//   - LRA (10 % - 95 %, compuerta relativa -20 LU) y true peak con sobremuestreo x4
//   - todo con memoria fija: nada se reserva en el hilo de audio
// =====================================================================================
namespace lm
{
    struct Biquad
    {
        double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
        inline double p (double x) { const double y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; }
        void reset() { z1 = z2 = 0; }
    };

    inline void kWeighting (double fs, Biquad& pre, Biquad& rlb)
    {
        // coeficientes analiticos (mismos que la norma a 48 kHz, validos para cualquier fs)
        double f0 = 1681.974450955533, G = 3.999843853973347, Q = 0.7071752369554196;
        double K = std::tan (juce::MathConstants<double>::pi * f0 / fs);
        const double Vh = std::pow (10.0, G / 20.0), Vb = std::pow (Vh, 0.4996667741545416);
        double a0 = 1.0 + K / Q + K * K;
        pre.b0 = (Vh + Vb * K / Q + K * K) / a0; pre.b1 = 2.0 * (K * K - Vh) / a0; pre.b2 = (Vh - Vb * K / Q + K * K) / a0;
        pre.a1 = 2.0 * (K * K - 1.0) / a0; pre.a2 = (1.0 - K / Q + K * K) / a0;
        f0 = 38.13547087602444; Q = 0.5003270373238773;
        K = std::tan (juce::MathConstants<double>::pi * f0 / fs);
        a0 = 1.0 + K / Q + K * K;
        rlb.b0 = 1.0; rlb.b1 = -2.0; rlb.b2 = 1.0;
        rlb.a1 = 2.0 * (K * K - 1.0) / a0; rlb.a2 = (1.0 - K / Q + K * K) / a0;
    }

    // interpolador x4 (sinc con ventana de Kaiser, 12 coeficientes por fase)
    struct TruePeak
    {
        static constexpr int taps = 12, phases = 4;
        double h[phases][taps] {};
        double hist[taps] {}; int pos = 0;
        void init()
        {
            const int N = taps * phases;
            const double beta = 7.0;
            auto bessel = [] (double x) { double s = 1, t = 1; for (int k = 1; k < 25; ++k) { t *= (x / (2 * k)) * (x / (2 * k)); s += t; } return s; };
            for (int i = 0; i < N; ++i)
            {
                const double n = i - (N - 1) * 0.5;
                const double x = n / phases;
                const double sinc = std::abs (x) < 1e-12 ? 1.0 : std::sin (juce::MathConstants<double>::pi * x) / (juce::MathConstants<double>::pi * x);
                const double r = 2.0 * i / (N - 1) - 1.0;
                const double w = bessel (beta * std::sqrt (juce::jmax (0.0, 1.0 - r * r))) / bessel (beta);
                h[i % phases][i / phases] = sinc * w;
            }
            // ganancia unitaria por fase
            for (auto& ph : h) { double s = 0; for (double c : ph) s += c; if (s != 0) for (auto& c : ph) c /= s; }
            reset();
        }
        void reset() { for (auto& x : hist) x = 0; pos = 0; }
        inline double process (double x)
        {
            hist[pos] = x;
            double m = std::abs (x);
            for (int p = 0; p < phases; ++p)
            {
                double y = 0; int k = pos;
                for (int t = 0; t < taps; ++t) { y += h[p][t] * hist[k]; k = (k == 0 ? taps - 1 : k - 1); }
                m = juce::jmax (m, std::abs (y));
            }
            pos = (pos + 1) % taps;
            return m;
        }
    };

    inline double energyToLufs (double e) { return e > 1e-20 ? -0.691 + 10.0 * std::log10 (e) : -200.0; }
    inline double lufsToEnergy (double l) { return std::pow (10.0, (l + 0.691) / 10.0); }

    // ---------------------------------------------------------------- medidor completo
    class Loudness
    {
    public:
        static constexpr int histBins = 900;          // -70 .. +20 LUFS en pasos de 0.1
        static constexpr double histMin = -70.0, histStep = 0.1;
        static constexpr int historyLen = 36000;      // 1 hora de pasos de 100 ms

        // resultados (los lee la interfaz)
        std::atomic<float> momentary { -200 }, shortTerm { -200 }, integrated { -200 }, lra { 0 }, maxMomentary { -200 }, maxShort { -200 };
        std::atomic<float> tpMax { -200 }, tpL { -200 }, tpR { -200 }, tpHoldL { -200 }, tpHoldR { -200 }, samplePeak { -200 };
        std::atomic<float> correlation { 1 }, lowCorrelation { 1 }, width { 0 }, rms { -200 }, crest { 0 };
        std::atomic<double> seconds { 0 };
        std::atomic<int> overCount { 0 };
        std::atomic<int> historyCount { 0 };
        float histM[historyLen] {}, histS[historyLen] {}, histTP[historyLen] {};
        std::atomic<int> stHist[histBins] {};          // distribucion del short-term (para el grafico)
        float lraLow = -200, lraHigh = -200;           // percentiles 10 / 95

        // osciloscopio estereo
        static constexpr int scopeLen = 4096;
        float scopeL[scopeLen] {}, scopeR[scopeLen] {};
        std::atomic<int> scopePos { 0 };

        void prepare (double sampleRate)
        {
            fs = sampleRate;
            for (int c = 0; c < 2; ++c) { kWeighting (fs, pre[c], rlb[c]); tp[c].init(); }
            stepLen = juce::jmax (1, (int) std::round (fs * 0.1));
            for (int c = 0; c < 2; ++c) { lowLP[c] = Biquad(); designLP (lowLP[c], 150.0); lowLP2[c] = lowLP[c]; }
            reset();
        }

        void reset()
        {
            for (auto& b : pre) b.reset(); for (auto& b : rlb) b.reset(); for (auto& t : tp) t.reset();
            for (auto& b : lowLP) b.reset(); for (auto& b : lowLP2) b.reset();
            stepAcc = 0; stepCount = 0; blocks = 0; ringPos = 0;
            for (auto& r : ring) r = 0;
            for (auto& x : iE) x = 0; for (auto& x : iN) x = 0; for (auto& x : sE) x = 0; for (auto& x : sN) x = 0;
            for (auto& x : stHist) x = 0;
            momentary = -200; shortTerm = -200; integrated = -200; lra = 0; maxMomentary = -200; maxShort = -200;
            tpMax = -200; tpL = tpR = tpHoldL = tpHoldR = -200; samplePeak = -200; overCount = 0;
            correlation = 1; lowCorrelation = 1; width = 0; rms = -200; crest = 0;
            seconds = 0; historyCount = 0; samplesTotal = 0;
            sLR = sLL = sRR = lLR = lLL = lRR = sMM = sSS = 0; stepTpL = stepTpR = 0; stepPeak = 0; rmsAcc = 0;
            lraLow = lraHigh = -200;
        }

        // mode: 0 estereo, 1 mid, 2 side, 3 izquierdo, 4 derecho
        void process (const float* L, const float* R, int n, int mode, float ceilingDb)
        {
            const float ceil = juce::Decibels::decibelsToGain (ceilingDb);
            for (int i = 0; i < n; ++i)
            {
                const double l = L[i], r = R ? R[i] : L[i];
                double a = l, b = r; int chans = 2;
                switch (mode)
                {
                    case 1: a = (l + r) * 0.5; chans = 1; break;
                    case 2: a = (l - r) * 0.5; chans = 1; break;
                    case 3: a = l; chans = 1; break;
                    case 4: a = r; chans = 1; break;
                    default: if (! R) chans = 1; break;
                }
                const double ka = rlb[0].p (pre[0].p (a));
                double z = ka * ka;
                if (chans == 2) { const double kb = rlb[1].p (pre[1].p (b)); z += kb * kb; }
                stepAcc += z;
                // picos (siempre sobre L / R reales)
                const double pl = tp[0].process (l), pr = R ? tp[1].process (r) : pl;
                stepTpL = juce::jmax (stepTpL, pl); stepTpR = juce::jmax (stepTpR, pr);
                stepPeak = juce::jmax (stepPeak, juce::jmax (std::abs (l), std::abs (r)));
                if (pl > ceil || pr > ceil) overFlag = true;
                // estereo
                sLR += l * r; sLL += l * l; sRR += r * r;
                const double lo1 = lowLP2[0].p (lowLP[0].p (l)), lo2 = lowLP2[1].p (lowLP[1].p (r));
                lLR += lo1 * lo2; lLL += lo1 * lo1; lRR += lo2 * lo2;
                const double m = (l + r) * 0.5, s = (l - r) * 0.5; sMM += m * m; sSS += s * s;
                rmsAcc += (l * l + r * r) * 0.5;
                if ((scopeDecim++ & 1) == 0)
                {
                    const int p = scopePos.load (std::memory_order_relaxed);
                    scopeL[p] = (float) l; scopeR[p] = (float) r;
                    scopePos.store ((p + 1) % scopeLen, std::memory_order_relaxed);
                }
                if (++stepCount >= stepLen) finishStep();
            }
            samplesTotal += n;
            seconds = samplesTotal / fs;
        }

        // cuanto subir / bajar para llegar a un objetivo (para la tabla de plataformas)
        static double platformGain (double integratedLufs, double tpDb, double target, double tpLimit, bool canRaise)
        {
            if (integratedLufs < -100) return 0;
            double g = target - integratedLufs;
            if (g > 0) g = canRaise ? juce::jmin (g, juce::jmax (0.0, tpLimit - tpDb)) : 0.0;
            return g;
        }

    private:
        double fs = 48000;
        Biquad pre[2], rlb[2], lowLP[2], lowLP2[2];
        TruePeak tp[2];
        int stepLen = 4800, stepCount = 0;
        double stepAcc = 0;
        double ring[30] {}; int ringPos = 0; long blocks = 0;
        double iE[histBins] {}; long iN[histBins] {};          // integrado: energia y cantidad por casillero
        double sE[histBins] {}; long sN[histBins] {};          // short-term (para LRA)
        double sLR = 0, sLL = 0, sRR = 0, lLR = 0, lLL = 0, lRR = 0, sMM = 0, sSS = 0, rmsAcc = 0;
        double stepTpL = 0, stepTpR = 0, stepPeak = 0;
        double corrSm = 1, lowCorrSm = 1, widthSm = 0;
        double holdL = 0, holdR = 0;
        bool overFlag = false;
        juce::int64 samplesTotal = 0;
        unsigned scopeDecim = 0;

        void designLP (Biquad& b, double f)
        {
            const double w = juce::MathConstants<double>::twoPi * f / fs, c = std::cos (w), al = std::sin (w) / (2 * 0.7071), a0 = 1 + al;
            b.b0 = (1 - c) / 2 / a0; b.b1 = (1 - c) / a0; b.b2 = b.b0; b.a1 = -2 * c / a0; b.a2 = (1 - al) / a0;
        }
        static int binOf (double l) { return juce::jlimit (0, histBins - 1, (int) std::floor ((l - histMin) / histStep)); }

        void finishStep()
        {
            const double e = stepAcc / stepCount;
            ring[ringPos] = e; ringPos = (ringPos + 1) % 30; ++blocks;
            auto meanLast = [&] (int k) { double s = 0; const int n = (int) juce::jmin ((long) k, blocks); for (int j = 1; j <= n; ++j) s += ring[(ringPos - j + 30) % 30]; return n > 0 ? s / n : 0.0; };
            const double eM = meanLast (4), eS = meanLast (30);
            const double M = energyToLufs (eM), S = energyToLufs (eS);
            momentary = (float) M; shortTerm = (float) S;
            if (blocks >= 4) { maxMomentary = (float) juce::jmax ((double) maxMomentary.load(), M); if (M > histMin) { const int b = binOf (M); iE[b] += eM; iN[b]++; } }
            if (blocks >= 30) { maxShort = (float) juce::jmax ((double) maxShort.load(), S); if (S > histMin) { const int b = binOf (S); sE[b] += eS; sN[b]++; stHist[b].fetch_add (1, std::memory_order_relaxed); } }
            computeIntegrated();
            computeLra();
            // picos
            const double tl = juce::Decibels::gainToDecibels (stepTpL, -200.0), tr = juce::Decibels::gainToDecibels (stepTpR, -200.0);
            tpL = (float) tl; tpR = (float) tr;
            tpMax = (float) juce::jmax ((double) tpMax.load(), juce::jmax (tl, tr));
            samplePeak = (float) juce::jmax ((double) samplePeak.load(), juce::Decibels::gainToDecibels (stepPeak, -200.0));
            holdL = juce::jmax (stepTpL, holdL * 0.89); holdR = juce::jmax (stepTpR, holdR * 0.89);   // caida de ~5 dB/s
            tpHoldL = (float) juce::Decibels::gainToDecibels (holdL, -200.0); tpHoldR = (float) juce::Decibels::gainToDecibels (holdR, -200.0);
            if (overFlag) overCount.fetch_add (1);
            overFlag = false;
            // estereo
            const double c = (sLL > 1e-12 && sRR > 1e-12) ? sLR / std::sqrt (sLL * sRR) : 1.0;
            const double lc = (lLL > 1e-12 && lRR > 1e-12) ? lLR / std::sqrt (lLL * lRR) : 1.0;
            corrSm += (c - corrSm) * 0.35; lowCorrSm += (lc - lowCorrSm) * 0.35;
            const double wd = (sMM + sSS) > 1e-12 ? sSS / (sMM + sSS) : 0.0;
            widthSm += (wd - widthSm) * 0.35;
            correlation = (float) corrSm; lowCorrelation = (float) lowCorrSm; width = (float) widthSm;
            const double rmsDb = juce::Decibels::gainToDecibels (std::sqrt (rmsAcc / stepCount), -200.0);
            rms = (float) rmsDb;
            crest = (float) (juce::Decibels::gainToDecibels (stepPeak, -200.0) - rmsDb);
            // historia
            const int hc = historyCount.load();
            const int idx = hc % historyLen;
            histM[idx] = (float) M; histS[idx] = (float) S; histTP[idx] = (float) juce::jmax (tl, tr);
            historyCount.store (hc + 1);
            stepAcc = 0; stepCount = 0; stepTpL = stepTpR = 0; stepPeak = 0;
            sLR = sLL = sRR = lLR = lLL = lRR = sMM = sSS = rmsAcc = 0;
        }

        void computeIntegrated()
        {
            double sum = 0; long n = 0;
            for (int b = 0; b < histBins; ++b) { sum += iE[b]; n += iN[b]; }
            if (n == 0) { integrated = -200; return; }
            const double gate = energyToLufs (sum / n) - 10.0;
            sum = 0; n = 0;
            const int g0 = binOf (gate);
            for (int b = g0; b < histBins; ++b) { sum += iE[b]; n += iN[b]; }
            integrated = n > 0 ? (float) energyToLufs (sum / n) : -200.0f;
        }

        void computeLra()
        {
            double sum = 0; long n = 0;
            for (int b = 0; b < histBins; ++b) { sum += sE[b]; n += sN[b]; }
            if (n < 2) { lra = 0; return; }
            const double gate = energyToLufs (sum / n) - 20.0;
            const int g0 = binOf (gate);
            long cnt = 0; for (int b = g0; b < histBins; ++b) cnt += sN[b];
            if (cnt < 2) { lra = 0; return; }
            const long lowIdx = (long) std::floor (cnt * 0.10), highIdx = (long) std::ceil (cnt * 0.95) - 1;
            long acc = 0; double lo = histMin, hi = histMin; bool gotLo = false;
            for (int b = g0; b < histBins; ++b)
            {
                acc += sN[b];
                if (! gotLo && acc > lowIdx) { lo = histMin + (b + 0.5) * histStep; gotLo = true; }
                if (acc > highIdx) { hi = histMin + (b + 0.5) * histStep; break; }
            }
            lraLow = (float) lo; lraHigh = (float) hi;
            lra = (float) juce::jmax (0.0, hi - lo);
        }
    };

    // objetivos de plataformas y estandares (valores publicados mas usados; las plataformas los cambian cada tanto)
    struct Target { const char* name; float lufs; float tp; bool raises; const char* note; };
    inline const std::array<Target, 13>& targets()
    {
        static const std::array<Target, 13> t {{
            { "Spotify", -14, -1, true, "Normal: sube los temas bajos hasta donde el pico lo permite" },
            { "Apple Music", -16, -1, true, "Sound Check: sube y baja" },
            { "YouTube", -14, -1, false, "Solo baja los temas fuertes" },
            { "Tidal", -14, -1, false, "Solo baja" },
            { "Amazon Music", -14, -2, false, "Solo baja" },
            { "Deezer", -15, -1, false, "Solo baja" },
            { "SoundCloud", -14, -1, false, "Referencia habitual (no normaliza siempre)" },
            { "Trap / Club Master", -7, -0.3f, false, "Referencia de masters fuertes de trap / drill" },
            { "EBU R128 (TV)", -23, -1, true, "Broadcast Europa" },
            { "ATSC A/85 (TV)", -24, -2, true, "Broadcast EE.UU." },
            { "Podcast", -16, -1, true, "Apple / Spotify podcasts" },
            { "Netflix", -27, -2, true, "Dialogo (aproximado)" },
            { "Custom", -14, -1, true, "Objetivo propio" },
        }};
        return t;
    }
}
