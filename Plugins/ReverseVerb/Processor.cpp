#include "Processor.h"
#include "Editor.h"

using namespace zf;

const float ReverseVerbProcessor::lenBeats[6] = { 0.5f, 1.0f, 2.0f, 4.0f, 8.0f, 0.0f };

Layout ReverseVerbProcessor::layout()
{
    Layout l;
    l.add (pChoice ("length", "Length",   { "1/8", "1/4", "1/2", "1 BAR", "2 BARS", "FREE" }, 2));
    l.add (pFloat ("freeMs",  "Free Time", rangeSkew (150.0f, 4000.0f, 900.0f), 900.0f, "ms", 0));
    l.add (pFloat ("size",    "Size",      { 0.0f, 100.0f, 1.0f }, 85.0f, "%", 0));
    l.add (pFloat ("damp",    "Damping",   { 0.0f, 100.0f, 1.0f }, 40.0f, "%", 0));
    l.add (pFloat ("width",   "Width",     { 0.0f, 100.0f, 1.0f }, 100.0f, "%", 0));
    l.add (pFloat ("hpf",     "Low Cut",   rangeSkew (20.0f, 1500.0f, 250.0f), 200.0f, "Hz", 0));
    l.add (pFloat ("lpf",     "High Cut",  rangeSkew (1500.0f, 20000.0f, 7000.0f), 9000.0f, "Hz", 0));
    l.add (pFloat ("curve",   "Suck",      { 0.0f, 100.0f, 1.0f }, 60.0f, "%", 0));
    l.add (pFloat ("wet",     "Reverse",   { -48.0f, 6.0f, 0.1f }, -4.0f, "dB"));
    l.add (pFloat ("dry",     "Dry",       { -60.0f, 6.0f, 0.1f }, 0.0f, "dB"));
    l.add (pBool  ("align",   "Align",     true));
    l.add (pBool  ("killDry", "Wet Only",  false));
    return l;
}

ReverseVerbProcessor::ReverseVerbProcessor()
    : ProcessorBase (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                      .withOutput ("Output", juce::AudioChannelSet::stereo(), true), layout(), "ReverseVerb")
{
    factory = {
        { "Voces", "Succion Clasica",        { } },
        { "Voces", "Intro De Voz Larga",     { { "length", 3 }, { "size", 95 }, { "curve", 75 } } },
        { "Voces", "Swell Corto 1/4",        { { "length", 1 }, { "size", 70 }, { "curve", 50 }, { "wet", -2 } } },
        { "Voces", "Fantasma Oscuro",        { { "length", 2 }, { "size", 100 }, { "damp", 80 }, { "lpf", 3500 }, { "wet", -1 } } },
        { "Voces", "Aire Brillante",         { { "length", 2 }, { "size", 80 }, { "damp", 10 }, { "hpf", 600 }, { "lpf", 16000 } } },
        { "Voces", "Adlibs Que Entran",      { { "length", 1 }, { "size", 75 }, { "hpf", 400 }, { "curve", 85 } } },
        { "Voces", "Solo Succion (Wet)",     { { "length", 2 }, { "killDry", 1 }, { "wet", 0 } } },
        { "Instrumentos", "Piano Al Reves",  { { "length", 2 }, { "size", 90 }, { "damp", 30 }, { "hpf", 150 } } },
        { "Instrumentos", "Guitarra Lenta",  { { "length", 3 }, { "size", 95 }, { "damp", 50 }, { "lpf", 6000 } } },
        { "Instrumentos", "Sample Que Respira", { { "length", 1 }, { "size", 60 }, { "curve", 35 }, { "wet", -8 } } },
        { "Bateria", "Snare Al Reves",       { { "length", 1 }, { "size", 80 }, { "hpf", 300 }, { "curve", 90 }, { "wet", 0 } } },
        { "Bateria", "Crash Invertido",      { { "length", 3 }, { "size", 100 }, { "damp", 20 }, { "hpf", 800 }, { "wet", -2 } } },
        { "Transiciones", "Riser 2 Compases", { { "length", 4 }, { "size", 100 }, { "curve", 95 }, { "wet", 0 } } },
        { "Transiciones", "Sweep Libre 2s",  { { "length", 5 }, { "freeMs", 2000 }, { "size", 100 }, { "curve", 80 } } },
        { "Transiciones", "Lo-Fi Reverse",   { { "length", 2 }, { "size", 85 }, { "damp", 70 }, { "hpf", 400 }, { "lpf", 3000 }, { "width", 40 } } },
    };
}

void ReverseVerbProcessor::prepareToPlay (double sampleRate, int)
{
    fs = sampleRate;
    maxL = (int) (fs * 8.5);
    for (int c = 0; c < 2; ++c)
    {
        rec[c].assign ((size_t) maxL, 0.0f); play[c].assign ((size_t) maxL, 0.0f);
        dryBuf[c].assign ((size_t) (maxL * 2 + 8), 0.0f);
        hp[c].reset(); lp[c].reset();
    }
    juce::dsp::ProcessSpec spec { fs, 4096, 2 };
    verb.prepare (spec); verb.reset();
    pos = 0; dryW = 0; lastLatency = -1;
}

void ReverseVerbProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals nd;
    const int nch = juce::jmin (2, buffer.getNumChannels()), n = buffer.getNumSamples();
    if (n == 0 || nch == 0) return;
    host.update (getPlayHead(), n, fs);

    // largo del tramo
    const int li = idx ("length");
    const double sec = li == 5 ? val ("freeMs") * 0.001 : lenBeats[li] * 60.0 / host.bpm;
    const int newL = juce::jlimit (256, maxL - 1, (int) (sec * fs));
    if (newL != L) { L = newL; pos = 0; }
    const bool align = on ("align");
    const int lat = align ? 2 * L : 0;
    if (lat != lastLatency) { setLatencySamples (lat); lastLatency = lat; }

    juce::dsp::Reverb::Parameters rp;
    rp.roomSize = 0.3f + 0.69f * val ("size") * 0.01f;
    rp.damping = val ("damp") * 0.01f;
    rp.width = val ("width") * 0.01f;
    rp.wetLevel = 1.0f; rp.dryLevel = 0.0f; rp.freezeMode = 0.0f;
    verb.setParameters (rp);
    for (int c = 0; c < 2; ++c) { hp[c].set (fs, val ("hpf"), 0.7f); lp[c].set (fs, val ("lpf"), 0.7f); }

    const float curve = 1.0f + val ("curve") * 0.05f;   // 1 = lineal, 6 = todo al final
    const float wetG = dbToGain (val ("wet")) * 0.9f, dryG = on ("killDry") ? 0.0f : dbToGain (val ("dry"));

    float pin = 0;
    for (int c = 0; c < nch; ++c) pin = juce::jmax (pin, buffer.getMagnitude (c, 0, n));
    mIn.pushMax (gainToDb (pin));

    // reverb del bloque (solo wet)
    juce::AudioBuffer<float> wet (2, n);
    for (int c = 0; c < 2; ++c) wet.copyFrom (c, 0, buffer, juce::jmin (c, nch - 1), 0, n);
    {
        juce::dsp::AudioBlock<float> b (wet);
        verb.process (juce::dsp::ProcessContextReplacing<float> (b));
    }

    const int dlen = (int) dryBuf[0].size();
    float sw = 0;
    for (int s = 0; s < n; ++s)
    {
        const float t = (float) pos / (float) L;                   // avance dentro del tramo
        const float env = std::pow (t, curve);                     // la succion crece hacia el final
        const float edge = juce::jmin (1.0f, (1.0f - t) * 60.0f);  // micro fade en el corte
        for (int c = 0; c < 2; ++c)
        {
            const float w = lp[c].lp (hp[c].hp (wet.getSample (c, s)));
            rec[c][(size_t) pos] = w;
            const float r = play[c][(size_t) (L - 1 - pos)] * env * edge;   // tramo anterior al reves
            const int ci = juce::jmin (c, nch - 1);
            const float x = buffer.getSample (ci, s);
            dryBuf[c][(size_t) dryW] = x;
            int rd = dryW - lat; if (rd < 0) rd += dlen;
            const float d = dryBuf[c][(size_t) rd];
            if (c < nch) buffer.setSample (c, s, d * dryG + r * wetG);
            sw = juce::jmax (sw, std::abs (r));
        }
        dryW = (dryW + 1) % dlen;
        if (++pos >= L)
        {
            pos = 0;
            for (int c = 0; c < 2; ++c) std::copy (rec[c].begin(), rec[c].begin() + L, play[c].begin());
        }
    }
    swell.store (sw);
    float pout = 0;
    for (int c = 0; c < nch; ++c) pout = juce::jmax (pout, buffer.getMagnitude (c, 0, n));
    mOut.pushMax (gainToDb (pout));
}

juce::AudioProcessorEditor* ReverseVerbProcessor::createEditor()
{
    zfc::setTheme (zfc::spaceTheme);
    zfc::grime = true;
    return new ReverseVerbEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ReverseVerbProcessor(); }
