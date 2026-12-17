#include "Processor.h"
#include "Editor.h"

using namespace zf;

Layout SnareBuildProcessor::layout()
{
    Layout l;
    l.add (pFloat ("thresh",  "Threshold", { -48.0f, 0.0f, 0.1f }, -24.0f, "dB"));
    l.add (pFloat ("retrig",  "Retrigger", rangeSkew (20.0f, 400.0f, 80.0f), 70.0f, "ms", 0));
    l.add (pFloat ("body",    "Body",      { -48.0f, 6.0f, 0.1f }, -10.0f, "dB"));
    l.add (pFloat ("tune",    "Tune",      rangeSkew (120.0f, 400.0f, 200.0f), 190.0f, "Hz", 0));
    l.add (pFloat ("bodyDec", "Body Decay",rangeSkew (20.0f, 600.0f, 120.0f), 110.0f, "ms", 0));
    l.add (pFloat ("noise",   "Wires",     { -48.0f, 6.0f, 0.1f }, -12.0f, "dB"));
    l.add (pFloat ("nTone",   "Wire Tone", rangeSkew (1500.0f, 12000.0f, 5000.0f), 5000.0f, "Hz", 0));
    l.add (pFloat ("nDec",    "Wire Decay",rangeSkew (30.0f, 800.0f, 180.0f), 180.0f, "ms", 0));
    l.add (pFloat ("clap",    "Clap",      { -48.0f, 6.0f, 0.1f }, -48.0f, "dB"));
    l.add (pFloat ("spread",  "Clap Spread", { 4.0f, 30.0f, 0.1f }, 11.0f, "ms"));
    l.add (pFloat ("room",    "Room",      { -48.0f, 6.0f, 0.1f }, -18.0f, "dB"));
    l.add (pFloat ("roomSize","Room Size", { 0.0f, 100.0f, 1.0f }, 35.0f, "%", 0));
    l.add (pFloat ("punch",   "Punch",     { 0.0f, 100.0f, 1.0f }, 30.0f, "%", 0));
    l.add (pFloat ("sat",     "Saturate",  { 0.0f, 100.0f, 1.0f }, 20.0f, "%", 0));
    l.add (pFloat ("orig",    "Original",  { -60.0f, 6.0f, 0.1f }, 0.0f, "dB"));
    l.add (pBool  ("velFollow","Follow Velocity", true));
    l.add (pFloat ("output",  "Output",    { -24.0f, 12.0f, 0.1f }, 0.0f, "dB"));
    return l;
}

SnareBuildProcessor::SnareBuildProcessor()
    : ProcessorBase (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                      .withOutput ("Output", juce::AudioChannelSet::stereo(), true), layout(), "SnareBuild")
{
    factory = {
        { "Snare", "Snare Gordo Boom Bap",   { { "body", -6 }, { "tune", 180 }, { "bodyDec", 160 }, { "noise", -14 }, { "room", -16 }, { "sat", 35 } } },
        { "Snare", "Snare Trap Seco",        { { "body", -10 }, { "tune", 230 }, { "bodyDec", 80 }, { "noise", -8 }, { "nTone", 7000 }, { "nDec", 120 }, { "room", -30 }, { "punch", 50 } } },
        { "Snare", "Snare Con Cuerdas",      { { "body", -18 }, { "noise", -4 }, { "nTone", 4500 }, { "nDec", 300 } } },
        { "Snare", "Snare Rimshot",          { { "body", -8 }, { "tune", 330 }, { "bodyDec", 50 }, { "noise", -20 }, { "punch", 70 }, { "sat", 40 } } },
        { "Snare", "Snare Lo-Fi Sucio",      { { "body", -6 }, { "tune", 170 }, { "noise", -10 }, { "nTone", 3000 }, { "room", -14 }, { "sat", 75 } } },
        { "Snare", "Snare Grande De Sala",   { { "body", -8 }, { "bodyDec", 220 }, { "noise", -12 }, { "room", -6 }, { "roomSize", 75 } } },
        { "Snare", "Snare Drill",            { { "body", -12 }, { "tune", 260 }, { "noise", -6 }, { "nTone", 8000 }, { "nDec", 90 }, { "clap", -16 }, { "spread", 7 }, { "punch", 60 } } },
        { "Snare", "Snare 90s Crack",        { { "body", -10 }, { "tune", 210 }, { "noise", -9 }, { "nTone", 5500 }, { "room", -12 }, { "roomSize", 50 }, { "sat", 45 }, { "punch", 45 } } },
        { "Snare", "Ghost Notes Suaves",     { { "thresh", -36 }, { "body", -16 }, { "noise", -16 }, { "room", -20 }, { "punch", 10 } } },
        { "Clap", "Clap Doble Capa",         { { "body", -30 }, { "noise", -16 }, { "clap", -6 }, { "spread", 11 }, { "room", -14 } } },
        { "Clap", "Clap Trap Ancho",         { { "body", -40 }, { "noise", -20 }, { "clap", -4 }, { "spread", 14 }, { "room", -10 }, { "roomSize", 55 } } },
        { "Clap", "Clap Seco Corto",         { { "body", -40 }, { "noise", -24 }, { "clap", -8 }, { "spread", 6 }, { "room", -40 }, { "punch", 50 } } },
        { "Clap", "Clap + Snare",            { { "body", -10 }, { "noise", -12 }, { "clap", -8 }, { "spread", 10 } } },
        { "Clap", "Palmas Grupales",         { { "body", -48 }, { "clap", -3 }, { "spread", 22 }, { "room", -8 }, { "roomSize", 60 } } },
        { "Clap", "Clap Sucio Sampleado",    { { "clap", -6 }, { "spread", 12 }, { "sat", 80 }, { "room", -12 } } },
        { "Rim / Perc", "Rim Seco",          { { "body", -6 }, { "tune", 380 }, { "bodyDec", 30 }, { "noise", -30 }, { "room", -40 }, { "punch", 80 } } },
        { "Rim / Perc", "Perc De Madera",    { { "body", -4 }, { "tune", 300 }, { "bodyDec", 60 }, { "noise", -40 }, { "room", -18 } } },
        { "Mezcla", "Solo Capas (Reemplazo)", { { "orig", -60 }, { "body", -6 }, { "noise", -8 }, { "room", -14 } } },
        { "Mezcla", "Refuerzo Sutil",        { { "body", -20 }, { "noise", -22 }, { "room", -24 }, { "punch", 20 }, { "sat", 10 } } },
        { "Mezcla", "Solo Room",             { { "body", -48 }, { "noise", -48 }, { "room", -4 }, { "roomSize", 45 } } },
    };
}

void SnareBuildProcessor::prepareToPlay (double sampleRate, int)
{
    fs = sampleRate;
    env = envSlow = holdoff = 0; bodyAmp = noiseAmp = transAmp = 0; clapT = 1e9f;
    for (auto& f : noiseBp) f.reset();
    clapBp.reset();
    room.prepare ({ fs, 4096, 2 }); room.reset();
}

void SnareBuildProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals nd;
    const int nch = juce::jmin (2, buffer.getNumChannels()), n = buffer.getNumSamples();
    if (n == 0 || nch == 0) return;

    const float thr = dbToGain (val ("thresh"));
    const float holdS = val ("retrig") * 0.001f * (float) fs;
    const float bodyG = dbToGain (val ("body")), noiseG = dbToGain (val ("noise")), clapG = dbToGain (val ("clap")), roomG = dbToGain (val ("room"));
    const float tune = val ("tune");
    const float bodyK = std::exp (-1.0f / (val ("bodyDec") * 0.001f * (float) fs / 4.6f));
    const float noiseK = std::exp (-1.0f / (val ("nDec") * 0.001f * (float) fs / 4.6f));
    const float spreadS = val ("spread") * 0.001f * (float) fs;
    const float punch = val ("punch") * 0.01f, sat = val ("sat") * 0.01f;
    const float origG = dbToGain (val ("orig")), outG = dbToGain (val ("output"));
    const bool velF = on ("velFollow");
    noiseBp[0].set (fs, val ("nTone"), 0.8f); noiseBp[1].set (fs, val ("nTone") * 1.07f, 0.8f);
    clapBp.set (fs, 1300.0, 1.4f);
    const float atkK = coefMs (0.3, fs), relK = coefMs (30.0, fs), slowK = coefMs (60.0, fs);
    const float dropK = std::exp (-1.0f / (0.012f * (float) fs));

    juce::dsp::Reverb::Parameters rp;
    rp.roomSize = 0.15f + 0.6f * val ("roomSize") * 0.01f; rp.damping = 0.5f; rp.width = 1.0f; rp.wetLevel = 1.0f; rp.dryLevel = 0.0f;
    room.setParameters (rp);

    float pin = 0;
    for (int c = 0; c < nch; ++c) pin = juce::jmax (pin, buffer.getMagnitude (c, 0, n));
    mIn.pushMax (gainToDb (pin));

    juce::AudioBuffer<float> layers (2, n);
    layers.clear();
    for (int s = 0; s < n; ++s)
    {
        float x = 0; for (int c = 0; c < nch; ++c) x = juce::jmax (x, std::abs (buffer.getSample (c, s)));
        env = x > env ? x + atkK * (env - x) : x + relK * (env - x);
        envSlow = x + slowK * (envSlow - x);
        if (holdoff > 0) holdoff -= 1.0f;
        // golpe nuevo: el envolvente rapido supera el umbral y al lento (subida brusca)
        if (holdoff <= 0 && env > thr && env > envSlow * 1.8f)
        {
            layerVel = velF ? juce::jlimit (0.3f, 1.4f, env / juce::jmax (thr * 3.0f, 0.05f)) : 1.0f;
            bodyAmp = 1.0f; bodyPitch = 1.0f; bodyPh = 0; noiseAmp = 1.0f; clapT = 0; transAmp = 1.0f;
            holdoff = holdS;
            hits.fetch_add (1);
        }
        // cuerpo: seno con caida de afinacion
        const float f = tune * (1.0f + 0.9f * bodyPitch);
        bodyPitch *= dropK;
        bodyPh += f / (float) fs; if (bodyPh >= 1.0f) bodyPh -= 1.0f;
        const float body = std::sin (bodyPh * juce::MathConstants<float>::twoPi) * bodyAmp * bodyG;
        bodyAmp *= bodyK;
        // cuerdas
        const float nz = noise.next();
        const float wiresL = noiseBp[0].bp (nz) * noiseAmp * noiseG * 1.6f;
        const float wiresR = noiseBp[1].bp (noise.next()) * noiseAmp * noiseG * 1.6f;
        noiseAmp *= noiseK;
        // clap: 4 rafagas
        float clap = 0;
        if (clapT < spreadS * 3 + 0.25f * (float) fs)
        {
            float e = 0;
            for (int k = 0; k < 4; ++k)
            {
                const float t0 = k * spreadS;
                if (clapT >= t0)
                {
                    const float dt = (clapT - t0) / (float) fs;
                    e += std::exp (-dt * (k == 3 ? 18.0f : 90.0f)) * (k == 3 ? 1.0f : 0.8f);
                }
            }
            clap = clapBp.bp (nz) * e * clapG * 2.2f;
            clapT += 1.0f;
        }
        transAmp *= 0.996f;
        layers.setSample (0, s, (body + wiresL + clap) * layerVel);
        layers.setSample (1, s, (body + wiresR + clap) * layerVel);
        // punch: realza el ataque del original
        const float pg = 1.0f + punch * 1.5f * transAmp;
        for (int c = 0; c < nch; ++c) buffer.setSample (c, s, buffer.getSample (c, s) * pg * origG);
    }
    // room corto solo sobre las capas y el original
    juce::AudioBuffer<float> rm (2, n);
    for (int c = 0; c < 2; ++c) { rm.copyFrom (c, 0, layers, c, 0, n); rm.addFrom (c, 0, buffer, juce::jmin (c, nch - 1), 0, n, 0.5f); }
    { juce::dsp::AudioBlock<float> b (rm); room.process (juce::dsp::ProcessContextReplacing<float> (b)); }
    const float drive = 1.0f + sat * 6.0f;
    for (int c = 0; c < nch; ++c)
        for (int s = 0; s < n; ++s)
        {
            float y = buffer.getSample (c, s) + layers.getSample (c, s) + rm.getSample (c, s) * roomG * 0.6f;
            if (sat > 0.001f) y = std::tanh (y * drive) / std::tanh (drive) * (1.0f + sat * 0.3f);
            buffer.setSample (c, s, y * outG * 0.7f);
        }
    float pout = 0;
    for (int c = 0; c < nch; ++c) pout = juce::jmax (pout, buffer.getMagnitude (c, 0, n));
    mOut.pushMax (gainToDb (pout));
}

juce::AudioProcessorEditor* SnareBuildProcessor::createEditor()
{
    zfc::setTheme (zfc::redTheme);
    zfc::tagTitles = true;
    zfc::grime = true;
    return new SnareBuildEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new SnareBuildProcessor(); }
