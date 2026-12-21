#pragma once
#include "DspCore.h"

// =====================================================================================
//  ZF- VOCAL ENGINE: los 47 procesadores. Cada uno con su propio DSP.
//  process() recibe los valores reales de sus parametros (v[0..7]) y procesa en el lugar.
// =====================================================================================
namespace ve
{
    struct Shared { std::atomic<double> bpm { 120.0 }; };

    struct Module
    {
        virtual ~Module() = default;
        double fs = 48000.0; int maxBlock = 512; const Shared* sh = nullptr;
        std::atomic<float> meter { 0.0f };   // reduccion de ganancia (dB) para la tarjeta
        void prepare (double s, int mb) { fs = s; maxBlock = mb; alloc(); reset(); }
        virtual void alloc() {}
        virtual void reset() {}
        virtual void process (float* const* ch, int nch, int n, const float* v) noexcept = 0;
        virtual int latency() const { return 0; }
        // cache para recalcular filtros solo cuando cambia algo
        float last[8] { -1e9f, -1e9f, -1e9f, -1e9f, -1e9f, -1e9f, -1e9f, -1e9f };
        bool changed (const float* v, int k = 8) noexcept
        {
            bool c = false;
            for (int i = 0; i < k; ++i) if (std::abs (v[i] - last[i]) > 1.0e-5f) { c = true; last[i] = v[i]; }
            return c;
        }
        void forceUpdate() { for (auto& l : last) l = -1e9f; }
    };

    // ============================================================== utilidades por canal
    struct BQ2 { Biquad b[2]; void reset() { b[0].reset(); b[1].reset(); } void copy (const Biquad& d) { b[0].copyCoefs (d); b[1].copyCoefs (d); } };
    struct DC2 { zf::DCBlock d[2]; void prepare (double fs) { d[0].prepare (fs); d[1].prepare (fs); } };

    inline float satComp (float k) noexcept { return std::pow (juce::jmax (1.0f, k), -0.62f); }

    // ============================================================== PREAMPS
    struct AnalogPreamp : Module   // GAIN TYPE HPF DRIVE LOW AIR
    {
        BQ2 hp, lo, hi, em, de; DC2 dc;
        void reset() override { hp.reset(); lo.reset(); hi.reset(); em.reset(); de.reset(); dc.prepare (fs); forceUpdate(); }
        void process (float* const* ch, int nch, int n, const float* v) noexcept override
        {
            const int type = (int) v[1];
            if (changed (v))
            {
                Biquad t;
                t.setHighPass (fs, v[2], 0.7071); hp.copy (t);
                t.setLowShelf (fs, 110, v[4], 0.6); lo.copy (t);
                t.setHighShelf (fs, 11000, v[5], 0.6); hi.copy (t);
                if (type == 1) { t.setLowShelf (fs, 220, 2.5, 0.7); em.copy (t); t.setLowShelf (fs, 220, -2.5, 0.7); de.copy (t); }
                else if (type == 2) { t.setHighShelf (fs, 4500, 3.0, 0.7); em.copy (t); t.setHighShelf (fs, 4500, -2.0, 0.7); de.copy (t); }
                else { t.setPassthrough(); em.copy (t); de.copy (t); }
            }
            const float g = dbToGain (v[0]);
            const float dr = v[3] / 10.0f, k = 1.0f + dr * dr * 7.0f, comp = satComp (k);
            const int mode = type == 0 ? satTanh : (type == 1 ? satTube : satFet);
            const float bias = type == 1 ? 0.12f * dr : 0.0f;
            for (int c = 0; c < nch; ++c)
            {
                float* x = ch[c];
                for (int i = 0; i < n; ++i)
                {
                    float s = hp.b[c].process (x[i] * g);
                    s = em.b[c].process (s);
                    s = shape (mode, s * k, bias) * comp;
                    if (type == 1) s = dc.d[c].process (s);
                    s = de.b[c].process (s);
                    x[i] = hi.b[c].process (lo.b[c].process (s));
                }
            }
        }
    };

    struct TubePreamp : Module   // GAIN DRIVE BIAS HPF WARMTH AIR
    {
        BQ2 hp, wm, air; DC2 dc;
        void reset() override { hp.reset(); wm.reset(); air.reset(); dc.prepare (fs); forceUpdate(); }
        void process (float* const* ch, int nch, int n, const float* v) noexcept override
        {
            if (changed (v)) { Biquad t; t.setHighPass (fs, v[3], 0.6); hp.copy (t); t.setPeak (fs, 260, v[4] * 0.45, 0.7); wm.copy (t); t.setHighShelf (fs, 12000, v[5], 0.6); air.copy (t); }
            const float g = dbToGain (v[0]), dr = v[1] / 10.0f, k = 1.0f + dr * dr * 6.0f, comp = satComp (k), b = (0.05f + v[2] / 10.0f * 0.45f) * juce::jmin (1.0f, dr * 1.4f);
            for (int c = 0; c < nch; ++c)
            {
                float* x = ch[c];
                for (int i = 0; i < n; ++i)
                {
                    float s = wm.b[c].process (hp.b[c].process (x[i] * g));
                    s = dc.d[c].process (shape (satTube, s * k, b) * comp);
                    x[i] = air.b[c].process (s);
                }
            }
        }
    };

    struct ConsolePreamp : Module   // GAIN CONSOLE DRIVE HPF PRESENCE LOW
    {
        BQ2 hp, pr, lo; DC2 dc;
        void reset() override { hp.reset(); pr.reset(); lo.reset(); dc.prepare (fs); forceUpdate(); }
        void process (float* const* ch, int nch, int n, const float* v) noexcept override
        {
            const int con = (int) v[1];
            if (changed (v))
            {
                static const float pf[3] = { 3200, 2500, 4200 }, pq[3] = { 0.8f, 1.2f, 0.7f }, lf[3] = { 100, 80, 60 };
                Biquad t; t.setHighPass (fs, v[3], con == 0 ? 0.55 : 0.7071); hp.copy (t);
                t.setPeak (fs, pf[con], v[4], pq[con]); pr.copy (t);
                t.setLowShelf (fs, lf[con], v[5], 0.7); lo.copy (t);
            }
            const float g = dbToGain (v[0]), dr = v[2] / 10.0f;
            const float k = 1.0f + dr * dr * (con == 2 ? 3.0f : 6.0f), comp = satComp (k);
            for (int c = 0; c < nch; ++c)
            {
                float* x = ch[c];
                for (int i = 0; i < n; ++i)
                {
                    float s = hp.b[c].process (x[i] * g);
                    if (con == 0) s = dc.d[c].process (shape (satTube, s * k, 0.08f * dr) * comp);
                    else if (con == 1) { const float u = s * k; s = (u - 0.18f * u * u * u / (1.0f + std::abs (u * u * u) * 0.18f)) ; s = clampTanh (s) * comp; }
                    else s = shape (satTanh, s * k) * comp;
                    x[i] = lo.b[c].process (pr.b[c].process (s));
                }
            }
        }
    };

    struct CleanPreamp : Module   // GAIN PHASE HPF LPF
    {
        BQ2 hp, lp; bool useLp = false;
        void reset() override { hp.reset(); lp.reset(); forceUpdate(); }
        void process (float* const* ch, int nch, int n, const float* v) noexcept override
        {
            if (changed (v)) { Biquad t; t.setHighPass (fs, v[2], 0.7071); hp.copy (t); useLp = v[3] < 21500; t.setLowPass (fs, v[3], 0.7071); lp.copy (t); }
            const float g = dbToGain (v[0]) * (v[1] > 0.5f ? -1.0f : 1.0f);
            for (int c = 0; c < nch; ++c) { float* x = ch[c]; for (int i = 0; i < n; ++i) { float s = hp.b[c].process (x[i] * g); x[i] = useLp ? lp.b[c].process (s) : s; } }
        }
    };

    struct TransformerColor : Module   // COLOR CORE FOCUS GAIN TOP
    {
        BQ2 lp, top; DC2 dc;
        void reset() override { lp.reset(); top.reset(); dc.prepare (fs); forceUpdate(); }
        void process (float* const* ch, int nch, int n, const float* v) noexcept override
        {
            if (changed (v)) { Biquad t; t.setLowPass (fs, v[2], 0.6); lp.copy (t); t.setHighShelf (fs, 8000, v[4], 0.6); top.copy (t); }
            const int core = (int) v[1]; const float col = v[0] / 10.0f;
            const float k = 1.0f + col * (core == 2 ? 9.0f : core == 1 ? 6.0f : 4.0f), bias = core == 0 ? 0.0f : (core == 1 ? 0.06f : 0.14f) * col;
            const float g = dbToGain (v[3]), whole = 1.0f + col * 0.6f;
            for (int c = 0; c < nch; ++c)
            {
                float* x = ch[c];
                for (int i = 0; i < n; ++i)
                {
                    const float in = x[i] * g;
                    const float lo = lp.b[c].process (in);
                    const float sat = shape (satTube, lo * k, bias) / k;
                    float s = in - lo + sat * (1.0f + col * 0.35f);
                    s = shape (satTanh, s * whole) / whole * (1.0f + col * 0.06f);
                    x[i] = top.b[c].process (dc.d[c].process (s));
                }
            }
        }
    };

    // ============================================================== EQ
    struct FourBandEQ : Module   // HF HFf HMF HMFf LMF LMFf LF LFf
    {
        BQ2 b[4];
        void reset() override { for (auto& x : b) x.reset(); forceUpdate(); }
        void process (float* const* ch, int nch, int n, const float* v) noexcept override
        {
            if (changed (v))
            {
                Biquad t;
                t.setHighShelf (fs, v[1], v[0], 0.7); b[0].copy (t);
                t.setPeak (fs, v[3], v[2], 0.9 + std::abs (v[2]) * 0.03); b[1].copy (t);
                t.setPeak (fs, v[5], v[4], 0.9 + std::abs (v[4]) * 0.03); b[2].copy (t);
                t.setLowShelf (fs, v[7], v[6], 0.7); b[3].copy (t);
            }
            for (int c = 0; c < nch; ++c) { float* x = ch[c]; for (int i = 0; i < n; ++i) x[i] = b[3].b[c].process (b[2].b[c].process (b[1].b[c].process (b[0].b[c].process (x[i])))); }
        }
    };

    struct VintageEQ : Module   // LOWBOOST LOWATTEN LOWFREQ HIGHBOOST HIGHFREQ BW HIGHATTEN ATTENSEL
    {
        BQ2 lb, la, hb, ha; DC2 dc;
        void reset() override { lb.reset(); la.reset(); hb.reset(); ha.reset(); dc.prepare (fs); forceUpdate(); }
        void process (float* const* ch, int nch, int n, const float* v) noexcept override
        {
            if (changed (v))
            {
                static const float lf[4] = { 20, 30, 60, 100 }, hf[6] = { 3000, 5000, 8000, 10000, 12000, 16000 }, af[3] = { 5000, 10000, 20000 };
                const float f = lf[juce::jlimit (0, 3, (int) v[2])];
                Biquad t;
                t.setLowShelf (fs, f, v[0] * 1.4, 0.5); lb.copy (t);
                t.setLowShelf (fs, f * 2.4f, -v[1] * 1.25, 0.65); la.copy (t);
                t.setPeak (fs, hf[juce::jlimit (0, 5, (int) v[4])], v[3] * 1.5, 2.6 - v[5] * 0.22); hb.copy (t);
                t.setHighShelf (fs, af[juce::jlimit (0, 2, (int) v[7])], -v[6] * 1.6, 0.7); ha.copy (t);
            }
            for (int c = 0; c < nch; ++c)
            {
                float* x = ch[c];
                for (int i = 0; i < n; ++i)
                {
                    float s = ha.b[c].process (hb.b[c].process (la.b[c].process (lb.b[c].process (x[i]))));
                    x[i] = dc.d[c].process (shape (satTube, s * 1.04f, 0.015f) / 1.04f);
                }
            }
        }
    };

    struct SurgicalEQ : Module   // D1 F1 D2 F2 Q1 Q2 HPF LPF
    {
        BQ2 c1, c2, hp, lp; bool uh = false, ul = false;
        void reset() override { c1.reset(); c2.reset(); hp.reset(); lp.reset(); forceUpdate(); }
        void process (float* const* ch, int nch, int n, const float* v) noexcept override
        {
            if (changed (v))
            {
                Biquad t;
                t.setPeak (fs, v[1], -v[0], v[4]); c1.copy (t);
                t.setPeak (fs, v[3], -v[2], v[5]); c2.copy (t);
                uh = v[6] > 20.5f; t.setHighPass (fs, v[6], 0.7071); hp.copy (t);
                ul = v[7] < 21500.0f; t.setLowPass (fs, v[7], 0.7071); lp.copy (t);
            }
            for (int c = 0; c < nch; ++c)
            {
                float* x = ch[c];
                for (int i = 0; i < n; ++i)
                {
                    float s = c2.b[c].process (c1.b[c].process (x[i]));
                    if (uh) s = hp.b[c].process (s);
                    if (ul) s = lp.b[c].process (s);
                    x[i] = s;
                }
            }
        }
    };

    struct DynamicEQ : Module   // RANGE FREQ THRESH Q ATTACK RELEASE
    {
        BQ2 bell; Biquad sc[2]; Env env; float cur = 0; int cnt = 0;
        void reset() override { bell.reset(); sc[0].reset(); sc[1].reset(); env.v = 0; cur = 0; cnt = 0; forceUpdate(); }
        void process (float* const* ch, int nch, int n, const float* v) noexcept override
        {
            if (changed (v)) { sc[0].setBandPass (fs, v[1], v[3]); sc[1].copyCoefs (sc[0]); env.set (fs, v[4], v[5]); }
            for (int i = 0; i < n; ++i)
            {
                float lvl = 0;
                for (int c = 0; c < nch; ++c) lvl = juce::jmax (lvl, std::abs (sc[c].process (ch[c][i])));
                const float e = env.process (lvl);
                if (++cnt >= 16 || i == 0)
                {
                    cnt = 0;
                    const float over = lin2db (e) - v[2];
                    float gdb = 0;
                    if (over > 0) gdb = v[0] < 0 ? juce::jmax (v[0], -over * 0.7f) : juce::jmin (v[0], over * 0.7f);
                    if (std::abs (gdb - cur) > 0.02f || i == 0) { cur = gdb; Biquad t; t.setPeak (fs, v[1], cur, v[3]); bell.copy (t); }
                    meter = std::abs (cur);
                }
                for (int c = 0; c < nch; ++c) ch[c][i] = bell.b[c].process (ch[c][i]);
            }
        }
    };

    struct Filters : Module   // HPF LPF HPSLOPE LPSLOPE RESO
    {
        BQ2 h[3], l[2]; OnePole l1[2]; int nh = 1, nl = 1; bool l6 = false, uh = true, ul = true;
        void reset() override { for (auto& b : h) b.reset(); for (auto& b : l) b.reset(); l1[0].z = l1[1].z = 0; forceUpdate(); }
        void process (float* const* ch, int nch, int n, const float* v) noexcept override
        {
            if (changed (v))
            {
                static const double q2[1] = { 0.7071 }, q4[2] = { 0.5412, 1.3066 }, q6[3] = { 0.5176, 0.7071, 1.9319 };
                const int hs = (int) v[2], ls = (int) v[3]; const double res = v[4] * 0.45;
                nh = hs + 1; const double* hq = hs == 0 ? q2 : (hs == 1 ? q4 : q6);
                for (int i = 0; i < nh; ++i) { Biquad t; t.setHighPass (fs, v[0], hq[i] + (i == nh - 1 ? res : 0.0)); h[i].copy (t); }
                l6 = ls == 0; nl = ls == 2 ? 2 : 1;
                const double* lq = ls == 2 ? q4 : q2;
                for (int i = 0; i < nl; ++i) { Biquad t; t.setLowPass (fs, v[1], lq[i] + (i == nl - 1 ? res : 0.0)); l[i].copy (t); }
                l1[0].setLP (fs, v[1]); l1[1].c = l1[0].c;
                uh = v[0] > 20.5f; ul = v[1] < 21800.0f;
            }
            for (int c = 0; c < nch; ++c)
            {
                float* x = ch[c];
                for (int i = 0; i < n; ++i)
                {
                    float s = x[i];
                    if (uh) for (int k = 0; k < nh; ++k) s = h[k].b[c].process (s);
                    if (ul) { if (l6) s = l1[c].lp (s); else for (int k = 0; k < nl; ++k) s = l[k].b[c].process (s); }
                    x[i] = s;
                }
            }
        }
    };

    // ============================================================== DINAMICA
    // nucleo de compresion: suaviza la reduccion en dB
    // detector de pico con retencion: evita que la reduccion siga la forma de onda (distorsion en graves)
    struct PeakDet { float v = 0, r = 0; void set (double fs, double ms) { r = coef (ms, fs); } inline float process (float x) noexcept { v = x > v ? x : x + r * (v - x); return v; } };

    struct GRSmooth
    {
        float gr = 0, a = 0, r = 0;
        void set (double fs, double atk, double rel) { a = coef (atk, fs); r = coef (rel, fs); }
        inline float process (float target) noexcept { gr = target + (target > gr ? a : r) * (gr - target); return gr; }
    };

    struct FETComp : Module   // INPUT RATIO ATTACK RELEASE OUTPUT
    {
        GRSmooth s; DC2 dc; PeakDet pd;
        void reset() override { s.gr = 0; pd.v = 0; dc.prepare (fs); forceUpdate(); }
        void process (float* const* ch, int nch, int n, const float* v) noexcept override
        {
            const int r = (int) v[1]; const bool all = r == 4;
            pd.set (fs, 60.0);
            static const float ratios[5] = { 4, 8, 12, 20, 20 };
            if (changed (v))
            {
                const double atk = 0.8 * std::pow (0.025, (v[2] - 1.0) / 6.0) * (all ? 1.6 : 1.0);
                const double rel = 1100.0 * std::pow (50.0 / 1100.0, (v[3] - 1.0) / 6.0);
                s.set (fs, atk, rel);
            }
            const float gin = dbToGain (v[0]), post = dbToGain (v[4] - v[0] * 0.45f + (all ? 2.0f : 0.0f)), thr = -10.0f;
            float mx = 0;
            for (int i = 0; i < n; ++i)
            {
                float lvl = 0;
                for (int c = 0; c < nch; ++c) lvl = juce::jmax (lvl, std::abs (ch[c][i] * gin));
                lvl = pd.process (lvl);
                const float target = grDb (lin2db (lvl), thr, ratios[r], all ? 0.0f : 3.0f) * (all ? 1.15f : 1.0f);
                const float gr = s.process (target); mx = juce::jmax (mx, gr);
                const float g = dbToGain (-gr) * gin;
                const float drive = all ? 1.5f : 1.0f + juce::jmin (0.15f, gr * 0.008f);
                for (int c = 0; c < nch; ++c)
                {
                    float y = ch[c][i] * g;
                    y = dc.d[c].process (shape (satTube, y * drive, all ? 0.04f : 0.01f) / drive);
                    ch[c][i] = y * post;
                }
            }
            meter = mx;
        }
    };

    struct OptoComp : Module   // PEAKRED MODE GAIN EMPHASIS SPEED
    {
        Biquad emph[2]; float rms = 0, gr = 0, mem = 0; float atk = 0, fastR = 0, slowR = 0, memC = 0;
        void reset() override { emph[0].reset(); emph[1].reset(); rms = gr = mem = 0; forceUpdate(); }
        void process (float* const* ch, int nch, int n, const float* v) noexcept override
        {
            if (changed (v))
            {
                emph[0].setHighShelf (fs, 3000, v[3] * 1.5, 0.7); emph[1].copyCoefs (emph[0]);
                const int sp = (int) v[4]; const double mul = sp == 0 ? 1.6 : (sp == 2 ? 0.5 : 1.0);
                atk = coef (10.0 * mul, fs); fastR = coef (70.0 * mul, fs); slowR = coef (1600.0 * mul, fs); memC = coef (900.0, fs);
            }
            const bool lim = v[1] > 0.5f;
            const float thr = -8.0f - v[0] * 0.34f, ratio = lim ? 12.0f : 3.0f;
            const float post = dbToGain (v[2] + juce::jmin (12.0f, v[0] * 0.14f) + (lim ? 1.5f : 0.0f));
            const float rc = coef (8.0, fs);
            float mx = 0;
            for (int i = 0; i < n; ++i)
            {
                float e = 0;
                for (int c = 0; c < nch; ++c) { const float s = emph[c].process (ch[c][i]); e = juce::jmax (e, s * s); }
                rms = e + rc * (rms - e);
                const float target = grDb (10.0f * std::log10 (rms + 1e-12f), thr, ratio, 8.0f);
                mem = (gr > 3.0f ? 1.0f : 0.0f) + memC * (mem - (gr > 3.0f ? 1.0f : 0.0f));
                const float rel = fastR + (slowR - fastR) * juce::jlimit (0.0f, 1.0f, mem);
                gr = target + (target > gr ? atk : rel) * (gr - target);
                mx = juce::jmax (mx, gr);
                const float g = dbToGain (-gr) * post;
                for (int c = 0; c < nch; ++c) ch[c][i] *= g;
            }
            meter = mx;
        }
    };

    struct VCAComp : Module   // THRESH RATIO ATTACK RELEASE AUTO KNEE SCHPF MAKEUP
    {
        Biquad sc[2]; GRSmooth s; PeakDet pd; float mem = 0, fastR = 0, slowR = 0, memC = 0;
        void reset() override { sc[0].reset(); sc[1].reset(); s.gr = 0; pd.v = 0; pd.set (fs, 20.0); mem = 0; forceUpdate(); }
        void process (float* const* ch, int nch, int n, const float* v) noexcept override
        {
            const bool autoR = v[4] > 0.5f;
            if (changed (v))
            {
                sc[0].setHighPass (fs, v[6], 0.7071); sc[1].copyCoefs (sc[0]);
                s.set (fs, v[2], v[3]); fastR = coef (juce::jmax (30.0f, v[3] * 0.25f), fs); slowR = coef (v[3] * 1.6f, fs); memC = coef (600.0, fs);
            }
            const float ratio = v[1] >= 19.5f ? 1000.0f : v[1];
            const float autoMk = juce::jmin (10.0f, 0.42f * -v[0] * (1.0f - 1.0f / ratio));
            const float post = dbToGain (v[7] + autoMk);
            float mx = 0;
            for (int i = 0; i < n; ++i)
            {
                float lvl = 0;
                for (int c = 0; c < nch; ++c) lvl = juce::jmax (lvl, std::abs (sc[c].process (ch[c][i])));
                lvl = pd.process (lvl);
                const float target = grDb (lin2db (lvl), v[0], ratio, v[5]);
                if (autoR)
                {
                    mem = (s.gr > 2.0f ? 1.0f : 0.0f) + memC * (mem - (s.gr > 2.0f ? 1.0f : 0.0f));
                    s.r = fastR + (slowR - fastR) * mem;
                }
                const float gr = s.process (target); mx = juce::jmax (mx, gr);
                const float g = dbToGain (-gr) * post;
                for (int c = 0; c < nch; ++c) ch[c][i] *= g;
            }
            meter = mx;
        }
    };

    struct BusComp : Module   // THRESH RATIO ATTACK RELEASE MAKEUP
    {
        Biquad sc[2]; GRSmooth s; PeakDet pd; float mem = 0, fastR = 0, slowR = 0, memC = 0; bool autoR = false;
        void reset() override { sc[0].reset(); sc[1].reset(); s.gr = 0; pd.v = 0; pd.set (fs, 25.0); mem = 0; forceUpdate(); }
        void process (float* const* ch, int nch, int n, const float* v) noexcept override
        {
            static const float ratios[3] = { 2, 4, 10 }, atks[6] = { 0.1f, 0.3f, 1, 3, 10, 30 }, rels[5] = { 100, 300, 600, 1200, 0 };
            const int ri = juce::jlimit (0, 2, (int) v[1]), ai = juce::jlimit (0, 5, (int) v[2]), li = juce::jlimit (0, 4, (int) v[3]);
            if (changed (v))
            {
                sc[0].setHighPass (fs, 60, 0.7071); sc[1].copyCoefs (sc[0]);
                autoR = li == 4;
                s.set (fs, atks[ai], autoR ? 300.0 : rels[li]);
                fastR = coef (100.0, fs); slowR = coef (1200.0, fs); memC = coef (500.0, fs);
            }
            const float ratio = ratios[ri];
            const float post = dbToGain (v[4] + juce::jmin (8.0f, 0.38f * -v[0] * (1.0f - 1.0f / ratio)));
            float mx = 0;
            for (int i = 0; i < n; ++i)
            {
                float lvl = 0;
                for (int c = 0; c < nch; ++c) lvl = juce::jmax (lvl, std::abs (sc[c].process (ch[c][i])));
                lvl = pd.process (lvl);
                const float target = grDb (lin2db (lvl), v[0], ratio, 4.0f);
                if (autoR) { mem = (s.gr > 1.5f ? 1.0f : 0.0f) + memC * (mem - (s.gr > 1.5f ? 1.0f : 0.0f)); s.r = fastR + (slowR - fastR) * mem; }
                const float gr = s.process (target); mx = juce::jmax (mx, gr);
                const float g = dbToGain (-gr) * post;
                for (int c = 0; c < nch; ++c) ch[c][i] *= g;
            }
            meter = mx;
        }
    };

    struct PeakComp : Module   // THRESH RATIO RELEASE KNEE MAKEUP
    {
        GRSmooth s;
        void reset() override { s.gr = 0; forceUpdate(); }
        void process (float* const* ch, int nch, int n, const float* v) noexcept override
        {
            if (changed (v)) s.set (fs, 0.05, v[2]);
            const float post = dbToGain (v[4] + juce::jmin (8.0f, 0.3f * -v[0] * (1.0f - 1.0f / v[1])));
            float mx = 0;
            for (int i = 0; i < n; ++i)
            {
                float lvl = 0;
                for (int c = 0; c < nch; ++c) lvl = juce::jmax (lvl, std::abs (ch[c][i]));
                const float gr = s.process (grDb (lin2db (lvl), v[0], v[1], v[3])); mx = juce::jmax (mx, gr);
                const float g = dbToGain (-gr) * post;
                for (int c = 0; c < nch; ++c) ch[c][i] *= g;
            }
            meter = mx;
        }
    };

    struct Leveler : Module   // TARGET RANGE SPEED FLOOR OUTPUT
    {
        float rms = 0, gdb = 0, sm = 0, rc = 0;
        void reset() override { rms = 0; gdb = 0; forceUpdate(); }
        void process (float* const* ch, int nch, int n, const float* v) noexcept override
        {
            if (changed (v)) { static const float sp[3] = { 600, 250, 80 }; sm = coef (sp[juce::jlimit (0, 2, (int) v[2])], fs); rc = coef (40.0, fs); }
            const float out = dbToGain (v[4]);
            for (int i = 0; i < n; ++i)
            {
                float e = 0; for (int c = 0; c < nch; ++c) e = juce::jmax (e, ch[c][i] * ch[c][i]);
                rms = e + rc * (rms - e);
                const float l = 10.0f * std::log10 (rms + 1e-12f);
                if (l > v[3])
                {
                    const float t = juce::jlimit (-v[1], v[1], v[0] - l);
                    gdb = t + sm * (gdb - t);
                }
                const float g = dbToGain (gdb) * out;
                for (int c = 0; c < nch; ++c) ch[c][i] *= g;
            }
            meter = -gdb;
        }
    };

    struct Gate : Module   // THRESH RANGE RATIO ATTACK HOLD RELEASE SCHPF
    {
        Biquad sc[2]; float env = 0, g = 1, holdCnt = 0, ea = 0, er = 0, ga = 0, gr = 0;
        void reset() override { sc[0].reset(); sc[1].reset(); env = 0; g = 1; holdCnt = 0; forceUpdate(); }
        void process (float* const* ch, int nch, int n, const float* v) noexcept override
        {
            if (changed (v)) { sc[0].setHighPass (fs, v[6], 0.7071); sc[1].copyCoefs (sc[0]); ea = coef (0.3, fs); er = coef (25.0, fs); ga = coef (v[3], fs); gr = coef (v[5], fs); }
            const float holdS = v[4] * 0.001f * (float) fs;
            for (int i = 0; i < n; ++i)
            {
                float lvl = 0; for (int c = 0; c < nch; ++c) lvl = juce::jmax (lvl, std::abs (sc[c].process (ch[c][i])));
                env = lvl + (lvl > env ? ea : er) * (env - lvl);
                const float l = lin2db (env);
                float tdb = 0;
                if (l < v[0]) tdb = v[2] >= 19.5f ? v[1] : juce::jmin (v[1], (v[0] - l) * (v[2] - 1.0f));
                float target = dbToGain (-tdb);
                if (tdb <= 0.01f) holdCnt = holdS;
                else if (holdCnt > 0) { holdCnt -= 1.0f; target = 1.0f; }
                g = target + (target > g ? ga : gr) * (g - target);
                for (int c = 0; c < nch; ++c) ch[c][i] *= g;
            }
            meter = -lin2db (g);
        }
    };

    // ============================================================== COLOR
    struct Tilt { BQ2 lo, hi; void reset() { lo.reset(); hi.reset(); } void set (double fs, float t, float pivot = 900) { Biquad b; b.setLowShelf (fs, pivot * 0.4f, -t * 0.7, 0.6); lo.copy (b); b.setHighShelf (fs, pivot * 2.0f, t * 0.7, 0.6); hi.copy (b); }
                  inline float p (int c, float x) noexcept { return hi.b[c].process (lo.b[c].process (x)); } };

    struct AnalogSat : Module   // DRIVE TYPE MIX TONE OUTPUT
    {
        BQ2 em, de; Tilt tilt; DC2 dc;
        void reset() override { em.reset(); de.reset(); tilt.reset(); dc.prepare (fs); forceUpdate(); }
        void process (float* const* ch, int nch, int n, const float* v) noexcept override
        {
            const int ty = (int) v[1];
            if (changed (v))
            {
                Biquad t;
                if (ty == 1) { t.setHighShelf (fs, 3000, 3.0, 0.7); em.copy (t); t.setHighShelf (fs, 3000, -3.5, 0.7); de.copy (t); }
                else { t.setPassthrough(); em.copy (t); de.copy (t); }
                tilt.set (fs, v[3]);
            }
            const float k = dbToGain (v[0] * 2.2f), comp = satComp (k), mix = v[2] / 100.0f, out = dbToGain (v[4]);
            const int mode = ty == 0 ? satTube : (ty == 1 ? satTape : satFet);
            for (int c = 0; c < nch; ++c)
            {
                float* x = ch[c];
                for (int i = 0; i < n; ++i)
                {
                    float s = em.b[c].process (x[i]);
                    s = shape (mode, s * k, ty == 0 ? 0.15f * juce::jmin (1.0f, v[0] / 5.0f) : 0.0f) * comp;
                    if (ty == 0) s = dc.d[c].process (s);
                    s = de.b[c].process (s);
                    x[i] = tilt.p (c, x[i] + (s - x[i]) * mix) * out;
                }
            }
        }
    };

    struct TubeSat : Module   // DRIVE BIAS TONE MIX OUTPUT
    {
        Tilt tilt; DC2 dc;
        void reset() override { tilt.reset(); dc.prepare (fs); forceUpdate(); }
        void process (float* const* ch, int nch, int n, const float* v) noexcept override
        {
            if (changed (v)) tilt.set (fs, v[2]);
            const float k = dbToGain (v[0] * 2.2f), comp = satComp (k), b = v[1] / 10.0f * 0.6f * juce::jmin (1.0f, v[0] / 5.0f), mix = v[3] / 100.0f, out = dbToGain (v[4]);
            for (int c = 0; c < nch; ++c)
            {
                float* x = ch[c];
                for (int i = 0; i < n; ++i)
                {
                    const float s = dc.d[c].process (shape (satTube, x[i] * k, b) * comp);
                    x[i] = tilt.p (c, x[i] + (s - x[i]) * mix) * out;
                }
            }
        }
    };

    struct TapeSat : Module   // AMOUNT SPEED WOW FLUTTER TONE
    {
        BQ2 bump, hf, em, de; Tilt tilt; DLine d[2]; float ph1 = 0, ph2 = 0, drift = 0, driftT = 0; Rand rnd; int base = 0, cnt = 0;
        void alloc() override { for (auto& x : d) x.prepare ((int) (fs * 0.012)); base = juce::roundToInt (fs * 0.003); }
        void reset() override { bump.reset(); hf.reset(); em.reset(); de.reset(); tilt.reset(); for (auto& x : d) x.clear(); forceUpdate(); }
        int latency() const override { return base - 1; }
        void process (float* const* ch, int nch, int n, const float* v) noexcept override
        {
            const int sp = (int) v[1];
            if (changed (v))
            {
                static const float bf[3] = { 70, 50, 40 }, bg[3] = { 2.5f, 1.6f, 1.0f }, lp[3] = { 10000, 15000, 20000 };
                Biquad t; t.setPeak (fs, bf[sp], bg[sp], 1.0); bump.copy (t);
                t.setLowPass (fs, lp[sp], 0.6); hf.copy (t);
                t.setHighShelf (fs, 2500, 3.0, 0.7); em.copy (t); t.setHighShelf (fs, 2500, -3.0, 0.7); de.copy (t);
                tilt.set (fs, v[4]);
            }
            const float k = dbToGain (v[0] * 1.8f), comp = satComp (k);
            const float wowA = v[2] / 100.0f * 0.0035f * (float) fs / (kTwoPi * 0.55f);
            const float flA = v[3] / 100.0f * 0.0009f * (float) fs / (kTwoPi * 7.0f);
            const float i1 = (float) (kTwoPi * 0.55 / fs), i2 = (float) (kTwoPi * 7.0 / fs);
            for (int i = 0; i < n; ++i)
            {
                ph1 += i1; ph2 += i2; if (ph1 > kTwoPi) ph1 -= kTwoPi; if (ph2 > kTwoPi) ph2 -= kTwoPi;
                if (++cnt >= 512) { cnt = 0; driftT = rnd.next() * 0.4f; }
                drift += (driftT - drift) * 0.0005f;
                const float dl = (float) base + wowA * (std::sin (ph1) + drift) + flA * std::sin (ph2);
                for (int c = 0; c < nch; ++c)
                {
                    float s = em.b[c].process (ch[c][i]);
                    s = shape (satTape, s * k) * comp;
                    s = de.b[c].process (s);
                    s = hf.b[c].process (bump.b[c].process (s));
                    d[c].push (s);
                    ch[c][i] = tilt.p (c, d[c].tap (dl));
                }
            }
        }
    };

    struct IronSat : Module   // DRIVE FOCUS IRON MIX OUTPUT
    {
        BQ2 lp; DC2 dc;
        void reset() override { lp.reset(); dc.prepare (fs); forceUpdate(); }
        void process (float* const* ch, int nch, int n, const float* v) noexcept override
        {
            if (changed (v)) { Biquad t; t.setLowPass (fs, v[1], 0.6); lp.copy (t); }
            const float k = dbToGain (v[0] * 2.0f), comp = satComp (k), iron = v[2] / 10.0f, kl = 1.0f + iron * 8.0f, mix = v[3] / 100.0f, out = dbToGain (v[4]);
            for (int c = 0; c < nch; ++c)
            {
                float* x = ch[c];
                for (int i = 0; i < n; ++i)
                {
                    const float lo = lp.b[c].process (x[i]);
                    float s = x[i] - lo + shape (satTube, lo * kl, 0.1f * iron) / kl * (1.0f + iron * 0.4f);
                    s = dc.d[c].process (shape (satTanh, s * k) * comp);
                    x[i] = (x[i] + (s - x[i]) * mix) * out;
                }
            }
        }
    };

    struct Exciter : Module   // AMOUNT FREQ MODE AIR MIX
    {
        BQ2 h1, h2, air;
        void reset() override { h1.reset(); h2.reset(); air.reset(); forceUpdate(); }
        void process (float* const* ch, int nch, int n, const float* v) noexcept override
        {
            if (changed (v)) { Biquad t; t.setHighPass (fs, v[1], 0.7071); h1.copy (t); h2.copy (t); t.setHighShelf (fs, 12000, v[3] * 0.6, 0.7); air.copy (t); }
            const int mode = (int) v[2]; const float amt = v[0] / 10.0f, mix = v[4] / 100.0f;
            for (int c = 0; c < nch; ++c)
            {
                float* x = ch[c];
                for (int i = 0; i < n; ++i)
                {
                    const float hp = h1.b[c].process (x[i]);
                    float hm;
                    if (mode == 0) hm = shape (satTube, hp * 4.0f, 0.3f);
                    else if (mode == 1) hm = shape (satTape, hp * 5.0f);
                    else hm = std::abs (hp) * 2.0f;
                    hm = h2.b[c].process (hm);
                    const float y = air.b[c].process (x[i] + hm * amt * 0.35f);
                    x[i] = x[i] + (y - x[i]) * mix;
                }
            }
        }
    };

    struct SoftClipper : Module   // DRIVE CEILING SHAPE OUTPUT MIX
    {
        void process (float* const* ch, int nch, int n, const float* v) noexcept override
        {
            const float g = dbToGain (v[0]), c0 = dbToGain (v[1]), knee = c0 * (0.95f - v[2] * 0.06f), out = dbToGain (v[3]) / std::pow (g, 0.6f), mix = v[4] / 100.0f;
            float mx = 0;
            for (int c = 0; c < nch; ++c)
            {
                float* x = ch[c];
                for (int i = 0; i < n; ++i)
                {
                    const float s = x[i] * g, a = std::abs (s);
                    float y = s;
                    if (a > knee) { const float r = c0 - knee; y = std::copysign (knee + r * clampTanh ((a - knee) / juce::jmax (1e-4f, r)), s); mx = juce::jmax (mx, a - std::abs (y)); }
                    x[i] = x[i] + (y * out - x[i]) * mix;
                }
            }
            meter = lin2db (1.0f + mx);
        }
    };

    struct HardClipper : Module   // DRIVE CEILING OUTPUT MIX
    {
        void process (float* const* ch, int nch, int n, const float* v) noexcept override
        {
            const float g = dbToGain (v[0]), c0 = dbToGain (v[1]), out = dbToGain (v[2]) / std::pow (g, 0.6f), mix = v[3] / 100.0f;
            for (int c = 0; c < nch; ++c) { float* x = ch[c]; for (int i = 0; i < n; ++i) { const float y = juce::jlimit (-c0, c0, x[i] * g); x[i] = x[i] + (y * out - x[i]) * mix; } }
        }
    };

    struct BitCrusher : Module   // BITS RATE TONE JITTER MIX
    {
        BQ2 lp; float hold[2] {}, ph = 0; Rand rnd;
        void reset() override { lp.reset(); hold[0] = hold[1] = 0; ph = 0; forceUpdate(); }
        void process (float* const* ch, int nch, int n, const float* v) noexcept override
        {
            if (changed (v)) { Biquad t; t.setLowPass (fs, v[2], 0.7071); lp.copy (t); }
            const float step = 2.0f / std::pow (2.0f, v[0]), inc = juce::jmin (1.0f, v[1] / (float) fs), jit = v[3] / 10.0f, mix = v[4] / 100.0f;
            for (int i = 0; i < n; ++i)
            {
                ph += inc * (1.0f + jit * 0.5f * rnd.next());
                const bool take = ph >= 1.0f; if (take) ph -= 1.0f;
                for (int c = 0; c < nch; ++c)
                {
                    if (take) hold[c] = std::round (ch[c][i] / step) * step;
                    const float y = lp.b[c].process (hold[c]);
                    ch[c][i] = ch[c][i] + (y - ch[c][i]) * mix;
                }
            }
        }
    };

    struct LoFi : Module   // AMOUNT MODE NOISE WOBBLE TONE MIX
    {
        BQ2 hp, lp, n1; Tilt tilt; DLine d[2], dd[2]; Rand rnd; float env = 0, ph = 0, crackle = 0; int base = 0;
        void alloc() override { for (auto& x : d) x.prepare ((int) (fs * 0.012)); for (auto& x : dd) x.prepare ((int) (fs * 0.012)); base = juce::roundToInt (fs * 0.004); }
        void reset() override { hp.reset(); lp.reset(); n1.reset(); tilt.reset(); for (auto& x : d) x.clear(); for (auto& x : dd) x.clear(); env = 0; forceUpdate(); }
        int latency() const override { return base - 1; }
        void process (float* const* ch, int nch, int n, const float* v) noexcept override
        {
            const int mode = (int) v[1]; const float a = v[0] / 10.0f;
            if (changed (v))
            {
                Biquad t;
                float h = 20, l = 20000;
                if (mode == 0) { h = 250 + a * 200; l = 4200 - a * 1400; }
                else if (mode == 1) { h = 350 + a * 250; l = 6500 - a * 2500; }
                else if (mode == 2) { h = 40 + a * 60; l = 13000 - a * 6000; }
                else { h = 60 + a * 80; l = 11000 - a * 5000; }
                t.setHighPass (fs, h, 0.7071); hp.copy (t); t.setLowPass (fs, l, mode <= 1 ? 1.0 : 0.7071); lp.copy (t);
                t.setBandPass (fs, mode == 2 ? 3000 : 6000, 0.7); n1.copy (t);
                tilt.set (fs, v[4]);
            }
            const float k = 1.0f + a * (mode <= 1 ? 4.0f : 2.0f), comp = satComp (k), mix = v[5] / 100.0f, nz = v[2] / 10.0f * 0.02f;
            const float wob = v[3] / 10.0f * (mode == 2 ? 0.0025f : 0.004f) * (float) fs / (kTwoPi * 0.6f);
            const float inc = (float) (kTwoPi * (mode == 3 ? 0.9 : 0.55) / fs), ec = coef (30.0, fs);
            for (int i = 0; i < n; ++i)
            {
                ph += inc; if (ph > kTwoPi) ph -= kTwoPi;
                float lvl = 0; for (int c = 0; c < nch; ++c) lvl = juce::jmax (lvl, std::abs (ch[c][i]));
                env = lvl + ec * (env - lvl);
                float noise = rnd.next() * nz;
                if (mode == 2 && rnd.next() > 0.9992f) crackle = rnd.next() * 0.4f;
                noise += crackle * nz * 6.0f; crackle *= 0.9f;
                noise *= juce::jmin (1.0f, env * 4.0f);
                const float dl = (float) base + wob * std::sin (ph);
                for (int c = 0; c < nch; ++c)
                {
                    float s = lp.b[c].process (hp.b[c].process (ch[c][i]));
                    s = shape (mode <= 1 ? satFet : satTape, s * k) * comp;
                    s += n1.b[c].process (noise);
                    d[c].push (s);
                    const float y = tilt.p (c, d[c].tap (dl));
                    dd[c].push (ch[c][i]);
                    const float dry = dd[c].tapInt (base);
                    ch[c][i] = dry + (y - dry) * mix;
                }
            }
        }
    };

    // ============================================================== VOZ
    struct DeEsser : Module   // THRESH RANGE FREQ MODE LISTEN
    {
        Biquad sc[2], lp[2]; Env env; float gr = 0;
        void reset() override { for (auto& b : sc) b.reset(); for (auto& b : lp) b.reset(); env.v = 0; gr = 0; forceUpdate(); }
        void process (float* const* ch, int nch, int n, const float* v) noexcept override
        {
            const bool wide = v[3] > 0.5f, listen = v[4] > 0.5f;
            if (changed (v)) { sc[0].setHighPass (fs, v[2] * 0.8f, 0.7071); sc[1].copyCoefs (sc[0]); lp[0].setLowPass (fs, v[2] * 0.8f, 0.7071); lp[1].copyCoefs (lp[0]); env.set (fs, 0.4, 70.0); }
            const float ga = coef (0.5, fs), gl = coef (60.0, fs);
            float mx = 0;
            for (int i = 0; i < n; ++i)
            {
                float lvl = 0; float hi[2] {}, lo[2] {};
                for (int c = 0; c < nch; ++c) { lo[c] = lp[c].process (ch[c][i]); hi[c] = ch[c][i] - lo[c]; lvl = juce::jmax (lvl, std::abs (sc[c].process (ch[c][i]))); }
                const float e = env.process (lvl);
                const float over = lin2db (e) - v[0];
                const float target = over > 0 ? juce::jmin (v[1], over * 0.8f) : 0.0f;
                gr = target + (target > gr ? ga : gl) * (gr - target); mx = juce::jmax (mx, gr);
                const float g = dbToGain (-gr);
                for (int c = 0; c < nch; ++c)
                {
                    if (listen) ch[c][i] = hi[c];
                    else ch[c][i] = wide ? ch[c][i] * g : lo[c] + hi[c] * g;
                }
            }
            meter = mx;
        }
    };

    struct Enhancer : Module   // AMOUNT BODY CLARITY AIR SMOOTH
    {
        BQ2 body, mud, pres, air, exh, ssb; Biquad sss[2]; Env env;
        void reset() override { body.reset(); mud.reset(); pres.reset(); air.reset(); exh.reset(); ssb.reset(); sss[0].reset(); sss[1].reset(); env.v = 0; forceUpdate(); }
        void process (float* const* ch, int nch, int n, const float* v) noexcept override
        {
            const float a = v[0] / 5.0f;
            if (changed (v))
            {
                Biquad t;
                t.setPeak (fs, 220, v[1] * 0.35 * a, 0.8); body.copy (t);
                t.setPeak (fs, 420, -v[2] * 0.3 * a, 1.0); mud.copy (t);
                t.setPeak (fs, 3000, v[2] * 0.28 * a, 0.8); pres.copy (t);
                t.setHighShelf (fs, 11000, v[3] * 0.4 * a, 0.7); air.copy (t);
                t.setHighPass (fs, 3000, 0.7071); exh.copy (t);
                sss[0].setBandPass (fs, 7000, 1.2); sss[1].copyCoefs (sss[0]); env.set (fs, 0.5, 60);
                t.setHighPass (fs, 5500, 0.7071); ssb.copy (t);
            }
            const float ex = v[2] / 10.0f * 0.08f * a, smoothRange = v[4] * 1.0f * a;
            float mx = 0;
            for (int i = 0; i < n; ++i)
            {
                float lvl = 0; for (int c = 0; c < nch; ++c) lvl = juce::jmax (lvl, std::abs (sss[c].process (ch[c][i])));
                const float e = env.process (lvl);
                const float gr = juce::jlimit (0.0f, smoothRange, (lin2db (e) + 30.0f) * 0.5f); mx = juce::jmax (mx, gr);
                const float sg = dbToGain (-gr) - 1.0f;
                for (int c = 0; c < nch; ++c)
                {
                    float s = air.b[c].process (pres.b[c].process (mud.b[c].process (body.b[c].process (ch[c][i]))));
                    s += shape (satTube, exh.b[c].process (s) * 3.0f, 0.2f) * ex;
                    s += ssb.b[c].process (s) * sg;
                    ch[c][i] = s;
                }
            }
            meter = mx;
        }
    };

    struct Presence : Module   // PRESENCE FOCUS FREQ MUDCUT
    {
        BQ2 bell, mud, exh; Biquad bp[2]; Env be, fe; float cur = -100; int cnt = 0;
        void reset() override { bell.reset(); mud.reset(); exh.reset(); bp[0].reset(); bp[1].reset(); be.v = fe.v = 0; cur = -100; cnt = 0; forceUpdate(); }
        void process (float* const* ch, int nch, int n, const float* v) noexcept override
        {
            if (changed (v))
            {
                Biquad t; t.setPeak (fs, 300, -v[3] * 0.7, 1.0); mud.copy (t);
                bp[0].setBandPass (fs, v[2], 1.0); bp[1].copyCoefs (bp[0]); t.setHighPass (fs, v[2], 0.7071); exh.copy (t);
                be.set (fs, 5, 120); fe.set (fs, 5, 120); cur = -100;
            }
            const float q = 0.5f + v[1] * 0.25f;
            for (int i = 0; i < n; ++i)
            {
                float bl = 0, fl = 0;
                for (int c = 0; c < nch; ++c) { bl = juce::jmax (bl, std::abs (bp[c].process (ch[c][i]))); fl = juce::jmax (fl, std::abs (ch[c][i])); }
                const float b = be.process (bl), f = fe.process (fl);
                if (++cnt >= 32 || cur < -50)
                {
                    cnt = 0;
                    const float hot = juce::jmax (0.0f, lin2db (b) - (lin2db (f) - 9.0f));
                    const float boost = v[0] * 0.8f / (1.0f + hot / 5.0f);
                    if (std::abs (boost - cur) > 0.05f) { cur = boost; Biquad t; t.setPeak (fs, v[2], cur, q); bell.copy (t); }
                    meter = v[0] * 0.8f - cur;
                }
                for (int c = 0; c < nch; ++c)
                {
                    float s = bell.b[c].process (mud.b[c].process (ch[c][i]));
                    s += shape (satTube, exh.b[c].process (s) * 2.0f, 0.2f) * v[0] * 0.006f;
                    ch[c][i] = s;
                }
            }
        }
    };

    struct AirGen : Module   // AIR FREQ SHINE SMOOTH
    {
        BQ2 shelf, h1, h2; Biquad sc[2]; Env env;
        void reset() override { shelf.reset(); h1.reset(); h2.reset(); sc[0].reset(); sc[1].reset(); env.v = 0; forceUpdate(); }
        void process (float* const* ch, int nch, int n, const float* v) noexcept override
        {
            if (changed (v))
            {
                Biquad t; t.setHighShelf (fs, v[1], v[0] * 1.0, 0.7); shelf.copy (t);
                t.setHighPass (fs, v[1] * 0.5f, 0.7071); h1.copy (t); t.setHighPass (fs, v[1], 0.7071); h2.copy (t);
                sc[0].setBandPass (fs, 7000, 1.0); sc[1].copyCoefs (sc[0]); env.set (fs, 0.5, 50);
            }
            const float sh = v[2] / 10.0f * 0.25f, sm = v[3];
            float mx = 0;
            for (int i = 0; i < n; ++i)
            {
                float lvl = 0; for (int c = 0; c < nch; ++c) lvl = juce::jmax (lvl, std::abs (sc[c].process (ch[c][i])));
                const float gr = juce::jlimit (0.0f, sm * 1.2f, (lin2db (env.process (lvl)) + 28.0f) * 0.6f); mx = juce::jmax (mx, gr);
                const float duck = dbToGain (-gr);
                for (int c = 0; c < nch; ++c)
                {
                    const float x = ch[c][i];
                    float s = shelf.b[c].process (x);
                    const float gen = h2.b[c].process (shape (satTube, h1.b[c].process (x) * 3.0f, 0.25f));
                    s += gen * sh;
                    ch[c][i] = x + (s - x) * duck;
                }
            }
            meter = mx;
        }
    };

    struct FormantShifter : Module   // SHIFT MIX TONE
    {
        FormantSTFT f[2]; DLine dry[2];
        void alloc() override { for (auto& x : f) x.prepare (fs); for (auto& d : dry) d.prepare (f[0].latency() + 4); }
        void reset() override { for (auto& x : f) x.clear(); for (auto& d : dry) d.clear(); }
        int latency() const override { return f[0].latency(); }
        void process (float* const* ch, int nch, int n, const float* v) noexcept override
        {
            const float r = std::pow (2.0f, v[0] / 12.0f), mix = v[1] / 100.0f;
            for (int c = 0; c < nch; ++c)
            {
                f[c].ratio = r; f[c].tilt = v[2];
                for (int i = 0; i < n; ++i)
                {
                    dry[c].push (ch[c][i]);
                    const float w = f[c].process (ch[c][i]);
                    const float d = dry[c].tapInt (f[c].latency());
                    ch[c][i] = d + (w - d) * mix;
                }
            }
        }
    };

    struct PitchCorrection : Module   // SPEED KEY SCALE AMOUNT HUMANIZE RANGE
    {
        PitchTracker tr; Shifter sh[2]; float shift = 0, target = 0, held = 0; int lastRange = -1, unv = 0; float base = 0;
        // la deteccion llega ~18 ms tarde: el audio se retrasa lo mismo para que la correccion caiga en su lugar
        void alloc() override { tr.prepare (fs); for (auto& s : sh) { s.prepare (fs); s.setWindow (fs, 22.0); } base = (float) (0.008 * fs); }
        void reset() override { tr.prepare (fs); for (auto& s : sh) { s.clear(); s.setWindow (fs, 22.0); } shift = target = held = 0; unv = 0; lastRange = -1; }
        int latency() const override { return juce::roundToInt (base + sh[0].win * 0.5f); }
        void process (float* const* ch, int nch, int n, const float* v) noexcept override
        {
            const int range = (int) v[5];
            if (range != lastRange) { lastRange = range; tr.setRange (range); }
            const auto& mask = scaleMask ((int) v[2]); const int key = (int) v[1];
            const float spd = coef (juce::jmax (0.5f, v[0]), fs), amt = v[3] / 100.0f, tol = v[4] / 100.0f * 0.35f;
            const float back = coef (40.0, fs);
            for (int i = 0; i < n; ++i)
            {
                float mono = 0; for (int c = 0; c < nch; ++c) mono += ch[c][i]; mono /= (float) nch;
                if (tr.push (mono))
                {
                    if (tr.voiced)
                    {
                        unv = 0;
                        const float m = 69.0f + 12.0f * std::log2 (tr.freq / 440.0f);
                        int best = juce::roundToInt (m); float bd = 100.0f;
                        for (int k = -6; k <= 6; ++k) { const int nn = juce::roundToInt (m) + k; if (mask[(size_t) (((nn - key) % 12 + 12) % 12)] && std::abs ((float) nn - m) < bd) { bd = std::abs ((float) nn - m); best = nn; } }
                        float corr = (float) best - m;
                        if (tol > 0.0f && std::abs (corr) < tol) corr *= std::abs (corr) / tol;
                        target = corr * amt; held = target;
                    }
                    else if (++unv > 3) target = 0.0f;
                }
                shift = target + (target == 0.0f ? back : spd) * (shift - target);
                const float ratio = std::pow (2.0f, shift / 12.0f);
                for (int c = 0; c < nch; ++c) ch[c][i] = sh[c].process (ch[c][i], ratio, base);
                meter = std::abs (shift) * 100.0f;
            }
        }
    };

    struct Doubler : Module   // AMOUNT DETUNE DELAY WIDTH VOICES
    {
        Shifter v4[4]; BQ2 hp, lp; float drift[4] {}, dT[4] {}; Rand rnd; int cnt = 0;
        void alloc() override { for (auto& s : v4) { s.prepare (fs); s.setWindow (fs, 30); } }
        void reset() override { for (auto& s : v4) s.clear(); hp.reset(); lp.reset(); for (auto& d : drift) d = 0; forceUpdate(); }
        void process (float* const* ch, int nch, int n, const float* v) noexcept override
        {
            if (changed (v)) { Biquad t; t.setHighPass (fs, 160, 0.7071); hp.copy (t); t.setLowPass (fs, 9000, 0.7071); lp.copy (t); }
            const int nv = v[4] > 0.5f ? 4 : 2; const float amt = v[0] / 100.0f * (nv == 4 ? 0.5f : 0.7f), w = v[3] / 100.0f;
            static const float sign[4] = { -1, 1, -0.6f, 0.6f }, dmul[4] = { 1.0f, 1.37f, 0.71f, 1.71f }, cs[4] = { -1, 1, 0.6f, -0.6f };
            for (int i = 0; i < n; ++i)
            {
                if (++cnt >= 2048) { cnt = 0; for (auto& t : dT) t = rnd.next(); }
                float mono = 0; for (int c = 0; c < nch; ++c) mono += ch[c][i]; mono /= (float) nch;
                float L = 0, R = 0;
                for (int k = 0; k < nv; ++k)
                {
                    drift[k] += (dT[k] - drift[k]) * 0.0003f;
                    const float cents = v[1] * (cs[k] + 0.35f * drift[k]);
                    const float y = v4[k].process (mono, std::pow (2.0f, cents / 1200.0f), (float) (v[2] * dmul[k] * 0.001 * fs) + 2.0f);
                    const float p = 0.5f + 0.5f * sign[k] * w;
                    L += y * (1.0f - p); R += y * p;
                }
                L = lp.b[0].process (hp.b[0].process (L)) * amt; R = lp.b[1].process (hp.b[1].process (R)) * amt;
                if (nch == 1) ch[0][i] += 0.5f * (L + R);
                else { ch[0][i] += L; ch[1][i] += R; }
            }
        }
    };

    struct Harmonizer : Module   // V1 V2 KEY SCALE LEVEL WIDTH
    {
        PitchTracker tr; Shifter s[2]; BQ2 hp; float semi[2] {}, tgt[2] {};
        void alloc() override { tr.prepare (fs); tr.setRange (1); for (auto& x : s) { x.prepare (fs); x.setWindow (fs, 24); } }
        void reset() override { tr.prepare (fs); tr.setRange (1); for (auto& x : s) x.clear(); hp.reset(); semi[0] = semi[1] = tgt[0] = tgt[1] = 0; forceUpdate(); }
        static int degSemis (int deg, bool minor)
        {
            static const int maj[7] = { 0, 2, 4, 5, 7, 9, 11 }, mnr[7] = { 0, 2, 3, 5, 7, 8, 10 };
            const int o = (int) std::floor (deg / 7.0); const int d = deg - o * 7;
            return o * 12 + (minor ? mnr[d] : maj[d]);
        }
        void process (float* const* ch, int nch, int n, const float* v) noexcept override
        {
            if (changed (v)) { Biquad t; t.setHighPass (fs, 140, 0.7071); hp.copy (t); }
            static const int degs[10] = { 0, -7, -4, -3, -2, 2, 3, 4, 5, 7 };
            const int key = (int) v[2]; const bool minor = v[3] > 0.5f; const float lvl = v[4] / 100.0f * 0.8f, w = v[5] / 100.0f;
            const float gl = coef (25.0, fs);
            for (int i = 0; i < n; ++i)
            {
                float mono = 0; for (int c = 0; c < nch; ++c) mono += ch[c][i]; mono /= (float) nch;
                if (tr.push (mono) && tr.voiced)
                {
                    const float m = 69.0f + 12.0f * std::log2 (tr.freq / 440.0f);
                    const int pc = ((juce::roundToInt (m) - key) % 12 + 12) % 12;
                    int deg = 0, bestD = 99;
                    for (int d = 0; d < 7; ++d) { const int dd = std::abs (degSemis (d, minor) - pc); if (dd < bestD) { bestD = dd; deg = d; } }
                    for (int k = 0; k < 2; ++k)
                    {
                        const int vi = juce::jlimit (0, 9, (int) v[k]);
                        tgt[k] = vi == 0 ? 0.0f : (float) (degSemis (deg + degs[vi], minor) - degSemis (deg, minor));
                    }
                }
                float L = 0, R = 0;
                for (int k = 0; k < 2; ++k)
                {
                    if ((int) v[k] == 0) continue;
                    semi[k] = tgt[k] + gl * (semi[k] - tgt[k]);
                    const float y = hp.b[0].process (s[k].process (mono, std::pow (2.0f, semi[k] / 12.0f), 2.0f)) * lvl;
                    const float p = 0.5f + (k == 0 ? -0.5f : 0.5f) * w;
                    L += y * (1.0f - p); R += y * p;
                }
                if (nch == 1) ch[0][i] += 0.5f * (L + R);
                else { ch[0][i] += L; ch[1][i] += R; }
            }
        }
    };

    // ============================================================== ESPACIO
    inline void wetDry (float mix, float& dry, float& wet) { dry = juce::jmin (1.0f, 2.0f * (1.0f - mix)); wet = juce::jmin (1.0f, 2.0f * mix); }

    struct Reverb : Module
    {
        int kind = 0;   // 0 plate, 1 hall, 2 room
        FDN fdn;
        explicit Reverb (int k) : kind (k) {}
        void alloc() override { fdn.prepare (fs); }
        void reset() override { fdn.clear(); forceUpdate(); }
        void process (float* const* ch, int nch, int n, const float* v) noexcept override
        {
            float decay, mixv, pred, damp, lowcut = 120, width = 1.0f, scale;
            if (kind == 0) { decay = v[0]; mixv = v[1]; pred = v[2]; damp = v[3]; lowcut = v[4]; width = v[5] / 100.0f; scale = 0.62f; }
            else if (kind == 1) { decay = v[0]; mixv = v[1]; pred = v[2]; damp = v[3]; lowcut = v[4]; scale = 0.9f + v[5] / 10.0f * 0.9f; }
            else if (kind == 2) { scale = 0.22f + v[0] / 10.0f * 0.45f; decay = v[1]; mixv = v[2]; pred = v[3]; damp = v[4]; width = v[5] / 100.0f; }
            else { decay = v[0]; mixv = v[1]; pred = v[2]; damp = v[3]; lowcut = v[4]; scale = 0.35f + v[5] / 10.0f * 0.4f; }
            if (changed (v))
                fdn.set (scale, decay, (kind == 3 ? 9000.0f : 16000.0f) * std::pow (0.12f, damp / 10.0f) + 1500.0f, lowcut, kind == 0 ? 0.8f : (kind == 1 ? 1.4f : (kind == 3 ? 1.0f : 0.6f)), kind == 0 ? 0.6f : 1.0f);
            float dry, wet; wetDry (mixv / 100.0f, dry, wet);
            wet *= kind == 2 ? 0.8f : (kind == 3 ? 0.7f : 0.6f);
            const float pd = pred * 0.001f * (float) fs;
            for (int i = 0; i < n; ++i)
            {
                float mono = 0; for (int c = 0; c < nch; ++c) mono += ch[c][i]; mono /= (float) nch;
                float l, r; fdn.process (mono, pd, l, r);
                const float m = 0.5f * (l + r), s = 0.5f * (l - r) * width;
                l = (m + s) * wet; r = (m - s) * wet;
                if (nch == 1) ch[0][i] = ch[0][i] * dry + 0.5f * (l + r);
                else { ch[0][i] = ch[0][i] * dry + l; ch[1][i] = ch[1][i] * dry + r; }
            }
        }
    };

    inline double syncMs (int idx, double bpm)
    {
        static const double beats[11] = { 0, 0.125, 0.25, 0.375, 1.0 / 3.0, 0.5, 0.75, 2.0 / 3.0, 1.0, 1.5, 2.0 };
        return beats[juce::jlimit (0, 10, idx)] * 60000.0 / juce::jmax (40.0, bpm);
    }

    struct SlapDelay : Module   // TIME FEEDBACK TONE WIDTH MIX
    {
        DLine d[2]; BQ2 lp; float tsm[2] {};
        void alloc() override { for (auto& x : d) x.prepare ((int) (fs * 0.4)); }
        void reset() override { for (auto& x : d) x.clear(); lp.reset(); tsm[0] = tsm[1] = 0; forceUpdate(); }
        void process (float* const* ch, int nch, int n, const float* v) noexcept override
        {
            if (changed (v)) { Biquad t; t.setLowPass (fs, v[2], 0.7071); lp.copy (t); }
            const float fb = v[1] / 100.0f; float dry, wet; wetDry (v[4] / 100.0f, dry, wet);
            const float base = v[0] * 0.001f * (float) fs, off = v[3] / 100.0f * 0.12f;
            const float target[2] = { base * (1.0f - off), base * (1.0f + off) };
            for (int i = 0; i < n; ++i)
            {
                float mono = 0; for (int c = 0; c < nch; ++c) mono += ch[c][i]; mono /= (float) nch;
                for (int c = 0; c < 2; ++c)
                {
                    tsm[c] = target[c] + 0.9995f * (tsm[c] - target[c]); if (tsm[c] < 1) tsm[c] = target[c];
                    const float y = d[c].tap (tsm[c]);
                    d[c].push (lp.b[c].process (mono + y * fb));
                    if (c < nch) ch[c][i] = ch[c][i] * dry + y * wet;
                }
            }
        }
    };

    struct TapeDelay : Module   // SYNC TIME FEEDBACK WOW SAT TONE MIX
    {
        DLine d[2]; BQ2 lp, hp; float tsm = 0, ph = 0;
        void alloc() override { for (auto& x : d) x.prepare ((int) (fs * 2.2)); }
        void reset() override { for (auto& x : d) x.clear(); lp.reset(); hp.reset(); tsm = 0; forceUpdate(); }
        void process (float* const* ch, int nch, int n, const float* v) noexcept override
        {
            if (changed (v)) { Biquad t; t.setLowPass (fs, v[5], 0.7071); lp.copy (t); t.setHighPass (fs, 160, 0.7071); hp.copy (t); }
            const int sync = (int) v[0];
            const double ms = sync == 0 ? v[1] : syncMs (sync, sh != nullptr ? sh->bpm.load() : 120.0);
            const float target = (float) juce::jmin (2.0 * fs, ms * 0.001 * fs);
            const float fb = v[2] / 100.0f, sat = 1.0f + v[4] / 10.0f * 2.5f; float dry, wet; wetDry (v[6] / 100.0f, dry, wet);
            const float wow = v[3] / 10.0f * 0.002f * (float) fs / (kTwoPi * 0.7f), inc = (float) (kTwoPi * 0.7 / fs);
            for (int i = 0; i < n; ++i)
            {
                tsm = target + 0.9997f * (tsm - target); if (tsm < 1) tsm = target;
                ph += inc; if (ph > kTwoPi) ph -= kTwoPi;
                const float dl = tsm + wow * (1.0f + std::sin (ph));
                float mono = 0; for (int c = 0; c < nch; ++c) mono += ch[c][i]; mono /= (float) nch;
                for (int c = 0; c < juce::jmax (1, nch); ++c)
                {
                    const float y = d[c].tap (dl * (c == 0 ? 1.0f : 1.01f));
                    float in = mono + y * fb;
                    in = shape (satTape, in * sat) / sat;
                    d[c].push (lp.b[c].process (hp.b[c].process (in)));
                    ch[c][i] = ch[c][i] * dry + y * wet;
                }
            }
        }
    };

    struct PingPong : Module   // SYNC TIME FEEDBACK TONE WIDTH MIX
    {
        DLine d[2]; BQ2 lp; float tsm = 0;
        void alloc() override { for (auto& x : d) x.prepare ((int) (fs * 2.2)); }
        void reset() override { for (auto& x : d) x.clear(); lp.reset(); tsm = 0; forceUpdate(); }
        void process (float* const* ch, int nch, int n, const float* v) noexcept override
        {
            if (changed (v)) { Biquad t; t.setLowPass (fs, v[3], 0.7071); lp.copy (t); }
            const int sync = (int) v[0];
            const double ms = sync == 0 ? v[1] : syncMs (sync, sh != nullptr ? sh->bpm.load() : 120.0);
            const float target = (float) juce::jmin (2.0 * fs, ms * 0.001 * fs);
            const float fb = v[2] / 100.0f, w = v[4] / 100.0f; float dry, wet; wetDry (v[5] / 100.0f, dry, wet);
            for (int i = 0; i < n; ++i)
            {
                tsm = target + 0.9997f * (tsm - target); if (tsm < 1) tsm = target;
                float mono = 0; for (int c = 0; c < nch; ++c) mono += ch[c][i]; mono /= (float) nch;
                const float yl = d[0].tap (tsm), yr = d[1].tap (tsm);
                d[0].push (lp.b[0].process (mono + yr * fb));
                d[1].push (lp.b[1].process (yl * fb));
                const float m = 0.5f * (yl + yr), s = 0.5f * (yl - yr) * w;
                if (nch == 1) ch[0][i] = ch[0][i] * dry + m * wet;
                else { ch[0][i] = ch[0][i] * dry + (m + s) * wet; ch[1][i] = ch[1][i] * dry + (m - s) * wet; }
            }
        }
    };

    struct Chorus : Module   // DEPTH RATE DELAY WIDTH MIX
    {
        DLine d[2]; float ph = 0;
        void alloc() override { for (auto& x : d) x.prepare ((int) (fs * 0.06)); }
        void reset() override { for (auto& x : d) x.clear(); ph = 0; }
        void process (float* const* ch, int nch, int n, const float* v) noexcept override
        {
            const float depth = v[0] / 10.0f * 0.004f * (float) fs, base = v[2] * 0.001f * (float) fs, inc = (float) (kTwoPi * v[1] / fs), w = v[3] / 100.0f;
            float dry, wet; wetDry (v[4] / 100.0f, dry, wet);
            for (int i = 0; i < n; ++i)
            {
                ph += inc; if (ph > kTwoPi) ph -= kTwoPi;
                float mono = 0; for (int c = 0; c < nch; ++c) mono += ch[c][i]; mono /= (float) nch;
                d[0].push (mono); d[1].push (mono);
                const float yl = d[0].tap (base + depth * (1.0f + std::sin (ph))), yr = d[1].tap (base + depth * (1.0f + std::cos (ph)));
                const float m = 0.5f * (yl + yr), s = 0.5f * (yl - yr) * w;
                if (nch == 1) ch[0][i] = ch[0][i] * dry + m * wet;
                else { ch[0][i] = ch[0][i] * dry + (m + s) * wet; ch[1][i] = ch[1][i] * dry + (m - s) * wet; }
            }
        }
    };

    struct Flanger : Module   // DEPTH RATE FEEDBACK MANUAL MIX
    {
        DLine d[2]; float ph = 0, fbs[2] {};
        void alloc() override { for (auto& x : d) x.prepare ((int) (fs * 0.03)); }
        void reset() override { for (auto& x : d) x.clear(); ph = 0; fbs[0] = fbs[1] = 0; }
        void process (float* const* ch, int nch, int n, const float* v) noexcept override
        {
            const float man = v[3] * 0.001f * (float) fs, depth = v[0] / 10.0f * man * 0.9f, inc = (float) (kTwoPi * v[1] / fs), fb = v[2] / 100.0f * 0.95f;
            float dry, wet; wetDry (v[4] / 100.0f, dry, wet);
            for (int i = 0; i < n; ++i)
            {
                ph += inc; if (ph > kTwoPi) ph -= kTwoPi;
                for (int c = 0; c < nch; ++c)
                {
                    const float lfo = std::sin (ph + (c == 1 ? 1.2f : 0.0f));
                    const float y = d[c].tap (juce::jmax (1.5f, man + depth * lfo));
                    d[c].push (ch[c][i] + clampTanh (y * fb));
                    ch[c][i] = ch[c][i] * dry + y * wet;
                }
            }
        }
    };

    struct StereoWidth : Module   // WIDTH MONOBASS HAAS BALANCE
    {
        Biquad lpS; DLine hz;
        void alloc() override { hz.prepare ((int) (fs * 0.025)); }
        void reset() override { lpS.reset(); hz.clear(); forceUpdate(); }
        void process (float* const* ch, int nch, int n, const float* v) noexcept override
        {
            if (nch < 2) return;
            if (changed (v)) lpS.setLowPass (fs, v[1], 0.7071);
            const bool mb = v[1] > 20.5f; const float w = v[0] / 100.0f, hs = v[2] * 0.001f * (float) fs, bal = v[3] / 100.0f;
            const float gl = bal > 0 ? 1.0f - bal : 1.0f, gr = bal < 0 ? 1.0f + bal : 1.0f;
            for (int i = 0; i < n; ++i)
            {
                float l = ch[0][i], r = ch[1][i];
                hz.push (r);
                if (hs >= 1.0f) r = hz.tap (hs + 1.0f);
                const float m = 0.5f * (l + r); float s = 0.5f * (l - r);
                if (mb) s -= lpS.process (s);
                s *= w;
                ch[0][i] = (m + s) * gl; ch[1][i] = (m - s) * gr;
            }
        }
    };

    // ============================================================== FINAL
    struct VocalLimiter : Module   // GAIN CEILING RELEASE CHARACTER
    {
        LookLimiter lim; int la = 0;
        void alloc() override { lim.prepare (fs, 5.0); }   // 5 ms: sin deformar los graves de la voz al empujar
        void reset() override { lim.clear(); forceUpdate(); }
        int latency() const override { return lim.latency(); }
        void process (float* const* ch, int nch, int n, const float* v) noexcept override
        {
            const int chr = (int) v[3];
            if (changed (v)) lim.setRelease (fs, chr == 2 ? v[2] * 0.5f : v[2]);
            const float g = dbToGain (v[0]), c0 = dbToGain (v[1]);
            float mn = 1.0f;
            for (int i = 0; i < n; ++i)
            {
                float l = ch[0][i] * g, r = (nch > 1 ? ch[1][i] : ch[0][i]) * g;
                if (chr == 1) { l = shape (satTube, l * 1.1f, 0.02f) / 1.1f; r = shape (satTube, r * 1.1f, 0.02f) / 1.1f; }
                else if (chr == 2) { const float k = c0 * 1.25f; l = k * clampTanh (l / k); r = k * clampTanh (r / k); }
                const float pk = juce::jmax (std::abs (l), std::abs (r));
                mn = juce::jmin (mn, lim.process (l, r, pk, c0));
                ch[0][i] = juce::jlimit (-c0, c0, l); if (nch > 1) ch[1][i] = juce::jlimit (-c0, c0, r);
            }
            meter = -lin2db (mn);
        }
    };

    struct PeakController : Module   // THRESH SPEED KNEE MODE
    {
        GRSmooth s; float rms = 0;
        void reset() override { s.gr = 0; rms = 0; forceUpdate(); }
        void process (float* const* ch, int nch, int n, const float* v) noexcept override
        {
            if (changed (v)) { const float sp = v[1] / 10.0f; s.set (fs, 5.0 * std::pow (0.02, sp), 300.0 * std::pow (0.1, sp)); }
            const bool rm = v[3] > 0.5f; const float rc = coef (10.0, fs);
            float mx = 0;
            for (int i = 0; i < n; ++i)
            {
                float lvl = 0; for (int c = 0; c < nch; ++c) lvl = juce::jmax (lvl, std::abs (ch[c][i]));
                float ldb;
                if (rm) { rms = lvl * lvl + rc * (rms - lvl * lvl); ldb = 10.0f * std::log10 (rms + 1e-12f) + 3.0f; }
                else ldb = lin2db (lvl);
                const float gr = s.process (grDb (ldb, v[0], 8.0f, v[2] * 0.8f)); mx = juce::jmax (mx, gr);
                const float g = dbToGain (-gr);
                for (int c = 0; c < nch; ++c) ch[c][i] *= g;
            }
            meter = mx;
        }
    };

    struct FinalTone : Module   // TILT LOW HIGH AIR WARMTH
    {
        Tilt tilt; BQ2 lo, hi, air; DC2 dc;
        void reset() override { tilt.reset(); lo.reset(); hi.reset(); air.reset(); dc.prepare (fs); forceUpdate(); }
        void process (float* const* ch, int nch, int n, const float* v) noexcept override
        {
            if (changed (v)) { tilt.set (fs, v[0], 1000); Biquad t; t.setLowShelf (fs, 100, v[1], 0.7); lo.copy (t); t.setHighShelf (fs, 8000, v[2], 0.7); hi.copy (t); t.setHighShelf (fs, 16000, v[3] * 0.5, 0.7); air.copy (t); }
            const float k = 1.0f + v[4] * 0.15f, comp = satComp (k);
            for (int c = 0; c < nch; ++c)
            {
                float* x = ch[c];
                for (int i = 0; i < n; ++i)
                {
                    float s = air.b[c].process (hi.b[c].process (lo.b[c].process (tilt.p (c, x[i]))));
                    x[i] = dc.d[c].process (shape (satTube, s * k, 0.05f * v[4] / 10.0f) * comp);
                }
            }
        }
    };

    struct OutputGain : Module   // GAIN PAN MODE PHASEL PHASER
    {
        void process (float* const* ch, int nch, int n, const float* v) noexcept override
        {
            const float g = dbToGain (v[0]), p = v[1] / 100.0f;
            const float gl = g * (p > 0 ? 1.0f - p : 1.0f) * (v[3] > 0.5f ? -1.0f : 1.0f), gr = g * (p < 0 ? 1.0f + p : 1.0f) * (v[4] > 0.5f ? -1.0f : 1.0f);
            const int mode = (int) v[2];
            if (nch < 2) { for (int i = 0; i < n; ++i) ch[0][i] *= g; return; }
            for (int i = 0; i < n; ++i)
            {
                float l = ch[0][i], r = ch[1][i];
                if (mode == 1) { l = r = 0.5f * (l + r); }
                else if (mode == 2) std::swap (l, r);
                ch[0][i] = l * gl; ch[1][i] = r * gr;
            }
        }
    };


    // ============================================================== V2
    struct MBComp : Module   // THRESH RATIO LOWTRIM LOWXO HIGHTRIM HIGHXO ATTACK RELEASE
    {
        Biquad l1[2], l2[2], m1[2], m2[2]; GRSmooth s[3]; PeakDet pd[3];
        void reset() override { for (auto* b : { l1, l2, m1, m2 }) { b[0].reset(); b[1].reset(); } for (auto& x : s) x.gr = 0; for (auto& d : pd) d.v = 0; pd[0].set (fs, 140.0); pd[1].set (fs, 45.0); pd[2].set (fs, 15.0); forceUpdate(); }
        void process (float* const* ch, int nch, int n, const float* v) noexcept override
        {
            if (changed (v))
            {
                for (int c = 0; c < 2; ++c) { l1[c].setLowPass (fs, v[3], 0.7071); l2[c].copyCoefs (l1[c]); m1[c].setLowPass (fs, v[5], 0.7071); m2[c].copyCoefs (m1[c]); }
                s[0].set (fs, v[6] * 1.6f, v[7] * 1.4f); s[1].set (fs, v[6], v[7]); s[2].set (fs, v[6] * 0.5f, v[7] * 0.7f);
            }
            const float r = v[1];
            const float mk = juce::jmin (8.0f, 0.36f * -v[0] * (1.0f - 1.0f / r));
            const float trim[3] = { dbToGain (v[2] + mk), dbToGain (mk), dbToGain (v[4] + mk) };
            const float thr[3] = { v[0] + 2.0f, v[0], v[0] - 2.0f };
            float mx = 0;
            for (int i = 0; i < n; ++i)
            {
                float b[3][2] {}; float lv[3] {};
                for (int c = 0; c < nch; ++c)
                {
                    const float x = ch[c][i];
                    const float lo = l2[c].process (l1[c].process (x)), rest = x - lo;
                    const float mid = m2[c].process (m1[c].process (rest)), hi = rest - mid;
                    b[0][c] = lo; b[1][c] = mid; b[2][c] = hi;
                    for (int k = 0; k < 3; ++k) lv[k] = juce::jmax (lv[k], std::abs (b[k][c]));
                }
                float g[3];
                for (int k = 0; k < 3; ++k) { const float gr = s[k].process (grDb (lin2db (pd[k].process (lv[k])), thr[k], r, 6.0f)); mx = juce::jmax (mx, gr); g[k] = dbToGain (-gr) * trim[k]; }
                for (int c = 0; c < nch; ++c) ch[c][i] = b[0][c] * g[0] + b[1][c] * g[1] + b[2][c] * g[2];
            }
            meter = mx;
        }
    };

    struct ParallelComp : Module   // THRESH RATIO ATTACK RELEASE BLEND DRIVE TONE
    {
        GRSmooth s; Tilt tilt; DC2 dc; PeakDet pd;
        void reset() override { s.gr = 0; pd.v = 0; pd.set (fs, 40.0); tilt.reset(); dc.prepare (fs); forceUpdate(); }
        void process (float* const* ch, int nch, int n, const float* v) noexcept override
        {
            if (changed (v)) { s.set (fs, v[2], v[3]); tilt.set (fs, v[6]); }
            const float mk = dbToGain (juce::jmin (24.0f, 0.75f * -v[0] * (1.0f - 1.0f / v[1])));
            const float blend = v[4] / 100.0f * 0.75f, k = 1.0f + v[5] * 0.5f, comp = satComp (k);
            float mx = 0;
            for (int i = 0; i < n; ++i)
            {
                float lvl = 0; for (int c = 0; c < nch; ++c) lvl = juce::jmax (lvl, std::abs (ch[c][i]));
                lvl = pd.process (lvl);
                const float gr = s.process (grDb (lin2db (lvl), v[0], v[1], 3.0f)); mx = juce::jmax (mx, gr);
                const float g = dbToGain (-gr) * mk;
                for (int c = 0; c < nch; ++c)
                {
                    float w = ch[c][i] * g;
                    w = dc.d[c].process (shape (satTube, w * k, 0.1f) * comp);
                    ch[c][i] += tilt.p (c, w) * blend;
                }
            }
            meter = mx;
        }
    };

    // armonicos reales: la banda se normaliza por su envolvente y pasa por polinomios de Chebyshev
    // (T_n(cos t) = cos(n t): cada orden genera exactamente su armonico)
    struct Harmonics : Module   // AMOUNT 2ND 3RD 4TH 5TH HIGH FOCUS MIX
    {
        BQ2 hp, hp2; Env env[2]; DC2 dc;
        void reset() override { hp.reset(); hp2.reset(); env[0].v = env[1].v = 0; dc.prepare (fs); forceUpdate(); }
        void process (float* const* ch, int nch, int n, const float* v) noexcept override
        {
            if (changed (v)) { Biquad t; t.setHighPass (fs, v[6], 0.7071); hp.copy (t); t.setHighPass (fs, v[6] * 1.6f, 0.7071); hp2.copy (t); env[0].set (fs, 0.05, 15.0); env[1].set (fs, 0.05, 15.0); }
            const float amt = v[0] / 10.0f * 0.55f, mix = v[7] / 100.0f;
            float a[9] {};
            a[2] = v[1] / 100.0f; a[3] = v[2] / 100.0f; a[4] = v[3] / 100.0f * 0.8f; a[5] = v[4] / 100.0f * 0.7f;
            a[6] = v[5] / 100.0f * 0.9f; a[7] = v[5] / 100.0f * 0.75f; a[8] = v[5] / 100.0f * 0.6f;
            for (int c = 0; c < nch; ++c)
            {
                float* x = ch[c];
                for (int i = 0; i < n; ++i)
                {
                    const float b = hp.b[c].process (x[i]);
                    const float e = env[c].process (std::abs (b)) + 1.0e-5f;
                    const float u = juce::jlimit (-1.0f, 1.0f, b / e);
                    float t0 = 1.0f, t1 = u, h = 0.0f;
                    for (int k = 2; k <= 8; ++k) { const float t2 = 2.0f * u * t1 - t0; h += a[k] * t2; t0 = t1; t1 = t2; }
                    const float gen = hp2.b[c].process (dc.d[c].process (h * e));
                    x[i] += gen * amt * mix;
                }
            }
        }
    };

    struct SpringReverb : Module   // DECAY MIX TENSION TONE DRIP WIDTH
    {
        static constexpr int AP = 14;
        DLine d[2], d2[2]; float apx[2][AP] {}, apy[2][AP] {}; BQ2 lp, hp; float len[2] {}, len2[2] {}, fbS[2] {};
        void alloc() override { for (auto& x : d) x.prepare ((int) (fs * 0.12)); for (auto& x : d2) x.prepare ((int) (fs * 0.06)); }
        void reset() override { for (auto& x : d) x.clear(); for (auto& x : d2) x.clear(); for (auto& a : apx) for (auto& v : a) v = 0; for (auto& a : apy) for (auto& v : a) v = 0; lp.reset(); hp.reset(); forceUpdate(); }
        void process (float* const* ch, int nch, int n, const float* v) noexcept override
        {
            if (changed (v))
            {
                Biquad t; t.setLowPass (fs, v[3], 0.7071); lp.copy (t); t.setHighPass (fs, 180, 0.7071); hp.copy (t);
                const float base = (float) ((0.030 + v[2] * 0.003) * fs);
                len[0] = base; len[1] = base * 1.13f; len2[0] = base * 0.37f; len2[1] = base * 0.41f;
                for (int c = 0; c < 2; ++c) fbS[c] = std::pow (10.0f, -3.0f * (len[c] / (float) fs) / juce::jmax (0.2f, v[0]));
            }
            const float apc = 0.5f + v[2] * 0.035f, drip = v[4] / 10.0f, w = v[5] / 100.0f;
            float dry, wet; wetDry (v[1] / 100.0f, dry, wet); wet *= 0.8f;
            for (int i = 0; i < n; ++i)
            {
                float mono = 0; for (int c = 0; c < nch; ++c) mono += ch[c][i]; mono /= (float) nch;
                float o[2];
                for (int c = 0; c < 2; ++c)
                {
                    float sgl = hp.b[c].process (mono) + d[c].tap (len[c]) * fbS[c];
                    for (int k = 0; k < AP; ++k) { const float y = -apc * sgl + apx[c][k] + apc * apy[c][k]; apx[c][k] = sgl; apy[c][k] = y; sgl = y; }
                    sgl = lp.b[c].process (sgl);
                    d[c].push (clampTanh (sgl));
                    d2[c].push (sgl);
                    o[c] = sgl + d2[c].tap (len2[c]) * drip * 0.6f;
                }
                const float m = 0.5f * (o[0] + o[1]), sd = 0.5f * (o[0] - o[1]) * w;
                if (nch == 1) ch[0][i] = ch[0][i] * dry + m * wet;
                else { ch[0][i] = ch[0][i] * dry + (m + sd) * wet; ch[1][i] = ch[1][i] * dry + (m - sd) * wet; }
            }
        }
    };

    struct ShimmerReverb : Module   // DECAY MIX SHIMMER INTERVAL DAMP PREDELAY
    {
        FDN fdn; Shifter sh; Biquad hp; float fbPrev = 0;
        void alloc() override { fdn.prepare (fs); sh.prepare (fs); sh.setWindow (fs, 45.0); }
        void reset() override { fdn.clear(); sh.clear(); hp.reset(); fbPrev = 0; forceUpdate(); }
        void process (float* const* ch, int nch, int n, const float* v) noexcept override
        {
            if (changed (v)) { fdn.set (1.3f, v[0], 14000.0f * std::pow (0.15f, v[4] / 10.0f) + 1500.0f, 250.0f, 1.3f, 1.0f); hp.setHighPass (fs, 300, 0.7071); }
            static const float ratios[4] = { 2.0f, 1.4983f, 2.9966f, 0.5f };
            const float ratio = ratios[juce::jlimit (0, 3, (int) v[3])], shim = v[2] / 100.0f * 0.55f, pd = v[5] * 0.001f * (float) fs;
            float dry, wet; wetDry (v[1] / 100.0f, dry, wet); wet *= 0.6f;
            for (int i = 0; i < n; ++i)
            {
                float mono = 0; for (int c = 0; c < nch; ++c) mono += ch[c][i]; mono /= (float) nch;
                const float up = hp.process (sh.process (fbPrev, ratio, 4.0f));
                float l, r; fdn.process (mono + clampTanh (up * shim * 1.6f) * 0.6f, pd, l, r);
                fbPrev = 0.5f * (l + r);
                if (nch == 1) ch[0][i] = ch[0][i] * dry + fbPrev * wet;
                else { ch[0][i] = ch[0][i] * dry + l * wet; ch[1][i] = ch[1][i] * dry + r * wet; }
            }
        }
    };

    struct DuckDelay : Module   // SYNC TIME FEEDBACK DUCK RELEASE TONE WIDTH MIX
    {
        DLine d[2]; BQ2 lp, hp; float tsm = 0, env = 0, duckG = 1;
        void alloc() override { for (auto& x : d) x.prepare ((int) (fs * 2.2)); }
        void reset() override { for (auto& x : d) x.clear(); lp.reset(); hp.reset(); tsm = 0; env = 0; duckG = 1; forceUpdate(); }
        void process (float* const* ch, int nch, int n, const float* v) noexcept override
        {
            if (changed (v)) { Biquad t; t.setLowPass (fs, v[5], 0.7071); lp.copy (t); t.setHighPass (fs, 150, 0.7071); hp.copy (t); }
            const int sync = (int) v[0];
            const double ms = sync == 0 ? v[1] : syncMs (sync, sh != nullptr ? sh->bpm.load() : 120.0);
            const float target = (float) juce::jmin (2.0 * fs, ms * 0.001 * fs);
            const float fb = v[2] / 100.0f, duck = v[3] / 100.0f, w = v[6] / 100.0f;
            const float ea = coef (5.0, fs), er = coef (v[4], fs), gs = coef (20.0, fs);
            float dry, wet; wetDry (v[7] / 100.0f, dry, wet);
            for (int i = 0; i < n; ++i)
            {
                tsm = target + 0.9997f * (tsm - target); if (tsm < 1) tsm = target;
                float mono = 0; for (int c = 0; c < nch; ++c) mono += ch[c][i]; mono /= (float) nch;
                const float a = std::abs (mono); env = a + (a > env ? ea : er) * (env - a);
                const float dg = 1.0f - duck * juce::jlimit (0.0f, 1.0f, (lin2db (env) + 42.0f) / 24.0f);
                duckG = dg + gs * (duckG - dg);
                const float yl = d[0].tap (tsm * (1.0f - 0.04f * w)), yr = d[1].tap (tsm * (1.0f + 0.04f * w));
                d[0].push (lp.b[0].process (hp.b[0].process (mono + yl * fb)));
                d[1].push (lp.b[1].process (hp.b[1].process (mono + yr * fb)));
                if (nch == 1) ch[0][i] = ch[0][i] * dry + 0.5f * (yl + yr) * wet * duckG;
                else { ch[0][i] = ch[0][i] * dry + yl * wet * duckG; ch[1][i] = ch[1][i] * dry + yr * wet * duckG; }
            }
            meter = -lin2db (duckG);
        }
    };

    struct MultiTap : Module   // SYNC TIME PATTERN FEEDBACK SPREAD TONE MIX
    {
        DLine d; Biquad lp, hp; float tsm = 0;
        void alloc() override { d.prepare ((int) (fs * 4.6)); }
        void reset() override { d.clear(); lp.reset(); hp.reset(); tsm = 0; forceUpdate(); }
        void process (float* const* ch, int nch, int n, const float* v) noexcept override
        {
            if (changed (v)) { lp.setLowPass (fs, v[5], 0.7071); hp.setHighPass (fs, 150, 0.7071); }
            const int sync = (int) v[0];
            const double ms = sync == 0 ? v[1] : syncMs (sync, sh != nullptr ? sh->bpm.load() : 120.0);
            const float target = (float) juce::jmin (1.5 * fs, ms * 0.001 * fs);
            static const float pat[4][3] = { { 1, 2, 3 }, { 0.75f, 1.5f, 2.25f }, { 0.6667f, 1.3333f, 2.0f }, { 1.0f, 1.6667f, 3.0f } };
            const int pi = juce::jlimit (0, 3, (int) v[2]);
            const float fb = v[3] / 100.0f, sp = v[4] / 100.0f; float dry, wet; wetDry (v[6] / 100.0f, dry, wet);
            for (int i = 0; i < n; ++i)
            {
                tsm = target + 0.9997f * (tsm - target); if (tsm < 1) tsm = target;
                float mono = 0; for (int c = 0; c < nch; ++c) mono += ch[c][i]; mono /= (float) nch;
                const float t1 = d.tap (tsm * pat[pi][0]), t2 = d.tap (tsm * pat[pi][1]) * 0.75f, t3 = d.tap (tsm * pat[pi][2]) * 0.55f;
                d.push (lp.process (hp.process (mono + t3 * fb * 1.6f)));
                const float L = t1 * (0.5f + 0.5f * sp) + t2 * (0.5f - 0.5f * sp) + t3 * 0.5f, R = t1 * (0.5f - 0.5f * sp) + t2 * (0.5f + 0.5f * sp) + t3 * 0.5f;
                if (nch == 1) ch[0][i] = ch[0][i] * dry + 0.5f * (L + R) * wet;
                else { ch[0][i] = ch[0][i] * dry + L * wet; ch[1][i] = ch[1][i] * dry + R * wet; }
            }
        }
    };

    // ============================================================== fabrica
    inline std::unique_ptr<Module> create (int type)
    {
        switch (type)
        {
            case T_ANALOG_PREAMP: return std::make_unique<AnalogPreamp>();
            case T_TUBE_PREAMP: return std::make_unique<TubePreamp>();
            case T_VINTAGE_CONSOLE_PREAMP: return std::make_unique<ConsolePreamp>();
            case T_CLEAN_PREAMP: return std::make_unique<CleanPreamp>();
            case T_TRANSFORMER_COLOR: return std::make_unique<TransformerColor>();
            case T_4_BAND_PARAMETRIC_EQ: return std::make_unique<FourBandEQ>();
            case T_VINTAGE_EQ: return std::make_unique<VintageEQ>();
            case T_SURGICAL_EQ: return std::make_unique<SurgicalEQ>();
            case T_DYNAMIC_EQ: return std::make_unique<DynamicEQ>();
            case T_HIGH_PASS__LOW_PASS: return std::make_unique<Filters>();
            case T_FET_COMPRESSOR: return std::make_unique<FETComp>();
            case T_OPTO_COMPRESSOR: return std::make_unique<OptoComp>();
            case T_VCA_COMPRESSOR: return std::make_unique<VCAComp>();
            case T_VINTAGE_BUS_COMPRESSOR: return std::make_unique<BusComp>();
            case T_FAST_PEAK_COMPRESSOR: return std::make_unique<PeakComp>();
            case T_VOCAL_LEVELER: return std::make_unique<Leveler>();
            case T_GATE__EXPANDER: return std::make_unique<Gate>();
            case T_ANALOG_SATURATION: return std::make_unique<AnalogSat>();
            case T_TUBE_SATURATION: return std::make_unique<TubeSat>();
            case T_TAPE_SATURATION: return std::make_unique<TapeSat>();
            case T_TRANSFORMER_SATURATION: return std::make_unique<IronSat>();
            case T_EXCITER: return std::make_unique<Exciter>();
            case T_SOFT_CLIPPER: return std::make_unique<SoftClipper>();
            case T_HARD_CLIPPER: return std::make_unique<HardClipper>();
            case T_BIT_CRUSHER: return std::make_unique<BitCrusher>();
            case T_LO_FI_PROCESSOR: return std::make_unique<LoFi>();
            case T_DE_ESSER: return std::make_unique<DeEsser>();
            case T_VOCAL_ENHANCER: return std::make_unique<Enhancer>();
            case T_VOCAL_PRESENCE: return std::make_unique<Presence>();
            case T_AIR_GENERATOR: return std::make_unique<AirGen>();
            case T_FORMANT_SHIFTER: return std::make_unique<FormantShifter>();
            case T_PITCH_CORRECTION: return std::make_unique<PitchCorrection>();
            case T_VOCAL_DOUBLER: return std::make_unique<Doubler>();
            case T_HARMONIZER: return std::make_unique<Harmonizer>();
            case T_VINTAGE_PLATE_REVERB: return std::make_unique<Reverb> (0);
            case T_HALL_REVERB: return std::make_unique<Reverb> (1);
            case T_ROOM_REVERB: return std::make_unique<Reverb> (2);
            case T_SLAP_DELAY: return std::make_unique<SlapDelay>();
            case T_ANALOG_TAPE_DELAY: return std::make_unique<TapeDelay>();
            case T_PING_PONG_DELAY: return std::make_unique<PingPong>();
            case T_CHORUS: return std::make_unique<Chorus>();
            case T_FLANGER: return std::make_unique<Flanger>();
            case T_STEREO_WIDTH: return std::make_unique<StereoWidth>();
            case T_VOCAL_LIMITER: return std::make_unique<VocalLimiter>();
            case T_PEAK_CONTROLLER: return std::make_unique<PeakController>();
            case T_FINAL_TONE: return std::make_unique<FinalTone>();
            case T_OUTPUT_GAIN: return std::make_unique<OutputGain>();
            case T_MULTIBAND_COMPRESSOR: return std::make_unique<MBComp>();
            case T_PARALLEL_COMPRESSOR: return std::make_unique<ParallelComp>();
            case T_HARMONIC_GENERATOR: return std::make_unique<Harmonics>();
            case T_CHAMBER_REVERB: return std::make_unique<Reverb> (3);
            case T_SPRING_REVERB: return std::make_unique<SpringReverb>();
            case T_SHIMMER_REVERB: return std::make_unique<ShimmerReverb>();
            case T_DUCKING_DELAY: return std::make_unique<DuckDelay>();
            case T_MULTI_TAP_DELAY: return std::make_unique<MultiTap>();
            default: return {};
        }
    }
}
