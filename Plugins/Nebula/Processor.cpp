#include "Processor.h"
#include "Editor.h"

using namespace zf;

const juce::StringArray NebulaProcessor::divisions { "1/2", "1/4", "1/8", "1/8T", "1/16", "1/16T", "1/32" };
static const float divBeats[] = { 2.0f, 1.0f, 0.5f, 1.0f / 3.0f, 0.25f, 1.0f / 6.0f, 0.125f };

Layout NebulaProcessor::layout()
{
    Layout l;
    // GLITCH
    l.add (pBool  ("glOn",     "Glitch On",    true));
    l.add (pChoice ("glDiv",   "Division",     divisions, 4));
    l.add (pFloat ("glProb",   "Probability",  { 0.0f, 100.0f, 1.0f }, 35.0f, "%", 0));
    l.add (pFloat ("glStut",   "Stutter",      { 0.0f, 100.0f, 1.0f }, 60.0f, "%", 0));
    l.add (pFloat ("glRev",    "Reverse",      { 0.0f, 100.0f, 1.0f }, 30.0f, "%", 0));
    l.add (pFloat ("glGate",   "Gate",         { 0.0f, 100.0f, 1.0f }, 25.0f, "%", 0));
    l.add (pFloat ("glStop",   "Tape Stop",    { 0.0f, 100.0f, 1.0f }, 15.0f, "%", 0));
    l.add (pFloat ("glRepeat", "Repeats",      { 2.0f, 16.0f, 1.0f }, 4.0f, "x", 0));
    l.add (pFloat ("glMix",    "Glitch Mix",   { 0.0f, 100.0f, 1.0f }, 100.0f, "%", 0));
    // GRAIN
    l.add (pBool  ("grOn",     "Grain On",     false));
    l.add (pFloat ("grSize",   "Grain Size",   rangeSkew (10.0f, 600.0f, 90.0f), 90.0f, "ms", 0));
    l.add (pFloat ("grDens",   "Density",      rangeSkew (1.0f, 80.0f, 12.0f), 14.0f, "/s", 0));
    l.add (pFloat ("grPitch",  "Pitch",        { -24.0f, 24.0f, 1.0f }, 0.0f, "st", 0));
    l.add (pFloat ("grRand",   "Pitch Rand",   { 0.0f, 12.0f, 0.1f }, 0.0f, "st"));
    l.add (pFloat ("grScat",   "Scatter",      { 0.0f, 100.0f, 1.0f }, 40.0f, "%", 0));
    l.add (pFloat ("grRev",    "Grain Rev",    { 0.0f, 100.0f, 1.0f }, 20.0f, "%", 0));
    l.add (pFloat ("grFb",     "Grain Fb",     { 0.0f, 90.0f, 1.0f }, 0.0f, "%", 0));
    l.add (pFloat ("grSpread", "Grain Spread", { 0.0f, 100.0f, 1.0f }, 70.0f, "%", 0));
    l.add (pFloat ("grMix",    "Grain Mix",    { 0.0f, 100.0f, 1.0f }, 50.0f, "%", 0));
    // COLOR
    l.add (pFloat ("wobble",   "Wobble",       { 0.0f, 100.0f, 1.0f }, 0.0f, "%", 0));
    l.add (pFloat ("bits",     "Bits",         { 2.0f, 16.0f, 0.1f }, 16.0f, "bit", 1));
    l.add (pFloat ("downs",    "Downsample",   rangeSkew (1.0f, 40.0f, 6.0f), 1.0f, "x", 1));
    l.add (pFloat ("dist",     "Distortion",   { 0.0f, 100.0f, 1.0f }, 0.0f, "%", 0));
    l.add (pChoice ("distType","Dist Type",    { "WARM", "FUZZ", "FOLD", "RECT" }, 0));
    l.add (pFloat ("magnetic", "Magnetic",     { 0.0f, 100.0f, 1.0f }, 0.0f, "%", 0));
    l.add (pFloat ("noise",    "Noise",        { 0.0f, 100.0f, 1.0f }, 0.0f, "%", 0));
    l.add (pFloat ("crackle",  "Crackle",      { 0.0f, 100.0f, 1.0f }, 0.0f, "%", 0));
    // FILTER
    l.add (pChoice ("fType",   "Filter",       { "OFF", "LP", "HP", "BP" }, 0));
    l.add (pFloat ("fCut",     "Cutoff",       rangeSkew (30.0f, 18000.0f, 1200.0f), 4000.0f, "Hz", 0));
    l.add (pFloat ("fRes",     "Resonance",    { 0.0f, 100.0f, 1.0f }, 20.0f, "%", 0));
    l.add (pFloat ("fLfoRate", "LFO Rate",     rangeSkew (0.02f, 12.0f, 1.0f), 0.5f, "Hz", 2));
    l.add (pFloat ("fLfoAmt",  "LFO Depth",    { 0.0f, 100.0f, 1.0f }, 0.0f, "%", 0));
    // SPACE
    l.add (pFloat ("space",    "Space",        { 0.0f, 100.0f, 1.0f }, 0.0f, "%", 0));
    l.add (pFloat ("spSize",   "Space Size",   { 0.0f, 100.0f, 1.0f }, 70.0f, "%", 0));
    // SALIDA
    l.add (pFloat ("chaos",    "Chaos",        { 0.0f, 100.0f, 1.0f }, 30.0f, "%", 0));
    l.add (pFloat ("width",    "Width",        { 0.0f, 200.0f, 1.0f }, 110.0f, "%", 0));
    l.add (pFloat ("mix",      "Mix",          { 0.0f, 100.0f, 1.0f }, 100.0f, "%", 0));
    l.add (pFloat ("output",   "Output",       { -24.0f, 12.0f, 0.1f }, 0.0f, "dB"));
    return l;
}

NebulaProcessor::NebulaProcessor()
    : ProcessorBase (BusesProperties()
                        .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true),
                     layout(), "Nebula")
{
    using V = std::vector<std::pair<juce::String, float>>;
    auto add = [this] (const char* cat, const char* name, V v) { factory.push_back ({ cat, name, std::move (v) }); };
    const V glitchOff { { "glOn", 0 } };
    auto join = [] (V a, const V& b) { a.insert (a.end(), b.begin(), b.end()); return a; };

    // ---------------- GLITCH
    add ("Glitch", "Stutter 1/16",            { { "glDiv", 4 }, { "glProb", 45 }, { "glStut", 100 }, { "glRev", 0 }, { "glGate", 0 }, { "glStop", 0 } });
    add ("Glitch", "Stutter Rapido 1/32",     { { "glDiv", 6 }, { "glProb", 40 }, { "glStut", 100 }, { "glRev", 0 }, { "glGate", 0 }, { "glStop", 0 }, { "glRepeat", 8 } });
    add ("Glitch", "Reverse Cortes",          { { "glDiv", 2 }, { "glProb", 50 }, { "glStut", 0 }, { "glRev", 100 }, { "glGate", 0 }, { "glStop", 0 } });
    add ("Glitch", "Gate Picado",             { { "glDiv", 4 }, { "glProb", 70 }, { "glStut", 0 }, { "glRev", 0 }, { "glGate", 100 }, { "glStop", 0 } });
    add ("Glitch", "Tape Stop Aleatorio",     { { "glDiv", 1 }, { "glProb", 35 }, { "glStut", 0 }, { "glRev", 0 }, { "glGate", 0 }, { "glStop", 100 } });
    add ("Glitch", "Glitch Mixto",            { { "glDiv", 4 }, { "glProb", 50 } });
    add ("Glitch", "Glitch Triplete",         { { "glDiv", 5 }, { "glProb", 45 }, { "glStut", 70 }, { "glRev", 40 } });
    add ("Glitch", "Beat Roto",               { { "glDiv", 4 }, { "glProb", 75 }, { "glRepeat", 6 }, { "chaos", 70 }, { "dist", 25 } });
    add ("Glitch", "Glitch Digital",          { { "glDiv", 6 }, { "glProb", 60 }, { "bits", 8 }, { "downs", 6 }, { "glRepeat", 12 } });
    add ("Glitch", "Rewind",                  { { "glDiv", 1 }, { "glProb", 40 }, { "glStut", 0 }, { "glRev", 70 }, { "glStop", 50 }, { "glGate", 0 }, { "space", 20 } });
    // ---------------- GRANULAR
    add ("Granular", "Nube Suave",            join (glitchOff, { { "grOn", 1 }, { "grSize", 180 }, { "grDens", 18 }, { "grScat", 50 }, { "grMix", 60 }, { "space", 30 } }));
    add ("Granular", "Shimmer Octava",        join (glitchOff, { { "grOn", 1 }, { "grPitch", 12 }, { "grSize", 140 }, { "grDens", 20 }, { "grFb", 45 }, { "grMix", 50 }, { "space", 45 } }));
    add ("Granular", "Sub Grains",            join (glitchOff, { { "grOn", 1 }, { "grPitch", -12 }, { "grSize", 120 }, { "grDens", 16 }, { "grMix", 45 } }));
    add ("Granular", "Enjambre",              join (glitchOff, { { "grOn", 1 }, { "grSize", 25 }, { "grDens", 70 }, { "grScat", 80 }, { "grRand", 3 }, { "grMix", 60 } }));
    add ("Granular", "Granos Al Reves",       join (glitchOff, { { "grOn", 1 }, { "grSize", 220 }, { "grDens", 10 }, { "grRev", 100 }, { "grMix", 55 }, { "space", 25 } }));
    add ("Granular", "Pitch Caotico",         join (glitchOff, { { "grOn", 1 }, { "grSize", 80 }, { "grDens", 30 }, { "grRand", 12 }, { "grScat", 70 }, { "grMix", 55 }, { "chaos", 70 } }));
    add ("Granular", "Congelado",             join (glitchOff, { { "grOn", 1 }, { "grSize", 500 }, { "grDens", 25 }, { "grScat", 10 }, { "grFb", 80 }, { "grMix", 70 }, { "space", 50 } }));
    add ("Granular", "Cristales",             join (glitchOff, { { "grOn", 1 }, { "grPitch", 19 }, { "grSize", 40 }, { "grDens", 35 }, { "grRand", 5 }, { "grMix", 55 }, { "space", 55 }, { "fType", 2 }, { "fCut", 500 } }));
    add ("Granular", "Coro De Granos",        join (glitchOff, { { "grOn", 1 }, { "grSize", 160 }, { "grDens", 22 }, { "grRand", 0.4f }, { "grScat", 25 }, { "grMix", 50 }, { "width", 170 } }));
    add ("Granular", "Granular + Glitch",     { { "grOn", 1 }, { "grSize", 70 }, { "grDens", 24 }, { "grMix", 45 }, { "glDiv", 4 }, { "glProb", 40 } });
    // ---------------- RETRO / LO-FI
    add ("Retro", "Vinilo Viejo",             join (glitchOff, { { "noise", 25 }, { "crackle", 55 }, { "wobble", 20 }, { "fType", 1 }, { "fCut", 9000 } }));
    add ("Retro", "Cassette Gastado",         join (glitchOff, { { "wobble", 55 }, { "magnetic", 50 }, { "noise", 30 }, { "fType", 1 }, { "fCut", 7000 } }));
    add ("Retro", "Lo-Fi Beat",               join (glitchOff, { { "bits", 10 }, { "downs", 3 }, { "wobble", 25 }, { "crackle", 30 }, { "fType", 1 }, { "fCut", 6000 } }));
    add ("Retro", "Radio AM",                 join (glitchOff, { { "fType", 3 }, { "fCut", 1400 }, { "fRes", 35 }, { "dist", 35 }, { "noise", 35 } }));
    add ("Retro", "Sampler 8-Bit",            join (glitchOff, { { "bits", 8 }, { "downs", 4 } }));
    add ("Retro", "Videojuego",               join (glitchOff, { { "bits", 4 }, { "downs", 10 } }));
    add ("Retro", "Cinta Que Se Cae",         join (glitchOff, { { "magnetic", 85 }, { "wobble", 40 }, { "noise", 20 } }));
    add ("Retro", "Mareo",                    join (glitchOff, { { "wobble", 90 }, { "chaos", 80 } }));
    // ---------------- DISTORSION
    add ("Distorsion", "Calido",              join (glitchOff, { { "dist", 35 }, { "distType", 0 } }));
    add ("Distorsion", "Fuzz Sucio",          join (glitchOff, { { "dist", 70 }, { "distType", 1 }, { "fType", 1 }, { "fCut", 6000 } }));
    add ("Distorsion", "Wavefolder",          join (glitchOff, { { "dist", 60 }, { "distType", 2 } }));
    add ("Distorsion", "Octava Rectificada",  join (glitchOff, { { "dist", 55 }, { "distType", 3 } }));
    add ("Distorsion", "Destruccion Total",   { { "dist", 95 }, { "distType", 1 }, { "bits", 6 }, { "downs", 8 }, { "glDiv", 6 }, { "glProb", 60 }, { "chaos", 90 } });
    // ---------------- FILTRO / ESPACIO
    add ("Movimiento", "Filtro Que Respira",  join (glitchOff, { { "fType", 1 }, { "fCut", 1500 }, { "fRes", 50 }, { "fLfoRate", 0.25f }, { "fLfoAmt", 70 } }));
    add ("Movimiento", "Wah Automatico",      join (glitchOff, { { "fType", 3 }, { "fCut", 900 }, { "fRes", 70 }, { "fLfoRate", 3.0f }, { "fLfoAmt", 80 }, { "dist", 20 } }));
    add ("Espacio", "Espacio Profundo",       join (glitchOff, { { "grOn", 1 }, { "grSize", 300 }, { "grDens", 12 }, { "grFb", 50 }, { "grMix", 40 }, { "space", 70 }, { "spSize", 95 } }));
    add ("Espacio", "Nebulosa",               { { "grOn", 1 }, { "grPitch", 7 }, { "grSize", 250 }, { "grDens", 14 }, { "grFb", 40 }, { "grMix", 45 }, { "space", 60 }, { "wobble", 25 }, { "glDiv", 2 }, { "glProb", 20 }, { "glStut", 0 } });
    add ("Espacio", "Ambiente Roto",          { { "space", 55 }, { "crackle", 30 }, { "bits", 12 }, { "glDiv", 1 }, { "glProb", 30 }, { "glStut", 0 }, { "glRev", 80 } });
    add ("Caos", "Caos Controlado",           { { "glProb", 55 }, { "grOn", 1 }, { "grMix", 35 }, { "grRand", 4 }, { "wobble", 30 }, { "chaos", 60 }, { "space", 25 } });
    add ("Caos", "Caos Absoluto",             { { "glDiv", 6 }, { "glProb", 85 }, { "grOn", 1 }, { "grMix", 50 }, { "grRand", 12 }, { "dist", 50 }, { "distType", 2 }, { "bits", 7 }, { "wobble", 60 }, { "chaos", 100 } });
}

void NebulaProcessor::prepareToPlay (double sampleRate, int block)
{
    fs = sampleRate;
    gSize = (int) (fs * 4.0); rSize = (int) (fs * 4.0); wSize = (int) (fs * 0.06);
    for (int c = 0; c < 2; ++c)
    {
        gBuf[c].assign ((size_t) gSize, 0.0f);
        rBuf[c].assign ((size_t) rSize, 0.0f);
        wBuf[c].assign ((size_t) wSize, 0.0f);
        tapeLp[c].reset(); noiseHp[c].reset(); dc[c].prepare (fs);
        ic1[c] = ic2[c] = 0; holdS[c] = 0; hissLp[c] = 0;
    }
    gW = rW = wW = 0; slicePos = 0; sliceLen = 0; action = -1;
    for (auto& g : grains) g.active = false;
    nextGrain = 0; dropEnv = dropTarget = 1.0f;
    reverb.setSampleRate (fs); reverb.reset();
    dry.setSize (2, juce::jmax (16, block));
}

static inline float readBuf (const std::vector<float>& b, float pos) noexcept
{
    const int size = (int) b.size();
    while (pos < 0) pos += (float) size;
    while (pos >= (float) size) pos -= (float) size;
    const int i0 = (int) pos, i1 = (i0 + 1) % size;
    const float f = pos - (float) i0;
    return b[(size_t) i0] + (b[(size_t) i1] - b[(size_t) i0]) * f;
}

void NebulaProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals nd;
    const int n = buffer.getNumSamples();
    const int nch = juce::jmin (2, getTotalNumInputChannels(), buffer.getNumChannels());
    if (nch == 0 || n == 0) return;
    if (dry.getNumSamples() < n) dry.setSize (2, n, false, false, true);
    for (int c = 0; c < 2; ++c) dry.copyFrom (c, 0, buffer, juce::jmin (c, nch - 1), 0, n);

    // tempo del DAW (120 si no hay)
    double bpm = 120.0;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
            if (auto b = pos->getBpm()) bpm = juce::jlimit (40.0, 300.0, *b);

    const float chaos = val ("chaos") * 0.01f;
    // ---- GLITCH params
    const bool glOn = on ("glOn");
    const int newSlice = juce::jmax (64, (int) (60.0 / bpm * divBeats[idx ("glDiv")] * fs));
    const float prob = juce::jlimit (0.0f, 1.0f, val ("glProb") * 0.01f * (0.6f + 0.8f * chaos));
    const float wSt = val ("glStut"), wRe = val ("glRev"), wGa = val ("glGate"), wSp = val ("glStop");
    const float wSum = wSt + wRe + wGa + wSp;
    const int repeats = (int) val ("glRepeat");
    const float glMix = val ("glMix") * 0.01f;
    // ---- GRAIN params
    const bool grOn = on ("grOn");
    const float grLen = val ("grSize") * 0.001f * (float) fs;
    const float dens = val ("grDens");
    const float pitch = val ("grPitch"), pRand = val ("grRand") * (0.5f + chaos);
    const float scat = val ("grScat") * 0.01f * (0.5f + chaos);
    const float grRev = val ("grRev") * 0.01f, grFb = val ("grFb") * 0.01f;
    const float spread = val ("grSpread") * 0.01f, grMix = val ("grMix") * 0.01f;
    // ---- COLOR params
    const float wob = val ("wobble") * 0.01f;
    const float bits = val ("bits");
    const int downs = juce::jmax (1, (int) std::round (val ("downs")));
    const float dist = val ("dist") * 0.01f;
    const int dType = idx ("distType");
    const float mag = val ("magnetic") * 0.01f, noiseAmt = val ("noise") * 0.01f, crk = val ("crackle") * 0.01f;
    for (int c = 0; c < 2; ++c)
    {
        tapeLp[c].setLowPass (fs, 16000.0 - 9000.0 * mag, 0.6);
        noiseHp[c].setHighPass (fs, 400.0);
    }
    // ---- FILTER params
    const int fType = idx ("fType");
    const float fCut = val ("fCut"), fRes = val ("fRes") * 0.01f;
    const float lfoRate = val ("fLfoRate"), lfoAmt = val ("fLfoAmt") * 0.01f;
    const float k = 2.0f - 1.95f * fRes;   // amortiguamiento (menos = mas resonancia)
    // ---- SPACE / OUT
    const float space = val ("space") * 0.01f;
    juce::Reverb::Parameters rp;
    rp.roomSize = 0.4f + 0.59f * val ("spSize") * 0.01f; rp.damping = 0.35f; rp.width = 1.0f;
    rp.wetLevel = 1.0f; rp.dryLevel = 0.0f;
    reverb.setParameters (rp);
    const float width = val ("width") * 0.01f, mix = val ("mix") * 0.01f, outG = dbToGain (val ("output"));

    float* ch[2] = { buffer.getWritePointer (0), buffer.getWritePointer (nch > 1 ? 1 : 0) };
    float inPk = 0, colAcc = 0;
    const float twoPi = juce::MathConstants<float>::twoPi;

    for (int s = 0; s < n; ++s)
    {
        float x[2] = { dry.getSample (0, s), dry.getSample (1, s) };
        inPk = juce::jmax (inPk, std::abs (x[0]), std::abs (x[1]));

        // ================= GLITCH =================
        gBuf[0][(size_t) gW] = x[0]; gBuf[1][(size_t) gW] = x[1];
        if (glOn)
        {
            if (slicePos >= sliceLen)
            {
                // nueva porcion: decidir accion
                sliceLen = newSlice; slicePos = 0; sliceStartW = gW;
                action = -1;
                if (wSum > 0.01f && rnd.nextFloat() < prob)
                {
                    float r = rnd.nextFloat() * wSum;
                    action = r < wSt ? 0 : (r < wSt + wRe ? 1 : (r < wSt + wRe + wGa ? 2 : 3));
                    const int rep = juce::jlimit (2, 16, repeats + (chaos > 0.5f ? rnd.nextInt (3) - 1 : 0));
                    stutterLen = juce::jmax (32, sliceLen / rep);
                    stopSpeed = 1.0f; stopPos = 0.0f;
                    glitchEvent = action; glitchFlash = 1.0f;
                }
            }
            if (action >= 0)
            {
                float y[2] = { x[0], x[1] };
                switch (action)
                {
                    case 0: // STUTTER: repite el comienzo de la porcion (la porcion anterior ya grabada)
                    {
                        const int off = slicePos % stutterLen;
                        const float env = juce::jmin (1.0f, juce::jmin ((float) off, (float) (stutterLen - off)) / 48.0f);
                        const float pos = (float) (sliceStartW - sliceLen + off);
                        for (int c = 0; c < 2; ++c) y[c] = readBuf (gBuf[c], pos) * env;
                        break;
                    }
                    case 1: // REVERSE: la porcion anterior al reves
                    {
                        const float pos = (float) (sliceStartW - slicePos - 1);
                        const float env = juce::jmin (1.0f, juce::jmin ((float) slicePos, (float) (sliceLen - slicePos)) / 64.0f);
                        for (int c = 0; c < 2; ++c) y[c] = readBuf (gBuf[c], pos) * env;
                        break;
                    }
                    case 2: // GATE: corta en sub-pasos
                    {
                        const int sub = juce::jmax (16, sliceLen / 4);
                        const bool open = ((slicePos / sub) % 2) == 0;
                        for (int c = 0; c < 2; ++c) y[c] = open ? x[c] : 0.0f;
                        break;
                    }
                    default: // TAPE STOP: la velocidad cae a cero
                    {
                        stopSpeed = juce::jmax (0.0f, 1.0f - (float) slicePos / (float) sliceLen);
                        stopPos += stopSpeed;
                        const float pos = (float) (sliceStartW - sliceLen) + stopPos;
                        for (int c = 0; c < 2; ++c) y[c] = readBuf (gBuf[c], pos) * juce::jmin (1.0f, stopSpeed * 4.0f);
                        break;
                    }
                }
                for (int c = 0; c < 2; ++c) x[c] += (y[c] - x[c]) * glMix;
            }
            ++slicePos;
        }
        if (++gW >= gSize) gW = 0;

        // ================= GRAIN =================
        if (grOn)
        {
            float gl = 0, gr = 0;
            // disparar granos
            nextGrain -= 1.0f;
            if (nextGrain <= 0)
            {
                nextGrain = (float) fs / dens * (1.0f + (rnd.nextFloat() - 0.5f) * chaos);
                for (auto& g : grains)
                    if (! g.active)
                    {
                        const float semis = pitch + (rnd.nextFloat() * 2 - 1) * pRand;
                        const float ratio = std::pow (2.0f, semis / 12.0f);
                        const bool rev = rnd.nextFloat() < grRev;
                        g.inc = rev ? -ratio : ratio;
                        g.len = grLen;
                        const float need = grLen * juce::jmax (1.0f, ratio) + 64.0f;
                        const float back = need + scat * (float) fs * 1.5f * rnd.nextFloat();
                        g.pos = (float) rW - back + (rev ? grLen * ratio : 0.0f);
                        g.age = 0;
                        const float p = (rnd.nextFloat() * 2 - 1) * spread;
                        g.panL = std::sqrt (0.5f * (1.0f - p)); g.panR = std::sqrt (0.5f * (1.0f + p));
                        g.active = true;
                        break;
                    }
            }
            int active = 0;
            for (auto& g : grains)
            {
                if (! g.active) continue;
                const float t = g.age / g.len;
                const float w = 0.5f - 0.5f * std::cos (twoPi * t);   // ventana Hann
                const float v = 0.5f * (readBuf (rBuf[0], g.pos) + readBuf (rBuf[1], g.pos)) * w;
                gl += v * g.panL * 1.41f; gr += v * g.panR * 1.41f;
                g.pos += g.inc; g.age += 1.0f; ++active;
                if (g.age >= g.len) g.active = false;
            }
            const float norm = 1.0f / std::sqrt (juce::jmax (1.0f, dens * grLen / (float) fs));
            gl *= norm; gr *= norm;
            // grabar (con feedback de los granos)
            rBuf[0][(size_t) rW] = x[0] + std::tanh (gl * grFb);
            rBuf[1][(size_t) rW] = x[1] + std::tanh (gr * grFb);
            x[0] += (gl - x[0]) * grMix * 0.85f + gl * grMix * 0.15f;
            x[1] += (gr - x[1]) * grMix * 0.85f + gr * grMix * 0.15f;
        }
        else { rBuf[0][(size_t) rW] = x[0]; rBuf[1][(size_t) rW] = x[1]; }
        if (++rW >= rSize) rW = 0;

        // ================= COLOR =================
        // WOBBLE: wow lento + flutter rapido con algo de azar
        if (wob > 0.001f)
        {
            wBuf[0][(size_t) wW] = x[0]; wBuf[1][(size_t) wW] = x[1];
            wowPh += twoPi * 0.6f / (float) fs; if (wowPh > twoPi) wowPh -= twoPi;
            flutPh += twoPi * 7.0f / (float) fs; if (flutPh > twoPi) flutPh -= twoPi;
            flutNoise += 0.0005f * ((rnd.nextFloat() * 2 - 1) - flutNoise * 0.2f) * (1.0f + chaos * 3.0f);
            const float d = (float) fs * (0.006f + wob * (0.004f * std::sin (wowPh) + 0.0007f * std::sin (flutPh) + 0.004f * flutNoise));
            for (int c = 0; c < 2; ++c) x[c] = readBuf (wBuf[c], (float) wW - juce::jlimit (2.0f, (float) wSize - 2.0f, d));
            if (++wW >= wSize) wW = 0;
        }
        // DIGITAL: sample & hold + bits
        if (downs > 1)
        {
            if (holdC <= 0) { holdS[0] = x[0]; holdS[1] = x[1]; holdC = downs; }
            --holdC;
            x[0] = holdS[0]; x[1] = holdS[1];
        }
        if (bits < 15.9f)
        {
            const float q = std::pow (2.0f, bits - 1.0f);
            for (auto& v : x) v = std::round (v * q) / q;
        }
        // DISTORSION
        if (dist > 0.001f)
        {
            const float g = 1.0f + dist * 20.0f;
            for (int c = 0; c < 2; ++c)
            {
                const float v = x[c] * g;
                float y;
                switch (dType)
                {
                    case 1:  y = juce::jlimit (-1.0f, 1.0f, v * 1.5f) * 0.7f + std::tanh (v) * 0.3f; break;    // FUZZ
                    case 2:  y = std::sin (v * 0.9f); break;                                                    // FOLD
                    case 3:  y = std::abs (std::tanh (v)) * 1.4f - 0.5f; break;                                 // RECT (octava arriba)
                    default: y = std::tanh (v + 0.2f * v * v / (1.0f + v * v)); break;                          // WARM
                }
                y = dc[c].process (y);
                x[c] += (y / (1.0f + dist * 2.0f) * 1.6f - x[c]) * juce::jmin (1.0f, dist * 1.5f);
            }
        }
        // MAGNETICO: saturacion de cinta, agudos que se pierden y caidas de nivel
        if (mag > 0.001f)
        {
            if (rnd.nextFloat() < 0.00002f * (1.0f + chaos * 4.0f) * mag) dropTarget = 1.0f - mag * (0.4f + 0.5f * rnd.nextFloat());
            if (dropEnv < 1.0f && rnd.nextFloat() < 0.0005f) dropTarget = 1.0f;
            dropEnv += (dropTarget - dropEnv) * 0.002f;
            for (int c = 0; c < 2; ++c)
            {
                float v = std::tanh (x[c] * (1.0f + mag * 2.0f)) / (1.0f + mag);
                x[c] = tapeLp[c].process (v) * dropEnv;
            }
        }
        // RUIDO: hiss + crackle de vinilo
        if (noiseAmt > 0.001f || crk > 0.001f)
        {
            if (crk > 0.001f && rnd.nextFloat() < 0.0004f * crk * (1.0f + chaos)) crackle = (rnd.nextFloat() * 2 - 1) * 0.6f * crk;
            for (int c = 0; c < 2; ++c)
            {
                const float wn = rnd.nextFloat() * 2 - 1;
                hissLp[c] += 0.25f * (wn - hissLp[c]);
                x[c] += noiseHp[c].process (hissLp[c]) * noiseAmt * 0.05f + crackle;
            }
            crackle *= 0.85f;
        }

        // ================= FILTER (SVF) =================
        if (fType > 0)
        {
            lfoPh += twoPi * lfoRate / (float) fs; if (lfoPh > twoPi) lfoPh -= twoPi;
            const float cut = juce::jlimit (30.0f, (float) fs * 0.45f, fCut * std::pow (2.0f, std::sin (lfoPh) * lfoAmt * 3.0f));
            const float g = std::tan (juce::MathConstants<float>::pi * cut / (float) fs);
            const float a1 = 1.0f / (1.0f + g * (g + k)), a2 = g * a1, a3 = g * a2;
            for (int c = 0; c < 2; ++c)
            {
                const float v3 = x[c] - ic2[c];
                const float v1 = a1 * ic1[c] + a2 * v3;
                const float v2 = ic2[c] + a2 * ic1[c] + a3 * v3;
                ic1[c] = 2.0f * v1 - ic1[c]; ic2[c] = 2.0f * v2 - ic2[c];
                x[c] = fType == 1 ? v2 : (fType == 2 ? x[c] - k * v1 - v2 : v1 * k);
            }
        }

        ch[0][s] = x[0]; if (nch > 1) ch[1][s] = x[1];
        colAcc = juce::jmax (colAcc, std::abs (x[0]));
    }

    // ================= SPACE =================
    juce::AudioBuffer<float> wetBuf (2, n);
    for (int c = 0; c < 2; ++c) wetBuf.copyFrom (c, 0, buffer, juce::jmin (c, nch - 1), 0, n);
    if (space > 0.001f)
    {
        juce::AudioBuffer<float> rv; rv.makeCopyOf (wetBuf);
        reverb.processStereo (rv.getWritePointer (0), rv.getWritePointer (1), n);
        for (int c = 0; c < 2; ++c) { wetBuf.applyGain (c, 0, n, 1.0f - space * 0.4f); wetBuf.addFrom (c, 0, rv, c, 0, n, space * 0.6f); }
    }

    // ================= SALIDA =================
    float outPk = 0;
    for (int s = 0; s < n; ++s)
    {
        float l = wetBuf.getSample (0, s), r = wetBuf.getSample (1, s);
        const float m = 0.5f * (l + r), sd = 0.5f * (l - r) * width;
        l = m + sd; r = m - sd;
        for (int c = 0; c < nch; ++c)
        {
            float y = (dry.getSample (c, s) + ((c == 0 ? l : r) - dry.getSample (c, s)) * mix) * outG;
            const float a = std::abs (y);
            if (a > 0.9f) y = (y < 0 ? -1.0f : 1.0f) * (0.9f + 0.1f * std::tanh ((a - 0.9f) / 0.1f));   // limitador suave
            ch[c][s] = y;
            outPk = juce::jmax (outPk, std::abs (y));
        }
    }
    if (nch == 1 && buffer.getNumChannels() > 1) buffer.copyFrom (1, 0, buffer, 0, 0, n);

    // ---- datos para la pantalla
    for (int i = 0; i < maxGrains; ++i)
    {
        const auto& g = grains[i];
        float back = (float) rW - g.pos; while (back < 0) back += (float) rSize;
        grainView[(size_t) i] = { g.active ? juce::jlimit (0.0f, 1.0f, back / (float) (fs * 1.6)) : -1.0f,
                                  std::log2 (std::abs (g.inc) + 1e-6f) * 12.0f, (g.panR - g.panL), g.active ? g.age / g.len : 0.0f };
    }
    colorEnergy = wob + (16.0f - bits) / 14.0f + (downs - 1) / 39.0f + dist + mag + noiseAmt + crk;
    mIn.pushMax (gainToDb (inPk));
    mOut.pushMax (gainToDb (outPk));
}

juce::AudioProcessorEditor* NebulaProcessor::createEditor()
{
    zfc::setTheme (zfc::spaceTheme);
    return new NebulaEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new NebulaProcessor(); }
