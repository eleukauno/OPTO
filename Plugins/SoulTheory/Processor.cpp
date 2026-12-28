#include "Processor.h"
#include "Editor.h"

using namespace st;

const juce::StringArray SoulTheoryProcessor::keyNames { "C", "Db", "D", "Eb", "E", "F", "Gb", "G", "Ab", "A", "Bb", "B" };

static juce::StringArray withAuto (const juce::StringArray& a) { juce::StringArray r { "Auto" }; r.addArray (a); return r; }
static juce::StringArray genreNames() { juce::StringArray r; for (auto& g : genres()) r.add (g.name); return r; }
static const char* layerIds[7] = { "chords", "melody", "second", "counter", "bass", "strum", "arp" };

zf::Layout SoulTheoryProcessor::layout()
{
    using namespace zf;
    Layout l;
    auto pct = [&] (const char* id, const char* name, float def) { l.add (pFloat (id, name, { 0.0f, 1.0f }, def, "", 2)); };
    auto pctA = [&] (const char* id, const char* name, float def)
    {
        l.add (std::make_unique<APF> (juce::ParameterID { id, 1 }, name, juce::NormalisableRange<float> (0.0f, 1.0f), def,
                juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return juce::String (juce::roundToInt (v * 100)) + "%"; })));
    };
    // generales
    l.add (pChoice ("key", "Key", keyNames, 5));
    l.add (pChoice ("scale", "Scale", st::scaleNames(), 1));
    l.add (pChoice ("genre", "Genre", genreNames(), 0));
    l.add (pChoice ("emotion", "Emotion", st::emotionNames(), 0));
    l.add (pChoice ("bars", "Length", { "2 Bars", "4 Bars", "8 Bars", "16 Bars", "32 Bars", "Song (34)" }, 1));
    l.add (pChoice ("rate", "Harmonic Rhythm", { "1 Chord / Bar", "2 Chords / Bar", "Mixed" }, 0));
    l.add (pChoice ("timesig", "Time Signature", { "4/4", "3/4", "6/8", "12/8" }, 0));
    l.add (pFloat ("bpm", "Preview BPM", { 50.0f, 180.0f, 1.0f }, 88.0f, "bpm", 0));
    pctA ("complexity", "Complexity", 0.65f); pctA ("harmonic", "Harmonic Complexity", 0.6f); pctA ("random", "Randomization", 0.35f);
    pctA ("swing", "Swing", 0.52f); pctA ("humanize", "Humanize", 0.78f); pctA ("velocity", "Velocity", 0.8f);
    // armonia
    l.add (pChoice ("voicing", "Voicing", withAuto (st::voicingNames()), 0));
    l.add (pChoice ("extensions", "Extensions", { "7ths", "9ths", "11ths", "13ths", "Auto" }, 4));
    l.add (pChoice ("tensions", "Tensions", { "Auto", "Natural", "Altered" }, 0));
    l.add (pChoice ("voicelead", "Voice Lead", { "Smooth", "Free", "Fixed Top" }, 0));
    l.add (pFloat ("numvoices", "Voices", { 3.0f, 10.0f, 1.0f }, 5.0f, "", 0));
    pctA ("register", "Register", 0.5f);
    l.add (pChoice ("chordrhythm", "Chord Rhythm", withAuto (st::chordRhythmNames()), 0));
    // melodia
    pctA ("mel_complexity", "Melodic Complexity", 0.6f); pctA ("mel_density", "Melodic Density", 0.55f); pctA ("mel_movement", "Movement", 0.45f);
    pctA ("mel_rhythm", "Rhythmic Variation", 0.5f); pctA ("mel_intensity", "Emotional Intensity", 0.65f);
    l.add (pChoice ("mel_register", "Melody Register", { "Low", "Mid", "High" }, 2));
    l.add (pChoice ("mel_phrase", "Phrase Length", { "2 Bars", "4 Bars", "8 Bars", "16 Bars" }, 1));
    l.add (pBool ("tech_approach", "Chromatic Approach", true)); l.add (pBool ("tech_enclosure", "Enclosures", true));
    l.add (pBool ("tech_blue", "Blue Notes", true)); l.add (pBool ("tech_bebop", "Bebop Passing", true));
    l.add (pBool ("tech_runs", "Runs", true)); l.add (pBool ("tech_callresp", "Call & Response", true));
    // strum
    l.add (pChoice ("strum_mode", "Strum Mode", { "Guitar", "Keys" }, 0));
    l.add (pChoice ("strum_pattern", "Strum Pattern", withAuto (st::strumPatternNames()), 0));
    l.add (pChoice ("strum_rate", "Strum Grid", { "1/16", "1/8" }, 0));
    pctA ("strum_speed", "String Separation", 0.35f); pctA ("strum_mute", "Muted Strums", 0.2f); pctA ("strum_ghost", "Ghost Notes", 0.3f);
    // arpegio
    l.add (pChoice ("arp_pattern", "Arp Pattern", withAuto (st::arpPatternNames()), 0));
    l.add (pChoice ("arp_rate", "Arp Rate", st::arpRateNames(), 2));
    l.add (pFloat ("arp_octaves", "Octave Range", { 1.0f, 3.0f, 1.0f }, 2.0f, "oct", 0));
    pctA ("arp_gate", "Gate", 0.7f); pctA ("arp_vel", "Arp Velocity", 0.75f); pctA ("arp_complexity", "Rhythmic Complexity", 0.4f);
    // bajo
    l.add (pChoice ("bass_style", "Bass Style", st::bassStyleNames(), 0));
    l.add (pChoice ("bass_octave", "Bass Octave", { "-1", "0", "+1" }, 1));
    pctA ("bass_approach", "Chromatic Approaches", 0.5f); pctA ("bass_sync", "Syncopation", 0.4f); pctA ("bass_density", "Bass Density", 0.5f);
    // voces de armonia
    for (int v = 1; v <= 10; ++v)
    {
        const juce::String p = "v" + juce::String (v) + "_", n = "Voice " + juce::String (v) + " ";
        l.add (pFloat (p + "oct", n + "Octave", { -2.0f, 2.0f, 1.0f }, 0.0f, "", 0));
        l.add (pFloat (p + "vel", n + "Velocity", { 0.0f, 1.5f }, 1.0f, "", 2));
        l.add (pFloat (p + "len", n + "Length", { 0.1f, 1.5f }, 1.0f, "", 2));
        l.add (pFloat (p + "off", n + "Timing", { -60.0f, 60.0f, 1.0f }, 0.0f, "ms", 0));
        l.add (pFloat (p + "hum", n + "Humanize", { 0.0f, 1.0f }, 0.3f, "", 2));
        l.add (pChoice (p + "role", n + "Role", st::roleNames(), 0));
        l.add (pBool (p + "mute", n + "Mute", false));
        l.add (pBool (p + "solo", n + "Solo", false));
    }
    // instrumentos y mezcla por capa
    const int defInst[7] = { iPiano, iRhodes, iStrings, iStrings, iUpright, iGuitar, iWurli };
    const float defVol[7] = { 0.8f, 0.85f, 0.55f, 0.45f, 0.9f, 0.6f, 0.55f };
    for (int i = 0; i < 7; ++i)
    {
        l.add (pChoice (juce::String ("inst_") + layerIds[i], st::layerNames()[i] + " Instrument", st::instNames(), defInst[i]));
        l.add (pFloat (juce::String ("vol_") + layerIds[i], st::layerNames()[i] + " Volume", { 0.0f, 1.2f }, defVol[i], "", 2));
        l.add (pBool (juce::String ("mute_") + layerIds[i], st::layerNames()[i] + " Mute", false));
        l.add (pBool (juce::String ("solo_") + layerIds[i], st::layerNames()[i] + " Solo", false));
    }
    // textura
    pctA ("sat", "Saturation", 0.25f); pctA ("tape", "Tape", 0.3f); pctA ("vinyl", "Vinyl", 0.15f); pctA ("room", "Room", 0.35f);
    l.add (pFloat ("master", "Master", { -24.0f, 6.0f, 0.1f }, -3.0f, "dB", 1));
    // que generar y que bloquear
    const char* gl[6] = { "chords", "melody", "counter", "bass", "strum", "arp" };
    for (int i = 0; i < 6; ++i) { l.add (pBool (juce::String ("gen_") + gl[i], juce::String ("Generate ") + gl[i], true)); l.add (pBool (juce::String ("lock_") + gl[i], juce::String ("Lock ") + gl[i], false)); }
    l.add (pChoice ("midiout", "MIDI Out", { "Off", "All Layers", "Chords", "Melody", "Bass", "Strum", "Arpeggio" }, 1));
    l.add (pChoice ("kbmode", "Keyboard Mode", { "Play Thru", "Chord Trigger" }, 0));
    l.add (pFloat ("seed", "Seed", { 1.0f, 99999.0f, 1.0f }, 1234.0f, "", 0));
    l.add (pBool ("power", "Power", true));
    l.add (pBool ("sound", "Internal Sound", false));
    l.add (pBool ("scalelock", "Scale Lock", true));
    l.add (pChoice ("midichan", "MIDI Channel", { "All on Ch 1", "Ch per Layer (1-7)" }, 0));
    l.add (pChoice ("skin", "Skin", { "Graphite", "Ivory", "Crimson" }, 0));
    {
        auto nm = [] (int v, int) { return hk::midiName (v); };
        l.add (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { "range_lo", 1 }, "Range Low", 24, 84, 43, juce::AudioParameterIntAttributes().withStringFromValueFunction (nm)));
        l.add (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { "range_hi", 1 }, "Range High", 48, 108, 79, juce::AudioParameterIntAttributes().withStringFromValueFunction (nm)));
    }
    return l;
}

SoulTheoryProcessor::SoulTheoryProcessor()
    : zf::SynthBase (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true).withOutput ("Output", juce::AudioChannelSet::stereo(), true), layout(), "SoulTheory")
{
    keepOnPreset.addArray ({ "midiout", "kbmode", "master", "bpm", "power", "sound", "midichan", "skin", "range_lo", "range_hi", "scalelock" });
    pPower = apvts.getRawParameterValue ("power"); pSound = apvts.getRawParameterValue ("sound"); pMidiCh = apvts.getRawParameterValue ("midichan");
    for (int l = 0; l < 7; ++l)
    {
        pVol[l] = apvts.getRawParameterValue (juce::String ("vol_") + layerIds[l]); pMute[l] = apvts.getRawParameterValue (juce::String ("mute_") + layerIds[l]);
        pSolo[l] = apvts.getRawParameterValue (juce::String ("solo_") + layerIds[l]); pInst[l] = apvts.getRawParameterValue (juce::String ("inst_") + layerIds[l]);
    }
    pSat = apvts.getRawParameterValue ("sat"); pTape = apvts.getRawParameterValue ("tape"); pVinyl = apvts.getRawParameterValue ("vinyl"); pRoom = apvts.getRawParameterValue ("room");
    pMaster = apvts.getRawParameterValue ("master"); pMidiOut = apvts.getRawParameterValue ("midiout"); pKb = apvts.getRawParameterValue ("kbmode"); pBpm = apvts.getRawParameterValue ("bpm");
    for (auto& t : triggerHeld) t.reserve (16);
    buildPresets();
    loadPreset (0);
    history.clear();
}

double SoulTheoryProcessor::barBeats() const { const int t = idx ("timesig"); return t == 0 ? 4.0 : t == 1 ? 3.0 : t == 2 ? 3.0 : 6.0; }
bool SoulTheoryProcessor::flats() const { return hk::keyUsesFlats (idx ("key"), minorScale (idx ("scale")) ? 1 : 0) || idx ("key") == 5; }
juce::String SoulTheoryProcessor::keyName() const { return keyNames[idx ("key")] + (minorScale (idx ("scale")) ? " min" : " maj"); }

st::Settings SoulTheoryProcessor::settings() const
{
    Settings s;
    s.key = idx ("key"); s.scale = idx ("scale"); s.genre = idx ("genre"); s.emotion = idx ("emotion");
    const int b = idx ("bars"); static const int bars[] = { 2, 4, 8, 16, 32, 8 }; s.bars = bars[juce::jlimit (0, 5, b)]; s.song = b == 5;
    s.rate = idx ("rate"); s.barBeats = barBeats(); s.compound = idx ("timesig") >= 2;
    s.complexity = val ("complexity"); s.harmonic = val ("harmonic"); s.randomness = val ("random");
    s.swing = val ("swing"); s.humanize = val ("humanize"); s.velocity = val ("velocity");
    s.voicing = idx ("voicing") - 1; s.extensions = idx ("extensions"); s.tensions = idx ("tensions"); s.voiceLead = idx ("voicelead");
    s.rangeLo = (int) val ("range_lo"); s.rangeHi = juce::jmax (s.rangeLo + 12, (int) val ("range_hi"));
    s.numVoices = (int) val ("numvoices"); s.register_ = val ("register"); s.chordRhythm = idx ("chordrhythm") - 1;
    s.melComplexity = val ("mel_complexity"); s.melDensity = val ("mel_density"); s.melMovement = val ("mel_movement"); s.melRhythm = val ("mel_rhythm"); s.melIntensity = val ("mel_intensity");
    s.melRegister = idx ("mel_register"); static const int ph[] = { 2, 4, 8, 16 }; s.phraseBars = ph[juce::jlimit (0, 3, idx ("mel_phrase"))];
    s.approach = on ("tech_approach"); s.enclosure = on ("tech_enclosure"); s.blue = on ("tech_blue"); s.bebop = on ("tech_bebop"); s.runs = on ("tech_runs"); s.callResponse = on ("tech_callresp");
    s.strumMode = idx ("strum_mode"); s.strumPattern = idx ("strum_pattern") - 1; s.strumRate = idx ("strum_rate");
    s.strumSpeed = val ("strum_speed"); s.strumMute = val ("strum_mute"); s.strumGhost = val ("strum_ghost");
    s.arpPattern = idx ("arp_pattern") - 1; s.arpRate = idx ("arp_rate"); s.arpOctaves = (int) val ("arp_octaves"); s.arpGate = val ("arp_gate"); s.arpVel = val ("arp_vel"); s.arpComplexity = val ("arp_complexity");
    s.bassStyle = idx ("bass_style"); s.bassOctave = idx ("bass_octave") - 1; s.bassApproach = val ("bass_approach"); s.bassSync = val ("bass_sync"); s.bassDensity = val ("bass_density");
    s.seed = (juce::uint32) val ("seed"); s.melSeed = melSeed; s.detailSeed = detailSeed;
    s.scaleLock = on ("scalelock");
    if (s.scaleLock)
    {
        // todo en la escala: sin cromatismos, tensiones naturales y el bajo sin aproximaciones cromaticas
        s.approach = false; s.blue = false; s.bebop = false; s.tensions = 1; s.bassApproach = 0.0f;
    }
    return s;
}

std::array<st::VoiceCfg, 10> SoulTheoryProcessor::voiceCfg() const
{
    std::array<VoiceCfg, 10> v;
    for (int i = 0; i < 10; ++i)
    {
        const juce::String p = "v" + juce::String (i + 1) + "_";
        v[(size_t) i].octave = (int) val (p + "oct"); v[(size_t) i].vel = val (p + "vel"); v[(size_t) i].len = val (p + "len");
        v[(size_t) i].offsetMs = val (p + "off"); v[(size_t) i].humanize = val (p + "hum"); v[(size_t) i].role = idx (p + "role");
        v[(size_t) i].mute = on (p + "mute"); v[(size_t) i].solo = on (p + "solo");
    }
    return v;
}

void SoulTheoryProcessor::generate (bool all)
{
    pushUndo();
    Flags want, locked;
    want.chords = on ("gen_chords"); want.melody = on ("gen_melody"); want.counter = on ("gen_counter"); want.bass = on ("gen_bass"); want.strum = on ("gen_strum"); want.arp = on ("gen_arp");
    locked.chords = on ("lock_chords"); locked.melody = on ("lock_melody"); locked.counter = on ("lock_counter"); locked.bass = on ("lock_bass"); locked.strum = on ("lock_strum"); locked.arp = on ("lock_arp");
    if (all)
    {
        // nueva semilla en todo lo que se regenera
        juce::Random r;
        if (want.chords && ! locked.chords) setParam ("seed", (float) (1 + r.nextInt (99998)));
        melSeed = (juce::uint32) r.nextInt (1 << 30); detailSeed = (juce::uint32) r.nextInt (1 << 30);
    }
    compose (comp, settings(), want, locked, voiceCfg(), hostBpm.load());
    publish();
}

void SoulTheoryProcessor::regenerateLayer (int which, bool variation)
{
    pushUndo();
    Flags want; want.chords = want.melody = want.counter = want.bass = want.strum = want.arp = false;
    Flags locked;
    juce::Random r;
    switch (which)
    {
        case 0: want.chords = true; if (! variation) setParam ("seed", (float) (1 + r.nextInt (99998))); else setParam ("seed", val ("seed") + 1); break;
        case 1: want.melody = true; if (variation) detailSeed = (juce::uint32) r.nextInt (1 << 30); else { melSeed = (juce::uint32) r.nextInt (1 << 30); detailSeed = (juce::uint32) r.nextInt (1 << 30); } break;
        case 2: want.counter = true; detailSeed = (juce::uint32) r.nextInt (1 << 30); break;
        case 3: want.bass = true; detailSeed = (juce::uint32) r.nextInt (1 << 30); break;
        case 4: want.strum = true; detailSeed = (juce::uint32) r.nextInt (1 << 30); break;
        case 5: want.arp = true; detailSeed = (juce::uint32) r.nextInt (1 << 30); break;
        default: break;
    }
    // si se regeneran los acordes, se respetan los bloqueos de las otras capas pero las capas dependientes se rehacen
    if (which == 0)
    {
        locked.melody = on ("lock_melody");
        want.melody = ! locked.melody && on ("gen_melody"); want.counter = ! on ("lock_counter"); want.bass = ! on ("lock_bass"); want.strum = ! on ("lock_strum"); want.arp = ! on ("lock_arp");
        locked.melody = true;   // la melodia solo se rehace si se pidio
        if (! on ("lock_melody") && on ("gen_melody")) locked.melody = false;
    }
    compose (comp, settings(), want, locked, voiceCfg(), hostBpm.load());
    publish();
}

void SoulTheoryProcessor::revoiceOnly()
{
    if (comp.chords.empty()) return;
    auto s = settings();
    st::revoice (comp, s);
    st::rebuildChordNotes (comp, s, voiceCfg(), hostBpm.load());
    // el strum y el arpegio siguen al voicing
    Flags want; want.chords = want.melody = want.counter = want.bass = false; want.strum = ! on ("lock_strum"); want.arp = ! on ("lock_arp");
    Flags locked; locked.chords = true; locked.melody = locked.counter = locked.bass = true;
    compose (comp, s, want, locked, voiceCfg(), hostBpm.load());
    publish();
}

void SoulTheoryProcessor::setChordType (int index, int rootPc, int type, bool undoable)
{
    if (! juce::isPositiveAndBelow (index, (int) comp.chords.size()) || ! juce::isPositiveAndBelow (type, (int) st::chordTypes().size())) return;
    auto c = comp.chords[(size_t) index];
    const auto& t = st::chordTypes()[(size_t) type];
    c.root = st::pcOf (rootPc); c.fam = t.fam; c.iv = t.iv; c.suffix = t.label; c.bass = -1;
    c.roman = st::romanFor (st::pcOf (c.root - idx ("key")), c.fam);
    setChord (index, c, undoable);
}

void SoulTheoryProcessor::setChord (int index, const st::Chord& c, bool undoable)
{
    if (! juce::isPositiveAndBelow (index, (int) comp.chords.size())) return;
    if (undoable) pushUndo();
    auto old = comp.chords[(size_t) index];
    comp.chords[(size_t) index] = c;
    if (on ("scalelock")) st::diatonize (comp.chords[(size_t) index], settings());
    comp.chords[(size_t) index].start = old.start; comp.chords[(size_t) index].len = old.len; comp.chords[(size_t) index].locked = old.locked;
    auto s = settings();
    st::revoice (comp, s);
    st::rebuildChordNotes (comp, s, voiceCfg(), hostBpm.load());
    Flags want; want.chords = false; want.melody = false; want.counter = ! on ("lock_counter"); want.bass = ! on ("lock_bass"); want.strum = ! on ("lock_strum"); want.arp = ! on ("lock_arp");
    Flags locked; locked.chords = true; locked.melody = true;
    compose (comp, s, want, locked, voiceCfg(), hostBpm.load());
    publish();
}

void SoulTheoryProcessor::notesEdited()
{
    if (on ("scalelock")) { auto s = settings(); for (auto& n : comp.notes) if (! st::isVoice (n.part) && ! st::pcInScale (st::pcOf (n.pitch), s)) n.pitch = st::nearestInScale (n.pitch, s, {}); }
    publish();
}

void SoulTheoryProcessor::refresh (int group)
{
    if (group == 1) { pushUndo(); revoiceOnly(); return; }
    pushUndo();
    Flags want, locked;
    want.chords = group == 0; want.melody = group == 0 || group == 2 || group == 6; want.counter = want.melody;
    want.bass = group == 0 || group == 3 || group == 6; want.strum = group == 0 || group == 4 || group == 6; want.arp = group == 0 || group == 5 || group == 6;
    want.strum = want.strum && on ("gen_strum"); want.arp = want.arp && on ("gen_arp");
    locked.chords = on ("lock_chords"); locked.melody = on ("lock_melody"); locked.counter = on ("lock_counter"); locked.bass = on ("lock_bass"); locked.strum = on ("lock_strum"); locked.arp = on ("lock_arp");
    if (group == 2) { locked.melody = locked.melody; }
    compose (comp, settings(), want, locked, voiceCfg(), hostBpm.load());
    publish();
}

void SoulTheoryProcessor::publish()
{
    std::vector<Ev> ev;
    ev.reserve (comp.notes.size() * 2);
    for (auto& n : comp.notes)
    {
        const int L = layerOfPart (n.part);
        ev.push_back ({ n.start, n.pitch, n.vel, L, true });
        ev.push_back ({ n.start + juce::jmax (0.02, n.len), n.pitch, 0, L, false });
    }
    std::sort (ev.begin(), ev.end(), [] (const Ev& a, const Ev& b) { return a.beat < b.beat || (a.beat == b.beat && ! a.on && b.on); });
    {
        const juce::SpinLock::ScopedLockType sl (evLock);
        pending = std::move (ev); evLength = juce::jmax (1.0, comp.length);
        pendingVoicings = comp.voicings;
        hasPending = true;
    }
    ++compSerial;
}

int SoulTheoryProcessor::instFor (int layer) const { return (int) std::lround (pInst[juce::jlimit (0, 6, layer)]->load()); }

void SoulTheoryProcessor::prepareToPlay (double sampleRate, int block)
{
    fs = sampleRate;
    engine.prepare (fs);
    scratchL.assign ((size_t) juce::jmax (4096, block * 2), 0.0f); scratchR.assign (scratchL.size(), 0.0f);
    pos = 0; wasPlaying = false;
}

void SoulTheoryProcessor::stopAll (juce::MidiBuffer& out, int sample)
{
    for (int l = 0; l < numLayers; ++l)
        for (int n = 0; n < 128; ++n)
            if (active[l][n] > 0) { if (active[l][n] <= 16) out.addEvent (juce::MidiMessage::noteOff (active[l][n], n), sample); active[l][n] = 0; }
    engine.allOff();
}

// apagado (POWER off o bypass del DAW): corta todo, no suena nada y el audio de entrada pasa tal cual
void SoulTheoryProcessor::shutDown (juce::MidiBuffer& midi)
{
    juce::MidiBuffer out;
    if (! poweredDown)
    {
        stopAll (out, 0);
        for (int k = 0; k < auditionN; ++k) out.addEvent (juce::MidiMessage::noteOff (1, auditionNotes[(size_t) k]), 0);
        for (auto& h : triggerHeld) { for (int p : h) out.addEvent (juce::MidiMessage::noteOff (1, p), 0); h.clear(); }
        out.addEvent (juce::MidiMessage::allNotesOff (1), 0);
        engine.kill(); auditionN = 0; auditionLeft = 0;
        previewPlaying = false; playBeat = -1.0; wasPlaying = false; pos = 0;
        for (auto& b : activeBits) b = 0;
        poweredDown = true;
    }
    midi.swapWith (out);
}

void SoulTheoryProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd;
    const int n = buffer.getNumSamples();
    // eventos nuevos
    if (hasPending.load())
    {
        const juce::SpinLock::ScopedTryLockType tl (evLock);
        if (tl.isLocked()) { events.swap (pending); chordVoicingsAudio.swap (pendingVoicings); hasPending = false; }
    }
    // POWER apagado: silencio total (el audio que entra pasa sin tocar)
    if (pPower->load() < 0.5f) { shutDown (midi); return; }
    poweredDown = false;

    const bool sound = pSound->load() > 0.5f;              // sonido interno (si no, solo MIDI hacia tus VSTs)
    if (soundWasOn && ! sound) engine.kill();
    soundWasOn = sound;
    const int mask = listenMask.load();
    const bool perLayerCh = pMidiCh->load() > 0.5f;
    auto chOf = [&] (int layer) { return perLayerCh ? 1 + layer : 1; };

    // capas: volumen / mute / solo / escucha por pestana
    bool anySolo = false; for (int l = 0; l < 7; ++l) anySolo |= pSolo[l]->load() > 0.5f;
    bool layerOn[7];
    for (int l = 0; l < 7; ++l)
    {
        layerOn[l] = ! (pMute[l]->load() > 0.5f || (anySolo && pSolo[l]->load() < 0.5f) || ((mask >> l) & 1) == 0);
        engine.layerGain[(size_t) l] = layerOn[l] ? pVol[l]->load() * 0.55f : 0.0f;
    }
    engine.sat = pSat->load(); engine.tape = pTape->load(); engine.vinyl = pVinyl->load(); engine.room = pRoom->load();
    engine.master = juce::Decibels::decibelsToGain (pMaster->load());

    auto eOn = [&] (int layer, int note, int vel) { if (sound) engine.noteOn (layer, instFor (layer), note, vel); };
    auto eOff = [&] (int layer, int note) { if (sound) engine.noteOff (layer, note); };

    // teclado en pantalla + MIDI de entrada
    keyboard.processNextMidiBuffer (midi, 0, n, true);
    juce::MidiBuffer out;
    const int midiOut = (int) std::lround (pMidiOut->load());
    auto layerToOut = [&] (int layer) {
        if (! layerOn[layer] || midiOut == 0) return false; if (midiOut == 1) return true;
        static const int map[] = { -1, -1, 0, 1, 4, 5, 6 }; return map[midiOut] == layer; };
    const bool trig = pKb->load() > 0.5f;
    for (const auto meta : midi)
    {
        const auto m = meta.getMessage();
        if (m.isPitchWheel()) { engine.bend = (m.getPitchWheelValue() - 8192) / 8192.0f * 2.0f; out.addEvent (m, meta.samplePosition); continue; }
        if (m.isController() && m.getControllerNumber() == 1) { engine.mod = m.getControllerValue() / 127.0f; out.addEvent (m, meta.samplePosition); continue; }
        if (m.isNoteOn())
        {
            if (trig)
            {
                // teclas blancas desde C3: cada una dispara un acorde de la progresion
                static const int whiteIdx[12] = { 0, -1, 1, -1, 2, 3, -1, 4, -1, 5, -1, 6 };
                const int nn = m.getNoteNumber(); const int w = whiteIdx[nn % 12];
                const int ci = w < 0 ? -1 : (nn / 12 - 5) * 7 + w;
                if (juce::isPositiveAndBelow (ci, (int) chordVoicingsAudio.size()))
                {
                    triggeredChord = ci;
                    for (int p : chordVoicingsAudio[(size_t) ci]) { eOn (0, p, m.getVelocity()); if (midiOut != 0) out.addEvent (juce::MidiMessage::noteOn (1, p, m.getVelocity()), meta.samplePosition); }
                    triggerHeld[nn] = chordVoicingsAudio[(size_t) ci];
                }
            }
            else { eOn (0, m.getNoteNumber(), m.getVelocity()); auto mm = m; mm.setChannel (1); out.addEvent (mm, meta.samplePosition); }
        }
        else if (m.isNoteOff())
        {
            if (trig) { auto& h = triggerHeld[m.getNoteNumber()]; for (int p : h) { eOff (0, p); out.addEvent (juce::MidiMessage::noteOff (1, p), meta.samplePosition); } h.clear(); }
            else { eOff (0, m.getNoteNumber()); auto mm = m; mm.setChannel (1); out.addEvent (mm, meta.samplePosition); }
        }
    }
    if (std::abs (uiBend.load()) > 0.001f) engine.bend = uiBend.load() * 2.0f;
    if (uiMod.load() > 0.001f) engine.mod = uiMod.load();

    // escuchar un acorde (clic en la tarjeta / perillas): suena adentro y sale por MIDI
    {
        const int a = auditionReq.exchange (-1);
        if (a >= 0 && juce::isPositiveAndBelow (a, (int) chordVoicingsAudio.size()))
        {
            for (int k = 0; k < auditionN; ++k) { eOff (0, auditionNotes[(size_t) k]); if (midiOut != 0) out.addEvent (juce::MidiMessage::noteOff (1, auditionNotes[(size_t) k]), 0); }
            const auto& vv = chordVoicingsAudio[(size_t) a]; auditionN = juce::jmin (12, (int) vv.size());
            for (int k = 0; k < auditionN; ++k)
            {
                auditionNotes[(size_t) k] = vv[(size_t) k]; eOn (0, vv[(size_t) k], 92);
                if (midiOut != 0) out.addEvent (juce::MidiMessage::noteOn (1, vv[(size_t) k], (juce::uint8) 92), juce::jmin (n - 1, 1));
            }
            auditionLeft = (int) (fs * 1.4);
        }
        if (auditionLeft > 0)
        {
            auditionLeft -= n;
            if (auditionLeft <= 0) { for (int k = 0; k < auditionN; ++k) { eOff (0, auditionNotes[(size_t) k]); if (midiOut != 0) out.addEvent (juce::MidiMessage::noteOff (1, auditionNotes[(size_t) k]), 0); } auditionN = 0; }
        }
    }
    // transporte
    zf::HostTime ht; ht.update (getPlayHead(), n, fs);
    hostBpm = ht.bpm;
    const bool hostPlay = ht.playing && ht.hasPpq;
    if (hostPlay && previewPlaying.load()) previewPlaying = false;            // si el DAW arranca, manda el DAW
    if (hostWasPlaying && ! hostPlay) { stopAll (out, 0); pos = 0; }          // el DAW paro: se corta todo
    hostWasPlaying = hostPlay;
    const bool playing = hostPlay || previewPlaying.load();
    const double bpm = hostPlay ? ht.bpm : (ht.hasPpq ? ht.bpm : (double) pBpm->load());
    const double beatsPerSample = bpm / 60.0 / fs;
    const double L = evLength;
    if (playing && ! events.empty())
    {
        double b0;
        if (hostPlay) b0 = std::fmod (ht.ppq, L); else b0 = pos;
        if (! wasPlaying || (hostPlay && lastHostPpq >= 0 && std::abs (ht.ppq - lastHostPpq - n * beatsPerSample) > 0.05)) stopAll (out, 0);   // salto de posicion
        const double b1 = b0 + n * beatsPerSample;
        auto fire = [&] (double from, double to, double offsetBeats)
        {
            auto it = std::lower_bound (events.begin(), events.end(), from, [] (const Ev& e, double v) { return e.beat < v; });
            for (; it != events.end() && it->beat < to; ++it)
            {
                const int sp = juce::jlimit (0, n - 1, (int) ((it->beat - from + offsetBeats) / beatsPerSample));
                auto& a = active[it->layer][it->note];
                if (it->on)
                {
                    if (a > 0) { eOff (it->layer, it->note); out.addEvent (juce::MidiMessage::noteOff (a, it->note), sp); }
                    eOn (it->layer, it->note, it->vel);
                    if (layerToOut (it->layer)) { a = chOf (it->layer); out.addEvent (juce::MidiMessage::noteOn (a, it->note, (juce::uint8) juce::jlimit (1, 127, it->vel)), sp); }
                    else a = 100 + it->layer;   // marcada (sonido interno) sin salida MIDI
                }
                else if (a > 0)
                {
                    eOff (it->layer, it->note);
                    if (a <= 16) out.addEvent (juce::MidiMessage::noteOff (a, it->note), sp);
                    a = 0;
                }
            }
        };
        if (b1 <= L) fire (b0, b1, 0);
        else { fire (b0, L, 0); stopAll (out, juce::jlimit (0, n - 1, (int) ((L - b0) / beatsPerSample))); fire (0, b1 - L, L - b0); }
        pos = std::fmod (b1, L);
        playBeat = hostPlay ? std::fmod (ht.ppq + n * beatsPerSample, L) : pos;
        lastHostPpq = hostPlay ? ht.ppq : -1;
    }
    else
    {
        if (wasPlaying) stopAll (out, 0);
        if (! previewPlaying.load()) pos = 0;
        playBeat = -1.0; lastHostPpq = -1;
    }
    wasPlaying = playing && ! events.empty();

    // audio: lo que entra pasa tal cual (es un efecto) y, si el sonido interno esta prendido, se suma el synth
    for (int c = getTotalNumInputChannels(); c < buffer.getNumChannels(); ++c) buffer.clear (c, 0, n);
    if (sound || engine.anyVoice())
    {
        if ((int) scratchL.size() < n) { scratchL.resize ((size_t) n); scratchR.resize ((size_t) n); }   // no deberia pasar
        engine.render (scratchL.data(), scratchR.data(), n);
        if (buffer.getNumChannels() > 1) { buffer.addFrom (0, 0, scratchL.data(), n); buffer.addFrom (1, 0, scratchR.data(), n); }
        else for (int i = 0; i < n; ++i) buffer.getWritePointer (0)[i] += 0.5f * (scratchL[(size_t) i] + scratchR[(size_t) i]);
    }

    // notas que suenan (para el teclado de la interfaz)
    std::array<juce::uint32, 4> bits {};
    auto mark = [&] (int k) { if (juce::isPositiveAndBelow (k, 128)) bits[(size_t) (k >> 5)] |= 1u << (k & 31); };
    if (sound) { for (int k = 0; k < 128; ++k) if (engine.noteActive (k)) mark (k); }
    else
    {
        for (int l = 0; l < numLayers; ++l) if (l < 7 && layerOn[l]) for (int k = 0; k < 128; ++k) if (active[l][k] > 0) mark (k);
        for (int k = 0; k < auditionN; ++k) mark (auditionNotes[(size_t) k]);
        for (auto& h : triggerHeld) for (int p : h) mark (p);
    }
    for (int i = 0; i < 4; ++i) activeBits[(size_t) i] = bits[(size_t) i];

    midi.swapWith (out);
}

// ------------------------------------------------------------------ MIDI
juce::File SoulTheoryProcessor::exportLayer (int part, bool showFile)
{
    auto dir = hk::midiFolder ("SOUL THEORY");
    const juce::String base = "SOUL THEORY - " + keyName() + " - " + juce::String (genres()[(size_t) idx ("genre")].name);
    const double bpm = hostBpm.load();
    juce::File f;
    if (part == -1)
    {
        // arreglo completo: una pista por capa
        juce::MidiFile mf; mf.setTicksPerQuarterNote (960);
        juce::MidiMessageSequence tempo; tempo.addEvent (juce::MidiMessage::tempoMetaEvent ((int) (60000000.0 / bpm)), 0);
        const int bb = (int) barBeats(); tempo.addEvent (juce::MidiMessage::timeSignatureMetaEvent (idx ("timesig") >= 2 ? bb * 2 : bb, idx ("timesig") >= 2 ? 8 : 4), 0);
        mf.addTrack (tempo);
        for (int L = 0; L < 7; ++L)
        {
            juce::MidiMessageSequence seq;
            seq.addEvent (juce::MidiMessage::textMetaEvent (3, layerNames()[L]), 0);
            for (auto& n : comp.notes)
                if (layerOfPart (n.part) == L)
                {
                    seq.addEvent (juce::MidiMessage::noteOn (1 + L, n.pitch, (juce::uint8) juce::jlimit (1, 127, n.vel)), n.start * 960.0);
                    seq.addEvent (juce::MidiMessage::noteOff (1 + L, n.pitch), (n.start + n.len) * 960.0);
                }
            seq.updateMatchedPairs();
            if (seq.getNumEvents() > 1) mf.addTrack (seq);
        }
        f = dir.getNonexistentChildFile (base + " - Complete Arrangement", ".mid", false);
        juce::FileOutputStream os (f); if (os.openedOk()) mf.writeTo (os);
    }
    else
    {
        hk::Notes sel;
        for (auto& n : comp.notes) if ((part == 0 && isVoice (n.part)) || n.part == part) sel.push_back (n);
        const juce::String nm = part == 0 ? juce::String ("Chords") : partName (part);
        f = dir.getNonexistentChildFile (base + " - " + nm, ".mid", false);
        hk::writeMidi (sel, bpm, f, false, nm);
    }
    if (showFile && f.existsAsFile()) f.revealToUser();
    return f;
}

juce::File SoulTheoryProcessor::exportVoice (int voice, bool showFile)
{
    hk::Notes sel; for (auto& n : comp.notes) if (n.part == pVoice0 + voice) sel.push_back (n);
    auto f = hk::midiFolder ("SOUL THEORY").getNonexistentChildFile ("SOUL THEORY - " + keyName() + " - Harmony Voice " + juce::String (voice + 1), ".mid", false);
    hk::writeMidi (sel, hostBpm.load(), f, false, "Voice " + juce::String (voice + 1));
    if (showFile && f.existsAsFile()) f.revealToUser();
    return f;
}

// ------------------------------------------------------------------ estado (incluye la composicion editada)
void SoulTheoryProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto st = apvts.copyState();
    st.setProperty ("presetName", currentName, nullptr);
    st.setProperty ("uiScale", uiScale.load(), nullptr);
    st.setProperty ("melSeed", (int) melSeed, nullptr); st.setProperty ("detailSeed", (int) detailSeed, nullptr);
    juce::ValueTree c ("COMP");
    c.setProperty ("length", comp.length, nullptr);
    for (auto& s : comp.sections) { juce::ValueTree x ("SEC"); x.setProperty ("n", s.name, nullptr); x.setProperty ("s", s.start, nullptr); x.setProperty ("l", s.len, nullptr); c.appendChild (x, nullptr); }
    for (auto& ch : comp.chords)
    {
        juce::ValueTree x ("CH");
        x.setProperty ("r", ch.root, nullptr); x.setProperty ("f", ch.fam, nullptr); x.setProperty ("b", ch.bass, nullptr);
        x.setProperty ("s", ch.start, nullptr); x.setProperty ("l", ch.len, nullptr); x.setProperty ("ro", ch.roman, nullptr); x.setProperty ("su", ch.suffix, nullptr);
        x.setProperty ("lk", ch.locked, nullptr); x.setProperty ("d", ch.deg, nullptr);
        juce::String iv; for (int i : ch.iv) iv << i << " "; x.setProperty ("iv", iv.trim(), nullptr);
        c.appendChild (x, nullptr);
    }
    juce::MemoryOutputStream mo;
    for (auto& n : comp.notes) { mo.writeInt (n.pitch); mo.writeDouble (n.start); mo.writeDouble (n.len); mo.writeInt (n.vel); mo.writeInt (n.part); }
    c.setProperty ("notes", mo.getMemoryBlock().toBase64Encoding(), nullptr);
    st.appendChild (c, nullptr);
    if (auto xml = st.createXml()) copyXmlToBinary (*xml, dest);
}

void SoulTheoryProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto st = juce::ValueTree::fromXml (*xml);
            currentName = st.getProperty ("presetName", "Default").toString();
            uiScale = (float) st.getProperty ("uiScale", 1.0f);
            melSeed = (juce::uint32) (int) st.getProperty ("melSeed", 1); detailSeed = (juce::uint32) (int) st.getProperty ("detailSeed", 1);
            auto c = st.getChildWithName ("COMP");
            if (c.isValid()) st.removeChild (c, nullptr);
            apvts.replaceState (st);
            if (c.isValid())
            {
                Composition nc; nc.length = (double) c.getProperty ("length", 16.0);
                for (auto x : c)
                {
                    if (x.hasType ("SEC")) nc.sections.push_back ({ x.getProperty ("n").toString(), (double) x.getProperty ("s"), (double) x.getProperty ("l") });
                    if (x.hasType ("CH"))
                    {
                        Chord ch; ch.root = x.getProperty ("r"); ch.fam = x.getProperty ("f"); ch.bass = x.getProperty ("b"); ch.start = x.getProperty ("s"); ch.len = x.getProperty ("l");
                        ch.roman = x.getProperty ("ro").toString(); ch.suffix = x.getProperty ("su").toString(); ch.locked = x.getProperty ("lk"); ch.deg = x.getProperty ("d");
                        for (auto& t : juce::StringArray::fromTokens (x.getProperty ("iv").toString(), " ", "")) if (t.isNotEmpty()) ch.iv.push_back (t.getIntValue());
                        nc.chords.push_back (ch);
                    }
                }
                juce::MemoryBlock mb; mb.fromBase64Encoding (c.getProperty ("notes").toString());
                juce::MemoryInputStream mi (mb, false);
                while (! mi.isExhausted()) { hk::Note n; n.pitch = mi.readInt(); n.start = mi.readDouble(); n.len = mi.readDouble(); n.vel = mi.readInt(); n.part = mi.readInt(); nc.notes.push_back (n); }
                if (! nc.chords.empty())
                {
                    comp = nc;
                    st::revoice (comp, settings());
                    history.clear();
                    publish();
                    return;
                }
            }
            generate (false);
        }
}

// ------------------------------------------------------------------ presets de fabrica (3 por genero)
void SoulTheoryProcessor::buildPresets()
{
    struct P { const char* name; int key, scale, emo; };
    const P table[15][3] = {
        { { "Golden Soul", 5, 1, 0 }, { "Velvet Sunday", 3, 0, 2 }, { "Midnight Pocket", 9, 2, 1 } },
        { { "Blue Hour", 10, 0, 0 }, { "Glass Skyline", 2, 1, 4 }, { "Modern Standard", 7, 0, 3 } },
        { { "Smoky Club", 5, 0, 0 }, { "Ballroom Minor", 0, 4, 1 }, { "Swing Street", 10, 0, 3 } },
        { { "Sunday Morning", 8, 0, 3 }, { "Choir Lift", 1, 0, 6 }, { "Testimony", 5, 1, 0 } },
        { { "Silk Sheets", 1, 0, 2 }, { "Slow Jam", 7, 1, 2 }, { "After Hours", 4, 1, 1 } },
        { { "Neon Haze", 0, 1, 4 }, { "Cold Mirror", 11, 7, 5 }, { "Floating", 2, 6, 0 } },
        { { "Vintage Heart", 0, 0, 0 }, { "Brick Walls", 9, 2, 1 }, { "Southern Porch", 7, 3, 3 } },
        { { "Detroit Bounce", 0, 0, 3 }, { "Sweet Talk", 5, 0, 2 }, { "Hitsville Minor", 9, 1, 0 } },
        { { "Rainy Window", 3, 0, 1 }, { "Cassette Dreams", 9, 2, 0 }, { "Dusty Room", 5, 0, 0 } },
        { { "Library Loop", 2, 2, 0 }, { "Crate Morning", 10, 0, 3 }, { "Vinyl Philosophy", 7, 1, 1 } },
        { { "Concrete Soul", 0, 1, 5 }, { "Basement Tape", 4, 1, 1 }, { "Golden Era", 5, 2, 0 } },
        { { "Praise Break", 3, 0, 6 }, { "Upper Room", 11, 0, 3 }, { "Altar Call", 7, 1, 0 } },
        { { "Sunset Drive", 2, 0, 0 }, { "Ocean Breeze", 9, 6, 2 }, { "Rooftop Wine", 5, 1, 0 } },
        { { "Opening Credits", 0, 1, 5 }, { "Long Goodbye", 8, 0, 1 }, { "Rising Light", 4, 6, 3 } },
        { { "Fractured Glass", 6, 2, 4 }, { "Quartal Space", 0, 6, 4 }, { "Odd Orbit", 10, 5, 5 } } };
    // instrumentos sugeridos por genero: acordes, melodia, bajo, strum, arp
    const int inst[15][5] = {
        { iRhodes, iPiano, iEBass, iGuitar, iWurli }, { iPiano, iRhodes, iUpright, iGuitar, iWurli }, { iPiano, iSoftLead, iUpright, iGuitar, iPiano },
        { iOrgan, iPiano, iEBass, iGuitar, iRhodes }, { iRhodes, iSoftLead, iSub, iGuitar, iWurli }, { iPad, iRhodes, iSub, iGuitar, iWurli },
        { iPiano, iRhodes, iEBass, iGuitar, iOrgan }, { iPiano, iSoftLead, iEBass, iGuitar, iPiano }, { iRhodes, iPiano, iUpright, iGuitar, iWurli },
        { iRhodes, iPiano, iUpright, iGuitar, iWurli }, { iPiano, iRhodes, iSub, iGuitar, iStrings }, { iOrgan, iPiano, iEBass, iGuitar, iRhodes },
        { iRhodes, iSoftLead, iEBass, iGuitar, iWurli }, { iStrings, iPiano, iSub, iGuitar, iPad }, { iPiano, iRhodes, iUpright, iGuitar, iWurli } };
    factory.clear(); presetList.clear();
    for (int g = 0; g < 15; ++g)
        for (int k = 0; k < 3; ++k)
        {
            const auto& p = table[g][k];
            zf::FactoryPreset fp; fp.category = genres()[(size_t) g].name; fp.name = p.name;
            fp.values = { { "key", (float) p.key }, { "scale", (float) p.scale }, { "genre", (float) g }, { "emotion", (float) p.emo },
                          { "seed", (float) (1000 + g * 37 + k * 11) }, { "bars", k == 2 ? 2.0f : 1.0f },
                          { "inst_chords", (float) inst[g][0] }, { "inst_melody", (float) inst[g][1] }, { "inst_bass", (float) inst[g][2] }, { "inst_strum", (float) inst[g][3] }, { "inst_arp", (float) inst[g][4] },
                          { "complexity", 0.55f + 0.1f * k }, { "harmonic", 0.45f + 0.15f * k }, { "swing", genres()[(size_t) g].swing > 0.3f ? 0.6f : 0.4f },
                          { "tape", g == 8 || g == 10 ? 0.55f : 0.3f }, { "vinyl", g == 8 || g == 10 || g == 9 ? 0.35f : 0.1f }, { "room", g == 13 || g == 3 ? 0.55f : 0.35f },
                          { "gen_strum", g == 2 || g == 12 ? 0.0f : 1.0f }, { "gen_arp", g == 13 || g == 5 || g == 8 ? 1.0f : 0.0f },
                          { "mute_strum", g == 2 ? 1.0f : 0.0f } };
            factory.push_back (fp);
            presetList.push_back ({ fp.category, fp.name });
        }
}

void SoulTheoryProcessor::loadPreset (int i)
{
    if (! juce::isPositiveAndBelow (i, (int) factory.size())) return;
    pushUndo();
    applyFactory (i);
    melSeed = (juce::uint32) (777 + i * 13); detailSeed = (juce::uint32) (555 + i * 7);
    Flags want, locked; locked.chords = locked.melody = locked.counter = locked.bass = locked.strum = locked.arp = false;
    want.strum = on ("gen_strum"); want.arp = on ("gen_arp");
    comp = Composition();
    compose (comp, settings(), want, locked, voiceCfg(), hostBpm.load());
    publish();
}

juce::AudioProcessorEditor* SoulTheoryProcessor::createEditor() { return new SoulTheoryEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new SoulTheoryProcessor(); }
