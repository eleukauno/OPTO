#pragma once
#include "ZFDsp.h"
#include <array>
#include <atomic>
#include <memory>
#include <vector>

// =====================================================================================
//  ZF- VOCAL ENGINE: definiciones de modulos y piezas DSP compartidas
// =====================================================================================
namespace ve
{
    struct ParamDef
    {
        const char* label = ""; int kind = 0; float a = 0, b = 1, def = 0; const char* unit = ""; int ctl = 0;
        std::vector<const char*> ch;
    };
    enum Ctl { kKnob = 0, kBig = 1, kBox = 2, kSeg = 3, kMenu = 4 };
    struct ModDef { const char* name; const char* title; int cat; bool nl; const char* desc; int n; ParamDef p[8]; };
}
#include "ModuleDefs.inc"

namespace ve
{
    constexpr int kSlots = 16, kParams = 8;
    inline const ModDef& def (int type) { return kMods[juce::jlimit (0, (int) T_COUNT - 1, type)]; }

    inline float toReal (const ParamDef& d, float n) noexcept
    {
        n = juce::jlimit (0.0f, 1.0f, n);
        if (d.kind == 1) return d.a * std::pow (d.b / d.a, n);
        if (d.kind == 2) return (float) juce::roundToInt (n * d.b);
        return d.a + n * (d.b - d.a);
    }
    inline float toNorm (const ParamDef& d, float v) noexcept
    {
        if (d.kind == 2) return d.b > 0 ? juce::jlimit (0.0f, 1.0f, v / d.b) : 0.0f;
        v = juce::jlimit (juce::jmin (d.a, d.b), juce::jmax (d.a, d.b), v);
        if (d.kind == 1) return std::log (v / d.a) / std::log (d.b / d.a);
        return (v - d.a) / (d.b - d.a);
    }
    inline juce::String valueText (const ParamDef& d, float n)
    {
        const float v = toReal (d, n);
        if (d.kind == 2) { const int i = juce::jlimit (0, (int) d.ch.size() - 1, (int) v); return d.ch.empty() ? juce::String() : juce::String (d.ch[(size_t) i]); }
        const juce::String u (d.unit);
        if (u == "Hz") return v >= 1000.0f ? juce::String (v / 1000.0f, v >= 10000.0f ? 1 : 2) + " kHz" : juce::String (juce::roundToInt (v)) + " Hz";
        if (u == "ms") return v >= 1000.0f ? juce::String (v / 1000.0f, 2) + " s" : juce::String (v, v < 10.0f ? 1 : 0) + " ms";
        if (u == "s") return juce::String (v, 2) + " s";
        if (u == ":1") return v >= 19.5f ? juce::String (juce::CharPointer_UTF8 ("\xe2\x88\x9e:1")) : juce::String (v, 1) + ":1";
        if (u == "%") return juce::String (juce::roundToInt (v)) + "%";
        if (u == "dB") return (v > 0.04f ? "+" : "") + juce::String (v, 1) + " dB";
        if (u == "st") return (v > 0.04f ? "+" : "") + juce::String (v, 1) + " st";
        if (u.isEmpty()) return juce::String (v, std::abs (d.b - d.a) <= 20.0f ? 1 : 0);
        return juce::String (v, std::abs (d.b - d.a) <= 20.0f ? 1 : 0) + " " + u;
    }

    // ------------------------------------------------------------------ utilidades
    using zf::dbToGain; using zf::gainToDb; using zf::Biquad;
    constexpr float kTwoPi = 6.283185307f;
    inline float clampTanh (float x) noexcept { x = juce::jlimit (-3.0f, 3.0f, x); const float x2 = x * x; return x * (27.0f + x2) / (27.0f + 9.0f * x2); }
    inline float coef (double ms, double fs) noexcept { return (float) std::exp (-1.0 / (juce::jmax (0.01, ms) * 0.001 * fs)); }
    inline float lin2db (float g) noexcept { return g > 1.0e-7f ? 20.0f * std::log10 (g) : -140.0f; }

    // curva de saturacion por familia
    enum SatMode { satTanh = 0, satTube, satTape, satFet, satHard };
    inline float shape (int mode, float x, float bias = 0.0f) noexcept
    {
        switch (mode)
        {
            case satTube: return clampTanh (x + bias) - clampTanh (bias);
            case satTape: { const float t = clampTanh (x); return 0.8f * t + 0.2f * x / std::sqrt (1.0f + x * x); }
            case satFet:  { const float a = std::abs (x); return x / std::pow (1.0f + a * a * a * a, 0.25f); }
            case satHard: return juce::jlimit (-1.0f, 1.0f, x);
            default: return clampTanh (x);
        }
    }

    struct Env
    {
        float a = 0, r = 0, v = 0;
        void set (double fs, double atkMs, double relMs) { a = coef (atkMs, fs); r = coef (relMs, fs); }
        inline float process (float x) noexcept { v = x + (x > v ? a : r) * (v - x); return v; }
    };

    struct OnePole
    {
        float c = 0, z = 0;
        void setLP (double fs, double f) { c = (float) std::exp (-zf::kPi * 2.0 * juce::jlimit (5.0, fs * 0.45, f) / fs); }
        inline float lp (float x) noexcept { z = x + c * (z - x); return z; }
        inline float hp (float x) noexcept { return x - lp (x); }
    };

    // compresion en dB (reduccion positiva)
    inline float grDb (float lvl, float thr, float ratio, float knee) noexcept
    {
        const float slope = 1.0f - 1.0f / juce::jmax (1.0f, ratio);
        const float over = lvl - thr;
        if (knee > 0.01f)
        {
            if (2.0f * over < -knee) return 0.0f;
            if (2.0f * std::abs (over) <= knee) { const float t = over + knee * 0.5f; return slope * t * t / (2.0f * knee); }
        }
        return over > 0.0f ? slope * over : 0.0f;
    }

    // linea de retardo con lectura fraccionaria
    struct DLine
    {
        std::vector<float> b; int w = 0, size = 1;
        void prepare (int maxSamples) { size = juce::jmax (4, maxSamples + 4); b.assign ((size_t) size, 0.0f); w = 0; }
        void clear() { std::fill (b.begin(), b.end(), 0.0f); }
        inline void push (float x) noexcept { b[(size_t) w] = x; if (++w >= size) w = 0; }
        inline float tap (float d) const noexcept   // d >= 1: muestras hacia atras desde la ultima escrita
        {
            d = juce::jlimit (1.0f, (float) (size - 3), d);
            float pos = (float) w - d; if (pos < 0) pos += (float) size;
            int i0 = (int) pos; const float f = pos - (float) i0; if (i0 >= size) i0 -= size;
            const int i1 = i0 + 1 >= size ? 0 : i0 + 1;
            return b[(size_t) i0] + (b[(size_t) i1] - b[(size_t) i0]) * f;
        }
        inline float tapInt (int d) const noexcept { int r = w - juce::jlimit (1, size - 1, d); if (r < 0) r += size; return b[(size_t) r]; }
    };

    struct Rand { juce::uint32 s = 22222; inline float next() noexcept { s = s * 1664525u + 1013904223u; return (float) ((s >> 8) & 0xffff) / 32768.0f - 1.0f; } };

    // pitch shifter de dos cabezales con ventana cruzada (sin latencia reportada)
    struct Shifter
    {
        std::vector<float> buf; int w = 0, size = 0; float phase = 0, win = 1000;
        void prepare (double fs) { size = (int) (fs * 0.12) + 8; buf.assign ((size_t) size, 0.0f); w = 0; phase = 0; win = (float) (fs * 0.025); }
        void clear() { std::fill (buf.begin(), buf.end(), 0.0f); phase = 0; }
        void setWindow (double fs, double ms) { win = (float) juce::jlimit (fs * 0.004, fs * 0.05, fs * ms * 0.001); }
        inline float read (float d) const noexcept
        {
            float pos = (float) w - d;
            while (pos < 0) pos += (float) size;
            while (pos >= (float) size) pos -= (float) size;
            const int i0 = juce::jlimit (0, size - 1, (int) pos); const int i1 = (i0 + 1) % size; const float f = pos - (float) i0;
            return buf[(size_t) i0] + (buf[(size_t) i1] - buf[(size_t) i0]) * f;
        }
        inline float process (float x, float ratio, float baseDelay) noexcept
        {
            buf[(size_t) w] = x;
            phase += 1.0f - ratio;
            while (phase >= win) phase -= win;
            while (phase < 0) phase += win;
            const float p2 = std::fmod (phase + win * 0.5f, win);
            const float g1 = std::sin (juce::MathConstants<float>::pi * phase / win), g2 = std::sin (juce::MathConstants<float>::pi * p2 / win);
            const float y = read (baseDelay + phase) * g1 * g1 + read (baseDelay + p2) * g2 * g2;
            if (++w >= size) w = 0;
            return y;
        }
    };

    // detector de afinacion YIN sobre la senal decimada (~11 kHz)
    struct PitchTracker
    {
        int D = 4, cnt = 0, wpos = 0, hopCnt = 0; double fsd = 12000;
        static constexpr int N = 1024, W = 256, hop = 32;
        float ring[N] {}; float acc = 0; Biquad aa;
        float minHz = 70, maxHz = 900;
        float freq = 0, conf = 0; bool voiced = false; float lvl = 0;
        std::array<float, W + 400> frame {}; std::array<float, 400> d {};
        void prepare (double fs)
        {
            D = juce::jmax (1, juce::roundToInt (fs / 11025.0)); fsd = fs / D;
            aa.setLowPass (fs, juce::jmin (4000.0, fsd * 0.4), 0.7071); aa.reset();
            std::fill (std::begin (ring), std::end (ring), 0.0f); cnt = wpos = hopCnt = 0; acc = 0; freq = 0; voiced = false; lvl = 0;
        }
        void setRange (int r) { if (r == 0) { minHz = 55; maxHz = 450; } else if (r == 1) { minHz = 75; maxHz = 800; } else { minHz = 140; maxHz = 1200; } }
        // devuelve true cuando hay una estimacion nueva
        inline bool push (float x) noexcept
        {
            acc += aa.process (x);
            if (++cnt < D) return false;
            const float s = acc / (float) D; cnt = 0; acc = 0;
            ring[wpos] = s; wpos = (wpos + 1) & (N - 1);
            lvl = s * s + 0.995f * (lvl - s * s);
            if (++hopCnt < hop) return false;
            hopCnt = 0; analyse(); return true;
        }
        void analyse() noexcept
        {
            const int tauMax = juce::jmin (399, (int) (fsd / minHz)), tauMin = juce::jmax (2, (int) (fsd / maxHz));
            const int len = W + tauMax;
            for (int i = 0; i < len; ++i) frame[(size_t) i] = ring[(wpos - len + i + N * 4) & (N - 1)];
            if (lvl < 1.0e-6f) { voiced = false; conf = 0; return; }
            d[0] = 1.0f; float run = 0;
            int best = -1; float bestV = 1.0f;
            for (int tau = 1; tau <= tauMax; ++tau)
            {
                float s = 0;
                for (int j = 0; j < W; ++j) { const float df = frame[(size_t) j] - frame[(size_t) (j + tau)]; s += df * df; }
                run += s;
                d[(size_t) tau] = run > 0 ? s * (float) tau / run : 1.0f;
            }
            for (int tau = tauMin; tau < tauMax; ++tau)
                if (d[(size_t) tau] < 0.18f)
                {
                    while (tau + 1 < tauMax && d[(size_t) (tau + 1)] < d[(size_t) tau]) ++tau;
                    best = tau; bestV = d[(size_t) tau]; break;
                }
            if (best < 0) { voiced = false; conf = 0; return; }
            float t = (float) best;
            if (best > 1 && best < tauMax - 1)
            {
                const float a = d[(size_t) (best - 1)], b = d[(size_t) best], c = d[(size_t) (best + 1)];
                const float den = a - 2 * b + c; if (std::abs (den) > 1e-9f) t += 0.5f * (a - c) / den;
            }
            freq = (float) (fsd / t); conf = 1.0f - bestV; voiced = true;
        }
    };

    inline const std::array<int, 12>& scaleMask (int s)
    {
        static const std::array<std::array<int, 12>, 8> m = { {
            { 1,1,1,1,1,1,1,1,1,1,1,1 }, { 1,0,1,0,1,1,0,1,0,1,0,1 }, { 1,0,1,1,0,1,0,1,1,0,1,0 }, { 1,0,1,1,0,1,0,1,1,0,0,1 },
            { 1,0,1,0,1,0,0,1,0,1,0,0 }, { 1,0,0,1,0,1,0,1,0,0,1,0 }, { 1,0,1,1,0,1,0,1,0,1,1,0 }, { 1,1,0,1,0,1,0,1,1,0,1,0 } } };
        return m[(size_t) juce::jlimit (0, 7, s)];
    }

    // FDN de 8 lineas (plate / hall / room)
    struct FDN
    {
        static constexpr int L = 8;
        DLine line[L]; float len[L] {}; float lp[L] {}; float g[L] {}; float damp = 0.3f;
        DLine diff[4]; float dlen[4] {}; DLine pre; Biquad lowCut, preHi;
        double fs = 48000; float modPh[2] {}; float modDepth = 0;
        void prepare (double s)
        {
            fs = s;
            for (auto& l : line) l.prepare ((int) (fs * 0.25));
            for (auto& d : diff) d.prepare ((int) (fs * 0.03));
            pre.prepare ((int) (fs * 0.2));
            clear();
        }
        void clear() { for (auto& l : line) l.clear(); for (auto& d : diff) d.clear(); pre.clear(); for (auto& v : lp) v = 0; lowCut.reset(); preHi.reset(); }
        // scale: tamano relativo; rt60 en segundos; dampHz: corte de los agudos dentro del tanque
        void set (float scale, float rt60, float dampHz, float lowCutHz, float diffScale, float mod)
        {
            static const float base[L] = { 29.7f, 37.1f, 41.1f, 43.7f, 53.9f, 59.3f, 67.1f, 73.3f };
            static const float db[4] = { 4.77f, 3.59f, 12.73f, 9.31f };
            for (int i = 0; i < L; ++i)
            {
                len[i] = (float) (base[i] * scale * 0.001 * fs);
                g[i] = std::pow (10.0f, -3.0f * (len[i] / (float) fs) / juce::jmax (0.1f, rt60));
            }
            for (int i = 0; i < 4; ++i) dlen[i] = (float) (db[i] * diffScale * 0.001 * fs);
            damp = (float) std::exp (-zf::kPi * 2.0 * juce::jlimit (500.0, fs * 0.45, (double) dampHz) / fs);
            lowCut.setHighPass (fs, lowCutHz, 0.7071);
            preHi.setLowPass (fs, juce::jmin (16000.0, fs * 0.45), 0.7071);
            modDepth = (float) (mod * 0.0004 * fs);
        }
        inline void process (float in, float predelaySamples, float& outL, float& outR) noexcept
        {
            pre.push (in);
            float x = predelaySamples >= 1.0f ? pre.tap (predelaySamples) : in;
            x = preHi.process (lowCut.process (x));
            for (int i = 0; i < 4; ++i)   // difusores allpass
            {
                const float dly = diff[i].tap (dlen[i]);
                const float v = x + 0.62f * dly;
                diff[i].push (v);
                x = dly - 0.62f * v;
            }
            float o[L];
            modPh[0] += (float) (kTwoPi * 0.73 / fs); modPh[1] += (float) (kTwoPi * 0.91 / fs);
            for (auto& p : modPh) if (p > kTwoPi) p -= kTwoPi;
            for (int i = 0; i < L; ++i)
            {
                float dl = len[i];
                if (i == 0) dl += modDepth * std::sin (modPh[0]);
                if (i == 5) dl += modDepth * std::sin (modPh[1]);
                o[i] = line[i].tap (dl);
                lp[i] = o[i] + damp * (lp[i] - o[i]);
            }
            float sum = 0; for (int i = 0; i < L; ++i) sum += lp[i];
            sum *= 2.0f / L;
            for (int i = 0; i < L; ++i)
            {
                float v = (lp[i] - sum) * g[i] + (i < 4 ? x : (i & 1 ? -x : x)) * 0.35f;
                if (! std::isfinite (v)) v = 0;
                line[i].push (v);
            }
            outL = (o[0] - o[2] + o[4] - o[6] + 0.5f * (o[1] + o[5])) * 0.5f;
            outR = (o[1] - o[3] + o[5] - o[7] + 0.5f * (o[2] + o[6])) * 0.5f;
        }
    };

    // cambio de formantes por STFT con envolvente cepstral
    struct FormantSTFT
    {
        int N = 512, H = 128, order = 9, lifter = 24;
        std::unique_ptr<juce::dsp::FFT> fft;
        std::vector<float> win, inBuf, outBuf, frame, env, envW, mag, tmp;
        std::vector<std::complex<float>> X, C, T;
        int inPos = 0, hopCnt = 0, outRead = 0; float norm = 1;
        float ratio = 1.0f, tilt = 0.0f; double fs = 48000;
        void prepare (double s)
        {
            fs = s;
            order = fs > 50000 ? 10 : 9; N = 1 << order; H = N / 4;
            lifter = juce::jlimit (16, N / 3, juce::roundToInt (0.0015 * fs));   // envolvente de ~1.5 ms: sigue los formantes sin copiar los armonicos
            fft = std::make_unique<juce::dsp::FFT> (order);
            win.resize ((size_t) N); for (int i = 0; i < N; ++i) win[(size_t) i] = 0.5f - 0.5f * std::cos (kTwoPi * (float) i / (float) N);
            // normalizacion WOLA (ventana de analisis y sintesis = Hann, solape 75%)
            float s2 = 0; for (int i = 0; i < N; i += H) s2 += win[(size_t) i] * win[(size_t) i];
            norm = 1.0f / juce::jmax (0.01f, s2 * (float) N / (float) (H * (N / H)));
            { std::vector<float> acc ((size_t) H, 0.0f); for (int i = 0; i < N; ++i) acc[(size_t) (i % H)] += win[(size_t) i] * win[(size_t) i]; norm = 1.0f / acc[0]; }
            inBuf.assign ((size_t) N, 0.0f); outBuf.assign ((size_t) (N * 2), 0.0f); frame.assign ((size_t) N, 0.0f);
            env.assign ((size_t) N, 0.0f); envW.assign ((size_t) N, 0.0f); mag.assign ((size_t) N, 0.0f); tmp.assign ((size_t) N, 0.0f);
            X.assign ((size_t) N, {}); C.assign ((size_t) N, {}); T.assign ((size_t) N, {});
            inPos = 0; hopCnt = 0; outRead = 0;
        }
        void clear() { std::fill (inBuf.begin(), inBuf.end(), 0.0f); std::fill (outBuf.begin(), outBuf.end(), 0.0f); inPos = hopCnt = outRead = 0; }
        int latency() const { return N; }
        inline float process (float x) noexcept
        {
            inBuf[(size_t) inPos] = x; inPos = (inPos + 1) % N;
            const float y = outBuf[(size_t) outRead]; outBuf[(size_t) outRead] = 0.0f; outRead = (outRead + 1) % (N * 2);
            if (++hopCnt >= H) { hopCnt = 0; frameProcess(); }
            return y;
        }
        void frameProcess() noexcept
        {
            for (int i = 0; i < N; ++i) X[(size_t) i] = { inBuf[(size_t) ((inPos + i) % N)] * win[(size_t) i], 0.0f };
            fft->perform (X.data(), T.data(), false);
            const int half = N / 2;
            for (int k = 0; k <= half; ++k) { mag[(size_t) k] = std::abs (T[(size_t) k]); C[(size_t) k] = { std::log (mag[(size_t) k] + 1.0e-6f), 0.0f }; }
            for (int k = half + 1; k < N; ++k) C[(size_t) k] = C[(size_t) (N - k)];
            fft->perform (C.data(), X.data(), true);                       // cepstro
            for (int i = 0; i < N; ++i) { const bool keep = i <= lifter || i >= N - lifter; X[(size_t) i] = keep ? X[(size_t) i] : std::complex<float> (0, 0); }
            fft->perform (X.data(), C.data(), false);                     // envolvente (log)
            for (int k = 0; k <= half; ++k) env[(size_t) k] = C[(size_t) k].real();
            for (int k = 0; k <= half; ++k)
            {
                const float src = (float) k / ratio;
                float e;
                if (src >= (float) half) e = env[(size_t) half] - 4.0f;
                else { const int i0 = (int) src; const float f = src - (float) i0; e = env[(size_t) i0] + (env[(size_t) juce::jmin (half, i0 + 1)] - env[(size_t) i0]) * f; }
                float gl = e - env[(size_t) k];
                gl += tilt * 0.35f * ((float) k / (float) half - 0.25f);
                gl = juce::jlimit (-3.5f, 2.5f, gl);
                const float gk = std::exp (gl);
                T[(size_t) k] *= gk;
                if (k > 0 && k < half) T[(size_t) (N - k)] = std::conj (T[(size_t) k]);
            }
            fft->perform (T.data(), X.data(), true);
            int o = outRead;
            for (int i = 0; i < N; ++i) { outBuf[(size_t) o] += X[(size_t) i].real() * win[(size_t) i] * norm; o = (o + 1) % (N * 2); }
        }
    };

    // limitador con anticipacion: ganancia minima sostenida + promedio en caja (no se pasa nunca del techo)
    struct LookLimiter
    {
        int L = 64; std::vector<float> dl[2], hold; int dw = 0, hw = 0; double sum = 0; float gs = 1.0f, rel = 0.999f;
        std::vector<float> box; int bw = 0;
        void prepare (double fs, double lookMs)
        {
            L = juce::jmax (8, juce::roundToInt (fs * lookMs * 0.001));
            for (auto& d : dl) d.assign ((size_t) L, 0.0f);
            hold.assign ((size_t) L, 1.0f); box.assign ((size_t) L, 1.0f); sum = L; dw = hw = bw = 0; gs = 1.0f;
        }
        void clear() { for (auto& d : dl) std::fill (d.begin(), d.end(), 0.0f); std::fill (hold.begin(), hold.end(), 1.0f); std::fill (box.begin(), box.end(), 1.0f); sum = L; gs = 1.0f; }
        int latency() const { return L - 1; }
        void setRelease (double fs, double ms) { rel = coef (ms, fs); }
        // peak: pico detectado de la muestra que entra (puede incluir true peak); devuelve la ganancia aplicada
        inline float process (float& l, float& r, float peak, float ceiling) noexcept
        {
            const float req = peak > ceiling ? ceiling / peak : 1.0f;
            gs = juce::jmin (req, 1.0f + rel * (gs - 1.0f));
            hold[(size_t) hw] = gs; hw = (hw + 1) % L;
            float mn = 1.0f; for (float h : hold) mn = juce::jmin (mn, h);
            sum += mn - box[(size_t) bw]; box[(size_t) bw] = mn; bw = (bw + 1) % L;
            const float g = juce::jmin (1.0f, (float) (sum / L));
            // retardo de L-1 muestras
            const int rd = (dw + 1) % L;
            const float ol = dl[0][(size_t) rd], orr = dl[1][(size_t) rd];
            dl[0][(size_t) dw] = l; dl[1][(size_t) dw] = r; dw = (dw + 1) % L;
            l = ol * g; r = orr * g;
            return g;
        }
    };
}
