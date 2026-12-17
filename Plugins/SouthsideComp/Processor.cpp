#include "Processor.h"
#include "Editor.h"

using namespace zf;

const juce::StringArray SouthsideCompProcessor::styleNames { "CLEAN", "CLASSIC", "OPTO", "VOCAL", "MASTER", "BUS", "PUNCH", "PUMP" };

Layout SouthsideCompProcessor::layout()
{
    Layout l;
    l.add (pChoice ("style",   "Style",      styleNames, 0));
    l.add (pFloat ("thr",      "Threshold",  { -60.0f, 0.0f, 0.1f }, -18.0f, "dB"));
    l.add (pRatio ("ratio",    "Ratio",      1.0f, 100.0f, 4.0f, 99.0f));
    l.add (pFloat ("knee",     "Knee",       rangeSkew (0.0f, 72.0f, 12.0f), 6.0f, "dB"));
    l.add (pFloat ("range",    "Range",      { 0.0f, 60.0f, 0.1f }, 60.0f, "dB"));
    l.add (pFloat ("attack",   "Attack",     rangeSkew (0.005f, 250.0f, 10.0f), 10.0f, "ms", 2));
    l.add (pFloat ("release",  "Release",    rangeSkew (10.0f, 2500.0f, 200.0f), 150.0f, "ms", 0));
    l.add (pFloat ("hold",     "Hold",       rangeSkew (0.0f, 500.0f, 50.0f), 0.0f, "ms", 0));
    l.add (pFloat ("look",     "Lookahead",  { 0.0f, 20.0f, 0.1f }, 0.0f, "ms"));
    l.add (pBool  ("autoRel",  "Auto Rel",   false));
    l.add (pFloat ("gain",     "Gain",       { -36.0f, 36.0f, 0.1f }, 0.0f, "dB"));
    l.add (pBool  ("autoGain", "Auto Gain",  false));
    l.add (pFloat ("mix",      "Dry/Wet",    { 0.0f, 100.0f, 1.0f }, 100.0f, "%", 0));
    l.add (pFloat ("sat",      "Saturate",   { 0.0f, 100.0f, 1.0f }, 0.0f, "%", 0));
    l.add (pFloat ("output",   "Output",     { -36.0f, 36.0f, 0.1f }, 0.0f, "dB"));
    // sidechain
    l.add (pFloat ("scHpf",    "SC Low Cut", rangeSkew (10.0f, 2000.0f, 150.0f), 10.0f, "Hz", 0));
    l.add (pFloat ("scLpf",    "SC High Cut",rangeSkew (500.0f, 20000.0f, 6000.0f), 20000.0f, "Hz", 0));
    l.add (pFloat ("link",     "Stereo Link",{ 0.0f, 100.0f, 1.0f }, 100.0f, "%", 0));
    l.add (pChoice ("chMode",  "Channels",   { "STEREO", "MID", "SIDE" }, 0));
    l.add (pBool  ("extSc",    "Ext SC",     false));
    l.add (pBool  ("scListen", "SC Listen",  false));
    l.add (pChoice ("os",      "Oversample", { "OFF", "2X", "4X" }, 0));
    return l;
}

SouthsideCompProcessor::SouthsideCompProcessor()
    : ProcessorBase (BusesProperties()
                        .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)
                        .withInput ("Sidechain", juce::AudioChannelSet::stereo(), false),
                     layout(), "SouthsideComp")
{
    factory = {
        { "Voces", "Lead Parejo",          { { "style", 3 }, { "thr", -22 }, { "ratio", 3 }, { "knee", 12 }, { "attack", 8 }, { "release", 120 }, { "autoRel", 1 }, { "autoGain", 1 }, { "scHpf", 120 } } },
        { "Voces", "Rap Pegado",           { { "style", 0 }, { "thr", -26 }, { "ratio", 6 }, { "knee", 4 }, { "attack", 2 }, { "release", 60 }, { "autoGain", 1 }, { "scHpf", 150 }, { "sat", 15 } } },
        { "Voces", "Trap Brillante",       { { "style", 6 }, { "thr", -24 }, { "ratio", 4 }, { "knee", 6 }, { "attack", 12 }, { "release", 80 }, { "autoGain", 1 }, { "scHpf", 180 } } },
        { "Voces", "R&B Opto",             { { "style", 2 }, { "thr", -20 }, { "ratio", 3 }, { "knee", 18 }, { "attack", 15 }, { "release", 300 }, { "autoGain", 1 } } },
        { "Voces", "Paralelo Aplastado",   { { "style", 0 }, { "thr", -40 }, { "ratio", 20 }, { "attack", 0.5f }, { "release", 50 }, { "autoGain", 1 }, { "mix", 35 }, { "sat", 25 } } },
        { "Voces", "Pico Control (Look)",  { { "style", 0 }, { "thr", -12 }, { "ratio", 10 }, { "knee", 2 }, { "attack", 0.1f }, { "release", 40 }, { "look", 2 }, { "autoGain", 1 } } },
        { "Drums", "Kick Punch",           { { "style", 6 }, { "thr", -18 }, { "ratio", 4 }, { "attack", 25 }, { "release", 70 }, { "knee", 4 }, { "autoGain", 1 } } },
        { "Drums", "Snare Gordo",          { { "style", 1 }, { "thr", -22 }, { "ratio", 5 }, { "attack", 6 }, { "release", 90 }, { "sat", 20 }, { "autoGain", 1 } } },
        { "Drums", "Drum Bus Glue",        { { "style", 5 }, { "thr", -16 }, { "ratio", 2 }, { "knee", 10 }, { "attack", 30 }, { "release", 200 }, { "autoRel", 1 }, { "scHpf", 90 }, { "autoGain", 1 } } },
        { "Drums", "Room Destruido",       { { "style", 7 }, { "thr", -38 }, { "ratio", 30 }, { "attack", 0.2f }, { "release", 120 }, { "autoGain", 1 }, { "sat", 40 } } },
        { "Drums", "Sidechain Kick Pump",  { { "style", 7 }, { "thr", -30 }, { "ratio", 8 }, { "attack", 1 }, { "release", 180 }, { "extSc", 1 }, { "range", 18 } } },
        { "Instrumentos", "808 Sostener",  { { "style", 2 }, { "thr", -20 }, { "ratio", 4 }, { "attack", 20 }, { "release", 250 }, { "sat", 20 }, { "autoGain", 1 } } },
        { "Instrumentos", "Guitarras",     { { "style", 1 }, { "thr", -20 }, { "ratio", 3 }, { "attack", 10 }, { "release", 150 }, { "autoGain", 1 } } },
        { "Bus", "Mix Bus Glue",           { { "style", 5 }, { "thr", -10 }, { "ratio", 2 }, { "knee", 12 }, { "attack", 30 }, { "release", 300 }, { "autoRel", 1 }, { "scHpf", 60 }, { "os", 1 } } },
        { "Master", "Master Transparente", { { "style", 4 }, { "thr", -8 }, { "ratio", 1.5f }, { "knee", 24 }, { "attack", 30 }, { "release", 400 }, { "autoRel", 1 }, { "range", 4 }, { "os", 2 } } },
        { "Master", "Master Side Control", { { "style", 4 }, { "thr", -14 }, { "ratio", 2 }, { "knee", 12 }, { "attack", 20 }, { "release", 250 }, { "chMode", 2 }, { "os", 1 } } },
    };
}

void SouthsideCompProcessor::updateOversampling (int index, int block)
{
    if (index == osIndex) return;
    osIndex = index;
    if (index > 0 && os[index] != nullptr) os[index]->reset();
    const float osLat = index > 0 && os[index] != nullptr ? os[index]->getLatencyInSamples() : 0.0f;
    setLatencySamples (juce::roundToInt (osLat) + juce::jmax (0, laNow));
    juce::ignoreUnused (block);
}

void SouthsideCompProcessor::prepareToPlay (double sampleRate, int block)
{
    fs = sampleRate;
    maxBlock = juce::jmax (block, 16);
    for (int i = 1; i <= 2; ++i)
    {
        os[i] = std::make_unique<juce::dsp::Oversampling<float>> (2, (size_t) i,
                    juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, true);
        os[i]->initProcessing ((size_t) maxBlock);
    }
    for (int c = 0; c < 2; ++c)
    {
        delay[c].prepare ((int) std::ceil (0.021 * fs));
        scHp[c].reset(); scHp2[c].reset(); scLp[c].reset(); dc[c].prepare (fs * 4);
        env[c] = gr[c] = slowGr[c] = 0; lastGain[c] = 1; holdC[c] = 0;
    }
    gainBuf.setSize (2, maxBlock);
    dryBuf.setSize (2, maxBlock * 4);
    osIndex = -1; laNow = -1;
}

void SouthsideCompProcessor::pushFrame (float in, float out, float g)
{
    accIn = juce::jmax (accIn, in); accOut = juce::jmax (accOut, out); accGr = juce::jmax (accGr, g);
    if (++accN >= (int) (fs / 120.0))
    {
        int s1, n1, s2, n2;
        fifo.prepareToWrite (1, s1, n1, s2, n2);
        if (n1 > 0) frames[(size_t) s1] = { gainToDb (accIn), gainToDb (accOut), accGr };
        fifo.finishedWrite (n1);
        accIn = accOut = accGr = 0; accN = 0;
    }
}

void SouthsideCompProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals nd;
    auto main = getBusBuffer (buffer, true, 0);
    const int n = main.getNumSamples();
    const int nch = juce::jmin (2, main.getNumChannels());
    if (nch == 0 || n == 0) return;
    if (n > maxBlock) { prepareToPlay (fs, n); }

    // ---- estilos: topologia del detector y comportamiento del release
    struct S { bool fb; float rmsMs; float kneeAdd; float progRel; float atkMul; bool linRel; };
    static const S styles[] = {
        { false, 0.0f,  0.0f, 0.0f, 1.0f, false },   // CLEAN: feed-forward, pico, limpio
        { true,  0.0f,  2.0f, 0.2f, 1.0f, false },   // CLASSIC: feedback, mas musical
        { false, 25.0f, 6.0f, 0.9f, 1.6f, false },   // OPTO: RMS lento, release dependiente del programa
        { false, 8.0f,  6.0f, 0.4f, 1.0f, false },   // VOCAL: RMS corto, rodilla suave
        { false, 30.0f, 4.0f, 0.6f, 1.2f, false },   // MASTER: RMS largo, transparente
        { true,  5.0f,  2.0f, 0.3f, 1.0f, false },   // BUS: feedback con glue
        { false, 0.0f,  0.0f, 0.1f, 2.2f, false },   // PUNCH: deja pasar el transitorio
        { false, 0.0f,  0.0f, 0.0f, 1.0f, true  } }; // PUMP: release lineal en dB (bombeo)
    const S& st = styles[juce::jlimit (0, 7, idx ("style"))];

    const float thr = val ("thr");
    const float ratio = val ("ratio") >= 99.0f ? 1000.0f : val ("ratio");
    const float knee = val ("knee") + st.kneeAdd;
    const float range = val ("range");
    const float atkMs = val ("attack") * st.atkMul, relMs = val ("release");
    const float cAtk = coefMs (atkMs, fs), cRel = coefMs (relMs, fs), cRelFast = coefMs (relMs * 0.25, fs);
    const float cSlow = coefMs (800.0, fs);
    const float cRms = st.rmsMs > 0 ? coefMs (st.rmsMs, fs) : 0.0f;
    const float linStep = 60.0f / (float) (relMs * 0.001 * fs);   // dB por muestra (modo PUMP)
    const int holdS = (int) (val ("hold") * 0.001 * fs);
    const bool autoRel = on ("autoRel");
    const float link = val ("link") * 0.01f;
    const int chMode = idx ("chMode");
    const bool listen = on ("scListen");
    float makeup = val ("gain");
    if (on ("autoGain")) makeup += juce::jlimit (0.0f, 30.0f, -0.5f * gainComputer (0.0f, thr, ratio, knee));
    const float mix = val ("mix") * 0.01f, sat = val ("sat") * 0.01f;
    const float outG = dbToGain (val ("output"));

    // lookahead
    const int la = (int) std::round (val ("look") * 0.001 * fs);
    if (la != laNow) { laNow = la; for (auto& d : delay) d.setDelay (la); osIndex = -1; }
    updateOversampling (idx ("os"), n);

    // sidechain
    const bool ext = on ("extSc") && getBusCount (true) > 1 && getBus (true, 1)->isEnabled();
    juce::AudioBuffer<float> scBuf;
    if (ext) scBuf = getBusBuffer (buffer, true, 1);
    const float hpF = val ("scHpf"), lpF = val ("scLpf");
    for (int c = 0; c < 2; ++c)
    {
        if (hpF > 11.0f) { scHp[c].setHighPass (fs, hpF, 0.54); scHp2[c].setHighPass (fs, hpF, 1.31); }
        else { scHp[c].setPassthrough(); scHp2[c].setPassthrough(); }
        if (lpF < 19900.0f) scLp[c].setLowPass (fs, lpF); else scLp[c].setPassthrough();
    }

    float* ch[2] = { main.getWritePointer (0), main.getWritePointer (nch > 1 ? 1 : 0) };

    // M/S
    if (chMode != 0 && nch == 2)
        for (int s = 0; s < n; ++s)
        {
            const float l = ch[0][s], r = ch[1][s];
            ch[0][s] = 0.5f * (l + r); ch[1][s] = 0.5f * (l - r);
        }

    float inPk = 0, maxGr = 0;

    // ---- 1) detector y ganancia a la frecuencia base
    for (int s = 0; s < n; ++s)
    {
        float det[2];
        for (int c = 0; c < 2; ++c)
        {
            const int cc = juce::jmin (c, nch - 1);
            float x;
            if (ext) x = scBuf.getSample (juce::jmin (c, scBuf.getNumChannels() - 1), s);
            else if (st.fb) x = ch[cc][s] * lastGain[c];       // feedback: escucha la salida
            else x = ch[cc][s];
            if (chMode == 1 && ! ext) x = ch[0][s];              // solo Mid
            if (chMode == 2 && ! ext && nch == 2) x = ch[1][s];  // solo Side
            x = scLp[c].process (scHp2[c].process (scHp[c].process (x)));
            det[c] = x;
            inPk = juce::jmax (inPk, std::abs (ch[cc][s]));
        }
        if (listen)
        {
            for (int c = 0; c < nch; ++c) ch[c][s] = det[c];
            continue;
        }

        float lvl[2];
        for (int c = 0; c < 2; ++c)
        {
            if (cRms > 0) { const float q = det[c] * det[c]; env[c] = q + cRms * (env[c] - q); lvl[c] = 10.0f * std::log10 (env[c] + 1e-12f) + 3.0f; }
            else lvl[c] = gainToDb (std::abs (det[c]));
        }
        const float lmax = juce::jmax (lvl[0], lvl[1]);

        for (int c = 0; c < 2; ++c)
        {
            const float l = lmax * link + lvl[c] * (1.0f - link);
            // en feedback el detector ya escucha la salida comprimida: se refuerza un poco
            // la pendiente para que el ratio efectivo se parezca al marcado
            float want = gainComputer (l, thr, ratio, knee) * (st.fb ? 1.35f : 1.0f);
            want = juce::jmax (want, -range);

            if (want < gr[c]) { gr[c] = want + cAtk * (gr[c] - want); holdC[c] = holdS; }
            else if (holdC[c] > 0) --holdC[c];
            else if (st.linRel) gr[c] = juce::jmin (want, gr[c] + linStep);
            else
            {
                float c0 = cRel;
                const float prog = juce::jmax (st.progRel, autoRel ? 0.8f : 0.0f);
                if (prog > 0)
                {
                    // auto release: transitorios sueltan rapido, compresion sostenida suelta lento
                    const float sustained = juce::jlimit (0.0f, 1.0f, -slowGr[c] / 8.0f);
                    c0 = cRelFast + (cRel - cRelFast) * (1.0f - prog + prog * sustained);
                }
                gr[c] = want + c0 * (gr[c] - want);
            }
            slowGr[c] = gr[c] + cSlow * (slowGr[c] - gr[c]);
            lastGain[c] = dbToGain (gr[c]);
        }

        // ganancia final por canal (en M/S solo se toca el componente elegido)
        for (int c = 0; c < 2; ++c)
        {
            float g = lastGain[c] * dbToGain (makeup);
            if (chMode == 1 && c == 1) g = 1.0f;
            if (chMode == 2 && c == 0) g = 1.0f;
            gainBuf.setSample (c, s, g);
        }
        maxGr = juce::jmin (maxGr, juce::jmin (gr[0], gr[1]));
        for (int c = 0; c < nch; ++c) ch[c][s] = delay[c].process (ch[c][s]);
    }

    float outPk = 0;
    if (! listen)
    {
        // ---- 2) aplicar ganancia, saturacion y mezcla (con oversampling)
        const int factor = osIndex == 2 ? 4 : (osIndex == 1 ? 2 : 1);
        juce::dsp::AudioBlock<float> block (main.getArrayOfWritePointers(), (size_t) nch, (size_t) n);
        juce::dsp::AudioBlock<float> up = factor > 1 ? os[osIndex]->processSamplesUp (block) : block;
        const int un = (int) up.getNumSamples();
        for (int c = 0; c < nch; ++c)
        {
            float* d = up.getChannelPointer ((size_t) c);
            const float* gb = gainBuf.getReadPointer (c);
            for (int s = 0; s < un; ++s)
            {
                // interpola la ganancia entre muestras de la frecuencia base
                const float pos = (float) s / factor;
                const int i0 = juce::jmin ((int) pos, n - 1), i1 = juce::jmin (i0 + 1, n - 1);
                const float g = gb[i0] + (gb[i1] - gb[i0]) * (pos - (float) i0);
                const float dry = d[s];
                float y = dry * g;
                if (sat > 0.001f)
                {
                    const float k = 1.0f + sat * 3.0f;
                    const float b = 0.1f * sat;
                    const float ys = (std::tanh (k * y + b) - std::tanh (b)) / k;
                    y = dc[c].process (y + (ys - y) * juce::jmin (1.0f, sat * 1.3f));
                }
                d[s] = (dry + (y - dry) * mix);
            }
        }
        if (factor > 1) os[osIndex]->processSamplesDown (block);
    }

    // volver de M/S y salida
    if (chMode != 0 && nch == 2)
        for (int s = 0; s < n; ++s)
        {
            const float m = ch[0][s], sd = ch[1][s];
            ch[0][s] = m + sd; ch[1][s] = m - sd;
        }
    for (int s = 0; s < n; ++s)
    {
        float pk = 0;
        for (int c = 0; c < nch; ++c) { ch[c][s] *= outG; pk = juce::jmax (pk, std::abs (ch[c][s])); }
        outPk = juce::jmax (outPk, pk);
        const float g = juce::jmin (gainBuf.getSample (0, s), gainBuf.getSample (1, s));
        // nivel de entrada estimado = salida / ganancia aplicada
        const float inEst = listen ? pk : pk / juce::jmax (1e-6f, g * outG);
        pushFrame (inEst, pk, listen ? 0.0f : juce::jmax (0.0f, -gainToDb (g / dbToGain (makeup))));
    }
    if (nch == 1 && main.getNumChannels() > 1) main.copyFrom (1, 0, main, 0, 0, n);

    grNow = -maxGr;
    mIn.pushMax (gainToDb (inPk));
    mOut.pushMax (gainToDb (outPk));
}

juce::AudioProcessorEditor* SouthsideCompProcessor::createEditor()
{
    zfc::setTheme (zfc::vintageTheme);
    zfc::realStyle = true;
    zfc::serifUI = true;
    zfc::plate = juce::Colour (0xff1c1a17);     // negro envejecido
    zfc::engrave = juce::Colour (0xffe6dcc4);   // serigrafia crema
    zfc::led = juce::Colour (0xffffb347);       // lampara ambar
    return new SouthsideCompEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new SouthsideCompProcessor(); }
