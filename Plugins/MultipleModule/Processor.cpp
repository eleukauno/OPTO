#include "Processor.h"
#include "Editor.h"

using namespace zf;

const juce::StringArray MultipleModuleProcessor::moduleNames { "GATE", "COMP", "EQ", "SAT" };

Layout MultipleModuleProcessor::layout()
{
    Layout l;
    // PRE
    l.add (pFloat ("preGain",  "Pre Gain",   { -12.0f, 24.0f, 0.1f }, 0.0f, "dB"));
    l.add (pFloat ("preHpf",   "Pre HPF",    rangeSkew (16.0f, 400.0f, 80.0f), 16.0f, "Hz", 0));
    l.add (pFloat ("preIron",  "Iron",       { 0.0f, 100.0f, 1.0f }, 35.0f, "%", 0));
    l.add (pBool  ("prePhase", "Phase",      false));
    // GATE
    l.add (pFloat ("gThr",     "Gate Thr",   { -80.0f, 0.0f, 0.1f }, -50.0f, "dB"));
    l.add (pFloat ("gRange",   "Gate Range", { 0.0f, 60.0f, 0.1f }, 30.0f, "dB"));
    l.add (pFloat ("gRel",     "Gate Rel",   rangeSkew (20.0f, 2000.0f, 200.0f), 150.0f, "ms", 0));
    l.add (pBool  ("gOn",      "Gate On",    false));
    // COMP
    l.add (pFloat ("cThr",     "Comp Thr",   { -40.0f, 0.0f, 0.1f }, -18.0f, "dB"));
    l.add (pRatio ("cRatio",   "Ratio",      1.0f, 20.0f, 4.0f, 19.9f));
    l.add (pFloat ("cAtk",     "Attack",     rangeSkew (0.1f, 100.0f, 10.0f), 10.0f, "ms", 1));
    l.add (pFloat ("cRel",     "Release",    rangeSkew (20.0f, 2000.0f, 200.0f), 150.0f, "ms", 0));
    l.add (pFloat ("cMakeup",  "Makeup",     { 0.0f, 24.0f, 0.1f }, 4.0f, "dB"));
    l.add (pFloat ("cMix",     "Comp Mix",   { 0.0f, 100.0f, 1.0f }, 100.0f, "%", 0));
    l.add (pChoice ("cStyle",  "Comp Style", { "VCA", "OPTO", "FET" }, 0));
    l.add (pBool  ("cOn",      "Comp On",    true));
    // EQ
    l.add (pFloat ("eLowG",    "Low",        { -15.0f, 15.0f, 0.1f }, 0.0f, "dB"));
    l.add (pFloat ("eLowF",    "Low Freq",   rangeSkew (30.0f, 400.0f, 100.0f), 90.0f, "Hz", 0));
    l.add (pFloat ("eLmG",     "Low Mid",    { -15.0f, 15.0f, 0.1f }, 0.0f, "dB"));
    l.add (pFloat ("eLmF",     "LM Freq",    rangeSkew (150.0f, 2000.0f, 500.0f), 400.0f, "Hz", 0));
    l.add (pFloat ("eHmG",     "High Mid",   { -15.0f, 15.0f, 0.1f }, 0.0f, "dB"));
    l.add (pFloat ("eHmF",     "HM Freq",    rangeSkew (1000.0f, 8000.0f, 3000.0f), 3000.0f, "Hz", 0));
    l.add (pFloat ("eHighG",   "High",       { -15.0f, 15.0f, 0.1f }, 0.0f, "dB"));
    l.add (pFloat ("eHighF",   "High Freq",  rangeSkew (3000.0f, 16000.0f, 8000.0f), 10000.0f, "Hz", 0));
    l.add (pBool  ("eOn",      "EQ On",      true));
    // SAT
    l.add (pFloat ("sDrive",   "Sat Drive",  { 0.0f, 24.0f, 0.1f }, 8.0f, "dB"));
    l.add (pFloat ("sMix",     "Sat Mix",    { 0.0f, 100.0f, 1.0f }, 100.0f, "%", 0));
    l.add (pChoice ("sType",   "Sat Type",   { "TAPE", "TUBE", "DIODE", "TRANS" }, 0));
    l.add (pBool  ("sOn",      "Sat On",     true));
    // OUT
    l.add (pFloat ("width",    "Width",      { 0.0f, 200.0f, 1.0f }, 100.0f, "%", 0));
    l.add (pFloat ("output",   "Output",     { -18.0f, 18.0f, 0.1f }, 0.0f, "dB"));
    l.add (pChoice ("os",      "Oversample", { "OFF", "2X", "4X" }, 1));
    // orden de los 4 modulos del medio
    l.add (pChoice ("slot1",   "Slot 1",     moduleNames, 0));
    l.add (pChoice ("slot2",   "Slot 2",     moduleNames, 1));
    l.add (pChoice ("slot3",   "Slot 3",     moduleNames, 2));
    l.add (pChoice ("slot4",   "Slot 4",     moduleNames, 3));
    return l;
}

MultipleModuleProcessor::MultipleModuleProcessor()
    : ProcessorBase (BusesProperties()
                        .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true),
                     layout(), "MultipleModule")
{
    // orden: 0 GATE, 1 COMP, 2 EQ, 3 SAT
    factory = {
        { "Voces", "Lead Caliente",     { { "preHpf", 90 }, { "preIron", 45 }, { "cThr", -20 }, { "cRatio", 4 }, { "cAtk", 8 }, { "cMakeup", 6 }, { "eLmG", -3 }, { "eLmF", 350 }, { "eHmG", 3 }, { "eHmF", 3200 }, { "eHighG", 4 }, { "sDrive", 10 } } },
        { "Voces", "Rap Pegado",        { { "preHpf", 100 }, { "preIron", 60 }, { "preGain", 3 }, { "cThr", -24 }, { "cRatio", 6 }, { "cAtk", 3 }, { "cRel", 80 }, { "cStyle", 2 }, { "cMakeup", 8 }, { "eHmG", 4 }, { "eHmF", 2500 }, { "sDrive", 14 }, { "sType", 1 } } },
        { "Voces", "R&B Opto Suave",    { { "preHpf", 80 }, { "cThr", -18 }, { "cRatio", 3 }, { "cStyle", 1 }, { "cMakeup", 4 }, { "eLowG", 2 }, { "eLowF", 150 }, { "eHighG", 3 }, { "sDrive", 6 }, { "sType", 1 } } },
        { "Voces", "Sat Antes Del Comp",{ { "preHpf", 90 }, { "slot1", 0 }, { "slot2", 3 }, { "slot3", 1 }, { "slot4", 2 }, { "sDrive", 16 }, { "cThr", -22 }, { "cRatio", 5 }, { "cMakeup", 5 } } },
        { "Voces", "Voz Destruida",     { { "preHpf", 200 }, { "preGain", 10 }, { "preIron", 90 }, { "cThr", -30 }, { "cRatio", 20 }, { "cStyle", 2 }, { "cMakeup", 12 }, { "sDrive", 22 }, { "sType", 2 }, { "eHmG", 6 }, { "eHmF", 1800 }, { "eLowG", -8 } } },
        { "Voces", "Podcast",           { { "preHpf", 80 }, { "gOn", 1 }, { "gThr", -50 }, { "cThr", -20 }, { "cRatio", 4 }, { "cMakeup", 6 }, { "eLmG", -2 }, { "eHmG", 2 }, { "sDrive", 4 } } },
        { "Drums", "Kick Golpe",        { { "gOn", 1 }, { "gThr", -35 }, { "gRange", 40 }, { "gRel", 80 }, { "cThr", -16 }, { "cRatio", 4 }, { "cAtk", 25 }, { "cMakeup", 4 }, { "eLowG", 5 }, { "eLowF", 60 }, { "eLmG", -6 }, { "eLmF", 350 }, { "eHmG", 4 }, { "eHmF", 3500 }, { "sDrive", 10 } } },
        { "Drums", "Snare Gordo",       { { "gOn", 1 }, { "gThr", -30 }, { "cThr", -20 }, { "cRatio", 5 }, { "cStyle", 2 }, { "cAtk", 5 }, { "cMakeup", 6 }, { "eLowG", 3 }, { "eLowF", 200 }, { "eHmG", 4 }, { "eHmF", 5000 }, { "sDrive", 12 }, { "sType", 1 } } },
        { "Drums", "Drum Bus",          { { "cThr", -14 }, { "cRatio", 2 }, { "cAtk", 30 }, { "cRel", 200 }, { "cMakeup", 3 }, { "eLowG", 2 }, { "eHighG", 2 }, { "sDrive", 10 }, { "preIron", 50 }, { "os", 2 } } },
        { "Bajo", "808 Con Mordida",    { { "cThr", -18 }, { "cRatio", 4 }, { "cStyle", 1 }, { "cMakeup", 4 }, { "eLowG", 3 }, { "eLowF", 50 }, { "eLmG", 3 }, { "eLmF", 800 }, { "sDrive", 16 }, { "sType", 1 }, { "width", 0 } } },
        { "Instrumentos", "Guitarra",   { { "preHpf", 100 }, { "cThr", -18 }, { "cRatio", 3 }, { "cMakeup", 3 }, { "eLmG", -2 }, { "eHmG", 3 }, { "sDrive", 9 } } },
        { "Instrumentos", "Keys Anchos",{ { "preHpf", 60 }, { "cThr", -16 }, { "cRatio", 2 }, { "cStyle", 1 }, { "cMakeup", 2 }, { "eHighG", 2 }, { "sDrive", 6 }, { "width", 150 } } },
        { "Bus", "Mix Bus Color",       { { "preIron", 40 }, { "cThr", -10 }, { "cRatio", 2 }, { "cAtk", 30 }, { "cRel", 300 }, { "cMakeup", 2 }, { "eLowG", 1.5f }, { "eHighG", 1.5f }, { "sDrive", 6 }, { "os", 2 } } },
    };
}

void MultipleModuleProcessor::prepareToPlay (double sampleRate, int block)
{
    fs = sampleRate;
    os.prepare (block, 2);
    for (int c = 0; c < 2; ++c) { preHp[c].reset(); ironLp[c].reset(); for (auto& b : eq[c]) b.reset(); }
    gEnv = gGr = cEnv = cGr = cSlow = 0;
}

void MultipleModuleProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals nd;
    const int n = buffer.getNumSamples();
    const int nch = juce::jmin (2, getTotalNumInputChannels(), buffer.getNumChannels());
    if (nch == 0 || n == 0) return;
    if (n > os.maxBlock) prepareToPlay (fs, n);
    if (os.select (idx ("os"))) setLatencySamples (os.latency());
    const double ofs = fs * OS::factor (os.current);

    // ---- configuracion por bloque
    const float preG = dbToGain (val ("preGain")) * (on ("prePhase") ? -1.0f : 1.0f);
    const float hpF = val ("preHpf"), iron = val ("preIron") * 0.01f;
    for (int c = 0; c < 2; ++c)
    {
        if (hpF > 16.5f) preHp[c].setHighPass (ofs, hpF, 0.707); else preHp[c].setPassthrough();
        ironLp[c].setLowPass (ofs, 200.0, 0.6);
        eq[c][0].setLowShelf (ofs, val ("eLowF"), val ("eLowG"), 0.8);
        eq[c][1].setPeak (ofs, val ("eLmF"), val ("eLmG"), 0.5 + std::abs (val ("eLmG")) / 15.0f);
        eq[c][2].setPeak (ofs, val ("eHmF"), val ("eHmG"), 0.5 + std::abs (val ("eHmG")) / 15.0f);
        eq[c][3].setHighShelf (ofs, val ("eHighF"), val ("eHighG"), 0.8);
        dc[c].prepare (ofs); dc2[c].prepare (ofs);
    }
    const bool gOn = on ("gOn"), cOn = on ("cOn"), eOn = on ("eOn"), sOn = on ("sOn");
    const float gThr = val ("gThr"), gRange = val ("gRange");
    const float gA = coefMs (0.3, ofs), gR = coefMs (val ("gRel"), ofs), gE = coefMs (15.0, ofs);
    const int cStyle = idx ("cStyle");
    const float cThr = val ("cThr"), cRatio = val ("cRatio") >= 19.9f ? 100.0f : val ("cRatio");
    const float atkMul = cStyle == 2 ? 0.25f : (cStyle == 1 ? 2.0f : 1.0f);
    const float cA = coefMs (val ("cAtk") * atkMul, ofs), cR = coefMs (val ("cRel"), ofs), cRs = coefMs (val ("cRel") * 4.0, ofs);
    const float cRms = coefMs (cStyle == 1 ? 20.0 : 3.0, ofs), cSl = coefMs (700.0, ofs);
    const float cMk = dbToGain (val ("cMakeup")), cMix = val ("cMix") * 0.01f;
    const float sG = dbToGain (val ("sDrive")), sMix = val ("sMix") * 0.01f;
    const int sType = idx ("sType");
    const float width = val ("width") * 0.01f, outG = dbToGain (val ("output"));

    // orden de los modulos (sin repetir: si un modulo aparece dos veces, la segunda se saltea)
    int order[4]; int count = 0; bool used[4] = { false, false, false, false };
    for (auto* sid : { "slot1", "slot2", "slot3", "slot4" })
    {
        const int m = idx (sid);
        if (! used[m]) { used[m] = true; order[count++] = m; }
    }
    for (int m = 0; m < 4; ++m) if (! used[m]) order[count++] = m;   // los que no se eligieron van al final

    float inPk = 0;
    for (int c = 0; c < nch; ++c) inPk = juce::jmax (inPk, buffer.getMagnitude (c, 0, n));
    float maxG = 0, maxC = 0;

    auto saturate = [sType] (float x)
    {
        switch (sType)
        {
            case 1:  return x >= 0 ? 1.0f - std::exp (-x) : -(1.0f - std::exp (x * 1.4f)) / 1.4f;      // TUBE
            case 2:  { const float a = std::abs (x); return x / std::pow (1.0f + std::pow (a, 4.0f), 0.25f); } // DIODE (mas duro)
            case 3:  return std::tanh (x + 0.25f * x * std::abs (x)) * 0.95f;                              // TRANS (transformador, pares)
            default: return (2.0f / juce::MathConstants<float>::pi) * std::atan (x * 1.3f);              // TAPE
        }
    };

    os.process (buffer, nch, n, [&] (float** ch, int nc, int un)
    {
        for (int s = 0; s < un; ++s)
        {
            float x[2];
            for (int c = 0; c < nc; ++c)
            {
                // ---- PRE: ganancia, filtro y transformador (siempre primero)
                float v = preHp[c].process (ch[c][s] * preG);
                if (iron > 0.001f)
                {
                    const float lo = ironLp[c].process (v);
                    const float k = 1.0f + iron * 4.0f;
                    v += (std::tanh ((lo + 0.3f * iron * lo * lo) * k) / k - lo) * juce::jmin (1.0f, iron * 1.4f);
                    v = dc[c].process (v);
                }
                x[c] = v;
            }
            if (nc == 1) x[1] = x[0];

            for (int k = 0; k < 4; ++k)
            {
                switch (order[k])
                {
                    case 0: // GATE
                        if (gOn)
                        {
                            const float a = juce::jmax (std::abs (x[0]), std::abs (x[1]));
                            gEnv = a > gEnv ? a : a + gE * (gEnv - a);
                            const float eDb = gainToDb (gEnv);
                            const float want = eDb < gThr ? juce::jmax (-gRange, (eDb - gThr) * 3.0f) : 0.0f;
                            gGr = want + (want > gGr ? gA : gR) * (gGr - want);
                            const float g = dbToGain (gGr);
                            x[0] *= g; x[1] *= g;
                            maxG = juce::jmin (maxG, gGr);
                        }
                        break;
                    case 1: // COMP
                        if (cOn)
                        {
                            const float q = 0.5f * (x[0] * x[0] + x[1] * x[1]);
                            cEnv = q + cRms * (cEnv - q);
                            const float lvl = 10.0f * std::log10 (cEnv + 1e-12f) + 3.0f;
                            const float want = gainComputer (lvl, cThr, cRatio, cStyle == 1 ? 10.0f : 4.0f);
                            if (want < cGr) cGr = want + cA * (cGr - want);
                            else
                            {
                                const float blend = cStyle == 1 ? juce::jlimit (0.0f, 1.0f, -cSlow / 6.0f) : 0.0f;
                                cGr = want + (cR + (cRs - cR) * blend) * (cGr - want);
                            }
                            cSlow = cGr + cSl * (cSlow - cGr);
                            const float g = dbToGain (cGr) * cMk;
                            for (int c = 0; c < 2; ++c)
                            {
                                float w = x[c] * g;
                                if (cStyle == 2) w = std::tanh (w * 1.2f) / 1.2f;   // FET: suma mordida
                                x[c] = x[c] + (w - x[c]) * cMix;
                            }
                            maxC = juce::jmin (maxC, cGr);
                        }
                        break;
                    case 2: // EQ
                        if (eOn)
                            for (int c = 0; c < 2; ++c)
                                x[c] = eq[c][3].process (eq[c][2].process (eq[c][1].process (eq[c][0].process (x[c]))));
                        break;
                    default: // SAT
                        if (sOn)
                            for (int c = 0; c < 2; ++c)
                            {
                                const float y = dc2[c].process (saturate (x[c] * sG) / std::sqrt (sG));
                                x[c] = x[c] + (y - x[c]) * sMix;
                            }
                        break;
                }
            }

            // ---- OUT: ancho estereo (M/S) y salida
            if (nc == 2)
            {
                const float m = 0.5f * (x[0] + x[1]), sd = 0.5f * (x[0] - x[1]) * width;
                x[0] = m + sd; x[1] = m - sd;
            }
            for (int c = 0; c < nc; ++c) ch[c][s] = x[c] * outG;
        }
    });

    if (nch == 1 && buffer.getNumChannels() > 1) buffer.copyFrom (1, 0, buffer, 0, 0, n);
    float outPk = 0;
    for (int c = 0; c < nch; ++c) outPk = juce::jmax (outPk, buffer.getMagnitude (c, 0, n));
    grGate = -maxG; grComp = -maxC; satNow = sOn ? val ("sDrive") : 0.0f;
    mIn.pushMax (gainToDb (inPk));
    mOut.pushMax (gainToDb (outPk));
}

juce::AudioProcessorEditor* MultipleModuleProcessor::createEditor()
{
    zfc::setTheme (zfc::redTheme);
    return new MultipleModuleEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new MultipleModuleProcessor(); }
