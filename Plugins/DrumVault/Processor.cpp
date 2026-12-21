#include "Processor.h"
#include "Editor.h"

using namespace zf;

// ------------------------------------------------------------------ parametros
Layout DrumVaultProcessor::layout()
{
    Layout l;
    juce::StringArray outs { "Main" }; for (int i = 1; i <= dv::kCh; ++i) outs.add ("Out " + juce::String (i + 1) + " (Ch " + juce::String (i) + ")");
    juce::StringArray chokes { "Off", "1", "2", "3", "4" };
    juce::StringArray divs { "1/32", "1/16", "1/8T", "1/8", "1/8.", "1/4", "1/2" };
    const int defNotes[8] = { 48, 49, 50, 51, 52, 53, 54, 55 };
    for (int c = 0; c < dv::kCh; ++c)
    {
        const juce::String n = "Ch" + juce::String (c + 1) + " ";
        auto id = [c] (const char* s) { return dv::cp (c, s); };
        l.add (pFloat (id ("tune"), n + "Tune", { -24.0f, 24.0f, 0.01f }, 0.0f, "st", 2));
        l.add (pFloat (id ("penv"), n + "Pitch Env", { -24.0f, 24.0f, 0.01f }, 0.0f, "st", 1));
        l.add (pFloat (id ("ptime"), n + "Pitch Env Time", rangeSkew (5.0f, 2000.0f, 120.0f), 80.0f, "ms", 0));
        l.add (pFloat (id ("vol"), n + "Volume", rangeSkew (-60.0f, 6.0f, -12.0f), c == 6 ? -6.0f : 0.0f, "dB", 1));
        l.add (pFloat (id ("pan"), n + "Pan", { -100.0f, 100.0f, 0.1f }, 0.0f, "", 0));
        l.add (pFloat (id ("start"), n + "Start", { 0.0f, 0.95f, 0.001f }, 0.0f, "", 3));
        l.add (pFloat (id ("end"), n + "End", { 0.05f, 1.0f, 0.001f }, 1.0f, "", 3));
        l.add (pFloat (id ("atk"), n + "Attack", rangeSkew (0.0f, 2000.0f, 100.0f), 0.0f, "ms", 1));
        l.add (pFloat (id ("dec"), n + "Decay", rangeSkew (5.0f, 10000.0f, 800.0f), 10000.0f, "ms", 0));
        l.add (pFloat (id ("sus"), n + "Sustain", { 0.0f, 100.0f, 0.1f }, 100.0f, "%", 0));
        l.add (pFloat (id ("rel"), n + "Release", rangeSkew (5.0f, 4000.0f, 300.0f), 80.0f, "ms", 0));
        l.add (pBool (id ("rev"), n + "Reverse", false));
        l.add (pBool (id ("loop"), n + "Loop", false));
        l.add (pChoice (id ("choke"), n + "Choke", chokes, c == 2 || c == 7 ? 1 : 0));
        l.add (pFloat (id ("vsens"), n + "Velocity", { 0.0f, 100.0f, 0.1f }, 70.0f, "%", 0));
        l.add (pFloat (id ("poly"), n + "Polyphony", { 1.0f, 8.0f, 1.0f }, c == 0 ? 2.0f : 4.0f, "", 0));
        l.add (pChoice (id ("out"), n + "Output", outs, 0));
        l.add (pBool (id ("solo"), n + "Solo", false));
        l.add (pBool (id ("mute"), n + "Mute", false));
        l.add (pBool (id ("gate"), n + "Note Length", false));
        l.add (pFloat (id ("note"), n + "MIDI Note", { 0.0f, 127.0f, 1.0f }, (float) defNotes[c], "", 0));
        l.add (pBool (id ("satOn"), n + "Saturation On", false));
        l.add (pFloat (id ("satDrive"), n + "Sat Drive", { 0.0f, 100.0f, 0.1f }, 40.0f, "%", 0));
        l.add (pFloat (id ("satTone"), n + "Sat Tone", rangeSkew (1000.0f, 20000.0f, 6000.0f), 8000.0f, "Hz", 0));
        l.add (pBool (id ("cmpOn"), n + "Comp On", false));
        l.add (pFloat (id ("cmpThr"), n + "Comp Threshold", { -40.0f, 0.0f, 0.1f }, -18.0f, "dB", 1));
        l.add (pFloat (id ("cmpRat"), n + "Comp Ratio", { 1.0f, 20.0f, 0.1f }, 4.0f, ":1", 1));
        l.add (pFloat (id ("cmpAtt"), n + "Comp Attack", rangeSkew (0.1f, 100.0f, 10.0f), 10.0f, "ms", 1));
        l.add (pFloat (id ("cmpRel"), n + "Comp Release", rangeSkew (10.0f, 1000.0f, 120.0f), 120.0f, "ms", 0));
        l.add (pBool (id ("eqOn"), n + "EQ On", false));
        l.add (pFloat (id ("eqLow"), n + "EQ Low", { -15.0f, 15.0f, 0.1f }, 0.0f, "dB", 1));
        l.add (pFloat (id ("eqLM"), n + "EQ Low Mid", { -15.0f, 15.0f, 0.1f }, 0.0f, "dB", 1));
        l.add (pFloat (id ("eqHM"), n + "EQ High Mid", { -15.0f, 15.0f, 0.1f }, 0.0f, "dB", 1));
        l.add (pFloat (id ("eqHigh"), n + "EQ High", { -15.0f, 15.0f, 0.1f }, 0.0f, "dB", 1));
        l.add (pBool (id ("filOn"), n + "Filter On", false));
        l.add (pChoice (id ("filType"), n + "Filter Type", { "LP24", "LP12", "HP12", "BP" }, 0));
        l.add (pFloat (id ("filCut"), n + "Filter Cutoff", rangeSkew (20.0f, 20000.0f, 1500.0f), 8200.0f, "Hz", 0));
        l.add (pFloat (id ("filRes"), n + "Filter Res", { 0.0f, 100.0f, 0.1f }, 20.0f, "%", 0));
        l.add (pBool (id ("rvsOn"), n + "Reverse FX On", false));
        l.add (pFloat (id ("rvsMix"), n + "Reverse FX Mix", { 0.0f, 100.0f, 0.1f }, 30.0f, "%", 0));
        l.add (pBool (id ("dlyOn"), n + "Delay On", false));
        l.add (pChoice (id ("dlyTime"), n + "Delay Time", divs, 3));
        l.add (pFloat (id ("dlyFb"), n + "Delay Feedback", { 0.0f, 95.0f, 0.1f }, 35.0f, "%", 0));
        l.add (pFloat (id ("dlyMix"), n + "Delay Mix", { 0.0f, 100.0f, 0.1f }, 18.0f, "%", 0));
        l.add (pBool (id ("trnOn"), n + "Transient On", false));
        l.add (pFloat (id ("trnAtk"), n + "Transient Attack", { -100.0f, 100.0f, 0.1f }, 30.0f, "%", 0));
        l.add (pFloat (id ("trnSus"), n + "Transient Sustain", { -100.0f, 100.0f, 0.1f }, 0.0f, "%", 0));
        l.add (pBool (id ("dstOn"), n + "Distortion On", false));
        l.add (pFloat (id ("dstAmt"), n + "Distortion", { 0.0f, 100.0f, 0.1f }, 30.0f, "%", 0));
        l.add (pBool (id ("crsOn"), n + "Bitcrush On", false));
        l.add (pFloat (id ("crsBits"), n + "Bits", { 3.0f, 16.0f, 0.1f }, 10.0f, "bit", 1));
        l.add (pFloat (id ("crsRate"), n + "Downsample", { 1.0f, 16.0f, 1.0f }, 2.0f, "x", 0));
    }
    l.add (pChoice ("midiCh", "MIDI Channel", { "Omni", "1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12", "13", "14", "15", "16" }, 0));
    l.add (pFloat ("padBase", "Pads MIDI Base Note", { 0.0f, 112.0f, 1.0f }, 24.0f, "", 0));
    l.add (pBool ("patPlay", "Play Pattern With Host", false));
    l.add (pFloat ("mSat", "Master Saturation", { 0.0f, 100.0f, 0.1f }, 0.0f, "%", 0));
    l.add (pBool ("mCompOn", "Master Comp On", false));
    l.add (pFloat ("mThr", "Master Comp Threshold", { -30.0f, 0.0f, 0.1f }, -10.0f, "dB", 1));
    l.add (pFloat ("mRatio", "Master Comp Ratio", { 1.0f, 10.0f, 0.1f }, 2.5f, ":1", 1));
    l.add (pFloat ("mLow", "Master EQ Low", { -12.0f, 12.0f, 0.1f }, 0.0f, "dB", 1));
    l.add (pFloat ("mHigh", "Master EQ High", { -12.0f, 12.0f, 0.1f }, 0.0f, "dB", 1));
    l.add (pFloat ("mTrans", "Master Transient", { -100.0f, 100.0f, 0.1f }, 0.0f, "%", 0));
    l.add (pBool ("mLimOn", "Master Limiter", true));
    l.add (pFloat ("mCeil", "Master Ceiling", { -12.0f, 0.0f, 0.1f }, -0.3f, "dB", 1));
    l.add (pFloat ("mOut", "Master Output", { -36.0f, 12.0f, 0.1f }, 0.0f, "dB", 1));
    return l;
}

// ------------------------------------------------------------------ kits de fabrica (108)
const std::vector<DrumVaultProcessor::Kit>& DrumVaultProcessor::factoryKits()
{
    static const std::vector<Kit> kits = []
    {
        std::vector<Kit> v;
        const auto& lib = dv::library();
        static const char* kitNames[6] = { "Classic", "Dirty", "Heavy", "Smooth", "Raw", "Night" };
        // primer indice de cada genero (112 por genero)
        for (int g = 0; g < dv::kGenres; ++g)
        {
            std::array<std::vector<int>, 8> pool;
            for (auto& e : lib) if (e.params.genre == g) pool[(size_t) e.slot].push_back (e.id);
            for (int k = 0; k < 6; ++k)
            {
                Kit kit; kit.genre = dv::genres()[g]; kit.name = kit.genre + " " + kitNames[k];
                for (int s = 0; s < 8; ++s)
                {
                    auto& p = pool[(size_t) s];
                    // cada kit toma sonidos distintos (pasos coprimos) para que no se repitan entre kits
                    kit.ids[(size_t) s] = p.empty() ? 0 : p[(size_t) ((k * 5 + s * 3 + (s == 0 ? k * 2 : 0)) % (int) p.size())];
                }
                auto set = [&kit] (int c, const char* id, float val) { kit.values.push_back ({ dv::cp (c, id), val }); };
                // procesamiento por caracter de kit y genero
                switch (k)
                {
                    case 1: for (int c : { 0, 1 }) { set (c, "satOn", 1); set (c, "satDrive", 45); } set (1, "crsOn", 1); set (1, "crsBits", 11); break;
                    case 2: set (0, "dstOn", 1); set (0, "dstAmt", 35); set (1, "cmpOn", 1); set (1, "cmpThr", -20); set (1, "cmpRat", 5); set (0, "cmpOn", 1); break;
                    case 3: set (2, "filOn", 1); set (2, "filCut", 7000); set (1, "dlyOn", 1); set (1, "dlyMix", 12); set (3, "eqOn", 1); set (3, "eqHigh", -3); break;
                    case 4: for (int c = 0; c < 4; ++c) { set (c, "trnOn", 1); set (c, "trnAtk", 50); } break;
                    case 5: set (1, "rvsOn", 1); set (1, "rvsMix", 25); set (6, "dlyOn", 1); set (6, "dlyMix", 30); set (0, "eqOn", 1); set (0, "eqLow", 3); break;
                    default: break;
                }
                if (g == 3 || g == 4 || g == 5) { set (0, "dec", 10000); set (0, "tune", (float) (-(k % 3))); }
                if (g == 10) { for (int c = 0; c < 8; ++c) { set (c, "filOn", 1); set (c, "filCut", 6500); } }
                if (g == 0) { set (0, "satOn", 1); set (1, "satOn", 1); }
                v.push_back (std::move (kit));
            }
        }
        return v;
    }();
    return kits;
}

DrumVaultProcessor::DrumVaultProcessor()
    : ProcessorBase ([]
      {
          auto b = BusesProperties().withOutput ("Main", juce::AudioChannelSet::stereo(), true);
          for (int i = 0; i < dv::kCh; ++i) b = b.withOutput ("Ch " + juce::String (i + 1), juce::AudioChannelSet::stereo(), false);
          return b;
      }(), layout(), "DrumVault")
{
    uiScale = 0.8f;
    for (int c = 0; c < dv::kCh; ++c)
    {
        auto P = [this, c] (const char* s) { auto* p = apvts.getRawParameterValue (dv::cp (c, s)); jassert (p != nullptr); return p; };
        auto& q = cpar[c];
        q.tune = P ("tune"); q.penv = P ("penv"); q.ptime = P ("ptime"); q.vol = P ("vol"); q.pan = P ("pan"); q.start = P ("start"); q.end = P ("end");
        q.atk = P ("atk"); q.dec = P ("dec"); q.sus = P ("sus"); q.rel = P ("rel"); q.rev = P ("rev"); q.loop = P ("loop"); q.choke = P ("choke"); q.vsens = P ("vsens");
        q.poly = P ("poly"); q.out = P ("out"); q.solo = P ("solo"); q.mute = P ("mute"); q.gate = P ("gate"); q.note = P ("note");
        q.satOn = P ("satOn"); q.satDrive = P ("satDrive"); q.satTone = P ("satTone"); q.cmpOn = P ("cmpOn"); q.cmpThr = P ("cmpThr"); q.cmpRat = P ("cmpRat"); q.cmpAtt = P ("cmpAtt"); q.cmpRel = P ("cmpRel");
        q.eqOn = P ("eqOn"); q.eqLow = P ("eqLow"); q.eqLM = P ("eqLM"); q.eqHM = P ("eqHM"); q.eqHigh = P ("eqHigh"); q.filOn = P ("filOn"); q.filType = P ("filType"); q.filCut = P ("filCut"); q.filRes = P ("filRes");
        q.rvsOn = P ("rvsOn"); q.rvsMix = P ("rvsMix"); q.dlyOn = P ("dlyOn"); q.dlyTime = P ("dlyTime"); q.dlyFb = P ("dlyFb"); q.dlyMix = P ("dlyMix");
        q.trnOn = P ("trnOn"); q.trnAtk = P ("trnAtk"); q.trnSus = P ("trnSus"); q.dstOn = P ("dstOn"); q.dstAmt = P ("dstAmt"); q.crsOn = P ("crsOn"); q.crsBits = P ("crsBits"); q.crsRate = P ("crsRate");
    }
    auto G = [this] (const char* s) { return apvts.getRawParameterValue (s); };
    pMidiCh = G ("midiCh"); pPadBase = G ("padBase"); pPatPlay = G ("patPlay"); mSat = G ("mSat"); mCompOn = G ("mCompOn"); mThr = G ("mThr"); mRatio = G ("mRatio");
    mLow = G ("mLow"); mHigh = G ("mHigh"); mTrans = G ("mTrans"); mLimOn = G ("mLimOn"); mCeil = G ("mCeil"); mOut = G ("mOut");
    // los kits son los "presets" de fabrica: el boton de presets carga kits
    for (auto& k : factoryKits()) { FactoryPreset f; f.category = k.genre; f.name = k.name; factory.push_back (std::move (f)); }
    {
        juce::StringArray a; a.addLines (userDir().getChildFile ("favorites.txt").loadFileAsString()); a.removeEmptyStrings(); favorites = a;
        juce::StringArray b; b.addLines (userDir().getChildFile ("recent.txt").loadFileAsString()); b.removeEmptyStrings(); recent = b;
    }
    for (int c = 0; c < dv::kCh; ++c) patSeed[(size_t) c] = 1000u + (juce::uint32) c * 77u;
    loadKit (18);   // Trap Classic
    generateAll (false);
    startTimerHz (10);
}

DrumVaultProcessor::~DrumVaultProcessor() { stopTimer(); }

bool DrumVaultProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    if (! l.inputBuses.isEmpty() && ! l.getMainInputChannelSet().isDisabled()) return false;
    const auto main = l.getMainOutputChannelSet();
    if (main != juce::AudioChannelSet::stereo() && main != juce::AudioChannelSet::mono()) return false;
    for (int i = 1; i < l.outputBuses.size(); ++i) { const auto s = l.outputBuses[i]; if (! s.isDisabled() && s != juce::AudioChannelSet::stereo() && s != juce::AudioChannelSet::mono()) return false; }
    return true;
}

// ------------------------------------------------------------------ sonidos
juce::String DrumVaultProcessor::keyName (const juce::String& key) const
{
    if (key.startsWith ("lib:")) { const int id = key.substring (4).getIntValue(); const auto& lib = dv::library(); if (juce::isPositiveAndBelow (id, (int) lib.size())) return lib[(size_t) id].name; }
    if (key.startsWith ("file:")) return juce::File (key.substring (5)).getFileNameWithoutExtension();
    if (key.startsWith ("gen:")) return "Generado " + key.substring (4, 10);
    return "-";
}

void DrumVaultProcessor::setChannelSound (int ch, const juce::String& key, const juce::String& name, const dv::DrumParams* p)
{
    if (! juce::isPositiveAndBelow (ch, dv::kCh)) return;
    const dv::DrumParams* pp = p;
    if (pp == nullptr && key.startsWith ("gen:")) for (auto& g : generated) if (g.first == key) pp = &g.second;
    const auto* s = cache.getNow (key, pp);
    chKey[(size_t) ch] = key; chName[(size_t) ch] = name.isNotEmpty() ? name : keyName (key);
    chSample[(size_t) ch].store (s);
    addRecent (key);
}

void DrumVaultProcessor::preview (const juce::String& key, const dv::DrumParams* p)
{
    const dv::DrumParams* pp = p;
    if (pp == nullptr && key.startsWith ("gen:")) for (auto& g : generated) if (g.first == key) pp = &g.second;
    previewSample.store (cache.getNow (key, pp)); previewStart = true;
}

void DrumVaultProcessor::setPadSound (int pad, const juce::String& key)
{
    if (! juce::isPositiveAndBelow (pad, dv::kPads)) return;
    pads[(size_t) pad].key = key; pads[(size_t) pad].link = -1;
    const dv::DrumParams* pp = nullptr; for (auto& g : generated) if (g.first == key) pp = &g.second;
    padSample[(size_t) pad].store (key.isEmpty() ? nullptr : cache.getNow (key, pp));
}

void DrumVaultProcessor::toggleFavorite (const juce::String& key) { if (favorites.contains (key)) favorites.removeString (key); else favorites.add (key); saveLists(); }
void DrumVaultProcessor::addRecent (const juce::String& key) { recent.removeString (key); recent.insert (0, key); while (recent.size() > 40) recent.remove (recent.size() - 1); }
void DrumVaultProcessor::saveLists() { userDir().getChildFile ("favorites.txt").replaceWithText (favorites.joinIntoString ("\n")); userDir().getChildFile ("recent.txt").replaceWithText (recent.joinIntoString ("\n")); }

void DrumVaultProcessor::loadKit (int i)
{
    const auto& kits = factoryKits();
    if (! juce::isPositiveAndBelow (i, (int) kits.size())) return;
    const auto& k = kits[(size_t) i];
    // vuelve todos los parametros de canal a su valor por defecto antes de aplicar el kit
    for (auto* prm : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (prm))
            if (rp->getParameterID().startsWith ("c") && ! rp->getParameterID().endsWith ("note") && ! rp->getParameterID().endsWith ("out"))
                rp->setValueNotifyingHost (rp->getDefaultValue());
    for (int c = 0; c < dv::kCh; ++c) { const int id = k.ids[(size_t) c]; setChannelSound (c, "lib:" + juce::String (id), {}); }
    for (auto& [pid, v] : k.values) setParam (pid, v);
    kitName = k.name; currentName = k.name; currentProgram = i;
    gen.genre = juce::jmax (0, dv::genres().indexOf (k.genre));
    gen.bpm = dv::profile (gen.genre).bpm; gen.swing = dv::profile (gen.genre).swing;
    // pads: banco A = los 8 canales + 8 sonidos extra del mismo genero; B, C, D = percusion, fx y otro genero
    const auto& lib = dv::library();
    for (int p = 0; p < dv::kPads; ++p)
    {
        auto& s = pads[(size_t) p]; s = dv::PadSlot();
        if (p < 8) { s.link = p; padSample[(size_t) p].store (nullptr); continue; }
        int g = gen.genre; int want;
        if (p < 16) want = (p - 8) % 8;            // otra version de cada instrumento
        else if (p < 32) { want = 4 + (p % 3); }   // percusion y fx
        else if (p < 48) { g = (gen.genre + 1 + p / 16) % dv::kGenres; want = p % 8; }
        else { g = (gen.genre + 7) % dv::kGenres; want = p % 8; }
        int n = 0, pick = -1;
        for (auto& e : lib) if (e.params.genre == g && e.slot == want) { if (n == (p * 7 + i) % 9) { pick = e.id; break; } ++n; }
        if (pick < 0) for (auto& e : lib) if (e.params.genre == g && e.slot == want) { pick = e.id; break; }
        s.key = pick >= 0 ? "lib:" + juce::String (pick) : juce::String();
        padSample[(size_t) p].store (nullptr);
        if (s.key.isNotEmpty()) cache.request (s.key);
    }
}

bool DrumVaultProcessor::saveUserKit (const juce::String& name)
{
    juce::ValueTree t ("DVKIT"); t.setProperty ("name", name, nullptr);
    for (int c = 0; c < dv::kCh; ++c) { t.setProperty ("k" + juce::String (c), chKey[(size_t) c], nullptr); t.setProperty ("n" + juce::String (c), chName[(size_t) c], nullptr); }
    t.appendChild (apvts.copyState(), nullptr);
    auto gen2 = juce::ValueTree ("GEN"); for (auto& g : generated) { juce::ValueTree e ("G"); e.setProperty ("key", g.first, nullptr); juce::MemoryBlock mb (&g.second, sizeof (dv::DrumParams)); e.setProperty ("p", mb.toBase64Encoding(), nullptr); gen2.appendChild (e, nullptr); }
    t.appendChild (gen2, nullptr);
    if (auto x = t.createXml()) { kitName = name; currentName = name; return x->writeTo (kitDir().getChildFile (juce::File::createLegalFileName (name) + ".dvkit")); }
    return false;
}

bool DrumVaultProcessor::loadUserKit (const juce::File& f)
{
    auto x = juce::XmlDocument::parse (f); if (x == nullptr) return false;
    auto t = juce::ValueTree::fromXml (*x); if (! t.hasType ("DVKIT")) return false;
    for (auto e : t.getChildWithName ("GEN")) { dv::DrumParams p; juce::MemoryBlock mb; mb.fromBase64Encoding (e.getProperty ("p").toString()); if (mb.getSize() == sizeof (p)) { std::memcpy (&p, mb.getData(), sizeof (p)); generated.push_back ({ e.getProperty ("key").toString(), p }); } }
    auto st = t.getChildWithName (apvts.state.getType()); if (st.isValid()) apvts.replaceState (st.createCopy());
    for (int c = 0; c < dv::kCh; ++c) setChannelSound (c, t.getProperty ("k" + juce::String (c)).toString(), t.getProperty ("n" + juce::String (c)).toString());
    kitName = t.getProperty ("name").toString(); currentName = kitName;
    return true;
}

// ------------------------------------------------------------------ generador de sonidos
juce::String DrumVaultProcessor::generateSound (int variationSeed, bool toChannel, int ch)
{
    dv::DrumParams p = genParams;
    dv::Rng r ((juce::uint32) (juce::Time::getMillisecondCounter() * 31u + (juce::uint32) variationSeed * 7919u));
    // cada variacion mueve los parametros no bloqueados; las variaciones son grandes (otra zona del sonido)
    float* f[12] = { &p.pitch, &p.attack, &p.decay, &p.body, &p.transient, &p.tone, &p.saturation, &p.distortion, &p.noise, &p.room, &p.texture, &p.dynamics };
    for (int k = 0; k < 12; ++k) if (! genLock[(size_t) k + 3]) *f[k] = juce::jlimit (0.0f, 1.0f, *f[k] + r.b() * (variationSeed == 0 ? 0.08f : 0.28f));
    if (! genLock[2] && variationSeed > 0 && r.u() < 0.3f) p.character = (int) (r.u() * 10);
    p.seed = r.s;
    const juce::String key = "gen:" + juce::String::toHexString ((juce::int64) p.seed).paddedLeft ('0', 8) + juce::String::toHexString ((juce::int64) juce::Time::getHighResolutionTicks() & 0xffff);
    generated.push_back ({ key, p });
    cache.getNow (key, &generated.back().second);
    if (toChannel) setChannelSound (ch, key, juce::String (dv::instNames()[p.inst]) + " gen " + key.substring (4, 8).toUpperCase(), &generated.back().second);
    return key;
}

void DrumVaultProcessor::generateVariations (std::array<juce::String, 4>& out) { for (int i = 0; i < 4; ++i) out[(size_t) i] = generateSound (i + 1, false, 0); }

void DrumVaultProcessor::generateKit()
{
    const int insts[8] = { dv::iKick, dv::iSnare, dv::iHat, dv::iClap, dv::iRim, dv::iConga, dv::iFxImpact, dv::iOpenHat };
    const auto keep = genParams.inst;
    const auto& gb = dv::genreBias (genParams.genre);
    for (int c = 0; c < dv::kCh; ++c)
    {
        genParams.inst = insts[c];
        const auto saveDecay = genParams.decay;
        if (c == 2) genParams.decay = juce::jmin (genParams.decay, 0.35f);
        genParams.room = juce::jlimit (0.0f, 1.0f, genParams.room + gb.room * 0.1f);
        generateSound (c + 1, true, c);
        genParams.decay = saveDecay;
    }
    genParams.inst = keep;
}

juce::File DrumVaultProcessor::saveGenerated (const juce::String& key)
{
    const dv::Sample* s = cache.get (key); if (s == nullptr) return {};
    dv::DrumParams* pp = nullptr; for (auto& g : generated) if (g.first == key) pp = &g.second;
    const juce::String nm = (pp ? juce::String (dv::genres()[pp->genre]) + " " + dv::instNames()[pp->inst] : juce::String ("Drum")) + " " + key.substring (4, 10).toUpperCase();
    auto f = generatedDir().getNonexistentChildFile (juce::File::createLegalFileName (nm), ".wav");
    return dv::writeWav (*s, f) ? f : juce::File();
}

// ------------------------------------------------------------------ patrones
void DrumVaultProcessor::generatePattern (int ch, bool allVariations)
{
    std::array<std::array<dv::Pattern, 4>, dv::kCh> copy;
    { const juce::SpinLock::ScopedLockType l (patLock); copy = pats; }
    patSeed[(size_t) ch] = patSeed[(size_t) ch] * 1664525u + 1013904223u + (juce::uint32) juce::Time::getMillisecondCounter();
    for (int v = 0; v < 4; ++v)
    {
        if (! allVariations && v != varSel[(size_t) ch]) continue;
        std::array<const dv::Pattern*, 8> others {};
        for (int o = 0; o < dv::kCh; ++o) if (o != ch) others[(size_t) o] = &copy[(size_t) o][(size_t) v];
        auto s = gen;
        // las variaciones B, C, D son versiones con mas movimiento
        s.complexity = juce::jlimit (0.0f, 1.0f, s.complexity + v * 0.12f); s.variation = juce::jlimit (0.0f, 1.0f, s.variation + v * 0.15f);
        copy[(size_t) ch][(size_t) v] = dv::PatternGen::generate (ch, s, patSeed[(size_t) ch] + (juce::uint32) v * 99991u, others);
    }
    const juce::SpinLock::ScopedLockType l (patLock); pats[(size_t) ch] = copy[(size_t) ch];
}

void DrumVaultProcessor::generateAll (bool onlyUnlocked)
{
    // orden musical: primero la caja y el kick (estructura), despues lo que se acomoda alrededor
    const int order[8] = { 1, 0, 7, 2, 3, 4, 5, 6 };
    for (int c : order) if (! onlyUnlocked || ! patLock8[(size_t) c]) generatePattern (c, true);
}

void DrumVaultProcessor::setVariation (int v) { for (auto& s : varSel) s = juce::jlimit (0, 3, v); }

hk::Notes DrumVaultProcessor::patternNotes (int ch) const
{
    hk::Notes n;
    auto copy = pats;
    for (int c = 0; c < dv::kCh; ++c)
    {
        if (ch >= 0 && c != ch) continue;
        const int note = (int) std::lround (cpar[c].note->load());
        for (auto& h : copy[(size_t) c][(size_t) varSel[(size_t) c]].hits) n.push_back ({ note, h.pos, h.len, h.vel, false, 0 });
    }
    std::sort (n.begin(), n.end(), [] (const hk::Note& a, const hk::Note& b) { return a.start < b.start; });
    return n;
}

juce::File DrumVaultProcessor::exportMidi (int ch, const juce::String& suffix)
{
    auto notes = patternNotes (ch);
    const juce::String nm = (ch < 0 ? juce::String ("Beat") : juce::String (dv::slotNames()[ch]) + juce::String (ch + 1)) + "_" + dv::genres()[gen.genre].removeCharacters (" &-") + "_" + juce::String (juce::roundToInt (gen.bpm)) + "bpm_" + juce::String::charToString ((juce::juce_wchar) ('A' + varSel[(size_t) juce::jmax (0, ch)])) + suffix;
    auto f = hk::midiFolder ("DRUMVAULT").getChildFile (juce::File::createLegalFileName (nm) + ".mid");
    return hk::writeMidi (notes, gen.bpm, f, false, nm) ? f : juce::File();
}

void DrumVaultProcessor::mapPreset (int base) { for (int c = 0; c < dv::kCh; ++c) setParam (dv::cp (c, "note"), (float) (base + c)); }

// ------------------------------------------------------------------ analisis de referencia (solo mide, no copia audio)
DrumVaultProcessor::RefResult DrumVaultProcessor::analyzeReference (const juce::File& file)
{
    RefResult res;
    juce::AudioFormatManager fm; fm.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> rd (fm.createReaderFor (file));
    if (rd == nullptr) { res.report = "No se pudo abrir el archivo."; return res; }
    const double sr = rd->sampleRate; const int n = (int) std::min<juce::int64> (rd->lengthInSamples, (juce::int64) (sr * 60.0));
    juce::AudioBuffer<float> b ((int) juce::jmax (1u, rd->numChannels), n); rd->read (&b, 0, n, 0, true, true);
    std::vector<float> mono ((size_t) n); for (int i = 0; i < n; ++i) { float s = 0; for (int c = 0; c < b.getNumChannels(); ++c) s += b.getSample (c, i); mono[(size_t) i] = s / b.getNumChannels(); }
    // flujo espectral por bandas (graves, medios, agudos) en cuadros de 1024 con salto de 512
    const int hop = 512, fftN = 1024; juce::dsp::FFT fft (10); std::vector<float> buf (2048), prev (513, 0.0f);
    std::vector<float> fLow, fMid, fHigh, flux; double centroid = 0, cden = 0, lowE = 0, totE = 0;
    for (int s = 0; s + fftN < n; s += hop)
    {
        std::fill (buf.begin(), buf.end(), 0.0f);
        for (int k = 0; k < fftN; ++k) buf[(size_t) k] = mono[(size_t) (s + k)] * (0.5f - 0.5f * std::cos (6.2832f * k / fftN));
        fft.performFrequencyOnlyForwardTransform (buf.data());
        float lo = 0, mi = 0, hi = 0, fl = 0;
        for (int k = 1; k < 512; ++k)
        {
            const float m = buf[(size_t) k], d = juce::jmax (0.0f, m - prev[(size_t) k]); prev[(size_t) k] = m;
            const double hz = k * sr / fftN;
            if (hz < 150) lo += d; else if (hz < 2500) mi += d; else hi += d;
            fl += d; centroid += hz * m; cden += m; totE += m * m; if (hz < 150) lowE += m * m;
        }
        fLow.push_back (lo); fMid.push_back (mi); fHigh.push_back (hi); flux.push_back (fl);
    }
    if (flux.size() < 64) { res.report = "El audio es muy corto."; return res; }
    // tempo por autocorrelacion del flujo (70-180 bpm)
    const double fps = sr / hop; double best = 0; int bestLag = 1;
    for (int lag = (int) (fps * 60.0 / 180.0); lag <= (int) (fps * 60.0 / 70.0); ++lag)
    {
        double a = 0; for (size_t i = (size_t) lag; i < flux.size(); ++i) a += flux[i] * flux[i - (size_t) lag];
        if (a > best) { best = a; bestLag = lag; }
    }
    double bpm = 60.0 * fps / bestLag; while (bpm < 75) bpm *= 2; while (bpm > 170) bpm /= 2;
    // golpes: picos de flujo por encima de la media movil
    auto onsets = [&] (const std::vector<float>& f) { std::vector<int> o; for (size_t i = 3; i + 3 < f.size(); ++i) { double m = 0; for (size_t k = i - 3; k <= i + 3; ++k) m += f[k]; m /= 7; if (f[i] > m * 1.8 && f[i] > f[i - 1] && f[i] >= f[i + 1]) o.push_back ((int) i); } return o; };
    auto oAll = onsets (flux), oHi = onsets (fHigh);
    const double secs = n / sr, beats = secs * bpm / 60.0;
    res.density = juce::jlimit (0.0f, 1.0f, (float) (oAll.size() / juce::jmax (1.0, beats)) / 4.0f);
    // swing: donde caen las semicorcheas impares respecto de la grilla
    double swAcc = 0; int swN = 0;
    for (int i : oHi)
    {
        const double beat = i / fps * bpm / 60.0; const double s16 = beat * 4.0; const double frac = s16 - std::floor (s16);
        if (((int) std::floor (s16)) % 2 == 1 || frac > 0.2) { swAcc += juce::jlimit (0.0, 0.5, frac < 0.5 ? frac : 0.0); ++swN; }
    }
    res.swing = swN > 0 ? juce::jlimit (0.0f, 0.8f, (float) (swAcc / swN) * 2.5f) : 0.0f;
    // variacion de velocidad: dispersion de la energia de los golpes
    double m = 0, v = 0; for (int i : oAll) m += flux[(size_t) i]; m /= juce::jmax ((size_t) 1, oAll.size()); for (int i : oAll) v += std::pow (flux[(size_t) i] - m, 2.0); v = std::sqrt (v / juce::jmax ((size_t) 1, oAll.size()));
    res.velVar = juce::jlimit (0.0f, 1.0f, (float) (v / (m + 1e-9)));
    res.bright = juce::jlimit (0.0f, 1.0f, (float) ((centroid / (cden + 1e-9)) / 5000.0));
    res.lowRatio = (float) (lowE / (totE + 1e-12));
    res.bpm = bpm; res.ok = true;
    // genero aproximado por tempo, swing, densidad y brillo
    int g = 3;
    if (res.swing > 0.35f && bpm < 100) g = res.bright < 0.35f ? 10 : 0;
    else if (bpm >= 135 && res.density > 0.55f) g = res.lowRatio > 0.35f ? 4 : 3;
    else if (bpm >= 135) g = 5;
    else if (bpm < 100 && res.bright < 0.4f) g = 6;
    else if (bpm >= 88 && bpm < 100 && res.density > 0.5f) g = 9;
    else if (bpm >= 100 && bpm < 115) g = 8;
    else if (bpm >= 118 && bpm < 132) g = 12;
    res.genre = g;
    res.transient = juce::jlimit (0.0f, 1.0f, (float) (best / (flux.size() * m * m + 1e-9)) * 0.5f + 0.3f);
    res.decay = juce::jlimit (0.1f, 0.9f, 1.0f - res.density * 0.6f);
    res.report = "Tempo " + juce::String (bpm, 1) + " BPM | swing " + juce::String ((int) (res.swing * 100)) + "% | densidad " + juce::String ((int) (res.density * 100)) + "% | variacion de golpes " + juce::String ((int) (res.velVar * 100))
                 + "% | brillo " + juce::String ((int) (res.bright * 100)) + "% | graves " + juce::String ((int) (res.lowRatio * 100)) + "% | genero cercano: " + dv::genres()[g];
    return res;
}

void DrumVaultProcessor::applyReference (const RefResult& r)
{
    if (! r.ok) return;
    lastRef = r;
    gen.genre = r.genre; gen.bpm = r.bpm; gen.swing = r.swing; gen.density = juce::jlimit (0.15f, 0.95f, r.density); gen.velVar = juce::jlimit (0.1f, 0.8f, r.velVar);
    genParams.genre = r.genre; genParams.tone = r.bright; genParams.transient = r.transient; genParams.decay = r.decay; genParams.body = juce::jlimit (0.0f, 1.0f, r.lowRatio * 1.6f);
    genParams.texture = r.bright < 0.3f ? 0.4f : 0.05f;
    generateKit();
    generateAll (false);
}

// ------------------------------------------------------------------ estado
void DrumVaultProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto st = apvts.copyState();
    st.setProperty ("presetName", currentName, nullptr); st.setProperty ("uiScale", uiScale.load(), nullptr); st.setProperty ("bank", bank.load(), nullptr);
    juce::ValueTree snd ("SOUNDS");
    for (int c = 0; c < dv::kCh; ++c) { snd.setProperty ("k" + juce::String (c), chKey[(size_t) c], nullptr); snd.setProperty ("n" + juce::String (c), chName[(size_t) c], nullptr); }
    st.removeChild (st.getChildWithName ("SOUNDS"), nullptr); st.appendChild (snd, nullptr);
    juce::ValueTree pd ("PADS");
    for (int p = 0; p < dv::kPads; ++p)
    {
        auto& s = pads[(size_t) p]; juce::ValueTree e ("P");
        e.setProperty ("key", s.key, nullptr); e.setProperty ("link", s.link, nullptr); e.setProperty ("pitch", s.pitch, nullptr); e.setProperty ("vol", s.vol, nullptr); e.setProperty ("pan", s.pan, nullptr);
        e.setProperty ("a", s.a, nullptr); e.setProperty ("d", s.d, nullptr); e.setProperty ("s", s.s, nullptr); e.setProperty ("r", s.r, nullptr); e.setProperty ("start", s.start, nullptr); e.setProperty ("end", s.end, nullptr);
        e.setProperty ("vsens", s.vsens, nullptr); e.setProperty ("rev", s.rev, nullptr); e.setProperty ("choke", s.choke, nullptr);
        pd.appendChild (e, nullptr);
    }
    st.appendChild (pd, nullptr);
    juce::ValueTree gp ("GEN");
    for (auto& g : generated) { juce::ValueTree e ("G"); e.setProperty ("key", g.first, nullptr); juce::MemoryBlock mb (&g.second, sizeof (dv::DrumParams)); e.setProperty ("p", mb.toBase64Encoding(), nullptr); gp.appendChild (e, nullptr); }
    st.appendChild (gp, nullptr);
    juce::ValueTree pt ("PATTERNS");
    pt.setProperty ("genre", gen.genre, nullptr); pt.setProperty ("bars", gen.bars, nullptr); pt.setProperty ("bpb", gen.beatsPerBar, nullptr); pt.setProperty ("res", gen.resolution, nullptr);
    pt.setProperty ("density", gen.density, nullptr); pt.setProperty ("complexity", gen.complexity, nullptr); pt.setProperty ("swing", gen.swing, nullptr); pt.setProperty ("humanize", gen.humanize, nullptr);
    pt.setProperty ("velVar", gen.velVar, nullptr); pt.setProperty ("prob", gen.probability, nullptr); pt.setProperty ("sync", gen.syncopation, nullptr); pt.setProperty ("rep", gen.repetition, nullptr);
    pt.setProperty ("var", gen.variation, nullptr); pt.setProperty ("int", gen.intensity, nullptr); pt.setProperty ("bpm", gen.bpm, nullptr);
    { const juce::SpinLock::ScopedLockType l (patLock);
      for (int c = 0; c < dv::kCh; ++c) for (int v = 0; v < 4; ++v)
      {
          juce::String s; for (auto& h : pats[(size_t) c][(size_t) v].hits) s << juce::String (h.pos, 4) << "," << juce::String (h.len, 3) << "," << h.vel << ";";
          pt.setProperty ("p" + juce::String (c) + "_" + juce::String (v), s, nullptr);
      } }
    for (int c = 0; c < dv::kCh; ++c) { pt.setProperty ("sel" + juce::String (c), varSel[(size_t) c], nullptr); pt.setProperty ("lock" + juce::String (c), patLock8[(size_t) c], nullptr); }
    st.appendChild (pt, nullptr);
    if (auto xml = st.createXml()) copyXmlToBinary (*xml, dest);
}

void DrumVaultProcessor::setStateInformation (const void* data, int size)
{
    auto xml = getXmlFromBinary (data, size); if (xml == nullptr || ! xml->hasTagName (apvts.state.getType())) return;
    auto st = juce::ValueTree::fromXml (*xml);
    currentName = st.getProperty ("presetName", "Init").toString(); kitName = currentName; uiScale = (float) st.getProperty ("uiScale", 0.8f); bank = (int) st.getProperty ("bank", 0);
    generated.clear();
    for (auto e : st.getChildWithName ("GEN")) { dv::DrumParams p; juce::MemoryBlock mb; mb.fromBase64Encoding (e.getProperty ("p").toString()); if (mb.getSize() == sizeof (p)) { std::memcpy (&p, mb.getData(), sizeof (p)); generated.push_back ({ e.getProperty ("key").toString(), p }); } }
    auto snd = st.getChildWithName ("SOUNDS"); auto pd = st.getChildWithName ("PADS"); auto pt = st.getChildWithName ("PATTERNS");
    st.removeChild (snd, nullptr); st.removeChild (pd, nullptr); st.removeChild (st.getChildWithName ("GEN"), nullptr); st.removeChild (pt, nullptr);
    apvts.replaceState (st);
    if (snd.isValid()) for (int c = 0; c < dv::kCh; ++c) { const auto k = snd.getProperty ("k" + juce::String (c)).toString(); if (k.isNotEmpty()) setChannelSound (c, k, snd.getProperty ("n" + juce::String (c)).toString()); }
    if (pd.isValid())
        for (int p = 0; p < juce::jmin (dv::kPads, pd.getNumChildren()); ++p)
        {
            auto e = pd.getChild (p); auto& s = pads[(size_t) p];
            s.key = e.getProperty ("key").toString(); s.link = e.getProperty ("link", -1); s.pitch = e.getProperty ("pitch", 0.0f); s.vol = e.getProperty ("vol", 0.0f); s.pan = e.getProperty ("pan", 0.0f);
            s.a = e.getProperty ("a", 0.0f); s.d = e.getProperty ("d", 2000.0f); s.s = e.getProperty ("s", 100.0f); s.r = e.getProperty ("r", 60.0f); s.start = e.getProperty ("start", 0.0f); s.end = e.getProperty ("end", 1.0f);
            s.vsens = e.getProperty ("vsens", 0.7f); s.rev = e.getProperty ("rev", false); s.choke = e.getProperty ("choke", 0);
            padSample[(size_t) p].store (nullptr); if (s.key.isNotEmpty() && s.link < 0) cache.request (s.key);
        }
    if (pt.isValid())
    {
        gen.genre = pt.getProperty ("genre", 3); gen.bars = pt.getProperty ("bars", 2); gen.beatsPerBar = pt.getProperty ("bpb", 4); gen.resolution = pt.getProperty ("res", 0);
        gen.density = pt.getProperty ("density", 0.5f); gen.complexity = pt.getProperty ("complexity", 0.5f); gen.swing = pt.getProperty ("swing", 0.0f); gen.humanize = pt.getProperty ("humanize", 0.2f);
        gen.velVar = pt.getProperty ("velVar", 0.3f); gen.probability = pt.getProperty ("prob", 1.0f); gen.syncopation = pt.getProperty ("sync", 0.4f); gen.repetition = pt.getProperty ("rep", 0.6f);
        gen.variation = pt.getProperty ("var", 0.3f); gen.intensity = pt.getProperty ("int", 0.6f); gen.bpm = pt.getProperty ("bpm", 140.0);
        const juce::SpinLock::ScopedLockType l (patLock);
        for (int c = 0; c < dv::kCh; ++c)
        {
            for (int v = 0; v < 4; ++v)
            {
                auto& P = pats[(size_t) c][(size_t) v]; P.hits.clear();
                for (auto& tok : juce::StringArray::fromTokens (pt.getProperty ("p" + juce::String (c) + "_" + juce::String (v)).toString(), ";", ""))
                { auto f = juce::StringArray::fromTokens (tok, ",", ""); if (f.size() == 3) P.hits.push_back ({ f[0].getDoubleValue(), f[1].getDoubleValue(), f[2].getIntValue() }); }
            }
            varSel[(size_t) c] = pt.getProperty ("sel" + juce::String (c), 0); patLock8[(size_t) c] = pt.getProperty ("lock" + juce::String (c), false);
        }
    }
}

// los pads con sonido propio se cargan en segundo plano y se publican aca
void DrumVaultProcessor::timerCallback()
{
    if (hostBpm.load() > 20.0) gen.bpm = hostBpm.load();   // el tempo del DAW manda (MIDI exportado y reproduccion)
    for (int p = 0; p < dv::kPads; ++p)
    {
        auto& s = pads[(size_t) p];
        if (s.link < 0 && s.key.isNotEmpty() && padSample[(size_t) p].load() == nullptr)
            if (auto* smp = cache.get (s.key)) padSample[(size_t) p].store (smp);
    }
}

// ------------------------------------------------------------------ audio
void DrumVaultProcessor::prepareToPlay (double s, int block)
{
    fs = s; maxBlock = juce::jmax (16, block);
    chBuf.setSize (dv::kCh * 2, maxBlock); padBuf.setSize (2, maxBlock);
    for (auto& f : fx) f.prepare (fs);
    for (auto& v : voices) v.s = nullptr;
    for (auto& l : limBuf) l.assign ((size_t) (fs * 0.002) + 2, 0.0f);
    limW = 0; limG = 1; mEnv = mTrF = mTrS = 0; for (auto& x : mLast) x = 99;
    for (int c = 0; c < dv::kCh; ++c) { smoothVol[c] = -1; smoothPan[c] = 0; }
}

void DrumVaultProcessor::chokeGroup (int group, int except)
{
    if (group <= 0) return;
    for (int i = 0; i < dv::kVoices; ++i)
        if (i != except && voices[i].on() && voices[i].choke == group && voices[i].fadeStep == 0) voices[i].fadeStep = (float) (1.0 / (0.004 * fs));
}

void DrumVaultProcessor::trigger (int ch, int pad, const dv::Sample* s, float vel, int note)
{
    if (s == nullptr || s->size() < 4) return;
    float tune, penv, ptime, a, d, sus, r, start, end, vs; bool rev, loop, gate; int choke, poly;
    if (ch >= 0)
    {
        auto& q = cpar[ch];
        tune = q.tune->load(); penv = q.penv->load(); ptime = q.ptime->load(); a = q.atk->load(); d = q.dec->load(); sus = q.sus->load() / 100.0f; r = q.rel->load();
        start = q.start->load(); end = q.end->load(); vs = q.vsens->load() / 100.0f; rev = q.rev->load() > 0.5f; loop = q.loop->load() > 0.5f; gate = q.gate->load() > 0.5f;
        choke = (int) std::lround (q.choke->load()); poly = (int) std::lround (q.poly->load());
        chFlash[(size_t) ch] = 1.0f;
    }
    else
    {
        auto& p = pads[(size_t) pad];
        tune = p.pitch; penv = 0; ptime = 50; a = p.a; d = p.d; sus = p.s / 100.0f; r = p.r; start = p.start; end = p.end; vs = p.vsens; rev = p.rev; loop = false; gate = false; choke = p.choke; poly = 4;
    }
    // polifonia por canal: si se pasa, apaga la mas vieja con un fundido corto
    if (ch >= 0)
    {
        int count = 0, oldest = -1; juce::uint32 oa = 0xffffffff;
        for (int i = 0; i < dv::kVoices; ++i) if (voices[i].on() && voices[i].ch == ch && voices[i].fadeStep == 0) { ++count; if (voices[i].age < oa) { oa = voices[i].age; oldest = i; } }
        if (count >= poly && oldest >= 0) voices[oldest].fadeStep = (float) (1.0 / (0.003 * fs));
    }
    int vi = -1;
    for (int i = 0; i < dv::kVoices; ++i) if (! voices[i].on()) { vi = i; break; }
    if (vi < 0) { juce::uint32 oa = 0xffffffff; for (int i = 0; i < dv::kVoices; ++i) if (voices[i].age < oa) { oa = voices[i].age; vi = i; } }
    chokeGroup (choke, vi);
    auto& v = voices[vi];
    v = dv::Voice();
    v.s = s; v.ch = ch; v.pad = pad; v.note = note; v.age = ++ageCounter; v.choke = choke;
    const double len = (double) s->size();
    v.startS = juce::jlimit (0.0, len - 2, start * len); v.endS = juce::jlimit (v.startS + 2, len - 1, end * len);
    v.rev = rev; v.loop = loop; v.gateMode = gate; v.gate = true;
    v.pos = rev ? v.endS - 1 : v.startS;
    v.inc = s->rate / fs * std::pow (2.0, tune / 12.0);
    v.vel = 1.0f - vs * (1.0f - vel);
    v.a = a < 0.05f ? 1.0f : (float) (1.0 / (a * 0.001 * fs));
    v.d = (float) std::exp (-1.0 / juce::jmax (1.0, d * 0.001 * fs / 4.6));
    v.sus = sus; v.rr = (float) std::exp (-1.0 / juce::jmax (1.0, r * 0.001 * fs / 4.6));
    v.stage = 1; v.env = a < 0.05f ? 1.0f : 0.0f; if (a < 0.05f) v.stage = 2;
    v.pEnv = penv; v.pEnvC = (float) std::exp (-1.0 / juce::jmax (1.0, ptime * 0.001 * fs / 4.6));
    if (ch < 0)
    {
        auto& p = pads[(size_t) pad];
        const float pan = juce::jlimit (-1.0f, 1.0f, p.pan / 100.0f), g = juce::Decibels::decibelsToGain (p.vol);
        v.gainL = g * std::sqrt (0.5f * (1.0f - pan)) * 1.4142f; v.gainR = g * std::sqrt (0.5f * (1.0f + pan)) * 1.4142f;
        padFlash[(size_t) pad] = 1.0f;
    }
}

void DrumVaultProcessor::triggerPad (int pad, float vel)
{
    // desde la interfaz: se encola como MIDI interno para que suene en el hilo de audio
    const int base = (int) std::lround (pPadBase->load());
    const int bk = pad / 16;
    if (bk != bank.load()) bank = bk;
    juce::ignoreUnused (base);
    padQueue.push (pad, vel);
}

void DrumVaultProcessor::processChannelFx (int c, float* L, float* R, int n)
{
    auto& q = cpar[c]; auto& F = fx[c];
    auto on = [] (std::atomic<float>* p) { return p->load() > 0.5f; };
    // transiente
    if (on (q.trnOn))
    {
        const float ga = q.trnAtk->load() / 100.0f, gs = q.trnSus->load() / 100.0f;
        const float af = (float) std::exp (-1.0 / (0.0015 * fs)), as = (float) std::exp (-1.0 / (0.03 * fs));
        for (int i = 0; i < n; ++i)
        {
            const float x = juce::jmax (std::abs (L[i]), std::abs (R[i]));
            F.trF = x > F.trF ? x : x + af * (F.trF - x); F.trS = x > F.trS ? x + as * (F.trS - x) : x + (float) std::exp (-1.0 / (0.15 * fs)) * (F.trS - x);
            const float diff = juce::jlimit (-1.0f, 1.0f, (F.trF - F.trS) / (F.trS + 1e-4f));
            const float g = juce::jlimit (0.2f, 4.0f, 1.0f + ga * juce::jmax (0.0f, diff) * 1.5f + gs * (diff < 0 ? -diff : 0.0f) * 1.2f);
            L[i] *= g; R[i] *= g;
        }
    }
    if (on (q.satOn))
    {
        const float d = q.satDrive->load() / 100.0f, g = 1.0f + d * 5.0f, comp = 1.0f / std::pow (g, 0.55f);
        const float a = (float) (1.0 - std::exp (-juce::MathConstants<double>::twoPi * q.satTone->load() / fs));
        for (int i = 0; i < n; ++i) { float l = std::tanh (L[i] * g + 0.1f * d * L[i] * L[i]) * comp, r = std::tanh (R[i] * g + 0.1f * d * R[i] * R[i]) * comp; F.dlp[0] += a * (l - F.dlp[0]); F.dlp[1] += a * (r - F.dlp[1]); L[i] = F.dlp[0]; R[i] = F.dlp[1]; }
    }
    if (on (q.dstOn))
    {
        const float g = 1.0f + q.dstAmt->load() * 0.4f, comp = 1.0f / std::pow (g, 0.7f);
        for (int i = 0; i < n; ++i) { L[i] = juce::jlimit (-1.0f, 1.0f, std::tanh (L[i] * g) * 1.3f) * comp * 1.2f; R[i] = juce::jlimit (-1.0f, 1.0f, std::tanh (R[i] * g) * 1.3f) * comp * 1.2f; }
    }
    if (on (q.crsOn))
    {
        const float qn = std::pow (2.0f, q.crsBits->load() - 1.0f); const int ds = (int) std::lround (q.crsRate->load());
        for (int i = 0; i < n; ++i) { if (F.crushCnt++ % juce::jmax (1, ds) == 0) { F.crushHold[0] = std::round (L[i] * qn) / qn; F.crushHold[1] = std::round (R[i] * qn) / qn; } L[i] = F.crushHold[0]; R[i] = F.crushHold[1]; }
    }
    if (on (q.eqOn))
    {
        const float g[4] = { q.eqLow->load(), q.eqLM->load(), q.eqHM->load(), q.eqHigh->load() };
        if (g[0] != F.lastEq[0] || g[1] != F.lastEq[1] || g[2] != F.lastEq[2] || g[3] != F.lastEq[3])
        {
            auto design = [this] (dv::BQ& b, int type, double f, double db, double qq)
            {
                const double A = std::pow (10.0, db / 40.0), w = juce::MathConstants<double>::twoPi * f / fs, cs = std::cos (w), sn = std::sin (w), al = sn / (2 * qq);
                double b0, b1, b2, a0, a1, a2;
                if (type == 0) { const double s2 = 2 * std::sqrt (A) * al; b0 = A * ((A + 1) - (A - 1) * cs + s2); b1 = 2 * A * ((A - 1) - (A + 1) * cs); b2 = A * ((A + 1) - (A - 1) * cs - s2); a0 = (A + 1) + (A - 1) * cs + s2; a1 = -2 * ((A - 1) + (A + 1) * cs); a2 = (A + 1) + (A - 1) * cs - s2; }
                else if (type == 2) { const double s2 = 2 * std::sqrt (A) * al; b0 = A * ((A + 1) + (A - 1) * cs + s2); b1 = -2 * A * ((A - 1) + (A + 1) * cs); b2 = A * ((A + 1) + (A - 1) * cs - s2); a0 = (A + 1) - (A - 1) * cs + s2; a1 = 2 * ((A - 1) - (A + 1) * cs); a2 = (A + 1) - (A - 1) * cs - s2; }
                else { b0 = 1 + al * A; b1 = -2 * cs; b2 = 1 - al * A; a0 = 1 + al / A; a1 = -2 * cs; a2 = 1 - al / A; }
                b.b0 = (float) (b0 / a0); b.b1 = (float) (b1 / a0); b.b2 = (float) (b2 / a0); b.a1 = (float) (a1 / a0); b.a2 = (float) (a2 / a0);
            };
            for (int ch = 0; ch < 2; ++ch) { design (F.eq[ch][0], 0, 90, g[0], 0.7); design (F.eq[ch][1], 1, 400, g[1], 0.9); design (F.eq[ch][2], 1, 2500, g[2], 0.9); design (F.eq[ch][3], 2, 8000, g[3], 0.7); }
            for (int k = 0; k < 4; ++k) F.lastEq[k] = g[k];
        }
        for (int i = 0; i < n; ++i) for (int k = 0; k < 4; ++k) { L[i] = F.eq[0][k].p (L[i]); R[i] = F.eq[1][k].p (R[i]); }
    }
    if (on (q.filOn))
    {
        const int t = (int) std::lround (q.filType->load()); const float res = q.filRes->load() / 100.0f;
        for (auto& s : F.svf) s.set (fs, q.filCut->load(), 0.5f + res * res * 10.0f);
        for (int i = 0; i < n; ++i)
        {
            float lp, bp, hp;
            F.svf[0].process (L[i], lp, bp, hp); L[i] = t <= 1 ? lp : (t == 2 ? hp : bp);
            F.svf[1].process (R[i], lp, bp, hp); R[i] = t <= 1 ? lp : (t == 2 ? hp : bp);
        }
        if (t == 0) { for (int i = 0; i < n; ++i) { const float a = 0.5f; F.dlp[0] += a * (L[i] - F.dlp[0]); L[i] = F.dlp[0] * 0.5f + L[i] * 0.5f; F.dlp[1] += a * (R[i] - F.dlp[1]); R[i] = F.dlp[1] * 0.5f + R[i] * 0.5f; } }
    }
    if (on (q.cmpOn))
    {
        const float thr = q.cmpThr->load(), ratio = q.cmpRat->load();
        const float at = (float) std::exp (-1.0 / (q.cmpAtt->load() * 0.001 * fs)), rl = (float) std::exp (-1.0 / (q.cmpRel->load() * 0.001 * fs));
        const float makeup = juce::Decibels::decibelsToGain (-thr * (1.0f - 1.0f / ratio) * 0.45f);
        for (int i = 0; i < n; ++i)
        {
            const float x = juce::jmax (std::abs (L[i]), std::abs (R[i]));
            F.compEnv = x > F.compEnv ? x + at * (F.compEnv - x) : x + rl * (F.compEnv - x);
            const float db = juce::Decibels::gainToDecibels (F.compEnv + 1e-9f);
            const float gr = db > thr ? (db - thr) * (1.0f - 1.0f / ratio) : 0.0f;
            const float g = juce::Decibels::decibelsToGain (-gr) * makeup;
            L[i] *= g; R[i] *= g;
        }
    }
    // reverse: el golpe anterior vuelve dado vuelta (eco invertido)
    if (on (q.rvsOn) || F.revPhase > 0)
    {
        const float mix = on (q.rvsOn) ? q.rvsMix->load() / 100.0f : 0.0f;
        const int N = (int) F.rv[0].size(); const int chunk = (int) (fs * 0.25);
        for (int i = 0; i < n; ++i)
        {
            F.rv[0][(size_t) F.rw] = L[i]; F.rv[1][(size_t) F.rw] = R[i];
            float ol = 0, orr = 0;
            for (int h = 0; h < 2; ++h)
            {
                const int ph = (int) ((F.revPhase + h * 0.5f) * chunk) % chunk;
                int rd = F.rw - 2 * ph - 1; while (rd < 0) rd += N;
                const float w = std::sin (juce::MathConstants<float>::pi * (float) ph / chunk);
                ol += F.rv[0][(size_t) rd] * w * w; orr += F.rv[1][(size_t) rd] * w * w;
            }
            F.revPhase += 1.0f / chunk; if (F.revPhase >= 1.0f) F.revPhase -= 1.0f;
            if (++F.rw >= N) F.rw = 0;
            L[i] += ol * mix; R[i] += orr * mix;
        }
        if (mix <= 0) F.revPhase = 0;
    }
    if (on (q.dlyOn))
    {
        static const double beats[7] = { 0.125, 0.25, 1.0 / 3.0, 0.5, 0.75, 1.0, 2.0 };
        const double d = juce::jlimit (16.0, (double) F.dly[0].size() - 4, beats[juce::jlimit (0, 6, (int) std::lround (q.dlyTime->load()))] * 60.0 / host.bpm * fs);
        const float fb = q.dlyFb->load() / 100.0f, mix = q.dlyMix->load() / 100.0f; const int N = (int) F.dly[0].size();
        for (int i = 0; i < n; ++i)
        {
            int rd = F.dw - (int) d; while (rd < 0) rd += N;
            const float yl = F.dly[0][(size_t) rd], yr = F.dly[1][(size_t) rd];
            F.dly[0][(size_t) F.dw] = L[i] + yr * fb; F.dly[1][(size_t) F.dw] = R[i] + yl * fb;   // ping pong
            if (++F.dw >= N) F.dw = 0;
            L[i] += yl * mix; R[i] += yr * mix;
        }
    }
}

void DrumVaultProcessor::processMaster (float* L, float* R, int n)
{
    const float sat = mSat->load() / 100.0f;
    if (std::abs (mTrans->load()) > 0.5f)
    {
        const float ga = mTrans->load() / 100.0f; const float af = (float) std::exp (-1.0 / (0.0015 * fs)), as = (float) std::exp (-1.0 / (0.03 * fs));
        for (int i = 0; i < n; ++i)
        {
            const float x = juce::jmax (std::abs (L[i]), std::abs (R[i]));
            mTrF = x > mTrF ? x : x + af * (mTrF - x); mTrS = x > mTrS ? x + as * (mTrS - x) : x + 0.9999f * (mTrS - x);
            const float g = juce::jlimit (0.3f, 3.0f, 1.0f + ga * juce::jlimit (0.0f, 1.0f, (mTrF - mTrS) / (mTrS + 1e-4f)));
            L[i] *= g; R[i] *= g;
        }
    }
    if (sat > 0.005f) { const float g = 1.0f + sat * 4.0f, c = 1.0f / std::pow (g, 0.6f); for (int i = 0; i < n; ++i) { L[i] = std::tanh (L[i] * g) * c * 1.1f; R[i] = std::tanh (R[i] * g) * c * 1.1f; } }
    const float lo = mLow->load(), hi = mHigh->load();
    if (std::abs (lo) > 0.05f || std::abs (hi) > 0.05f)
    {
        if (lo != mLast[0] || hi != mLast[1])
        {
            for (int ch = 0; ch < 2; ++ch)
            {
                auto shelf = [this] (dv::BQ& b, bool low, double f, double db)
                {
                    const double A = std::pow (10.0, db / 40.0), w = juce::MathConstants<double>::twoPi * f / fs, cs = std::cos (w), al = std::sin (w) / (2 * 0.7), s2 = 2 * std::sqrt (A) * al;
                    double b0, b1, b2, a0, a1, a2;
                    if (low) { b0 = A * ((A + 1) - (A - 1) * cs + s2); b1 = 2 * A * ((A - 1) - (A + 1) * cs); b2 = A * ((A + 1) - (A - 1) * cs - s2); a0 = (A + 1) + (A - 1) * cs + s2; a1 = -2 * ((A - 1) + (A + 1) * cs); a2 = (A + 1) + (A - 1) * cs - s2; }
                    else { b0 = A * ((A + 1) + (A - 1) * cs + s2); b1 = -2 * A * ((A - 1) + (A + 1) * cs); b2 = A * ((A + 1) + (A - 1) * cs - s2); a0 = (A + 1) - (A - 1) * cs + s2; a1 = 2 * ((A - 1) - (A + 1) * cs); a2 = (A + 1) - (A - 1) * cs - s2; }
                    b.b0 = (float) (b0 / a0); b.b1 = (float) (b1 / a0); b.b2 = (float) (b2 / a0); b.a1 = (float) (a1 / a0); b.a2 = (float) (a2 / a0);
                };
                shelf (mEq[ch][0], true, 100, lo); shelf (mEq[ch][1], false, 9000, hi);
            }
            mLast[0] = lo; mLast[1] = hi;
        }
        for (int i = 0; i < n; ++i) { L[i] = mEq[0][1].p (mEq[0][0].p (L[i])); R[i] = mEq[1][1].p (mEq[1][0].p (R[i])); }
    }
    if (mCompOn->load() > 0.5f)
    {
        const float thr = mThr->load(), ratio = mRatio->load(); const float at = (float) std::exp (-1.0 / (0.01 * fs)), rl = (float) std::exp (-1.0 / (0.15 * fs));
        const float mk = juce::Decibels::decibelsToGain (-thr * (1.0f - 1.0f / ratio) * 0.4f);
        for (int i = 0; i < n; ++i)
        {
            const float x = juce::jmax (std::abs (L[i]), std::abs (R[i]));
            mEnv = x > mEnv ? x + at * (mEnv - x) : x + rl * (mEnv - x);
            const float db = juce::Decibels::gainToDecibels (mEnv + 1e-9f); const float gr = db > thr ? (db - thr) * (1.0f - 1.0f / ratio) : 0.0f;
            const float g = juce::Decibels::decibelsToGain (-gr) * mk; L[i] *= g; R[i] *= g;
        }
    }
    const float og = juce::Decibels::decibelsToGain (mOut->load());
    const bool lim = mLimOn->load() > 0.5f; const float ceil = juce::Decibels::decibelsToGain (mCeil->load());
    const int la = (int) limBuf[0].size(); const float rel = (float) std::exp (-1.0 / (0.08 * fs));
    for (int i = 0; i < n; ++i)
    {
        float l = L[i] * og, r = R[i] * og;
        if (lim)
        {
            // limitador con 2 ms de anticipacion
            const float pk = juce::jmax (std::abs (l), std::abs (r));
            const float need = pk > ceil ? ceil / pk : 1.0f;
            limG = need < limG ? need : need + rel * (limG - need);
            const float dl = limBuf[0][(size_t) limW], dr = limBuf[1][(size_t) limW];
            limBuf[0][(size_t) limW] = l; limBuf[1][(size_t) limW] = r; if (++limW >= la) limW = 0;
            l = juce::jlimit (-ceil, ceil, dl * limG); r = juce::jlimit (-ceil, ceil, dr * limG);
        }
        L[i] = l; R[i] = r;
    }
}

void DrumVaultProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd;
    const int n = buffer.getNumSamples();
    for (int c = 0; c < buffer.getNumChannels(); ++c) buffer.clear (c, 0, n);
    host.update (getPlayHead(), n, fs);
    if (auto* ph = getPlayHead()) if (auto pos = ph->getPosition()) if (auto b = pos->getBpm()) hostBpm = *b;
    if (n > chBuf.getNumSamples()) { chBuf.setSize (dv::kCh * 2, n, false, false, true); padBuf.setSize (2, n, false, false, true); }
    chBuf.clear(); padBuf.clear();

    // ---- eventos: MIDI del DAW, pads de la interfaz, patron interno
    struct Ev { int pos, ch, pad; float vel; int note; bool off; };
    std::vector<Ev> evs; evs.reserve (64);
    const int midiCh = (int) std::lround (pMidiCh->load());
    const int padBase = (int) std::lround (pPadBase->load());
    for (const auto m : midi)
    {
        const auto msg = m.getMessage();
        if (midiCh > 0 && msg.getChannel() != midiCh) continue;
        if (msg.isNoteOn())
        {
            const int note = msg.getNoteNumber();
            if (learnCh.load() >= 0) { const int lc = learnCh.exchange (-1); setParam (dv::cp (lc, "note"), (float) note); }
            for (int c = 0; c < dv::kCh; ++c) if ((int) std::lround (cpar[c].note->load()) == note) evs.push_back ({ m.samplePosition, c, -1, msg.getFloatVelocity(), note, false });
            if (note >= padBase && note < padBase + 16) evs.push_back ({ m.samplePosition, -1, bank.load() * 16 + note - padBase, msg.getFloatVelocity(), note, false });
        }
        else if (msg.isNoteOff()) evs.push_back ({ m.samplePosition, -2, -1, 0, msg.getNoteNumber(), true });
        else if (msg.isAllNotesOff() || msg.isAllSoundOff()) for (auto& v : voices) v.fadeStep = (float) (1.0 / (0.005 * fs));
    }
    { int pad; float vel; while (padQueue.pop (pad, vel)) evs.push_back ({ 0, -1, pad, vel, -1, false }); }
    if (previewStart.exchange (false)) { prevS = previewSample.load(); prevPos = 0; }

    // patron interno: suena con el DAW (si PLAY PATTERN esta activo) o con el boton de play propio
    const bool hostRun = host.playing && host.hasPpq && pPatPlay->load() > 0.5f;
    const bool run = hostRun || internalPlay.load();
    if (run)
    {
        const double bpm = juce::jmax (40.0, host.bpm);
        const double bps = bpm / 60.0 / fs;
        double b0 = hostRun ? host.ppq : freeBeat;
        if (! hostRun) freeBeat += bps * n;
        const double loopLen = juce::jmax (1, gen.bars) * gen.beatsPerBar;
        const juce::SpinLock::ScopedTryLockType tl (patLock);
        if (tl.isLocked())
        {
            for (int c = 0; c < dv::kCh; ++c)
                for (auto& h : pats[(size_t) c][(size_t) varSel[(size_t) c]].hits)
                {
                    // posicion del golpe dentro de este bloque (con vuelta del loop)
                    const double s0 = std::fmod (b0, loopLen), s1 = s0 + bps * n;
                    for (double base : { 0.0, loopLen })
                    {
                        const double hp = h.pos + base;
                        if (hp >= s0 && hp < s1) { const int pos = juce::jlimit (0, n - 1, (int) ((hp - s0) / bps)); evs.push_back ({ pos, c, -1, h.vel / 127.0f, -1, false }); }
                    }
                }
        }
        playBeat = std::fmod (b0, loopLen);
    }
    else { playBeat = -1.0; freeBeat = 0; }
    std::sort (evs.begin(), evs.end(), [] (const Ev& a, const Ev& b) { return a.pos < b.pos; });

    // ---- solo / mute
    bool anySolo = false; for (int c = 0; c < dv::kCh; ++c) if (cpar[c].solo->load() > 0.5f) anySolo = true;

    // ---- render de voces por tramos entre eventos
    size_t ei = 0; int pos = 0;
    auto renderTo = [&] (int end)
    {
        const int len = end - pos; if (len <= 0) return;
        for (int vi = 0; vi < dv::kVoices; ++vi)
        {
            auto& v = voices[vi]; if (! v.on()) continue;
            float* L = v.ch >= 0 ? chBuf.getWritePointer (v.ch * 2, pos) : padBuf.getWritePointer (0, pos);
            float* R = v.ch >= 0 ? chBuf.getWritePointer (v.ch * 2 + 1, pos) : padBuf.getWritePointer (1, pos);
            const auto& s = *v.s;
            for (int i = 0; i < len; ++i)
            {
                // envolvente
                switch (v.stage)
                {
                    case 1: v.env += v.a; if (v.env >= 1.0f) { v.env = 1.0f; v.stage = 2; } break;
                    case 2: v.env = v.sus + (v.env - v.sus) * v.d; break;
                    case 3: v.env *= v.rr; break;
                    default: break;
                }
                if (v.fadeStep > 0) { v.fade -= v.fadeStep; if (v.fade <= 0) { v.s = nullptr; break; } }
                const double inc = v.inc * (v.pEnv != 0 ? std::pow (2.0, v.pEnv / 12.0) : 1.0);
                v.pEnv *= v.pEnvC;
                const int i0 = (int) v.pos; const float fr = (float) (v.pos - i0);
                if (i0 < 0 || i0 + 1 >= s.size()) { v.s = nullptr; break; }
                const float g = v.env * v.vel * v.fade;
                L[i] += (s.L[(size_t) i0] + (s.L[(size_t) i0 + 1] - s.L[(size_t) i0]) * fr) * g * v.gainL;
                R[i] += (s.R[(size_t) i0] + (s.R[(size_t) i0 + 1] - s.R[(size_t) i0]) * fr) * g * v.gainR;
                v.pos += v.rev ? -inc : inc;
                if (! v.rev && v.pos >= v.endS) { if (v.loop) v.pos = v.startS + (v.pos - v.endS); else { v.s = nullptr; break; } }
                if (v.rev && v.pos <= v.startS) { if (v.loop) v.pos = v.endS - (v.startS - v.pos); else { v.s = nullptr; break; } }
                if (v.stage == 3 && v.env < 1e-4f) { v.s = nullptr; break; }
                if (v.stage == 2 && v.sus < 1e-4f && v.env < 1e-4f) { v.s = nullptr; break; }
            }
        }
        // vista previa del navegador
        if (prevS != nullptr)
        {
            float* L = padBuf.getWritePointer (0, pos); float* R = padBuf.getWritePointer (1, pos);
            const double inc = prevS->rate / fs;
            for (int i = 0; i < len; ++i)
            {
                const int i0 = (int) prevPos; if (i0 + 1 >= prevS->size()) { prevS = nullptr; break; }
                L[i] += prevS->L[(size_t) i0] * 0.8f; R[i] += prevS->R[(size_t) i0] * 0.8f; prevPos += inc;
            }
        }
        pos = end;
    };
    while (ei < evs.size())
    {
        renderTo (evs[ei].pos);
        const auto& e = evs[ei++];
        if (e.off)
        {
            for (auto& v : voices) if (v.on() && v.note == e.note && v.gateMode && v.stage != 3) v.stage = 3;
            continue;
        }
        if (e.ch >= 0)
        {
            if (cpar[e.ch].mute->load() > 0.5f || (anySolo && cpar[e.ch].solo->load() < 0.5f)) { chFlash[(size_t) e.ch] = 0.4f; continue; }
            trigger (e.ch, -1, chSample[(size_t) e.ch].load(), e.vel, e.note);
        }
        else if (e.pad >= 0)
        {
            const auto& p = pads[(size_t) e.pad];
            padFlash[(size_t) e.pad] = 1.0f;
            if (p.link >= 0) { if (! (cpar[p.link].mute->load() > 0.5f)) trigger (p.link, -1, chSample[(size_t) p.link].load(), e.vel, -1); }
            else trigger (-1, e.pad, padSample[(size_t) e.pad].load(), e.vel, e.note);
        }
    }
    renderTo (n);

    // ---- canales: efectos, volumen, paneo, ruteo
    float* ML = buffer.getWritePointer (0); float* MR = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : nullptr;
    for (int i = 0; i < n; ++i) { ML[i] = padBuf.getSample (0, i); if (MR) MR[i] = padBuf.getSample (1, i); }
    const float sm = 1.0f - std::exp (-1.0f / (float) (0.01 * fs));
    for (int c = 0; c < dv::kCh; ++c)
    {
        float* L = chBuf.getWritePointer (c * 2); float* R = chBuf.getWritePointer (c * 2 + 1);
        processChannelFx (c, L, R, n);
        const float vT = juce::Decibels::decibelsToGain (cpar[c].vol->load(), -59.0f), pT = cpar[c].pan->load() / 100.0f;
        if (smoothVol[c] < 0) { smoothVol[c] = vT; smoothPan[c] = pT; }
        float pk = 0;
        for (int i = 0; i < n; ++i)
        {
            smoothVol[c] += (vT - smoothVol[c]) * sm; smoothPan[c] += (pT - smoothPan[c]) * sm;
            const float gl = smoothVol[c] * std::sqrt (0.5f * (1.0f - smoothPan[c])) * 1.4142f, gr = smoothVol[c] * std::sqrt (0.5f * (1.0f + smoothPan[c])) * 1.4142f;
            L[i] *= gl; R[i] *= gr; pk = juce::jmax (pk, juce::jmax (std::abs (L[i]), std::abs (R[i])));
        }
        meter[(size_t) c] = juce::jmax (pk, meter[(size_t) c].load() * 0.8f);
        // salida: bus propio si el DAW lo activo, si no al main
        const int out = (int) std::lround (cpar[c].out->load());
        bool routed = false;
        if (out > 0 && out < getBusCount (false))
        {
            auto* bus = getBus (false, out);
            if (bus != nullptr && bus->isEnabled() && bus->getNumberOfChannels() > 0)
            {
                auto ab = getBusBuffer (buffer, false, out);
                ab.addFrom (0, 0, L, n); if (ab.getNumChannels() > 1) ab.addFrom (1, 0, R, n); else ab.addFrom (0, 0, R, n);
                routed = true;
            }
        }
        if (! routed) for (int i = 0; i < n; ++i) { if (MR) { ML[i] += L[i]; MR[i] += R[i]; } else ML[i] += 0.5f * (L[i] + R[i]); }
    }
    processMaster (ML, MR ? MR : ML, n);
    float pl = 0, pr = 0; for (int i = 0; i < n; ++i) { pl = juce::jmax (pl, std::abs (ML[i])); if (MR) pr = juce::jmax (pr, std::abs (MR[i])); }
    masterMeter[0] = juce::jmax (pl, masterMeter[0].load() * 0.85f); masterMeter[1] = juce::jmax (MR ? pr : pl, masterMeter[1].load() * 0.85f);
}

juce::AudioProcessorEditor* DrumVaultProcessor::createEditor() { return new DrumVaultEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new DrumVaultProcessor(); }
