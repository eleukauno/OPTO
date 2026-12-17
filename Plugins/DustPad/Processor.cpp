#include "Processor.h"
#include "Editor.h"

using namespace zf;

Layout DustPadProcessor::layout()
{
    Layout l;
    l.add (pChoice ("wave",   "Wave",     { "SAW", "SQUARE", "SOFT", "STRINGS" }, 0));
    l.add (pFloat ("detune",  "Detune",   { 0.0f, 50.0f, 0.1f }, 12.0f, "ct", 1));
    l.add (pFloat ("sub",     "Sub",      { 0.0f, 100.0f, 1.0f }, 25.0f, "%", 0));
    l.add (pFloat ("attack",  "Attack",   rangeSkew (0.005f, 6.0f, 0.8f), 0.9f, "s", 2));
    l.add (pFloat ("release", "Release",  rangeSkew (0.05f, 10.0f, 1.5f), 2.0f, "s", 2));
    l.add (pFloat ("cutoff",  "Cutoff",   rangeSkew (100.0f, 12000.0f, 1500.0f), 1400.0f, "Hz", 0));
    l.add (pFloat ("reso",    "Resonance",{ 0.5f, 6.0f, 0.01f }, 0.9f, "", 2));
    l.add (pFloat ("breath",  "Filter Breath", { 0.0f, 100.0f, 1.0f }, 25.0f, "%", 0));
    l.add (pFloat ("wow",     "Wow",      { 0.0f, 100.0f, 1.0f }, 35.0f, "%", 0));
    l.add (pFloat ("flutter", "Flutter",  { 0.0f, 100.0f, 1.0f }, 15.0f, "%", 0));
    l.add (pFloat ("hiss",    "Hiss",     { 0.0f, 100.0f, 1.0f }, 25.0f, "%", 0));
    l.add (pFloat ("tape",    "Tape Drive",{ 0.0f, 100.0f, 1.0f }, 30.0f, "%", 0));
    l.add (pFloat ("width",   "Width",    { 0.0f, 100.0f, 1.0f }, 70.0f, "%", 0));
    l.add (pFloat ("reverb",  "Reverb",   { 0.0f, 100.0f, 1.0f }, 35.0f, "%", 0));
    l.add (pChoice ("octave", "Octave",   { "-2", "-1", "0", "+1" }, 2));
    l.add (pFloat ("volume",  "Volume",   { -24.0f, 6.0f, 0.1f }, -8.0f, "dB"));
    return l;
}

DustPadProcessor::DustPadProcessor()
    : SynthBase (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true), layout(), "DustPad")
{
    factory = {
        { "Drumless", "Pad De Cinta Vieja",     { } },
        { "Drumless", "Soul Polvoriento",       { { "wave", 3 }, { "cutoff", 1800 }, { "wow", 45 }, { "hiss", 35 } } },
        { "Drumless", "Oscuro Y Lento",         { { "cutoff", 600 }, { "attack", 2.5f }, { "release", 4 }, { "reverb", 55 } } },
        { "Drumless", "Pecera",                 { { "cutoff", 450 }, { "breath", 60 }, { "wow", 60 }, { "reverb", 50 } } },
        { "Drumless", "Calido Analogico",       { { "wave", 2 }, { "cutoff", 2200 }, { "tape", 45 }, { "hiss", 15 } } },
        { "Drumless", "Cuerdas De Sample",      { { "wave", 3 }, { "detune", 20 }, { "cutoff", 2600 }, { "wow", 30 } } },
        { "Drumless", "Fantasma",               { { "wave", 2 }, { "attack", 3 }, { "release", 6 }, { "cutoff", 900 }, { "reverb", 80 } } },
        { "Drumless", "Grueso Con Sub",         { { "sub", 70 }, { "cutoff", 1000 }, { "octave", 1 } } },
        { "Lo-Fi", "Lo-Fi Clasico",             { { "wow", 50 }, { "flutter", 30 }, { "hiss", 45 }, { "cutoff", 1200 } } },
        { "Lo-Fi", "Cassette Gastado",          { { "wow", 80 }, { "flutter", 60 }, { "hiss", 60 }, { "tape", 60 }, { "cutoff", 900 } } },
        { "Lo-Fi", "Vinilo Y Nubes",            { { "wave", 2 }, { "hiss", 70 }, { "reverb", 60 }, { "cutoff", 1500 } } },
        { "Lo-Fi", "Pad Para Estudiar",         { { "wave", 2 }, { "cutoff", 1600 }, { "wow", 30 }, { "reverb", 45 }, { "volume", -10 } } },
        { "Lo-Fi", "Chill Cuadrado",            { { "wave", 1 }, { "cutoff", 1100 }, { "detune", 8 }, { "wow", 35 } } },
        { "Lo-Fi", "Sucio Saturado",            { { "tape", 85 }, { "hiss", 40 }, { "cutoff", 1800 } } },
        { "Lo-Fi", "Bajo El Agua",              { { "cutoff", 350 }, { "breath", 80 }, { "wow", 70 }, { "reverb", 40 } } },
        { "Ambient", "Amanecer Lento",          { { "wave", 3 }, { "attack", 4 }, { "release", 7 }, { "reverb", 75 }, { "cutoff", 2500 } } },
        { "Ambient", "Nube Ancha",              { { "detune", 30 }, { "width", 100 }, { "reverb", 70 }, { "cutoff", 2000 } } },
        { "Ambient", "Infinito",                { { "attack", 5 }, { "release", 9 }, { "reverb", 90 }, { "cutoff", 1300 } } },
        { "Ambient", "Respiracion",             { { "breath", 100 }, { "cutoff", 1200 }, { "reso", 2 } } },
        { "Ambient", "Brillo Polvoriento",      { { "cutoff", 6000 }, { "hiss", 50 }, { "reverb", 60 } } },
        { "Oscuros", "Sotano",                  { { "cutoff", 300 }, { "sub", 60 }, { "octave", 1 }, { "reverb", 40 } } },
        { "Oscuros", "Niebla",                  { { "wave", 2 }, { "cutoff", 500 }, { "hiss", 50 }, { "reverb", 70 } } },
        { "Oscuros", "Drone Grave",             { { "octave", 0 }, { "sub", 80 }, { "cutoff", 400 }, { "attack", 3 } } },
        { "Oscuros", "Resonante Oscuro",        { { "cutoff", 700 }, { "reso", 4 }, { "breath", 40 } } },
        { "Oscuros", "Tension",                 { { "wave", 1 }, { "detune", 40 }, { "cutoff", 800 }, { "wow", 50 } } },
        { "Simples", "Pad Limpio",              { { "wow", 0 }, { "flutter", 0 }, { "hiss", 0 }, { "tape", 0 }, { "cutoff", 3000 } } },
        { "Simples", "Pad Rapido",              { { "attack", 0.05f }, { "release", 0.6f }, { "cutoff", 2400 } } },
        { "Simples", "Pad Agudo",               { { "octave", 3 }, { "cutoff", 4000 }, { "reverb", 50 } } },
        { "Simples", "Pad Mono Centrado",       { { "width", 0 }, { "detune", 6 } } },
        { "Simples", "Cuerdas Calidas",         { { "wave", 3 }, { "cutoff", 2000 }, { "tape", 25 } } },
    };
}

void DustPadProcessor::prepareToPlay (double sampleRate, int)
{
    fs = sampleRate;
    for (auto& x : v) x = Voice();
    for (int c = 0; c < 2; ++c) { dl[c].assign ((size_t) (fs * 0.05), 0.0f); hissF[c].reset(); }
    dw = 0;
    verb.prepare ({ fs, 4096, 2 }); verb.reset();
}

void DustPadProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd;
    const int n = buffer.getNumSamples(), nch = juce::jmin (2, buffer.getNumChannels());
    buffer.clear();
    if (n == 0 || nch == 0) return;
    const int wave = idx ("wave");
    const float det = val ("detune"), sub = val ("sub") * 0.01f;
    const float atkInc = 1.0f / (val ("attack") * (float) fs);
    const float relK = std::exp (-1.0f / (val ("release") * (float) fs / 4.6f));
    const float cutoff = val ("cutoff"), reso = val ("reso"), breath = val ("breath") * 0.01f;
    const float wow = val ("wow") * 0.01f, flut = val ("flutter") * 0.01f, hiss = val ("hiss") * 0.01f, tape = val ("tape") * 0.01f;
    const float width = val ("width") * 0.01f;
    const float oct = (float) (idx ("octave") - 2) * 12.0f;
    const float volG = dbToGain (val ("volume"));
    juce::dsp::Reverb::Parameters rp; rp.roomSize = 0.85f; rp.damping = 0.7f; rp.width = 1.0f;
    rp.wetLevel = val ("reverb") * 0.01f * 0.7f; rp.dryLevel = 1.0f; verb.setParameters (rp);
    for (int c = 0; c < 2; ++c) hissF[c].set (fs, 5000.0, 0.5f);
    const int dlen = (int) dl[0].size();
    const float detR = std::pow (2.0f, det / 1200.0f);

    auto it = midi.cbegin();
    for (int s = 0; s < n; ++s)
    {
        while (it != midi.cend() && (*it).samplePosition <= s)
        {
            const auto m = (*it).getMessage();
            if (m.isNoteOn())
            {
                int b = 0; juce::uint32 old = 0xffffffff;
                for (int i = 0; i < NV; ++i) { if (v[i].note < 0) { b = i; break; } if (v[i].age < old) { old = v[i].age; b = i; } }
                v[b] = Voice(); v[b].note = m.getNoteNumber(); v[b].vel = m.getFloatVelocity(); v[b].age = ++counter;
                for (int k = 0; k < 4; ++k) v[b].ph[k] = (float) ((counter * 0.37 + k * 0.29) - std::floor (counter * 0.37 + k * 0.29));
            }
            else if (m.isNoteOff()) { for (auto& x : v) if (x.note == m.getNoteNumber()) x.rel = true; }
            else if (m.isAllNotesOff()) for (auto& x : v) x.rel = true;
            ++it;
        }
        lfoPh += (float) (0.13 / fs); if (lfoPh >= 1) lfoPh -= 1;
        const float br = 1.0f + breath * 1.2f * std::sin (lfoPh * juce::MathConstants<float>::twoPi);
        if ((s & 31) == 0)
            for (auto& x : v) if (x.note >= 0) { x.f[0].set (fs, cutoff * br * (0.6f + 0.6f * x.vel), reso); x.f[1].set (fs, cutoff * br * (0.6f + 0.6f * x.vel) * 1.03f, reso); }
        float L = 0, R = 0;
        for (auto& x : v)
        {
            if (x.note < 0) continue;
            if (! x.rel) { if (x.attacking) { x.env += atkInc; if (x.env >= 1) { x.env = 1; x.attacking = false; } } }
            else { x.env *= relK; if (x.env < 1e-5f) { x.note = -1; continue; } }
            const float f = midiHz ((float) x.note + oct);
            const float dt = f / (float) fs;
            float o[3];
            const float dts[3] = { dt, dt * detR, dt / detR };
            for (int k = 0; k < 3; ++k)
            {
                float& ph = x.ph[k];
                switch (wave)
                {
                    case 1: { float a = sawBlep (ph, dts[k]); float p2 = ph + 0.5f; if (p2 >= 1) p2 -= 1; o[k] = (a - (2.0f * p2 - 1.0f)) * 0.5f; break; }
                    case 2: { ph += dts[k]; if (ph >= 1) ph -= 1; o[k] = std::sin (ph * juce::MathConstants<float>::twoPi) * 0.8f + std::sin (ph * 2 * juce::MathConstants<float>::twoPi) * 0.2f; break; }
                    default: o[k] = sawBlep (ph, dts[k]); break;
                }
            }
            x.ph[3] += dt * 0.5f; if (x.ph[3] >= 1) x.ph[3] -= 1;
            const float subO = std::sin (x.ph[3] * juce::MathConstants<float>::twoPi) * sub;
            float l = o[0] * 0.6f + o[1] * (0.5f + 0.4f * width) + o[2] * (0.5f - 0.4f * width) + subO;
            float r = o[0] * 0.6f + o[2] * (0.5f + 0.4f * width) + o[1] * (0.5f - 0.4f * width) + subO;
            if (wave == 3) { l *= 0.8f; r *= 0.8f; }
            l = x.f[0].lp (l); r = x.f[1].lp (r);
            const float g = x.env * (0.5f + 0.5f * x.vel) * 0.22f;
            L += l * g; R += r * g;
        }
        // cinta: saturacion, wow/flutter, hiss
        if (tape > 0) { const float d = 1.0f + tape * 3.0f; L = std::tanh (L * d) / d * 1.3f; R = std::tanh (R * d) / d * 1.3f; }
        wowPh += (float) (0.5 / fs); if (wowPh >= 1) wowPh -= 1;
        flutPh += (float) (6.5 / fs); if (flutPh >= 1) flutPh -= 1;
        const float mod = (std::sin (wowPh * juce::MathConstants<float>::twoPi) * wow * 0.004f + std::sin (flutPh * juce::MathConstants<float>::twoPi) * flut * 0.0005f) * (float) fs;
        float io[2] = { L, R };
        for (int c = 0; c < 2; ++c)
        {
            dl[c][(size_t) dw] = io[c];
            float rp2 = (float) dw - (float) (fs * 0.02) - mod; while (rp2 < 0) rp2 += (float) dlen; if (rp2 >= (float) dlen) rp2 -= (float) dlen;
            const int i0 = (int) rp2; const float fr = rp2 - (float) i0;
            io[c] = dl[c][(size_t) i0] * (1 - fr) + dl[c][(size_t) ((i0 + 1) % dlen)] * fr;
            io[c] += hissF[c].lp (nz.next()) * hiss * 0.02f;
        }
        dw = (dw + 1) % dlen;
        buffer.setSample (0, s, io[0] * volG);
        if (nch > 1) buffer.setSample (1, s, io[1] * volG);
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

juce::AudioProcessorEditor* DustPadProcessor::createEditor()
{
    zfc::setTheme (zfc::rackTheme);
    zfc::tagTitles = true;
    zfc::grime = true;
    return new DustPadEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new DustPadProcessor(); }
