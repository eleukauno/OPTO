#include "Processor.h"
#include "Editor.h"

using namespace zf;

Layout ReeseBassProcessor::layout()
{
    Layout l;
    l.add (pChoice ("voices", "Voices",    { "2", "3", "5", "7" }, 1));
    l.add (pFloat ("detune",  "Detune",    { 0.0f, 60.0f, 0.1f }, 18.0f, "ct", 1));
    l.add (pFloat ("move",    "Movement",  { 0.0f, 100.0f, 1.0f }, 35.0f, "%", 0));
    l.add (pFloat ("moveRate","Move Rate", rangeSkew (0.05f, 8.0f, 0.6f), 0.4f, "Hz", 2));
    l.add (pFloat ("width",   "Width",     { 0.0f, 100.0f, 1.0f }, 60.0f, "%", 0));
    l.add (pFloat ("sub",     "Sub",       { 0.0f, 100.0f, 1.0f }, 55.0f, "%", 0));
    l.add (pChoice ("subOct", "Sub Octave",{ "0", "-1" }, 1));
    l.add (pFloat ("cutoff",  "Cutoff",    rangeSkew (40.0f, 12000.0f, 800.0f), 650.0f, "Hz", 0));
    l.add (pFloat ("reso",    "Resonance", { 0.5f, 6.0f, 0.01f }, 1.0f, "", 2));
    l.add (pFloat ("envAmt",  "Filter Env",{ 0.0f, 100.0f, 1.0f }, 30.0f, "%", 0));
    l.add (pFloat ("fDecay",  "Env Decay", rangeSkew (0.02f, 3.0f, 0.3f), 0.35f, "s", 2));
    l.add (pFloat ("drive",   "Drive",     { 0.0f, 100.0f, 1.0f }, 30.0f, "%", 0));
    l.add (pChoice ("dType",  "Dist Type", { "WARM", "HARD", "FOLD" }, 0));
    l.add (pFloat ("glide",   "Glide",     rangeSkew (0.0f, 600.0f, 80.0f), 40.0f, "ms", 0));
    l.add (pFloat ("attack",  "Attack",    rangeSkew (0.001f, 1.0f, 0.05f), 0.004f, "s", 3));
    l.add (pFloat ("release", "Release",   rangeSkew (0.01f, 2.0f, 0.2f), 0.12f, "s", 2));
    l.add (pChoice ("octave", "Octave",    { "-2", "-1", "0", "+1" }, 2));
    l.add (pFloat ("volume",  "Volume",    { -24.0f, 6.0f, 0.1f }, -6.0f, "dB"));
    return l;
}

ReeseBassProcessor::ReeseBassProcessor()
    : SynthBase (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true), layout(), "ReeseBass")
{
    #include "presets.inc"
}

void ReeseBassProcessor::prepareToPlay (double sampleRate, int)
{
    fs = sampleRate;
    stack.clear(); gate = false; env = fEnv = 0;
    for (int c = 0; c < 2; ++c) { f1[c].reset(); f2[c].reset(); dc[c].prepare (fs); }
    hpSub.reset();
}

void ReeseBassProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd;
    const int n = buffer.getNumSamples(), nch = juce::jmin (2, buffer.getNumChannels());
    buffer.clear();
    if (n == 0 || nch == 0) return;
    const int nv = idx ("voices") == 0 ? 2 : idx ("voices") == 1 ? 3 : idx ("voices") == 2 ? 5 : 7;
    const float det = val ("detune"), move = val ("move") * 0.01f, moveRate = val ("moveRate"), width = val ("width") * 0.01f;
    const float sub = val ("sub") * 0.01f, subOct = idx ("subOct") == 1 ? 0.5f : 1.0f;
    const float cutoff = val ("cutoff"), reso = val ("reso"), envAmt = val ("envAmt") * 0.01f;
    const float fDecK = std::exp (-1.0f / (val ("fDecay") * (float) fs / 4.6f));
    const float drive = val ("drive") * 0.01f; const int dType = idx ("dType");
    const float glideK = val ("glide") < 1.0f ? 0.0f : std::exp (-1.0f / (val ("glide") * 0.001f * (float) fs / 4.6f));
    const float atkInc = 1.0f / juce::jmax (1.0f, val ("attack") * (float) fs);
    const float relK = std::exp (-1.0f / (val ("release") * (float) fs / 4.6f));
    const float oct = (float) (idx ("octave") - 2) * 12.0f;
    const float volG = dbToGain (val ("volume"));

    auto it = midi.cbegin();
    for (int s = 0; s < n; ++s)
    {
        while (it != midi.cend() && (*it).samplePosition <= s)
        {
            const auto m = (*it).getMessage();
            if (m.isNoteOn())
            {
                const bool legato = ! stack.empty();
                stack.push_back (m.getNoteNumber());
                targetNote = (float) m.getNoteNumber();
                if (! legato) { curNote = targetNote; fEnv = 1.0f; vel = m.getFloatVelocity(); }
                gate = true;
            }
            else if (m.isNoteOff())
            {
                stack.erase (std::remove (stack.begin(), stack.end(), m.getNoteNumber()), stack.end());
                if (stack.empty()) gate = false; else targetNote = (float) stack.back();
            }
            else if (m.isAllNotesOff()) { stack.clear(); gate = false; }
            ++it;
        }
        curNote = targetNote + (curNote - targetNote) * glideK;
        env = gate ? juce::jmin (1.0f, env + atkInc) : env * relK;
        fEnv *= fDecK;
        if (env < 1e-6f && ! gate) continue;
        lfoPh += moveRate / (float) fs; if (lfoPh >= 1) lfoPh -= 1;
        const float lfo = std::sin (lfoPh * juce::MathConstants<float>::twoPi);
        const float f = midiHz (curNote + oct);
        float L = 0, R = 0;
        for (int k = 0; k < nv; ++k)
        {
            const float spread = nv == 1 ? 0.0f : (float) k / (nv - 1) * 2.0f - 1.0f;   // -1..1
            const float cents = spread * det * (1.0f + move * 0.6f * lfo * (k & 1 ? 1.0f : -1.0f));
            const float dt = f * std::pow (2.0f, cents / 1200.0f) / (float) fs;
            const float o = sawBlep (ph[k], dt);
            const float pan = spread * width;
            L += o * (1.0f - pan) * 0.5f; R += o * (1.0f + pan) * 0.5f;
        }
        L /= std::sqrt ((float) nv); R /= std::sqrt ((float) nv);
        // filtro con envolvente (y un poco de movimiento)
        if ((s & 15) == 0)
        {
            const float fc = cutoff * std::pow (2.0f, envAmt * 5.0f * fEnv * vel + move * 0.4f * lfo);
            for (int c = 0; c < 2; ++c) { f1[c].set (fs, fc, reso); f2[c].set (fs, fc, 0.6f); }
        }
        L = f2[0].lp (f1[0].lp (L)); R = f2[1].lp (f1[1].lp (R));
        // distorsion
        if (drive > 0)
        {
            const float d = 1.0f + drive * 8.0f;
            auto dist = [&] (float x)
            {
                x *= d;
                if (dType == 1) x = juce::jlimit (-1.0f, 1.0f, x) * 0.9f + std::tanh (x) * 0.1f;
                else if (dType == 2) x = std::sin (x * 0.8f);
                else x = std::tanh (x);
                return x / (1.0f + drive * 1.5f) * 1.6f;
            };
            L = dc[0].process (dist (L)); R = dc[1].process (dist (R));
        }
        // sub limpio en el centro
        subPh += f * subOct / (float) fs; if (subPh >= 1) subPh -= 1;
        const float sb = std::sin (subPh * juce::MathConstants<float>::twoPi) * sub * 0.7f;
        const float g = env * (0.6f + 0.4f * vel) * volG;
        buffer.setSample (0, s, (L + sb) * g);
        if (nch > 1) buffer.setSample (1, s, (R + sb) * g);
    }
    // limitador de seguridad: nunca pasa de 0 dBFS aunque se apilen muchas notas
    for (int c = 0; c < nch; ++c)
    {
        auto* d = buffer.getWritePointer (c);
        for (int i = 0; i < n; ++i) { const float x = d[i]; d[i] = std::abs (x) < 0.8f ? x : std::copysign (0.8f + 0.2f * std::tanh ((std::abs (x) - 0.8f) / 0.2f), x); }
    }
    float pout = 0;
    for (int c = 0; c < nch; ++c) pout = juce::jmax (pout, buffer.getMagnitude (c, 0, n));
    mOut.pushMax (gainToDb (pout));
}

juce::AudioProcessorEditor* ReeseBassProcessor::createEditor()
{
    zfc::setTheme (zfc::spaceTheme);
    zfc::tagTitles = true;
    zfc::grime = true;
    return new ReeseBassEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ReeseBassProcessor(); }
