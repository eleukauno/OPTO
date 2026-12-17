#include "Processor.h"
#include "Editor.h"

using namespace zf;

const juce::StringArray ChordMachineProcessor::chordTypes { "MAJ", "MIN", "7", "MAJ7", "MIN7", "MIN9", "MAJ9", "9", "SUS2", "SUS4", "ADD9", "6", "MIN6", "DIM", "AUG", "MIN11", "13", "POWER" };

Layout ChordMachineProcessor::layout()
{
    Layout l;
    l.add (pChoice ("mode",   "Mode",      { "FIXED", "KEY" }, 1));
    l.add (pChoice ("type",   "Chord",     chordTypes, 4));
    l.add (pChoice ("key",    "Key",       { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }, 9));
    l.add (pChoice ("scale",  "Scale",     { "MAJOR", "MINOR", "DORIAN", "HARM MINOR", "PHRYGIAN" }, 1));
    l.add (pChoice ("ext",    "Extensions",{ "TRIADS", "7THS", "9THS" }, 1));
    l.add (pChoice ("voicing","Voicing",   { "CLOSE", "OPEN", "DROP 2", "SPREAD", "PIANO" }, 4));
    l.add (pChoice ("inv",    "Inversion", { "ROOT", "1ST", "2ND", "3RD" }, 0));
    l.add (pChoice ("oct",    "Octave",    { "-2", "-1", "0", "+1" }, 2));
    l.add (pFloat ("strum",   "Strum",     { 0.0f, 120.0f, 0.1f }, 0.0f, "ms"));
    l.add (pChoice ("sDir",   "Strum Dir", { "UP", "DOWN", "ALTERNATE" }, 0));
    l.add (pFloat ("human",   "Humanize",  { 0.0f, 100.0f, 1.0f }, 15.0f, "%", 0));
    l.add (pBool  ("bassNote","Add Bass",  true));
    l.add (pChoice ("sound",  "Sound",     { "OFF (MIDI ONLY)", "KEYS", "PAD", "PLUCK" }, 1));
    l.add (pFloat ("tone",    "Tone",      { 0.0f, 100.0f, 1.0f }, 50.0f, "%", 0));
    l.add (pFloat ("release", "Release",   rangeSkew (0.02f, 4.0f, 0.4f), 0.6f, "s", 2));
    l.add (pFloat ("reverb",  "Reverb",    { 0.0f, 100.0f, 1.0f }, 25.0f, "%", 0));
    l.add (pFloat ("volume",  "Volume",    { -24.0f, 6.0f, 0.1f }, -8.0f, "dB"));
    return l;
}

ChordMachineProcessor::ChordMachineProcessor()
    : SynthBase (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true), layout(), "ChordMachine")
{
    for (auto& x : lastNotes) x.store (-1);
    factory = {
        { "Soul", "Soul En La Menor",        { } },
        { "Soul", "Neo Soul 9nas",           { { "ext", 2 }, { "voicing", 4 }, { "strum", 12 }, { "human", 25 } } },
        { "Soul", "Gospel Mayor",            { { "scale", 0 }, { "key", 0 }, { "ext", 1 }, { "voicing", 3 }, { "sound", 1 } } },
        { "Soul", "Dorico Funky",            { { "scale", 2 }, { "key", 2 }, { "ext", 1 } } },
        { "Soul", "Rhodes Strum Lento",      { { "strum", 45 }, { "ext", 2 }, { "release", 1.5f } } },
        { "Drumless", "Drumless Oscuro",     { { "scale", 1 }, { "key", 4 }, { "ext", 1 }, { "sound", 2 }, { "tone", 30 }, { "reverb", 45 } } },
        { "Drumless", "Pad De Acordes",      { { "sound", 2 }, { "voicing", 3 }, { "release", 2.5f }, { "reverb", 50 } } },
        { "Drumless", "Frigio Tenso",        { { "scale", 4 }, { "key", 7 }, { "ext", 0 }, { "sound", 2 } } },
        { "Drumless", "Menor Armonica",      { { "scale", 3 }, { "key", 9 }, { "ext", 1 } } },
        { "Trap", "Trap Menor Triadas",      { { "ext", 0 }, { "voicing", 0 }, { "sound", 3 }, { "oct", 3 } } },
        { "Trap", "Trap Pluck Agudo",        { { "ext", 1 }, { "sound", 3 }, { "oct", 3 }, { "release", 0.3f } } },
        { "Trap", "Trap Arpegiado",          { { "ext", 1 }, { "strum", 90 }, { "sDir", 2 }, { "sound", 3 } } },
        { "Trap", "Drill Menor",             { { "key", 6 }, { "ext", 0 }, { "sound", 2 }, { "tone", 35 } } },
        { "Fijos", "Menor 7 Siempre",        { { "mode", 0 }, { "type", 4 } } },
        { "Fijos", "Mayor 7 Siempre",        { { "mode", 0 }, { "type", 3 } } },
        { "Fijos", "Menor 9 Siempre",        { { "mode", 0 }, { "type", 5 }, { "voicing", 4 } } },
        { "Fijos", "Sus 2 Abierto",          { { "mode", 0 }, { "type", 8 }, { "voicing", 1 } } },
        { "Fijos", "Quintas (Power)",        { { "mode", 0 }, { "type", 17 }, { "sound", 2 } } },
        { "Fijos", "Dominante 13",           { { "mode", 0 }, { "type", 16 }, { "voicing", 4 } } },
        { "Fijos", "Menor 11 Jazz",          { { "mode", 0 }, { "type", 15 }, { "voicing", 2 } } },
        { "Jazz", "Jazz Drop 2",             { { "ext", 1 }, { "voicing", 2 }, { "scale", 0 }, { "key", 5 } } },
        { "Jazz", "Jazz 9nas Abiertas",      { { "ext", 2 }, { "voicing", 1 }, { "human", 30 } } },
        { "Jazz", "Bossa Mayor",             { { "scale", 0 }, { "key", 2 }, { "ext", 2 }, { "strum", 20 } } },
        { "Lo-Fi", "Lo-Fi Strum",            { { "ext", 2 }, { "strum", 35 }, { "tone", 35 }, { "human", 40 } } },
        { "Lo-Fi", "Lo-Fi Pad",              { { "ext", 1 }, { "sound", 2 }, { "tone", 30 }, { "release", 2 } } },
        { "Lo-Fi", "Lo-Fi Sin Bajo",         { { "bassNote", 0 }, { "ext", 2 }, { "voicing", 0 } } },
        { "MIDI", "Solo MIDI Piano",         { { "sound", 0 }, { "voicing", 4 } } },
        { "MIDI", "Solo MIDI Cerrado",       { { "sound", 0 }, { "voicing", 0 }, { "bassNote", 0 } } },
        { "MIDI", "Solo MIDI Strum",         { { "sound", 0 }, { "strum", 40 } } },
        { "MIDI", "Solo MIDI Mayor En Do",   { { "sound", 0 }, { "scale", 0 }, { "key", 0 } } },
    };
}

std::vector<int> ChordMachineProcessor::buildChord (int note) const
{
    std::vector<int> iv;
    if (idx ("mode") == 0)
    {
        static const std::vector<int> T[18] = { { 0, 4, 7 }, { 0, 3, 7 }, { 0, 4, 7, 10 }, { 0, 4, 7, 11 }, { 0, 3, 7, 10 }, { 0, 3, 7, 10, 14 },
            { 0, 4, 7, 11, 14 }, { 0, 4, 7, 10, 14 }, { 0, 2, 7 }, { 0, 5, 7 }, { 0, 4, 7, 14 }, { 0, 4, 7, 9 }, { 0, 3, 7, 9 }, { 0, 3, 6 },
            { 0, 4, 8 }, { 0, 3, 7, 10, 14, 17 }, { 0, 4, 7, 10, 14, 21 }, { 0, 7, 12 } };
        iv = T[juce::jlimit (0, 17, idx ("type"))];
    }
    else
    {
        // acordes diatonicos: se apilan terceras dentro de la escala
        static const int S[5][7] = { { 0, 2, 4, 5, 7, 9, 11 }, { 0, 2, 3, 5, 7, 8, 10 }, { 0, 2, 3, 5, 7, 9, 10 }, { 0, 2, 3, 5, 7, 8, 11 }, { 0, 1, 3, 5, 7, 8, 10 } };
        const int* sc = S[idx ("scale")];
        const int key = idx ("key");
        const int rel = ((note - key) % 12 + 12) % 12;
        // grado mas cercano de la escala (las notas de afuera se corren al grado de abajo)
        int deg = 0; for (int d = 0; d < 7; ++d) if (sc[d] <= rel) deg = d;
        const int baseNote = note - (rel - sc[deg]);
        const int count = idx ("ext") == 0 ? 3 : idx ("ext") == 1 ? 4 : 5;
        for (int k = 0; k < count; ++k)
        {
            const int d = deg + k * 2;
            iv.push_back (sc[d % 7] + 12 * (d / 7) - sc[deg]);
        }
        note = baseNote;
    }
    std::vector<int> notes;
    for (int i : iv) notes.push_back (note + i);
    // inversion
    for (int k = 0; k < idx ("inv") && k < (int) notes.size() - 1; ++k) { notes[(size_t) k] += 12; }
    std::sort (notes.begin(), notes.end());
    // voicing
    const int vc = idx ("voicing");
    if (vc == 1 && notes.size() >= 3) notes[1] += 12;                                        // abierto
    if (vc == 2 && notes.size() >= 4) notes[notes.size() - 2] -= 12;                         // drop 2
    if (vc == 3) for (size_t k = 1; k < notes.size(); k += 2) notes[k] += 12;                 // spread
    if (vc == 4 && notes.size() >= 3) { notes[0] -= 12; }                                     // piano: raiz abajo, resto arriba
    if (on ("bassNote")) notes.push_back (note - 12 - (vc == 4 ? 12 : 0) + 0);
    const int oct = (idx ("oct") - 2) * 12;
    for (auto& nn : notes) nn = juce::jlimit (0, 127, nn + oct);
    std::sort (notes.begin(), notes.end());
    notes.erase (std::unique (notes.begin(), notes.end()), notes.end());
    return notes;
}

void ChordMachineProcessor::prepareToPlay (double sampleRate, int)
{
    fs = sampleRate;
    pending.clear(); active.clear();
    for (auto& x : v) x = Voice();
    verb.prepare ({ fs, 4096, 2 }); verb.reset();
}

void ChordMachineProcessor::voiceOn (int note, float vel)
{
    int b = 0; juce::uint32 old = 0xffffffff;
    for (int i = 0; i < NV; ++i) { if (v[i].note < 0) { b = i; break; } if (v[i].age < old) { old = v[i].age; b = i; } }
    v[b] = Voice(); v[b].note = note; v[b].vel = vel; v[b].age = ++counter;
}
void ChordMachineProcessor::voiceOff (int note) { for (auto& x : v) if (x.note == note && ! x.rel) { x.rel = true; break; } }

void ChordMachineProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd;
    const int n = buffer.getNumSamples(), nch = juce::jmin (2, buffer.getNumChannels());
    buffer.clear();
    juce::MidiBuffer out;
    const float strumS = val ("strum") * 0.001f * (float) fs;
    const int sDir = idx ("sDir");
    const float human = val ("human") * 0.01f;
    static bool alt = false;
    for (const auto meta : midi)
    {
        const auto m = meta.getMessage();
        const int pos = meta.samplePosition;
        if (m.isNoteOn())
        {
            auto notes = buildChord (m.getNoteNumber());
            bool down = sDir == 1 || (sDir == 2 && (alt = ! alt));
            if (down) std::reverse (notes.begin(), notes.end());
            lastRoot.store (m.getNoteNumber()); lastCount.store ((int) juce::jmin ((size_t) 8, notes.size()));
            for (size_t k = 0; k < notes.size(); ++k)
            {
                if (k < 8) lastNotes[k].store (notes[k]);
                const float vel = juce::jlimit (0.05f, 1.0f, m.getFloatVelocity() * (1.0f - human * 0.3f * rnd.nextFloat()) * (k == 0 && on ("bassNote") ? 0.9f : 1.0f));
                const int d = (int) (strumS * k + human * 0.012f * fs * rnd.nextFloat());
                pending.push_back ({ notes[k], vel, pos + d, m.getNoteNumber() });
            }
        }
        else if (m.isNoteOff())
        {
            // soltar todo lo que salio de esa tecla (incluso lo que todavia esta en espera)
            pending.erase (std::remove_if (pending.begin(), pending.end(), [&] (const Pending& p) { return p.source == m.getNoteNumber(); }), pending.end());
            for (auto itA = active.begin(); itA != active.end();)
                if (itA->first == m.getNoteNumber()) { out.addEvent (juce::MidiMessage::noteOff (1, itA->second), pos); voiceOff (itA->second); itA = active.erase (itA); }
                else ++itA;
        }
        else if (! m.isNoteOn()) out.addEvent (m, pos);
    }
    // disparar los pendientes de este bloque
    for (auto itP = pending.begin(); itP != pending.end();)
    {
        if (itP->delay < n)
        {
            const int p = juce::jmax (0, itP->delay);
            out.addEvent (juce::MidiMessage::noteOn (1, itP->note, itP->vel), p);
            active.push_back ({ itP->source, itP->note });
            voiceOn (itP->note, itP->vel);
            itP = pending.erase (itP);
        }
        else { itP->delay -= n; ++itP; }
    }
    midi.swapWith (out);

    // sonido propio
    const int sound = idx ("sound");
    if (sound > 0 && nch > 0)
    {
        const float tone = val ("tone") * 0.01f;
        const float relK = std::exp (-1.0f / (val ("release") * (float) fs / 4.6f));
        const float decK = std::exp (-1.0f / ((sound == 3 ? 0.5f : sound == 1 ? 3.0f : 60.0f) * (float) fs / 4.6f));
        const float atkInc = sound == 2 ? 1.0f / (0.25f * (float) fs) : 1.0f / (0.002f * (float) fs);
        const float volG = dbToGain (val ("volume"));
        for (auto& x : v) if (x.note >= 0) x.f.set (fs, 400.0f * std::pow (25.0f, tone) * (0.6f + 0.6f * x.vel), sound == 3 ? 1.6f : 0.7f);
        for (int s = 0; s < n; ++s)
        {
            float L = 0, R = 0;
            for (auto& x : v)
            {
                if (x.note < 0) continue;
                if (x.rel) { x.env *= relK; if (x.env < 1e-5f) { x.note = -1; continue; } }
                else if (x.atk) { x.env += atkInc; if (x.env >= 1) { x.env = 1; x.atk = false; } }
                else x.env *= decK;
                const float dt = midiHz ((float) x.note) / (float) fs;
                float y;
                if (sound == 1)
                {
                    x.ph[1] += dt; if (x.ph[1] >= 1) x.ph[1] -= 1;
                    const float mod = std::sin (x.ph[1] * juce::MathConstants<float>::twoPi) * (0.6f + 1.5f * tone) * x.env;
                    x.ph[0] += dt; if (x.ph[0] >= 1) x.ph[0] -= 1;
                    y = std::sin (x.ph[0] * juce::MathConstants<float>::twoPi + mod);
                }
                else
                {
                    y = sawBlep (x.ph[0], dt) * 0.5f + sawBlep (x.ph[1], dt * 1.004f) * 0.5f;
                    y = x.f.lp (y);
                }
                const float pan = ((x.note % 12) / 11.0f - 0.5f) * 0.6f;
                const float g = x.env * x.vel * 0.08f;
                L += y * g * (1 - pan); R += y * g * (1 + pan);
            }
            buffer.setSample (0, s, L * volG);
            if (nch > 1) buffer.setSample (1, s, R * volG);
        }
        juce::dsp::Reverb::Parameters rp; rp.roomSize = 0.7f; rp.damping = 0.5f; rp.width = 1.0f; rp.wetLevel = val ("reverb") * 0.01f * 0.6f; rp.dryLevel = 1.0f;
        verb.setParameters (rp);
        juce::dsp::AudioBlock<float> b (buffer); auto sb = b.getSubsetChannelBlock (0, (size_t) nch);
        verb.process (juce::dsp::ProcessContextReplacing<float> (sb));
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

juce::AudioProcessorEditor* ChordMachineProcessor::createEditor()
{
    zfc::setTheme (zfc::jadeTheme);
    zfc::tagTitles = true;
    zfc::grime = true;
    return new ChordMachineEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ChordMachineProcessor(); }
