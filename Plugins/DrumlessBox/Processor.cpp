#include "Processor.h"
#include "Editor.h"

using namespace zf;

Layout DrumlessBoxProcessor::layout()
{
    Layout l;
    l.add (pChoice ("pRate",  "Pump Rate",  { "1/2", "1/4", "1/8", "1/4 SWING", "FOLLOW" }, 1));
    l.add (pFloat ("pump",    "Pump",       { 0.0f, 100.0f, 1.0f }, 35.0f, "%", 0));
    l.add (pFloat ("pShape",  "Pump Release", { 5.0f, 95.0f, 1.0f }, 45.0f, "%", 0));
    l.add (pFloat ("follow",  "Transient Follow", { 0.0f, 100.0f, 1.0f }, 40.0f, "%", 0));
    l.add (pFloat ("atkSat",  "Attack Drive", { 0.0f, 100.0f, 1.0f }, 30.0f, "%", 0));
    l.add (pFloat ("punch",   "Punch",      { 0.0f, 100.0f, 1.0f }, 25.0f, "%", 0));
    l.add (pFloat ("sub",     "Sub",        { -48.0f, 0.0f, 0.1f }, -18.0f, "dB"));
    l.add (pChoice ("subNote","Sub Note",   { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }, 0));
    l.add (pChoice ("subPat", "Sub Pattern",{ "EVERY BEAT", "1 & 3", "BOOM BAP", "OFFBEAT", "FOLLOW" }, 1));
    l.add (pFloat ("subDec",  "Sub Decay",  rangeSkew (60.0f, 1200.0f, 300.0f), 320.0f, "ms", 0));
    l.add (pFloat ("swing",   "Swing",      { 0.0f, 60.0f, 1.0f }, 0.0f, "%", 0));
    l.add (pFloat ("mix",     "Mix",        { 0.0f, 100.0f, 1.0f }, 100.0f, "%", 0));
    l.add (pFloat ("output",  "Output",     { -24.0f, 12.0f, 0.1f }, 0.0f, "dB"));
    return l;
}

DrumlessBoxProcessor::DrumlessBoxProcessor()
    : ProcessorBase (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                      .withOutput ("Output", juce::AudioChannelSet::stereo(), true), layout(), "DrumlessBox")
{
    factory = {
        { "Drumless", "Pulso Suave",            { } },
        { "Drumless", "Boom Bap Fantasma",      { { "subPat", 2 }, { "pump", 45 }, { "sub", -14 }, { "swing", 20 } } },
        { "Drumless", "Soul Que Respira",       { { "pRate", 1 }, { "pump", 30 }, { "pShape", 60 }, { "sub", -24 }, { "atkSat", 20 } } },
        { "Drumless", "Sub En Cada Tiempo",     { { "subPat", 0 }, { "sub", -12 }, { "pump", 25 } } },
        { "Drumless", "Corazon (1 y 3)",        { { "subPat", 1 }, { "sub", -10 }, { "subDec", 500 }, { "pump", 30 } } },
        { "Drumless", "Swing Del 70",           { { "pRate", 3 }, { "swing", 35 }, { "pump", 40 }, { "sub", -20 } } },
        { "Drumless", "Sigue Al Sample",        { { "pRate", 4 }, { "subPat", 4 }, { "follow", 80 }, { "sub", -14 } } },
        { "Drumless", "Solo Ataques",           { { "pump", 0 }, { "sub", -48 }, { "follow", 90 }, { "atkSat", 70 }, { "punch", 60 } } },
        { "Drumless", "Solo Sub",               { { "pump", 0 }, { "follow", 0 }, { "atkSat", 0 }, { "punch", 0 }, { "sub", -10 } } },
        { "Bombeo", "Bombeo 1/4 Marcado",       { { "pump", 65 }, { "pShape", 40 }, { "sub", -30 } } },
        { "Bombeo", "Bombeo 1/8 Rapido",        { { "pRate", 2 }, { "pump", 45 }, { "pShape", 30 }, { "sub", -48 } } },
        { "Bombeo", "Bombeo 1/2 Lento",         { { "pRate", 0 }, { "pump", 55 }, { "pShape", 75 }, { "sub", -24 } } },
        { "Bombeo", "Sidechain Clasico",        { { "pump", 80 }, { "pShape", 35 }, { "sub", -16 }, { "subPat", 0 } } },
        { "Bombeo", "Respiracion Sutil",        { { "pump", 18 }, { "pShape", 70 }, { "sub", -36 } } },
        { "Lo-Fi", "Lo-Fi Con Pulso",           { { "pump", 35 }, { "atkSat", 55 }, { "sub", -18 }, { "swing", 25 }, { "subPat", 2 } } },
        { "Lo-Fi", "Cinta Que Late",            { { "pRate", 3 }, { "pump", 30 }, { "atkSat", 45 }, { "punch", 40 }, { "sub", -22 } } },
        { "Lo-Fi", "Offbeat Sub",               { { "subPat", 3 }, { "sub", -14 }, { "pump", 25 }, { "pRate", 2 } } },
        { "Trap Lento", "808 Fantasma",         { { "subPat", 1 }, { "sub", -8 }, { "subDec", 900 }, { "pump", 40 } } },
        { "Trap Lento", "Sub Grave En La",      { { "subNote", 9 }, { "subPat", 1 }, { "sub", -10 }, { "subDec", 700 } } },
        { "Trap Lento", "Ataques Agresivos",    { { "follow", 70 }, { "atkSat", 85 }, { "punch", 70 }, { "pump", 30 } } },
    };
}

void DrumlessBoxProcessor::prepareToPlay (double sampleRate, int)
{
    fs = sampleRate;
    fastEnv = slowEnv = transient = hold = 0; subAmp = 0; subPh = 0; lastPulse = -1;
    for (auto& f : lowSplit) f.reset();
}

void DrumlessBoxProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals nd;
    const int nch = juce::jmin (2, buffer.getNumChannels()), n = buffer.getNumSamples();
    if (n == 0 || nch == 0) return;
    host.update (getPlayHead(), n, fs);
    const double spb = host.samplesPerBeat (fs);

    const int pRate = idx ("pRate"), subPat = idx ("subPat");
    const float pumpAmt = val ("pump") * 0.01f, pShape = val ("pShape") * 0.01f;
    const float follow = val ("follow") * 0.01f, atkSat = val ("atkSat") * 0.01f, punch = val ("punch") * 0.01f;
    const float subG = dbToGain (val ("sub")), subF = midiHz (36.0f + (float) idx ("subNote"));
    const float subK = std::exp (-1.0f / (val ("subDec") * 0.001f * (float) fs / 4.6f));
    const float swing = val ("swing") * 0.01f, mix = val ("mix") * 0.01f, outG = dbToGain (val ("output"));
    const float div = pRate == 0 ? 2.0f : pRate == 2 ? 0.5f : 1.0f;
    const float fAtk = coefMs (1.0, fs), fRel = coefMs (40.0, fs), sRel = coefMs (250.0, fs);
    const float dropK = std::exp (-1.0f / (0.03f * (float) fs));

    float pin = 0;
    for (int c = 0; c < nch; ++c) pin = juce::jmax (pin, buffer.getMagnitude (c, 0, n));
    mIn.pushMax (gainToDb (pin));

    float pumpMax = 0, subMax = 0;
    for (int s = 0; s < n; ++s)
    {
        const double beat = host.ppq + s / spb;
        // transitorios del sample
        float x = 0; for (int c = 0; c < nch; ++c) x = juce::jmax (x, std::abs (buffer.getSample (c, s)));
        fastEnv = x > fastEnv ? x + fAtk * (fastEnv - x) : x + fRel * (fastEnv - x);
        slowEnv = x + sRel * (slowEnv - x);
        const float tr = juce::jlimit (0.0f, 1.0f, (fastEnv - slowEnv * 1.2f) / juce::jmax (1e-4f, slowEnv) * 0.8f);
        transient = juce::jmax (tr, transient * 0.9993f);
        if (hold > 0) hold -= 1;
        const bool onset = hold <= 0 && tr > 0.5f && fastEnv > 0.01f;
        if (onset) hold = (float) (0.09 * fs);

        // posicion dentro del pulso (con swing en los pulsos impares)
        double ph = beat / div;
        int pulse = (int) std::floor (ph);
        double frac = ph - pulse;
        if ((pRate == 3 || swing > 0) && (pulse & 1))
        {
            const double sw = juce::jmax ((double) swing, pRate == 3 ? 0.3 : 0.0) * 0.5;
            frac = frac < sw ? 0.0 : (frac - sw) / (1.0 - sw);
        }
        // envolvente de ducking: baja al inicio del pulso y se recupera
        float duck;
        if (pRate == 4) duck = 1.0f - transient;                   // sigue al sample
        else
        {
            const float rec = juce::jlimit (0.0f, 1.0f, (float) frac / juce::jmax (0.05f, pShape));
            duck = 1.0f - (1.0f - rec * rec * (3 - 2 * rec));
        }
        const float g = 1.0f - pumpAmt * (1.0f - duck) * 0.85f;
        pumpMax = juce::jmax (pumpMax, 1.0f - g);

        // disparo del sub
        const int beatIdx = (int) std::floor (beat * 2.0);   // en corcheas
        if (beatIdx != lastPulse)
        {
            lastPulse = beatIdx;
            const int eighth = ((beatIdx % 8) + 8) % 8;
            bool hit = false;
            switch (subPat)
            {
                case 0: hit = (eighth % 2) == 0; break;
                case 1: hit = eighth == 0 || eighth == 4; break;
                case 2: hit = eighth == 0 || eighth == 3 || eighth == 4; break;   // boom bap: 1, 2+ , 3
                case 3: hit = (eighth % 2) == 1; break;
                default: break;
            }
            if (hit) { subAmp = 1.0f; subPitch = 1.0f; }
        }
        if (subPat == 4 && onset) { subAmp = 1.0f; subPitch = 1.0f; }
        subPh += subF * (1.0f + 1.5f * subPitch) / (float) fs; if (subPh >= 1.0f) subPh -= 1.0f;
        subPitch *= dropK;
        const float sub = std::sin (subPh * juce::MathConstants<float>::twoPi) * subAmp * subG;
        subAmp *= subK;
        subMax = juce::jmax (subMax, subAmp);

        const float gFollow = 1.0f + follow * transient * 0.8f - follow * 0.25f;   // realza lo que tiene ataque
        const float pg = 1.0f + punch * transient * 1.2f;
        for (int c = 0; c < nch; ++c)
        {
            const float dry = buffer.getSample (c, s);
            float y = dry * g * gFollow * pg;
            if (atkSat > 0) { const float d = 1.0f + atkSat * 5.0f * transient; y = std::tanh (y * d) / d * (1.0f + 0.2f * atkSat * transient); }
            y += std::tanh (sub * 1.4f);
            buffer.setSample (c, s, (dry + (y - dry) * mix) * outG);
        }
    }
    pumpNow.store (pumpMax); subNow.store (subMax);
    float pout = 0;
    for (int c = 0; c < nch; ++c) pout = juce::jmax (pout, buffer.getMagnitude (c, 0, n));
    mOut.pushMax (gainToDb (pout));
}

juce::AudioProcessorEditor* DrumlessBoxProcessor::createEditor()
{
    zfc::setTheme (zfc::bordoTheme);
    zfc::grime = true;
    return new DrumlessBoxEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new DrumlessBoxProcessor(); }
