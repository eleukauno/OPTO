#include "Processor.h"
#include "Editor.h"

using namespace zf;

const juce::StringArray VocalEqProcessor::types { "BELL", "LOW SHELF", "HIGH SHELF", "HIGH PASS", "LOW PASS", "NOTCH", "BAND PASS" };
const juce::StringArray VocalEqProcessor::chans { "STEREO", "MID", "SIDE", "LEFT", "RIGHT" };

Layout VocalEqProcessor::layout()
{
    Layout l;
    const int   defType[NB] = { highPass, lowShelf, bell, bell, bell, highShelf };
    const float defFreq[NB] = { 80, 180, 450, 2500, 6500, 11000 };
    const bool  defOn[NB]   = { true, false, false, false, false, false };
    for (int b = 0; b < NB; ++b)
    {
        const juce::String n = "Band " + juce::String (b + 1) + " ";
        l.add (pBool   (bid (b, "On"),    n + "On",     defOn[b]));
        l.add (pChoice (bid (b, "Type"),  n + "Type",   types, defType[b]));
        l.add (pFloat  (bid (b, "Freq"),  n + "Freq",   rangeSkew (20.0f, 20000.0f, 1000.0f), defFreq[b], "Hz", 0));
        l.add (pFloat  (bid (b, "Gain"),  n + "Gain",   { -24.0f, 24.0f, 0.1f }, 0.0f, "dB"));
        l.add (pFloat  (bid (b, "Q"),     n + "Q",      rangeSkew (0.1f, 18.0f, 1.0f), 0.9f, "", 2));
        l.add (pChoice (bid (b, "Slope"), n + "Slope",  { "12 dB", "24 dB", "48 dB" }, 1));
        l.add (pChoice (bid (b, "Ch"),    n + "Channel",chans, 0));
        l.add (pBool   (bid (b, "Dyn"),   n + "Dynamic",false));
        l.add (pFloat  (bid (b, "Thr"),   n + "Threshold", { -60.0f, 0.0f, 0.1f }, -24.0f, "dB"));
        l.add (pFloat  (bid (b, "Range"), n + "Range",  { -18.0f, 18.0f, 0.1f }, -6.0f, "dB"));
        l.add (pFloat  (bid (b, "Atk"),   n + "Attack", rangeSkew (0.5f, 100.0f, 10.0f), 5.0f, "ms", 1));
        l.add (pFloat  (bid (b, "Rel"),   n + "Release",rangeSkew (10.0f, 1000.0f, 120.0f), 120.0f, "ms", 0));
    }
    l.add (pBool   ("pushOn",   "Push",       false));
    l.add (pChoice ("pushChar", "Character",  { "TUBE", "TAPE", "CONSOLE", "IRON" }, 0));
    l.add (pFloat  ("push",     "Push Drive", { 0.0f, 100.0f, 1.0f }, 40.0f, "%", 0));
    l.add (pFloat  ("air",      "Air",        { 0.0f, 100.0f, 1.0f }, 20.0f, "%", 0));
    l.add (pFloat  ("pushMix",  "Push Mix",   { 0.0f, 100.0f, 1.0f }, 100.0f, "%", 0));
    l.add (pFloat  ("input",    "Input",      { -24.0f, 24.0f, 0.1f }, 0.0f, "dB"));
    l.add (pFloat  ("output",   "Output",     { -24.0f, 24.0f, 0.1f }, 0.0f, "dB"));
    l.add (pChoice ("analyzer", "Analyzer",   { "OFF", "PRE", "POST", "PRE + POST" }, 3));
    return l;
}

VocalEqProcessor::VocalEqProcessor()
    : ProcessorBase (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                      .withOutput ("Output", juce::AudioChannelSet::stereo(), true), layout(), "CleanVocalEq2")
{
    keepOnPreset.add ("analyzer");
    for (auto& d : dynGain) d.store (0);
    #include "presets.inc"
}

void VocalEqProcessor::design (zf::Biquad& b, int type, double fs, double f, double g, double q)
{
    switch (type)
    {
        case bell:      if (std::abs (g) < 0.01) b.setPassthrough(); else b.setPeak (fs, f, g, q); break;
        case lowShelf:  b.setLowShelf (fs, f, g, juce::jlimit (0.3, 2.0, q)); break;
        case highShelf: b.setHighShelf (fs, f, g, juce::jlimit (0.3, 2.0, q)); break;
        case highPass:  b.setHighPass (fs, f, q); break;
        case lowPass:   b.setLowPass (fs, f, q); break;
        case notch:     b.setNotch (fs, f, q); break;
        default:        b.setBandPass (fs, f, q); break;
    }
}

void VocalEqProcessor::prepareToPlay (double sampleRate, int)
{
    fs = sampleRate;
    for (int b = 0; b < NB; ++b) { for (auto& ch : flt[b]) for (auto& s : ch) s.reset(); side[b].reset(); env[b] = 0; dynNow[b] = 0; for (auto& v : last[b]) v = -999; }
    for (int c = 0; c < 2; ++c) { airHp[c].reset(); ironLo[c].reset(); tapeLp[c].reset(); dc[c].prepare (fs); }
    lastPush = -1;
}

void VocalEqProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals nd;
    const int nch = juce::jmin (2, buffer.getNumChannels()), n = buffer.getNumSamples();
    if (n == 0 || nch == 0) return;
    const float inG = dbToGain (val ("input")), outG = dbToGain (val ("output"));
    buffer.applyGain (inG);
    tapIn.pushBlock (buffer, nch, n);
    float pin = 0; for (int c = 0; c < nch; ++c) pin = juce::jmax (pin, buffer.getMagnitude (c, 0, n));
    mIn.pushMax (gainToDb (pin));

    struct BandCfg { bool on, dyn; int type, stages, ch; float f, g, q, thr, range, atk, rel; };
    BandCfg cfg[NB];
    for (int b = 0; b < NB; ++b)
    {
        auto& c = cfg[b];
        c.on = on (bid (b, "On")); c.type = idx (bid (b, "Type")); c.ch = idx (bid (b, "Ch"));
        c.f = val (bid (b, "Freq")); c.g = val (bid (b, "Gain")); c.q = val (bid (b, "Q"));
        c.stages = (c.type == highPass || c.type == lowPass) ? (idx (bid (b, "Slope")) == 0 ? 1 : idx (bid (b, "Slope")) == 1 ? 2 : 4) : 1;
        c.dyn = on (bid (b, "Dyn")) && (c.type == bell || c.type == lowShelf || c.type == highShelf);
        c.thr = val (bid (b, "Thr")); c.range = val (bid (b, "Range"));
        c.atk = coefMs (val (bid (b, "Atk")), fs); c.rel = coefMs (val (bid (b, "Rel")), fs);
        // los filtros estaticos solo se recalculan si algo cambio
        const float now[7] = { (float) c.type, c.f, c.g, c.q, (float) c.stages, c.on ? 1.0f : 0.0f, (float) c.dyn };
        bool changed = false; for (int k = 0; k < 7; ++k) if (now[k] != last[b][k]) { changed = true; last[b][k] = now[k]; }
        if (changed && ! c.dyn)
            for (int ch = 0; ch < 2; ++ch)
                for (int s = 0; s < c.stages; ++s)
                    design (flt[b][ch][s], c.type, fs, c.f, c.g, c.stages > 1 && s < c.stages - 1 ? 0.7071 : (c.type == highPass || c.type == lowPass) && c.stages > 1 ? 0.7071 : c.q);
        if (changed) side[b].setBandPass (fs, c.f, juce::jmax (0.7, (double) c.q));
        if (! c.dyn) dynNow[b] = 0;
    }

    float* L = buffer.getWritePointer (0);
    float* R = nch > 1 ? buffer.getWritePointer (1) : nullptr;
    for (int s = 0; s < n; ++s)
    {
        float l = L[s], r = R ? R[s] : L[s];
        const bool refresh = (counter++ & 15) == 0;
        for (int b = 0; b < NB; ++b)
        {
            const auto& c = cfg[b];
            if (! c.on) continue;
            // dominio de la banda
            float a, bb;   // a/bb = los dos canales donde se aplica
            const float m = (l + r) * 0.5f, sd = (l - r) * 0.5f;
            if (c.ch == 1) { a = m; bb = 0; } else if (c.ch == 2) { a = sd; bb = 0; } else if (c.ch == 3) { a = l; bb = 0; } else if (c.ch == 4) { a = r; bb = 0; } else { a = l; bb = r; }
            if (c.dyn)
            {
                const float det = std::abs (side[b].process (c.ch == 0 ? (l + r) * 0.5f : a));
                env[b] = det > env[b] ? det + c.atk * (env[b] - det) : det + c.rel * (env[b] - det);
                const float over = juce::jmax (0.0f, gainToDb (env[b] + 1e-9f) - c.thr);
                const float target = c.range < 0 ? juce::jmax (c.range, -over * 0.6f) : juce::jmin (c.range, over * 0.6f);
                dynNow[b] = target;
                if (refresh) for (int ch = 0; ch < 2; ++ch) design (flt[b][ch][0], c.type, fs, c.f, c.g + dynNow[b], c.q);
            }
            for (int st = 0; st < c.stages; ++st) a = flt[b][0][st].process (a);
            if (c.ch == 0) for (int st = 0; st < c.stages; ++st) bb = flt[b][1][st].process (bb);
            if (c.ch == 0) { l = a; r = bb; }
            else if (c.ch == 1) { l = a + sd; r = a - sd; }
            else if (c.ch == 2) { l = m + a; r = m - a; }
            else if (c.ch == 3) l = a;
            else r = a;
        }
        L[s] = l; if (R) R[s] = r;
    }
    for (int b = 0; b < NB; ++b) dynGain[b].store (dynNow[b]);

    // ---- PUSH: color y aire
    if (on ("pushOn"))
    {
        const int chr = idx ("pushChar");
        const float amt = val ("push") * 0.01f, air = val ("air") * 0.01f, pm = val ("pushMix") * 0.01f;
        const float drive = 1.0f + amt * (chr == 2 ? 5.0f : 7.0f);
        if (lastPush != (float) chr)
        {
            for (int c = 0; c < 2; ++c) { airHp[c].setHighPass (fs, 6500.0, 0.7); ironLo[c].setLowShelf (fs, 90.0, 2.5, 0.7); tapeLp[c].setHighShelf (fs, 12000.0, -2.0, 0.7); }
            lastPush = (float) chr;
        }
        for (int c = 0; c < nch; ++c)
        {
            float* d = buffer.getWritePointer (c);
            for (int s = 0; s < n; ++s)
            {
                const float x = d[s];
                float y = x * drive;
                switch (chr)
                {
                    case 0:  y = std::tanh (y + 0.15f * y * y) ; break;                                  // TUBE: pares, calido
                    case 1:  y = tapeLp[c].process (std::tanh (y * 0.8f) * 1.1f); break;               // TAPE: suave, redondea agudos
                    case 2:  y = y / (1.0f + std::abs (y)) * 1.4f + 0.05f * std::sin (y * 2.0f); break; // CONSOLE: impares, mas mordida
                    default: y = std::tanh (ironLo[c].process (y) * 1.1f); break;                       // IRON: transformador, mas cuerpo
                }
                y = dc[c].process (y) / std::pow (drive, 0.72f);
                // aire: armonicos solo arriba de 6.5 kHz
                const float hi = airHp[c].process (x);
                y += std::tanh (hi * 4.0f) * air * 0.35f;
                d[s] = x + (y - x) * pm;
            }
        }
    }
    buffer.applyGain (outG);
    for (int c = nch; c < buffer.getNumChannels(); ++c) buffer.clear (c, 0, n);
    tapOut.pushBlock (buffer, nch, n);
    float pout = 0; for (int c = 0; c < nch; ++c) pout = juce::jmax (pout, buffer.getMagnitude (c, 0, n));
    mOut.pushMax (gainToDb (pout));
}

juce::AudioProcessorEditor* VocalEqProcessor::createEditor()
{
    zfc::setTheme (zfc::steelTheme);
    zfc::bg = juce::Colour (0xff070707); zfc::panel = juce::Colour (0xff0e0e0e);
    zfc::accent = juce::Colour (0xfff2f2f2); zfc::onFill = juce::Colour (0xfff2f2f2); zfc::onText = juce::Colour (0xff0a0a0a);
    return new VocalEqEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new VocalEqProcessor(); }
