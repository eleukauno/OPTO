#include "Processor.h"
#include "Editor.h"

using namespace zf;

const char* HatRollerProcessor::kitNames[numKits] = { "808 CLASSIC", "TRAP CRISP", "DARK TIGHT", "METAL 909", "LO-FI DUSTY", "SHAKER", "FOIL", "TICK" };

static const char* rateNames[] = { "1/8", "1/8T", "1/16", "1/16T", "1/32", "1/32T", "1/64", "1/64T" };
static const float rateHitsPerBeat[] = { 2.0f, 3.0f, 4.0f, 6.0f, 8.0f, 12.0f, 16.0f, 24.0f };

Layout HatRollerProcessor::layout()
{
    Layout l;
    l.add (pChoice ("kit",     "Kit",           { "808 CLASSIC", "TRAP CRISP", "DARK TIGHT", "METAL 909", "LO-FI DUSTY", "SHAKER", "FOIL", "TICK" }, 1));
    l.add (pFloat ("tune",     "Tune",          { -12.0f, 12.0f, 0.1f }, 0.0f, "st"));
    l.add (pFloat ("decay",    "Decay",         rangeSkew (15.0f, 400.0f, 60.0f), 55.0f, "ms", 0));
    l.add (pFloat ("tone",     "Tone",          { 0.0f, 100.0f, 1.0f }, 60.0f, "%", 0));
    l.add (pFloat ("openDec",  "Open Decay",    rangeSkew (100.0f, 1500.0f, 450.0f), 420.0f, "ms", 0));
    l.add (pChoice ("mainRate","Main Rate",     { "1/8", "1/8T", "1/16", "1/16T", "1/32", "1/32T", "1/64", "1/64T" }, 4));
    l.add (pFloat ("pitchRamp","Pitch Ramp",    { -12.0f, 12.0f, 0.1f }, 0.0f, "st"));
    l.add (pFloat ("rampBeats","Ramp Length",   { 0.25f, 4.0f, 0.25f }, 1.0f, "beats", 2));
    l.add (pFloat ("velRamp",  "Velocity Ramp", { -100.0f, 100.0f, 1.0f }, 30.0f, "%", 0));
    l.add (pFloat ("pitchRand","Pitch Random",  { 0.0f, 7.0f, 0.1f }, 0.0f, "st"));
    l.add (pFloat ("velRand",  "Velocity Random",{ 0.0f, 100.0f, 1.0f }, 15.0f, "%", 0));
    l.add (pFloat ("timeRand", "Humanize Time", { 0.0f, 20.0f, 0.1f }, 2.0f, "ms"));
    l.add (pFloat ("accent",   "Accent",        { 0.0f, 100.0f, 1.0f }, 35.0f, "%", 0));
    l.add (pChoice ("accEvery","Accent Every",  { "2", "3", "4", "6", "8" }, 2));
    l.add (pFloat ("swing",    "Swing",         { 0.0f, 60.0f, 1.0f }, 0.0f, "%", 0));
    l.add (pFloat ("prob",     "Probability",   { 0.0f, 100.0f, 1.0f }, 100.0f, "%", 0));
    l.add (pFloat ("pan",      "Pan Spread",    { 0.0f, 100.0f, 1.0f }, 25.0f, "%", 0));
    l.add (pChoice ("panMode", "Pan Mode",      { "ALTERNATE", "RANDOM", "SWEEP" }, 0));
    l.add (pBool  ("sync",     "Grid Sync",     true));
    l.add (pFloat ("bendRange","Bend Range",    { 0.0f, 12.0f, 1.0f }, 12.0f, "st", 0));
    l.add (pFloat ("drive",    "Drive",         { 0.0f, 100.0f, 1.0f }, 0.0f, "%", 0));
    l.add (pFloat ("crush",    "Bitcrush",      { 0.0f, 100.0f, 1.0f }, 0.0f, "%", 0));
    l.add (pFloat ("hpf",      "Low Cut",       rangeSkew (100.0f, 8000.0f, 800.0f), 300.0f, "Hz", 0));
    l.add (pFloat ("volume",   "Volume",        { -24.0f, 6.0f, 0.1f }, -3.0f, "dB"));
    return l;
}

HatRollerProcessor::HatRollerProcessor()
    : SynthBase (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true), layout(), "HatRoller2")
{
    using V = std::vector<std::pair<juce::String, float>>;
    auto add = [this] (const char* cat, const char* name, V v) { factory.push_back ({ cat, name, std::move (v) }); };
    add ("Trap",  "Trap Crisp Rolls",        { });
    add ("Trap",  "808 Clasico",             { { "kit", 0 }, { "decay", 70 }, { "tone", 50 } });
    add ("Trap",  "Rolls Que Suben",         { { "pitchRamp", 7 }, { "velRamp", 60 } });
    add ("Trap",  "Rolls Que Caen",          { { "pitchRamp", -7 }, { "velRamp", -40 } });
    add ("Trap",  "Atlanta Bounce",          { { "kit", 1 }, { "swing", 18 }, { "accent", 55 }, { "accEvery", 1 }, { "velRand", 25 } });
    add ("Trap",  "Metro Tight",             { { "kit", 2 }, { "decay", 35 }, { "tone", 75 }, { "accent", 45 } });
    add ("Trap",  "Rage Ametralladora",      { { "kit", 3 }, { "mainRate", 6 }, { "drive", 45 }, { "velRamp", 0 }, { "pan", 60 }, { "panMode", 2 } });
    add ("Trap",  "Rolls Melodicos",         { { "kit", 1 }, { "pitchRand", 0 }, { "velRamp", 20 }, { "pan", 35 } });
    add ("Trap",  "Random Pitch Rolls",      { { "pitchRand", 3 }, { "velRand", 35 }, { "timeRand", 4 } });
    add ("Drill", "Drill Triples",           { { "mainRate", 3 }, { "swing", 0 }, { "pan", 55 }, { "accent", 50 }, { "accEvery", 1 } });
    add ("Drill", "UK Drill Sliding",        { { "kit", 3 }, { "mainRate", 5 }, { "pitchRamp", -5 }, { "rampBeats", 0.5f }, { "pan", 45 } });
    add ("Drill", "NY Drill Dark",           { { "kit", 2 }, { "mainRate", 3 }, { "tone", 35 }, { "drive", 25 }, { "pan", 40 } });
    add ("Lo-Fi", "Dusty Rolls",             { { "kit", 4 }, { "crush", 45 }, { "tone", 40 }, { "velRand", 30 }, { "timeRand", 6 } });
    add ("Lo-Fi", "Shaker Groove",           { { "kit", 5 }, { "decay", 90 }, { "swing", 25 }, { "velRand", 40 } });
    add ("Efectos","Foil Glitch",            { { "kit", 6 }, { "pitchRand", 5 }, { "pan", 80 }, { "panMode", 1 }, { "prob", 85 } });
    add ("Efectos","Tick Bullets",           { { "kit", 7 }, { "mainRate", 7 }, { "pitchRamp", 12 }, { "rampBeats", 2 }, { "velRamp", 80 } });
    add ("Efectos","Abiertos Arrastrados",   { { "kit", 0 }, { "decay", 220 }, { "openDec", 900 }, { "velRamp", -60 } });
    add ("Efectos","Stutter Probabilidad",   { { "prob", 65 }, { "mainRate", 6 }, { "velRand", 50 } });
}

// ------------------------------------------------------------ sonido
void HatRollerProcessor::renderKit (int kit, float decayMs, float tone, float openMs)
{
    // hat tipo 808: 6 osciladores cuadrados metalicos -> pasa banda -> pasa altos, con un toque de ruido
    struct Kit { float freqMul, bp, hp, noise, metal, q, click; };
    static const Kit kits[numKits] = {
        { 1.00f, 9000, 7000, 0.15f, 1.0f, 1.2f, 0.3f },   // 808
        { 1.15f, 10500, 8000, 0.35f, 0.8f, 1.0f, 0.6f },  // trap crisp
        { 0.85f, 7200, 6000, 0.20f, 0.9f, 1.6f, 0.4f },   // dark tight
        { 1.35f, 11000, 7500, 0.25f, 1.2f, 2.2f, 0.5f },  // metal 909
        { 0.95f, 6500, 4500, 0.45f, 0.6f, 0.9f, 0.2f },   // lo-fi
        { 1.00f, 8000, 5000, 1.00f, 0.0f, 0.8f, 0.1f },   // shaker (todo ruido)
        { 1.60f, 12000, 9000, 0.30f, 1.0f, 3.0f, 0.8f },  // foil
        { 2.00f, 13000, 10000, 0.10f, 0.6f, 1.0f, 1.0f }, // tick
    };
    const Kit& k = kits[juce::jlimit (0, numKits - 1, kit)];
    const float base[6] = { 205.3f, 304.4f, 369.6f, 522.7f, 540.0f, 800.0f };
    auto render = [&] (std::vector<float>& out, float decay)
    {
        const int len = (int) (fs * juce::jmin (1.6f, decay * 0.001f * 6.0f + 0.02f));
        out.assign ((size_t) len, 0.0f);
        float ph[6] = { 0.1f, 0.37f, 0.71f, 0.23f, 0.59f, 0.83f };
        SVF bp1, bp2, hp; bp1.set (fs, k.bp * (0.7f + 0.6f * tone), k.q); bp2.set (fs, k.bp * 1.3f * (0.7f + 0.6f * tone), k.q);
        hp.set (fs, k.hp * (0.6f + 0.6f * tone), 0.7f);
        Noise nz; nz.s = 1234u + (juce::uint32) kit * 77u;
        const float dec = std::exp (-1.0f / (float) (fs * decay * 0.001f / 2.3f));
        float env = 1.0f, pk = 1e-6f;
        for (int i = 0; i < len; ++i)
        {
            float m = 0;
            for (int o = 0; o < 6; ++o)
            {
                ph[o] += base[o] * k.freqMul / (float) fs; if (ph[o] >= 1.0f) ph[o] -= 1.0f;
                m += ph[o] < 0.5f ? 1.0f : -1.0f;
            }
            const float x = m * k.metal / 6.0f + nz.next() * k.noise;
            float y = hp.hp (0.6f * bp1.bp (x) + 0.4f * bp2.bp (x));
            // ataque: transitorio corto
            const float click = i < (int) (fs * 0.0015) ? k.click * nz.next() : 0.0f;
            const float a = juce::jmin (1.0f, (float) i / (float) (fs * 0.0005));
            out[(size_t) i] = (y + click) * env * a;
            env *= dec;
            pk = juce::jmax (pk, std::abs (out[(size_t) i]));
        }
        for (auto& v : out) v *= 0.7f / pk;
        const int fadeN = juce::jmin (len, (int) (fs * 0.01));
        for (int i = 0; i < fadeN; ++i) out[(size_t) (len - 1 - i)] *= (float) i / fadeN;
    };
    render (hitClosed, decayMs);
    render (hitOpen, openMs);
    renderedKit = kit; renderedDecay = decayMs; renderedTone = tone; renderedOpen = openMs;
}

bool HatRollerProcessor::loadUserSample (const juce::File& f)
{
    juce::AudioFormatManager fm; fm.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> r (fm.createReaderFor (f));
    if (r == nullptr || r->lengthInSamples < 16) return false;
    const int len = (int) std::min<long long> ((long long) r->lengthInSamples, (long long) (r->sampleRate * 3.0));
    juce::AudioBuffer<float> b ((int) juce::jmin (2u, r->numChannels), len);
    r->read (&b, 0, len, 0, true, true);
    // a mono y remuestreado a la frecuencia del proyecto
    const double ratio = r->sampleRate / fs;
    const int outLen = (int) (len / ratio);
    auto v = std::make_shared<std::vector<float>> ((size_t) juce::jmax (16, outLen), 0.0f);
    float pk = 1e-6f;
    for (int i = 0; i < outLen; ++i)
    {
        const double p = i * ratio; const int i0 = (int) p; const float fr = (float) (p - i0);
        float s = 0;
        for (int c = 0; c < b.getNumChannels(); ++c)
        {
            const float a = b.getSample (c, juce::jmin (i0, len - 1)), bb = b.getSample (c, juce::jmin (i0 + 1, len - 1));
            s += a + (bb - a) * fr;
        }
        (*v)[(size_t) i] = s / (float) b.getNumChannels();
        pk = juce::jmax (pk, std::abs ((*v)[(size_t) i]));
    }
    for (auto& x : *v) x *= 0.7f / pk;
    const int fadeN = juce::jmin (outLen, (int) (fs * 0.005));
    for (int i = 0; i < fadeN; ++i) (*v)[(size_t) (outLen - 1 - i)] *= (float) i / fadeN;
    const juce::SpinLock::ScopedLockType l (sampleLock);
    userSample = v; userName = f.getFileNameWithoutExtension(); userPath = f.getFullPathName();
    return true;
}

void HatRollerProcessor::clearUserSample()
{
    const juce::SpinLock::ScopedLockType l (sampleLock);
    userSample.reset(); userName.clear(); userPath.clear();
}

void HatRollerProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto st = apvts.copyState();
    { const juce::SpinLock::ScopedLockType l (sampleLock); st.setProperty ("userSample", userPath, nullptr); }
    if (auto xml = st.createXml()) copyXmlToBinary (*xml, dest);
}

void HatRollerProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
    {
        auto st = juce::ValueTree::fromXml (*xml);
        const juce::String path = st.getProperty ("userSample").toString();
        apvts.replaceState (st);
        if (path.isNotEmpty() && juce::File (path).existsAsFile()) loadUserSample (juce::File (path));
    }
}

void HatRollerProcessor::prepareToPlay (double sampleRate, int)
{
    fs = sampleRate;
    renderKit (idx ("kit"), val ("decay"), val ("tone") * 0.01f, val ("openDec"));
    for (auto& v : voices) v.on = false;
    for (auto& r : rolls) r.on = false;
    sampleClock = 0; wasPlaying = false; limEnv = 0; hpS[0].reset(); hpS[1].reset();
    // si habia una muestra de usuario cargada a otra frecuencia, recargar
    juce::String p; { const juce::SpinLock::ScopedLockType l (sampleLock); p = userPath; }
    if (p.isNotEmpty() && juce::File (p).existsAsFile()) loadUserSample (juce::File (p));
}

void HatRollerProcessor::fire (float pitchSt, float vel, float pan, bool open)
{
    int best = 0, oldest = -1;
    for (int i = 0; i < maxVoices; ++i)
    {
        if (! voices[i].on) { best = i; oldest = -2; break; }
        if (oldest == -1 || voices[i].age < voices[oldest].age) oldest = i;
    }
    if (oldest >= 0) best = oldest;
    // un cerrado corta a los abiertos (choke, como un hi-hat de verdad)
    if (! open) for (auto& v : voices) if (v.on && v.open) v.gain *= 0.0f, v.on = false;
    auto& v = voices[best];
    v.on = true; v.pos = 0; v.open = open;
    v.rate = std::pow (2.0, (double) pitchSt / 12.0);
    v.gain = vel;
    const float p = juce::jlimit (-1.0f, 1.0f, pan);
    v.panL = std::sqrt (0.5f * (1.0f - p)) * 1.414f; v.panR = std::sqrt (0.5f * (1.0f + p)) * 1.414f;
    v.age = ++voiceAge;
    lastHitPitch = pitchSt; lastHitVel = vel; hitCounter.fetch_add (1);
}

void HatRollerProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd;
    const int n = buffer.getNumSamples();
    buffer.clear();
    if (n == 0) return;
    host.update (getPlayHead(), n, fs);
    const double spb = host.samplesPerBeat (fs);

    // re-render si cambiaron los parametros del sonido
    const int kit = idx ("kit"); const float dec = val ("decay"), tone = val ("tone") * 0.01f, od = val ("openDec");
    if (kit != renderedKit || std::abs (dec - renderedDecay) > 0.5f || std::abs (tone - renderedTone) > 0.005f || std::abs (od - renderedOpen) > 2.0f)
        renderKit (kit, dec, tone, od);

    std::shared_ptr<std::vector<float>> user;
    { const juce::SpinLock::ScopedTryLockType l (sampleLock); if (l.isLocked()) user = userSample; }

    // DAW que se detiene: se cortan los rolls (aunque el host no mande note-off)
    if (wasPlaying && host.hasPpq && ! host.playing) for (auto& r : rolls) r.on = false;
    wasPlaying = host.playing;

    const float tune = val ("tune"), pitchRamp = val ("pitchRamp"), rampBeats = val ("rampBeats");
    const float velRamp = val ("velRamp") * 0.01f, pitchRand = val ("pitchRand"), velRand = val ("velRand") * 0.01f;
    const float timeRand = val ("timeRand") * 0.001f * (float) fs, accent = val ("accent") * 0.01f;
    const int accEvery[] = { 2, 3, 4, 6, 8 }; const int accN = accEvery[idx ("accEvery")];
    const float swing = val ("swing") * 0.01f, prob = val ("prob") * 0.01f, pan = val ("pan") * 0.01f;
    const int panMode = idx ("panMode"); const bool sync = on ("sync");
    const float bendR = val ("bendRange"), drive = val ("drive") * 0.01f, crush = val ("crush") * 0.01f;
    const float mainRate = rateHitsPerBeat[idx ("mainRate")];
    const float volG = dbToGain (val ("volume"));

    auto startRoll = [&] (int note, float vel, int sampleInBlock)
    {
        Roll* r = nullptr;
        for (auto& x : rolls) if (! x.on) { r = &x; break; }
        if (r == nullptr) r = &rolls[0];
        r->on = true; r->note = note; r->vel = vel; r->count = 0; r->single = false;
        r->startSample = sampleClock + sampleInBlock;
        if (note >= 36 && note <= 47) { r->single = true; r->pitchBase = (float) (note - 41); r->mode = 0; r->rateHits = 0; }
        else if (note >= 48 && note <= 59)
        {
            const int k = note - 48; r->pitchBase = 0;
            r->mode = k < 8 ? 0 : (k == 8 ? 3 : (k == 9 ? 1 : (k == 10 ? 2 : 4)));   // 0 fija, 1 acelera, 2 frena, 3 quintillo, 4 random
            r->rateHits = k < 8 ? rateHitsPerBeat[k] : (k == 8 ? 5.0f : 8.0f);
        }
        else { r->pitchBase = (float) (note - 60); r->mode = 0; r->rateHits = mainRate; }
        // primer golpe: ya, o en la proxima subdivision de la grilla si el DAW corre
        double first = r->startSample;
        if (sync && host.playing && host.hasPpq && ! r->single)
        {
            const double beatNow = host.ppq + sampleInBlock / spb;
            const double grid = 1.0 / r->rateHits;
            const double nextB = std::ceil (beatNow / grid - 1e-6) * grid;
            first = r->startSample + juce::jmin ((nextB - beatNow) * spb, 0.02 * fs);
        }
        r->nextHit = first;
    };

    float* L = buffer.getWritePointer (0); float* R = buffer.getWritePointer (buffer.getNumChannels() > 1 ? 1 : 0);
    auto it = midi.begin();
    int keys = 0;
    for (int s = 0; s < n; ++s)
    {
        for (; it != midi.end() && (*it).samplePosition <= s; ++it)
        {
            const auto m = (*it).getMessage();
            if (m.isNoteOn()) startRoll (m.getNoteNumber(), m.getFloatVelocity(), s);
            else if (m.isNoteOff()) { for (auto& r : rolls) if (r.on && r.note == m.getNoteNumber() && ! r.single) r.on = false; }
            else if (m.isPitchWheel()) bend = (m.getPitchWheelValue() - 8192) / 8192.0f;
            else if (m.isControllerOfType (1)) modWheel = m.getControllerValue() / 127.0f;
            else if (m.isAllNotesOff() || m.isAllSoundOff()) { for (auto& r : rolls) r.on = false; }
        }
        const double now = sampleClock + s;
        for (auto& r : rolls)
        {
            if (! r.on || now < r.nextHit) continue;
            const double el = (now - r.startSample) / spb;   // beats desde que se apreto
            float pitch = r.pitchBase + tune + bend * bendR;
            if (! r.single) pitch += pitchRamp * (float) juce::jlimit (0.0, 1.0, el / rampBeats);
            if (pitchRand > 0) pitch += (rnd.nextFloat() * 2.0f - 1.0f) * pitchRand;
            float v = r.vel;
            if (! r.single)
            {
                const float ramp = (float) juce::jlimit (0.0, 1.0, el / rampBeats);
                v *= velRamp >= 0 ? (1.0f - velRamp) + velRamp * ramp : 1.0f + velRamp * ramp;
                if (r.count % accN == 0) v *= 1.0f + accent * 0.6f; else v *= 1.0f - accent * 0.3f;
            }
            if (velRand > 0) v *= 1.0f - velRand * 0.6f * rnd.nextFloat();
            float pn = 0;
            if (panMode == 0) pn = (r.count % 2 == 0 ? -1.0f : 1.0f) * pan;
            else if (panMode == 1) pn = (rnd.nextFloat() * 2.0f - 1.0f) * pan;
            else pn = std::sin ((float) el * 3.1416f) * pan;
            const bool skip = ! r.single && prob < 0.999f && rnd.nextFloat() > prob && r.count > 0;
            if (! skip) fire (pitch, juce::jlimit (0.0f, 1.3f, v), pn, false);
            ++r.count;
            if (r.single) { r.on = false; continue; }
            // siguiente golpe
            float hits = r.rateHits * (1.0f + modWheel * (modWheel > 0.66f ? 2.0f : (modWheel > 0.33f ? 1.0f : 0.0f)));
            if (r.mode == 1) hits = r.rateHits * (1.0f + 3.0f * (float) juce::jlimit (0.0, 1.0, el / rampBeats));      // acelera
            if (r.mode == 2) hits = r.rateHits * (4.0f - 3.0f * (float) juce::jlimit (0.0, 1.0, el / rampBeats));      // frena
            if (r.mode == 4 && r.count % 3 == 0) r.rateHits = rateHitsPerBeat[2 + rnd.nextInt (6)];
            double step = spb / hits;
            if (swing > 0 && r.count % 2 == 1) step *= 1.0 + swing * 0.5; else if (swing > 0) step *= 1.0 - swing * 0.5;
            const double jitter = timeRand > 0 ? (rnd.nextFloat() * 2.0f - 1.0f) * timeRand : 0.0;
            r.nextHit = juce::jmax (now + 1.0, r.nextHit + step + jitter);
        }

        // render de voces
        float l = 0, rr = 0;
        const std::vector<float>* srcC = user ? user.get() : &hitClosed;
        for (auto& v : voices)
        {
            if (! v.on) continue;
            const std::vector<float>& src = v.open && ! user ? hitOpen : *srcC;
            const int len = (int) src.size();
            const int i0 = (int) v.pos;
            if (i0 + 1 >= len) { v.on = false; continue; }
            const float fr = (float) (v.pos - i0);
            const float y = (src[(size_t) i0] + (src[(size_t) i0 + 1] - src[(size_t) i0]) * fr) * v.gain;
            l += y * v.panL; rr += y * v.panR;
            v.pos += v.rate;
        }
        L[s] = l; R[s] = rr;
    }
    for (auto& r : rolls) if (r.on && ! r.single) ++keys;
    sampleClock += n;
    activeKeys = keys;

    // color + salida: drive, bitcrush, corte de graves, limitador
    float pk = 0;
    hpS[0].set (fs, val ("hpf"), 0.707f); hpS[1].set (fs, val ("hpf"), 0.707f);
    const float crushStep = crush > 0 ? std::pow (2.0f, -(16.0f - 12.0f * crush)) : 0.0f;
    const float cRel = coefMs (80.0, fs);
    for (int s = 0; s < n; ++s)
    {
        float y[2] = { L[s], R[s] };
        for (int c = 0; c < 2; ++c)
        {
            float v = y[c];
            if (drive > 0) { const float k = 1.0f + drive * 5.0f; v = std::tanh (v * k) / std::sqrt (k) * 1.2f; }
            if (crushStep > 0) v = std::round (v / crushStep) * crushStep;
            v = hpS[c].hp (v);
            y[c] = v * volG;
        }
        const float a = juce::jmax (std::abs (y[0]), std::abs (y[1]));
        limEnv = a > limEnv ? a : a + cRel * (limEnv - a);
        const float g = limEnv > 0.89f ? 0.89f / limEnv : 1.0f;
        L[s] = y[0] * g; R[s] = y[1] * g;
        if (! std::isfinite (L[s]) || ! std::isfinite (R[s])) { L[s] = R[s] = 0; }
        pk = juce::jmax (pk, std::abs (L[s]), std::abs (R[s]));
    }
    if (buffer.getNumChannels() > 2) for (int c = 2; c < buffer.getNumChannels(); ++c) buffer.clear (c, 0, n);
    mOut.pushMax (gainToDb (pk));
}

juce::AudioProcessorEditor* HatRollerProcessor::createEditor() { return new HatRollerEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new HatRollerProcessor(); }
