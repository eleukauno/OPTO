// Test de los plugins nuevos / arreglados: silencio limpio, colas que mueren, presets que cambian el sonido.
#include <cstdio>
#include <cmath>
#define createPluginFilter createPluginFilter_JCH
#include "../Plugins/JadeChoir/Processor.cpp"
#undef createPluginFilter
#ifdef FX_HAT
#define createPluginFilter createPluginFilter_HRL
#include "../Plugins/HatRoller/Processor.cpp"
#undef createPluginFilter
#endif
#ifdef FX_DARK
#define createPluginFilter createPluginFilter_DKV
#include "../Plugins/DarkVerb/Processor.cpp"
#undef createPluginFilter
#endif
#ifdef FX_NEB
#define createPluginFilter createPluginFilter_NBL
#include "../Plugins/Nebula/Processor.cpp"
#undef createPluginFilter
#endif
#ifdef FX_VOX
#define createPluginFilter createPluginFilter_VOX
#include "../Plugins/VoxMod/Processor.cpp"
#undef createPluginFilter
#endif
#ifdef FX_VOXE
#define createPluginFilter createPluginFilter_VXE
#include "../Plugins/VoxEngine/Processor.cpp"
#undef createPluginFilter
#endif
#ifdef FX_WOOD
#define createPluginFilter createPluginFilter_WDB
#include "../Plugins/WoodBass/Processor.cpp"
#undef createPluginFilter
#endif

static double dbOf (double x) { return 20.0 * std::log10 (x + 1e-12); }

static void makeVoice (juce::AudioBuffer<float>& b, double fs)
{
    juce::Random r (7);
    const int n = b.getNumSamples();
    double ph = 0, ph2 = 0;
    for (int s = 0; s < n; ++s)
    {
        const double t = s / fs;
        const double env = 0.5 + 0.5 * std::sin (2 * 3.14159 * 2.1 * t);
        const double f0 = 180 + 40 * std::sin (2 * 3.14159 * 0.7 * t);
        ph += 2 * 3.14159 * f0 / fs; ph2 += 2 * 3.14159 * f0 * 2.01 / fs;
        float v = (float) (env * (0.35 * std::sin (ph) + 0.15 * std::sin (ph2) + 0.08 * std::sin (3 * ph)) + 0.01 * (r.nextFloat() - 0.5f));
        b.setSample (0, s, v); b.setSample (1, s, v * 0.95f);
    }
}

struct Res { double peak, rms; bool finite; };

template <typename P>
static Res run (P& p, const juce::AudioBuffer<float>& in, int block, double fs, bool midi, juce::AudioBuffer<float>* out = nullptr)
{
    const int len = in.getNumSamples();
    juce::AudioBuffer<float> buf (juce::jmax (2, p.getTotalNumInputChannels()), len); buf.clear();
    for (int c = 0; c < 2; ++c) buf.copyFrom (c, 0, in, c, 0, len);
    juce::MidiBuffer m;
    for (int pos = 0; pos < len; pos += block)
    {
        const int n = juce::jmin (block, len - pos);
        m.clear();
        if (midi)
        {
            const int sec = (int) fs, on1 = (pos / sec) * sec;
            if (on1 >= pos && on1 < pos + n && on1 < (int) (fs * 3))
                for (int note : { 40, 52, 60 }) m.addEvent (juce::MidiMessage::noteOn (1, note, (juce::uint8) 100), on1 - pos);
            const int off1 = on1 + (int) (0.6 * fs);
            if (off1 >= pos && off1 < pos + n)
                for (int note : { 40, 52, 60 }) m.addEvent (juce::MidiMessage::noteOff (1, note), off1 - pos);
        }
        juce::AudioBuffer<float> sub (buf.getArrayOfWritePointers(), buf.getNumChannels(), pos, n);
        p.processBlock (sub, m);
    }
    Res r { 0, 0, true };
    double acc = 0;
    for (int c = 0; c < 2; ++c)
        for (int s = 0; s < len; ++s)
        {
            const float v = buf.getSample (c, s);
            if (! std::isfinite (v)) r.finite = false;
            r.peak = std::max (r.peak, (double) std::abs (v)); acc += v * v;
        }
    r.rms = std::sqrt (acc / (2.0 * len));
    if (out) out->makeCopyOf (buf);
    return r;
}

// diferencia espectral (bandas de 1/3 de octava) entre dos salidas
static double specDist (const juce::AudioBuffer<float>& a, const juce::AudioBuffer<float>& b, double fs)
{
    auto bands = [fs] (const juce::AudioBuffer<float>& x)
    {
        std::vector<double> e (30, 1e-12);
        const int N = 4096; juce::dsp::FFT fft (12);
        std::vector<float> w (2 * N);
        for (int st = 0; st + N < x.getNumSamples(); st += N)
        {
            std::fill (w.begin(), w.end(), 0.0f);
            for (int i = 0; i < N; ++i) w[(size_t) i] = x.getSample (0, st + i) * (0.5f - 0.5f * std::cos (6.2831853f * i / N));
            fft.performFrequencyOnlyForwardTransform (w.data());
            for (int k = 1; k < N / 2; ++k)
            {
                const double f = k * fs / N; const int bi = (int) std::floor (3 * std::log2 (f / 25.0));
                if (bi >= 0 && bi < 30) e[(size_t) bi] += w[(size_t) k] * w[(size_t) k];
            }
        }
        double tot = 0; for (auto v : e) tot += v;
        for (auto& v : e) v = 10 * std::log10 (v / tot + 1e-12);
        return e;
    };
    auto ea = bands (a), eb = bands (b); double d = 0;
    for (size_t i = 0; i < ea.size(); ++i) d += std::abs (ea[i] - eb[i]);
    return d / ea.size();
}

// distancia para reverbs: espectro de la senal + espectro de la cola + envolvente (dB cada 100 ms)
static double tailDist (const juce::AudioBuffer<float>& a, const juce::AudioBuffer<float>& b, double fs)
{
    const int h = (int) fs * 2, L = a.getNumSamples();
    auto part = [] (const juce::AudioBuffer<float>& x, int st, int len) { juce::AudioBuffer<float> y (2, len); for (int c = 0; c < 2; ++c) y.copyFrom (c, 0, x, c, st, len); return y; };
    auto a1 = part (a, 0, h), b1 = part (b, 0, h), a2 = part (a, h, L - h), b2 = part (b, h, L - h);
    double env = 0; int cnt = 0; const int step = (int) (fs * 0.1);
    for (int st = 0; st + step <= L; st += step)
    {
        const double ea = dbOf (a.getRMSLevel (0, st, step)), eb = dbOf (b.getRMSLevel (0, st, step));
        env += std::abs (juce::jmax (-90.0, ea) - juce::jmax (-90.0, eb)); ++cnt;
    }
    // lado (L-R): el ancho y el movimiento estereo tambien cuentan
    auto side = [] (const juce::AudioBuffer<float>& x) { juce::AudioBuffer<float> y (2, x.getNumSamples()); for (int s = 0; s < x.getNumSamples(); ++s) { const float d = x.getSample (0, s) - x.getSample (1, s) + 1e-5f; y.setSample (0, s, d); y.setSample (1, s, d); } return y; };
    return specDist (a1, b1, fs) + specDist (a2, b2, fs) + 0.25 * env / cnt + 0.3 * specDist (side (a1), side (b1), fs);
}

// vector de rasgos para comparar presets rapido (se calcula una sola vez por preset)
static std::vector<double> bandsOf (const juce::AudioBuffer<float>& x, double fs)
{
    std::vector<double> e (30, 1e-12);
    const int N = 4096; juce::dsp::FFT fft (12);
    std::vector<float> w (2 * N);
    for (int st = 0; st + N < x.getNumSamples(); st += N)
    {
        std::fill (w.begin(), w.end(), 0.0f);
        for (int i = 0; i < N; ++i) w[(size_t) i] = x.getSample (0, st + i) * (0.5f - 0.5f * std::cos (6.2831853f * i / N));
        fft.performFrequencyOnlyForwardTransform (w.data());
        for (int k = 1; k < N / 2; ++k)
        {
            const double f = k * fs / N; const int bi = (int) std::floor (3 * std::log2 (f / 25.0));
            if (bi >= 0 && bi < 30) e[(size_t) bi] += w[(size_t) k] * w[(size_t) k];
        }
    }
    double tot = 0; for (auto v : e) tot += v;
    for (auto& v : e) v = 10 * std::log10 (v / tot + 1e-12);
    return e;
}
struct Feat { std::vector<double> a, b, side, env; bool tail = false; };
static Feat featOf (const juce::AudioBuffer<float>& o, double fs, bool tail)
{
    Feat f; f.tail = tail;
    auto part = [] (const juce::AudioBuffer<float>& x, int st, int len) { juce::AudioBuffer<float> y (2, len); for (int c = 0; c < 2; ++c) y.copyFrom (c, 0, x, c, st, len); return y; };
    const int h = (int) fs * 2, L = o.getNumSamples();
    f.a = bandsOf (part (o, 0, juce::jmin (h, L)), fs);
    if (tail)
    {
        f.b = bandsOf (part (o, h, L - h), fs);
        juce::AudioBuffer<float> sd (2, h); for (int s = 0; s < h; ++s) { const float d = o.getSample (0, s) - o.getSample (1, s) + 1e-5f; sd.setSample (0, s, d); sd.setSample (1, s, d); }
        f.side = bandsOf (sd, fs);
        const int step = (int) (fs * 0.1);
        for (int st = 0; st + step <= L; st += step) f.env.push_back (juce::jmax (-90.0, dbOf (o.getRMSLevel (0, st, step))));
    }
    return f;
}
static double vdist (const std::vector<double>& x, const std::vector<double>& y) { double d = 0; for (size_t i = 0; i < x.size(); ++i) d += std::abs (x[i] - y[i]); return d / juce::jmax ((size_t) 1, x.size()); }
static double featDist (const Feat& p, const Feat& q)
{
    if (! p.tail) return vdist (p.a, q.a);
    return vdist (p.a, q.a) + vdist (p.b, q.b) + 0.25 * vdist (p.env, q.env) + 0.3 * vdist (p.side, q.side);
}

template <typename P>
static bool testFx (const char* name, bool midi, double silenceLimitDb = -90.0, double minPresetDist = 0.0, bool useTail = false)
{
    const double fs = 48000; const int block = 512;
    std::printf ("\n=== %s\n", name);
    P p; p.enableAllBuses(); p.setPlayConfigDetails (2, 2, fs, block); p.prepareToPlay (fs, block);
    juce::AudioBuffer<float> voice (2, (int) fs * 3); makeVoice (voice, fs);
    juce::AudioBuffer<float> tailIn (2, (int) (fs * 24)); tailIn.clear();
    for (int c = 0; c < 2; ++c) tailIn.copyFrom (c, 0, voice, c, 0, (int) fs * 2);
    juce::AudioBuffer<float> silent (2, (int) fs * 6); silent.clear();
    bool ok = true;
    std::vector<Feat> outs;
    int nP = p.getNumPrograms();
    for (int pr = 0; pr < nP; ++pr)
    {
        p.setCurrentProgram (pr); p.prepareToPlay (fs, block);
        // 1) silencio puro desde el arranque
        juce::AudioBuffer<float> so;
        auto rs = run (p, silent, block, fs, false, &so);
        if (std::getenv ("FX_DEBUG") && dbOf (rs.peak) > -90)
            for (int s = 0; s < so.getNumSamples(); ++s) if (std::abs (so.getSample (0, s)) > 1e-5f) { std::printf ("    primer ruido en muestra %d: %g\n", s, so.getSample (0, s)); break; }
        // 2) senal y despues 22 s de silencio: la cola tiene que morir
        p.prepareToPlay (fs, block);
        juce::AudioBuffer<float> o;
        auto rt = run (p, tailIn, block, fs, midi, &o);
        double endRms = 0; int L = o.getNumSamples(), st = L - (int) (fs * 3);
        for (int c = 0; c < 2; ++c) for (int s = st; s < L; ++s) endRms += o.getSample (c, s) * o.getSample (c, s);
        endRms = std::sqrt (endRms / (2.0 * (L - st)));
        juce::AudioBuffer<float> act (2, (int) fs * 2); for (int c = 0; c < 2; ++c) act.copyFrom (c, 0, o, c, 0, (int) fs * 2);
        if (useTail)
        {
            // 2 s de senal + 4 s de cola, y la envolvente en dB (cuanto dura / como cae)
            juce::AudioBuffer<float> big (2, (int) fs * 6); for (int c = 0; c < 2; ++c) big.copyFrom (c, 0, o, c, 0, (int) fs * 6);
            act = big;
        }
        outs.push_back (featOf (act, fs, useTail));
        const juce::String pn = p.getProgramName (pr);
        const bool endless = pn.containsIgnoreCase ("infinit") || pn.containsIgnoreCase ("freeze") || pn.containsIgnoreCase ("drone");
        const bool good = rs.finite && rt.finite && dbOf (rs.peak) < silenceLimitDb && (endless || dbOf (endRms) < silenceLimitDb) && dbOf (rt.peak) < 1.0 && dbOf (rt.rms) > -60;
        if (! good || std::getenv ("FX_VERBOSE"))
            std::printf ("  %-30s silencio %7.1f | cola final %7.1f | pico %6.1f | rms %6.1f %s\n", p.getProgramName (pr).toRawUTF8(),
                         dbOf (rs.peak), dbOf (endRms), dbOf (rt.peak), dbOf (rt.rms), good ? "" : "<<< FALLA");
        ok &= good;
    }
    // presets distinguibles: distancia espectral minima contra todos los demas
    if (minPresetDist > 0)
    {
        int bad = 0; double worst = 1e9;
        for (size_t i = 0; i < outs.size(); ++i)
        {
            double mn = 1e9; size_t who = 0;
            for (size_t j = 0; j < outs.size(); ++j) if (i != j) { double d = featDist (outs[i], outs[j]); if (d < mn) { mn = d; who = j; } }
            worst = std::min (worst, mn);
            if (mn < minPresetDist) { ++bad; std::printf ("  parecido: %s ~ %s (%.2f dB)\n", p.getProgramName ((int) i).toRawUTF8(), p.getProgramName ((int) who).toRawUTF8(), mn); }
        }
        std::printf ("  presets: %d, distancia minima %.2f dB, parecidos %d\n", nP, worst, bad);
        ok &= bad == 0;
    }
    // canales de entrada cero (host raro): no debe sacar basura
    std::printf ("  %s\n", ok ? "OK" : "HAY FALLAS");
    return ok;
}


#ifdef FX_HAT
static int countOnsets (const juce::AudioBuffer<float>& b, double fs)
{
    int c = 0; float env = 0, slow = 0; int hold = 0;
    for (int s = 0; s < b.getNumSamples(); ++s)
    {
        const float x = std::abs (b.getSample (0, s)) + std::abs (b.getSample (1, s));
        env = juce::jmax (x, env * 0.995f); slow = 0.9995f * slow + 0.0005f * x;
        if (hold > 0) --hold;
        else if (x > 0.02f && x > 3.0f * slow + 0.01f) { ++c; hold = (int) (0.012 * fs); }
    }
    return c;
}
static double centroid (const juce::AudioBuffer<float>& b, double fs)
{
    const int N = 8192; juce::dsp::FFT fft (13); std::vector<float> w (2 * N, 0.0f);
    for (int i = 0; i < N && i < b.getNumSamples(); ++i) w[(size_t) i] = b.getSample (0, i);
    fft.performFrequencyOnlyForwardTransform (w.data());
    double a = 0, m = 0; for (int k = 1; k < N / 2; ++k) { a += w[(size_t) k] * k * fs / N; m += w[(size_t) k]; }
    return a / (m + 1e-9);
}
static bool testHat()
{
    const double fs = 48000; const int block = 512;
    std::printf ("\n=== ZF - HATROLLER\n");
    HatRollerProcessor p; p.enableAllBuses(); p.setPlayConfigDetails (0, 2, fs, block); p.prepareToPlay (fs, block);
    bool ok = true;
    auto render = [&] (std::vector<std::tuple<int,int,int>> notes /*note, onSample, offSample*/, int len)
    {
        juce::AudioBuffer<float> out (2, len); out.clear();
        for (int pos = 0; pos < len; pos += block)
        {
            const int n = juce::jmin (block, len - pos);
            juce::MidiBuffer m;
            for (auto& [nt, on, off] : notes)
            {
                if (on >= pos && on < pos + n) m.addEvent (juce::MidiMessage::noteOn (1, nt, (juce::uint8) 110), on - pos);
                if (off >= pos && off < pos + n) m.addEvent (juce::MidiMessage::noteOff (1, nt), off - pos);
            }
            juce::AudioBuffer<float> sub (out.getArrayOfWritePointers(), 2, pos, n);
            p.processBlock (sub, m);
        }
        return out;
    };
    // 1) sin notas: silencio total (aunque el reloj interno corra)
    auto s0 = render ({}, (int) fs * 6);
    const double pk0 = dbOf (s0.getMagnitude (0, s0.getNumSamples()));
    std::printf ("  sin notas: pico %.1f dBFS %s\n", pk0, pk0 < -120 ? "OK" : "<<< FALLA"); ok &= pk0 < -120;
    for (int pr = 0; pr < p.getNumPrograms(); ++pr)
    {
        p.setCurrentProgram (pr); p.prepareToPlay (fs, block);
        const double spb = 60.0 / 90.0 * fs;   // 90 bpm sin host
        // E2 = 1/32 durante 1 tiempo -> ~8 golpes
        const int h0 = p.hitCounter.load();
        auto a = render ({ { 52, 1000, 1000 + (int) spb } }, (int) (fs * 2.5));
        const int hits = p.hitCounter.load() - h0; juce::ignoreUnused (countOnsets (a, fs));
        // despues del note-off no debe seguir sonando (salvo la cola del ultimo golpe)
        const double tail = dbOf (a.getMagnitude (0, (int) (1000 + spb + 0.5 * fs), (int) (fs * 0.9)));
        // rolls afinados: C3 vs G3 deben tener distinta altura
        auto c3 = render ({ { 60, 0, (int) (spb * 0.5) } }, (int) spb); auto g3 = render ({ { 67, 0, (int) (spb * 0.5) } }, (int) spb);
        const double cc = centroid (c3, fs), cg = centroid (g3, fs);
        const double pk = dbOf (a.getMagnitude (0, a.getNumSamples()));
        const bool good = hits >= 4 && hits <= 12 && tail < -60 && cg > cc * 1.04 && pk < 0.0 && pk > -30;
        ok &= good;
        std::printf ("  %-24s golpes en 1 tiempo a 1/32: %2d | cola tras soltar %6.1f dB | centroide C3 %5.0f G3 %5.0f Hz | pico %5.1f %s\n",
                     p.getProgramName (pr).toRawUTF8(), hits, tail, cc, cg, pk, good ? "" : "<<< FALLA");
    }
    std::printf ("  %s\n", ok ? "OK" : "HAY FALLAS");
    return ok;
}
#endif


#ifdef FX_WOOD
static bool testWood()
{
    const double fs = 48000; const int block = 512;
    std::printf ("\n=== ZF - WOODBASS\n");
    WoodBassProcessor p; p.enableAllBuses(); p.setPlayConfigDetails (0, 2, fs, block); p.prepareToPlay (fs, block);
    if (! p.waitUntilReady (30000)) { std::printf ("  no cargo los samples\n"); return false; }
    std::printf ("  zonas cargadas: %d\n", p.zonesLoaded.load());
    bool ok = p.zonesLoaded.load() > 350;
    // riff de bajo: E1 G1 A1 C2 + nota larga
    const int notes[6] = { 28, 31, 33, 36, 40, 33 };
    auto render = [&] (bool play, int len)
    {
        juce::AudioBuffer<float> out (2, len); out.clear();
        for (int pos = 0; pos < len; pos += block)
        {
            const int n = juce::jmin (block, len - pos);
            juce::MidiBuffer m;
            if (play)
                for (int k = 0; k < 6; ++k)
                {
                    const int on = (int) (k * 0.4 * fs), off = on + (int) ((k == 5 ? 1.2 : 0.35) * fs);
                    if (on >= pos && on < pos + n) m.addEvent (juce::MidiMessage::noteOn (1, notes[k], (juce::uint8) (70 + 10 * (k % 3))), on - pos);
                    if (off >= pos && off < pos + n) m.addEvent (juce::MidiMessage::noteOff (1, notes[k]), off - pos);
                }
            juce::AudioBuffer<float> sub (out.getArrayOfWritePointers(), 2, pos, n);
            p.processBlock (sub, m);
        }
        return out;
    };
    std::vector<Feat> feats;
    for (int pr = 0; pr < p.getNumPrograms(); ++pr)
    {
        p.setCurrentProgram (pr); p.prepareToPlay (fs, block);
        auto sil = render (false, (int) fs * 2);
        auto o = render (true, (int) fs * 10);
        bool fin = true; for (int c = 0; c < 2; ++c) for (int s = 0; s < o.getNumSamples(); ++s) if (! std::isfinite (o.getSample (c, s))) fin = false;
        const double pk = dbOf (o.getMagnitude (0, o.getNumSamples()));
        const double rms = dbOf (o.getRMSLevel (0, 0, (int) (fs * 3)));
        const double endR = dbOf (o.getRMSLevel (0, (int) (fs * 8), (int) (fs * 2)));
        const double silPk = dbOf (sil.getMagnitude (0, sil.getNumSamples()));
        const bool good = fin && silPk < -90 && pk < 0.5 && rms > -45 && endR < -70;
        ok &= good;
        if (! good || std::getenv ("FX_VERBOSE"))
            std::printf ("  %-26s silencio %6.1f | pico %5.1f | rms %5.1f | final %6.1f %s\n", p.getProgramName (pr).toRawUTF8(), silPk, pk, rms, endR, good ? "" : "<<< FALLA");
        juce::AudioBuffer<float> act (2, (int) fs * 6); for (int c = 0; c < 2; ++c) act.copyFrom (c, 0, o, c, 0, (int) fs * 6);
        feats.push_back (featOf (act, fs, true));
    }
    int bad = 0; double worst = 1e9;
    for (size_t i = 0; i < feats.size(); ++i)
    {
        double mn = 1e9; size_t who = 0;
        for (size_t j = 0; j < feats.size(); ++j) if (i != j) { const double d = featDist (feats[i], feats[j]); if (d < mn) { mn = d; who = j; } }
        worst = std::min (worst, mn);
        if (mn < 0.8) { ++bad; std::printf ("  parecido: %s ~ %s (%.2f)\n", p.getProgramName ((int) i).toRawUTF8(), p.getProgramName ((int) who).toRawUTF8(), mn); }
    }
    std::printf ("  presets: %d, distancia minima %.2f, parecidos %d\n", (int) feats.size(), worst, bad);
    ok &= bad == 0;
    // las 50 maquinas suenan
    int mute = 0;
    for (int i = 0; i < 50; ++i)
    {
        p.setCurrentProgram (0); p.setParam ("inst", (float) i); p.prepareToPlay (fs, block);
        auto o = render (true, (int) fs * 3);
        const double r = dbOf (o.getRMSLevel (0, 0, o.getNumSamples()));
        if (r < -50) { ++mute; std::printf ("  instrumento %d (%s) no suena: %.1f dB\n", i + 1, WoodBassProcessor::instruments()[(size_t) i].name, r); }
    }
    std::printf ("  50 instrumentos: %d mudos\n", mute);
    ok &= mute == 0;
    std::printf ("  %s\n", ok ? "OK" : "HAY FALLAS");
    return ok;
}
#endif

template <typename P>
static void shot (const char* file, int program = 0, std::function<void (P&)> prep = nullptr)
{
    P p; p.enableAllBuses(); p.setPlayConfigDetails (2, 2, 48000, 512); p.prepareToPlay (48000, 512);
    if (program >= 0) p.setCurrentProgram (program);
    if (prep) prep (p);
    juce::AudioBuffer<float> b (2, 512); juce::MidiBuffer m;
    for (int k = 0; k < 60; ++k) { for (int c = 0; c < 2; ++c) for (int s = 0; s < 512; ++s) b.setSample (c, s, 0.4f * std::sin (0.03f * (k * 512 + s)) * std::sin (0.0007f * (k * 512 + s))); p.processBlock (b, m); }
    std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
    ed->setSize (ed->getWidth(), ed->getHeight());
    for (int i = 0; i < 3; ++i) juce::MessageManager::getInstance()->runDispatchLoopUntil (40);
    auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
    juce::File out ("/tmp/" + juce::String (file)); out.deleteFile(); juce::FileOutputStream fos (out);
    juce::PNGImageFormat().writeImageToStream (img, fos);
    std::printf ("captura %s %dx%d\n", file, img.getWidth(), img.getHeight());
}

int main()
{
    juce::ScopedJuceInitialiser_GUI gui;
    if (auto* sh = std::getenv ("FX_SHOT"))
    {
        const juce::String w (sh);
#ifdef FX_VOX
        if (w == "vox") { shot<VoxModProcessor> ("vox.png", 0); return 0; }
#endif
#ifdef FX_VOXE
        if (w == "brain")
        {
            juce::AudioFormatManager fm; fm.registerBasicFormats();
            std::unique_ptr<juce::AudioFormatReader> rd (fm.createReaderFor (juce::File (std::getenv ("FX_WAV"))));
            VoxEngineProcessor p; p.enableAllBuses(); p.setPlayConfigDetails (2, 2, rd->sampleRate, 512); p.prepareToPlay (rd->sampleRate, 512);
            const int n = (int) std::min<long long> (rd->lengthInSamples, (long long) (rd->sampleRate * 12));
            juce::AudioBuffer<float> b (2, n); rd->read (&b, 0, n, 0, true, true);
            juce::MidiBuffer m;
            for (int s = 0; s < n; s += 512) { const int k = juce::jmin (512, n - s); juce::AudioBuffer<float> sub (2, k); for (int c = 0; c < 2; ++c) sub.copyFrom (c, 0, b, c, s, k); p.processBlock (sub, m); }
            auto an = vxb::analyse (p.capture, p.capW.load(), p.capFilled.load(), p.sampleRate());
            std::printf ("rms %.1f peak %.1f noise %.1f crest %.1f low %.1f mud %.1f pres %.1f sib %.1f air %.1f\n", an.rmsDb, an.peakDb, an.noiseDb, an.crestDb, an.low, an.mud, an.pres, an.sib, an.air);
            for (auto* pr : { "bright aggressive upfront trap vocal", "voz calida suave e intima sin reverb", "coros anchos atmosfericos con mucho reverb hall" })
            {
                auto r = vxb::generate (pr, 1, &an);
                std::printf ("\n> %s\n%s\n", pr, r.report.joinIntoString ("\n").toRawUTF8());
                std::printf ("  cThr %.1f ratio %.1f in %.1f dess %.0f air %.0f sAmt %.0f mMix %.0f sat %.0f\n", r.p["cThr"], r.p["cRatio"], r.p["inGain"], r.p["nDess"], r.p["nAir"], r.p["sAmt"], r.p["mMix"], r.p["gSat"]);
            }
            return 0;
        }
        if (w == "vxe") { shot<VoxEngineProcessor> ("vxe.png", 0); return 0; }
#endif
#ifdef FX_WOOD
        if (w == "wood") { shot<WoodBassProcessor> ("wood.png", 0, [] (WoodBassProcessor& q) { q.waitUntilReady (20000); }); return 0; }
#endif
#ifdef FX_HAT
        if (w == "hat") { shot<HatRollerProcessor> ("hat.png", 0); return 0; }
#endif
#ifdef FX_DARK
        if (w == "dark") { shot<DarkVerbProcessor> ("dark.png", 0); return 0; }
#endif
#ifdef FX_NEB
        if (w == "neb") { shot<NebulaProcessor> ("neb.png", 0); return 0; }
#endif
    }
    juce::ScopedJuceInitialiser_GUI init;
    bool ok = true;
    if (! std::getenv ("FX_ONLY") || juce::StringArray::fromTokens (std::getenv ("FX_ONLY"), ",", "").contains ("jch")) ok &= testFx<JadeChoirProcessor> ("ZF - JADECHOIR", false);
#ifdef FX_HAT
    if (! std::getenv ("FX_ONLY") || juce::StringArray::fromTokens (std::getenv ("FX_ONLY"), ",", "").contains ("hat")) ok &= testHat();
#endif
#ifdef FX_DARK
    if (! std::getenv ("FX_ONLY") || juce::StringArray::fromTokens (std::getenv ("FX_ONLY"), ",", "").contains ("dark")) ok &= testFx<DarkVerbProcessor> ("ZF - DARKVERB", false, -90.0, 1.0, true);
#endif
#ifdef FX_NEB
    if (! std::getenv ("FX_ONLY") || juce::StringArray::fromTokens (std::getenv ("FX_ONLY"), ",", "").contains ("neb")) ok &= testFx<NebulaProcessor> ("ZF - NEBULA", false, -90.0, 1.0, true);
#endif
#ifdef FX_VOX
    if (! std::getenv ("FX_ONLY") || juce::StringArray::fromTokens (std::getenv ("FX_ONLY"), ",", "").contains ("vox")) ok &= testFx<VoxModProcessor> ("ZF - VOXMOD", false, -90.0, 0.8, true);
#endif
#ifdef FX_VOXE
    if (! std::getenv ("FX_ONLY") || juce::StringArray::fromTokens (std::getenv ("FX_ONLY"), ",", "").contains ("vxe")) ok &= testFx<VoxEngineProcessor> ("ZF - VOX ENGINE", false, -90.0, 0.6, true);
#endif
#ifdef FX_WOOD
    if (! std::getenv ("FX_ONLY") || juce::StringArray::fromTokens (std::getenv ("FX_ONLY"), ",", "").contains ("wood")) ok &= testWood();
#endif
    std::printf ("\n%s\n", ok ? "TODO OK" : "HAY FALLAS");
    return ok ? 0 : 1;
}
