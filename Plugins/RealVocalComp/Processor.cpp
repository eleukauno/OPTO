#include "Processor.h"
#include "Editor.h"

using namespace zf;

Layout RealVocalCompProcessor::layout()
{
    Layout l;
    // los tres controles del original
    l.add (pFloat ("gate",    "Gate",       { -80.0f, 0.0f, 0.1f }, -80.0f, "dB"));
    l.add (pFloat ("comp",    "Comp",       { -40.0f, 0.0f, 0.1f }, -10.0f, "dB"));
    l.add (pFloat ("gain",    "Gain",       { -24.0f, 12.0f, 0.1f }, 0.0f, "dB"));
    // extras
    l.add (pChoice ("mode",   "Mode",       { "SMOOTH", "TIGHT", "HARD", "VINTAGE" }, 0));
    l.add (pFloat ("deess",   "De-Ess",     { 0.0f, 15.0f, 0.1f }, 0.0f, "dB"));
    l.add (pFloat ("essFreq", "Ess Freq",   rangeSkew (3000.0f, 12000.0f, 6500.0f), 6500.0f, "Hz", 0));
    l.add (pFloat ("hpf",     "Low Cut",    rangeSkew (20.0f, 400.0f, 100.0f), 20.0f, "Hz", 0));
    l.add (pFloat ("warmth",  "Warmth",     { 0.0f, 100.0f, 1.0f }, 0.0f, "%", 0));
    l.add (pFloat ("ceiling", "Ceiling",    { -12.0f, 0.0f, 0.1f }, -0.3f, "dB"));
    l.add (pFloat ("mix",     "Mix",        { 0.0f, 100.0f, 1.0f }, 100.0f, "%", 0));
    l.add (pBool ("autoGain", "Auto Gain",  true));
    l.add (pBool ("limOn",    "Limiter",    true));
    return l;
}

RealVocalCompProcessor::RealVocalCompProcessor()
    : ProcessorBase (BusesProperties()
                        .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true),
                     layout(), "RealVocalComp")
{
    factory = {
        { "Voces", "Lead Pop",            { { "comp", -12 }, { "mode", 0 }, { "deess", 4 }, { "hpf", 90 } } },
        { "Voces", "Lead Trap",           { { "comp", -18 }, { "mode", 1 }, { "deess", 5 }, { "hpf", 110 }, { "warmth", 15 } } },
        { "Voces", "Rap Al Frente",       { { "comp", -20 }, { "mode", 2 }, { "deess", 4 }, { "hpf", 100 }, { "warmth", 25 } } },
        { "Voces", "Reggaeton Lead",      { { "comp", -16 }, { "mode", 1 }, { "deess", 6 }, { "hpf", 120 } } },
        { "Voces", "R&B Suave",           { { "comp", -10 }, { "mode", 3 }, { "deess", 3 }, { "hpf", 80 }, { "warmth", 30 } } },
        { "Voces", "Rock / Grito",        { { "comp", -22 }, { "mode", 2 }, { "deess", 2 }, { "hpf", 120 }, { "warmth", 45 } } },
        { "Voces", "Coros Planchados",    { { "comp", -24 }, { "mode", 1 }, { "deess", 7 }, { "hpf", 180 } } },
        { "Voces", "Adlibs Aplastados",   { { "comp", -30 }, { "mode", 2 }, { "deess", 5 }, { "hpf", 200 }, { "warmth", 35 } } },
        { "Voces", "Paralelo NY",         { { "comp", -28 }, { "mode", 2 }, { "mix", 45 }, { "hpf", 90 } } },
        { "Voces", "Grabacion Ruidosa",   { { "gate", -45 }, { "comp", -14 }, { "mode", 0 }, { "deess", 4 }, { "hpf", 110 } } },
        { "Habla", "Podcast Radio",       { { "gate", -55 }, { "comp", -18 }, { "mode", 1 }, { "deess", 5 }, { "hpf", 90 }, { "warmth", 20 } } },
        { "Habla", "Locucion Limpia",     { { "gate", -60 }, { "comp", -10 }, { "mode", 0 }, { "deess", 3 }, { "hpf", 80 } } },
        { "Instrumentos", "Bajo Firme",   { { "comp", -14 }, { "mode", 3 }, { "warmth", 30 } } },
        { "Instrumentos", "Guitarra Acustica", { { "comp", -10 }, { "mode", 0 }, { "hpf", 70 } } },
    };
}

void RealVocalCompProcessor::prepareToPlay (double sampleRate, int)
{
    fs = sampleRate;
    for (int c = 0; c < 2; ++c) { hpf[c].reset(); essBand[c].reset(); dc[c].prepare (fs); }
    essDet.reset();
    gateEnv = compSq = essEnv = limEnv = 0;
    gateGainDb = compGrDb = slowGr = essGrDb = 0;
}

void RealVocalCompProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals nd;
    const int n = buffer.getNumSamples();
    const int nch = juce::jmin (2, getTotalNumInputChannels(), buffer.getNumChannels());
    if (nch == 0) return;

    // modo: ratio / rodilla / ataque / release
    struct M { float ratio, knee, atk, relFast, relSlow, warmBias; };
    static const M modes[] = { { 3.0f, 12.0f, 8.0f, 60.0f, 400.0f, 0.0f },     // SMOOTH
                               { 5.0f, 6.0f, 3.0f, 45.0f, 250.0f, 0.0f },      // TIGHT
                               { 10.0f, 3.0f, 0.8f, 30.0f, 150.0f, 0.0f },     // HARD
                               { 4.0f, 10.0f, 12.0f, 120.0f, 900.0f, 0.3f } }; // VINTAGE
    const M& m = modes[juce::jlimit (0, 3, idx ("mode"))];

    const float gateThr = val ("gate"), thr = val ("comp"), outDb = val ("gain");
    const bool gateOn = gateThr > -79.9f;
    const float makeup = on ("autoGain") ? -thr * (1.0f - 1.0f / m.ratio) * 0.72f : 0.0f;
    const float ceilLin = dbToGain (val ("ceiling"));
    const bool lim = on ("limOn");
    const float deess = val ("deess"), mix = val ("mix") * 0.01f;
    const float warm = val ("warmth") * 0.01f;
    const float hpfF = val ("hpf");

    for (int c = 0; c < 2; ++c)
    {
        if (hpfF > 21.0f) hpf[c].setHighPass (fs, hpfF); else hpf[c].setPassthrough();
        essBand[c].setHighPass (fs, val ("essFreq") * 0.8, 0.6);
    }
    essDet.setPeak (fs, val ("essFreq"), 12.0, 1.4);

    const float cGateA = coefMs (0.5, fs), cGateR = coefMs (90.0, fs), cGateEnv = coefMs (30.0, fs);
    const float cRms = coefMs (6.0, fs);
    const float cAtk = coefMs (m.atk, fs), cRelF = coefMs (m.relFast, fs), cRelS = coefMs (m.relSlow, fs);
    const float cSlow = coefMs (600.0, fs);
    const float cEssA = coefMs (1.0, fs), cEssR = coefMs (60.0, fs);
    const float cLimR = coefMs (60.0, fs);

    float inPk = 0, outPk = 0, maxGate = 0, maxComp = 0, maxLim = 0, maxEss = 0;
    float* ch[2] = { buffer.getWritePointer (0), buffer.getWritePointer (nch > 1 ? 1 : 0) };

    for (int s = 0; s < n; ++s)
    {
        float x[2] = { ch[0][s], nch > 1 ? ch[1][s] : ch[0][s] };
        const float dry[2] = { x[0], x[1] };
        inPk = juce::jmax (inPk, std::abs (x[0]), std::abs (x[1]));
        for (int c = 0; c < nch; ++c) x[c] = hpf[c].process (x[c]);

        const float mono = 0.5f * (x[0] + x[1]);
        const float a = std::abs (mono);

        // ---- gate / expansor 1:3
        float gG = 0;
        if (gateOn)
        {
            gateEnv = a > gateEnv ? a : a + cGateEnv * (gateEnv - a);
            const float eDb = gainToDb (gateEnv);
            const float want = eDb < gateThr ? juce::jmax (-40.0f, (eDb - gateThr) * 2.0f) : 0.0f;
            gateGainDb = want + (want > gateGainDb ? cGateA : cGateR) * (gateGainDb - want);
            gG = gateGainDb;
        }

        // ---- compresor (RMS corto, release de dos etapas)
        const float sq = mono * mono;
        compSq = sq + cRms * (compSq - sq);
        const float inDb = 10.0f * std::log10 (compSq + 1.0e-12f) + 3.0f;
        const float want = gainComputer (inDb, thr, m.ratio, m.knee);
        if (want < compGrDb) compGrDb = want + cAtk * (compGrDb - want);
        else
        {
            // cuanto mas tiempo comprime, mas lento suelta
            const float blend = juce::jlimit (0.0f, 1.0f, -slowGr / 6.0f);
            const float cRel = cRelF + (cRelS - cRelF) * blend;
            compGrDb = want + cRel * (compGrDb - want);
        }
        slowGr = compGrDb + cSlow * (slowGr - compGrDb);

        // ---- de-esser (detecta en la banda de las eses, baja solo los agudos)
        float essG = 1.0f;
        if (deess > 0.01f)
        {
            const float e = std::abs (essDet.process (mono) - mono) * 0.5f;
            essEnv = e > essEnv ? e + cEssA * (essEnv - e) : e + cEssR * (essEnv - e);
            const float ratio = juce::jlimit (0.0f, 1.0f, (gainToDb (essEnv) - gainToDb (a + 1e-9f) + 6.0f) / 12.0f);
            const float wantE = -deess * ratio * juce::jlimit (0.0f, 1.0f, (gainToDb (essEnv) + 50.0f) / 20.0f);
            essGrDb = wantE + (wantE < essGrDb ? cEssA : cEssR) * (essGrDb - wantE);
            essG = dbToGain (essGrDb);
        }

        const float g = dbToGain (gG + compGrDb + makeup);
        float pk = 0;
        for (int c = 0; c < 2; ++c)
        {
            float y = x[c];
            if (deess > 0.01f) y += (essG - 1.0f) * essBand[c].process (y);
            y *= g;
            if (warm > 0.001f)
            {
                const float k = 1.0f + warm * 2.0f, b = 0.15f * warm + m.warmBias * warm;
                const float tb = std::tanh (b);
                const float sat = (std::tanh (k * y + b) - tb) / (k * (1.0f - tb * tb));
                y = dc[c].process (y + (sat - y) * juce::jmin (1.0f, warm * 1.3f));
            }
            x[c] = y;
            pk = juce::jmax (pk, std::abs (y));
        }

        // ---- limitador de techo (ataque instantaneo, nunca pasa el techo)
        float limG = 1.0f;
        if (lim)
        {
            limEnv = pk > limEnv ? pk : pk + cLimR * (limEnv - pk);
            if (limEnv > ceilLin) limG = ceilLin / limEnv;
        }

        const float og = dbToGain (outDb);
        for (int c = 0; c < nch; ++c)
        {
            const float y = (dry[c] + (x[c] * limG - dry[c]) * mix) * og;
            ch[c][s] = y;
            outPk = juce::jmax (outPk, std::abs (y));
        }
        maxGate = juce::jmin (maxGate, gG);
        maxComp = juce::jmin (maxComp, compGrDb);
        maxLim = juce::jmin (maxLim, gainToDb (limG));
        maxEss = juce::jmin (maxEss, essGrDb);
    }

    grGate = -maxGate; grComp = -maxComp; grLim = -maxLim; grEss = deess > 0.01f ? -maxEss : 0.0f;
    mIn.pushMax (gainToDb (inPk));
    mOut.pushMax (gainToDb (outPk));
}

juce::AudioProcessorEditor* RealVocalCompProcessor::createEditor() { return new RealVocalCompEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new RealVocalCompProcessor(); }
