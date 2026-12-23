#include "Processor.h"
#include "Editor.h"
#include "WoodBassData.h"

using namespace zf;
using namespace wb;

const juce::StringArray WoodBassProcessor::artNames { "UPRIGHT", "PIZZICATO", "FINGERED", "MUTED", "BOWED", "DEEP", "STACCATO", "TREMOLO", "SLAP" };
const juce::StringArray WoodBassProcessor::roomNames { "Studio A", "Small Studio", "Vintage Room", "Jazz Club", "Large Wooden Room", "Dry Booth" };

// nombre, categoria, set pizz, set arco, clase, bodyHz, bodyDb, woodHz, woodDb, brightDb, lpHz, decay(s, 0 natural), attackDb, subDb, mwah, pickup, noiseDb, nota
const std::array<InstDef, 50>& WoodBassProcessor::instruments()
{
    static const std::array<InstDef, 50> t { {
        // A - UPRIGHT (grabaciones reales y voicings de ellas)
        { "Upright Bass",            "A Upright", UPR1, ARC1, REAL,   100, 0, 700, 0, 0, 16000, 0, 0, -60, 0, 0, 0, "Contrabajo Rubner 1958 real, pizzicato 3 capas x 4 RR" },
        { "1958 Rubner Natural",     "A Upright", UPR1, ARC1, REAL,   100, -2, 700, -1, -1, 18000, 0, 0, -60, 0, 0, -3, "La grabacion tal cual, sin voicing" },
        { "Orchestral Contrabass",   "A Upright", UPR2, ARC2, REAL,   90, 1, 650, 0, 1, 16000, 0, 0, -60, 0, 0, 0, "Contrabajo solo VSCO-2 real" },
        { "Jazz Club Upright",       "A Upright", UPR1, ARC1, VOICED, 110, 3, 600, 2, -2, 9000, 0, 1, -60, 0, 0, 2, "Rubner real con voicing de club: mas cuerpo, menos agudo" },
        { "Gut String Upright",      "A Upright", UPR1, ARC1, VOICED, 95, 4, 550, 3, -6, 5500, 1.2f, 3, -60, 0, 0, 3, "Voicing tipo tripa sobre el Rubner real (no es una grabacion de cuerdas de tripa)" },
        { "Rockabilly Upright",      "A Upright", UPR1, ARC1, VOICED, 120, 1, 800, 3, 3, 14000, 0.9f, 5, -60, 0, 0, 5, "Rubner real + golpes de slap reales" },
        { "Bright Steel Upright",    "A Upright", UPR2, ARC2, VOICED, 90, -1, 900, 2, 5, 18000, 0, 3, -60, 0, 0, 0, "VSCO real con mas brillo de cuerda" },
        { "Deep Studio Upright",     "A Upright", UPR1, ARC1, VOICED, 80, 6, 500, -1, -2, 9000, 0, 0, -18, 0, 0, 0, "Rubner real con graves de estudio y sub suave" },
        { "Dry Booth Upright",       "A Upright", UPR2, ARC2, VOICED, 110, 0, 800, 1, 2, 15000, 1.5f, 2, -60, 0, 0, 2, "VSCO real seco y corto" },
        { "Vintage Radio Upright",   "A Upright", UPR1, ARC1, VOICED, 140, -3, 1000, 4, -4, 4500, 0, 0, -60, 0, 0.3f, 0, "Rubner real con banda angosta de radio" },
        { "Soft Felt Upright",       "A Upright", UPR2, ARC2, VOICED, 100, 2, 600, 0, -8, 4000, 1.4f, -6, -60, 0, 0, -6, "VSCO real muy redondo" },
        { "Big Room Upright",        "A Upright", UPR1, ARC1, VOICED, 90, 3, 650, 1, 0, 14000, 0, 0, -60, 0, 0, 0, "Rubner real pensado para sala grande" },
        // B - FRETLESS (sin grabaciones propias)
        { "Fretless Acoustic",       "B Fretless", UPR1, ARC1, PROVISIONAL, 110, 1, 900, 3, 2, 9000, 2.0f, 0, -60, 0.4f, 0.1f, -2, "PROVISIONAL: falta grabar un bajo acustico fretless. Usa el Rubner real con voicing" },
        { "Fretless Mwah",           "B Fretless", UPR1, ARC1, PROVISIONAL, 120, 0, 1000, 4, 3, 10000, 2.2f, 0, -60, 1.0f, 0.1f, -3, "PROVISIONAL: falta fretless con mwah. Mwah simulado con filtro" },
        { "Fretless Warm",           "B Fretless", UPR2, ARC2, PROVISIONAL, 100, 3, 700, 2, -3, 6000, 2.0f, -2, -60, 0.3f, 0, -4, "PROVISIONAL: falta fretless calido" },
        { "Fretless Jazz",           "B Fretless", UPR1, ARC1, PROVISIONAL, 110, 2, 850, 3, 0, 8000, 1.8f, 0, -60, 0.6f, 0.2f, -2, "PROVISIONAL: falta fretless jazz" },
        { "Fretless Piezo",          "B Fretless", UPR2, ARC2, PROVISIONAL, 150, -2, 1200, 5, 4, 12000, 1.6f, 2, -60, 0.5f, 0.8f, -4, "PROVISIONAL: falta fretless por piezo" },
        { "Fretless Dark",           "B Fretless", UPR1, ARC1, PROVISIONAL, 90, 4, 600, 1, -6, 4500, 2.0f, -2, -24, 0.3f, 0, -6, "PROVISIONAL: falta fretless oscuro" },
        { "Fretless Bright",         "B Fretless", UPR2, ARC2, PROVISIONAL, 120, -1, 1100, 3, 6, 16000, 1.6f, 3, -60, 0.7f, 0.2f, 0, "PROVISIONAL: falta fretless brillante" },
        { "Fretless Soft",           "B Fretless", UPR1, ARC1, PROVISIONAL, 100, 2, 750, 1, -4, 5000, 2.4f, -5, -60, 0.4f, 0, -8, "PROVISIONAL: falta fretless suave" },
        // C - GUITARRAS BAJO ACUSTICAS (sin grabaciones propias)
        { "Acoustic Bass Guitar",    "C Acoustic Bass Guitar", UPR2, ARC2, PROVISIONAL, 120, 2, 950, 4, 4, 12000, 1.4f, 3, -60, 0, 0.2f, 0, "PROVISIONAL: falta grabar un bajo acustico de guitarra (ABG)" },
        { "ABG Piezo DI",            "C Acoustic Bass Guitar", UPR2, ARC2, PROVISIONAL, 160, -3, 1300, 6, 5, 11000, 1.2f, 4, -60, 0, 1.0f, -3, "PROVISIONAL: falta ABG por piezo" },
        { "ABG Pick",                "C Acoustic Bass Guitar", UPR1, ARC1, PROVISIONAL, 130, 0, 1100, 4, 7, 15000, 1.0f, 6, -60, 0, 0.3f, 4, "PROVISIONAL: falta ABG con pua" },
        { "ABG Thumb",               "C Acoustic Bass Guitar", UPR1, ARC1, PROVISIONAL, 110, 3, 800, 2, -2, 6000, 1.1f, 0, -60, 0, 0.1f, 0, "PROVISIONAL: falta ABG con pulgar" },
        { "Jumbo Acoustic Bass",     "C Acoustic Bass Guitar", UPR2, ARC2, PROVISIONAL, 95, 5, 700, 3, 2, 12000, 1.6f, 2, -60, 0, 0.1f, 0, "PROVISIONAL: falta jumbo acustico" },
        { "Archtop Bass",            "C Acoustic Bass Guitar", UPR1, ARC1, PROVISIONAL, 130, 1, 1000, 5, 1, 9000, 1.3f, 2, -60, 0, 0.3f, 0, "PROVISIONAL: falta archtop" },
        { "Parlor Bass",             "C Acoustic Bass Guitar", UPR2, ARC2, PROVISIONAL, 160, -2, 1200, 4, 3, 10000, 1.0f, 2, -60, 0, 0.2f, 0, "PROVISIONAL: falta parlor" },
        { "Nylon Bass",              "C Acoustic Bass Guitar", UPR1, ARC1, PROVISIONAL, 110, 2, 850, 2, -3, 6500, 1.3f, 0, -60, 0, 0.1f, -2, "PROVISIONAL: falta bajo de nylon" },
        { "Flatwound Acoustic",      "C Acoustic Bass Guitar", UPR2, ARC2, PROVISIONAL, 100, 3, 700, 1, -5, 5000, 1.2f, 0, -60, 0, 0.2f, -4, "PROVISIONAL: falta acustico entorchado plano" },
        { "Roundwound Acoustic",     "C Acoustic Bass Guitar", UPR2, ARC2, PROVISIONAL, 120, 1, 1000, 3, 6, 16000, 1.5f, 3, -60, 0, 0.2f, 2, "PROVISIONAL: falta acustico entorchado redondo" },
        // D - ARCO (grabaciones reales)
        { "Arco Contrabass",         "D Bowed", ARC1, ARC1, REAL,   100, 0, 700, 0, 0, 16000, 0, 0, -60, 0, 0, 0, "Rubner arco real (p / f / ff)" },
        { "Arco Vibrato",            "D Bowed", ARC2, ARC2, REAL,   90, 1, 650, 0, 1, 16000, 0, 0, -60, 0, 0, 0, "VSCO arco con vibrato real" },
        { "Arco Soft",               "D Bowed", ARC1, ARC1, VOICED, 100, 2, 600, 1, -4, 6000, 0, -4, -60, 0, 0, -4, "Rubner arco real suave" },
        { "Tremolo Bass",            "D Bowed", TREM, TREM, REAL,   100, 0, 700, 0, 0, 16000, 0, 0, -60, 0, 0, 0, "VSCO tremolo real" },
        { "Dark Arco",               "D Bowed", ARC1, ARC1, VOICED, 80, 5, 500, 0, -6, 3500, 0, -2, -24, 0, 0, 0, "Rubner arco real oscuro con sub" },
        // E - MUTED / ESPECIALES
        { "Palm Muted Upright",      "E Muted & Special", UPR1, ARC1, VOICED, 110, 3, 650, 2, -4, 3500, 0.35f, 2, -60, 0, 0, 3, "Rubner real apagado + notas apagadas reales" },
        { "Spiccato Bass",           "E Muted & Special", SPIC, SPIC, REAL,   100, 0, 700, 0, 0, 16000, 0, 0, -60, 0, 0, 0, "VSCO spiccato real" },
        { "Slap Upright",            "E Muted & Special", UPR1, ARC1, REAL,   120, 1, 800, 3, 3, 15000, 0.8f, 5, -60, 0, 0, 8, "Rubner real + slaps reales del mismo bajo" },
        { "Ghost Notes Upright",     "E Muted & Special", UPR1, ARC1, VOICED, 100, 4, 600, 0, -5, 2500, 0.18f, -2, -60, 0, 0, 6, "Notas fantasma: Rubner real muy corto" },
        { "Body Hits",               "E Muted & Special", NOIS, NOIS, REAL,   100, 0, 700, 0, 0, 16000, 0, 0, -60, 0, 0, 0, "Golpes, slaps y ruidos reales del Rubner repartidos en el teclado" },
        // F - MUNDO / CARACTER
        { "Cello Pizzicato",         "F World & Character", CPIZ, ARC2, REAL,   180, 0, 900, 0, 0, 16000, 0, 0, -60, 0, 0, 0, "Seccion de cellos VSCO real (registro alto)" },
        { "Piccolo Upright",         "F World & Character", CPIZ, ARC2, VOICED, 200, 2, 1000, 2, 2, 12000, 0, 2, -60, 0, 0, 0, "Cellos reales con voicing de bajo piccolo" },
        { "Guitarron",               "F World & Character", UPR2, ARC2, PROVISIONAL, 140, 2, 1100, 5, 5, 12000, 0.9f, 5, -60, 0, 0.2f, 3, "PROVISIONAL: falta grabar un guitarron mexicano" },
        { "Bass Balalaika",          "F World & Character", UPR2, ARC2, PROVISIONAL, 170, 0, 1300, 6, 6, 12000, 0.7f, 6, -60, 0, 0.1f, 2, "PROVISIONAL: falta balalaika contrabajo" },
        { "Washtub Bass",            "F World & Character", UPR1, ARC1, PROVISIONAL, 85, 6, 450, 4, -6, 3500, 0.6f, 3, -60, 0, 0, 6, "PROVISIONAL: falta washtub bass" },
        { "Bass Ukulele",            "F World & Character", UPR2, ARC2, PROVISIONAL, 130, 3, 900, 2, -2, 6000, 0.8f, 1, -60, 0, 0.3f, 0, "PROVISIONAL: falta bajo ukelele (cuerdas de goma)" },
        { "Dub Upright",             "F World & Character", UPR1, ARC1, VOICED, 75, 7, 450, -2, -6, 3000, 0, 0, -12, 0, 0, -4, "Rubner real profundo para dub" },
        { "Lo-Fi Tape Upright",      "F World & Character", UPR1, ARC1, VOICED, 110, 2, 700, 2, -5, 5000, 0, 0, -60, 0, 0, 2, "Rubner real con caracter de cinta" },
        { "Cinematic Sub Upright",   "F World & Character", UPR2, ARC2, VOICED, 70, 6, 500, 0, -3, 8000, 0, 2, -8, 0, 0, 0, "VSCO real + sub octava" },
        { "Ambient Bowed Swell",     "F World & Character", ARC2, ARC2, VOICED, 90, 2, 600, 0, -2, 7000, 0, -6, -24, 0, 0, -6, "VSCO arco real con entrada lenta" },
    } };
    return t;
}

Layout WoodBassProcessor::layout()
{
    Layout l;
    juce::StringArray inames; for (auto& d : instruments()) inames.add (d.name);
    auto pct = [&l] (const char* id, const char* nm, float def) { l.add (pFloat (id, nm, { 0.0f, 100.0f, 1.0f }, def, "%", 0)); };
    l.add (pChoice ("inst", "Instrument", inames, 0));
    l.add (pChoice ("art", "Articulation", artNames, 0));
    l.add (pChoice ("style", "Playing Style", { "NATURAL", "VINTAGE", "DUSTY" }, 0));
    pct ("body", "Body", 50); pct ("wood", "Wood", 50); pct ("string", "String", 50); pct ("attack", "Attack", 50);
    pct ("finger", "Finger", 30); pct ("round", "Roundness", 30); pct ("release", "Release", 40); pct ("human", "Humanize", 30);
    l.add (pFloat ("micClose", "Close Mic", { -60.0f, 6.0f, 0.1f }, 0.0f, "dB"));
    l.add (pFloat ("micRoom", "Room Mic", { -60.0f, 6.0f, 0.1f }, -12.0f, "dB"));
    l.add (pFloat ("micPickup", "Pickup", { -60.0f, 6.0f, 0.1f }, -20.0f, "dB"));
    pct ("micPos", "Mic Position", 35);
    l.add (pChoice ("room", "Room", roomNames, 0));
    l.add (pBool ("fxOn", "Tone & FX", true));
    l.add (pBool ("eqOn", "EQ On", true));
    l.add (pFloat ("eqLow", "EQ Low", { -12.0f, 12.0f, 0.1f }, 0.0f, "dB")); l.add (pFloat ("eqMid", "EQ Mid", { -12.0f, 12.0f, 0.1f }, 0.0f, "dB")); l.add (pFloat ("eqHigh", "EQ High", { -12.0f, 12.0f, 0.1f }, 0.0f, "dB"));
    l.add (pBool ("tapeOn", "Tape On", false)); pct ("tapeDrive", "Tape Drive", 30); pct ("tapeMix", "Tape Mix", 100);
    l.add (pBool ("compOn", "Comp On", false));
    l.add (pFloat ("compThr", "Comp Threshold", { -40.0f, 0.0f, 0.1f }, -18.0f, "dB")); l.add (pFloat ("compRatio", "Comp Ratio", { 1.0f, 10.0f, 0.1f }, 3.0f, ":1"));
    l.add (pBool ("revOn", "Reverb On", false)); pct ("revSize", "Reverb Size", 50); pct ("revMix", "Reverb Mix", 20);
    l.add (pFloat ("volume", "Volume", { -30.0f, 6.0f, 0.1f }, -3.0f, "dB"));
    l.add (pFloat ("bendRange", "Bend Range", { 1.0f, 12.0f, 1.0f }, 2.0f, "st", 0));
    l.add (pBool ("mono", "Mono / Legato", true));
    l.add (pFloat ("glide", "Glide", { 0.0f, 400.0f, 1.0f }, 0.0f, "ms", 0));
    return l;
}

WoodBassProcessor::WoodBassProcessor()
    : SynthBase (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true), layout(), "WoodBass"),
      juce::Thread ("WoodBass loader")
{
    buildPresets();
    startThread();
}

WoodBassProcessor::~WoodBassProcessor() { stopThread (4000); }

// ------------------------------------------------------------------ carga
void WoodBassProcessor::run()
{
    int size = 0;
    const char* data = WoodBassData::getNamedResource ("woodbass_pack", size);
    if (data == nullptr || size < 8 || std::memcmp (data, "WBP1", 4) != 0) { ready = true; return; }
    juce::FlacAudioFormat flac;
    std::vector<Zone> out;
    int p = 4; juce::uint32 count; std::memcpy (&count, data + p, 4); p += 4;
    out.reserve (count);
    for (juce::uint32 i = 0; i < count && ! threadShouldExit(); ++i)
    {
        juce::uint16 nl; std::memcpy (&nl, data + p, 2); p += 2;
        const juce::String line (juce::CharPointer_UTF8 (data + p), (size_t) nl); p += nl;
        juce::uint32 len; std::memcpy (&len, data + p, 4); p += 4;
        auto toks = juce::StringArray::fromTokens (line, "|", "");
        auto* mis = new juce::MemoryInputStream (data + p, len, false);
        p += (int) len;
        std::unique_ptr<juce::AudioFormatReader> rd (flac.createReaderFor (mis, true));
        if (rd == nullptr || toks.size() < 8) continue;
        Zone z;
        const juce::StringArray setNames { "UPR1", "UPR2", "ARC1", "ARC2", "SPIC", "TREM", "CPIZ", "NOIS" };
        z.set = setNames.indexOf (toks[0]); if (z.set < 0) continue;
        z.name = toks[1]; z.root = toks[2].getIntValue(); z.vel = toks[3].getIntValue(); z.rr = toks[4].getIntValue();
        z.loopA = toks[5].getIntValue(); z.loopB = toks[6].getIntValue(); z.gain = 1.0f / juce::jmax (0.01f, toks[7].getFloatValue());
        juce::AudioBuffer<float> b (1, (int) rd->lengthInSamples);
        rd->read (&b, 0, (int) rd->lengthInSamples, 0, true, false);
        z.data.resize ((size_t) b.getNumSamples() + 4, 0);
        const float* r = b.getReadPointer (0);
        for (int k = 0; k < b.getNumSamples(); ++k) z.data[(size_t) k] = (juce::int16) juce::jlimit (-32767, 32767, (int) std::lround (r[k] * 32767.0f));
        out.push_back (std::move (z));
        zonesLoaded = (int) out.size();
    }
    zones = std::move (out);
    ready = true;
}

const Zone* WoodBassProcessor::pick (int set, int note, int velLayer, int& rr) const
{
    const std::vector<Zone>* src = &zones;
    std::shared_ptr<std::vector<Zone>> uz;
    if (set == USER) { juce::SpinLock::ScopedLockType sl (userLock); uz = userZones; if (! uz) return nullptr; src = uz.get(); }
    int bestD = 1000, bestRoot = -1;
    for (auto& z : *src) if (z.set == set) { const int d = std::abs (z.root - note) * 2 + (z.root > note ? 1 : 0); if (d < bestD) { bestD = d; bestRoot = z.root; } }
    if (bestRoot < 0) return nullptr;
    int bestVD = 100;
    for (auto& z : *src) if (z.set == set && z.root == bestRoot) bestVD = juce::jmin (bestVD, std::abs (z.vel - velLayer));
    std::vector<const Zone*> cand;
    for (auto& z : *src) if (z.set == set && z.root == bestRoot && std::abs (z.vel - velLayer) == bestVD) cand.push_back (&z);
    if (cand.empty()) return nullptr;
    return cand[(size_t) (rr++ % (int) cand.size())];
}

// ------------------------------------------------------------------ usuario
juce::String WoodBassProcessor::userFolderFor (int slot) const { auto it = userFolders.find (slot); return it == userFolders.end() ? juce::String() : it->second; }
void WoodBassProcessor::setUserFolder (int slot, const juce::String& path)
{
    if (path.isEmpty()) userFolders.erase (slot); else userFolders[slot] = path;
    userSlotLoaded = -2;   // fuerza recarga
    loadUserZones (idx ("inst"));
}
void WoodBassProcessor::loadUserZones (int slot)
{
    if (slot == userSlotLoaded) return;
    userSlotLoaded = slot;
    auto folder = juce::File (userFolderFor (slot));
    auto nz = std::make_shared<std::vector<Zone>>();
    if (folder.isDirectory())
    {
        juce::AudioFormatManager fm; fm.registerBasicFormats();
        for (auto& f : folder.findChildFiles (juce::File::findFiles, false, "*.wav;*.aif;*.aiff;*.flac"))
        {
            // nombre: <nota>[_v1..v4][_rr1..rr4][_arco]  ej. E1_v2_rr1.wav  F#2_arco.wav
            auto nm = f.getFileNameWithoutExtension(); auto toks = juce::StringArray::fromTokens (nm.toLowerCase(), "_- ", "");
            int root = -1, vel = 1, rr = 0; bool arco = false;
            for (auto& t : toks)
            {
                if (t.startsWith ("rr")) rr = juce::jmax (0, t.substring (2).getIntValue() - 1);
                else if (t.startsWith ("v") && t.length() <= 2) vel = juce::jlimit (0, 3, t.substring (1).getIntValue() - 1);
                else if (t == "arco" || t == "bowed") arco = true;
                else if (root < 0 && t.isNotEmpty() && juce::String ("cdefgab").containsChar (t[0]))
                {
                    static const int base[7] = { 9, 11, 0, 2, 4, 5, 7 };   // a b c d e f g
                    int n = base[t[0] - 'a']; int k = 1;
                    if (t[k] == '#' || t[k] == 's') { ++n; ++k; } else if (t[k] == 'b' && t.length() > 2) { --n; ++k; }
                    if (k < t.length()) root = 12 * (t.substring (k).getIntValue() + 1) + n;
                }
            }
            if (root < 0) continue;
            std::unique_ptr<juce::AudioFormatReader> rd (fm.createReaderFor (f));
            if (rd == nullptr) continue;
            const int len = (int) std::min<long long> ((long long) rd->lengthInSamples, (long long) (rd->sampleRate * 12.0));
            juce::AudioBuffer<float> b ((int) rd->numChannels, len); rd->read (&b, 0, len, 0, true, true);
            // a 44.1 kHz mono
            const double ratio = rd->sampleRate / 44100.0; const int outLen = (int) (len / ratio);
            Zone z; z.set = USER; z.root = root; z.vel = arco ? 10 + vel : vel; z.rr = rr; z.name = nm;
            float pk = 1e-6f; std::vector<float> tmp ((size_t) outLen);
            for (int i = 0; i < outLen; ++i)
            {
                const double sp = i * ratio; const int i0 = (int) sp; const float fr = (float) (sp - i0);
                float v = 0; for (int c = 0; c < b.getNumChannels(); ++c) { const float a0 = b.getSample (c, i0), a1 = b.getSample (c, juce::jmin (len - 1, i0 + 1)); v += a0 + fr * (a1 - a0); }
                tmp[(size_t) i] = v / (float) b.getNumChannels(); pk = juce::jmax (pk, std::abs (tmp[(size_t) i]));
            }
            z.data.resize ((size_t) outLen + 4, 0);
            for (int i = 0; i < outLen; ++i) z.data[(size_t) i] = (juce::int16) std::lround (tmp[(size_t) i] / pk * 0.89f * 32767.0f);
            z.gain = 1.0f;
            nz->push_back (std::move (z));
        }
    }
    const int cnt = (int) nz->size();
    { juce::SpinLock::ScopedLockType sl (userLock); userZones = cnt > 0 ? nz : nullptr; }
    userCount = cnt;
}

void WoodBassProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto st = apvts.copyState();
    st.setProperty ("presetName", currentName, nullptr);
    st.setProperty ("uiScale", uiScale.load(), nullptr);
    juce::String uf; for (auto& [k, v] : userFolders) uf << k << "=" << v << "\n";
    st.setProperty ("userFolders", uf, nullptr);
    if (auto xml = st.createXml()) copyXmlToBinary (*xml, dest);
}
void WoodBassProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto st = juce::ValueTree::fromXml (*xml);
            currentName = st.getProperty ("presetName", "Default").toString();
            uiScale = (float) st.getProperty ("uiScale", 1.0f);
            userFolders.clear();
            for (auto& ln : juce::StringArray::fromLines (st.getProperty ("userFolders", "").toString()))
                if (ln.contains ("=")) userFolders[ln.upToFirstOccurrenceOf ("=", false, false).getIntValue()] = ln.fromFirstOccurrenceOf ("=", false, false);
            apvts.replaceState (st);
            userSlotLoaded = -2;
        }
}

// ------------------------------------------------------------------ audio
void WoodBassProcessor::prepareToPlay (double sr, int)
{
    fs = sr;
    for (auto& v : voices) v = Voice();
    for (int c = 0; c < 2; ++c)
        for (auto* f : { &body[c], &wood[c], &bright[c], &lp[c], &mwahF[c], &pick1[c], &pick2[c], &eqLo[c], &eqMid[c], &eqHi[c], &dustLp[c], &dustHp[c], &roomLp[c] }) f->reset();
    proxLp[0] = proxLp[1] = 0;
    for (int i = 0; i < 4; ++i) { rvLine[i].assign ((size_t) (0.2 * fs) + 8, 0.0f); rvW[i] = 0; rvDamp[i] = 0; }
    rvPre.assign ((size_t) (0.1 * fs) + 8, 0.0f); rvPreW = 0;
    compEnv = 0; wowPh = 0; crackle = 0; vuEnv = 0; lastNote = -1;
    keyboard.reset();
}

void WoodBassProcessor::noteOn (int note, float velocity)
{
    if (! ready.load()) return;
    if (note >= 96 && note <= 104) { setParam ("art", (float) (note - 96)); return; }   // keyswitches C7..G#7
    const auto& d = instruments()[(size_t) juce::jlimit (0, 49, idx ("inst"))];
    int art = juce::jlimit (0, numArts - 1, idx ("art"));
    activeArt = art;
    const float human = val ("human") * 0.01f;
    const bool hasUser = userCount.load() > 0;
    int set = d.pizz;
    if (art == aBowed) set = d.arco; else if (art == aStacc) set = SPIC; else if (art == aTrem) set = TREM;
    if (d.pizz == ARC1 || d.pizz == ARC2 || d.pizz == TREM || d.pizz == SPIC || d.pizz == NOIS) set = d.pizz;   // instrumentos que ya son una articulacion
    if (hasUser && art != aBowed) set = USER;
    const float v = juce::jlimit (0.0f, 1.0f, velocity + (rnd.nextFloat() - 0.5f) * 0.15f * human);
    const int layer = set == UPR1 || set == ARC1 || set == USER ? (v < 0.4f ? 0 : (v < 0.75f ? 1 : 2)) : (v < 0.55f ? 0 : 2);
    int nn = note;
    if (set == NOIS) nn = 0;
    const Zone* z = set == NOIS ? nullptr : pick (set, nn, layer, rrCount[set][note & 127]);
    if (set == NOIS)
    {   // Body Hits: cada tecla un ruido real distinto
        std::vector<const Zone*> nzs; for (auto& zz : zones) if (zz.set == NOIS) nzs.push_back (&zz);
        if (! nzs.empty()) z = nzs[(size_t) (note % (int) nzs.size())];
    }
    if (z == nullptr && set == USER) { set = d.pizz; z = pick (set, note, layer, rrCount[set][note & 127]); }
    if (z == nullptr) return;

    const bool mono = on ("mono");
    float glideFrom = 0;
    if (mono)
    {
        for (auto& vv : voices) if (vv.on && ! vv.fading) { if (! vv.released && lastNote >= 0) glideFrom = (float) (lastNote - note); vv.fading = true; }
        if (val ("glide") < 1.0f) glideFrom = 0;
    }
    Voice* slot = nullptr;
    for (auto& vv : voices) if (! vv.on) { slot = &vv; break; }
    if (slot == nullptr) { slot = &voices[0]; for (auto& vv : voices) if (vv.age > slot->age) slot = &vv; }
    Voice& vc = *slot; vc = Voice();
    vc.on = true; vc.note = note; vc.vel = v; vc.z = z; vc.age = 0; vc.glideFrom = glideFrom;
    vc.keep = set == USER ? userZones : nullptr;
    vc.humanCents = (rnd.nextFloat() * 2 - 1) * 12.0f * human;
    vc.pos = rnd.nextFloat() * 0.003 * 44100.0 * human;
    const float velDb = -20.0f * (1.0f - v) * (1.0f - v);
    vc.gain = juce::Decibels::decibelsToGain (velDb) * z->gain * 0.89f;
    if (set == NOIS) vc.pos = 0;
    const bool sustainSet = z->loopB > 0;
    // decaimiento por instrumento / articulacion
    float decay = d.decay;
    if (art == aPizz) decay = decay > 0 ? decay * 0.7f : 1.4f;
    if (art == aMuted) decay = 0.22f;
    if (art == aStacc && set != SPIC) decay = 0.12f;
    if (art == aDeep && decay == 0) decay = 0;
    vc.decayC = decay > 0 && ! sustainSet ? std::exp (-1.0f / (decay * 0.4f * (float) fs)) : 1.0f;
    const float atkMs = (art == aBowed || sustainSet) ? (d.cls == VOICED && d.attackDb < -4 ? 400.0f : 60.0f) : 1.5f;
    vc.atkC = std::exp (-1.0f / (atkMs * 0.001f * (float) fs));
    const float relS = 0.03f + 1.6f * std::pow (val ("release") * 0.01f, 2.0f) + (sustainSet ? 0.15f : 0.0f);
    vc.rel = std::exp (-1.0f / (relS * 0.3f * (float) fs));
    // capa de ruido real: dedo / slap / mute
    const float finger = val ("finger") * 0.01f;
    juce::String want;
    if (art == aSlap || d.noiseDb >= 7.5f) want = "slap";
    else if (art == aMuted || d.decay > 0 && d.decay < 0.4f) want = "mute";
    else if (art == aFinger || art == aUpright || art == aPizz || art == aDeep) want = "click";
    if (want.isNotEmpty() && set != NOIS && set != ARC1 && set != ARC2 && set != TREM)
    {
        std::vector<const Zone*> nzs; for (auto& zz : zones) if (zz.set == NOIS && zz.name.contains (want)) nzs.push_back (&zz);
        if (! nzs.empty())
        {
            vc.nz = nzs[(size_t) (rnd.nextInt ((int) nzs.size()))];
            float nd = want == "slap" ? -8.0f : (want == "mute" ? -10.0f : -30.0f + 26.0f * finger);
            nd += d.noiseDb + (art == aFinger ? 4.0f : 0.0f);
            vc.ngain = (finger > 0.001f || want != "click") ? juce::Decibels::decibelsToGain (nd) * (0.4f + 0.6f * v) : 0.0f;
        }
    }
    // sub octava (DEEP o por instrumento)
    const float subDb = art == aDeep ? juce::jmax (d.subDb, -14.0f) : d.subDb;
    if (subDb > -59.0f) { vc.subG = juce::Decibels::decibelsToGain (subDb) * 0.5f * v; vc.subInc = juce::MathConstants<float>::twoPi * 440.0f * std::pow (2.0f, (note - 12 - 69) / 12.0f) / (float) fs; }
    vc.mwahEnv = d.mwah;
    lastNote = note;
}

void WoodBassProcessor::noteOff (int note)
{
    for (auto& v : voices) if (v.on && v.note == note && ! v.released) v.released = true;
}

void WoodBassProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd;
    const int n = buffer.getNumSamples();
    buffer.clear();
    keyboard.processNextMidiBuffer (midi, 0, n, true);
    if (buffer.getNumChannels() == 0) return;
    if (idx ("inst") != userSlotLoaded && ready.load()) loadUserZones (idx ("inst"));
    { const float b = uiBend.exchange (-2.0f); if (b > -1.5f) { bend = b; pitchUi = b; } }
    { const float m = uiMod.exchange (-2.0f); if (m > -1.5f) { modWheel = m; modUi = m; } }

    const auto& d = instruments()[(size_t) juce::jlimit (0, 49, idx ("inst"))];
    const int style = idx ("style");
    const float bendR = val ("bendRange");
    const float glideC = val ("glide") > 1.0f ? std::exp (-1.0f / (val ("glide") * 0.001f * (float) fs * 0.35f)) : 0.0f;
    // tono del instrumento + caracter
    const float bodyDb = d.bodyDb + (val ("body") - 50.0f) / 50.0f * 8.0f;
    const float woodDb = d.woodDb + (val ("wood") - 50.0f) / 50.0f * 7.0f;
    const float strDb  = d.brightDb + (val ("string") - 50.0f) / 50.0f * 9.0f + modWheel * 4.0f;
    const float atkDb  = d.attackDb + (val ("attack") - 50.0f) / 50.0f * 9.0f;
    const float round  = val ("round") * 0.01f;
    const float lpHz   = juce::jlimit (300.0f, 19000.0f, d.lpHz * std::pow (2.0f, -round * 3.2f) * (style == 1 ? 0.6f : (style == 2 ? 0.45f : 1.0f)));
    const float bodyA = juce::Decibels::decibelsToGain (bodyDb) - 1.0f, woodA = juce::Decibels::decibelsToGain (woodDb) - 1.0f, strA = juce::Decibels::decibelsToGain (strDb) - 1.0f;
    const float atkA = juce::Decibels::decibelsToGain (atkDb) - 1.0f;
    const float atkDecay = std::exp (-1.0f / (0.022f * (float) fs));
    const float micPos = val ("micPos") * 0.01f;
    const float gClose = val ("micClose") <= -59.5f ? 0.0f : juce::Decibels::decibelsToGain (val ("micClose"));
    const float gRoom  = val ("micRoom")  <= -59.5f ? 0.0f : juce::Decibels::decibelsToGain (val ("micRoom")) * (0.6f + 0.8f * micPos);
    const float gPick  = val ("micPickup") <= -59.5f ? 0.0f : juce::Decibels::decibelsToGain (val ("micPickup") + d.pickup * 6.0f);
    for (int c = 0; c < 2; ++c)
    {
        body[c].set (fs, d.bodyHz, 1.1f); wood[c].set (fs, d.woodHz, 1.3f); bright[c].set (fs, 2800.0, 0.6f);
        lp[c].set (fs, lpHz * (1.0f - 0.5f * micPos), 0.6f);
        pick1[c].set (fs, 90.0, 0.7f); pick2[c].set (fs, 1150.0, 1.4f);
        eqLo[c].set (fs, 100.0, 0.7f); eqMid[c].set (fs, 700.0, 0.9f); eqHi[c].set (fs, 4200.0, 0.6f);
        dustLp[c].set (fs, style == 2 ? 4200.0 : 7800.0, 0.7f); dustHp[c].set (fs, style == 2 ? 75.0 : 35.0, 0.7f);
        roomLp[c].set (fs, 7000.0 - 3500.0 * micPos, 0.6f);
    }
    const float proxC = std::exp (-juce::MathConstants<float>::twoPi * 160.0f / (float) fs), proxG = (1.0f - micPos) * 0.9f;
    // sala
    static const float roomMs[6][4] = { { 29, 37, 43, 53 }, { 17, 23, 27, 31 }, { 33, 41, 47, 59 }, { 39, 47, 57, 67 }, { 53, 67, 79, 97 }, { 9, 11, 13, 17 } };
    static const float roomRt[6] = { 0.9f, 0.5f, 1.2f, 1.4f, 2.2f, 0.25f }, roomDampHz[6] = { 7000, 6000, 3500, 5000, 6000, 9000 };
    const int room = juce::jlimit (0, 5, idx ("room"));
    const bool fxOn = on ("fxOn");
    const bool revOn = fxOn && on ("revOn");
    const float rt = roomRt[room] * (revOn ? 0.5f + 1.5f * val ("revSize") * 0.01f : 1.0f);
    float rvL[4], rvG[4];
    for (int i = 0; i < 4; ++i) { rvL[i] = juce::jmin ((float) rvLine[i].size() - 4.0f, roomMs[room][i] * 0.001f * (float) fs * (revOn ? 0.7f + 0.8f * val ("revSize") * 0.01f : 1.0f)); rvG[i] = std::pow (10.0f, -3.0f * rvL[i] / (float) fs / rt); }
    const float rvDampC = std::exp (-juce::MathConstants<float>::twoPi * roomDampHz[room] / (float) fs);
    const int preS = juce::jlimit (1, (int) rvPre.size() - 2, (int) ((0.004f + 0.03f * micPos) * (float) fs));
    const float revSend = revOn ? val ("revMix") * 0.01f : 0.0f;
    // FX
    const bool eqOn = fxOn && on ("eqOn"), tapeOn = fxOn && on ("tapeOn"), compOn = fxOn && on ("compOn");
    const float eqL = juce::Decibels::decibelsToGain (val ("eqLow")) - 1.0f, eqM = juce::Decibels::decibelsToGain (val ("eqMid")) - 1.0f, eqH = juce::Decibels::decibelsToGain (val ("eqHigh")) - 1.0f;
    const float tDrive = 1.0f + val ("tapeDrive") * 0.08f, tMix = val ("tapeMix") * 0.01f;
    const float cThr = juce::Decibels::decibelsToGain (val ("compThr")), cRatio = val ("compRatio");
    const float cAtk = coefMs (8.0, fs), cRel = coefMs (140.0, fs);
    const float vol = juce::Decibels::decibelsToGain (val ("volume"));
    const float vuC = coefMs (300.0, fs);
    const float mwahC = std::exp (-1.0f / (0.12f * (float) fs));
    float mwahLevel = 0;

    auto it = midi.cbegin();
    float* L = buffer.getWritePointer (0); float* R = buffer.getWritePointer (buffer.getNumChannels() > 1 ? 1 : 0);
    for (int s = 0; s < n; ++s)
    {
        while (it != midi.cend() && (*it).samplePosition <= s)
        {
            const auto m = (*it).getMessage();
            if (m.isNoteOn()) noteOn (m.getNoteNumber(), m.getFloatVelocity());
            else if (m.isNoteOff()) noteOff (m.getNoteNumber());
            else if (m.isPitchWheel()) { bend = (m.getPitchWheelValue() - 8192) / 8192.0f; pitchUi = bend; }
            else if (m.isController() && m.getControllerNumber() == 1) { modWheel = m.getControllerValue() / 127.0f; modUi = modWheel; }
            else if (m.isAllNotesOff() || m.isAllSoundOff()) for (auto& v : voices) v.released = true;
            ++it;
        }
        // ---- voces
        float dry = 0;
        for (auto& v : voices)
        {
            if (! v.on) continue;
            const Zone& z = *v.z; const int len = (int) z.data.size() - 4;
            v.glideFrom *= glideC;
            const float vib = (v.z->loopB > 0) ? modWheel * 0.25f * std::sin ((float) v.age * juce::MathConstants<float>::twoPi * 5.2f / (float) fs) : 0.0f;
            const float semis = (float) (v.note - z.root) + bend * bendR + v.humanCents * 0.01f + v.glideFrom + vib;
            v.inc = std::pow (2.0, semis / 12.0) * 44100.0 / fs;
            const int i0 = (int) v.pos; const float fr = (float) (v.pos - i0);
            if (i0 >= len - 1) { v.on = false; continue; }
            // hermite 4 puntos
            const float xm = z.data[(size_t) juce::jmax (0, i0 - 1)] / 32767.0f, x0 = z.data[(size_t) i0] / 32767.0f, x1 = z.data[(size_t) (i0 + 1)] / 32767.0f, x2 = z.data[(size_t) (i0 + 2)] / 32767.0f;
            const float c1 = 0.5f * (x1 - xm), c2 = xm - 2.5f * x0 + 2.0f * x1 - 0.5f * x2, c3 = 0.5f * (x2 - xm) + 1.5f * (x0 - x1);
            float smp = ((c3 * fr + c2) * fr + c1) * fr + x0;
            v.pos += v.inc;
            if (z.loopB > 0 && v.pos >= (double) z.loopB) v.pos -= (double) (z.loopB - z.loopA);
            v.env = 1.0f + v.atkC * (v.env - 1.0f);
            v.decayEnv *= v.decayC;
            if (v.released) { v.decayEnv *= v.rel; if (v.decayEnv < 0.0005f) { v.on = false; continue; } }
            if (v.fading) { v.fade -= 1.0f / (0.008f * (float) fs); if (v.fade <= 0) { v.on = false; continue; } }
            const float tg = 1.0f + atkA * std::pow (atkDecay, (float) v.age);
            float out = smp * v.env * v.decayEnv * v.gain * tg * v.fade;
            if (v.nz != nullptr && v.ngain > 0)
            {
                const int ni = (int) v.npos; const int nlen = (int) v.nz->data.size() - 4;
                if (ni < nlen) { out += v.nz->data[(size_t) ni] / 32767.0f * v.ngain * v.nz->gain * 0.89f * v.fade; v.npos += 44100.0 / fs; }
            }
            if (v.subG > 0) { v.subPh += v.subInc * std::pow (2.0f, (bend * bendR + v.glideFrom) / 12.0f); if (v.subPh > juce::MathConstants<float>::twoPi) v.subPh -= juce::MathConstants<float>::twoPi;
                              out += std::sin (v.subPh) * v.subG * v.env * v.decayEnv * std::exp (-(float) v.age / (float) fs * 0.6f) * v.fade; }
            v.mwahEnv *= mwahC; mwahLevel = juce::jmax (mwahLevel, v.mwahEnv * v.decayEnv);
            dry += out;
            ++v.age;
        }
        // ---- voicing del instrumento (mono)
        float x = dry;
        { float l, b, h; body[0].process (x, l, b, h); x += bodyA * b * body[0].k; }
        { float l, b, h; wood[0].process (x, l, b, h); x += woodA * b * wood[0].k; }
        { float l, b, h; bright[0].process (x, l, b, h); x += strA * h; }
        if (d.mwah > 0) { mwahF[0].set (fs, 500.0 + 1600.0 * mwahLevel, 3.0f); float l, b, h; mwahF[0].process (x, l, b, h); x += b * mwahLevel * 1.5f; }
        x = lp[0].lp (x);
        if (round > 0.01f) x = std::tanh (x * (1.0f + round * 1.5f)) / (1.0f + round * 0.6f);
        // estilo
        if (style == 1) { x = std::tanh (x * 1.6f) / 1.25f; x = dustHp[0].hp (dustLp[0].lp (x)); }
        else if (style == 2)
        {
            x = dustHp[0].hp (dustLp[0].lp (x));
            const float q = 2048.0f; x = std::round (x * q) / q;
            if (std::abs (dry) > 0.003f && rnd.nextFloat() < 0.0006f) crackle = (rnd.nextFloat() * 2 - 1) * 0.03f;
            x += crackle; crackle *= 0.8f;
            x += (rnd.nextFloat() * 2 - 1) * 0.0015f * juce::jlimit (0.0f, 1.0f, std::abs (dry) * 30.0f);
        }
        // ---- microfonos
        proxLp[0] = x + proxC * (proxLp[0] - x);
        const float close = x + proxLp[0] * proxG;
        const float pk = pick2[0].bp (pick1[0].hp (x)) * pick2[0].k * 2.2f;
        const float pickup = std::tanh (pk * 1.8f) * 0.8f;
        // sala (FDN de 4 lineas) alimentada por el mic de sala y el envio de reverb
        rvPre[(size_t) rvPreW] = roomLp[0].lp (x) * (gRoom + revSend);
        int rp = rvPreW - preS; if (rp < 0) rp += (int) rvPre.size();
        const float rin = rvPre[(size_t) rp];
        rvPreW = (rvPreW + 1) % (int) rvPre.size();
        float o[4];
        for (int i = 0; i < 4; ++i)
        {
            const int sz = (int) rvLine[i].size(); int r = rvW[i] - (int) rvL[i]; if (r < 0) r += sz;
            const float vv = rvLine[i][(size_t) r];
            rvDamp[i] = vv + rvDampC * (rvDamp[i] - vv);
            o[i] = rvDamp[i] * rvG[i];
        }
        const float hs = 0.5f * (o[0] + o[1] + o[2] + o[3]);
        for (int i = 0; i < 4; ++i) { rvLine[i][(size_t) rvW[i]] = o[i] - hs + rin * (i & 1 ? -0.5f : 0.5f); rvW[i] = (rvW[i] + 1) % (int) rvLine[i].size(); }
        const float wl = (o[0] - o[2]) * 0.7f, wr = (o[1] - o[3]) * 0.7f;
        float yl = close * gClose + pickup * gPick + wl;
        float yr = close * gClose + pickup * gPick + wr;
        // ---- FX
        if (fxOn)
        {
            float y[2] = { yl, yr };
            for (int c = 0; c < 2; ++c)
            {
                if (eqOn)
                {
                    float l, b, h;
                    eqLo[c].process (y[c], l, b, h); y[c] += eqL * l;
                    eqMid[c].process (y[c], l, b, h); y[c] += eqM * b * eqMid[c].k;
                    eqHi[c].process (y[c], l, b, h); y[c] += eqH * h;
                }
                if (tapeOn) { const float t = std::tanh (y[c] * tDrive) / std::sqrt (tDrive); y[c] += (t - y[c]) * tMix; }
            }
            if (compOn)
            {
                const float lvl = juce::jmax (std::abs (y[0]), std::abs (y[1]));
                compEnv = lvl > compEnv ? lvl + cAtk * (compEnv - lvl) : lvl + cRel * (compEnv - lvl);
                float g = 1.0f;
                if (compEnv > cThr) g = std::pow (compEnv / cThr, 1.0f / cRatio - 1.0f);
                const float mk = std::pow (1.0f / juce::jmax (0.05f, cThr), (1.0f - 1.0f / cRatio) * 0.4f);
                y[0] *= g * mk; y[1] *= g * mk;
            }
            yl = y[0]; yr = y[1];
        }
        yl *= vol; yr *= vol;
        for (auto* yy : { &yl, &yr }) { const float a = std::abs (*yy); if (a > 0.9f) *yy = (*yy < 0 ? -1.0f : 1.0f) * (0.9f + 0.1f * std::tanh ((a - 0.9f) / 0.1f)); if (! std::isfinite (*yy)) *yy = 0; }
        L[s] = yl; R[s] = yr;
        const float lv = juce::jmax (std::abs (yl), std::abs (yr));
        vuEnv = lv + vuC * (vuEnv - lv);
    }
    vu = vuEnv;
}

juce::AudioProcessorEditor* WoodBassProcessor::createEditor() { return new WoodBassEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new WoodBassProcessor(); }

#include "Presets.h"
