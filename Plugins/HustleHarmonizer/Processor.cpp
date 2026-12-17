#include "Processor.h"
#include "Editor.h"

using namespace zf;

static std::unique_ptr<APF> hhPct (const juce::String& id, const juce::String& name, float def)
{
    return pFloat (id, name, { 0.0f, 100.0f, 1.0f }, def, "%", 0);
}

Layout HarmonizerProcessor::layout()
{
    Layout l;
    juce::StringArray keys { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B", "Random" };
    juce::StringArray scales = hk::scaleNames(); scales.add ("Random (Intelligent)");
    l.add (pChoice ("key", "Key", keys, 0));
    l.add (pChoice ("scale", "Scale", scales, 1));
    l.add (pChoice ("style", "Style", hh::styleNames(), 0));
    l.add (pChoice ("count", "Chords", { "2", "3", "4", "5", "6", "7", "8" }, 2));
    l.add (pChoice ("beats", "Chord Length", { "1 Beat", "2 Beats", "1 Bar", "2 Bars" }, 2));
    l.add (hhPct ("complexity", "Complexity", 65));
    l.add (hhPct ("tension", "Tension", 45));
    l.add (std::make_unique<APF> (juce::ParameterID { "emotion", 1 }, "Emotion", juce::NormalisableRange<float> (0.0f, 100.0f, 1.0f), 57.0f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return hh::moodNames()[juce::jlimit (0, 7, (int) std::round (v / 100.0f * 7.0f))]; })));
    l.add (hhPct ("variation", "Variation", 55));
    l.add (hhPct ("extensions", "Extensions", 65));
    l.add (hhPct ("voiceLead", "Voice Leading", 80));
    l.add (hhPct ("color", "Color", 30));
    l.add (pChoice ("voicing", "Voicing", hh::voicingNames(), 1));
    l.add (pChoice ("inversion", "Inversion", hh::inversionNames(), 0));
    l.add (pChoice ("rhythm", "Rhythm", hh::rhythmNames(), 0));
    l.add (pChoice ("octave", "Octave", { "-2", "-1", "0", "+1", "+2" }, 2));
    l.add (hhPct ("strum", "Strum", 0));
    l.add (hhPct ("humanize", "Humanize", 25));
    l.add (pFloat ("velocity", "Velocity", { 30.0f, 127.0f, 1.0f }, 96.0f, "", 0));
    l.add (hhPct ("spread", "Spread (Stereo)", 70));
    l.add (pBool ("midiOut", "MIDI Out", true));
    l.add (pBool ("preview", "Audio (Preview)", true));
    l.add (pBool ("continuous", "Continuous", true));
    l.add (pBool ("lockScale", "Lock Scale", false));
    l.add (pFloat ("bpm", "BPM", { 50.0f, 200.0f, 1.0f }, 90.0f, "", 0));
    l.add (pFloat ("volume", "Preview Volume", { -30.0f, 6.0f, 0.1f }, -6.0f, "dB"));
    l.add (pBool ("power", "Power", true));
    return l;
}

HarmonizerProcessor::HarmonizerProcessor()
    : SynthBase (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true), layout(), "HustleHarmonizer")
{
    uiScale = 0.8f;
    pPower = apvts.getRawParameterValue ("power"); pMidiOut = apvts.getRawParameterValue ("midiOut"); pPreview = apvts.getRawParameterValue ("preview");
    pSpread = apvts.getRawParameterValue ("spread"); pBpm = apvts.getRawParameterValue ("bpm"); pContinuous = apvts.getRawParameterValue ("continuous"); pVolume = apvts.getRawParameterValue ("volume");
    keepOnPreset.addArray ({ "midiOut", "preview", "volume", "bpm", "lockScale", "continuous" });
    // presets de estilo (configuraciones armonicas). Valores reales: indices de las opciones y porcentajes.
    auto P = [] (std::initializer_list<std::pair<juce::String, float>> v) { return std::vector<std::pair<juce::String, float>> (v); };
    factory = {
        { "Keys", "Dark Rhodes",           P ({ { "style", 2 }, { "scale", 1 }, { "key", 4 }, { "complexity", 55 }, { "tension", 50 }, { "emotion", 0 }, { "extensions", 55 }, { "voicing", 0 }, { "rhythm", 0 }, { "humanize", 30 } }) },
        { "Soul", "Neo Soul 9ths",         P ({ { "style", 0 }, { "scale", 4 }, { "key", 2 }, { "complexity", 80 }, { "tension", 40 }, { "emotion", 57 }, { "extensions", 85 }, { "voicing", 1 }, { "strum", 12 }, { "humanize", 35 } }) },
        { "Emotional", "Emotional Minor",  P ({ { "style", 3 }, { "scale", 1 }, { "key", 9 }, { "complexity", 45 }, { "tension", 35 }, { "emotion", 43 }, { "extensions", 45 }, { "voicing", 2 } }) },
        { "Cinematic", "Cinematic Progression", P ({ { "style", 8 }, { "scale", 1 }, { "key", 2 }, { "complexity", 50 }, { "tension", 45 }, { "emotion", 100 }, { "extensions", 40 }, { "voicing", 6 }, { "beats", 3 } }) },
        { "R&B", "Modern R&B",             P ({ { "style", 1 }, { "scale", 0 }, { "key", 3 }, { "complexity", 70 }, { "tension", 35 }, { "emotion", 57 }, { "extensions", 75 }, { "voicing", 3 }, { "rhythm", 4 } }) },
        { "Soul", "Soulful Extensions",    P ({ { "style", 4 }, { "scale", 0 }, { "key", 5 }, { "complexity", 85 }, { "tension", 55 }, { "emotion", 57 }, { "extensions", 90 }, { "voicing", 3 }, { "color", 50 } }) },
        { "Jazz", "Dark Jazz",             P ({ { "style", 5 }, { "scale", 4 }, { "key", 0 }, { "complexity", 90 }, { "tension", 75 }, { "emotion", 14 }, { "extensions", 90 }, { "voicing", 5 }, { "color", 55 } }) },
        { "Chill", "Smooth Voicings",      P ({ { "style", 7 }, { "scale", 0 }, { "key", 7 }, { "complexity", 70 }, { "tension", 25 }, { "emotion", 71 }, { "extensions", 80 }, { "voicing", 0 }, { "voiceLead", 100 } }) },
        { "Experimental", "Experimental Harmony", P ({ { "style", 9 }, { "scale", 6 }, { "key", 6 }, { "complexity", 80 }, { "tension", 70 }, { "emotion", 71 }, { "extensions", 70 }, { "voicing", 4 }, { "color", 80 } }) },
        { "Trap", "Soulful Trap Keys",     P ({ { "style", 6 }, { "scale", 1 }, { "key", 1 }, { "complexity", 60 }, { "tension", 40 }, { "emotion", 29 }, { "extensions", 60 }, { "voicing", 1 }, { "rhythm", 4 } }) },
        { "Trap", "Evil Phrygian",         P ({ { "style", 2 }, { "scale", 5 }, { "key", 7 }, { "complexity", 35 }, { "tension", 70 }, { "emotion", 0 }, { "extensions", 30 }, { "voicing", 6 } }) },
        { "Trap", "Harmonic Minor Menace", P ({ { "style", 2 }, { "scale", 2 }, { "key", 11 }, { "complexity", 45 }, { "tension", 65 }, { "emotion", 0 }, { "extensions", 40 }, { "voicing", 0 }, { "rhythm", 3 } }) },
        { "Soul", "Gospel Walk",           P ({ { "style", 4 }, { "scale", 0 }, { "key", 10 }, { "count", 6 }, { "complexity", 85 }, { "tension", 60 }, { "emotion", 86 }, { "extensions", 85 }, { "voicing", 3 }, { "beats", 1 } }) },
        { "Jazz", "ii-V Workshop",         P ({ { "style", 5 }, { "scale", 0 }, { "key", 5 }, { "complexity", 75 }, { "tension", 55 }, { "emotion", 57 }, { "extensions", 80 }, { "voicing", 1 } }) },
        { "Chill", "Lo-Fi Dreams",         P ({ { "style", 7 }, { "scale", 6 }, { "key", 0 }, { "complexity", 70 }, { "tension", 20 }, { "emotion", 71 }, { "extensions", 85 }, { "voicing", 4 }, { "strum", 20 }, { "humanize", 45 } }) },
        { "Emotional", "Hopeful Lift",     P ({ { "style", 3 }, { "scale", 0 }, { "key", 2 }, { "complexity", 40 }, { "tension", 25 }, { "emotion", 86 }, { "extensions", 40 }, { "voicing", 1 } }) },
        { "Cinematic", "Epic Borrowed",    P ({ { "style", 8 }, { "scale", 0 }, { "key", 9 }, { "complexity", 55 }, { "tension", 50 }, { "emotion", 100 }, { "extensions", 45 }, { "voicing", 6 }, { "color", 60 }, { "beats", 3 } }) },
        { "R&B", "Late Night Pulse",       P ({ { "style", 1 }, { "scale", 1 }, { "key", 6 }, { "complexity", 70 }, { "tension", 40 }, { "emotion", 29 }, { "extensions", 70 }, { "voicing", 3 }, { "rhythm", 3 } }) },
        { "Random", "Random Soul Motion",  P ({ { "style", 0 }, { "scale", 9 }, { "key", 12 }, { "complexity", 75 }, { "tension", 60 }, { "emotion", 80 }, { "variation", 65 }, { "extensions", 80 }, { "voicing", 1 } }) },
    };
    currentName = "Random Soul Motion";
    applyFactory ((int) factory.size() - 1);
    engine.rnd.setSeed (juce::Time::currentTimeMillis());
    generate (true);
    history.clear();
}

void HarmonizerProcessor::prepareToPlay (double s, int)
{
    fs = s; synth.prepare (s);
    for (auto& x : sounding) x = false;
}

// ------------------------------------------------------------------ musica (hilo de la interfaz)
hh::Settings HarmonizerProcessor::settings() const
{
    hh::Settings s;
    s.key = idx ("key") >= 12 ? resolvedKey : idx ("key");
    s.scale = idx ("scale") >= 9 ? resolvedScale : idx ("scale");
    s.style = idx ("style");
    s.complexity = val ("complexity") / 100.0f; s.tension = val ("tension") / 100.0f; s.emotion = val ("emotion") / 100.0f;
    s.variation = val ("variation") / 100.0f; s.extensions = val ("extensions") / 100.0f; s.voiceLeading = val ("voiceLead") / 100.0f; s.color = val ("color") / 100.0f;
    s.voicing = idx ("voicing"); s.inversion = idx ("inversion"); s.octave = idx ("octave") - 2;
    s.count = idx ("count") + 2;
    static const double b[4] = { 1, 2, 4, 8 };
    s.beats = b[juce::jlimit (0, 3, idx ("beats"))];
    s.continuous = on ("continuous");
    return s;
}

hh::NoteOpts HarmonizerProcessor::noteOpts() const
{
    hh::NoteOpts o; o.rhythm = idx ("rhythm"); o.strum = val ("strum") / 100.0f; o.humanize = val ("humanize") / 100.0f; o.velocity = (int) val ("velocity");
    o.seed = (juce::uint32) (prog.size() * 977 + (prog.empty() ? 0 : prog[0].root * 31));
    return o;
}

void HarmonizerProcessor::pushHistory() { history.push ({ prog, notes, resolvedKey, resolvedScale }); }
void HarmonizerProcessor::undo() { Snapshot s { prog, notes, resolvedKey, resolvedScale }; if (history.doUndo (s)) { prog = s.prog; notes = s.notes; resolvedKey = s.rk; resolvedScale = s.rs; publish(); } }
void HarmonizerProcessor::redo() { Snapshot s { prog, notes, resolvedKey, resolvedScale }; if (history.doRedo (s)) { prog = s.prog; notes = s.notes; resolvedKey = s.rk; resolvedScale = s.rs; publish(); } }

void HarmonizerProcessor::generate (bool newKey)
{
    pushHistory();
    // tonalidad: la elegida, o una nueva al azar (si no esta bloqueada)
    if (! on ("lockScale") || newKey)
    {
        int k = resolvedKey, sc = resolvedScale;
        auto s0 = settings();
        if (idx ("key") >= 12 || idx ("scale") >= 9) engine.randomKeyScale (k, sc, s0);
        resolvedKey = idx ("key") >= 12 ? k : idx ("key");
        resolvedScale = idx ("scale") >= 9 ? sc : idx ("scale");
    }
    else
    {
        if (idx ("key") < 12) resolvedKey = idx ("key");
        if (idx ("scale") < 9) resolvedScale = idx ("scale");
    }
    auto s = settings();
    // si cambia la cantidad de acordes, los bloqueados que sobran se pierden
    prog = engine.generate (s, &prog);
    for (auto& c : prog) if (! c.locked) c.beats = s.beats;
    original = prog; variations.clear();
    rebuildNotes();
}

void HarmonizerProcessor::regenerateChord (int i)
{
    if (i < 0 || i >= (int) prog.size() || prog[(size_t) i].locked) return;
    pushHistory();
    engine.regenerateOne (prog, i, settings());
    rebuildChordNotes (i);
}

void HarmonizerProcessor::rebuildNotes() { notes = hh::buildNotes (prog, noteOpts()); notesEdited = false; publish(); }

void HarmonizerProcessor::rebuildChordNotes (int i)
{
    const double s = hh::startOf (prog, i), e = s + prog[(size_t) i].beats;
    notes.erase (std::remove_if (notes.begin(), notes.end(), [&] (const hk::Note& n) { return n.start >= s - 1e-6 - (idx ("rhythm") == 4 ? 0.5 : 0.0) && n.start < e - 1e-6 - (idx ("rhythm") == 4 ? 0.5 : 0.0); }), notes.end());
    juce::Random r ((juce::int64) (i * 131 + prog[(size_t) i].root));
    hh::chordNotes (notes, prog[(size_t) i], s, noteOpts(), r, i == 0);
    std::sort (notes.begin(), notes.end(), [] (const hk::Note& a, const hk::Note& b) { return a.start < b.start; });
    publish();
}

void HarmonizerProcessor::makeVariations (int n)
{
    if (original.empty()) original = prog;
    variations = engine.variations (original, settings(), n);
}

void HarmonizerProcessor::loadVariation (int i)
{
    pushHistory();
    if (i < 0) prog = original;
    else if (i < (int) variations.size()) prog = variations[(size_t) i];
    rebuildNotes();
}

void HarmonizerProcessor::chordsFromNotes()
{
    // los nombres de los acordes siguen a las notas editadas a mano
    for (int i = 0; i < (int) prog.size(); ++i)
    {
        const double s = hh::startOf (prog, i), e = s + prog[(size_t) i].beats;
        std::vector<int> ps;
        for (auto& n : notes) if (n.start + n.len > s + 0.05 && n.start < e - 0.05) if (std::find (ps.begin(), ps.end(), n.pitch) == ps.end()) ps.push_back (n.pitch);
        if (ps.empty()) continue;
        std::sort (ps.begin(), ps.end());
        if (ps == prog[(size_t) i].pitches) continue;
        auto g = hk::detectChord (ps, flats());
        auto& c = prog[(size_t) i];
        c.pitches = ps;
        if (g.quality >= 0) { c.root = g.root; c.quality = g.quality; c.fam = hk::qualities()[(size_t) g.quality].family; }
        c.degree = 0; for (int d = 1; d <= 7; ++d) if (hh::degPc (resolvedKey, resolvedScale, d) == c.root) c.degree = d;
        c.roman = hh::romanFor (resolvedKey, resolvedScale, c.root, c.fam, c.degree);
    }
    notesEdited = true;
    publish();
}

void HarmonizerProcessor::setChordBeats (int i, double beats)
{
    if (i < 0 || i >= (int) prog.size()) return;
    pushHistory(); prog[(size_t) i].beats = beats; rebuildNotes();
}
void HarmonizerProcessor::duplicateChord (int i)
{
    if (i < 0 || i >= (int) prog.size() || prog.size() >= 8) return;
    pushHistory(); auto c = prog[(size_t) i]; c.locked = false; prog.insert (prog.begin() + i + 1, c); rebuildNotes();
}
void HarmonizerProcessor::deleteChord (int i)
{
    if (i < 0 || i >= (int) prog.size() || prog.size() <= 2) return;
    pushHistory(); prog.erase (prog.begin() + i); rebuildNotes();
}

void HarmonizerProcessor::publish()
{
    const juce::SpinLock::ScopedLockType sl (lock);
    pending = notes; pendingLen = juce::jmax (1.0, loopBeats()); hasPending = true;
}

void HarmonizerProcessor::audition (const std::vector<int>& p)
{
    const juce::SpinLock::ScopedLockType sl (lock);
    audCount = (int) juce::jmin ((size_t) 16, p.size());
    for (int i = 0; i < audCount; ++i) audPitch[(size_t) i] = p[(size_t) i];
    audNew = true;
}

juce::String HarmonizerProcessor::presetLabel() const
{
    juce::String s;
    for (auto& c : prog) s << hh::chordName (c, flats()) << " ";
    return s.trim();
}

juce::File HarmonizerProcessor::writeMidiFile (const juce::String& name)
{
    auto key = hk::noteName (resolvedKey, flats()) + " " + hk::scaleNames()[resolvedScale];
    auto base = name.isNotEmpty() ? name : juce::String ("Harmonizer ") + key + " " + juce::Time::getCurrentTime().formatted ("%H%M%S");
    auto f = hk::midiFolder ("Harmonizer").getChildFile (juce::File::createLegalFileName (base) + ".mid");
    return hk::writeMidi (notes, exportBpm(), f, false, presetLabel()) ? f : juce::File();
}

juce::File HarmonizerProcessor::renderAudioFile()
{
    // render del piano de escucha: una vuelta de la progresion + cola
    const double rate = 48000.0, bpm = exportBpm();
    const double spb = 60.0 / bpm * rate;
    const int len = (int) ((loopBeats() * spb) + rate * 2.0);
    juce::AudioBuffer<float> buf (2, len); buf.clear();
    HHPreview p; p.prepare (rate); p.spread = val ("spread") / 100.0f;
    struct E { int t; int note; int vel; bool on; };
    std::vector<E> ev;
    for (auto& n : notes) { ev.push_back ({ (int) (n.start * spb), n.pitch, n.vel, true }); ev.push_back ({ (int) ((n.start + n.len) * spb), n.pitch, 0, false }); }
    std::sort (ev.begin(), ev.end(), [] (const E& a, const E& b) { return a.t < b.t || (a.t == b.t && ! a.on && b.on); });
    const float g = juce::Decibels::decibelsToGain (val ("volume")) * 0.5f;
    int pos = 0; size_t k = 0;
    while (pos < len)
    {
        while (k < ev.size() && ev[k].t <= pos) { if (ev[k].on) p.on (ev[k].note, ev[k].vel); else p.off (ev[k].note); ++k; }
        const int nextT = k < ev.size() ? juce::jmin (len, ev[k].t) : len;
        const int n = juce::jmax (1, nextT - pos);
        p.render (buf.getWritePointer (0, pos), buf.getWritePointer (1, pos), juce::jmin (n, len - pos), g);
        pos += n;
    }
    auto f = hk::midiFolder ("Harmonizer").getChildFile ("Harmonizer Audio " + juce::Time::getCurrentTime().formatted ("%H%M%S") + ".wav");
    f.deleteFile();
    juce::WavAudioFormat wav;
    if (auto os = std::unique_ptr<juce::OutputStream> (f.createOutputStream()))
        if (auto w = std::unique_ptr<juce::AudioFormatWriter> (wav.createWriterFor (os.get(), rate, 2, 24, {}, 0)))
        { os.release(); w->writeFromAudioSampleBuffer (buf, 0, len); return f; }
    return {};
}

// ------------------------------------------------------------------ guardado del estado
void HarmonizerProcessor::writeProgToState()
{
    auto st = apvts.state;
    st.removeChild (st.getChildWithName ("PROG"), nullptr);
    juce::ValueTree p ("PROG");
    p.setProperty ("rk", resolvedKey, nullptr); p.setProperty ("rs", resolvedScale, nullptr); p.setProperty ("edited", notesEdited, nullptr);
    for (auto& c : prog)
    {
        juce::ValueTree t ("C");
        t.setProperty ("root", c.root, nullptr); t.setProperty ("q", c.quality, nullptr); t.setProperty ("deg", c.degree, nullptr);
        t.setProperty ("roman", c.roman, nullptr); t.setProperty ("beats", c.beats, nullptr); t.setProperty ("lock", c.locked, nullptr);
        t.setProperty ("inv", c.inversion, nullptr); t.setProperty ("voi", c.voicing, nullptr); t.setProperty ("oct", c.octave, nullptr); t.setProperty ("fam", c.fam, nullptr);
        juce::StringArray ps; for (int x : c.pitches) ps.add (juce::String (x));
        t.setProperty ("p", ps.joinIntoString (","), nullptr);
        p.appendChild (t, nullptr);
    }
    for (auto& n : notes)
    {
        juce::ValueTree t ("N");
        t.setProperty ("p", n.pitch, nullptr); t.setProperty ("s", n.start, nullptr); t.setProperty ("l", n.len, nullptr); t.setProperty ("v", n.vel, nullptr);
        p.appendChild (t, nullptr);
    }
    st.appendChild (p, nullptr);
}

void HarmonizerProcessor::readProgFromState()
{
    auto p = apvts.state.getChildWithName ("PROG");
    if (! p.isValid()) return;
    hh::Progression np; hk::Notes nn;
    for (auto t : p)
    {
        if (t.hasType ("C"))
        {
            hh::Chord c; c.root = t["root"]; c.quality = juce::jlimit (0, (int) hk::qualities().size() - 1, (int) t["q"]); c.degree = t["deg"];
            c.roman = t["roman"].toString(); c.beats = t["beats"]; c.locked = t["lock"]; c.inversion = t["inv"]; c.voicing = t["voi"]; c.octave = t["oct"]; c.fam = t["fam"];
            for (auto& s : juce::StringArray::fromTokens (t["p"].toString(), ",", "")) if (s.isNotEmpty()) c.pitches.push_back (s.getIntValue());
            np.push_back (c);
        }
        else if (t.hasType ("N")) nn.push_back ({ (int) t["p"], (double) t["s"], (double) t["l"], (int) t["v"] });
    }
    if (np.empty()) return;
    resolvedKey = p["rk"]; resolvedScale = p["rs"]; notesEdited = p["edited"];
    prog = np; notes = nn; original = prog; variations.clear(); history.clear();
    publish();
}

// ------------------------------------------------------------------ audio / MIDI
void HarmonizerProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd;
    const int n = buffer.getNumSamples();
    buffer.clear();
    midi.clear();
    if (lock.tryEnter())
    {
        if (hasPending) { std::swap (active, pending); activeLen = pendingLen; hasPending = false; }
        if (audNew) { audNew = false; audOnCount = audCount; for (int i = 0; i < audCount; ++i) audOn[(size_t) i] = audPitch[(size_t) i]; audLeft = -1; }
        lock.exit();
    }
    host.update (getPlayHead(), n, fs);
    hostBpm = host.hasPpq ? host.bpm : 0.0;
    const bool powerOn = pPower->load() > 0.5f, toMidi = pMidiOut->load() > 0.5f && powerOn, toAudio = pPreview->load() > 0.5f && powerOn;
    synth.spread = pSpread->load() / 100.0f;

    struct Ev { int t; int note; int vel; };
    std::array<Ev, 512> ev; int ne = 0;
    auto add = [&] (int t, int note, int vel) { if (ne < (int) ev.size()) ev[(size_t) ne++] = { juce::jlimit (0, n - 1, t), note, vel }; };
    auto allOff = [&] (int t) { for (int k = 0; k < 128; ++k) if (sounding[k]) { add (t, k, 0); sounding[k] = false; } };

    if (stopRequest.exchange (false)) { allOff (0); previewPlaying = false; synth.allOff(); }

    // audicion de un acorde (clic en la tarjeta)
    if (audLeft == -1)
    {
        for (int i = 0; i < audOnCount; ++i) { add (0, audOn[(size_t) i], 0); }
        for (int i = 0; i < audOnCount; ++i) add (0, audOn[(size_t) i], 100);
        audLeft = (int) (fs * 1.6);
    }
    else if (audLeft > 0) { audLeft -= n; if (audLeft <= 0) { for (int i = 0; i < audOnCount; ++i) add (n - 1, audOn[(size_t) i], 0); audOnCount = 0; audLeft = 0; } }

    const bool hostPlay = host.playing && host.hasPpq;
    const bool playing = (hostPlay || previewPlaying.load()) && powerOn && ! active.empty();
    const double bpm = host.hasPpq ? host.bpm : (double) pBpm->load();
    const double beatsPerSample = bpm / 60.0 / fs;
    double b0 = hostPlay ? host.ppq : internalBeat;
    if (! hostPlay && ! previewPlaying.load()) internalBeat = 0;

    if (! playing)
    {
        if (wasPlaying) allOff (0);
        wasPlaying = false; lastEnd = -1;
        playBeat = -1.0;
    }
    else
    {
        const double L = activeLen;
        const bool loop = pContinuous->load() > 0.5f || previewPlaying.load();
        if (wasPlaying && std::abs (b0 - lastEnd) > 0.02) allOff (0);   // salto en la linea de tiempo
        const double b1 = b0 + n * beatsPerSample;
        auto scan = [&] (double from, double to, double offsetBeats)
        {
            // eventos en [from, to) del patron (posiciones dentro de 0..L)
            for (auto& x : active)
            {
                const double s = x.start, e = juce::jmin (x.start + x.len, loop ? 1e9 : L);
                if (s >= from && s < to) { const int t = (int) ((s - from + offsetBeats) / beatsPerSample); if (sounding[x.pitch]) add (t, x.pitch, 0); add (t, x.pitch, x.vel); sounding[x.pitch] = true; }
                double em = e; if (loop && em >= L) em -= L;
                if (em >= from && em < to && sounding[x.pitch]) { const int t = (int) ((em - from + offsetBeats) / beatsPerSample); add (t, x.pitch, 0); sounding[x.pitch] = false; }
            }
        };
        if (loop)
        {
            double p0 = std::fmod (b0, L); if (p0 < 0) p0 += L;
            const double span = b1 - b0;
            if (p0 + span <= L) scan (p0, p0 + span, 0);
            else { scan (p0, L, 0); scan (0, p0 + span - L, L - p0); }
            playBeat = std::fmod (p0 + span, L);
        }
        else
        {
            if (b0 < L) scan (b0, juce::jmin (b1, L + 0.001), 0);
            if (b1 >= L && b0 < L + 0.001) allOff (juce::jlimit (0, n - 1, (int) ((L - b0) / beatsPerSample)));
            playBeat = b0 < L ? b0 : -1.0;
        }
        lastEnd = b1; wasPlaying = true;
        if (! hostPlay) internalBeat = b1;
    }

    std::sort (ev.begin(), ev.begin() + ne, [] (const Ev& a, const Ev& b) { return a.t < b.t || (a.t == b.t && a.vel == 0 && b.vel > 0); });
    // MIDI de salida
    if (toMidi)
        for (int i = 0; i < ne; ++i)
            midi.addEvent (ev[(size_t) i].vel > 0 ? juce::MidiMessage::noteOn (1, ev[(size_t) i].note, (juce::uint8) ev[(size_t) i].vel)
                                                  : juce::MidiMessage::noteOff (1, ev[(size_t) i].note), ev[(size_t) i].t);
    // piano de escucha
    auto* L = buffer.getWritePointer (0);
    auto* R = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : nullptr;
    float tmpR[2048];
    const float g = juce::Decibels::decibelsToGain (pVolume->load()) * 0.5f;
    int pos = 0, ei = 0;
    while (pos < n)
    {
        while (ei < ne && ev[(size_t) ei].t <= pos)
        {
            if (toAudio) { if (ev[(size_t) ei].vel > 0) synth.on (ev[(size_t) ei].note, ev[(size_t) ei].vel); else synth.off (ev[(size_t) ei].note); }
            ++ei;
        }
        int next = ei < ne ? ev[(size_t) ei].t : n;
        int len = juce::jmin (juce::jmax (1, next - pos), n - pos, 2048);
        synth.render (L + pos, R ? R + pos : tmpR, len, g);
        pos += len;
    }
    if (! toAudio) buffer.clear();
    if (R == nullptr) for (int i = 0; i < n; ++i) L[i] *= 0.7f;
    level = juce::jmax (level.load() * 0.85f, buffer.getMagnitude (0, n));
}

juce::AudioProcessorEditor* HarmonizerProcessor::createEditor() { return new HarmonizerEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new HarmonizerProcessor(); }
