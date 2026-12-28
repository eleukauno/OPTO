#pragma once
#include "HustleKit.h"
#include <array>
#include <map>

// =====================================================================================
//  SOUL THEORY — motor de composicion (teoria real): progresiones por genero con
//  sustituciones, voicings con conduccion de voces, melodias por motivos, bajo,
//  strum, arpegiador y modo cancion. Todo determinista a partir de una semilla.
// =====================================================================================
namespace st
{
    using hk::Note; using hk::Notes;

    // ------------------------------------------------------------------ capas (Note::part)
    enum Part { pMelody = 1, pSecond = 2, pCounter = 3, pBass = 4, pStrum = 5, pArp = 6, pVoice0 = 10 };
    inline bool isVoice (int part) { return part >= pVoice0 && part < pVoice0 + 10; }
    inline juce::String partName (int p)
    {
        switch (p) { case pMelody: return "Main Melody"; case pSecond: return "Secondary Melody"; case pCounter: return "Countermelody";
                     case pBass: return "Bass"; case pStrum: return "Strum"; case pArp: return "Arpeggio"; default: break; }
        if (isVoice (p)) return "Voice " + juce::String (p - pVoice0 + 1);
        return "Chords";
    }

    // ------------------------------------------------------------------ escalas
    inline const juce::StringArray& scaleNames()
    {
        static juce::StringArray s { "Major", "Natural Minor", "Dorian", "Mixolydian", "Harmonic Minor", "Melodic Minor", "Lydian", "Phrygian" };
        return s;
    }
    inline const std::array<int, 7>& scaleSteps (int s)
    {
        static const std::array<int, 7> t[8] = { { 0, 2, 4, 5, 7, 9, 11 }, { 0, 2, 3, 5, 7, 8, 10 }, { 0, 2, 3, 5, 7, 9, 10 }, { 0, 2, 4, 5, 7, 9, 10 },
                                                 { 0, 2, 3, 5, 7, 8, 11 }, { 0, 2, 3, 5, 7, 9, 11 }, { 0, 2, 4, 6, 7, 9, 11 }, { 0, 1, 3, 5, 7, 8, 10 } };
        return t[juce::jlimit (0, 7, s)];
    }
    inline bool minorScale (int s) { return s == 1 || s == 2 || s == 4 || s == 5 || s == 7; }
    inline int pcOf (int n) { return ((n % 12) + 12) % 12; }

    // ------------------------------------------------------------------ acordes
    enum Fam { fMaj = 0, fMin, fDom, fHdim, fDim, fSus, fAug, fMinMaj, fQuartal, fSix9 };

    struct Chord
    {
        int root = 0;                 // pc
        int fam = fMaj;
        std::vector<int> iv;          // intervalos desde la fundamental (con extensiones)
        int bass = -1;                // nota de bajo (pc) si es acorde con barra
        double start = 0, len = 4;    // en negras
        juce::String roman, suffix;
        int func = 0;                 // 0 tonica, 1 subdominante, 2 dominante
        bool locked = false;
        int deg = 1;                  // grado (1..7) relativo a la tonalidad
        juce::String name (bool flats) const
        {
            auto n = hk::noteName (root, flats) + suffix;
            if (bass >= 0 && bass != root) n << "/" << hk::noteName (bass, flats);
            return n;
        }
        std::vector<int> pcs() const { std::vector<int> v; for (int i : iv) { int p = pcOf (root + i); if (std::find (v.begin(), v.end(), p) == v.end()) v.push_back (p); } return v; }
        bool has (int interval) const { for (int i : iv) if (pcOf (i) == pcOf (interval)) return true; return false; }
        int third() const { return fam == fSus || fam == fQuartal ? 5 : (fam == fMin || fam == fHdim || fam == fDim || fam == fMinMaj ? 3 : 4); }
        int seventh() const
        {
            if (fam == fMaj || fam == fMinMaj) return 11;
            if (fam == fDim) return 9;
            if (fam == fSix9) return 9;
            if (fam == fAug) return has (11) ? 11 : 10;
            return 10;
        }
        int fifth() const { return fam == fHdim || fam == fDim ? 6 : (fam == fAug ? 8 : 7); }
    };

    // ------------------------------------------------------------------ perfiles de genero
    struct Genre
    {
        const char* name;
        float swing, ext, alt, tritone, secDom, modal, passing, sus, six9, quartal, slash;
        int voicing, bassStyle, strumPat, arpPat, chordRhythm;
        float blues, bebop, pent, runs, density, legato, colorTones;
        std::vector<const char*> maj, min;
    };

    // voicings: 0 Close 1 Open 2 Drop 2 3 Drop 3 4 Drop 2+4 5 Rootless 6 Cluster 7 Quartal 8 Upper Structure 9 Wide Cinematic 10 Gospel Stack 11 Parallel
    inline const juce::StringArray& voicingNames()
    {
        static juce::StringArray s { "Close", "Open", "Drop 2", "Drop 3", "Drop 2+4", "Rootless", "Cluster", "Quartal", "Upper Structure", "Wide Cinematic", "Gospel Stack", "Parallel" };
        return s;
    }

    inline const std::vector<Genre>& genres()
    {
        static const std::vector<Genre> g =
        {
            //  name               swing ext  alt  tri  sec  mod  pas  sus  6/9  qrt  slash voic bass strum arp rhy  blue bbop pent runs dens leg  color
            { "Neo Soul",          0.30f, 0.95f, 0.15f, 0.15f, 0.30f, 0.40f, 0.45f, 0.35f, 0.10f, 0.15f, 0.25f, 6, 1, 1, 4, 4, 0.30f, 0.10f, 0.60f, 0.55f, 0.55f, 0.90f, 0.80f,
              { "4:M 3:m 6:m 2:m", "2:m 3:m 4:M 5:s", "1:M 3:m 4:M 4:m", "4:M 5:s 3:m 6:m", "1:M b7:7 4:M 4:m", "2:m 5:7 3:m 6:m 2:m 5:s 1:M 1:M", "4:M 4:m 3:m 6:7 2:m 5:s 1:M 1:M" },
              { "1:m 4:m b7:7 b3:M", "1:m b6:M b7:7 1:m", "1:m 4:7 1:m 4:7", "1:m b7:M b6:M 5:7", "4:m b7:7 b3:M b6:M 2:h 5:7 1:m 1:m", "1:m 2:m b3:M 4:m" } },
            { "Contemporary Jazz", 0.45f, 0.90f, 0.45f, 0.40f, 0.45f, 0.35f, 0.40f, 0.20f, 0.10f, 0.25f, 0.10f, 5, 5, 6, 2, 7, 0.15f, 0.45f, 0.30f, 0.60f, 0.60f, 0.85f, 0.70f,
              { "2:m 5:7 1:M 6:7", "1:M 6:m 2:m 5:7", "3:m 6:7 2:m 5:7", "4:M b7:7 1:M 1:M", "1:M b3:o 2:m 5:7", "1:M 4:7 3:m b3:7 2:m b2:7 1:M 1:M" },
              { "2:h 5:7 1:m 1:m", "1:m 6:h 2:h 5:7", "1:m 4:m 2:h 5:7", "1:m b6:7 2:h 5:7", "4:m b7:7 b3:M b6:M 2:h 5:7 1:m 5:7" } },
            { "Traditional Jazz",  0.62f, 0.55f, 0.30f, 0.30f, 0.60f, 0.20f, 0.45f, 0.05f, 0.25f, 0.00f, 0.05f, 2, 5, 6, 0, 6, 0.30f, 0.60f, 0.20f, 0.45f, 0.55f, 0.75f, 0.45f,
              { "1:M 6:7 2:m 5:7", "3:m 6:7 2:m 5:7", "1:M #1:o 2:m 5:7", "1:M 1:7 4:M #4:o 1:M 6:7 2:m 5:7", "2:m 5:7 1:6 1:6" },
              { "1:m 1:m 2:h 5:7", "1:m 4:m 2:h 5:7", "1:m 6:h 2:h 5:7", "1:mM 1:m 2:h 5:7" } },
            { "Gospel",            0.35f, 0.80f, 0.25f, 0.15f, 0.55f, 0.35f, 0.65f, 0.40f, 0.35f, 0.05f, 0.45f, 10, 1, 7, 3, 5, 0.55f, 0.25f, 0.50f, 0.75f, 0.60f, 0.85f, 0.60f,
              { "1:M 3:7 6:m 1:7 4:M #4:o 1:M 5:s", "4:M 5:s 3:m 6:m 2:m 5:s 1:M 1:M", "1:6 4:M 1:6 5:s", "4:M 3:m 2:m 1:M", "1:M 1:7 4:M 4:m" },
              { "1:m 4:m b7:7 b3:M", "1:m b7:M b6:M 5:7", "4:m 5:7 1:m 1:7", "b6:M b7:s 1:m 1:m" } },
            { "R&B",               0.15f, 0.70f, 0.08f, 0.05f, 0.20f, 0.30f, 0.25f, 0.45f, 0.10f, 0.05f, 0.20f, 1, 4, 3, 4, 1, 0.20f, 0.05f, 0.65f, 0.40f, 0.45f, 0.95f, 0.70f,
              { "1:M 6:m 4:M 5:s", "4:M 5:s 3:m 6:m", "1:M 3:m 4:M 5:7", "6:m 4:M 1:M 5:s" },
              { "1:m b6:M b3:M b7:M", "1:m 4:m b6:M 5:7", "b6:M b7:M 1:m 1:m", "1:m b7:M b6:M b7:s" } },
            { "Alternative R&B",   0.10f, 0.85f, 0.10f, 0.05f, 0.10f, 0.60f, 0.25f, 0.40f, 0.05f, 0.30f, 0.25f, 9, 4, 1, 4, 1, 0.10f, 0.05f, 0.45f, 0.30f, 0.40f, 0.95f, 0.85f,
              { "1:M 4:m 1:M 4:m", "4:M 4:m 3:m b3:M", "1:M b7:M 4:M 4:m", "1:M 5:m 4:M 4:m" },
              { "1:m b6:M 4:m b2:M", "1:m b7:M b6:M b2:M", "1:m 5:m b6:M 4:m", "1:m b3:M b6:M 5:s" } },
            { "Soul",              0.30f, 0.45f, 0.10f, 0.05f, 0.30f, 0.30f, 0.25f, 0.15f, 0.20f, 0.00f, 0.15f, 1, 1, 0, 1, 2, 0.45f, 0.10f, 0.60f, 0.35f, 0.50f, 0.80f, 0.40f,
              { "1:M 4:M 1:M 5:7", "1:M 6:m 2:m 5:7", "1:M 3:7 4:M 4:m", "4:M 1:M 2:m 5:7" },
              { "1:m 4:7 1:m 4:7", "1:m b7:7 b6:M 5:7", "1:m 4:m 1:m 5:7" } },
            { "Motown",            0.18f, 0.25f, 0.05f, 0.00f, 0.35f, 0.15f, 0.15f, 0.05f, 0.25f, 0.00f, 0.10f, 0, 2, 0, 1, 2, 0.20f, 0.05f, 0.55f, 0.20f, 0.55f, 0.70f, 0.25f,
              { "1:M 6:m 4:M 5:7", "1:M 3:7 6:m 4:M", "4:M 5:7 1:M 6:m", "1:M 2:m 3:m 4:M" },
              { "1:m b6:M b7:7 1:m", "1:m 4:m 5:7 1:m" } },
            { "Lofi Soul",         0.40f, 0.85f, 0.10f, 0.15f, 0.25f, 0.40f, 0.30f, 0.30f, 0.15f, 0.15f, 0.15f, 6, 3, 1, 4, 0, 0.30f, 0.15f, 0.55f, 0.35f, 0.40f, 0.85f, 0.80f,
              { "4:M 3:m 2:m 1:M", "2:m 5:7 1:M 6:7", "4:M 4:m 3:m 6:7", "1:M 6:m 2:m 5:s" },
              { "1:m 4:m b7:7 b3:M", "2:h 5:7 1:m b6:M", "1:m b6:M 4:m 5:7" } },
            { "Jazz Hop",          0.50f, 0.85f, 0.20f, 0.25f, 0.35f, 0.30f, 0.30f, 0.20f, 0.10f, 0.20f, 0.10f, 5, 8, 1, 2, 7, 0.30f, 0.30f, 0.45f, 0.40f, 0.45f, 0.80f, 0.70f,
              { "2:m 5:7 1:M 4:M", "4:M 3:m 6:7 2:m", "1:M 6:7 2:m 5:7" },
              { "1:m 4:7 b7:M b3:M", "4:m 5:m 1:m b6:M", "1:m b6:7 2:h 5:7" } },
            { "Boom Bap",          0.55f, 0.50f, 0.10f, 0.05f, 0.10f, 0.40f, 0.10f, 0.15f, 0.00f, 0.05f, 0.05f, 1, 8, 2, 7, 3, 0.45f, 0.05f, 0.65f, 0.15f, 0.40f, 0.65f, 0.50f,
              { "1:M 4:M 1:M 4:M", "6:m 4:M 6:m 4:M", "1:M b7:7 4:M 1:M" },
              { "1:m b6:M 1:m b6:M", "1:m 4:m 1:m 5:7", "1:m b2:M 1:m b2:M", "1:m b7:7 b6:M 5:m" } },
            { "Contemporary Gospel",0.25f, 1.00f, 0.35f, 0.25f, 0.60f, 0.45f, 0.75f, 0.50f, 0.30f, 0.10f, 0.55f, 10, 1, 7, 3, 5, 0.50f, 0.30f, 0.50f, 0.85f, 0.65f, 0.85f, 0.75f,
              { "4:M 5:s 3:m 6:m 2:m 5:s 1:M 1:M", "1:M 7:h 3:7 6:m 5:m 1:7 4:M 4:m", "4:M #4:o 1:M 6:7 2:m 5:s 1:M 1:7" },
              { "1:m 4:m b7:7 b3:M b6:M 2:h 5:7 1:m", "4:m 5:7 1:m 1:7 4:m b7:7 b3:M 5:7" } },
            { "Smooth Jazz",       0.12f, 0.85f, 0.10f, 0.10f, 0.20f, 0.25f, 0.25f, 0.45f, 0.20f, 0.10f, 0.35f, 1, 3, 3, 1, 1, 0.15f, 0.10f, 0.55f, 0.45f, 0.45f, 0.95f, 0.75f,
              { "1:M 4:M 3:m 6:m", "4:M 5:s 1:M 1:M", "2:m 3:m 4:M 5:s", "1:M 2:m 1:M 4:M" },
              { "1:m b7:M b6:M b7:s", "1:m 4:m b7:7 b3:M" } },
            { "Cinematic Soul",    0.05f, 0.75f, 0.05f, 0.05f, 0.10f, 0.65f, 0.20f, 0.35f, 0.10f, 0.25f, 0.30f, 9, 3, 1, 5, 0, 0.10f, 0.00f, 0.40f, 0.30f, 0.35f, 1.00f, 0.75f,
              { "1:M b6:M b7:M 1:M", "1:M 3:m b6:M 4:m", "6:m 4:M 1:M 5:M", "1:M 5:m 4:M 4:m" },
              { "1:m b6:M b3:M b7:M", "1:m b6:M 4:m 1:m", "1:m b7:M b6:M 5:7" } },
            { "Experimental Jazz", 0.35f, 1.00f, 0.60f, 0.55f, 0.35f, 0.60f, 0.50f, 0.30f, 0.05f, 0.55f, 0.20f, 7, 7, 6, 6, 7, 0.15f, 0.55f, 0.35f, 0.65f, 0.60f, 0.80f, 0.90f,
              { "1:M b6:7 b2:M 5:s", "1:M #4:h 4:m b7:7", "1:q b3:q b6:q 5:s", "1:M b3:M b6:M b2:M" },
              { "1:m b2:M b6:7 5:7", "1:mM b6:M #4:h 5:7", "1:q b6:q 4:q b2:M" } },
        };
        return g;
    }

    // ------------------------------------------------------------------ emociones
    inline const juce::StringArray& emotionNames()
    {
        static juce::StringArray s { "Warm", "Melancholic", "Romantic", "Uplifting", "Mysterious", "Dark", "Euphoric" };
        return s;
    }

    // ------------------------------------------------------------------ ajustes de generacion
    struct Settings
    {
        int key = 5, scale = 1, genre = 0, emotion = 0;
        int bars = 4;                  // 2,4,8,16,32 (si song = true se ignora)
        bool song = false;
        int rate = 0;                  // 0: 1 acorde por compas, 1: 2 por compas, 2: mixto
        double barBeats = 4.0; bool compound = false;
        float complexity = 0.65f, harmonic = 0.6f, randomness = 0.35f;
        float swing = 0.5f, humanize = 0.5f, velocity = 0.8f;
        // armonia
        int voicing = -1;              // -1 = el del genero
        int extensions = 3;            // 0 triadas+7, 1 hasta 9, 2 hasta 11, 3 hasta 13 (auto por complejidad si 4)
        int tensions = 0;              // 0 auto, 1 naturales, 2 alteradas
        int voiceLead = 0;             // 0 smooth, 1 libre, 2 nota superior fija
        int numVoices = 5;
        int chordRhythm = -1;          // -1 = el del genero
        float register_ = 0.5f;        // 0 grave .. 1 agudo (centro de los acordes)
        bool scaleLock = false;        // todo en la escala elegida (acordes diatonicos, bajo/melodias sin notas fuera)
        int rangeLo = 36, rangeHi = 84; // extension: ninguna nota de los acordes sale de este rango
        // melodia
        float melComplexity = 0.6f, melDensity = 0.55f, melMovement = 0.45f, melRhythm = 0.5f, melIntensity = 0.65f;
        int melRegister = 2;           // 0 low, 1 mid, 2 high
        int phraseBars = 4;
        bool approach = true, enclosure = true, blue = true, bebop = true, runs = true, callResponse = true;
        // strum
        int strumMode = 0, strumPattern = -1, strumRate = 0; float strumSpeed = 0.35f, strumMute = 0.2f, strumGhost = 0.3f;
        // arpegio
        int arpPattern = -1, arpRate = 2, arpOctaves = 2; float arpGate = 0.7f, arpComplexity = 0.4f, arpVel = 0.75f;
        // bajo
        int bassStyle = 0, bassOctave = 0; float bassApproach = 0.5f, bassSync = 0.4f, bassDensity = 0.5f;
        juce::uint32 seed = 1, melSeed = 1, detailSeed = 1;
    };

    struct Section { juce::String name; double start = 0, len = 0; };

    struct Composition
    {
        std::vector<Chord> chords;
        std::vector<Section> sections;
        Notes notes;              // todas las capas (part)
        double length = 16;       // en negras
        std::vector<std::vector<int>> voicings;   // voicing base de cada acorde (graves -> agudos)
    };

    // =================================================================== utilidades
    struct Rng
    {
        juce::Random r;
        explicit Rng (juce::uint32 s) : r ((juce::int64) s * 2654435761ULL + 12345) {}
        float f() { return r.nextFloat(); }
        bool p (float prob) { return r.nextFloat() < prob; }
        int i (int n) { return n <= 0 ? 0 : r.nextInt (n); }
        float range (float a, float b) { return a + (b - a) * r.nextFloat(); }
        template <typename T> const T& pick (const std::vector<T>& v) { return v[(size_t) i ((int) v.size())]; }
    };

    inline int degreeSemis (int deg) { static const int s[7] = { 0, 2, 4, 5, 7, 9, 11 }; return s[(deg - 1 + 7) % 7]; }

    // -------------------------------------------------------------- calidad -> intervalos
    struct QualCtx { int extLevel = 2; float altP = 0.1f, susP = 0.2f, six9P = 0.1f, quartalP = 0.0f; int tensions = 0; int emotion = 0; bool resolvesToMinor = false; bool isTonic = false; };

    inline void buildQuality (Chord& c, char q, Rng& rng, const QualCtx& x)
    {
        const int L = x.extLevel;
        auto set = [&] (int fam, std::vector<int> iv, juce::String suf) { c.fam = fam; c.iv = std::move (iv); c.suffix = suf; };
        switch (q)
        {
            case 'M':
                if (x.isTonic && rng.p (x.six9P)) { set (fSix9, { 0, 4, 7, 9, 14 }, "6/9"); break; }
                if (L <= 0) set (fMaj, { 0, 4, 7, 11 }, "maj7");
                else if (L == 1) set (fMaj, { 0, 4, 7, 11, 14 }, "maj9");
                else if (x.emotion == 4 || rng.p (0.3f)) set (fMaj, { 0, 4, 7, 11, 14, 18 }, "maj9(#11)");
                else set (fMaj, { 0, 4, 7, 11, 14, 21 }, "maj13");
                break;
            case '6': set (fSix9, L <= 0 ? std::vector<int> { 0, 4, 7, 9 } : std::vector<int> { 0, 4, 7, 9, 14 }, L <= 0 ? "6" : "6/9"); break;
            case 'm':
                if (L <= 0) set (fMin, { 0, 3, 7, 10 }, "m7");
                else if (L == 1) set (fMin, { 0, 3, 7, 10, 14 }, "m9");
                else if (rng.p (0.6f)) set (fMin, { 0, 3, 7, 10, 14, 17 }, "m11");
                else set (fMin, { 0, 3, 7, 10, 14, 21 }, "m13");
                break;
            case 'h': set (fHdim, L <= 0 ? std::vector<int> { 0, 3, 6, 10 } : std::vector<int> { 0, 3, 6, 10, 14 }, L <= 0 ? juce::String (juce::CharPointer_UTF8 ("m7\xe2\x99\xad" "5")) : juce::String (juce::CharPointer_UTF8 ("m9\xe2\x99\xad" "5"))); break;
            case 'o': set (fDim, { 0, 3, 6, 9 }, juce::String (juce::CharPointer_UTF8 ("\xc2\xb0" "7"))); break;
            case '+': set (fAug, { 0, 4, 8, 11 }, "maj7#5"); break;
            case 'q': set (fQuartal, { 0, 5, 10, 15, 19 }, " quartal"); break;
            case 'n': set (fMinMaj, L <= 0 ? std::vector<int> { 0, 3, 7, 11 } : std::vector<int> { 0, 3, 7, 11, 14 }, L <= 0 ? "m(maj7)" : "m(maj9)"); break;
            case 's':
                if (L <= 0) set (fSus, { 0, 5, 7, 10 }, "7sus4");
                else if (L == 1) set (fSus, { 0, 5, 7, 10, 14 }, "9sus4");
                else set (fSus, { 0, 5, 7, 10, 14, 21 }, "13sus4");
                break;
            case '2': set (fSus, { 0, 2, 7 }, "sus2"); break;
            case '4': set (fSus, { 0, 5, 7 }, "sus4"); break;
            case '7':
            default:
            {
                const bool alt = x.tensions == 2 || (x.tensions == 0 && (x.resolvesToMinor ? rng.p (juce::jmin (1.0f, x.altP * 2.2f)) : rng.p (x.altP)));
                if (alt && L >= 1)
                {
                    const int a = rng.i (4);
                    if (a == 0) set (fDom, { 0, 4, 10, 13, 15, 20 }, "7alt");
                    else if (a == 1) set (fDom, { 0, 4, 7, 10, 13 }, juce::String (juce::CharPointer_UTF8 ("7\xe2\x99\xad" "9")));
                    else if (a == 2) set (fDom, { 0, 4, 10, 15, 20 }, juce::String (juce::CharPointer_UTF8 ("7#9\xe2\x99\xad" "13")));
                    else set (fDom, { 0, 4, 10, 13, 21 }, juce::String (juce::CharPointer_UTF8 ("13\xe2\x99\xad" "9")));
                }
                else if (rng.p (x.susP * 0.5f)) set (fSus, L <= 0 ? std::vector<int> { 0, 5, 7, 10 } : std::vector<int> { 0, 5, 7, 10, 14, 21 }, L <= 0 ? "7sus4" : "13sus4");
                else if (L <= 0) set (fDom, { 0, 4, 7, 10 }, "7");
                else if (L == 1) set (fDom, { 0, 4, 7, 10, 14 }, "9");
                else if (rng.p (0.25f) && x.tensions != 1) set (fDom, { 0, 4, 10, 14, 18, 21 }, "13(#11)");
                else set (fDom, { 0, 4, 7, 10, 14, 21 }, "13");
                break;
            }
        }
        if (q != 'q' && rng.p (x.quartalP * 0.35f) && (c.fam == fMin || c.fam == fSus)) { c.fam = fQuartal; c.iv = { 0, 5, 10, 15, 19 }; c.suffix = c.fam == fMin ? "m11 (quartal)" : "sus (quartal)"; }
    }

    inline juce::String romanFor (int semisFromTonic, int fam, bool secondary = false, int secTarget = 0)
    {
        static const char* up[12] = { "I", "bII", "II", "bIII", "III", "IV", "#IV", "V", "bVI", "VI", "bVII", "VII" };
        juce::String r (up[pcOf (semisFromTonic)]);
        const bool lower = fam == fMin || fam == fHdim || fam == fDim || fam == fMinMaj || (fam == fQuartal);
        if (lower) r = r.toLowerCase().replace ("b", "b");
        if (fam == fHdim) r += juce::String (juce::CharPointer_UTF8 ("\xc3\xb8"));
        if (fam == fDim) r += juce::String (juce::CharPointer_UTF8 ("\xc2\xb0"));
        if (fam == fAug) r << "+";
        if (fam == fSus) r << "sus";
        if (secondary) { r = "V7/" + juce::String (up[pcOf (secTarget)]); }
        return r;
    }

    inline int funcOf (int semis, int fam)
    {
        const int s = pcOf (semis);
        if (fam == fDom || fam == fDim || s == 7 || s == 11) return 2;
        if (s == 5 || s == 2 || s == 8 || s == 1 || s == 10) return 1;
        return 0;
    }

    // -------------------------------------------------------------- token "deg:q" -> acorde
    struct Tok { int semis = 0; char q = 'M'; int secOf = -1; };
    inline std::vector<Tok> parseTemplate (const char* t)
    {
        std::vector<Tok> out;
        for (auto& w : juce::StringArray::fromTokens (t, " ", ""))
        {
            if (w.isEmpty()) continue;
            Tok k; auto d = w.upToFirstOccurrenceOf (":", false, false); auto q = w.fromFirstOccurrenceOf (":", false, false);
            if (d.contains ("/")) { int target = degreeSemis (d.fromFirstOccurrenceOf ("/", false, false).getIntValue()); k.semis = pcOf (target + 7); k.secOf = target; k.q = '7'; out.push_back (k); continue; }
            int acc = 0; while (d.startsWith ("b")) { --acc; d = d.substring (1); } while (d.startsWith ("#")) { ++acc; d = d.substring (1); }
            k.semis = pcOf (degreeSemis (juce::jlimit (1, 7, d.getIntValue())) + acc);
            if (q == "mM") k.q = 'n'; else k.q = q.isNotEmpty() ? (char) q[0] : 'M';
            out.push_back (k);
        }
        return out;
    }

    // ================================================================== PROGRESION
    inline QualCtx qualCtx (const Settings& s, const Genre& g)
    {
        QualCtx x;
        x.extLevel = s.extensions >= 4 ? juce::jlimit (0, 3, (int) std::round (s.complexity * 3.0f * (0.4f + 0.6f * g.ext)))
                                       : juce::jmin (s.extensions, juce::jlimit (0, 3, (int) std::round (0.6f + s.complexity * 2.6f * (0.5f + 0.5f * g.ext))));
        x.extLevel = juce::jmin (x.extLevel, 2);
        if (s.extensions == 0) x.extLevel = 0;
        x.altP = g.alt * (0.3f + s.harmonic); x.susP = g.sus; x.six9P = g.six9; x.quartalP = g.quartal * s.harmonic; x.tensions = s.tensions; x.emotion = s.emotion;
        if (s.emotion == 4 || s.emotion == 5) x.altP *= 1.4f;
        return x;
    }

    inline void finishChord (Chord& c, int key, int semis, char q, Rng& rng, QualCtx x, int secTarget = -1)
    {
        c.root = pcOf (key + semis);
        x.isTonic = semis == 0;
        buildQuality (c, q, rng, x);
        c.roman = romanFor (semis, c.fam, secTarget >= 0, secTarget);
        c.func = funcOf (semis, c.fam);
        c.deg = semis;
    }

    // puntaje de compatibilidad melodia/acorde (para regenerar acordes con la melodia bloqueada)
    inline float clashScore (const std::vector<Chord>& ch, const Notes& mel)
    {
        float s = 0;
        for (auto& n : mel)
        {
            if (n.part != pMelody) continue;
            for (auto& c : ch)
                if (n.start >= c.start - 1e-6 && n.start < c.start + c.len)
                {
                    const int pc = pcOf (n.pitch - c.root);
                    const bool strong = std::fmod (n.start, 1.0) < 0.01 || n.len >= 0.9;
                    bool tone = false, avoid = false;
                    for (int i : c.iv) { const int d = pcOf (i); if (d == pc) tone = true; if (pcOf (d + 1) == pc && d != 10 && d != 11 && ! c.has (pcOf (d + 2))) avoid = true; }
                    if (tone) s += strong ? 1.0f : 0.4f;
                    else if (avoid) s -= strong ? 1.6f : 0.4f;
                    break;
                }
        }
        return s;
    }

    inline std::vector<Chord> generateProgression (const Settings& s, double startBeat, int bars, Rng& rng, int sectionKind = 0, const std::vector<Chord>* reuse = nullptr)
    {
        const auto& g = genres()[(size_t) juce::jlimit (0, (int) genres().size() - 1, s.genre)];
        const bool minor = minorScale (s.scale);
        const auto& bank = minor ? g.min : g.maj;
        const QualCtx qx = qualCtx (s, g);

        // ranuras
        struct Slot { double start, len; };
        std::vector<Slot> slots;
        for (int b = 0; b < bars; ++b)
        {
            const double bs = startBeat + b * s.barBeats;
            const bool two = s.rate == 1 || (s.rate == 2 && ((b % 4 == 3 && rng.p (0.6f)) || rng.p (0.15f)));
            if (two) { slots.push_back ({ bs, s.barBeats / 2 }); slots.push_back ({ bs + s.barBeats / 2, s.barBeats / 2 }); }
            else slots.push_back ({ bs, s.barBeats });
        }
        const int N = (int) slots.size();

        // tokens: forma A A' B A'' con plantillas del genero
        std::vector<Tok> toks;
        auto tplA = parseTemplate (bank[(size_t) rng.i ((int) bank.size())]);
        auto tplB = parseTemplate (bank[(size_t) rng.i ((int) bank.size())]);
        if (sectionKind == 2) std::swap (tplA, tplB);              // seccion B: arranca con otra idea
        while ((int) toks.size() < N)
        {
            const int phrase = (int) toks.size() / juce::jmax (1, (int) tplA.size());
            const int form = phrase % 4;
            auto t = (form == 2) ? tplB : tplA;
            if (form == 1 && t.size() > 1 && rng.p (0.7f))           // A': cambia la cadencia
            {
                auto alt = parseTemplate (bank[(size_t) rng.i ((int) bank.size())]);
                t.back() = alt.back();
            }
            if (rng.p (s.randomness * 0.5f))                       // aleatoriedad: algun acorde de otra plantilla
            {
                auto alt = parseTemplate (bank[(size_t) rng.i ((int) bank.size())]);
                t[(size_t) rng.i ((int) t.size())] = alt[(size_t) rng.i ((int) alt.size())];
            }
            for (auto& k : t) toks.push_back (k);
        }
        toks.resize ((size_t) N);
        // final de la seccion: cadencia
        if (sectionKind == 3) { toks.back() = { 0, minor ? 'm' : 'M' }; if (N > 1) toks[(size_t) N - 2] = { minor ? 5 : 5, minor ? 'm' : 'M' }; }   // outro plagal (IV/iv -> I)
        if (sectionKind == 4 && N >= 2) { toks[(size_t) N - 2] = { 2, minor ? 'h' : 'm' }; toks.back() = { 7, 's' }; }                         // transicion: ii - V
        // emociones: color modal
        for (auto& k : toks)
        {
            if (s.emotion == 1 && k.semis == 5 && k.q == 'M' && rng.p (0.5f)) k.q = 'm';                // melancolico: iv menor
            if (s.emotion == 3 && k.semis == 5 && k.q == 'm' && ! minor && rng.p (0.6f)) k.q = 'M';
            if (s.emotion == 5 && minor && k.semis == 2 && rng.p (0.5f)) { k.semis = 1; k.q = 'M'; }      // oscuro: napolitano
            if (s.emotion == 6 && k.q == 'm' && k.semis != 0 && rng.p (0.25f)) k.q = 's';
        }

        // acordes base
        std::vector<Chord> ch;
        for (int i = 0; i < N; ++i)
        {
            Chord c; c.start = slots[(size_t) i].start; c.len = slots[(size_t) i].len;
            const auto& k = toks[(size_t) i];
            QualCtx x = qx;
            const int nextSemis = toks[(size_t) ((i + 1) % N)].semis; const char nextQ = toks[(size_t) ((i + 1) % N)].q;
            x.resolvesToMinor = pcOf (k.semis - nextSemis) == 7 && (nextQ == 'm' || nextQ == 'h');
            finishChord (c, s.key, k.semis, k.q, rng, x, k.secOf);
            ch.push_back (c);
        }

        // sustituciones segun complejidad armonica
        const float hc = s.harmonic;
        std::vector<Chord> out;
        for (int i = 0; i < N; ++i)
        {
            Chord c = ch[(size_t) i];
            const Chord& nx = ch[(size_t) ((i + 1) % N)];
            const int toNext = pcOf (nx.root - c.root);
            const int semis = pcOf (c.root - s.key);
            QualCtx x = qx; x.resolvesToMinor = nx.fam == fMin || nx.fam == fHdim;
            // dominante secundaria (V7 de lo que sigue)
            if (i < N - 1 && c.func != 2 && semis != 0 && nx.root != s.key && rng.p (hc * g.secDom * 0.55f))
            { finishChord (c, s.key, pcOf (nx.root - s.key + 7), '7', rng, x, pcOf (nx.root - s.key)); c.start = ch[(size_t) i].start; c.len = ch[(size_t) i].len; }
            // sustituto tritonal
            if (c.fam == fDom && pcOf (nx.root - c.root) == 5 && rng.p (hc * g.tritone))
            {
                const auto st0 = c.start; const auto l0 = c.len;
                finishChord (c, s.key, pcOf (c.root - s.key + 6), '7', rng, x); c.start = st0; c.len = l0;
                c.roman = "subV/" + romanFor (pcOf (nx.root - s.key), nx.fam);
            }
            // intercambio modal
            if (! minor && semis == 5 && c.fam == fMaj && rng.p (hc * g.modal * 0.5f)) { const auto st0 = c.start; const auto l0 = c.len; finishChord (c, s.key, 5, 'm', rng, x); c.start = st0; c.len = l0; }
            if (! minor && semis == 9 && rng.p (hc * g.modal * 0.35f)) { const auto st0 = c.start; const auto l0 = c.len; finishChord (c, s.key, 8, 'M', rng, x); c.start = st0; c.len = l0; }
            // napolitano en menor antes de V
            if (minor && (semis == 5 || semis == 2) && nx.func == 2 && rng.p (hc * 0.2f)) { const auto st0 = c.start; const auto l0 = c.len; finishChord (c, s.key, 1, 'M', rng, x); c.start = st0; c.len = l0; }

            // division de la ranura: ii-V, disminuido de paso o cromatismo hacia el siguiente
            if (c.len >= 2.0 - 1e-6 && i < N - 1 && rng.p (hc * g.passing * 0.6f))
            {
                Chord a = c; a.len = c.len / 2; Chord b = a; b.start = a.start + a.len;
                const int r = rng.i (3);
                const int nxSemis = pcOf (nx.root - s.key);
                if (r == 0 && nx.fam != fDom) { finishChord (b, s.key, pcOf (nxSemis + 7), '7', rng, x, nxSemis); }
                else if (r == 1 && pcOf (nx.root - c.root) == 2) { finishChord (b, s.key, pcOf (semis + 1), 'o', rng, x); }
                else { char q = nx.fam == fMin ? 'm' : nx.fam == fDom ? '7' : nx.fam == fHdim ? 'h' : 'M'; finishChord (b, s.key, pcOf (nxSemis + 1), q, rng, x); b.roman = "chrom."; }
                b.start = a.start + a.len; b.len = a.len;
                out.push_back (a); out.push_back (b); continue;
            }
            juce::ignoreUnused (toNext);
            out.push_back (c);
        }
        // acordes con barra (gospel / neo soul): IV/V, I/3
        for (size_t i = 0; i < out.size(); ++i)
        {
            auto& c = out[i];
            if (c.fam == fSus && rng.p (g.slash * 0.6f)) { const int b = c.root; c.bass = b; c.root = pcOf (b + 10); c.fam = fMaj; c.iv = { 0, 4, 7, 11, 14 }; c.suffix = "maj9"; c.bass = b; }
            else if ((c.fam == fMaj || c.fam == fSix9) && pcOf (c.root - s.key) == 0 && i > 0 && rng.p (g.slash * 0.2f)) c.bass = pcOf (c.root + 4);
        }
        // reusar acordes bloqueados
        if (reuse != nullptr)
            for (auto& r : *reuse)
                if (r.locked)
                    for (auto& c : out) if (std::abs (c.start - r.start) < 1e-6) { c = r; }
        return out;
    }

    // ================================================================== VOICINGS
    inline std::vector<int> pcsByImportance (const Chord& c)
    {
        // guias primero (3a, 7a), luego tensiones, 5a, fundamental
        std::vector<int> order;
        auto add = [&] (int iv) { if (c.has (iv)) { int p = pcOf (iv); if (std::find (order.begin(), order.end(), p) == order.end()) order.push_back (p); } };
        add (c.third()); add (c.seventh());
        for (int iv : c.iv) if (iv > 12) add (iv);
        for (int iv : c.iv) if (iv != 0 && iv != 7) add (iv);
        add (c.fifth()); add (0);
        if (c.fam == fQuartal) { order.clear(); for (int iv : c.iv) add (iv); }
        return order;
    }

    inline std::vector<int> voiceChord (const Chord& c, int type, int nv, int centre, const std::vector<int>& prev, int leadMode, Rng& rng)
    {
        nv = juce::jlimit (3, 10, nv);
        const auto imp = pcsByImportance (c);
        const int root = c.root;
        std::vector<std::vector<int>> cands;
        auto pcsAbs = [&] (int pc, int nearPitch) { int p = nearPitch - pcOf (nearPitch) + pc; if (p < nearPitch - 6) p += 12; if (p > nearPitch + 6) p -= 12; return p; };

        // juego de clases segun el tipo
        std::vector<int> set (imp.begin(), imp.begin() + juce::jmin ((int) imp.size(), nv));
        auto stackClose = [&] (std::vector<int> pcs, int base) {
            std::vector<int> v; int cur = base - 1;
            for (int pc : pcs) { int p = cur + 1; while (pcOf (p - root) != pcOf (pc)) ++p; v.push_back (p); cur = p; }
            return v; };

        const bool rootless = type == 5 || type == 8;
        std::vector<int> pcsRel;   // intervalos relativos a la fundamental (pc)
        for (int p : imp) pcsRel.push_back (p);
        // elegir notas (nv) - con fundamental abajo si el voicing lo pide
        auto chooseRel = [&] (int count, bool includeRoot) {
            std::vector<int> v;
            for (int p : pcsRel) { if (! includeRoot && p == 0) continue; v.push_back (p); if ((int) v.size() >= count) break; }
            if (includeRoot && std::find (v.begin(), v.end(), 0) == v.end()) { if ((int) v.size() >= count) v.back() = 0; else v.push_back (0); }
            while ((int) v.size() < count) v.push_back (v[(size_t) ((int) v.size() % juce::jmax (1, (int) v.size()))]);   // dobla
            return v; };

        for (int inv = 0; inv < 4; ++inv)
            for (int oct = -1; oct <= 1; ++oct)
            {
                const int base = centre - 7 + oct * 12 + inv * 3;
                std::vector<int> v;
                switch (type)
                {
                    case 0: // close
                    case 11: { auto r = chooseRel (juce::jmin (nv, 5), false); std::rotate (r.begin(), r.begin() + inv % (int) r.size(), r.end()); std::sort (r.begin(), r.end()); v = stackClose (r, base); break; }
                    case 1: { auto r = chooseRel (nv, true); std::sort (r.begin(), r.end()); int p = base - 12; for (size_t i = 0; i < r.size(); ++i) { int q = p + (i == 0 ? 0 : 3); while (pcOf (q - root) != r[i]) ++q; v.push_back (q); p = q + (i % 2 == 0 ? 4 : 1); } break; }
                    case 2: case 3: case 4:
                    {
                        auto r = chooseRel (4, false); std::sort (r.begin(), r.end());
                        std::rotate (r.begin(), r.begin() + inv % 4, r.end());
                        v = stackClose (r, base);
                        std::sort (v.begin(), v.end());
                        if (v.size() >= 4)
                        {
                            if (type == 2 || type == 4) v[v.size() - 2] -= 12;
                            if (type == 3) v[v.size() - 3] -= 12;
                            if (type == 4) v[v.size() - 4] -= 12;
                        }
                        for (int k = 4; k < nv; ++k) v.push_back (v.back() + (pcsRel.size() > (size_t) k ? 3 : 12));
                        break;
                    }
                    case 5: // rootless A / B
                    {
                        std::vector<int> r;
                        if (inv % 2 == 0) r = { c.third(), c.has (14) ? 14 : c.fifth(), c.seventh(), c.has (21) ? 21 : (c.has (14) ? 14 : c.fifth()) };
                        else r = { c.seventh(), c.has (14) ? 14 : c.fifth(), c.third() + 12, c.has (21) ? 21 : c.fifth() + 12 };
                        for (auto& x : r) x = pcOf (x);
                        int p = base; for (auto x : r) { int q = p; while (pcOf (q - root) != x) ++q; v.push_back (q); p = q + 1; }
                        for (int k = 4; k < nv; ++k) v.push_back (v[(size_t) (k - 4) % v.size()] + 12);
                        break;
                    }
                    case 6: // cluster: segundas cerca
                    {
                        auto r = chooseRel (juce::jmin (nv, 6), false); std::sort (r.begin(), r.end());
                        int lo = base + inv * 2; for (int x : r) { int q = lo; while (pcOf (q - root) != x) ++q; v.push_back (q); }
                        std::sort (v.begin(), v.end());
                        // comprimir dentro de una octava
                        for (auto& x : v) while (x > v.front() + 11) x -= 12;
                        std::sort (v.begin(), v.end()); v.erase (std::unique (v.begin(), v.end()), v.end());
                        while ((int) v.size() < nv) v.push_back (v[(size_t) ((int) v.size() - 1)] + 5);
                        break;
                    }
                    case 7: // cuartal: cuartas apiladas desde la 3a o la 9a
                    {
                        int startIv = inv % 2 == 0 ? c.third() : (c.has (14) ? 2 : c.fifth());
                        int q = base; while (pcOf (q - root) != pcOf (startIv)) ++q;
                        for (int k = 0; k < nv; ++k) { v.push_back (q); q += (k % 3 == 2) ? 4 : 5; }
                        break;
                    }
                    case 8: // estructura superior: guias abajo + triada arriba
                    {
                        int g3 = pcsAbs (pcOf (root + c.third()), base); int g7 = pcsAbs (pcOf (root + c.seventh()), base + 5);
                        v = { std::min (g3, g7), std::max (g3, g7) };
                        int t0 = c.fam == fDom ? 14 : (c.fam == fMaj ? 7 : 3);           // II (dom), V (maj), bIII (min)
                        std::vector<int> tri = c.fam == fDom ? std::vector<int> { 14, 18, 21 } : c.fam == fMaj ? std::vector<int> { 7, 11, 14 } : std::vector<int> { 3, 7, 10 };
                        if (c.fam == fDom && c.has (13)) tri = { 8, 12, 15 };          // bVI (alt)
                        juce::ignoreUnused (t0);
                        int p = v.back() + 2; for (int x : tri) { int q = p; while (pcOf (q - root) != pcOf (x)) ++q; v.push_back (q); p = q + 1; }
                        for (int k = (int) v.size(); k < nv; ++k) v.push_back (v[(size_t) 2 + (size_t) (k % 3)] + 12);
                        break;
                    }
                    case 9: // amplio cinematografico
                    {
                        int r0 = pcsAbs (root, base - 12); v.push_back (r0); v.push_back (r0 + 7);
                        int q = r0 + 16; while (pcOf (q - root) != pcOf (c.third())) ++q; v.push_back (q);
                        auto r = chooseRel (nv, false);
                        int p = q + 3; for (int x : r) { if ((int) v.size() >= nv) break; if (x == pcOf (c.third())) continue; int z = p; while (pcOf (z - root) != x) ++z; v.push_back (z); p = z + 3; }
                        break;
                    }
                    case 10: // gospel: octava abajo + racimo denso con la nota superior doblada
                    {
                        int r0 = pcsAbs (root, base - 12); v.push_back (r0); if (nv >= 6) v.push_back (r0 + 12);
                        auto r = chooseRel (juce::jmin (6, nv), false); std::sort (r.begin(), r.end());
                        int p = base + 2 + inv; for (int x : r) { if ((int) v.size() >= nv) break; int z = p; while (pcOf (z - root) != x) ++z; v.push_back (z); p = z + 1; }
                        std::sort (v.begin(), v.end());
                        if ((int) v.size() < nv) v.push_back (v.back() - 12 > v[1] ? v.back() - 12 : v.back() + 12);
                        break;
                    }
                }
                if (v.empty()) continue;
                std::sort (v.begin(), v.end());
                v.erase (std::unique (v.begin(), v.end()), v.end());
                while ((int) v.size() > nv) v.erase (v.begin() + (rootless ? 0 : (int) v.size() / 2));
                if (! rootless && type != 7 && type != 6 && nv >= 4 && c.bass < 0 && std::find_if (v.begin(), v.end(), [&] (int n) { return pcOf (n) == root; }) == v.end()) { v.insert (v.begin(), pcsAbs (root, v.front() - 7)); while ((int) v.size() > nv) v.erase (v.begin() + 1); }
                if (c.bass >= 0) { v.insert (v.begin(), pcsAbs (c.bass, v.front() - 8)); while ((int) v.size() > nv) v.erase (v.begin() + 1); }
                cands.push_back (v);
            }

        // elegir: conduccion de voces + registro + reglas de intervalos graves
        float best = 1e9f; std::vector<int> pick;
        for (auto& v : cands)
        {
            float cost = 0;
            const float mean = (float) std::accumulate (v.begin(), v.end(), 0) / (float) v.size();
            cost += std::abs (mean - (float) centre) * (leadMode == 1 ? 1.2f : 0.45f);
            if (! prev.empty() && leadMode != 1)
            {
                // movimiento total (pareando por orden)
                for (size_t i = 0; i < v.size(); ++i) { const int j = (int) juce::jmin (i, prev.size() - 1); cost += std::abs (v[i] - prev[(size_t) j]) * 0.9f; }
                if (leadMode == 2) cost += std::abs (v.back() - prev.back()) * 3.0f;
                else cost += std::abs (v.back() - prev.back()) * 0.8f;   // la voz de arriba suave
            }
            for (size_t i = 1; i < v.size(); ++i)
            {
                const int iv = v[i] - v[i - 1];
                if (v[i - 1] < 52 && iv < 5) cost += 6.0f * (52 - v[i - 1]) / 12.0f + 2.0f;   // intervalos chicos en el grave
                if (iv == 1 && v[i - 1] < 60 && type != 6) cost += 3.0f;
            }
            if (v.front() < 36) cost += 8; if (v.back() > 92) cost += 8;
            cost += rng.f() * 0.6f;
            if (cost < best) { best = cost; pick = v; }
        }
        return pick;
    }

    // ================================================================== RITMOS
    struct Hit { double t, len; float vel; };
    inline const juce::StringArray& chordRhythmNames()
    {
        static juce::StringArray s { "Sustain", "Pads", "Stabs", "Anticipated", "Neo Soul Comp", "Gospel 8ths", "Charleston", "Jazz Comp" };
        return s;
    }
    inline std::vector<Hit> chordHits (int pattern, double barBeats)
    {
        std::vector<Hit> h;
        switch (pattern)
        {
            case 0: h = { { 0, barBeats, 0.85f } }; break;
            case 1: h = { { 0, barBeats + 0.25, 0.62f } }; break;
            case 2: h = { { 0, 0.5, 0.9f }, { 1.5, 0.35, 0.7f }, { 2.5, 0.5, 0.82f } }; break;
            case 3: h = { { -0.5, barBeats, 0.88f } }; break;
            case 4: h = { { 0, 1.4, 0.85f }, { 1.75, 0.45, 0.62f }, { 2.5, 1.1, 0.78f }, { 3.75, 0.25, 0.5f } }; break;
            case 5: h = { { 0, 0.45, 0.95f }, { 0.5, 0.2, 0.45f }, { 1.5, 0.4, 0.75f }, { 2, 0.45, 0.88f }, { 3, 0.45, 0.8f }, { 3.5, 0.4, 0.6f } }; break;
            case 6: h = { { 0, 0.75, 0.9f }, { 1.5, 1.2, 0.8f } }; break;
            case 7: default: h = { { 0.5, 0.45, 0.72f }, { 1.5, 0.3, 0.62f }, { 3.5, 0.45, 0.78f } }; break;
        }
        if (barBeats < 4.0) { std::vector<Hit> o; for (auto x : h) if (x.t < barBeats) { x.len = juce::jmin (x.len, barBeats - juce::jmax (0.0, x.t)); o.push_back (x); } return o; }
        return h;
    }

    // ================================================================== SWING / HUMANIZAR
    inline void applySwing (Notes& n, int part, float amount, double unit = 0.5)
    {
        if (amount <= 0.001f) return;
        for (auto& x : n)
            if (x.part == part || (part < 0))
            {
                const double pos = std::fmod (x.start, unit);
                if (std::abs (pos - unit * 0.5) < 0.02) { const double sh = unit * (1.0 / 6.0) * amount * 1.6; x.start += sh; x.len = juce::jmax (0.06, x.len - sh * 0.5); }
            }
    }
    inline void humanizeNotes (Notes& n, int part, float amount, juce::uint32 seed)
    {
        if (amount <= 0.001f) return;
        Rng r (seed);
        for (auto& x : n)
            if (x.part == part || (part == -2 && isVoice (x.part)))
            {
                x.start = juce::jmax (0.0, x.start + (r.f() - 0.5) * 0.045 * amount);
                x.vel = juce::jlimit (1, 127, x.vel + (int) std::round ((r.f() - 0.5f) * 24.0f * amount));
            }
    }

    // ================================================================== MELODIA
    struct MelCfg { int part = pMelody; int lo = 64, hi = 88; float density = 0.5f, complexity = 0.6f, movement = 0.45f, rhythmVar = 0.5f, intensity = 0.65f; juce::uint32 motifSeed = 1, detailSeed = 1; int phraseBars = 4; float variation = 0; const Notes* avoid = nullptr; };

    inline int chordIndexAt (const std::vector<Chord>& ch, double t)
    {
        for (int i = (int) ch.size() - 1; i >= 0; --i) if (t >= ch[(size_t) i].start - 1e-6) return i;
        return 0;
    }

    inline bool inScaleP (int pitch, int key, int scale) { for (int s : scaleSteps (scale)) if (pcOf (pitch - key) == s) return true; return false; }

    inline int nearestFrom (int pitch, const std::vector<int>& pcsAllowed, int lo, int hi)
    {
        int best = pitch, bd = 99;
        for (int d = 0; d <= 12; ++d)
            for (int sgn : { 1, -1 })
            {
                const int q = pitch + d * sgn;
                if (q < lo || q > hi) continue;
                if (std::find (pcsAllowed.begin(), pcsAllowed.end(), pcOf (q)) != pcsAllowed.end()) { if (d < bd) { bd = d; best = q; } }
            }
        return best;
    }

    // como nearestFrom pero prefiere la direccion del contorno
    inline int nearestDir (int pitch, const std::vector<int>& pcsAllowed, int lo, int hi, int dir)
    {
        if (dir == 0) return nearestFrom (pitch, pcsAllowed, lo, hi);
        for (int d = 0; d <= 5; ++d) { const int q = pitch + d * dir; if (q >= lo && q <= hi && std::find (pcsAllowed.begin(), pcsAllowed.end(), pcOf (q)) != pcsAllowed.end()) return q; }
        return nearestFrom (pitch, pcsAllowed, lo, hi);
    }

    inline int stepScale (int pitch, int steps, int key, int scale)
    {
        int p = pitch;
        if (! inScaleP (p, key, scale)) p += 1;
        const int dir = steps > 0 ? 1 : -1;
        for (int k = 0; k < std::abs (steps); ++k) { do p += dir; while (! inScaleP (p, key, scale)); }
        return p;
    }

    struct MotifNote { double t, len; int step; bool accent; };

    // ritmo de un motivo: onsets en la grilla con peso metrico (sirve para 4/4, 3/4, 6/8...)
    inline std::vector<MotifNote> makeMotif (Rng& r, double beats, double unit, float density, float rhythmVar, float movement, float syncop, bool compound, bool endRest)
    {
        std::vector<MotifNote> m;
        const int steps = (int) std::round (beats / unit);
        double lastEnd = 0;
        for (int k = 0; k < steps; ++k)
        {
            const double t = k * unit;
            const double inBeat = std::fmod (t, compound ? 1.5 : 1.0);
            float w;
            if (std::fmod (t, compound ? 1.5 : 2.0) < 1e-6) w = 0.9f;               // pulsos fuertes
            else if (inBeat < 1e-6) w = 0.7f;
            else if (std::abs (inBeat - (compound ? 0.5 : 0.5)) < 1e-6) w = 0.45f + syncop * 0.35f;
            else w = 0.18f + rhythmVar * 0.25f + syncop * 0.15f;
            w *= 0.35f + density * 1.15f;
            if (endRest && t > beats - (compound ? 1.5 : 1.0) - 1e-6) w *= 0.25f;   // respiracion al final
            if (t < lastEnd - 1e-6) continue;
            if (r.f() < w)
            {
                MotifNote n; n.t = t; n.accent = w > 0.6f;
                n.step = 0;
                const float lp = movement;
                const float rr = r.f();
                if (rr < 0.18f) n.step = 0;
                else if (rr < 0.18f + (1 - lp * 0.6f) * 0.68f) n.step = r.p (0.55f) ? -1 : 1;
                else n.step = (r.p (0.5f) ? 1 : -1) * (2 + r.i (lp > 0.7f ? 3 : 2));
                m.push_back (n);
                lastEnd = t;
            }
        }
        if (m.empty()) m.push_back ({ 0.0, unit, 0, true });
        for (size_t i = 0; i < m.size(); ++i)
        {
            const double nextT = i + 1 < m.size() ? m[i + 1].t : beats;
            const double room = nextT - m[i].t;
            m[i].len = room;
            if (r.p (0.25f + rhythmVar * 0.2f) && room > unit * 1.5) m[i].len = room * 0.6;   // pausas cortas
        }
        return m;
    }

    inline Notes generateMelody (const std::vector<Chord>& ch, const Settings& s, const MelCfg& c, double t0, double t1)
    {
        Notes out;
        if (ch.empty() || t1 <= t0) return out;
        const auto& g = genres()[(size_t) juce::jlimit (0, (int) genres().size() - 1, s.genre)];
        Rng rm (c.motifSeed), rd (c.detailSeed + 77);
        const double bar = s.barBeats;
        const double unit = s.compound ? 0.5 : (c.density > 0.6f || c.complexity > 0.55f ? 0.25 : 0.5);
        const int motifBars = c.phraseBars >= 8 ? 2 : 1;
        const float sync = 0.25f + g.swing * 0.2f + c.rhythmVar * 0.35f;
        auto motifA = makeMotif (rm, bar * motifBars, unit, c.density, c.rhythmVar, c.movement, sync, s.compound, false);
        auto motifB = makeMotif (rm, bar * motifBars, unit, c.density * 0.85f, c.rhythmVar, c.movement, sync, s.compound, false);
        auto response = makeMotif (rm, bar * motifBars, unit, c.density * 0.8f, c.rhythmVar, c.movement, sync, s.compound, true);
        // la respuesta va donde la llamada tiene huecos
        if (s.callResponse)
        {
            std::vector<MotifNote> r2;
            for (auto& n : response) { bool clash = false; for (auto& a : motifA) if (std::abs (a.t - n.t) < unit * 0.5 && a.t < bar * motifBars * 0.5) clash = true; if (! clash) r2.push_back (n); }
            if (r2.size() >= 2) response = r2;
            for (auto& n : response) n.step = -n.step;    // contorno invertido
        }
        auto cadence = makeMotif (rm, bar * motifBars, unit, c.density * 0.6f, c.rhythmVar * 0.5f, c.movement * 0.6f, sync * 0.6f, s.compound, true);
        if (! cadence.empty()) { cadence.back().len = juce::jmax (cadence.back().len, bar * 0.75); }

        const int key = s.key, scale = s.scale;
        int cur = (c.lo + c.hi) / 2; cur = nearestFrom (cur, ch[0].pcs(), c.lo, c.hi);
        const double phraseBeats = bar * juce::jmax (1, c.phraseBars);
        const int unitsPerPhrase = juce::jmax (1, c.phraseBars / motifBars);
        int phraseIdx = 0, repeats = 0;
        for (double ps = t0; ps < t1 - 1e-6; ps += phraseBeats, ++phraseIdx)
        {
            const int form = phraseIdx % 4;     // A A' B A''
            for (int u = 0; u < unitsPerPhrase; ++u)
            {
                const double us = ps + u * bar * motifBars;
                if (us >= t1 - 1e-6) break;
                const bool last = u == unitsPerPhrase - 1;
                std::vector<MotifNote> mo;
                int seqShift = 0;
                if (last) mo = cadence;
                else if (u % 2 == 1) mo = s.callResponse ? response : motifA;
                else if (form == 2) mo = motifB;
                else mo = motifA;
                if (u == 2 && ! last) seqShift = rd.p (0.6f) ? 2 : 1;        // secuencia (desarrollo)
                // variacion: repeticion con cambios
                const float var = c.variation + (form == 1 ? 0.25f : form == 3 ? 0.4f : 0.0f);
                if (var > 0 && ! mo.empty())
                {
                    for (auto& n : mo) if (rd.p (var * 0.35f)) n.step += rd.p (0.5f) ? 1 : -1;
                    if (rd.p (var * 0.3f) && mo.size() > 2) { auto& n = mo[(size_t) rd.i ((int) mo.size() - 1)]; n.t = juce::jmin (bar * motifBars - unit, n.t + unit); }   // desplazamiento ritmico
                }
                // anclar al acorde
                const int ci0 = chordIndexAt (ch, us);
                cur = nearestFrom (stepScale (cur, seqShift, key, scale), ch[(size_t) ci0].pcs(), c.lo, c.hi);
                for (size_t k = 0; k < mo.size(); ++k)
                {
                    const auto& m = mo[k];
                    const double t = us + m.t; if (t >= t1 - 1e-6) break;
                    const auto& chd = ch[(size_t) chordIndexAt (ch, t)];
                    int stp = m.step;
                    const int centre = (c.lo + c.hi) / 2;
                    if (stp != 0 && (cur - centre) * stp > 0 && std::abs (cur - centre) > 5 && rd.p (0.45f + std::abs (cur - centre) * 0.04f)) stp = -stp;   // gravedad hacia el centro
                    int p = k == 0 ? cur : stepScale (cur, stp, key, scale);
                    const int dir = stp > 0 ? 1 : (stp < 0 ? -1 : 0);
                    const bool strong = m.accent || std::fmod (t - chd.start, bar) < 1e-6 || m.len >= 0.9 || (last && k + 1 == mo.size());
                    if (strong)
                    {
                        // nota del acorde (o color del genero)
                        std::vector<int> allowed;
                        for (int iv : chd.iv) { const int iiv = pcOf (iv); const bool color = iv > 12 || iiv == 2 || iiv == 9 || iiv == 5; if (! color || rd.p (g.colorTones)) allowed.push_back (pcOf (chd.root + iv)); }
                        if (last && k + 1 == mo.size()) { allowed = { pcOf (chd.root + chd.third()), chd.root }; if (g.colorTones > 0.6f && chd.has (14)) allowed.push_back (pcOf (chd.root + 2)); }
                        p = nearestDir (p, allowed, c.lo, c.hi, dir);
                    }
                    else
                    {
                        if (! inScaleP (p, key, scale)) p = stepScale (p, 1, key, scale);
                        // evitar notas a medio tono sobre tonos del acorde en notas largas
                        if (m.len > 0.6) p = nearestFrom (p, chd.pcs(), c.lo, c.hi);
                    }
                    // mantener el rango (reflejo)
                    while (p > c.hi) p -= 12; while (p < c.lo) p += 12;
                    // no mas de 2 notas repetidas seguidas (salvo pedido del contorno)
                    if (k > 0 && p == cur) { if (++repeats >= (dir == 0 ? 2 : 1)) { const int d2 = dir != 0 ? dir : (rd.p (0.5f) ? 1 : -1); p = strong ? nearestDir (p + d2, chd.pcs(), c.lo, c.hi, d2) : stepScale (p, d2, key, scale); repeats = 0; } }
                    else repeats = 0;
                    double len = m.len * (0.78 + g.legato * 0.2);
                    if (t + len > t1) len = t1 - t;
                    int vel = (int) std::round (58 + c.intensity * 46 + (m.accent ? 9 : 0));
                    // arco de la frase
                    const double ph = (t - ps) / phraseBeats; vel += (int) std::round (std::sin (juce::MathConstants<double>::pi * juce::jlimit (0.0, 1.0, ph * 1.15)) * 10 * c.intensity);
                    if (c.avoid != nullptr)
                    {
                        bool busy = false;
                        for (auto& a : *c.avoid) if (a.part == pMelody && std::abs (a.start - t) < 0.3) { busy = true; break; }
                        if (busy) { cur = p; continue; }
                    }
                    out.push_back ({ p, t, juce::jmax (0.08, len), juce::jlimit (30, 127, vel), false, c.part });
                    cur = p;
                }
            }
        }

        // ---------- ornamentos: aproximaciones, encierros, notas blue, bebop, corridas
        std::sort (out.begin(), out.end(), [] (const Note& a, const Note& b) { return a.start < b.start; });
        Notes orn;
        const float cx = c.complexity;
        for (size_t i = 0; i < out.size(); ++i)
        {
            auto n = out[i];
            const double prevEnd = i > 0 ? out[i - 1].start + out[i - 1].len : n.start - 10;
            const double gap = n.start - (i > 0 ? out[i - 1].start : n.start - 10);
            const bool strongT = std::fmod (n.start, 1.0) < 0.01;
            const auto& chd = ch[(size_t) chordIndexAt (ch, n.start)];
            juce::ignoreUnused (prevEnd);
            if (strongT && gap >= 0.5 && i > 0)
            {
                if (s.enclosure && rd.p (cx * 0.22f) && gap >= 0.75)
                {
                    auto& pv = out[i - 1]; pv.len = juce::jmin (pv.len, n.start - pv.start - 0.5);
                    orn.push_back ({ stepScale (n.pitch, 1, s.key, s.scale), n.start - 0.5, 0.22, n.vel - 14, false, c.part });
                    orn.push_back ({ n.pitch - 1, n.start - 0.25, 0.22, n.vel - 10, false, c.part });
                }
                else if (s.approach && rd.p (cx * 0.3f))
                {
                    auto& pv = out[i - 1]; pv.len = juce::jmin (pv.len, n.start - pv.start - 0.25);
                    orn.push_back ({ n.pitch + (rd.p (0.7f) ? -1 : 1), n.start - 0.25, 0.22, n.vel - 12, false, c.part });
                }
            }
            if (s.blue && rd.p (g.blues * cx * 0.35f) && (pcOf (n.pitch - chd.root) == pcOf (chd.third()) && chd.third() == 4))
            {
                orn.push_back ({ n.pitch - 1, n.start, 0.11, n.vel - 16, false, c.part });   // b3 -> 3
                n.start += 0.11; n.len = juce::jmax (0.08, n.len - 0.11);
            }
            if (s.bebop && i + 1 < out.size() && rd.p (g.bebop * cx * 0.4f))
            {
                const auto& nx = out[i + 1];
                if (std::abs (nx.pitch - n.pitch) == 2 && nx.start - n.start >= 0.5) { orn.push_back ({ (n.pitch + nx.pitch) / 2, n.start + (nx.start - n.start) * 0.5, (nx.start - n.start) * 0.45, n.vel - 10, false, c.part }); n.len = juce::jmin (n.len, (nx.start - n.start) * 0.5); }
            }
            orn.push_back (n);
        }
        out = orn;
        // corridas (piano / gospel) hacia el tiempo fuerte siguiente
        if (s.runs && c.part == pMelody)
        {
            Notes add;
            std::sort (out.begin(), out.end(), [] (const Note& a, const Note& b) { return a.start < b.start; });
            for (size_t i = 0; i + 1 < out.size(); ++i)
            {
                const double gapS = out[i + 1].start - (out[i].start + out[i].len);
                if (gapS >= 0.75 && rd.p (g.runs * cx * 0.35f))
                {
                    const int target = out[i + 1].pitch;
                    const bool tri = rd.p (0.4f);
                    const double step = tri ? 1.0 / 6.0 : 0.25;
                    const int count = (int) juce::jmin (8.0, std::floor ((gapS - 0.05) / step));
                    const bool fromAbove = rd.p (0.6f);
                    int p = target;
                    std::vector<int> pent;
                    for (int iv : { 0, 2, 4, 7, 9 }) pent.push_back (pcOf (s.key + iv + (minorScale (s.scale) ? 3 : 0)));
                    for (int k = count; k >= 1; --k)
                    {
                        p = fromAbove ? p + 1 : p - 1;
                        if (g.pent > 0.45f) { while (std::find (pent.begin(), pent.end(), pcOf (p)) == pent.end()) p += fromAbove ? 1 : -1; }
                        else while (! inScaleP (p, s.key, s.scale)) p += fromAbove ? 1 : -1;
                        if (p > c.hi + 5 || p < c.lo - 5) break;
                        add.push_back ({ p, out[i + 1].start - k * step, step * 0.92, juce::jlimit (30, 127, out[i + 1].vel - 18 + (count - k) * 2), false, c.part });
                    }
                }
            }
            for (auto& a : add) out.push_back (a);
        }
        std::sort (out.begin(), out.end(), [] (const Note& a, const Note& b) { return a.start < b.start; });
        // sin superposiciones
        for (size_t i = 0; i + 1 < out.size(); ++i) if (out[i].start + out[i].len > out[i + 1].start) out[i].len = juce::jmax (0.05, out[i + 1].start - out[i].start - 0.01);
        out.erase (std::remove_if (out.begin(), out.end(), [&] (const Note& n) { return n.start < t0 - 0.6 || n.start >= t1; }), out.end());
        return out;
    }

    // contramelodia: notas guia (3as y 7as) con movimiento minimo, contrario a la melodia
    inline Notes generateCounter (const std::vector<Chord>& ch, const Settings& s, const Notes& mel, double t0, double t1, juce::uint32 seed)
    {
        Notes out; Rng r (seed);
        int cur = 64;
        for (size_t i = 0; i < ch.size(); ++i)
        {
            const auto& c = ch[i];
            if (c.start < t0 - 1e-6 || c.start >= t1) continue;
            std::vector<int> guide { pcOf (c.root + c.third()), pcOf (c.root + c.seventh()) };
            if (c.has (14) && r.p (0.3f)) guide.push_back (pcOf (c.root + 2));
            // direccion de la melodia en este acorde
            int mFirst = -1, mLast = -1;
            for (auto& n : mel) if (n.part == pMelody && n.start >= c.start && n.start < c.start + c.len) { if (mFirst < 0) mFirst = n.pitch; mLast = n.pitch; }
            const int dir = (mFirst >= 0 && mLast > mFirst) ? -1 : (mFirst >= 0 && mLast < mFirst ? 1 : 0);
            int best = cur, bd = 99;
            for (int d = -7; d <= 7; ++d)
            {
                const int q = cur + d; if (q < 55 || q > 74) continue;
                if (std::find (guide.begin(), guide.end(), pcOf (q)) == guide.end()) continue;
                int cost = std::abs (d) * 2 + (dir != 0 && d * dir < 0 ? 4 : 0);
                if (cost < bd) { bd = cost; best = q; }
            }
            cur = best;
            const int vel = (int) (62 + s.melIntensity * 22);
            if (c.len >= 4.0 - 1e-6 && r.p (0.5f))
            {
                out.push_back ({ cur, c.start, c.len * 0.5 - 0.05, vel, false, pCounter });
                int nxt = stepScale (cur, r.p (0.5f) ? 1 : -1, s.key, s.scale);
                out.push_back ({ nxt, c.start + c.len * 0.5, c.len * 0.5 - 0.05, vel - 6, false, pCounter });
                cur = nxt;
            }
            else out.push_back ({ cur, c.start, c.len - 0.05, vel, false, pCounter });
        }
        return out;
    }

    // ================================================================== BAJO
    inline const juce::StringArray& bassStyleNames()
    {
        static juce::StringArray s { "Auto", "Soul", "Upright Jazz", "Electric", "Subtle R&B", "Walking", "Rootless", "Chromatic", "Syncopated", "Octave", "Counterpoint" };
        return s;
    }

    inline Notes generateBass (const std::vector<Chord>& ch, const Settings& s, const Notes& mel, double t0, double t1, juce::uint32 seed)
    {
        Notes out; Rng r (seed);
        const auto& g = genres()[(size_t) juce::jlimit (0, (int) genres().size() - 1, s.genre)];
        int style = s.bassStyle == 0 ? g.bassStyle : s.bassStyle;
        const int lo = 28 + s.bassOctave * 12, hi = 55 + s.bassOctave * 12;
        auto place = [&] (int pc, int near) { int p = near - pcOf (near) + pc; if (p - near > 6) p -= 12; if (near - p > 6) p += 12; while (p < lo) p += 12; while (p > hi) p -= 12; return p; };
        int prev = 40 + s.bassOctave * 12;
        const float appr = s.bassApproach, sync = s.bassSync, dens = s.bassDensity;
        for (size_t i = 0; i < ch.size(); ++i)
        {
            const auto& c = ch[i];
            if (c.start < t0 - 1e-6 || c.start >= t1) continue;
            const auto& nx = ch[(i + 1) % ch.size()];
            const int rootPc = c.bass >= 0 ? c.bass : c.root;
            const int nextRoot = place (nx.bass >= 0 ? nx.bass : nx.root, prev);
            int root = place (rootPc, prev);
            const double L = c.len;
            const int v = (int) (88 + s.velocity * 20);
            auto add = [&] (int p, double t, double l, int vel) { if (t < t1 && l > 0.03) out.push_back ({ juce::jlimit (lo - 5, hi + 5, p), c.start + t, l, juce::jlimit (20, 127, vel), false, pBass }); };
            auto approachTo = [&] (int target) { return r.p (0.6f) ? target + (r.p (0.5f) ? -1 : 1) : place (pcOf (target + 7), target); };
            switch (style)
            {
                case 2: case 5: // walking (negras)
                {
                    const int beats = (int) std::round (L);
                    int p = root;
                    for (int b = 0; b < beats; ++b)
                    {
                        if (b == 0) p = root;
                        else if (b == beats - 1) p = r.p (appr + 0.2f) ? approachTo (nextRoot) : place (pcOf (c.root + c.fifth()), p);
                        else
                        {
                            std::vector<int> tones { pcOf (c.root + c.third()), pcOf (c.root + c.fifth()), pcOf (c.root + c.seventh()), c.root };
                            int t = place (tones[(size_t) r.i ((int) tones.size())], p);
                            if (std::abs (t - p) > 7) t += t > p ? -12 : 12;
                            if (t == p) t = stepScale (p, r.p (0.5f) ? 1 : -1, s.key, s.scale);
                            p = t;
                        }
                        add (p, b, style == 2 ? 0.95 : 0.88, v - (b % 2) * 8 + (b == 0 ? 6 : 0));
                        if (style == 5 && r.p (dens * 0.25f) && b < beats - 1) add (p + (r.p (0.5f) ? 12 : 0), b + 0.67, 0.25, v - 30);   // skip / ghost
                    }
                    prev = p; break;
                }
                case 4: // subtle R&B: notas largas, levante corto
                {
                    add (root, 0, L * 0.85, v - 6);
                    if (r.p (appr)) add (approachTo (nextRoot), L - 0.5, 0.45, v - 18);
                    prev = root; break;
                }
                case 6: // rootless: empieza en 3a / 5a
                {
                    int p = place (pcOf (c.root + (r.p (0.5f) ? c.third() : c.fifth())), prev);
                    add (p, 0, L * 0.45, v - 4); int q = place (c.root, p); add (q, L * 0.5, L * 0.4, v - 10);
                    if (r.p (appr)) add (approachTo (nextRoot), L - 0.25, 0.22, v - 18);
                    prev = q; break;
                }
                case 9: // octavas
                {
                    const int steps = (int) std::round (L / 0.5);
                    for (int k = 0; k < steps; ++k) add (root + (k % 2 ? 12 : 0), k * 0.5, 0.42, v - (k % 2 ? 14 : 0));
                    prev = root; break;
                }
                case 10: // contrapunto melodico (contrario a la melodia, 3as/10as)
                {
                    int mDir = 0; int mf = -1, ml = -1;
                    for (auto& n : mel) if (n.part == pMelody && n.start >= c.start && n.start < c.start + c.len) { if (mf < 0) mf = n.pitch; ml = n.pitch; }
                    if (mf >= 0) mDir = ml > mf ? 1 : (ml < mf ? -1 : 0);
                    add (root, 0, L * 0.48, v);
                    int p2 = place (pcOf (c.root + (mDir > 0 ? c.third() : c.fifth())), root + (mDir > 0 ? -5 : 5));
                    add (p2, L * 0.5, L * 0.24, v - 10);
                    add (r.p (appr) ? approachTo (nextRoot) : place (pcOf (c.root + c.seventh()), p2), L * 0.75, L * 0.22, v - 14);
                    prev = root; break;
                }
                case 3: // electric: fundamental + pops de octava + ghosts
                {
                    add (root, 0, 0.7, v); add (root, 1.5, 0.22, v - 30);
                    if (L >= 3) { add (root + 12, 1.75, 0.2, v - 6); add (place (pcOf (c.root + c.fifth()), root), 2.5, 0.45, v - 8); }
                    if (r.p (appr)) add (approachTo (nextRoot), L - 0.25, 0.22, v - 12); else if (L >= 4) add (root, 3.0, 0.7, v - 6);
                    prev = root; break;
                }
                case 7: // cromatico
                {
                    add (root, 0, L * 0.5, v);
                    const int steps = juce::jmin (3, (int) (L * 0.5 / 0.5));
                    int p = nextRoot + (nextRoot > root ? -steps : steps);
                    for (int k = 0; k < steps; ++k) { add (p, L - (steps - k) * 0.5, 0.44, v - 12); p += nextRoot > root ? 1 : -1; }
                    prev = root; break;
                }
                case 8: // sincopado (boom bap): corcheas con puntillo, anticipaciones
                {
                    add (root, 0, 0.7, v); if (L >= 2) add (root, 0.75, 0.2, v - 22);
                    if (L >= 4) { add (place (pcOf (c.root + (r.p (0.5f) ? 7 : 10)), root), 1.75, 0.5, v - 8); add (root, 2.5, 0.4, v - 4); }
                    if (r.p (sync + 0.2f)) add (nextRoot, L - 0.25, 0.3, v - 4);
                    prev = root; break;
                }
                case 1: default: // soul
                {
                    add (root, 0, L >= 4 ? 1.4 : L * 0.7, v);
                    if (L >= 4)
                    {
                        if (r.p (0.6f + dens * 0.3f)) add (place (pcOf (c.root + c.fifth()), root), 1.5, 0.45, v - 10);
                        if (r.p (0.5f)) add (root + 12, 2.0, 0.4, v - 14);
                        add (root, 2.5, 0.9, v - 6);
                    }
                    if (r.p (sync)) add (nextRoot, L - 0.5, 0.45, v - 2);                     // anticipacion del proximo acorde
                    else if (r.p (appr)) add (approachTo (nextRoot), L - 0.25, 0.22, v - 14);  // aproximacion cromatica
                    prev = root; break;
                }
            }
        }
        // sin superposiciones (monofonico)
        std::sort (out.begin(), out.end(), [] (const Note& a, const Note& b) { return a.start < b.start; });
        for (size_t i = 0; i + 1 < out.size(); ++i) if (out[i].start + out[i].len > out[i + 1].start - 0.01) out[i].len = juce::jmax (0.05, out[i + 1].start - out[i].start - 0.02);
        out.erase (std::remove_if (out.begin(), out.end(), [&] (const Note& n) { return n.start >= t1 || n.start < 0; }), out.end());
        return out;
    }

    // ================================================================== STRUM
    inline const juce::StringArray& strumPatternNames()
    {
        static juce::StringArray s { "Pop D-DU-UDU", "Neo Soul Pocket", "Muted Funk 16ths", "R&B Offbeat Keys", "Downstrokes", "Fingerstyle", "Broken Chords", "Gospel Shuffle", "Alternating 8ths", "Ballad Arpeggiated" };
        return s;
    }
    // simbolos en grilla de 16avos: D abajo, U arriba, x apagado, g ghost, . nada, F fingerstyle, B roto (bajo+arriba)
    inline const char* strumPatternString (int p)
    {
        static const char* t[] = { "D.D.UU.UD.D.UU.U", "D..gU.x.D.U.x.gU", "xUxUDUxUxUxUDUxg", "..D...D...D...Dg", "D...D...D...D...", "FFFFFFFFFFFFFFFF", "B.B.B.B.B.B.B.B.", "D.UD.UD.UD.UD.UD", "D.U.D.U.D.U.D.U.", "F.F.F.F.F.F.F.F." };
        return t[juce::jlimit (0, 9, p)];
    }

    inline std::vector<int> guitarVoicing (const std::vector<int>& v)
    {
        std::vector<int> g;
        for (int n : v) { int p = n; while (p < 40) p += 12; while (p > 76) p -= 12; if (std::find (g.begin(), g.end(), p) == g.end()) g.push_back (p); }
        std::sort (g.begin(), g.end());
        while (g.size() > 6) g.erase (g.begin() + (int) g.size() / 2);
        return g;
    }

    inline Notes generateStrum (const std::vector<Chord>& ch, const std::vector<std::vector<int>>& voic, const Settings& s, double t0, double t1, juce::uint32 seed)
    {
        Notes out; Rng r (seed);
        const auto& g = genres()[(size_t) juce::jlimit (0, (int) genres().size() - 1, s.genre)];
        const int pat = s.strumPattern < 0 ? g.strumPat : s.strumPattern;
        const juce::String ps (strumPatternString (pat));
        const double step = s.strumRate == 1 ? 0.5 : 0.25;                       // 16avos o corcheas
        const double sep = 0.008 + s.strumSpeed * 0.045;                         // separacion de cuerdas (negras)
        const bool keys = s.strumMode == 1;
        for (size_t i = 0; i < ch.size(); ++i)
        {
            const auto& c = ch[i]; if (c.start < t0 - 1e-6 || c.start >= t1) continue;
            auto gv = keys ? voic[i] : guitarVoicing (voic[i]);
            if (gv.empty()) continue;
            const int cells = (int) std::round (c.len / step);
            int fingerIdx = 0;
            for (int k = 0; k < cells; ++k)
            {
                const char sym = (char) ps[(k + (int) std::round (std::fmod (c.start, s.barBeats) / step)) % ps.length()];
                const double t = c.start + k * step;
                const int baseV = (int) (70 + s.velocity * 40) + (k % 4 == 0 ? 8 : 0);
                // largo hasta el proximo golpe
                int nk = k + 1; while (nk < cells && ps[(nk + (int) std::round (std::fmod (c.start, s.barBeats) / step)) % ps.length()] == '.') ++nk;
                const double ring = (nk - k) * step;
                auto hitNotes = [&] (std::vector<int> ns, bool down, double len, int vel) {
                    if (! down) std::reverse (ns.begin(), ns.end());
                    for (size_t j = 0; j < ns.size(); ++j)
                        out.push_back ({ ns[j], t + j * sep * (keys ? 0.3 : 1.0), juce::jmax (0.05, len - j * sep), juce::jlimit (12, 127, vel - (int) j * 2 + (int) std::round ((r.f() - 0.5f) * 10)), false, pStrum });
                };
                switch (sym)
                {
                    case 'D': hitNotes (gv, true, ring * 0.95, baseV); break;
                    case 'U': { std::vector<int> top (gv.begin() + (int) gv.size() / 2, gv.end()); hitNotes (top, false, ring * 0.9, baseV - 12); break; }
                    case 'x': if (r.f() < 0.6f + s.strumMute * 0.4f) hitNotes (gv, true, 0.06, (int) (baseV * 0.45f)); break;
                    case 'g': if (r.f() < s.strumGhost) hitNotes ({ gv[gv.size() / 2], gv.back() }, false, 0.05, 28); break;
                    case 'F': { const int idxs[] = { 0, 2, 1, 3, 2, 4, 3, 5 }; const int j = idxs[fingerIdx++ % 8] % (int) gv.size(); out.push_back ({ gv[(size_t) j], t, ring * 1.6, baseV - (j == 0 ? 0 : 14), false, pStrum }); break; }
                    case 'B': { if (k % 4 == 0) out.push_back ({ gv.front(), t, ring * 1.8, baseV, false, pStrum }); else { std::vector<int> up (gv.begin() + 1, gv.end()); hitNotes (up, true, ring * 0.9, baseV - 10); } break; }
                    default: break;
                }
            }
        }
        applySwing (out, pStrum, s.swing * g.swing * 1.6f, step * 2);
        return out;
    }

    // ================================================================== ARPEGIADOR
    inline const juce::StringArray& arpPatternNames()
    {
        static juce::StringArray s { "Up", "Down", "Up & Down", "Random", "Broken", "Octave Jumps", "Wide Intervals", "Rhythmic", "Syncopated", "Polyrhythm 3:4", "Polyrhythm 5:4" };
        return s;
    }
    inline const juce::StringArray& arpRateNames() { static juce::StringArray s { "1/8", "1/8T", "1/16", "1/16T", "1/32" }; return s; }
    inline double arpRateBeats (int i) { static const double t[] = { 0.5, 1.0 / 3.0, 0.25, 1.0 / 6.0, 0.125 }; return t[juce::jlimit (0, 4, i)]; }

    inline Notes generateArp (const std::vector<Chord>& ch, const std::vector<std::vector<int>>& voic, const Settings& s, double t0, double t1, juce::uint32 seed)
    {
        Notes out; Rng r (seed);
        const auto& g = genres()[(size_t) juce::jlimit (0, (int) genres().size() - 1, s.genre)];
        const int pat = s.arpPattern < 0 ? g.arpPat : s.arpPattern;
        const double step = arpRateBeats (s.arpRate);
        for (size_t i = 0; i < ch.size(); ++i)
        {
            const auto& c = ch[i]; if (c.start < t0 - 1e-6 || c.start >= t1) continue;
            std::vector<int> base;
            for (int n : voic[i]) { int p = n; while (p < 55) p += 12; while (p > 79) p -= 12; if (std::find (base.begin(), base.end(), p) == base.end()) base.push_back (p); }
            std::sort (base.begin(), base.end());
            if (base.empty()) continue;
            std::vector<int> pool;
            for (int o = 0; o < juce::jlimit (1, 3, s.arpOctaves); ++o) for (int n : base) pool.push_back (n + o * 12);
            const int steps = (int) std::floor (c.len / step + 1e-6);
            const int N = (int) pool.size();
            int idx = 0;
            for (int k = 0; k < steps; ++k)
            {
                int note = pool[0];
                switch (pat)
                {
                    case 0: note = pool[(size_t) (k % N)]; break;
                    case 1: note = pool[(size_t) (N - 1 - k % N)]; break;
                    case 2: { const int per = juce::jmax (1, 2 * N - 2); const int q = k % per; note = pool[(size_t) (q < N ? q : per - q)]; break; }
                    case 3: note = pool[(size_t) r.i (N)]; break;
                    case 4: { const int ord[] = { 0, 2, 1, 3, 2, 4, 3, 5 }; note = pool[(size_t) (ord[k % 8] % N)]; break; }
                    case 5: note = pool[(size_t) ((k / 2) % N)] + (k % 2 ? 12 : 0); break;
                    case 6: note = pool[(size_t) ((k * 2) % N)]; break;
                    case 7: { const char* rh = "x.xx.x.xx.x.xxx."; if (rh[k % 16] == '.') continue; note = pool[(size_t) (idx++ % N)]; break; }
                    case 8: { const char* rh = ".x.xx.x..x.x.xx."; if (rh[k % 16] == '.') continue; note = pool[(size_t) (idx++ % N)]; break; }
                    case 9: { note = pool[(size_t) ((k % 3) + (k / 3) % juce::jmax (1, N - 2)) % (size_t) N]; break; }
                    case 10: default: { note = pool[(size_t) ((k % 5) % N)] + ((k / 5) % 2 ? 12 : 0); break; }
                }
                int vel = (int) (40 + s.arpVel * 80) + ((pat == 9 && k % 3 == 0) || (pat == 10 && k % 5 == 0) || k % 4 == 0 ? 12 : 0);
                // complejidad: notas de paso y repeticiones
                if (r.p (s.arpComplexity * 0.18f)) note = stepScale (note, r.p (0.5f) ? 1 : -1, s.key, s.scale);
                out.push_back ({ note, c.start + k * step, step * s.arpGate, juce::jlimit (20, 127, vel), false, pArp });
                if (r.p (s.arpComplexity * 0.1f) && step >= 0.25) out.push_back ({ note + 12, c.start + k * step + step * 0.5, step * 0.4, vel - 20, false, pArp });
            }
        }
        applySwing (out, pArp, s.swing * (0.4f + g.swing), step * 2);
        return out;
    }

    // ================================================================== VOCES DE ARMONIA (render del acorde)
    struct VoiceCfg { int octave = 0; float vel = 1.0f, len = 1.0f, offsetMs = 0, humanize = 0; int role = 0; bool mute = false, solo = false; };
    inline const juce::StringArray& roleNames() { static juce::StringArray s { "Auto", "Root", "3rd", "5th", "7th", "9th", "11th", "13th" }; return s; }

    inline Notes renderChordVoices (const Composition& comp, const Settings& s, const std::array<VoiceCfg, 10>& vc, double bpm, juce::uint32 seed)
    {
        Notes out; Rng r (seed);
        const auto& g = genres()[(size_t) juce::jlimit (0, (int) genres().size() - 1, s.genre)];
        const int rhythm = s.chordRhythm < 0 ? g.chordRhythm : s.chordRhythm;
        bool anySolo = false; for (auto& v : vc) anySolo |= v.solo;
        for (size_t i = 0; i < comp.chords.size(); ++i)
        {
            const auto& c = comp.chords[i];
            const auto& v = comp.voicings[i];
            auto hits = chordHits (rhythm, s.barBeats);
            for (int b = 0; b * s.barBeats < c.len - 1e-6 || b == 0; ++b)
            {
                for (auto h : hits)
                {
                    double t = c.start + b * s.barBeats + h.t;
                    if (h.t < 0 && i == 0 && b == 0) t = c.start;
                    if (t >= c.start + c.len - 1e-6 && h.t >= 0) continue;
                    const double end = juce::jmin (c.start + c.len, t + h.len);
                    double len = end - t; if (len < 0.06) continue;
                    for (size_t k = 0; k < v.size() && k < 10; ++k)
                    {
                        const auto& cfg = vc[k];
                        if (cfg.mute || (anySolo && ! cfg.solo)) continue;
                        int p = v[k] + cfg.octave * 12;
                        if (cfg.role > 0)
                        {
                            static const int ivRole[] = { 0, 0, -1, -2, -3, 2, 5, 9 };   // -1 tercera, -2 quinta, -3 septima
                            int iv = ivRole[cfg.role];
                            if (iv == -1) iv = c.third(); else if (iv == -2) iv = c.fifth(); else if (iv == -3) iv = c.seventh();
                            p = nearestFrom (p, { pcOf (c.root + iv) }, 0, 127);
                        }
                        const double off = cfg.offsetMs / 1000.0 * bpm / 60.0 + (r.f() - 0.5) * 0.03 * cfg.humanize;
                        int vel = (int) std::round ((48 + s.velocity * 60) * h.vel * cfg.vel + (r.f() - 0.5f) * 16 * cfg.humanize);
                        if (k == v.size() - 1) vel += 6;   // nota superior un poco mas
                        out.push_back ({ juce::jlimit (0, 127, p), juce::jmax (0.0, t + off), juce::jmax (0.05, len * cfg.len - 0.02), juce::jlimit (1, 127, vel), false, pVoice0 + (int) k });
                    }
                }
                if (c.len <= s.barBeats + 1e-6) break;
            }
        }
        applySwing (out, -1, s.swing * g.swing, 1.0);
        return out;
    }
}
