// Test de ZF- VOCAL ENGINE: cada modulo, cada preset de artista, nivel y "nada clipea" con entrada caliente
#include <juce_audio_utils/juce_audio_utils.h>
#include <cstdio>
#include <chrono>
#include "../Plugins/VocalEngine/Processor.cpp"
#include "../Plugins/VocalEngine/Assistant.h"

static const double FS = 48000.0;

// ------------------------------------------------------------------ voz sintetica de prueba
static std::vector<float> makeVocal (double secs)
{
    const int N = (int) (secs * FS);
    std::vector<float> out ((size_t) N, 0.0f);
    juce::Random rnd (11);
    struct F { float f[4], g[4]; };
    const F vowels[5] = { { { 730, 1090, 2440, 3400 }, { 1, 0.5f, 0.25f, 0.12f } }, { { 530, 1840, 2480, 3500 }, { 1, 0.45f, 0.3f, 0.12f } },
                          { { 300, 2300, 3000, 3700 }, { 1, 0.3f, 0.35f, 0.15f } }, { { 570, 840, 2410, 3400 }, { 1, 0.6f, 0.2f, 0.1f } }, { { 330, 870, 2240, 3300 }, { 1, 0.4f, 0.15f, 0.08f } } };
    const int melody[] = { 57, 60, 62, 64, 62, 60, 57, 55, 57, 60, 64, 67, 65, 64, 62, 60 };
    zf::Biquad bp[4]; double ph = 0; float tilt = 0; int noteIdx = 0;
    const double noteLen = 0.42, phraseLen = 2.6, gap = 0.55;
    float curF[4] = { 730, 1090, 2440, 3400 };
    zf::Biquad sHp; sHp.setHighPass (FS, 5200, 0.7); zf::Biquad bLp; bLp.setLowPass (FS, 2500, 0.7);
    double t = 0; int lastNote = -1; float detune = 0; int vow = 0; float burst = 0; int burstType = 0;
    for (int i = 0; i < N; ++i, t += 1.0 / FS)
    {
        const double cyc = std::fmod (t, phraseLen + gap);
        float amp = 0, breath = 0.003f;
        if (cyc < phraseLen)
        {
            const int k = (int) (cyc / noteLen); const double nt = cyc - k * noteLen;
            const int gidx = (int) (t / (phraseLen + gap)) * 6 + k;
            if (gidx != lastNote)
            {
                lastNote = gidx; noteIdx = gidx % 16; detune = getenv ("VE_STEADY") ? 0.3f : (rnd.nextFloat() * 2 - 1) * 0.28f; vow = rnd.nextInt (5);
                if (rnd.nextFloat() < 0.45f) { burst = 1; burstType = rnd.nextInt (3); }
            }
            amp = (float) juce::jmin (1.0, nt / 0.025) * (float) juce::jmin (1.0, (noteLen - nt) / 0.06) * (0.7f + 0.3f * (float) std::sin (t * 1.7));
            const float vib = (getenv ("VE_STEADY") ? 0.0f : 0.3f) * (float) std::sin (2 * juce::MathConstants<double>::pi * 5.6 * t) * (float) juce::jmin (1.0, nt / 0.2);
            const float midi = (float) melody[noteIdx] + detune + vib;
            const double f0 = 440.0 * std::pow (2.0, (midi - 69.0) / 12.0);
            ph += f0 / FS; if (ph >= 1) ph -= 1;
            breath = 0.002f;
        }
        else amp = 0;
        // fuente glotal: diente de sierra suavizado
        float src = (float) (2 * ph - 1); src = src - 0.6f * src * src * src;
        tilt += (src - tilt) * 0.35f;
        for (int f = 0; f < 4; ++f) { curF[f] += (vowels[vow].f[f] - curF[f]) * 0.002f; }
        if ((i & 63) == 0) for (int f = 0; f < 4; ++f) bp[f].setBandPass (FS, curF[f], 6 + f * 2);
        float y = 0; for (int f = 0; f < 4; ++f) y += bp[f].process (tilt) * vowels[vow].g[f] * 3.0f;
        y *= amp;
        // consonantes: s / sh / t
        if (burst > 0)
        {
            const float nz = rnd.nextFloat() * 2 - 1;
            const float dec = burstType == 2 ? 0.9985f : 0.99975f;
            y += sHp.process (nz) * burst * (burstType == 0 ? 0.9f : burstType == 1 ? 0.6f : 1.2f);
            burst *= dec; if (burst < 0.001f) burst = 0;
        }
        y += bLp.process (rnd.nextFloat() * 2 - 1) * breath;
        out[(size_t) i] = y;
    }
    // normaliza a -18 LUFS
    lm::Loudness m; m.prepare (FS);
    for (int i = 0; i + 512 <= N; i += 512) m.process (out.data() + i, out.data() + i, 512, 0, -1);
    const float g = juce::Decibels::decibelsToGain (-18.0f - m.integrated.load());
    for (auto& v : out) v *= g;
    return out;
}


static float thdPercent (VocalEngineProcessor& p, double f0, float peakDb)
{
    p.setParam ("autocal", 0.0f); p.setParam ("input", 0.0f);
    p.prepareToPlay (FS, 512);
    const int N = (int) (FS * 2.5); const float a = juce::Decibels::decibelsToGain (peakDb);
    juce::AudioBuffer<float> b (2, 512); juce::MidiBuffer mb; std::vector<float> out;
    for (int s = 0; s < N; s += 512)
    {
        for (int c = 0; c < 2; ++c) for (int i = 0; i < 512; ++i) b.setSample (c, i, a * (float) std::sin (2 * juce::MathConstants<double>::pi * f0 * (s + i) / FS));
        p.processBlock (b, mb);
        for (int i = 0; i < 512; ++i) out.push_back (b.getSample (0, i));
    }
    p.setParam ("autocal", 1.0f);
    constexpr int ord = 15, L = 1 << ord;
    juce::dsp::FFT fft (ord); std::vector<float> w ((size_t) L * 2, 0.0f);
    for (int i = 0; i < L; ++i) w[(size_t) i] = out[out.size() - L + (size_t) i] * (0.5f - 0.5f * std::cos (6.2831853f * i / L));
    fft.performFrequencyOnlyForwardTransform (w.data());
    auto band = [&] (double f) { const int k = (int) std::round (f * L / FS); double e = 0; for (int j = k - 3; j <= k + 3; ++j) if (j > 0 && j < L / 2) e += (double) w[(size_t) j] * w[(size_t) j]; return e; };
    const double fund = band (f0); double h = 0;
    for (int n = 2; n <= 12; ++n) if (f0 * n < FS * 0.45) h += band (f0 * n);
    return fund > 0 ? (float) (100.0 * std::sqrt (h / fund)) : 0.0f;
}

struct Result { float lufs = -200, peak = -200, tp = -200; bool finite = true; double ms = 0; float limMax = 0, limPct = 0; };

static Result render (VocalEngineProcessor& p, const std::vector<float>& in, float gainDb, juce::AudioBuffer<float>* keep = nullptr)
{
    Result r;
    lm::Loudness m; m.prepare (FS);
    lm::TruePeak tp[2]; tp[0].init(); tp[1].init();
    const float g = juce::Decibels::decibelsToGain (gainDb);
    juce::AudioBuffer<float> b (2, 512); juce::MidiBuffer mb;
    float pk = 0; double tpk = 0;
    if (keep) keep->setSize (2, (int) in.size());
    const auto t0 = std::chrono::high_resolution_clock::now();
    for (size_t s = 0; s + 512 <= in.size(); s += 512)
    {
        for (int c = 0; c < 2; ++c) for (int i = 0; i < 512; ++i) b.setSample (c, i, in[s + (size_t) i] * g);
        p.processBlock (b, mb);
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < 512; ++i)
            {
                const float v = b.getSample (c, i);
                if (! std::isfinite (v)) r.finite = false;
                pk = juce::jmax (pk, std::abs (v)); tpk = juce::jmax (tpk, tp[c].process (v));
            }
        m.process (b.getReadPointer (0), b.getReadPointer (1), 512, 0, -1);
        { const float lg = p.limGr.load(); r.limMax = juce::jmax (r.limMax, lg); if (lg > 1.0f) r.limPct += 1.0f; }
        if (keep) for (int c = 0; c < 2; ++c) keep->copyFrom (c, (int) s, b, c, 0, 512);
    }
    r.limPct = 100.0f * r.limPct / (float) juce::jmax<size_t> (1, in.size() / 512);
    r.ms = std::chrono::duration<double, std::milli> (std::chrono::high_resolution_clock::now() - t0).count();
    r.lufs = m.integrated.load(); r.peak = juce::Decibels::gainToDecibels (pk, -200.0f); r.tp = juce::Decibels::gainToDecibels ((float) tpk, -200.0f);
    return r;
}

static void saveWav (const juce::AudioBuffer<float>& b, const juce::File& f)
{
    f.deleteFile();
    juce::WavAudioFormat w;
    std::unique_ptr<juce::AudioFormatWriter> wr (w.createWriterFor (new juce::FileOutputStream (f), FS, 2, 24, {}, 0));
    if (wr) wr->writeFromAudioSampleBuffer (b, 0, b.getNumSamples());
}

static void shot (juce::Component& c, const char* file, juce::Rectangle<int> area = {})
{
    auto im = c.createComponentSnapshot (area.isEmpty() ? c.getLocalBounds() : area, true, 1.0f);
    auto f = juce::File ("/tmp/veshots").getChildFile (file);
    f.getParentDirectory().createDirectory(); f.deleteFile();
    juce::FileOutputStream fo (f); juce::PNGImageFormat().writeImageToStream (im, fo);
    std::printf ("captura %s\n", file);
}

int main()
{
    juce::ScopedJuceInitialiser_GUI init;
    bool ok = true;
    const auto vocal = makeVocal (12.0);
    std::printf ("voz de prueba: %d muestras\n", (int) vocal.size());

    VocalEngineProcessor p; p.setPlayConfigDetails (2, 2, FS, 512); p.setNonRealtime (true); p.prepareToPlay (FS, 512);
    const float ceilDb = -1.0f;






    if (getenv ("VE_MODTHD"))
    {
        for (int t = 1; t < ve::T_COUNT; ++t)
        {
            p.writeChain ({ VocalEngineProcessor::defaultState (t) });
            for (auto id : { "fx_pon", "fx_don", "fx_ron", "fx_bon" }) p.setParam (id, 0); p.setParam ("fx_form", 0); p.setParam ("fx_width", 100); p.setParam ("output", 0);
            std::printf ("%-26s THD 196Hz %.2f%%  988Hz %.2f%%\n", ve::kMods[t].name, thdPercent (p, 196.0, -18.0f), thdPercent (p, 987.77, -18.0f));
        }
        return 0;
    }

    if (auto* diag = getenv ("VE_DIAG"))
    {
        juce::StringArray names; names.addTokens (diag, ";", "");
        for (auto& nm : names)
        {
            p.loadPreset (p.findPreset (nm));
            std::printf ("%s: THD total %.2f%% (limitador de seguridad %.1f dB)\n", nm.toRawUTF8(), thdPercent (p, 196.0, -18.0f), p.limGr.load());
            const auto chain = p.readChain();
            for (size_t k = 0; k < chain.size(); ++k)
            {
                p.loadPreset (p.findPreset (nm));
                const int sl = p.slotIndexOf ((int) k);
                p.setParam (p.pid (sl, "on"), 0.0f);
                std::printf ("   sin %-26s %.2f%%\n", ve::kMods[chain[k].type].name, thdPercent (p, 196.0, -18.0f));
            }
        }
        return 0;
    }

    if (auto* rf = getenv ("VE_REFONLY")) { std::printf ("%s\n", veai::loadReference (juce::File (rf)).toRawUTF8()); return 0; }

    if (getenv ("VE_MBTHD"))
    {
        // THD de la etapa final sola, por modulo, a distintos niveles
        for (float lvl : { -24.0f, -18.0f, -12.0f })
        {
            p.writeChain ({ veai::mod (ve::T_MULTIBAND_COMPRESSOR, { { "THRESH", -26 }, { "RATIO", 3.0f }, { "LOW TRIM", 0.5f }, { "HIGH TRIM", 1.0f } }) }); p.setParam ("autocal", 0); p.setParam ("input", 0); p.setParam ("output", 0);
            const float a = thdPercent (p, 196.0, lvl);
            p.writeChain ({ veai::mod (ve::T_FET_COMPRESSOR, { { "INPUT", 6 }, { "RATIO", 0 }, { "ATTACK", 4 }, { "RELEASE", 6 } }) });
            const float b = thdPercent (p, 196.0, lvl);
            p.writeChain ({ veai::mod (ve::T_TAPE_SATURATION, { { "AMOUNT", 0.7f }, { "SPEED", 2 }, { "WOW", 1 }, { "FLUTTER", 1 } }) });
            const float c = thdPercent (p, 196.0, lvl);
            p.writeChain ({ veai::mod (ve::T_VOCAL_LIMITER, { { "GAIN", 8 }, { "CEILING", -1 }, { "RELEASE", 120 } }) });
            const float d = thdPercent (p, 196.0, lvl);
            std::printf ("nivel %.0f dBFS: MB %.2f%%  FET %.2f%%  TAPE %.2f%%  LIM+8 %.2f%%\n", lvl, a, b, c, d);
        }
        return 0;
    }

    if (getenv ("VE_HARMCHECK"))
    {
        ve::Harmonics h; h.prepare (FS, 512);
        const auto& d = ve::def (ve::T_HARMONIC_GENERATOR);
        float v[8]; for (int k = 0; k < 8; ++k) v[k] = ve::toReal (d.p[k], d.p[k].def);
        v[0] = 6; v[6] = 100;
        const int N = 1 << 15; std::vector<float> x (N); for (int i = 0; i < N; ++i) x[i] = 0.3f * (float) std::sin (2 * juce::MathConstants<double>::pi * 220.0 * i / FS);
        float* chp[1] = { x.data() }; for (int i = 0; i < N; i += 32) { float* c[1] = { x.data() + i }; h.process (c, 1, 32, v); }
        juce::dsp::FFT fft (14); std::vector<float> b (1 << 15, 0.0f);
        for (int i = 0; i < (1 << 14); ++i) b[(size_t) i] = x[(size_t) (N - (1 << 14) + i)] * (0.5f - 0.5f * std::cos (6.2831853f * i / (1 << 14)));
        fft.performFrequencyOnlyForwardTransform (b.data());
        auto at = [&] (double f) { const int k = (int) std::round (f * (1 << 14) / FS); float m = 0; for (int j = k - 2; j <= k + 2; ++j) m = juce::jmax (m, b[(size_t) j]); return m; };
        const float f0 = at (220);
        std::printf ("ARMONICOS (seno 220 Hz):");
        for (int n = 2; n <= 8; ++n) std::printf ("  H%d %.1f dB", n, juce::Decibels::gainToDecibels (at (220.0 * n) / f0));
        std::printf ("\n"); (void) chp;
        return 0;
    }

    if (getenv ("VE_FDEBUG"))
    {
        std::vector<float> nz (vocal.size()); { juce::Random r (2); zf::Biquad bp; bp.setBandPass (FS, 1000, 4); for (auto& v : nz) v = bp.process (r.nextFloat() * 2 - 1) * 0.3f; }
        for (float st : { 0.0f, 4.0f, -4.0f })
        {
            ve::FormantSTFT f; f.prepare (FS); f.ratio = std::pow (2.0f, st / 12.0f);
            std::vector<float> y (vocal.size());
            for (size_t i = 0; i < vocal.size(); ++i) y[i] = f.process (getenv ("VE_FNOISE") ? nz[i] : vocal[i]);
            double num = 0, den = 0, e1 = 0, e2 = 0;
            juce::dsp::FFT fft (12); std::vector<float> b (8192);
            for (size_t s0 = 4096; s0 + 4096 <= y.size(); s0 += 4096)
            {
                std::fill (b.begin(), b.end(), 0.0f);
                for (int i = 0; i < 4096; ++i) b[(size_t) i] = y[s0 + (size_t) i] * (0.5f - 0.5f * std::cos (6.2831853f * i / 4096));
                fft.performFrequencyOnlyForwardTransform (b.data());
                for (int k = 17; k < 341; ++k) { num += k * FS / 4096.0 * b[(size_t) k]; den += b[(size_t) k]; }
            }
            for (size_t i = 0; i < y.size(); ++i) { e1 += vocal[i] * vocal[i]; e2 += y[i] * y[i]; }
            std::printf ("FDEBUG shift %+.0f: centroide %.0f Hz, energia %.2f dB\n", st, num / den, 10 * std::log10 (e2 / e1));
        }
        return 0;
    }

    // -------------------------------------------------- 0) afinacion y formantes (verificacion objetiva)
    if (getenv ("VE_PITCHCHECK"))
    {
        auto devCents = [] (const std::vector<float>& x, float& meanHz)
        {
            ve::PitchTracker tr; tr.prepare (FS); tr.setRange (1);
            double acc = 0, hz = 0; int n = 0;
            for (float v : x) if (tr.push (v) && tr.voiced) { const float m = 69.0f + 12.0f * std::log2 (tr.freq / 440.0f); acc += std::abs (m - std::round (m)) * 100.0; hz += tr.freq; ++n; }
            meanHz = n ? (float) (hz / n) : 0.0f; return n ? (float) (acc / n) : -1.0f;
        };
        auto centroid = [] (const std::vector<float>& x)
        {
            double num = 0, den = 0; zf::Biquad dummy; (void) dummy;
            juce::dsp::FFT fft (12); std::vector<float> b (8192);
            for (size_t s = 0; s + 4096 <= x.size(); s += 4096)
            {
                std::fill (b.begin(), b.end(), 0.0f);
                for (int i = 0; i < 4096; ++i) b[(size_t) i] = x[s + (size_t) i] * (0.5f - 0.5f * std::cos (6.2831853f * i / 4096));
                fft.performFrequencyOnlyForwardTransform (b.data());
                for (int k = (int) (200 * 4096 / FS); k < (int) (4000 * 4096 / FS); ++k) { num += k * FS / 4096.0 * b[(size_t) k]; den += b[(size_t) k]; }
            }
            return den > 0 ? num / den : 0.0;
        };
        auto runChain = [&] (VocalEngineProcessor::SlotState st)
        {
            p.writeChain ({ st });
            for (auto id : { "fx_pon", "fx_don", "fx_ron", "fx_bon" }) p.setParam (id, 0); p.setParam ("fx_form", 0); p.setParam ("fx_width", 100); p.setParam ("output", 0);
            p.prepareToPlay (FS, 512);
            juce::AudioBuffer<float> out; render (p, vocal, 0.0f, &out);
            const int lat = p.getLatencySamples();
            std::vector<float> y ((size_t) out.getNumSamples());
            for (int i = 0; i < out.getNumSamples(); ++i) y[(size_t) i] = out.getSample (0, juce::jmin (out.getNumSamples() - 1, i + lat));
            return y;
        };
        float hzIn = 0, hzOut = 0;
        const float dIn = devCents (vocal, hzIn);
        auto st = VocalEngineProcessor::defaultState (ve::T_PITCH_CORRECTION);
        st.p[0] = ve::toNorm (ve::def (ve::T_PITCH_CORRECTION).p[0], 5.0f);
        const auto y = runChain (st);
        const float dOut = devCents (y, hzOut);
        std::printf ("AFINACION: desvio medio entrada %.1f cents -> salida %.1f cents (f0 %.0f -> %.0f Hz)\n", dIn, dOut, hzIn, hzOut);
        ok &= dOut < dIn * 0.6f;
        auto fs = VocalEngineProcessor::defaultState (ve::T_FORMANT_SHIFTER);
        fs.p[0] = ve::toNorm (ve::def (ve::T_FORMANT_SHIFTER).p[0], 4.0f);
        const auto z = runChain (fs);
        float hzF = 0; devCents (z, hzF);
        std::printf ("FORMANTES +4 st: centroide %.0f -> %.0f Hz, f0 %.0f -> %.0f Hz\n", centroid (vocal), centroid (z), hzIn, hzF);
        ok &= centroid (z) > centroid (vocal) * 1.08 && std::abs (hzF - hzIn) < hzIn * 0.03f;
        fs.p[0] = ve::toNorm (ve::def (ve::T_FORMANT_SHIFTER).p[0], -4.0f);
        const auto z2 = runChain (fs);
        std::printf ("FORMANTES -4 st: centroide %.0f -> %.0f Hz\n", centroid (vocal), centroid (z2));
        ok &= centroid (z2) < centroid (vocal) * 0.95;
        if (getenv ("ONLY_PITCH")) { std::printf ("%s\n", ok ? "TODO OK" : "HAY FALLAS"); return ok ? 0 : 1; }
    }

    // -------------------------------------------------- 1) cada modulo solo, con sus valores por defecto
    if (! getenv ("SKIP_MODULES"))
    {
        std::printf ("\n== MODULOS (solo, por defecto, sin efectos de abajo) ==\n");
        for (int t = 1; t < ve::T_COUNT; ++t)
        {
            p.writeChain ({ VocalEngineProcessor::defaultState (t) });
            for (auto id : { "fx_pon", "fx_don", "fx_ron", "fx_bon" }) p.setParam (id, 0); p.setParam ("fx_form", 0); p.setParam ("fx_width", 100);
            p.setParam ("output", 0); p.setParam ("input", 0); p.setParam ("mix", 100);
            p.prepareToPlay (FS, 512);
            auto r = render (p, vocal, 0.0f);
            const bool bad = ! r.finite || r.peak > ceilDb + 0.01f || r.lufs < -40.0f;
            std::printf ("%-26s  LUFS %6.1f (%+5.1f)  pico %6.2f  TP %6.2f  %5.0f ms %s\n", ve::kMods[t].name, r.lufs, r.lufs + 18.0f, r.peak, r.tp, r.ms, bad ? "  <== FALLA" : "");
            ok &= ! bad;
        }
    }

    // -------------------------------------------------- 2) presets de artistas
    std::printf ("\n== PRESETS DE ARTISTAS ==\n");
    juce::String levels;
    float worstPk = -100, worstTp = -100, worstTail = -300, worstFloor = -300, worstThd = 0; double worstMs = 0;
    const float thdMax = getenv ("VE_THDMAX") ? (float) atof (getenv ("VE_THDMAX")) : 3.0f;
    const bool doLevels = getenv ("VE_LEVELS") != nullptr;
    for (int i = 0; i < (int) p.factory.size(); ++i)
    {
        p.loadPreset (i);
        p.prepareToPlay (FS, 512);
        auto r = render (p, vocal, 0.0f);
        p.prepareToPlay (FS, 512);
        auto h = render (p, vocal, 12.0f);            // entrada 12 dB mas caliente (picos por encima de 0 dBFS)
        p.setParam ("output", 6.0f); p.setParam ("autocal", 0.0f);
        p.prepareToPlay (FS, 512);
        auto x = render (p, vocal, 20.0f);            // +20 dB, sin auto calibracion y salida al maximo
        p.setParam ("autocal", 1.0f);
        // silencio despues de cantar: las colas deben morir y nada debe autooscilar (ruido con el transporte parado)
        float tailDb = -200, floorDb = -200;
        {
            juce::AudioBuffer<float> z (2, 512); juce::MidiBuffer mb2; double e = 0; int cnt = 0;
            for (int blk = 0; blk < (int) (11.0 * FS / 512); ++blk)
            {
                z.clear(); p.processBlock (z, mb2);
                if (blk * 512 > 8.0 * FS) for (int c = 0; c < 2; ++c) for (int i = 0; i < 512; ++i) { e += z.getSample (c, i) * z.getSample (c, i); ++cnt; }
            }
            tailDb = 10.0f * std::log10 ((float) (e / juce::jmax (1, cnt)) + 1e-20f);
            // piso de ruido de -80 dBFS (interfaz prendida sin cantar)
            juce::Random rn (3); e = 0; cnt = 0;
            for (int blk = 0; blk < (int) (6.0 * FS / 512); ++blk)
            {
                for (int c = 0; c < 2; ++c) for (int i = 0; i < 512; ++i) z.setSample (c, i, (rn.nextFloat() * 2 - 1) * 1.7e-4f);
                p.processBlock (z, mb2);
                if (blk * 512 > 3.0 * FS) for (int c = 0; c < 2; ++c) for (int i = 0; i < 512; ++i) { e += z.getSample (c, i) * z.getSample (c, i); ++cnt; }
            }
            floorDb = 10.0f * std::log10 ((float) (e / juce::jmax (1, cnt)) + 1e-20f);
        }
        const float thdLo = thdPercent (p, 196.0, -18.0f), thdHi = thdPercent (p, 987.77, -18.0f);
        worstThd = juce::jmax (worstThd, thdLo, thdHi);
        const bool bad = ! r.finite || ! h.finite || ! x.finite || juce::jmax (r.peak, h.peak, x.peak) > ceilDb + 0.01f || tailDb > -80.0f || floorDb > -66.0f || juce::jmax (thdLo, thdHi) > thdMax;
        worstTail = juce::jmax (worstTail, tailDb); worstFloor = juce::jmax (worstFloor, floorDb);
        worstPk = juce::jmax (worstPk, r.peak, h.peak, x.peak); worstTp = juce::jmax (worstTp, r.tp, h.tp, x.tp); worstMs = juce::jmax (worstMs, r.ms);
        std::printf ("%-34s %-16s LUFS %6.1f  pico %6.2f TP %6.2f | +12: pico %6.2f TP %6.2f | +20 out+6: pico %6.2f TP %6.2f | cola %6.1f piso %6.1f | THD %4.2f%% %4.2f%% | SAFE max %4.1f dB %3.0f%% | %4.0f ms%s\n",
                     p.factory[(size_t) i].name.toRawUTF8(), p.factory[(size_t) i].category.toRawUTF8(), r.lufs, r.peak, r.tp, h.peak, h.tp, x.peak, x.tp, tailDb, floorDb, thdLo, thdHi, r.limMax, r.limPct, r.ms, bad ? "  <== FALLA" : "");
        ok &= ! bad;
        if (doLevels)
        {
            // V4: se calibra la ganancia del limitador final (ultimo modulo) hacia el objetivo de tema terminado
            const float target = getenv ("VE_TARGET") ? (float) atof (getenv ("VE_TARGET")) : -10.5f;
            int limSlot = -1; float limNorm = 0;
            for (auto& [k, v] : p.factory[(size_t) i].values) if (k.endsWith ("_type") && (int) std::lround (v) == ve::T_VOCAL_LIMITER) limSlot = k.fromFirstOccurrenceOf ("s", false, false).getIntValue();
            for (auto& [k, v] : p.factory[(size_t) i].values) if (limSlot >= 0 && k == "s" + juce::String (limSlot) + "_p1") limNorm = v;
            const float oldDrive = limNorm * 18.0f;
            const float nd = juce::jlimit (0.0f, 14.0f, oldDrive + (target - r.lufs) * 1.15f);
            levels << p.factory[(size_t) i].name << "\t" << juce::String (nd, 2) << "\n";
        }
    }
    std::printf ("peor pico %.2f dBFS, peor true peak %.2f dBTP, CPU peor preset %.0f ms por 12 s de audio\n", worstPk, worstTp, worstMs);
    std::printf ("distorsion: peor THD %.2f%% (tono de 196 Hz y 988 Hz a -18 dBFS de pico (nivel de voz nominal), limite %.1f%%)\n", worstThd, thdMax);
    std::printf ("silencio: peor cola a los 8-11 s %.1f dBFS, peor salida con piso de ruido de -80 dBFS %.1f dBFS\n", worstTail, worstFloor);
    if (doLevels) { juce::File (getenv ("VE_LEVELS")).replaceWithText (levels); std::printf ("niveles escritos en %s\n", getenv ("VE_LEVELS")); }

    // -------------------------------------------------- 3) demo de audio
    if (auto* demo = getenv ("VE_DEMO"))
    {
        juce::AudioBuffer<float> all (2, 0), tmp;
        const char* names[] = { "Trap - Melodic Wide", "Rap - Grimy Raw", "Reggaeton - Perreo Clasico", "Pop - Whisper Pop", "Hyperpop - Rage Loud", "RnB - Silk Smooth" };
        juce::AudioBuffer<float> dry (2, (int) vocal.size()); for (int c = 0; c < 2; ++c) dry.copyFrom (c, 0, vocal.data(), (int) vocal.size());
        all.setSize (2, dry.getNumSamples() / 2); for (int c = 0; c < 2; ++c) all.copyFrom (c, 0, dry, c, 0, dry.getNumSamples() / 2);
        for (auto* n : names)
        {
            p.loadPreset (p.findPreset (n)); p.prepareToPlay (FS, 512);
            render (p, vocal, 0.0f, &tmp);
            const int len = tmp.getNumSamples() / 2, at = all.getNumSamples();
            all.setSize (2, at + len, true);
            for (int c = 0; c < 2; ++c) all.copyFrom (c, at, tmp, c, len / 4, len);
        }
        saveWav (all, juce::File (demo)); std::printf ("demo: %s\n", demo);
    }


    // -------------------------------------------------- 3b) cambio de cadena en tiempo real (creacion fuera del audio + cruce)
    {
        p.setNonRealtime (false);
        p.loadPreset (p.findPreset ("Trap - Dark Melodic")); p.prepareToPlay (FS, 512);
        juce::AudioBuffer<float> b (2, 512); juce::MidiBuffer mb; bool fin = true; float mx = 0; size_t pos = 0;
        auto block = [&] { for (int c = 0; c < 2; ++c) for (int i = 0; i < 512; ++i) b.setSample (c, i, vocal[(pos + (size_t) i) % vocal.size()] * 4.0f); pos += 512; p.processBlock (b, mb);
                           for (int c = 0; c < 2; ++c) for (int i = 0; i < 512; ++i) { const float v = b.getSample (c, i); fin &= std::isfinite (v); mx = juce::jmax (mx, std::abs (v)); } };
        for (int k = 0; k < 50; ++k) block();
        const char* seq[] = { "Trap - Melodic Wide", "Hyperpop - Hyperpop Glitch", "Hyperpop - Cloud Rap", "Rap - Grimy Raw" };
        for (auto* name : seq)
        {
            p.loadPreset (p.findPreset (name));
            for (int k = 0; k < 120; ++k) { if (k % 4 == 0) p.serviceModules(); block(); }
            bool match = true;
            for (int sl = 0; sl < ve::kSlots; ++sl) match &= p.installedType (sl) == (int) std::lround (p.apvts.getRawParameterValue (p.pid (sl, "type"))->load());
            std::printf ("tiempo real -> %-28s modulos instalados %s\n", name, match ? "OK" : "FALLA");
            ok &= match;
        }
        p.moveModule (0, 3); p.duplicateModule (1); p.removeModule (2); p.insertModule (0, ve::T_HARMONIZER);
        for (int k = 0; k < 120; ++k) { if (k % 4 == 0) p.serviceModules(); block(); }
        std::printf ("operaciones del rack en vivo: salida finita %s, pico %.2f dBFS (entrada +12 dB)\n", fin ? "OK" : "FALLA", juce::Decibels::gainToDecibels (mx));
        ok &= fin && mx <= juce::Decibels::decibelsToGain (ceilDb) + 1.0e-4f;
    }


    // -------------------------------------------------- 3c) asistente: escuchar, crear preset y chat
    {
        p.setNonRealtime (true);
        p.loadPreset (0); p.prepareToPlay (FS, 512);
        veai::Listener li (p); li.start();
        juce::AudioBuffer<float> b (2, 512); juce::MidiBuffer mb;
        for (size_t s0 = 0; s0 + 512 <= vocal.size(); s0 += 512)
        {
            for (int c = 0; c < 2; ++c) for (int i = 0; i < 512; ++i) b.setSample (c, i, vocal[s0 + (size_t) i] * 0.5f);
            p.processBlock (b, mb);
            if ((s0 / 512) % 8 == 0) li.pull();
        }
        li.stop();
        std::printf ("\nASISTENTE: voz analizada %.1f s, valida %d, f0 %.0f Hz, rango %.1f dB, eses %.0f Hz\n", li.prof.voicedSec, (int) li.prof.valid, li.prof.f0med, li.prof.dr, li.prof.sibFreq);
        ok &= li.prof.valid;
        if (auto* rf = getenv ("VE_REF")) { std::printf ("%s\n", veai::loadReference (juce::File (rf)).toRawUTF8()); }
        for (int st : { 1, 3 })
        {
            const auto rep = veai::buildPreset (p, li.prof, st);
            std::printf ("%s\n", rep.toRawUTF8());
            p.prepareToPlay (FS, 512);
            auto r = render (p, vocal, -6.0f);
            const float thd = thdPercent (p, 196.0, -18.0f);
            std::printf ("   -> %d modulos, LUFS %.1f, pico %.2f, THD %.2f%%\n", (int) p.readChain().size(), r.lufs, r.peak, thd);
            ok &= r.finite && r.peak <= ceilDb + 0.01f && thd < 3.0f;
        }
        const char* cmds[] = { "mas brillo", "un poco menos de reverb", "mas comprimida", "saca las eses", "menos barro", "esta muy aspera", "mas seca", "menos saturacion", "mucho mas cuerpo", "mas ancho", "pone autotune", "sin autotune", "deshacer", "hola que tal" };
        for (auto* c : cmds) std::printf ("CHAT> %s\n   %s\n", c, veai::applyCommand (p, c).toRawUTF8());
        p.prepareToPlay (FS, 512);
        auto r = render (p, vocal, -6.0f);
        std::printf ("   despues del chat: %d modulos, LUFS %.1f, pico %.2f\n", (int) p.readChain().size(), r.lufs, r.peak);
        ok &= r.finite && r.peak <= ceilDb + 0.01f;
    }

    // -------------------------------------------------- 4) capturas
    p.setNonRealtime (false);
    p.loadPreset (p.findPreset ("Trap - Melodic Wide")); p.prepareToPlay (FS, 512);
    { juce::AudioBuffer<float> tmp; render (p, vocal, 0.0f, &tmp); for (int k = 0; k < 8; ++k) p.analyse(); }
    {
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
        auto* ve = dynamic_cast<VocalEngineEditor*> (ed.get());
        ed->setSize (1600, 900); shot (*ed, "vocal_engine.png");
        ed->setSize (1280, 720); shot (*ed, "vocal_engine_80.png");
        ed->setSize (1600, 900);
        ve->rack.target = ve->rack.scroll = ve->rack.maxScroll(); ve->rack.layoutStrip(); ve->repaint();
        shot (*ed, "vocal_engine_scrolled.png");
        ve->rack.target = ve->rack.scroll = 0; ve->rack.layoutStrip();
        ve->openAdvanced (3); shot (*ed, "vocal_engine_advanced.png");
        ve->advanced.setVisible (false);
        ve->openAnalysis(); p.analyse();
        ve->analysis.log.push_back ({ true, "mas brillo" }); ve->analysis.log.push_back ({ false, "Subi el brillo: agudos 2.5 dB y aire 4.0 en FINAL TONE." });
        shot (*ed, "vocal_engine_analysis.png");
        ve->analysis.setVisible (false);
        // galeria de todas las tarjetas
        for (int gi = 0; gi < 5; ++gi)
        {
            std::vector<VocalEngineProcessor::SlotState> c;
            for (int t = gi * 12 + 1; t <= juce::jmin ((int) ve::T_COUNT - 1, gi * 12 + 12); ++t) c.push_back (VocalEngineProcessor::defaultState (t));
            p.writeChain (c); ve->rebuildRack();
            for (int half = 0; half < 3; ++half)
            {
                ve->rack.target = ve->rack.scroll = juce::jmin (ve->rack.maxScroll(), (float) (half * 5 * RackView::step)); ve->rack.layoutStrip();
                const juce::String fn = "cards_" + juce::String (gi) + "_" + juce::String (half) + ".png";
                shot (ve->rack, fn.toRawUTF8());
                if (ve->rack.maxScroll() <= half * 5 * RackView::step) break;
            }
        }
    }
    std::printf ("\n%s\n", ok ? "TODO OK" : "HAY FALLAS");
    return ok ? 0 : 1;
}
