#include "Processor.h"
#include "Editor.h"

using namespace zf;

const juce::StringArray AudioToMidiProcessor::quantNames { "Off", "1/1", "1/2", "1/4", "1/8", "1/16", "1/32", "1/4 T", "1/8 T", "1/16 T" };

static std::unique_ptr<APF> a2mPct (const juce::String& id, const juce::String& name, float def) { return pFloat (id, name, { 0.0f, 100.0f, 1.0f }, def, "%", 0); }

Layout AudioToMidiProcessor::layout()
{
    Layout l;
    l.add (pFloat ("inGain", "Gain", { -24.0f, 24.0f, 0.1f }, 0.0f, "dB"));
    l.add (pBool ("monitor", "Monitoring", true));
    l.add (pFloat ("gate", "Noise Threshold", { -80.0f, -20.0f, 0.5f }, -55.0f, "dB"));
    l.add (pChoice ("mode", "Mode", { "Nota Individual", "Acordes" }, 0));
    l.add (pBool ("realtime", "Tiempo Real", true));
    l.add (pBool ("scaleCorr", "Correccion de Escala", true));
    l.add (pBool ("chordDetect", "Deteccion de Acordes", true));
    l.add (a2mPct ("pitchSens", "Pitch", 85));
    l.add (a2mPct ("chordSens", "Chords", 75));
    l.add (a2mPct ("noiseRej", "Noise", 45));
    l.add (a2mPct ("onsetSens", "Onset", 60));
    l.add (pFloat ("minNote", "Min Note", { 30.0f, 400.0f, 1.0f }, 70.0f, "ms", 0));
    l.add (a2mPct ("smooth", "Smooth", 40));
    l.add (a2mPct ("noteSep", "Separation", 50));
    l.add (pChoice ("scaleMode", "Scale Mode", { "Libre", "Escala", "Auto" }, 0));   // por defecto no se toca nada
    l.add (pChoice ("key", "Tonalidad", { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }, 0));
    l.add (pChoice ("scale", "Escala", { "Mayor", "Menor (Natural)", "Menor Armonica", "Menor Melodica", "Dorica", "Frigia", "Lidia", "Mixolidia", "Locria" }, 1));
    l.add (a2mPct ("correction", "Correccion de Escala", 100));
    l.add (pChoice ("quant", "Cuantizar", quantNames, 4));
    l.add (a2mPct ("swing", "Swing", 0));
    l.add (a2mPct ("humanize", "Humanize", 12));
    l.add (pFloat ("velocity", "Velocidad", { 0.0f, 200.0f, 1.0f }, 100.0f, "%", 0));
    l.add (pChoice ("listen", "Listen", { "Audio", "MIDI", "Audio + MIDI" }, 2));
    l.add (pFloat ("playVol", "Playback", { -30.0f, 6.0f, 0.1f }, -3.0f, "dB"));
    l.add (pFloat ("bpm", "Tempo (sin DAW)", { 50.0f, 200.0f, 1.0f }, 120.0f, "", 0));
    l.add (pBool ("alignBar", "Align to Bar", true));
    l.add (pBool ("power", "Power", true));
    return l;
}

AudioToMidiProcessor::AudioToMidiProcessor()
    : ProcessorBase (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true).withOutput ("Output", juce::AudioChannelSet::stereo(), true), layout(), "HustleAudioToMidi"),
      juce::Thread ("HUSTLE A2M analysis")
{
    uiScale = 0.8f;
    pGain = apvts.getRawParameterValue ("inGain"); pMonitor = apvts.getRawParameterValue ("monitor"); pPower = apvts.getRawParameterValue ("power");
    pListen = apvts.getRawParameterValue ("listen"); pPlayVol = apvts.getRawParameterValue ("playVol"); pBpm = apvts.getRawParameterValue ("bpm"); pAlign = apvts.getRawParameterValue ("alignBar");
    keepOnPreset.addArray ({ "inGain", "monitor" });
    factory = {
        { "Voz", "Voz / Tarareo",        { { "mode", 0 }, { "pitchSens", 85 }, { "smooth", 45 }, { "noteSep", 45 }, { "minNote", 80 } } },
        { "Voz", "Voz con Vibrato",      { { "mode", 0 }, { "pitchSens", 80 }, { "smooth", 70 }, { "noteSep", 30 }, { "minNote", 100 } } },
        { "Instrumento", "Bajo",         { { "mode", 0 }, { "pitchSens", 75 }, { "smooth", 30 }, { "noteSep", 60 }, { "minNote", 60 }, { "gate", -50 } } },
        { "Instrumento", "Guitarra Melodia", { { "mode", 0 }, { "pitchSens", 80 }, { "smooth", 25 }, { "noteSep", 70 }, { "onsetSens", 75 } } },
        { "Instrumento", "Synth Mono",   { { "mode", 0 }, { "pitchSens", 90 }, { "smooth", 15 }, { "noteSep", 80 }, { "minNote", 40 } } },
        { "Acordes", "Piano",            { { "mode", 1 }, { "chordSens", 75 }, { "noiseRej", 45 }, { "onsetSens", 65 } } },
        { "Acordes", "Rhodes / EP",      { { "mode", 1 }, { "chordSens", 70 }, { "noiseRej", 50 }, { "onsetSens", 55 } } },
        { "Acordes", "Guitarra Acordes", { { "mode", 1 }, { "chordSens", 80 }, { "noiseRej", 40 }, { "onsetSens", 70 }, { "minNote", 90 } } },
        { "Acordes", "Pads",             { { "mode", 1 }, { "chordSens", 65 }, { "noiseRej", 55 }, { "onsetSens", 35 }, { "minNote", 200 } } },
    };
    currentName = "Voz / Tarareo";
    startThread (juce::Thread::Priority::low);
}

AudioToMidiProcessor::~AudioToMidiProcessor() { stopThread (3000); }

void AudioToMidiProcessor::prepareToPlay (double s, int)
{
    const bool changed = std::abs (s - fs) > 1.0 || rec.empty();
    fs = s;
    if (changed)
    {
        const juce::ScopedLock sl (resLock);
        loading = true;
        rec.assign ((size_t) (fs * maxSeconds) + 16, 0.0f);
        overview.assign (rec.size() / ovBlock + 2, 0.0f);
        recLen = 0; playPos = 0;
        ++generation;
        loading = false;
    }
    for (auto& v : voices) v = PV();
}

// ------------------------------------------------------------------ transporte
void AudioToMidiProcessor::startRecording()
{
    playing = false;
    // la grabacion arranca en el proximo bloque de audio (ahi se toma el tempo del DAW)
    std::fill (overview.begin(), overview.end(), 0.0f);
    recLen = 0; playPos = 0;
    ++generation;
    armFlag = true;
    recording = true;
}
void AudioToMidiProcessor::stopAll()
{
    const bool wasRec = recording.exchange (false);
    playing = false;
    if (wasRec && recLen.load() > fs * 0.2) requestAnalysis();
}
void AudioToMidiProcessor::togglePlay() { if (recording) return; if (playing) { playing = false; return; } if (playPos >= recLen) playPos = 0; publish(); playing = recLen.load() > 0; }
void AudioToMidiProcessor::clearAll()
{
    recording = false; playing = false;
    pushHistory();
    recLen = 0; playPos = 0; std::fill (overview.begin(), overview.end(), 0.0f);
    ++generation;
    detected.clear(); chords.clear(); keyRes = {}; notes.clear(); hasPre = false; manualEdits = false; correctedCount = 0;
    publish();
}

bool AudioToMidiProcessor::loadAudioFile (const juce::File& f, juce::String& err)
{
    juce::AudioFormatManager fm; fm.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> r (fm.createReaderFor (f));
    if (! r) { err = "No se pudo abrir el archivo de audio."; return false; }
    const double ratio = r->sampleRate / fs;
    const juce::int64 maxIn = (juce::int64) juce::jmin ((double) r->lengthInSamples, maxSeconds * r->sampleRate);
    juce::AudioBuffer<float> in ((int) r->numChannels, (int) maxIn);
    r->read (&in, 0, (int) maxIn, 0, true, true);
    std::vector<float> mono ((size_t) maxIn);
    for (int c = 0; c < in.getNumChannels(); ++c) for (int i = 0; i < (int) maxIn; ++i) mono[(size_t) i] += in.getSample (c, i) / (float) in.getNumChannels();
    const int outLen = (int) juce::jmin ((double) rec.size() - 16, maxIn / ratio);
    recording = false; playing = false;
    loading = true;
    {
        const juce::ScopedLock sl (resLock);
        juce::LagrangeInterpolator li;
        li.process (ratio, mono.data(), rec.data(), outLen);
        std::fill (overview.begin(), overview.end(), 0.0f);
        for (int i = 0; i < outLen; ++i) { auto& o = overview[(size_t) (i / ovBlock)]; o = juce::jmax (o, std::abs (rec[(size_t) i])); }
        recLen = outLen; playPos = 0;
        recBpm = (double) val ("bpm"); recOffsetBeats = 0.0;
        ++generation;
    }
    loading = false;
    requestAnalysis();
    return true;
}

juce::File AudioToMidiProcessor::saveSession()
{
    auto dir = hk::midiFolder ("AudioToMidi").getChildFile ("Session " + juce::Time::getCurrentTime().formatted ("%Y-%m-%d %H%M%S"));
    dir.createDirectory();
    if (recLen.load() > 0)
    {
        juce::WavAudioFormat wav;
        if (auto os = std::unique_ptr<juce::OutputStream> (dir.getChildFile ("audio.wav").createOutputStream()))
            if (auto w = std::unique_ptr<juce::AudioFormatWriter> (wav.createWriterFor (os.get(), fs, 1, 24, {}, 0)))
            { os.release(); const float* ch[1] = { rec.data() }; w->writeFromFloatArrays (ch, 1, recLen.load()); }
    }
    hk::writeMidi (notes, bpm(), dir.getChildFile ("transcription.mid"));
    return dir;
}

// ------------------------------------------------------------------ analisis
a2m::Params AudioToMidiProcessor::params() const
{
    a2m::Params p;
    p.mode = idx ("mode");
    p.pitchSens = val ("pitchSens") / 100.0f; p.chordSens = val ("chordSens") / 100.0f; p.noiseRej = val ("noiseRej") / 100.0f;
    p.onsetSens = val ("onsetSens") / 100.0f; p.minNoteMs = val ("minNote"); p.smooth = val ("smooth") / 100.0f; p.noteSep = val ("noteSep") / 100.0f;
    p.gateDb = val ("gate");
    return p;
}

void AudioToMidiProcessor::requestAnalysis() { job = 1; progress = 0.0f; notify(); }
void AudioToMidiProcessor::requestResegment() { if (job.load() == 0) job = 2; notify(); }

void AudioToMidiProcessor::run()
{
    while (! threadShouldExit())
    {
        wait (120);
        if (threadShouldExit()) break;
        const int j = job.load();
        const bool live = recording.load() && on ("realtime");
        if (j == 0 && ! live) continue;
        if (loading.load()) continue;
        int jobType = j;
        {
            const juce::ScopedLock sl (resLock);   // rec no se realoca mientras se lee
            if (anGeneration != generation.load()) { an.reset (fs); fedSamples = 0; anGeneration = generation.load(); }
            const int avail = recLen.load();
            if (avail < fedSamples) { an.reset (fs); fedSamples = 0; }
            while (fedSamples < avail && ! threadShouldExit())
            {
                const int n = juce::jmin (8192, avail - fedSamples);
                an.feed (rec.data() + fedSamples, n);
                fedSamples += n;
            }
        }
        const auto P = params();
        auto cancel = [this] { return threadShouldExit() || anGeneration != generation.load(); };
        // progreso aproximado mientras se calculan los cuadros
        if (P.mode == 0) { an.computeMono (cancel); progress = j == 1 ? 0.6f : progress.load(); }
        else { an.computePoly (cancel); progress = j == 1 ? 0.6f : progress.load(); }
        if (cancel()) continue;
        auto dn = P.mode == 0 ? an.segmentMono (P) : an.segmentPoly (P);
        const double spBar = 4.0 * 60.0 / recBpm.load();
        auto ch = on ("chordDetect") ? a2m::Analyzer::chords (dn, P.mode, spBar) : std::vector<a2m::ChordSeg>();
        auto kr = a2m::Analyzer::detectKey (dn, ch);
        {
            const juce::ScopedLock sl (resLock);
            resNotes = std::move (dn); resChords = std::move (ch); resKey = kr;
        }
        if (job.load() == j) job = 0;
        lastJob = jobType;
        progress = -1.0f;
        ++resultVersion;
    }
}

bool AudioToMidiProcessor::pullResults()
{
    if (resultVersion.load() == pulledVersion) return false;
    pulledVersion = resultVersion.load();
    {
        const juce::ScopedLock sl (resLock);
        chords = resChords; keyRes = resKey;
        // con ediciones a mano, solo ANALYZE (o grabar de nuevo) reemplaza las notas
        if (! manualEdits || lastJob == 1 || recording.load())
        {
            if (manualEdits && lastJob == 1) pushHistory();
            detected = resNotes;
            rebuildNotes();
        }
    }
    return true;
}

int AudioToMidiProcessor::activeKey() const
{
    const int m = idx ("scaleMode");
    if (m == 0) return -1;
    if (m == 1) return idx ("key");
    return keyRes.key;
}
int AudioToMidiProcessor::activeScale() const { return idx ("scaleMode") == 2 && keyRes.key >= 0 ? keyRes.scale : idx ("scale"); }

double AudioToMidiProcessor::gridBeats() const
{
    static const double g[] = { 0, 4, 2, 1, 0.5, 0.25, 0.125, 2.0 / 3.0, 1.0 / 3.0, 1.0 / 6.0 };
    return g[juce::jlimit (0, 9, idx ("quant"))];
}

void AudioToMidiProcessor::rebuildNotes()
{
    hk::Notes base; correctedCount = 0; vibratoCount = 0; slideCount = 0;
    const int k = activeKey(), sc = activeScale();
    const bool corr = on ("scaleCorr") && k >= 0;
    for (auto& d : detected)
    {
        hk::Note n; bool ch = false;
        n.pitch = corr ? a2m::correct (d, k, sc, val ("correction") / 100.0f, ch) : d.pitch;
        if (ch) ++correctedCount;
        vibratoCount += d.vibrato; slideCount += d.slide;
        n.start = secToBeats (d.t0); n.len = juce::jmax (0.05, (d.t1 - d.t0) * bpm() / 60.0); n.vel = d.vel;
        base.push_back (n);
    }
    preTransform = base; hasPre = true; manualEdits = false;
    applyTransform();
}

void AudioToMidiProcessor::beginTransform()
{
    if (! hasPre) { pushHistory(); preTransform = notes; hasPre = true; }
    applyTransform();
}

void AudioToMidiProcessor::applyTransform()
{
    if (! hasPre) return;
    notes = preTransform;
    if (idx ("quant") > 0) hk::quantize (notes, gridBeats(), 1.0f, false, val ("swing") / 100.0f);
    if (val ("humanize") > 0) hk::humanize (notes, val ("humanize") / 100.0f, false, 1234);
    const float vs = val ("velocity") / 100.0f;
    for (auto& n : notes) n.vel = juce::jlimit (1, 127, (int) std::round (n.vel * vs));
    publish();
}

juce::File AudioToMidiProcessor::writeMidiFile (bool selectedOnly)
{
    juce::String nm = "AudioToMidi " + juce::Time::getCurrentTime().formatted ("%H%M%S");
    const int k = activeKey();
    if (k >= 0) nm << " " << hk::noteName (k, flats()) << " " << hk::scaleNames()[activeScale()];
    auto f = hk::midiFolder ("AudioToMidi").getChildFile (juce::File::createLegalFileName (nm) + ".mid");
    return hk::writeMidi (notes, bpm(), f, selectedOnly, "HUSTLE AUDIO TO MIDI") ? f : juce::File();
}

void AudioToMidiProcessor::publish()
{
    std::vector<std::array<float, 4>> ev;
    for (auto& n : notes)
    {
        ev.push_back ({ (float) beatsToSec (n.start), (float) n.pitch, (float) n.vel, 1.0f });
        ev.push_back ({ (float) beatsToSec (n.start + n.len), (float) n.pitch, 0.0f, 0.0f });
    }
    std::sort (ev.begin(), ev.end(), [] (const auto& a, const auto& b) { return a[0] < b[0] || (a[0] == b[0] && a[3] < b[3]); });
    const juce::SpinLock::ScopedLockType sl (nlock);
    pendingEv = std::move (ev); hasPendingEv = true;
}

// ------------------------------------------------------------------ estado
void AudioToMidiProcessor::writeNotesToState()
{
    auto st = apvts.state;
    st.removeChild (st.getChildWithName ("A2M"), nullptr);
    juce::ValueTree t ("A2M");
    t.setProperty ("bpm", bpm(), nullptr); t.setProperty ("off", recOffsetBeats.load(), nullptr);
    t.setProperty ("key", keyRes.key, nullptr); t.setProperty ("scale", keyRes.scale, nullptr); t.setProperty ("conf", keyRes.conf, nullptr);
    for (auto& n : notes) { juce::ValueTree x ("N"); x.setProperty ("p", n.pitch, nullptr); x.setProperty ("s", n.start, nullptr); x.setProperty ("l", n.len, nullptr); x.setProperty ("v", n.vel, nullptr); t.appendChild (x, nullptr); }
    for (auto& c : chords) { juce::ValueTree x ("C"); x.setProperty ("a", c.t0, nullptr); x.setProperty ("b", c.t1, nullptr); x.setProperty ("n", c.name, nullptr); x.setProperty ("c", c.conf, nullptr); t.appendChild (x, nullptr); }
    st.appendChild (t, nullptr);
}

void AudioToMidiProcessor::readNotesFromState()
{
    auto t = apvts.state.getChildWithName ("A2M");
    if (! t.isValid()) return;
    recBpm = (double) t.getProperty ("bpm", 120.0); recOffsetBeats = (double) t.getProperty ("off", 0.0);
    keyRes.key = t.getProperty ("key", -1); keyRes.scale = t.getProperty ("scale", 1); keyRes.conf = t.getProperty ("conf", 0.0f);
    notes.clear(); chords.clear();
    for (auto x : t)
    {
        if (x.hasType ("N")) notes.push_back ({ (int) x["p"], (double) x["s"], (double) x["l"], (int) x["v"] });
        else if (x.hasType ("C")) { a2m::ChordSeg c; c.t0 = x["a"]; c.t1 = x["b"]; c.name = x["n"].toString(); c.conf = x["c"]; chords.push_back (c); }
    }
    hasPre = false; manualEdits = ! notes.empty();
    publish();
}

// ------------------------------------------------------------------ audio
void AudioToMidiProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd;
    midi.clear();
    const int n = buffer.getNumSamples(), nch = buffer.getNumChannels();
    host.update (getPlayHead(), n, fs);
    const float g = juce::Decibels::decibelsToGain (pGain->load());
    const bool mon = pMonitor->load() > 0.5f && pPower->load() > 0.5f;
    if (nlock.tryEnter()) { if (hasPendingEv) { std::swap (activeEv, pendingEv); hasPendingEv = false; evIdx = 0; for (auto& s : sounding) s = false; for (auto& v : voices) v.rel = true; } nlock.exit(); }

    if (armFlag.exchange (false))
    {
        recBpm = host.hasPpq ? host.bpm : (double) pBpm->load();
        recOffsetBeats = (host.hasPpq && host.playing && pAlign->load() > 0.5f) ? std::fmod (host.ppq, 4.0) : 0.0;
        recLen = 0;
    }
    float peak = 0;
    const bool canRec = recording.load() && ! loading.load() && pPower->load() > 0.5f;
    int pos = recLen.load();
    for (int i = 0; i < n; ++i)
    {
        float x = 0; for (int c = 0; c < nch; ++c) x += buffer.getSample (c, i);
        x = x / (float) juce::jmax (1, nch) * g;
        peak = juce::jmax (peak, std::abs (x));
        if (canRec && pos < (int) rec.size() - 16)
        {
            rec[(size_t) pos] = x;
            auto& o = overview[(size_t) (pos / ovBlock)]; o = juce::jmax (o, std::abs (x));
            ++pos;
        }
    }
    if (canRec) { recLen = pos; if (pos >= (int) rec.size() - 16) recording = false; }
    inLevel = juce::jmax (peak, inLevel.load() * 0.9f);
    if (peak > 0.99f) clipHold = (int) (fs * 1.2);
    else if (clipHold.load() > 0) clipHold = juce::jmax (0, clipHold.load() - n);

    // salida: monitoreo de la entrada + reproduccion
    for (int c = 0; c < nch; ++c) { if (mon) buffer.applyGain (c, 0, n, g); else buffer.clear (c, 0, n); }
    if (playing.load() && ! loading.load())
    {
        const int listen = (int) std::lround (pListen->load());
        const float pv = juce::Decibels::decibelsToGain (pPlayVol->load());
        int pp = playPos.load();
        const int len = recLen.load();
        // si se movio el cursor, se reubica el indice de eventos
        if (evIdx < activeEv.size() && evIdx > 0 && activeEv[evIdx - 1][0] * fs > pp + n) evIdx = 0;
        while (evIdx < activeEv.size() && activeEv[evIdx][0] * fs < pp) ++evIdx;
        for (int i = 0; i < n; ++i)
        {
            if (pp >= len) { playing = false; break; }
            float s = 0;
            if (listen != 1) s += rec[(size_t) pp];
            if (listen != 0)
            {
                while (evIdx < activeEv.size() && activeEv[evIdx][0] * fs <= pp)
                {
                    const auto& e = activeEv[evIdx++];
                    const int note = (int) e[1];
                    if (e[3] > 0.5f)
                    {
                        PV* t = nullptr; for (auto& v : voices) if (v.env <= 0.0001f) { t = &v; break; }
                        if (! t) t = &voices[0];
                        t->note = note; t->env = 1; t->vel = e[2] / 127.0f; t->ph = 0; t->f = 440.0 * std::pow (2.0, (note - 69) / 12.0); t->rel = false;
                    }
                    else for (auto& v : voices) if (v.note == note && ! v.rel) v.rel = true;
                }
                float m = 0;
                for (auto& v : voices)
                {
                    if (v.env <= 0.0001f) continue;
                    v.env *= v.rel ? 0.9992f : 0.99995f;
                    v.ph += v.f / fs; if (v.ph > 1) v.ph -= 1;
                    const double p = juce::MathConstants<double>::twoPi * v.ph;
                    m += (float) (std::sin (p) + 0.35 * std::sin (2 * p) + 0.12 * std::sin (3 * p)) * v.env * v.vel * 0.22f;
                }
                s += std::tanh (m);
            }
            s *= pv;
            for (int c = 0; c < nch; ++c) buffer.addSample (c, i, s);
            ++pp;
        }
        playPos = pp;
        if (! playing.load()) for (auto& v : voices) v.rel = true;
    }
    outLevel = juce::jmax (buffer.getMagnitude (0, n), outLevel.load() * 0.9f);
}

juce::AudioProcessorEditor* AudioToMidiProcessor::createEditor() { return new AudioToMidiEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new AudioToMidiProcessor(); }
