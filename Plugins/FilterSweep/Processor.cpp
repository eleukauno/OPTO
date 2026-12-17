#include "Processor.h"
#include "Editor.h"

using namespace zf;

const int FilterSweepProcessor::barsOpt[5] = { 1, 2, 4, 8, 16 };

Layout FilterSweepProcessor::layout()
{
    Layout l;
    l.add (pChoice ("bars",   "Length",    { "1 BAR", "2 BARS", "4 BARS", "8 BARS", "16 BARS" }, 2));
    l.add (pChoice ("dir",    "Direction", { "OPEN", "CLOSE", "OPEN-CLOSE", "CLOSE-OPEN" }, 0));
    l.add (pChoice ("type",   "Filter",    { "LOW PASS", "HIGH PASS", "BAND PASS" }, 0));
    l.add (pChoice ("slope",  "Slope",     { "12 dB", "24 dB" }, 1));
    l.add (pFloat ("from",    "From",      rangeSkew (40.0f, 20000.0f, 600.0f), 250.0f, "Hz", 0));
    l.add (pFloat ("to",      "To",        rangeSkew (40.0f, 20000.0f, 600.0f), 20000.0f, "Hz", 0));
    l.add (pFloat ("curve",   "Curve",     { -100.0f, 100.0f, 1.0f }, 40.0f, "", 0));
    l.add (pFloat ("reso",    "Resonance", { 0.5f, 8.0f, 0.01f }, 1.2f, "", 2));
    l.add (pFloat ("water",   "Underwater",{ 0.0f, 100.0f, 1.0f }, 40.0f, "%", 0));
    l.add (pFloat ("keepLow", "Keep Lows", { 0.0f, 100.0f, 1.0f }, 0.0f, "%", 0));
    l.add (pFloat ("drive",   "Drive",     { 0.0f, 24.0f, 0.1f }, 3.0f, "dB"));
    l.add (pBool  ("hold",    "Hold At End", true));
    l.add (pBool  ("manual",  "Manual",    false));
    l.add (pFloat ("pos",     "Position",  { 0.0f, 100.0f, 0.1f }, 0.0f, "%", 1));
    l.add (pFloat ("mix",     "Mix",       { 0.0f, 100.0f, 1.0f }, 100.0f, "%", 0));
    l.add (pFloat ("output",  "Output",    { -24.0f, 12.0f, 0.1f }, 0.0f, "dB"));
    return l;
}

FilterSweepProcessor::FilterSweepProcessor()
    : ProcessorBase (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                      .withOutput ("Output", juce::AudioChannelSet::stereo(), true), layout(), "FilterSweep")
{
    factory = {
        { "Intros", "Debajo Del Agua 4 Comp",  { } },
        { "Intros", "Debajo Del Agua 8 Comp",  { { "bars", 3 } } },
        { "Intros", "Debajo Del Agua 16 Comp", { { "bars", 4 }, { "curve", 60 } } },
        { "Intros", "Abre Lento Y Oscuro",     { { "bars", 3 }, { "from", 150 }, { "to", 6000 }, { "water", 60 }, { "reso", 0.8f } } },
        { "Intros", "Abre Con Resonancia",     { { "bars", 2 }, { "from", 300 }, { "reso", 4.5f }, { "water", 20 } } },
        { "Intros", "Radio Que Se Abre",       { { "type", 2 }, { "from", 1200 }, { "to", 1200 }, { "bars", 2 }, { "reso", 1.4f }, { "drive", 9 } } },
        { "Intros", "Sample Lejano 1 Comp",    { { "bars", 0 }, { "from", 400 }, { "water", 70 } } },
        { "Intros", "Abre Con Graves",         { { "keepLow", 80 }, { "from", 400 }, { "bars", 2 } } },
        { "Transiciones", "Cierra Al Final 4", { { "dir", 1 }, { "bars", 2 } } },
        { "Transiciones", "Cierra 2 Compases", { { "dir", 1 }, { "bars", 1 }, { "curve", -30 } } },
        { "Transiciones", "Respira 4 Comp",    { { "dir", 2 }, { "bars", 2 }, { "hold", 0 } } },
        { "Transiciones", "Hueco Y Vuelve",    { { "dir", 3 }, { "bars", 1 }, { "hold", 0 }, { "from", 20000 }, { "to", 350 } } },
        { "Transiciones", "Highpass Riser 4",  { { "type", 1 }, { "from", 40 }, { "to", 2500 }, { "bars", 2 }, { "reso", 2 }, { "water", 0 } } },
        { "Transiciones", "Highpass Riser 8",  { { "type", 1 }, { "from", 40 }, { "to", 4000 }, { "bars", 3 }, { "reso", 2.5f }, { "water", 0 } } },
        { "Transiciones", "Quita Graves Al Drop", { { "type", 1 }, { "dir", 1 }, { "from", 30 }, { "to", 300 }, { "bars", 1 }, { "water", 0 } } },
        { "Texturas", "Filtro Respirando",     { { "dir", 2 }, { "bars", 0 }, { "hold", 0 }, { "from", 500 }, { "to", 5000 }, { "reso", 2 } } },
        { "Texturas", "Pecera Fija",           { { "manual", 1 }, { "pos", 15 }, { "water", 85 } } },
        { "Texturas", "Telefono Fijo",         { { "manual", 1 }, { "type", 2 }, { "from", 1500 }, { "to", 1500 }, { "drive", 12 }, { "reso", 1.6f } } },
        { "Texturas", "Lo-Fi Opaco Fijo",      { { "manual", 1 }, { "pos", 45 }, { "from", 600 }, { "to", 9000 }, { "water", 30 }, { "drive", 6 } } },
        { "Texturas", "Manual (Automatizar)",  { { "manual", 1 }, { "pos", 0 } } },
    };
}

void FilterSweepProcessor::prepareToPlay (double sampleRate, int)
{
    fs = sampleRate;
    for (int c = 0; c < 2; ++c) { f1[c].reset(); f2[c].reset(); lowKeep[c].reset(); wob[c].assign ((size_t) (fs * 0.05), 0.0f); }
    wobW = 0; lfo = 0; smoothCut = -1;
}

void FilterSweepProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals nd;
    const int nch = juce::jmin (2, buffer.getNumChannels()), n = buffer.getNumSamples();
    if (n == 0 || nch == 0) return;
    host.update (getPlayHead(), n, fs);

    // avance 0..1 dentro del ciclo
    const double beats = barsOpt[idx ("bars")] * 4.0;
    float t;
    if (on ("manual")) t = val ("pos") * 0.01f;
    else
    {
        const double p = juce::jmax (0.0, host.ppq);
        t = on ("hold") && p >= beats ? 1.0f : (float) (std::fmod (p, beats) / beats);
    }
    const int dir = idx ("dir");
    float u = t;
    if (dir == 1) u = 1.0f - t;
    if (dir == 2) u = t < 0.5f ? t * 2.0f : 2.0f - t * 2.0f;
    if (dir == 3) u = t < 0.5f ? 1.0f - t * 2.0f : t * 2.0f - 1.0f;
    if (on ("manual")) u = t;
    // curva: + = se abre al final, - = se abre al principio
    const float cv = val ("curve") * 0.01f;
    u = cv >= 0 ? std::pow (u, 1.0f + cv * 2.5f) : 1.0f - std::pow (1.0f - u, 1.0f - cv * 2.5f);
    progress.store (t);

    const float from = val ("from"), to = val ("to");
    const float target = from * std::pow (to / from, u);   // barrido logaritmico
    if (smoothCut < 0) smoothCut = target;
    const int type = idx ("type"); const bool steep = idx ("slope") == 1;
    const float reso = val ("reso");
    const float water = val ("water") * 0.01f, keep = val ("keepLow") * 0.01f;
    const float drive = dbToGain (val ("drive"));
    const float mix = val ("mix") * 0.01f, outG = dbToGain (val ("output"));
    // "debajo del agua": cuanto mas cerrado, mas mono, mas vibrato y menos brillo
    const float closed = 1.0f - u;
    const float wobAmt = water * closed;
    const int wl = (int) wob[0].size();
    for (int c = 0; c < 2; ++c) lowKeep[c].set (fs, 150.0, 0.7f);

    float pin = 0;
    for (int c = 0; c < nch; ++c) pin = juce::jmax (pin, buffer.getMagnitude (c, 0, n));
    mIn.pushMax (gainToDb (pin));

    const float sm = 1.0f - std::exp (-1.0f / (0.02f * (float) fs));
    for (int s = 0; s < n; ++s)
    {
        smoothCut += (target - smoothCut) * sm;
        if ((s & 15) == 0)
            for (int c = 0; c < 2; ++c) { f1[c].set (fs, smoothCut * (c == 0 ? 1.0f : 1.01f), reso); f2[c].set (fs, smoothCut, 0.707f); }
        lfo += (float) (0.9 / fs); if (lfo >= 1.0f) lfo -= 1.0f;
        const float wd = (0.5f + 0.5f * std::sin (lfo * juce::MathConstants<float>::twoPi)) * wobAmt * (float) (fs * 0.004);
        const float l = buffer.getSample (0, s), r = buffer.getSample (juce::jmin (1, nch - 1), s);
        const float mono = (l + r) * 0.5f;
        float in[2] = { l + (mono - l) * wobAmt, r + (mono - r) * wobAmt };
        for (int c = 0; c < nch; ++c)
        {
            float x = in[c];
            // vibrato de agua (delay modulado)
            wob[c][(size_t) wobW] = x;
            float rp = (float) wobW - 2.0f - wd; while (rp < 0) rp += (float) wl;
            const int i0 = (int) rp; const float fr = rp - (float) i0;
            const float wv = wob[c][(size_t) i0] * (1 - fr) + wob[c][(size_t) ((i0 + 1) % wl)] * fr;
            x = x + (wv - x) * juce::jmin (1.0f, wobAmt * 2.0f);
            if (drive > 1.01f) x = std::tanh (x * drive) / drive * 1.2f;
            float lp, bp, hp;
            f1[c].process (x, lp, bp, hp);
            float y = type == 0 ? lp : type == 1 ? hp : bp * 1.4f;
            if (steep) { f2[c].process (y, lp, bp, hp); y = type == 0 ? lp : type == 1 ? hp : y; }
            if (keep > 0 && type == 0) y += lowKeep[c].lp (in[c]) * keep * closed;
            const float dry = buffer.getSample (c, s);
            buffer.setSample (c, s, (dry + (y - dry) * mix) * outG);
        }
        wobW = (wobW + 1) % wl;
    }
    cutoffNow.store (smoothCut);
    float pout = 0;
    for (int c = 0; c < nch; ++c) pout = juce::jmax (pout, buffer.getMagnitude (c, 0, n));
    mOut.pushMax (gainToDb (pout));
}

juce::AudioProcessorEditor* FilterSweepProcessor::createEditor()
{
    zfc::setTheme (zfc::jadeTheme);
    zfc::grime = true;
    return new FilterSweepEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new FilterSweepProcessor(); }
