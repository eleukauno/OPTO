#include "Processor.h"
#include "Editor.h"

using namespace zf;

static std::unique_ptr<APF> pFreqOff (const juce::String& pid, const juce::String& name, float lo, float hi,
                                      float centre, float def, bool offAtLow)
{
    return std::make_unique<APF> (juce::ParameterID { pid, 1 }, name, rangeSkew (lo, hi, centre), def,
        juce::AudioParameterFloatAttributes().withLabel ("Hz").withStringFromValueFunction ([lo, hi, offAtLow] (float v, int)
        {
            if ((offAtLow && v <= lo + 0.5f) || (! offAtLow && v >= hi - 1.0f)) return juce::String ("OFF");
            return v >= 1000.0f ? juce::String (v / 1000.0f, v >= 10000.0f ? 1 : 2) + " kHz" : juce::String (juce::roundToInt (v)) + " Hz";
        }));
}

Layout CleanVocalEqProcessor::layout()
{
    Layout l;
    l.add (pFloat ("inTrim",  "Input",     { -20.0f, 20.0f, 0.1f }, 0.0f, "dB"));
    l.add (pBool  ("phase",   "Phase",     false));
    // filtros
    l.add (pFreqOff ("hpf",   "HPF",       16.0f, 350.0f, 80.0f, 16.0f, true));
    l.add (pFreqOff ("lpf",   "LPF",       3000.0f, 22000.0f, 10000.0f, 22000.0f, false));
    // EQ
    l.add (pFloat ("lfGain",  "LF Gain",   { -15.0f, 15.0f, 0.1f }, 0.0f, "dB"));
    l.add (pFloat ("lfFreq",  "LF Freq",   rangeSkew (30.0f, 450.0f, 100.0f), 100.0f, "Hz", 0));
    l.add (pBool  ("lfBell",  "LF Bell",   false));
    l.add (pFloat ("lmfGain", "LMF Gain",  { -15.0f, 15.0f, 0.1f }, 0.0f, "dB"));
    l.add (pFloat ("lmfFreq", "LMF Freq",  rangeSkew (200.0f, 2500.0f, 700.0f), 600.0f, "Hz", 0));
    l.add (pFloat ("lmfQ",    "LMF Q",     rangeSkew (0.5f, 2.5f, 1.2f), 1.0f, "", 2));
    l.add (pFloat ("hmfGain", "HMF Gain",  { -15.0f, 15.0f, 0.1f }, 0.0f, "dB"));
    l.add (pFloat ("hmfFreq", "HMF Freq",  rangeSkew (600.0f, 7000.0f, 2000.0f), 2500.0f, "Hz", 0));
    l.add (pFloat ("hmfQ",    "HMF Q",     rangeSkew (0.5f, 2.5f, 1.2f), 1.0f, "", 2));
    l.add (pFloat ("hfGain",  "HF Gain",   { -15.0f, 15.0f, 0.1f }, 0.0f, "dB"));
    l.add (pFloat ("hfFreq",  "HF Freq",   rangeSkew (1500.0f, 16000.0f, 6000.0f), 8000.0f, "Hz", 0));
    l.add (pBool  ("hfBell",  "HF Bell",   false));
    l.add (pChoice ("eqType", "Curve",     { "E  BROWN", "G  BLACK" }, 0));
    l.add (pBool  ("eqOn",    "EQ In",     true));
    // compresor
    l.add (pRatio ("cRatio",  "Ratio",     1.0f, 20.0f, 4.0f, 19.9f));
    l.add (pFloat ("cThr",    "Threshold", { -40.0f, 10.0f, 0.1f }, 0.0f, "dB"));
    l.add (pFloat ("cRel",    "Release",   rangeSkew (100.0f, 4000.0f, 600.0f), 300.0f, "ms", 0));
    l.add (pBool  ("cFast",   "Fast Atk",  false));
    l.add (pBool  ("cOn",     "Comp In",   false));
    // gate / expansor
    l.add (pFloat ("gRange",  "Range",     { 0.0f, 40.0f, 0.1f }, 20.0f, "dB"));
    l.add (pFloat ("gThr",    "Gate Thr",  { -80.0f, 0.0f, 0.1f }, -50.0f, "dB"));
    l.add (pFloat ("gRel",    "Gate Rel",  rangeSkew (100.0f, 4000.0f, 600.0f), 250.0f, "ms", 0));
    l.add (pChoice ("gMode",  "Gate Mode", { "EXP", "GATE" }, 0));
    l.add (pBool  ("gFast",   "Gate Fast", false));
    l.add (pBool  ("gOn",     "Gate In",   false));
    // ruteo / salida
    l.add (pChoice ("route",  "Routing",   { "EQ > DYN", "DYN > EQ", "SPLIT" }, 0));
    l.add (pFloat ("drive",   "Analog",    { 0.0f, 100.0f, 1.0f }, 0.0f, "%", 0));
    l.add (pFloat ("output",  "Output",    { -20.0f, 20.0f, 0.1f }, 0.0f, "dB"));
    return l;
}

CleanVocalEqProcessor::CleanVocalEqProcessor()
    : ProcessorBase (BusesProperties()
                        .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true),
                     layout(), "CleanVocalEq")
{
    factory = {
        { "Voces", "Lead Limpia",       { { "hpf", 90 }, { "lmfGain", -2.5f }, { "lmfFreq", 350 }, { "lmfQ", 1.2f }, { "hmfGain", 2 }, { "hmfFreq", 3200 }, { "hfGain", 3 }, { "hfFreq", 10000 }, { "cOn", 1 }, { "cRatio", 3 }, { "cThr", -14 }, { "output", 1 } } },
        { "Voces", "Lead Brillante",    { { "hpf", 100 }, { "lmfGain", -3 }, { "lmfFreq", 300 }, { "hmfGain", 3 }, { "hmfFreq", 4500 }, { "hfGain", 5 }, { "hfFreq", 12000 }, { "eqType", 1 }, { "cOn", 1 }, { "cRatio", 4 }, { "cThr", -16 }, { "output", 3 } } },
        { "Voces", "Rap Cuerpo",        { { "hpf", 80 }, { "lfGain", 2 }, { "lfFreq", 150 }, { "lfBell", 1 }, { "lmfGain", -3 }, { "lmfFreq", 450 }, { "hmfGain", 2.5f }, { "hmfFreq", 2500 }, { "cOn", 1 }, { "cRatio", 6 }, { "cThr", -18 }, { "cFast", 1 }, { "drive", 20 }, { "output", 7 } } },
        { "Voces", "Sacar Nasal",       { { "hpf", 90 }, { "lmfGain", -5 }, { "lmfFreq", 1000 }, { "lmfQ", 2 }, { "hfGain", 2 } } },
        { "Voces", "Sacar Barro",       { { "hpf", 110 }, { "lmfGain", -4.5f }, { "lmfFreq", 280 }, { "lmfQ", 1.4f } } },
        { "Voces", "Radio / Telefono",  { { "hpf", 350 }, { "lpf", 3500 }, { "hmfGain", 6 }, { "hmfFreq", 1800 }, { "eqType", 1 }, { "drive", 60 }, { "cOn", 1 }, { "cRatio", 10 }, { "cThr", -20 }, { "output", 8 } } },
        { "Voces", "Coros Al Fondo",    { { "hpf", 180 }, { "lmfGain", -3 }, { "lmfFreq", 400 }, { "hfGain", 3 }, { "hfFreq", 9000 }, { "lpf", 14000 } } },
        { "Voces", "Voz Ruidosa",       { { "hpf", 100 }, { "gOn", 1 }, { "gThr", -45 }, { "gRange", 25 }, { "cOn", 1 }, { "cThr", -12 }, { "output", 2 } } },
        { "Drums", "Kick Golpe",        { { "lfGain", 5 }, { "lfFreq", 60 }, { "lfBell", 1 }, { "lmfGain", -6 }, { "lmfFreq", 380 }, { "lmfQ", 1.8f }, { "hmfGain", 4 }, { "hmfFreq", 3500 }, { "eqType", 1 }, { "gOn", 1 }, { "gMode", 1 }, { "gThr", -30 }, { "gFast", 1 } } },
        { "Drums", "Snare Crack",       { { "hpf", 80 }, { "lfGain", 3 }, { "lfFreq", 200 }, { "lfBell", 1 }, { "hmfGain", 4 }, { "hmfFreq", 5000 }, { "cOn", 1 }, { "cRatio", 4 }, { "cThr", -14 }, { "cFast", 1 }, { "drive", 25 }, { "output", 5 } } },
        { "Drums", "Hats Suaves",       { { "hpf", 300 }, { "hmfGain", -2 }, { "hmfFreq", 3500 }, { "hfGain", 2 }, { "hfFreq", 12000 } } },
        { "Instrumentos", "808 / Bajo", { { "lfGain", 3 }, { "lfFreq", 50 }, { "lmfGain", -3 }, { "lmfFreq", 250 }, { "lpf", 8000 }, { "drive", 30 }, { "output", 3 } } },
        { "Instrumentos", "Guitarra",   { { "hpf", 100 }, { "lmfGain", -2 }, { "lmfFreq", 300 }, { "hmfGain", 2 }, { "hmfFreq", 3000 } } },
        { "Bus", "Bus de Voces",        { { "hpf", 70 }, { "hfGain", 2 }, { "hfFreq", 12000 }, { "cOn", 1 }, { "cRatio", 2 }, { "cThr", -10 }, { "cRel", 600 }, { "drive", 15 } } },
    };
}

void CleanVocalEqProcessor::configure (const ProcessorBase& p, double fs, Biquad* f, Biquad* hp2, Biquad* lp2)
{
    const bool g = p.idx ("eqType") == 1;
    // Curva G: el Q se angosta cuando sube la ganancia; las curvas shelving tienen un pequeno rebote
    auto qOf = [g] (float q, float gain) { return g ? q * (0.55f + std::abs (gain) / 15.0f * 1.25f) : q; };
    const double shelfQ = g ? 1.05 : 0.707;

    const float hpfF = p.val ("hpf"), lpfF = p.val ("lpf");
    if (hpfF > 16.5f) { f[0].setHighPass (fs, hpfF, 0.54); hp2->setHighPass (fs, hpfF, 1.31); }  // 18 dB/oct aprox (Butterworth de 4 polos)
    else { f[0].setPassthrough(); hp2->setPassthrough(); }
    if (lpfF < 21000.0f) { f[5].setLowPass (fs, lpfF, 0.707); lp2->setPassthrough(); }           // 12 dB/oct
    else { f[5].setPassthrough(); lp2->setPassthrough(); }

    if (! p.on ("eqOn")) { for (int i = 1; i <= 4; ++i) f[i].setPassthrough(); return; }

    const float lfG = p.val ("lfGain"), hfG = p.val ("hfGain");
    if (std::abs (lfG) < 0.05f) f[1].setPassthrough();
    else if (p.on ("lfBell")) f[1].setPeak (fs, p.val ("lfFreq"), lfG, qOf (0.9f, lfG));
    else f[1].setLowShelf (fs, p.val ("lfFreq"), lfG, shelfQ);

    const float lmG = p.val ("lmfGain"), hmG = p.val ("hmfGain");
    if (std::abs (lmG) < 0.05f) f[2].setPassthrough(); else f[2].setPeak (fs, p.val ("lmfFreq"), lmG, qOf (p.val ("lmfQ"), lmG));
    if (std::abs (hmG) < 0.05f) f[3].setPassthrough(); else f[3].setPeak (fs, p.val ("hmfFreq"), hmG, qOf (p.val ("hmfQ"), hmG));

    if (std::abs (hfG) < 0.05f) f[4].setPassthrough();
    else if (p.on ("hfBell")) f[4].setPeak (fs, p.val ("hfFreq"), hfG, qOf (0.9f, hfG));
    else f[4].setHighShelf (fs, p.val ("hfFreq"), hfG, shelfQ);
}

void CleanVocalEqProcessor::prepareToPlay (double sampleRate, int)
{
    fs = sampleRate;
    for (int c = 0; c < 2; ++c)
    {
        for (auto& b : eq[c]) b.reset();
        hpf2[c].reset(); lpf2[c].reset(); dc[c].prepare (fs);
    }
    compEnv = compGr = gateEnv = gateGr = 0; gateOpen = false;
    inS.prepare (fs, 20, val ("inTrim"));
    outS.prepare (fs, 20, val ("output"));
}

void CleanVocalEqProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals nd;
    const int n = buffer.getNumSamples();
    const int nch = juce::jmin (2, getTotalNumInputChannels(), buffer.getNumChannels());
    if (nch == 0) return;

    configure (*this, fs, eq[0], &hpf2[0], &lpf2[0]);
    for (int i = 0; i < 6; ++i) eq[1][i].copyCoefs (eq[0][i]);
    hpf2[1].copyCoefs (hpf2[0]); lpf2[1].copyCoefs (lpf2[0]);

    const int route = idx ("route");
    const bool phase = on ("phase");
    const bool cOn = on ("cOn"), gOn = on ("gOn");
    const float ratio = val ("cRatio") >= 19.9f ? 100.0f : val ("cRatio");
    const float thr = val ("cThr");
    const float cRel = coefMs (val ("cRel"), fs);
    const bool fast = on ("cFast");
    const float cAtkFast = coefMs (0.3, fs), cAtkAutoF = coefMs (3.0, fs), cAtkAutoS = coefMs (30.0, fs);
    const float cPeakR = coefMs (40.0, fs);
    const float gThr = val ("gThr"), gRange = val ("gRange");
    const bool gGate = idx ("gMode") == 1;
    const float gAtk = coefMs (on ("gFast") ? 0.1 : 1.5, fs), gRel = coefMs (val ("gRel"), fs);
    const float gEnvR = coefMs (20.0, fs);
    const float drive = val ("drive") * 0.01f;

    float inPk = 0, outPk = 0, maxC = 0, maxG = 0;
    float* ch[2] = { buffer.getWritePointer (0), buffer.getWritePointer (nch > 1 ? 1 : 0) };

    auto filters = [&] (int c, float x)
    {
        return lpf2[c].process (eq[c][5].process (hpf2[c].process (eq[c][0].process (x))));
    };
    auto bands = [&] (int c, float x)
    {
        return eq[c][4].process (eq[c][3].process (eq[c][2].process (eq[c][1].process (x))));
    };

    for (int s = 0; s < n; ++s)
    {
        const float ig = dbToGain (inS.next (val ("inTrim"))) * (phase ? -1.0f : 1.0f);
        float x[2];
        for (int c = 0; c < nch; ++c) { x[c] = ch[c][s] * ig; inPk = juce::jmax (inPk, std::abs (ch[c][s])); }
        if (nch == 1) x[1] = x[0];

        // orden segun el ruteo
        auto preDyn = [&] (int c, float v)
        {
            if (route == 0) return bands (c, filters (c, v));   // EQ > DYN
            if (route == 2) return filters (c, v);               // SPLIT: filtros antes de la dinamica
            return v;                                            // DYN > EQ
        };
        auto postDyn = [&] (int c, float v)
        {
            if (route == 1) return bands (c, filters (c, v));
            if (route == 2) return bands (c, v);
            return v;
        };

        for (int c = 0; c < nch; ++c) x[c] = preDyn (c, x[c]);

        // dinamica (detector enlazado en estereo)
        const float a = nch > 1 ? juce::jmax (std::abs (x[0]), std::abs (x[1])) : std::abs (x[0]);
        float gainDb = 0;
        if (gOn)
        {
            gateEnv = a > gateEnv ? a : a + gEnvR * (gateEnv - a);
            const float eDb = gainToDb (gateEnv);
            // histeresis de 4 dB para que no tartamudee
            if (gateOpen && eDb < gThr - 4.0f) gateOpen = false;
            if (! gateOpen && eDb > gThr) gateOpen = true;
            float want = 0;
            if (! gateOpen) want = gGate ? -gRange : juce::jmax (-gRange, (eDb - gThr) * 1.0f);
            gateGr = want + (want > gateGr ? gAtk : gRel) * (gateGr - want);
            gainDb += gateGr;
            maxG = juce::jmin (maxG, gateGr);
        }
        if (cOn)
        {
            compEnv = a > compEnv ? a : a + cPeakR * (compEnv - a);
            const float want = gainComputer (gainToDb (compEnv), thr, ratio, 2.0f);
            float ca;
            if (fast) ca = cAtkFast;
            else      ca = std::abs (want - compGr) > 6.0f ? cAtkAutoF : cAtkAutoS;   // ataque dependiente del programa
            compGr = want + (want < compGr ? ca : cRel) * (compGr - want);
            gainDb += compGr;
            maxC = juce::jmin (maxC, compGr);
        }
        const float dg = dbToGain (gainDb);
        const float og = dbToGain (outS.next (val ("output")));

        for (int c = 0; c < nch; ++c)
        {
            float y = postDyn (c, x[c] * dg);
            if (drive > 0.001f)
            {
                // color de consola: suave, mayormente impares con un poquito de pares
                const float k = 1.0f + drive * 3.0f;
                const float sat = std::tanh (k * y + 0.06f * drive) / k - std::tanh (0.06f * drive) / k;
                y = dc[c].process (y + (sat - y) * juce::jmin (1.0f, drive * 1.2f));
            }
            y *= og;
            ch[c][s] = y;
            outPk = juce::jmax (outPk, std::abs (y));
        }
    }

    if (nch == 1 && buffer.getNumChannels() > 1) buffer.copyFrom (1, 0, buffer, 0, 0, n);
    grComp = -maxC; grGate = -maxG;
    mIn.pushMax (gainToDb (inPk));
    mOut.pushMax (gainToDb (outPk));
}

juce::AudioProcessorEditor* CleanVocalEqProcessor::createEditor() { return new CleanVocalEqEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new CleanVocalEqProcessor(); }
