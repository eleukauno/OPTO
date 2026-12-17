#include "Processor.h"
#include "Editor.h"

using namespace zf;

Layout VintageKeysProcessor::layout()
{
    Layout l;
    l.add (pChoice ("engine",  "Engine",    { "TINE EP", "REED EP", "ORGAN", "CLAV" }, 0));
    l.add (pFloat ("tone",     "Tone",      { 0.0f, 100.0f, 1.0f }, 55.0f, "%", 0));
    l.add (pFloat ("bell",     "Bell / Bark", { 0.0f, 100.0f, 1.0f }, 40.0f, "%", 0));
    l.add (pFloat ("dLow",     "Drawbar Low", { 0.0f, 8.0f, 0.1f }, 8.0f, "", 1));
    l.add (pFloat ("dMid",     "Drawbar Mid", { 0.0f, 8.0f, 0.1f }, 4.0f, "", 1));
    l.add (pFloat ("dHigh",    "Drawbar High",{ 0.0f, 8.0f, 0.1f }, 0.0f, "", 1));
    l.add (pFloat ("perc",     "Percussion",{ 0.0f, 100.0f, 1.0f }, 0.0f, "%", 0));
    l.add (pFloat ("decay",    "Decay",     rangeSkew (0.2f, 12.0f, 2.5f), 3.5f, "s", 1));
    l.add (pFloat ("release",  "Release",   rangeSkew (0.02f, 3.0f, 0.3f), 0.25f, "s", 2));
    l.add (pFloat ("tremRate", "Trem Rate", rangeSkew (0.5f, 9.0f, 4.0f), 4.5f, "Hz", 1));
    l.add (pFloat ("trem",     "Tremolo",   { 0.0f, 100.0f, 1.0f }, 30.0f, "%", 0));
    l.add (pBool  ("panTrem",  "Stereo Trem", true));
    l.add (pFloat ("chorus",   "Chorus / Leslie", { 0.0f, 100.0f, 1.0f }, 15.0f, "%", 0));
    l.add (pFloat ("drive",    "Drive",     { 0.0f, 100.0f, 1.0f }, 20.0f, "%", 0));
    l.add (pFloat ("dirt",     "Dirt",      { 0.0f, 100.0f, 1.0f }, 25.0f, "%", 0));
    l.add (pFloat ("wow",      "Tape Wow",  { 0.0f, 100.0f, 1.0f }, 15.0f, "%", 0));
    l.add (pFloat ("reverb",   "Reverb",    { 0.0f, 100.0f, 1.0f }, 20.0f, "%", 0));
    l.add (pFloat ("velSens",  "Velocity",  { 0.0f, 100.0f, 1.0f }, 70.0f, "%", 0));
    l.add (pChoice ("octave",  "Octave",    { "-2", "-1", "0", "+1" }, 2));
    l.add (pFloat ("volume",   "Volume",    { -24.0f, 6.0f, 0.1f }, -6.0f, "dB"));
    return l;
}

VintageKeysProcessor::VintageKeysProcessor()
    : SynthBase (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true), layout(), "VintageKeys")
{
    #include "presets.inc"
}

void VintageKeysProcessor::prepareToPlay (double sampleRate, int)
{
    fs = sampleRate;
    for (auto& x : v) x = Voice();
    for (int c = 0; c < 2; ++c) { chor[c].assign ((size_t) (fs * 0.03), 0.0f); tone[c].reset(); ageLp[c].reset(); }
    cw = 0;
    verb.prepare ({ fs, 4096, 2 }); verb.reset();
    for (auto& h : held) h = false;
    sustain = false;
}

void VintageKeysProcessor::noteOn (int note, float vel)
{
    int best = 0; juce::uint32 oldest = 0xffffffff;
    for (int i = 0; i < NV; ++i)
    {
        if (! v[i].on && v[i].env < 1e-4f) { best = i; oldest = 0; break; }
        if (v[i].age < oldest) { oldest = v[i].age; best = i; }
    }
    auto& x = v[best];
    x = Voice();
    x.note = note; x.vel = vel; x.on = true; x.age = ++counter;
    x.env = 1.0f; x.modEnv = 1.0f; x.perc = 1.0f; x.click = 1.0f;
}

void VintageKeysProcessor::noteOff (int note)
{
    for (auto& x : v) if (x.on && x.note == note) { if (sustain) held[note] = true; else x.releasing = true; x.on = sustain; }
}

void VintageKeysProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd;
    const int n = buffer.getNumSamples(), nch = juce::jmin (2, buffer.getNumChannels());
    buffer.clear();
    if (n == 0 || nch == 0) return;
    const int engine = idx ("engine");
    const float toneV = val ("tone") * 0.01f, bell = val ("bell") * 0.01f;
    const float dL = val ("dLow") / 8.0f, dM = val ("dMid") / 8.0f, dH = val ("dHigh") / 8.0f, perc = val ("perc") * 0.01f;
    const float decK = std::exp (-1.0f / (val ("decay") * (float) fs / 4.6f));
    const float relK = std::exp (-1.0f / (val ("release") * (float) fs / 4.6f));
    const float trem = val ("trem") * 0.01f, tremRate = val ("tremRate");
    const bool panTrem = on ("panTrem");
    const float chorus = val ("chorus") * 0.01f, drive = val ("drive") * 0.01f, dirt = val ("dirt") * 0.01f, wow = val ("wow") * 0.01f;
    const float velS = val ("velSens") * 0.01f;
    const float oct = (float) (idx ("octave") - 2) * 12.0f;
    const float volG = dbToGain (val ("volume"));
    for (int c = 0; c < 2; ++c)
    {
        tone[c].set (fs, 900.0 * std::pow (16.0, (double) toneV), 0.6f);
        ageLp[c].set (fs, 16000.0 * std::pow (0.25, (double) dirt), 0.6f);
    }
    juce::dsp::Reverb::Parameters rp; rp.roomSize = 0.7f; rp.damping = 0.6f; rp.width = 1.0f;
    rp.wetLevel = val ("reverb") * 0.01f * 0.6f; rp.dryLevel = 1.0f; verb.setParameters (rp);
    const float modDec = std::exp (-1.0f / (0.25f * (float) fs));
    const float percDec = std::exp (-1.0f / (0.18f * (float) fs));
    const float clickDec = std::exp (-1.0f / (0.004f * (float) fs));
    // organo: 9 tiradores (16', 5 1/3, 8', 4', 2 2/3, 2', 1 3/5, 1 1/3, 1')
    const float ratios[9] = { 0.5f, 1.5f, 1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f, 8.0f };
    const float bars[9] = { dL, dM * 0.7f, dL, dM, dM * 0.8f, dH, dH * 0.8f, dH * 0.7f, dH * 0.9f };
    const int clen = (int) chor[0].size();

    auto it = midi.cbegin();
    for (int s = 0; s < n; ++s)
    {
        while (it != midi.cend() && (*it).samplePosition <= s)
        {
            const auto m = (*it).getMessage();
            if (m.isNoteOn()) noteOn (m.getNoteNumber(), m.getFloatVelocity());
            else if (m.isNoteOff()) noteOff (m.getNoteNumber());
            else if (m.isSustainPedalOn()) sustain = true;
            else if (m.isSustainPedalOff())
            {
                sustain = false;
                for (auto& x : v) if (held[juce::jlimit (0, 127, x.note)] || ! x.on) x.releasing = x.releasing || held[juce::jlimit (0, 127, x.note)];
                for (auto& h : held) h = false;
            }
            else if (m.isAllNotesOff()) for (auto& x : v) x.releasing = true;
            ++it;
        }
        wowPh += (float) (0.6 / fs); if (wowPh >= 1) wowPh -= 1;
        const float wowM = 1.0f + std::sin (wowPh * juce::MathConstants<float>::twoPi) * wow * 0.004f;
        float mono = 0;
        for (auto& x : v)
        {
            if (x.note < 0 || x.env < 1e-5f) continue;
            const float f = midiHz ((float) x.note + oct) * wowM;
            const float vg = 1.0f - velS + velS * x.vel;
            const float dt = f / (float) fs;
            float y = 0;
            if (engine == 0 || engine == 1)
            {
                // FM: el modulador marca el "ataque de campana"; el reed ladra mas y tiene armonicos impares
                const float idxM = (engine == 0 ? 1.2f + bell * 3.0f : 0.8f + bell * 2.2f) * x.modEnv * (0.4f + 0.8f * x.vel);
                x.mph += dt * (engine == 0 ? 1.0f : 1.0f); if (x.mph >= 1) x.mph -= 1;
                const float mod = std::sin (x.mph * juce::MathConstants<float>::twoPi) * idxM;
                x.ph[0] += dt; if (x.ph[0] >= 1) x.ph[0] -= 1;
                y = std::sin (x.ph[0] * juce::MathConstants<float>::twoPi + mod);
                if (engine == 0)
                {
                    x.bph += dt * 14.0f; if (x.bph >= 1) x.bph -= 1;   // "tine"
                    y += std::sin (x.bph * juce::MathConstants<float>::twoPi) * bell * 0.35f * x.click * 6.0f * (x.modEnv * x.modEnv);
                }
                else y = std::tanh (y * (1.5f + bell * 2.5f * x.vel)) * 0.8f;
                x.modEnv *= modDec;
                x.env *= x.releasing ? relK : decK;
            }
            else if (engine == 2)
            {
                for (int h = 0; h < 9; ++h)
                {
                    if (bars[h] <= 0.001f) { x.ph[h] += dt * ratios[h]; continue; }
                    x.ph[h] += dt * ratios[h]; if (x.ph[h] >= 1) x.ph[h] -= 1;
                    y += std::sin (x.ph[h] * juce::MathConstants<float>::twoPi) * bars[h] * 0.35f;
                }
                // percusion (2do armonico) y click de tecla
                x.mph += dt * 3.0f; if (x.mph >= 1) x.mph -= 1;
                y += std::sin (x.mph * juce::MathConstants<float>::twoPi) * perc * x.perc * 0.6f;
                y += nz.next() * x.click * 0.15f * (0.5f + bell);
                x.perc *= percDec;
                x.env = x.releasing ? x.env * relK : juce::jmin (1.0f, x.env);   // el organo sostiene
            }
            else
            {
                // clavinet: pulso angosto filtrado con caida rapida
                x.ph[0] += dt; if (x.ph[0] >= 1) x.ph[0] -= 1;
                const float pw = 0.12f + 0.3f * (1.0f - bell);
                float pls = (x.ph[0] < pw ? 1.0f : -pw / (1.0f - pw));
                x.clavF.set (fs, juce::jmin (12000.0f, f * (3.0f + 10.0f * x.modEnv * x.vel)), 1.5f + bell * 2.0f);
                y = x.clavF.lp (pls) * 0.8f;
                x.modEnv *= std::exp (-1.0f / (0.08f * (float) fs));
                x.env *= x.releasing ? relK : std::pow (decK, 2.5f);
            }
            x.click *= clickDec;
            mono += y * x.env * vg;
            if (x.releasing && x.env < 1e-5f) x.note = -1;
        }
        mono *= 0.15f;
        // drive + tono + suciedad
        if (drive > 0) { const float d = 1.0f + drive * 5.0f; mono = std::tanh (mono * d) / std::tanh (d) * 0.9f; }
        mono += nz.next() * dirt * 0.004f;
        // tremolo (estereo para EP)
        tremPh += tremRate / (float) fs; if (tremPh >= 1) tremPh -= 1;
        const float tl = std::sin (tremPh * juce::MathConstants<float>::twoPi);
        float l = mono * (1.0f - trem * 0.5f * (1.0f + tl));
        float r = mono * (1.0f - trem * 0.5f * (1.0f + (panTrem ? -tl : tl)));
        // chorus / leslie (delay modulado)
        chorPh += (engine == 2 ? 6.2f : 0.8f) / (float) fs; if (chorPh >= 1) chorPh -= 1;
        float out[2] = { l, r };
        for (int c = 0; c < 2; ++c)
        {
            chor[c][(size_t) cw] = out[c];
            const float d = (float) (fs * 0.006) + std::sin ((chorPh + c * 0.25f) * juce::MathConstants<float>::twoPi) * chorus * (float) (fs * 0.0025);
            float rp2 = (float) cw - d; while (rp2 < 0) rp2 += (float) clen; if (rp2 >= (float) clen) rp2 -= (float) clen;
            const int i0 = (int) rp2; const float fr = rp2 - (float) i0;
            const float ch = chor[c][(size_t) i0] * (1 - fr) + chor[c][(size_t) ((i0 + 1) % clen)] * fr;
            float y = out[c] * (1.0f - chorus * 0.5f) + ch * chorus * 0.7f;
            y = ageLp[c].lp (tone[c].lp (y));
            out[c] = y;
        }
        cw = (cw + 1) % clen;
        buffer.setSample (0, s, out[0] * volG);
        if (nch > 1) buffer.setSample (1, s, out[1] * volG);
    }
    { juce::dsp::AudioBlock<float> b (buffer); auto sb = b.getSubsetChannelBlock (0, (size_t) nch); verb.process (juce::dsp::ProcessContextReplacing<float> (sb)); }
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

juce::AudioProcessorEditor* VintageKeysProcessor::createEditor()
{
    zfc::setTheme (zfc::vintageTheme);
    zfc::realStyle = true;
    zfc::serifUI = true;
    zfc::plate = juce::Colour (0xff3b2a1c);      // nogal oscuro
    zfc::engrave = juce::Colour (0xfff0e2c4);
    zfc::led = juce::Colour (0xffff8a3d);
    return new VintageKeysEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new VintageKeysProcessor(); }
