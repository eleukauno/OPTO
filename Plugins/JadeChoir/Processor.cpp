#include "Processor.h"
#include "Editor.h"

using namespace zf;

Layout JadeChoirProcessor::layout()
{
    Layout l;
    // dobles
    l.add (pBool  ("dblOn",    "Double On",   true));
    l.add (pFloat ("dblVoices","Voices",      { 1.0f, 6.0f, 1.0f }, 4.0f, "", 0));
    l.add (pFloat ("dblDetune","Detune",      { 0.0f, 50.0f, 0.1f }, 12.0f, "ct"));
    l.add (pFloat ("dblSpread","Spread",      { 0.0f, 60.0f, 0.1f }, 18.0f, "ms"));
    l.add (pFloat ("dblWidth", "Dbl Width",   { 0.0f, 100.0f, 1.0f }, 85.0f, "%", 0));
    l.add (pFloat ("dblLvl",   "Dbl Level",   { 0.0f, 100.0f, 1.0f }, 70.0f, "%", 0));
    // armonias
    l.add (pBool  ("harmOn",   "Harmony On",  false));
    l.add (pFloat ("harmA",    "Voice A",     { -24.0f, 24.0f, 1.0f }, 4.0f, "st", 0));
    l.add (pFloat ("harmB",    "Voice B",     { -24.0f, 24.0f, 1.0f }, 7.0f, "st", 0));
    l.add (pFloat ("harmLvl",  "Harm Level",  { 0.0f, 100.0f, 1.0f }, 50.0f, "%", 0));
    l.add (pFloat ("harmWidth","Harm Width",  { 0.0f, 100.0f, 1.0f }, 70.0f, "%", 0));
    // chorus
    l.add (pBool  ("chOn",     "Chorus On",   false));
    l.add (pFloat ("chRate",   "Rate",        rangeSkew (0.05f, 6.0f, 0.8f), 0.6f, "Hz", 2));
    l.add (pFloat ("chDepth",  "Depth",       { 0.0f, 100.0f, 1.0f }, 40.0f, "%", 0));
    l.add (pFloat ("chMix",    "Chorus Mix",  { 0.0f, 100.0f, 1.0f }, 50.0f, "%", 0));
    // filtro
    l.add (pBool  ("fltOn",    "Filter On",   true));
    l.add (pFloat ("hpf",      "Low Cut",     rangeSkew (20.0f, 2000.0f, 250.0f), 150.0f, "Hz", 0));
    l.add (pFloat ("lpf",      "High Cut",    rangeSkew (1000.0f, 20000.0f, 8000.0f), 14000.0f, "Hz", 0));
    l.add (pFloat ("drive",    "Drive",       { 0.0f, 100.0f, 1.0f }, 0.0f, "%", 0));
    // delay
    l.add (pBool  ("dlyOn",    "Delay On",    false));
    l.add (pFloat ("dlyTime",  "Time",        rangeSkew (20.0f, 1500.0f, 300.0f), 375.0f, "ms", 0));
    l.add (pFloat ("dlyFb",    "Feedback",    { 0.0f, 90.0f, 1.0f }, 35.0f, "%", 0));
    l.add (pFloat ("dlyTone",  "Dly Tone",    rangeSkew (800.0f, 16000.0f, 4000.0f), 5000.0f, "Hz", 0));
    l.add (pFloat ("dlyMix",   "Delay Mix",   { 0.0f, 100.0f, 1.0f }, 25.0f, "%", 0));
    l.add (pBool  ("dlyPing",  "Ping-Pong",   true));
    // reverb
    l.add (pBool  ("revOn",    "Reverb On",   true));
    l.add (pFloat ("revSize",  "Size",        { 0.0f, 100.0f, 1.0f }, 60.0f, "%", 0));
    l.add (pFloat ("revDamp",  "Damping",     { 0.0f, 100.0f, 1.0f }, 45.0f, "%", 0));
    l.add (pFloat ("revPre",   "Pre-Delay",   { 0.0f, 150.0f, 1.0f }, 20.0f, "ms", 0));
    l.add (pFloat ("revMix",   "Reverb Mix",  { 0.0f, 100.0f, 1.0f }, 30.0f, "%", 0));
    // salida
    l.add (pFloat ("duck",     "Duck",        { 0.0f, 100.0f, 1.0f }, 0.0f, "%", 0));
    l.add (pFloat ("width",    "Width",       { 0.0f, 200.0f, 1.0f }, 120.0f, "%", 0));
    l.add (pFloat ("dry",      "Dry",         { 0.0f, 100.0f, 1.0f }, 100.0f, "%", 0));
    l.add (pFloat ("wet",      "Wet",         { 0.0f, 100.0f, 1.0f }, 60.0f, "%", 0));
    l.add (pFloat ("output",   "Output",      { -18.0f, 12.0f, 0.1f }, 0.0f, "dB"));
    return l;
}

JadeChoirProcessor::JadeChoirProcessor()
    : ProcessorBase (BusesProperties()
                        .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true),
                     layout(), "JadeChoir")
{
    // abreviaturas para que la lista se lea
    using V = std::vector<std::pair<juce::String, float>>;
    auto H = [] (float a, float b, float lvl) { return V { { "harmOn", 1 }, { "harmA", a }, { "harmB", b }, { "harmLvl", lvl } }; };
    auto join = [] (V a, const V& b) { a.insert (a.end(), b.begin(), b.end()); return a; };

    factory = {
        // ---------------- DOBLES
        { "Dobles", "Doble Natural",          { { "dblVoices", 2 }, { "dblDetune", 8 }, { "dblSpread", 15 }, { "revMix", 15 }, { "wet", 55 } } },
        { "Dobles", "Coro Ancho",             { { "dblVoices", 4 }, { "dblDetune", 14 }, { "dblSpread", 22 }, { "dblWidth", 100 }, { "width", 150 } } },
        { "Dobles", "Muro De Voces",          { { "dblVoices", 6 }, { "dblDetune", 20 }, { "dblSpread", 35 }, { "dblWidth", 100 }, { "width", 170 }, { "revMix", 35 }, { "wet", 75 } } },
        { "Dobles", "Doble Apretado",         { { "dblVoices", 2 }, { "dblDetune", 5 }, { "dblSpread", 8 }, { "dblWidth", 60 }, { "revOn", 0 }, { "wet", 50 } } },
        { "Dobles", "Coro Gospel",            { { "dblVoices", 6 }, { "dblDetune", 16 }, { "dblSpread", 30 }, { "revSize", 75 }, { "revMix", 40 }, { "wet", 80 }, { "hpf", 120 } } },
        { "Dobles", "Backs Pop",              { { "dblVoices", 4 }, { "dblDetune", 10 }, { "dblSpread", 18 }, { "hpf", 220 }, { "lpf", 12000 }, { "revMix", 25 } } },
        { "Dobles", "Backs Trap",             { { "dblVoices", 3 }, { "dblDetune", 9 }, { "dblSpread", 14 }, { "hpf", 300 }, { "dlyOn", 1 }, { "dlyTime", 250 }, { "dlyMix", 15 }, { "revMix", 20 } } },
        { "Dobles", "Coro Desafinado",        { { "dblVoices", 5 }, { "dblDetune", 40 }, { "dblSpread", 40 }, { "chOn", 1 }, { "chDepth", 60 } } },
    };

    auto add = [this] (const char* cat, const char* name, V v) { factory.push_back ({ cat, name, std::move (v) }); };
    add ("Armonias", "Tercera Arriba",        join (H (4, 0, 55), { { "dblVoices", 2 }, { "harmB", 4 } }));
    add ("Armonias", "Tercera Menor",         join (H (3, 3, 55), { { "dblVoices", 2 } }));
    add ("Armonias", "Quinta Arriba",         join (H (7, 7, 50), { { "dblVoices", 2 } }));
    add ("Armonias", "Triada Mayor",          join (H (4, 7, 55), { { "dblVoices", 3 }, { "revMix", 30 } }));
    add ("Armonias", "Triada Menor",          join (H (3, 7, 55), { { "dblVoices", 3 }, { "revMix", 30 } }));
    add ("Armonias", "Octava Abajo",          join (H (-12, -12, 45), { { "dblVoices", 2 }, { "lpf", 9000 } }));
    add ("Armonias", "Octava Arriba",         join (H (12, 12, 35), { { "dblVoices", 2 }, { "hpf", 300 } }));
    add ("Armonias", "Octavas Abajo y Arriba",join (H (-12, 12, 40), { { "dblVoices", 2 }, { "revMix", 30 } }));
    add ("Armonias", "Coro Angelical",        join (H (12, 7, 40), { { "dblVoices", 6 }, { "dblDetune", 14 }, { "revSize", 90 }, { "revMix", 55 }, { "hpf", 250 }, { "wet", 80 } }));
    add ("Armonias", "Coro Oscuro",           join (H (-12, -5, 50), { { "dblVoices", 4 }, { "lpf", 6000 }, { "revSize", 80 }, { "revMix", 40 } }));
    add ("Armonias", "R&B Stack",             join (H (4, 9, 45), { { "dblVoices", 4 }, { "dblDetune", 10 }, { "chOn", 1 }, { "chDepth", 25 }, { "revMix", 30 } }));
    // ---------------- MODULACION
    add ("Modulacion", "Chorus Clasico",      { { "dblVoices", 1 }, { "dblLvl", 0 }, { "chOn", 1 }, { "chRate", 0.8f }, { "chDepth", 45 }, { "chMix", 60 }, { "revMix", 15 } });
    add ("Modulacion", "Chorus Lento Ancho",  { { "dblVoices", 2 }, { "chOn", 1 }, { "chRate", 0.25f }, { "chDepth", 70 }, { "chMix", 70 }, { "width", 170 } });
    add ("Modulacion", "Vibrato Coro",        { { "dblVoices", 3 }, { "chOn", 1 }, { "chRate", 5.0f }, { "chDepth", 35 }, { "chMix", 100 } });
    add ("Modulacion", "Ensamble",            { { "dblVoices", 6 }, { "dblDetune", 18 }, { "chOn", 1 }, { "chRate", 0.5f }, { "chDepth", 55 }, { "revMix", 30 }, { "width", 160 } });
    add ("Modulacion", "Flotante",            join (H (12, 0, 30), { { "harmB", 12 }, { "chOn", 1 }, { "chRate", 0.15f }, { "chDepth", 80 }, { "revSize", 85 }, { "revMix", 45 } }));
    // ---------------- ESPACIOS
    add ("Espacios", "Sala Chica",            { { "dblVoices", 2 }, { "revSize", 30 }, { "revDamp", 60 }, { "revMix", 30 }, { "revPre", 10 } });
    add ("Espacios", "Iglesia",               { { "dblVoices", 4 }, { "revSize", 95 }, { "revDamp", 30 }, { "revMix", 55 }, { "revPre", 40 }, { "wet", 65 } });
    add ("Espacios", "Plate Brillante",       { { "dblVoices", 2 }, { "revSize", 55 }, { "revDamp", 10 }, { "revMix", 40 }, { "hpf", 300 } });
    add ("Espacios", "Delay Ping-Pong",       { { "dblVoices", 2 }, { "dlyOn", 1 }, { "dlyTime", 375 }, { "dlyFb", 40 }, { "dlyMix", 35 }, { "revMix", 15 } });
    add ("Espacios", "Slap Corto",            { { "dblVoices", 2 }, { "dlyOn", 1 }, { "dlyTime", 110 }, { "dlyFb", 10 }, { "dlyPing", 0 }, { "dlyMix", 30 }, { "revOn", 0 } });
    add ("Espacios", "Eco Largo Oscuro",      { { "dblVoices", 3 }, { "dlyOn", 1 }, { "dlyTime", 700 }, { "dlyFb", 60 }, { "dlyTone", 2000 }, { "dlyMix", 40 }, { "revMix", 35 } });
    add ("Espacios", "Ambient Infinito",      join (H (12, 7, 30), { { "dblVoices", 6 }, { "dlyOn", 1 }, { "dlyTime", 900 }, { "dlyFb", 65 }, { "dlyMix", 30 }, { "revSize", 100 }, { "revMix", 60 }, { "dry", 70 }, { "wet", 60 } }));
    // ---------------- TEXTURAS
    add ("Texturas", "Telefono",              { { "dblVoices", 2 }, { "hpf", 700 }, { "lpf", 3200 }, { "drive", 45 }, { "revMix", 10 } });
    add ("Texturas", "Radio Vieja",           { { "dblVoices", 3 }, { "hpf", 500 }, { "lpf", 4500 }, { "drive", 65 }, { "chOn", 1 }, { "chRate", 4.0f }, { "chDepth", 15 } });
    add ("Texturas", "Lo-Fi Calido",          { { "dblVoices", 3 }, { "lpf", 5000 }, { "drive", 30 }, { "chOn", 1 }, { "chRate", 0.3f }, { "chDepth", 30 }, { "revMix", 25 } });
    add ("Texturas", "Coro Saturado",         join (H (-12, 7, 40), { { "dblVoices", 4 }, { "drive", 70 }, { "hpf", 200 } }));
    add ("Texturas", "Susurros",              { { "dblVoices", 6 }, { "dblDetune", 25 }, { "dblSpread", 50 }, { "hpf", 900 }, { "revSize", 70 }, { "revMix", 45 }, { "dry", 50 } });
    // ---------------- PARA LA MEZCLA
    add ("Mezcla", "Duck: Coro Detras",       { { "dblVoices", 4 }, { "revMix", 40 }, { "dlyOn", 1 }, { "dlyMix", 25 }, { "duck", 70 } });
    add ("Mezcla", "Duck: Ecos Entre Frases", { { "dblVoices", 1 }, { "dblLvl", 0 }, { "dlyOn", 1 }, { "dlyTime", 500 }, { "dlyFb", 45 }, { "dlyMix", 50 }, { "revMix", 30 }, { "duck", 90 } });
    add ("Mezcla", "Solo Efecto (100% Wet)",  { { "dblVoices", 4 }, { "revMix", 40 }, { "dry", 0 }, { "wet", 100 } });
    add ("Mezcla", "Adlibs Lejanos",          { { "dblVoices", 2 }, { "hpf", 400 }, { "lpf", 7000 }, { "dlyOn", 1 }, { "dlyTime", 300 }, { "dlyMix", 30 }, { "revMix", 45 }, { "dry", 60 } });
}

void JadeChoirProcessor::prepareToPlay (double sampleRate, int block)
{
    fs = sampleRate;
    juce::Random rnd (42);
    for (int i = 0; i < maxDoubles; ++i)
    {
        dbl[i].prepare (fs, 40.0 + 6.0 * i);
        // cada doble: lado alternado, desafinacion alternada y retardo distinto
        dblPan[i] = (i % 2 == 0 ? -1.0f : 1.0f) * (0.45f + 0.55f * (float) (i / 2 + 1) / 3.0f);
        dblCents[i] = (i % 2 == 0 ? 1.0f : -1.0f) * (0.6f + 0.4f * rnd.nextFloat());
        dblDelay[i] = 0.35f + 0.65f * (float) (i + 1) / maxDoubles;
        driftPh[i] = rnd.nextFloat() * 6.28f;
    }
    for (auto& h : harm) h.prepare (fs, 50.0);
    for (int c = 0; c < 2; ++c)
    {
        chBuf[c].assign ((size_t) (fs * 0.05), 0.0f);
        dlBuf[c].assign ((size_t) (fs * 1.6), 0.0f);
        hp[c].reset(); lp[c].reset(); dlTone[c].reset(); dc[c].prepare (fs);
        pre[c].prepare ((int) (fs * 0.16));
    }
    chW = dlW = 0; chPh = 0;
    reverb.setSampleRate (fs);
    reverb.reset();
    wet.setSize (2, juce::jmax (16, block));
    duckEnv = 0; limEnv = 0;
}

void JadeChoirProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals nd;
    const int n = buffer.getNumSamples();
    const int nch = juce::jmin (2, getTotalNumInputChannels(), buffer.getNumChannels());
    if (n == 0) return;
    if (nch == 0) { buffer.clear(); return; }   // host sin entrada: nunca devolver basura
    if (wet.getNumSamples() < n) wet.setSize (2, n, false, false, true);
    wet.clear();

    // ---- parametros
    const bool dblOn = on ("dblOn"), harmOn = on ("harmOn"), chOn = on ("chOn");
    const bool fltOn = on ("fltOn"), dlyOn = on ("dlyOn"), revOn = on ("revOn");
    const int voices = juce::jlimit (1, maxDoubles, (int) std::round (val ("dblVoices")));
    const float detune = val ("dblDetune"), spreadMs = val ("dblSpread");
    const float dblW = val ("dblWidth") * 0.01f, dblLvl = val ("dblLvl") * 0.01f;
    for (int i = 0; i < maxDoubles; ++i) dbl[i].setRatio (std::pow (2.0f, dblCents[i] * detune / 1200.0f));
    harm[0].setRatio (std::pow (2.0f, val ("harmA") / 12.0f));
    harm[1].setRatio (std::pow (2.0f, val ("harmB") / 12.0f));
    const float harmLvl = val ("harmLvl") * 0.01f, harmW = val ("harmWidth") * 0.01f;
    const float chRate = val ("chRate"), chDepth = val ("chDepth") * 0.01f, chMix = val ("chMix") * 0.01f;
    for (int c = 0; c < 2; ++c)
    {
        hp[c].setHighPass (fs, val ("hpf")); lp[c].setLowPass (fs, val ("lpf"));
        dlTone[c].setLowPass (fs, val ("dlyTone"));
        pre[c].setDelay ((int) (val ("revPre") * 0.001 * fs));
    }
    const float drive = val ("drive") * 0.01f;
    const int dlyS = juce::jlimit (1, (int) dlBuf[0].size() - 1, (int) (val ("dlyTime") * 0.001 * fs));
    const float fb = val ("dlyFb") * 0.01f, dlyMix = val ("dlyMix") * 0.01f;
    const bool ping = on ("dlyPing");
    const float duck = val ("duck") * 0.01f, width = val ("width") * 0.01f;
    // compensacion: cuantas mas voces/armonias se apilan, mas se baja el wet (antes sumaba y clippeaba)
    const float stack = 1.0f + (dblOn ? voices * dblLvl * dblLvl * 0.9f : 0.0f) + (harmOn ? 2.0f * harmLvl * harmLvl : 0.0f);
    const float dryG = val ("dry") * 0.01f, wetG = val ("wet") * 0.01f / std::sqrt (stack) * 0.85f, outG = dbToGain (val ("output"));

    juce::Reverb::Parameters rp;
    rp.roomSize = 0.3f + 0.69f * val ("revSize") * 0.01f;
    rp.damping = val ("revDamp") * 0.01f;
    rp.width = 1.0f; rp.wetLevel = 1.0f; rp.dryLevel = 0.0f; rp.freezeMode = 0.0f;
    reverb.setParameters (rp);
    const float revMix = val ("revMix") * 0.01f;

    const float cDuckA = coefMs (5.0, fs), cDuckR = coefMs (300.0, fs);
    limRel = coefMs (120.0, fs);
    bool resetState = false;
    const int chSize = (int) chBuf[0].size(), dlSize = (int) dlBuf[0].size();
    const float twoPi = juce::MathConstants<float>::twoPi;

    float inPk = 0, wetPk = 0, maxDuck = 0, vAcc = 0;
    float* io[2] = { buffer.getWritePointer (0), buffer.getWritePointer (nch > 1 ? 1 : 0) };
    float* wo[2] = { wet.getWritePointer (0), wet.getWritePointer (1) };

    for (int s = 0; s < n; ++s)
    {
        const float l = io[0][s], r = nch > 1 ? io[1][s] : l;
        const float mono = 0.5f * (l + r);
        inPk = juce::jmax (inPk, std::abs (l), std::abs (r));

        // ---- generar voces
        float wl = l, wr = r;   // la voz seca tambien entra a los efectos
        if (dblOn)
            for (int i = 0; i < voices; ++i)
            {
                // un poco de deriva lenta para que suene humano
                driftPh[i] += twoPi * (0.11f + 0.05f * i) / (float) fs;
                if (driftPh[i] > twoPi) driftPh[i] -= twoPi;
                const float d = (spreadMs * dblDelay[i] + 1.5f * std::sin (driftPh[i])) * 0.001f * (float) fs;
                const float v = dbl[i].process (mono, juce::jmax (1.0f, d)) * dblLvl * (1.6f / std::sqrt ((float) voices));
                const float p = dblPan[i] * dblW;
                wl += v * std::sqrt (0.5f * (1.0f - p)) * 1.41f;
                wr += v * std::sqrt (0.5f * (1.0f + p)) * 1.41f;
                vAcc = juce::jmax (vAcc, std::abs (v));
            }
        if (harmOn)
        {
            const float a = harm[0].process (mono, 2.0f) * harmLvl;
            const float b = harm[1].process (mono, 2.0f) * harmLvl;
            wl += a * (1.0f + harmW) * 0.5f + b * (1.0f - harmW) * 0.5f;
            wr += a * (1.0f - harmW) * 0.5f + b * (1.0f + harmW) * 0.5f;
        }

        // ---- chorus estereo (LFOs en cuadratura)
        if (chOn)
        {
            chBuf[0][(size_t) chW] = wl; chBuf[1][(size_t) chW] = wr;
            chPh += twoPi * chRate / (float) fs; if (chPh > twoPi) chPh -= twoPi;
            float o[2];
            for (int c = 0; c < 2; ++c)
            {
                const float lfo = std::sin (chPh + (c == 0 ? 0.0f : 1.5708f));
                const float d = (float) fs * (0.012f + 0.008f * chDepth * lfo);
                float pos = (float) chW - d; while (pos < 0) pos += (float) chSize; if (pos >= (float) chSize) pos -= (float) chSize;
                const int i0 = (int) pos, i1 = (i0 + 1) % chSize; const float f = pos - (float) i0;
                o[c] = chBuf[c][(size_t) i0] + (chBuf[c][(size_t) i1] - chBuf[c][(size_t) i0]) * f;
            }
            if (++chW >= chSize) chW = 0;
            wl += (o[0] - wl) * chMix; wr += (o[1] - wr) * chMix;
        }

        // ---- filtro + drive
        float w[2] = { wl, wr };
        if (fltOn)
            for (int c = 0; c < 2; ++c)
            {
                float v = lp[c].process (hp[c].process (w[c]));
                if (drive > 0.001f)
                {
                    const float k = 1.0f + drive * 6.0f;
                    // saturacion simetrica (sin offset de continua: con silencio no genera nada)
                    v = std::tanh (v * k) / std::sqrt (k) * (1.0f + 0.5f * drive);
                }
                w[c] = v;
            }

        // ---- delay (ping-pong o estereo)
        if (dlyOn)
        {
            int rpos = dlW - dlyS; if (rpos < 0) rpos += dlSize;
            const float dL = dlBuf[0][(size_t) rpos], dR = dlBuf[1][(size_t) rpos];
            const float fL = dlTone[0].process (dL), fR = dlTone[1].process (dR);
            if (ping) { dlBuf[0][(size_t) dlW] = 0.5f * (w[0] + w[1]) + fR * fb; dlBuf[1][(size_t) dlW] = fL * fb; }
            else      { dlBuf[0][(size_t) dlW] = w[0] + fL * fb; dlBuf[1][(size_t) dlW] = w[1] + fR * fb; }
            if (++dlW >= dlSize) dlW = 0;
            w[0] += dL * dlyMix * 1.4f; w[1] += dR * dlyMix * 1.4f;
        }

        wo[0][s] = w[0]; wo[1][s] = w[1];
    }

    // ---- reverb (en bloque) con pre-delay
    if (revOn && revMix > 0.001f)
    {
        juce::AudioBuffer<float> rv (2, n);
        for (int c = 0; c < 2; ++c)
            for (int s = 0; s < n; ++s) rv.setSample (c, s, pre[c].process (wo[c][s]));
        reverb.processStereo (rv.getWritePointer (0), rv.getWritePointer (1), n);
        for (int c = 0; c < 2; ++c) wet.addFrom (c, 0, rv, c, 0, n, revMix * 0.7f);
    }

    // ---- mezcla final: seco + efectos (con duck y ancho)
    for (int s = 0; s < n; ++s)
    {
        const float l = io[0][s], r = nch > 1 ? io[1][s] : l;
        const float a = juce::jmax (std::abs (l), std::abs (r));
        duckEnv = a > duckEnv ? a + cDuckA * (duckEnv - a) : a + cDuckR * (duckEnv - a);
        const float dk = 1.0f - duck * juce::jlimit (0.0f, 1.0f, (gainToDb (duckEnv) + 45.0f) / 30.0f) * 0.9f;
        maxDuck = juce::jmax (maxDuck, 1.0f - dk);
        float wl = wo[0][s] * wetG * dk, wr = wo[1][s] * wetG * dk;
        const float m = 0.5f * (wl + wr), sd = 0.5f * (wl - wr) * width;
        wl = m + sd; wr = m - sd;
        wetPk = juce::jmax (wetPk, std::abs (wl), std::abs (wr));
        // limitador de seguridad por envolvente (no recorta la onda): techo -1 dBFS
        float yl = (l * dryG + wl) * outG, yr = (r * dryG + wr) * outG;
        if (! std::isfinite (yl) || ! std::isfinite (yr)) { yl = yr = 0.0f; resetState = true; }
        const float pk = juce::jmax (std::abs (yl), std::abs (yr));
        limEnv = pk > limEnv ? pk : pk + limRel * (limEnv - pk);
        const float g = limEnv > 0.89f ? 0.89f / limEnv : 1.0f;
        io[0][s] = yl * g;
        if (nch > 1) io[1][s] = yr * g;
    }
    if (nch == 1 && buffer.getNumChannels() > 1) buffer.copyFrom (1, 0, buffer, 0, 0, n);

    if (resetState) prepareToPlay (fs, n);   // si algo exploto (NaN), se reinicia todo en vez de sacar ruido
    float outPk = 0;
    for (int c = 0; c < nch; ++c) outPk = juce::jmax (outPk, buffer.getMagnitude (c, 0, n));
    duckNow = maxDuck; voiceLvl = vAcc;
    mIn.pushMax (gainToDb (inPk));
    mWet.pushMax (gainToDb (wetPk));
    mOut.pushMax (gainToDb (outPk));
}

juce::AudioProcessorEditor* JadeChoirProcessor::createEditor()
{
    zfc::setTheme (zfc::jadeTheme);
    return new JadeChoirEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new JadeChoirProcessor(); }
