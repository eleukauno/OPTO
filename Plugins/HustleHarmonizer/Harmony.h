#pragma once
#include "HustleKit.h"

// =====================================================================================
//  HUSTLE HARMONIZER — motor armonico
//  Funciona con teoria real: grados de la escala, funcion armonica (tonica / subdominante /
//  dominante), vocabulario propio de cada estilo, dominantes secundarias, sustitutos de tritono,
//  prestamos modales, extensiones apiladas desde la escala y conduccion de voces.
// =====================================================================================
namespace hh
{
    enum Style { neoSoul, rnb, darkTrap, emotional, soulful, jazz, soulfulTrap, chill, cinematic, experimental, numStyles };
    inline const juce::StringArray& styleNames()
    {
        static const juce::StringArray s { "Neo Soul", "Contemporary R&B", "Dark Trap", "Emotional", "Soulful", "Jazz / Modern Jazz", "Soulful Trap", "Chill & Smooth", "Cinematic Soul", "Experimental" };
        return s;
    }
    inline const juce::StringArray& moodNames()
    {
        static const juce::StringArray m { "Dark", "Sad", "Melancholic", "Emotional", "Warm", "Dreamy", "Hopeful", "Cinematic" };
        return m;
    }
    inline const juce::StringArray& voicingNames() { static const juce::StringArray v { "Close", "Open", "Wide", "Spread", "Cluster", "Rootless", "Cinematic" }; return v; }
    inline const juce::StringArray& inversionNames() { static const juce::StringArray v { "Auto (Smart)", "Root Position", "1st Inversion", "2nd Inversion", "3rd Inversion" }; return v; }
    inline const juce::StringArray& rhythmNames() { static const juce::StringArray v { "Sustained", "Half Notes", "Quarter Pulse", "8th Pulse", "Push (Anticipation)", "Syncopated 3-3-2" }; return v; }

    struct Chord
    {
        int root = 0, quality = 0, degree = 1;    // degree 1..7 (0 = cromatico)
        juce::String roman;
        double beats = 4;
        bool locked = false;
        int inversion = -1;   // -1 = la global
        int voicing = -1;     // -1 = la global
        int octave = 0;
        int fam = 0;          // familia: 0 mayor 1 menor 2 dominante 3 disminuido 4 sus 5 aumentado
        std::vector<int> pitches;
        bool operator== (const Chord& o) const { return root == o.root && quality == o.quality && pitches == o.pitches && beats == o.beats && locked == o.locked; }
    };
    using Progression = std::vector<Chord>;

    struct Settings
    {
        int key = 0, scale = 1, style = 0;
        float complexity = 0.6f, tension = 0.4f, emotion = 0.5f, variation = 0.5f, extensions = 0.6f, voiceLeading = 0.8f, color = 0.3f;
        int voicing = 0, inversion = 0, octave = 0, count = 4;
        double beats = 4;
        bool continuous = true;
        int mood() const { return juce::jlimit (0, 7, (int) std::round (emotion * 7.0f)); }
    };

    // ---------------------------------------------------------------- helpers
    inline int degPc (int key, int scale, int deg) { return (key + hk::scaleSteps (scale)[(size_t) ((deg - 1 + 70) % 7)]) % 12; }
    inline int majorSemi (int deg) { static const int m[7] = { 0, 2, 4, 5, 7, 9, 11 }; return m[(deg - 1 + 70) % 7]; }

    inline juce::String chordName (const Chord& c, bool flats)
    {
        const auto& Q = hk::qualities();
        juce::String n = hk::noteName (c.root, flats) + Q[(size_t) juce::jlimit (0, (int) Q.size() - 1, c.quality)].suffix;
        bool hasRoot = false; for (int x : c.pitches) hasRoot |= (x % 12) == c.root;
        if (! c.pitches.empty() && hasRoot)   // rootless: sin barra
        {
            const int bass = *std::min_element (c.pitches.begin(), c.pitches.end()) % 12;
            if (bass != c.root) n << "/" << hk::noteName (bass, flats);
        }
        return n;
    }

    inline int inversionOf (const Chord& c)
    {
        if (c.pitches.empty()) return 0;
        const int bass = *std::min_element (c.pitches.begin(), c.pitches.end()) % 12;
        const auto& iv = hk::qualities()[(size_t) c.quality].iv;
        int k = 0;
        for (int x : iv) { if (x >= 12) continue; if ((c.root + x) % 12 == bass) return k; ++k; }
        return -1;   // bajo en una extension
    }

    inline juce::String romanFor (int key, int scale, int root, int fam, int degree)
    {
        static const char* up[7] = { "I", "II", "III", "IV", "V", "VI", "VII" };
        juce::String r;
        if (degree >= 1) r = up[degree - 1];
        else
        {
            static const char* chrom[12] = { "I", "bII", "II", "bIII", "III", "IV", "#IV", "V", "bVI", "VI", "bVII", "VII" };
            r = chrom[((root - key) % 12 + 12) % 12];
        }
        juce::ignoreUnused (scale);
        const bool lower = fam == 1 || fam == 3;
        if (lower) r = r.toLowerCase().replace ("b", "b").replace ("#", "#");
        if (lower && r.startsWith ("b")) r = "b" + r.substring (1);
        if (fam == 3) r << juce::String (juce::CharPointer_UTF8 ("\xc2\xb0"));
        if (fam == 5) r << "+";
        return r;
    }

    // ---------------------------------------------------------------- vocabulario por estilo
    struct Tok { int deg = 1; int semi = -1; char fam = 0; int secOf = 0; bool tritone = false; };
    struct Template { std::vector<Tok> toks; float weight = 1; float mood = 3; bool spicy = false; };

    inline std::vector<Tok> parse (const char* s)
    {
        std::vector<Tok> out;
        for (auto& t : juce::StringArray::fromTokens (s, " ", ""))
        {
            Tok k;
            if (t == "TT") { k.tritone = true; k.fam = 'D'; out.push_back (k); continue; }
            if (t.startsWith ("V/")) { k.secOf = t.substring (2).getIntValue(); k.fam = 'D'; out.push_back (k); continue; }
            juce::String body = t.upToFirstOccurrenceOf (":", false, false);
            if (t.containsChar (':')) k.fam = (char) t.getLastCharacter();
            if (body.startsWith ("b")) { k.deg = 0; k.semi = (majorSemi (body.substring (1).getIntValue()) + 11) % 12; }
            else if (body.startsWith ("#")) { k.deg = 0; k.semi = (majorSemi (body.substring (1).getIntValue()) + 1) % 12; }
            else k.deg = body.getIntValue();
            out.push_back (k);
        }
        return out;
    }

    struct StyleDef
    {
        std::vector<Template> t;
        float extBias = 1.5f, susBias = 0.1f, altBias = 0.1f, sixBias = 0.1f;
        std::vector<int> scales;   // escalas preferidas para tonalidad automatica
        std::vector<int> voicingPref;
    };

    inline const std::vector<StyleDef>& styles()
    {
        static std::vector<StyleDef> S = []
        {
            std::vector<StyleDef> s ((size_t) numStyles);
            auto add = [&] (int st, const char* str, float w, float mood) { Template t; t.toks = parse (str); t.weight = w; t.mood = mood;
                for (auto& k : t.toks) t.spicy |= (k.deg == 0 || k.secOf > 0 || k.tritone || k.fam == 'D' || k.fam == 'd');
                s[(size_t) st].t.push_back (t); };
            // NEO SOUL
            add (neoSoul, "2 5 1 6", 1.2f, 4); add (neoSoul, "4 3 2 1", 1.3f, 5); add (neoSoul, "1 4", 1.0f, 4); add (neoSoul, "6 2 5 1", 1.0f, 4);
            add (neoSoul, "4 4:m 1 6", 1.1f, 2); add (neoSoul, "1 V/2 2 5", 0.9f, 4); add (neoSoul, "2 3 4 5", 0.8f, 6); add (neoSoul, "1 6 2 5", 1.0f, 4);
            add (neoSoul, "4 5 3 6", 1.0f, 3); add (neoSoul, "1 b7:M 4 1", 0.7f, 5); add (neoSoul, "6 5 4 3 2 5 1 1", 0.9f, 4); add (neoSoul, "2 5", 0.8f, 5);
            add (neoSoul, "1 3 4 4:m", 1.0f, 2); add (neoSoul, "6 4", 0.8f, 2);
            s[neoSoul].extBias = 2.3f; s[neoSoul].susBias = 0.12f; s[neoSoul].altBias = 0.12f; s[neoSoul].sixBias = 0.15f; s[neoSoul].scales = { 4, 0, 1, 4 }; s[neoSoul].voicingPref = { 1, 3, 5 };
            // CONTEMPORARY R&B
            add (rnb, "1 6 4 5", 1.0f, 3); add (rnb, "6 4 1 5", 1.1f, 3); add (rnb, "4 5 6 6", 0.9f, 3); add (rnb, "1 3 4 4:m", 1.0f, 2);
            add (rnb, "2 3 4 5", 0.9f, 6); add (rnb, "6 2 4 5", 1.0f, 2); add (rnb, "1 5 6 4", 0.8f, 6); add (rnb, "4 1 5 6", 0.9f, 4);
            add (rnb, "2 5 1 4", 1.0f, 4); add (rnb, "4 3 6 5", 0.8f, 3); add (rnb, "1 4", 0.7f, 4); add (rnb, "6 5 4 5", 0.8f, 2);
            s[rnb].extBias = 2.0f; s[rnb].susBias = 0.15f; s[rnb].sixBias = 0.1f; s[rnb].scales = { 0, 1, 4 }; s[rnb].voicingPref = { 1, 3, 0 };
            // DARK TRAP
            add (darkTrap, "1 6 4 5:D", 1.2f, 0); add (darkTrap, "1 6 7 1", 1.0f, 1); add (darkTrap, "1 b2:M 1 6", 0.9f, 0); add (darkTrap, "1 4 6 5:D", 1.0f, 0);
            add (darkTrap, "1 3 6 5:D", 0.8f, 7); add (darkTrap, "1 6", 1.0f, 1); add (darkTrap, "1 5:D", 0.9f, 0); add (darkTrap, "6 4 1 5:D", 1.0f, 2);
            add (darkTrap, "1 7 6 5:D", 1.0f, 0); add (darkTrap, "1 b2:M", 0.8f, 0); add (darkTrap, "4 1 6 5:D 1 6 4 5:D", 0.8f, 0); add (darkTrap, "1 6 3 7", 0.9f, 2);
            add (darkTrap, "1 b5:d 5:D 1", 0.6f, 0); add (darkTrap, "1 4 1 b6:M", 0.8f, 7); add (darkTrap, "1 1:s 6 6:s", 0.7f, 1);
            s[darkTrap].extBias = 0.9f; s[darkTrap].susBias = 0.22f; s[darkTrap].altBias = 0.2f; s[darkTrap].scales = { 1, 2, 5, 1 }; s[darkTrap].voicingPref = { 0, 6, 4 };
            // EMOTIONAL
            add (emotional, "6 4 1 5", 1.2f, 3); add (emotional, "1 5 6 4", 1.1f, 6); add (emotional, "4 5 3 6", 1.0f, 3); add (emotional, "1 6 4 5", 1.0f, 3);
            add (emotional, "4 1 5 6", 1.0f, 6); add (emotional, "6 5 4 4:m", 0.9f, 2); add (emotional, "1 3 6 4", 0.9f, 1); add (emotional, "2 4 1 5", 0.8f, 4);
            add (emotional, "1 5 6 3 4 1 4 5", 0.8f, 3); add (emotional, "6 4", 0.8f, 1);
            s[emotional].extBias = 1.2f; s[emotional].susBias = 0.18f; s[emotional].sixBias = 0.05f; s[emotional].scales = { 0, 1, 1 }; s[emotional].voicingPref = { 1, 0, 2 };
            // SOULFUL (gospel)
            add (soulful, "1 V/2 2 5", 1.1f, 4); add (soulful, "4 #4:d 1 6", 1.0f, 4); add (soulful, "1 1:D 4 4:m", 1.1f, 3); add (soulful, "2 5 1 1:D", 1.0f, 4);
            add (soulful, "4 5 3 6 2 5 1 1", 0.9f, 6); add (soulful, "1 3:D 6 2 5", 0.9f, 4); add (soulful, "6 2 5 1", 1.0f, 4); add (soulful, "4 3 2 1", 0.9f, 5);
            add (soulful, "1 6 4 5", 0.7f, 6);
            s[soulful].extBias = 2.0f; s[soulful].sixBias = 0.25f; s[soulful].altBias = 0.15f; s[soulful].scales = { 0, 7, 4 }; s[soulful].voicingPref = { 3, 1, 0 };
            // JAZZ / MODERN JAZZ
            add (jazz, "2 5 1 1", 1.3f, 4); add (jazz, "2 5 1 6", 1.1f, 4); add (jazz, "3 6 2 5", 1.0f, 4); add (jazz, "1 6 2 5", 1.0f, 6);
            add (jazz, "2 TT 1 1", 0.9f, 5); add (jazz, "1 V/2 2 5", 1.0f, 4); add (jazz, "4 b7:D 1 1", 0.8f, 5); add (jazz, "2 5 3 6 2 5 1 1", 0.9f, 4);
            add (jazz, "1 b3:d 2 5", 0.8f, 4); add (jazz, "b6:D 5:D 1 1", 0.7f, 2); add (jazz, "1 4 3 6", 0.8f, 3); add (jazz, "2 V/5 5 1", 0.8f, 6);
            s[jazz].extBias = 2.7f; s[jazz].altBias = 0.4f; s[jazz].sixBias = 0.2f; s[jazz].scales = { 0, 4, 3, 0 }; s[jazz].voicingPref = { 5, 1, 3 };
            // SOULFUL TRAP
            add (soulfulTrap, "1 6 3 7", 1.1f, 2); add (soulfulTrap, "1 4 6 5", 1.0f, 3); add (soulfulTrap, "6 4 1 5", 1.0f, 3); add (soulfulTrap, "1 7 6 4", 0.9f, 1);
            add (soulfulTrap, "4 6 1 5:D", 0.9f, 2); add (soulfulTrap, "1 4:m 6 5:D", 0.8f, 1); add (soulfulTrap, "1 3 4 5", 0.8f, 3); add (soulfulTrap, "6 7 1 1", 0.8f, 6);
            add (soulfulTrap, "1 6", 0.8f, 2); add (soulfulTrap, "4 3 6 6", 0.8f, 2);
            s[soulfulTrap].extBias = 1.7f; s[soulfulTrap].susBias = 0.15f; s[soulfulTrap].scales = { 1, 4, 1 }; s[soulfulTrap].voicingPref = { 1, 0, 3 };
            // CHILL & SMOOTH
            add (chill, "1 4", 1.1f, 4); add (chill, "2 5", 1.0f, 5); add (chill, "4 3 2 1", 1.0f, 5); add (chill, "1 6 2 5", 1.0f, 4);
            add (chill, "4 5 3 6", 0.9f, 3); add (chill, "1 3 4 4:m", 0.9f, 2); add (chill, "1 2 3 4", 0.8f, 6); add (chill, "4 1 2 5", 0.8f, 5);
            s[chill].extBias = 2.2f; s[chill].sixBias = 0.25f; s[chill].scales = { 0, 6, 4 }; s[chill].voicingPref = { 0, 4, 1 };
            // CINEMATIC SOUL
            add (cinematic, "1 6 7 1", 1.1f, 7); add (cinematic, "6 4 1 5", 1.0f, 3); add (cinematic, "1 b6:M b7:M 1", 1.0f, 7); add (cinematic, "1 3 6 4", 0.9f, 7);
            add (cinematic, "4 5 6 6", 0.9f, 6); add (cinematic, "1 b3:M b6:M b7:M", 0.8f, 7); add (cinematic, "1 4 6 5:D", 0.9f, 0); add (cinematic, "6 4 1 5 6 4 2 5", 0.8f, 3);
            s[cinematic].extBias = 1.2f; s[cinematic].susBias = 0.25f; s[cinematic].scales = { 1, 0, 2 }; s[cinematic].voicingPref = { 6, 2, 3 };
            // EXPERIMENTAL
            add (experimental, "1 b2:M b7:M 1", 1.0f, 0); add (experimental, "1 #4:M 1 b6:M", 0.8f, 7); add (experimental, "1 3:M 6:M 2:M", 0.9f, 5); add (experimental, "1 b6:M b3:M 1", 0.9f, 7);
            add (experimental, "1 7 b7:M 6", 0.8f, 2); add (experimental, "2 b2:D 1 1", 0.8f, 5); add (experimental, "1 b5:M 4 b2:M", 0.7f, 0); add (experimental, "1 2:M 4:m 1", 0.8f, 5);
            add (experimental, "6 b6:M 5 b5:M", 0.6f, 2);
            s[experimental].extBias = 1.9f; s[experimental].susBias = 0.25f; s[experimental].altBias = 0.3f; s[experimental].scales = { 6, 5, 8, 4 }; s[experimental].voicingPref = { 4, 2, 6 };
            return s;
        }();
        return S;
    }

    // ---------------------------------------------------------------- motor
    class Engine
    {
    public:
        juce::Random rnd;

        // tonalidad automatica (segun estilo y emocion)
        void randomKeyScale (int& key, int& scale, const Settings& s)
        {
            key = rnd.nextInt (12);
            const auto& st = styles()[(size_t) s.style];
            const int m = s.mood();
            if (m <= 2 && rnd.nextFloat() < 0.6f) { const int dark[] = { 1, 2, 5, 4 }; scale = dark[rnd.nextInt (4)]; return; }
            if ((m == 4 || m == 6) && rnd.nextFloat() < 0.5f) { const int bright[] = { 0, 7, 6 }; scale = bright[rnd.nextInt (3)]; return; }
            if (m == 5 && rnd.nextFloat() < 0.5f) { scale = 6; return; }
            scale = st.scales[(size_t) rnd.nextInt ((int) st.scales.size())];
        }

        Progression generate (const Settings& s, const Progression* keep)
        {
            const auto& st = styles()[(size_t) s.style];
            const int mood = s.mood();
            std::vector<Tok> seq;
            int guard = 0;
            while ((int) seq.size() < s.count && guard++ < 20)
            {
                const int need = s.count - (int) seq.size();
                float total = 0; std::vector<float> w;
                for (auto& t : st.t)
                {
                    const int L = (int) t.toks.size();
                    float x = t.weight * std::exp (-std::pow (mood - t.mood, 2.0f) / 7.0f);
                    x *= (L == need) ? 3.0f : (need % L == 0 ? 1.4f : (L < need ? 0.8f : 0.5f));
                    if (t.spicy) x *= 0.45f + s.tension * 1.1f;
                    // la complejidad baja prefiere lo conocido (plantillas sin cromatismos)
                    if (t.spicy && s.complexity < 0.25f) x *= 0.5f;
                    w.push_back (x); total += x;
                }
                float r = rnd.nextFloat() * total; size_t pick = 0;
                for (; pick < w.size() - 1; ++pick) { r -= w[pick]; if (r <= 0) break; }
                for (auto& k : st.t[pick].toks) seq.push_back (k);
            }
            seq.resize ((size_t) s.count);

            Progression p;
            for (int i = 0; i < s.count; ++i)
            {
                if (keep && i < (int) keep->size() && (*keep)[(size_t) i].locked) { p.push_back ((*keep)[(size_t) i]); continue; }
                Chord c; c.beats = s.beats;
                resolve (c, seq[(size_t) i], i + 1 < s.count ? &seq[(size_t) i + 1] : &seq[0], s);
                p.push_back (c);
            }
            colorPass (p, s);
            // nada de dos acordes iguales seguidos (salvo bloqueados)
            for (int i = 1; i < (int) p.size(); ++i)
                for (int guard = 0; guard < 6 && ! p[(size_t) i].locked && p[(size_t) i].root == p[(size_t) i - 1].root && p[(size_t) i].quality == p[(size_t) i - 1].quality; ++guard)
                    regenerateOne (p, i, s);
            // con loop: el ultimo acorde puede llevar de vuelta al primero (dominante)
            if (s.continuous && s.count >= 3 && ! p.back().locked && p.back().fam != 2 && p[p.size() - 2].root != degPc (s.key, s.scale, 5) && rnd.nextFloat() < s.tension * 0.5f && p.front().degree == 1)
            { auto& c = p.back(); c.degree = 5; c.root = degPc (s.key, s.scale, 5); c.fam = 2; finishQuality (c, s, true); }
            voiceAll (p, s, keep);
            return p;
        }

        // un acorde nuevo en la posicion i, que encaje con sus vecinos
        void regenerateOne (Progression& p, int i, const Settings& s)
        {
            if (i < 0 || i >= (int) p.size() || p[(size_t) i].locked) return;
            const int n = (int) p.size();
            const auto& prev = p[(size_t) ((i + n - 1) % n)];
            const auto& next = p[(size_t) ((i + 1) % n)];
            struct Cand { Tok t; float w; };
            std::vector<Cand> c;
            for (int d = 1; d <= 7; ++d)
            {
                Tok t; t.deg = d;
                const float w = flow (prev.degree, d) * flow (d, next.degree) * (degPc (s.key, s.scale, d) == p[(size_t) i].root ? 0.05f : 1.0f);
                c.push_back ({ t, w });
            }
            // cromaticos del estilo
            for (auto& tp : styles()[(size_t) s.style].t)
                for (auto& k : tp.toks)
                    if (k.deg == 0 || k.secOf > 0) c.push_back ({ k, (0.15f + s.color * 0.8f) * 0.5f });
            float total = 0; for (auto& x : c) total += x.w;
            float r = rnd.nextFloat() * total; size_t pick = 0;
            for (; pick < c.size() - 1; ++pick) { r -= c[pick].w; if (r <= 0) break; }
            Chord ch; ch.beats = p[(size_t) i].beats; ch.inversion = p[(size_t) i].inversion; ch.voicing = p[(size_t) i].voicing; ch.octave = p[(size_t) i].octave;
            Tok nextTok; nextTok.deg = next.degree > 0 ? next.degree : 1;
            resolve (ch, c[pick].t, &nextTok, s);
            if (c[pick].t.secOf > 0 || c[pick].t.tritone) { ch.root = (c[pick].t.tritone ? next.root + 1 : next.root + 7) % 12; ch.fam = 2; ch.degree = 0; finishQuality (ch, s, false); }
            p[(size_t) i] = ch;
            revoice (p, i, s);
        }

        // cambia la calidad respetando la fundamental
        void setQuality (Progression& p, int i, int q, const Settings& s)
        {
            auto& c = p[(size_t) i]; c.quality = q; c.fam = hk::qualities()[(size_t) q].family;
            c.roman = romanFor (s.key, s.scale, c.root, c.fam, c.degree);
            revoice (p, i, s);
        }

        void revoice (Progression& p, int i, const Settings& s)
        {
            const int n = (int) p.size();
            std::vector<int> prev = (i > 0) ? p[(size_t) i - 1].pitches : (n > 1 ? p.back().pitches : std::vector<int> {});
            voice (p[(size_t) i], s, prev);
        }

        void voiceAll (Progression& p, const Settings& s, const Progression* keep = nullptr)
        {
            std::vector<int> prev;
            for (size_t i = 0; i < p.size(); ++i)
            {
                const bool keepIt = keep && i < keep->size() && (*keep)[i].locked && ! p[i].pitches.empty();
                if (! keepIt) voice (p[i], s, prev);
                prev = p[i].pitches;
            }
        }

        // variaciones: mantienen la identidad (mismas funciones) con diferencias controladas
        std::vector<Progression> variations (const Progression& base, const Settings& s, int count)
        {
            std::vector<Progression> out;
            for (int v = 0; v < count; ++v)
            {
                Progression p = base;
                const int ops = 1 + (int) std::round (s.variation * 2.0f) + (v % 2);
                for (int o = 0; o < ops; ++o)
                {
                    const int kind = rnd.nextInt (6);
                    const int i = rnd.nextInt ((int) p.size());
                    auto& c = p[(size_t) i]; if (c.locked) continue;
                    switch (kind)
                    {
                        case 0: c.inversion = rnd.nextInt (3); break;                                  // otra inversion
                        case 1: c.voicing = rnd.nextInt (7); break;                                    // otro voicing
                        case 2: { Settings t = s; t.extensions = juce::jlimit (0.0f, 1.0f, s.extensions + (rnd.nextBool() ? 0.35f : -0.35f)); finishQuality (c, t, false); break; }   // extensiones
                        case 3: alternateQuality (c); break;                                           // calidad alternativa
                        case 4: if (i == (int) p.size() - 1 || rnd.nextBool()) altResolution (p, i, s); break;   // otra resolucion
                        case 5: if (c.fam == 2) { c.root = (c.root + 6) % 12; c.degree = 0; c.roman = romanFor (s.key, s.scale, c.root, c.fam, 0); } else c.octave = juce::jlimit (-1, 1, c.octave + (rnd.nextBool() ? 1 : -1)); break;
                    }
                }
                // otro camino de conduccion de voces
                Settings t = s; t.voiceLeading = juce::jlimit (0.0f, 1.0f, s.voiceLeading + (rnd.nextFloat() - 0.5f) * 0.4f);
                std::vector<int> prev;
                for (size_t i = 0; i < p.size(); ++i) { if (! p[i].locked) voice (p[i], t, prev, 1.6f); prev = p[i].pitches; }
                if (! (p == base)) out.push_back (p); else --v;
                if (out.size() > 40) break;
            }
            return out;
        }

        // ------------------------------------------------------------ voicing
        void voice (Chord& c, const Settings& s, const std::vector<int>& prev, float randomness = 0.6f)
        {
            const auto& Q = hk::qualities();
            std::vector<int> iv = Q[(size_t) c.quality].iv;
            const int vt = c.voicing >= 0 ? c.voicing : s.voicing;
            const int invSel = c.inversion >= 0 ? c.inversion : (s.inversion == 0 ? -1 : s.inversion - 1);
            std::vector<int> core, ext;
            for (int x : iv) (x < 12 ? core : ext).push_back (x);
            const int ncore = (int) core.size();
            const float center = 60.0f + 12.0f * (s.octave + c.octave);
            float bestCost = 1e9f; std::vector<int> best;
            for (int inv = 0; inv < juce::jmin (4, ncore); ++inv)
            {
                if (invSel >= 0 && inv != juce::jmin (invSel, ncore - 1)) continue;
                const auto shape = shapeOf (vt, core, ext, inv);
                for (int oct = 1; oct <= 7; ++oct)
                {
                    std::vector<int> cand;
                    const int rootAbs = c.root + 12 * oct;
                    for (int x : shape) cand.push_back (rootAbs + x);
                    std::sort (cand.begin(), cand.end());
                    cand.erase (std::unique (cand.begin(), cand.end()), cand.end());
                    const float lo = (float) cand.front(), hi = (float) cand.back();
                    float mean = 0; for (int x : cand) mean += (float) x; mean /= (float) cand.size();
                    float cost = std::abs (mean - (center + (vt == 2 || vt == 3 || vt == 6 ? -3.0f : 0.0f))) * (0.45f - 0.25f * s.voiceLeading);
                    const float minLow = (vt == 6 || vt == 2 || vt == 3) ? 28.0f : 40.0f;
                    if (lo < minLow) cost += (minLow - lo) * 2.0f;
                    if (hi > 88) cost += (hi - 88) * 2.0f;
                    // nada de terceras graves embarradas
                    if (cand.size() > 1 && cand[1] - cand[0] < 5 && cand[0] < 48) cost += 6.0f;
                    if (! prev.empty()) cost += s.voiceLeading * 1.4f * moveCost (prev, cand);
                    if (invSel < 0 && inv > 0) cost += (1.3f - s.complexity * 0.6f) * 2.2f;   // sin pedir: la fundamental gana un poco
                    cost += rnd.nextFloat() * randomness;
                    if (cost < bestCost) { bestCost = cost; best = cand; }
                }
            }
            c.pitches = best;
        }

    private:
        static float flow (int a, int b)
        {
            auto f = [] (int d) { return (d == 1 || d == 3 || d == 6) ? 0 : (d == 2 || d == 4) ? 1 : (d == 5 || d == 7) ? 2 : 1; };
            static const float m[3][3] = { { 0.45f, 1.0f, 0.65f }, { 0.55f, 0.4f, 1.0f }, { 1.0f, 0.25f, 0.3f } };
            return m[f (a)][f (b)];
        }

        static float moveCost (const std::vector<int>& a, const std::vector<int>& b)
        {
            float s = 0;
            for (int x : b) { int d = 99; for (int y : a) d = juce::jmin (d, std::abs (x - y)); s += (float) juce::jmin (d, 12); }
            s /= (float) b.size();
            s += 0.5f * std::abs (b.back() - a.back()) / 2.0f;    // la voz de arriba canta suave
            s += 0.15f * std::abs (b.front() - a.front()) / 2.0f;
            return s;
        }

        // forma del voicing en semitonos desde la fundamental
        static std::vector<int> shapeOf (int vt, const std::vector<int>& core, const std::vector<int>& ext, int inv)
        {
            auto stackFrom = [] (int start, const std::vector<int>& pcs, int minGap)
            {
                std::vector<int> out { start }; int last = start;
                for (int pc : pcs) { int x = pc; while (x < last + minGap) x += 12; out.push_back (x); last = x; }
                return out;
            };
            std::vector<int> rot;   // tonos del core empezando por el de la inversion
            for (size_t k = 0; k < core.size(); ++k) rot.push_back (core[(k + (size_t) inv) % core.size()]);
            const int bass = rot[0];
            std::vector<int> rest (rot.begin() + 1, rot.end());
            std::vector<int> extPc; for (int e : ext) extPc.push_back (e % 12);
            switch (vt)
            {
                case 1:   // Open (drop 2)
                {
                    auto v = stackFrom (bass, rest, 1);
                    for (int e : extPc) { int x = e; while (x <= v.back()) x += 12; v.push_back (x); }
                    std::sort (v.begin(), v.end());
                    if (v.size() >= 4) v[v.size() - 2] -= 12; else if (v.size() == 3) v[1] += 12;
                    std::sort (v.begin(), v.end());
                    if (((v.front() % 12) + 12) % 12 != ((bass % 12) + 12) % 12) { int b = bass; while (b > v.front() - 5) b -= 12; v.insert (v.begin(), b); }
                    return v;
                }
                case 2:   // Wide
                {
                    std::vector<int> v { bass - 12 };
                    std::vector<int> up = rest; for (int e : extPc) up.push_back (e);
                    if (inv != 0) up.insert (up.begin(), 0);
                    int last = bass - 12 + 7;
                    for (int pc : up) { int x = pc; while (x < last + 4) x += 12; v.push_back (x); last = x; }
                    return v;
                }
                case 3:   // Spread (fundamental abajo, 3ra y tensiones arriba)
                {
                    std::vector<int> v { bass - 12 };
                    std::vector<int> mid, top;
                    for (int x : rot) { if (x == bass) continue; if (x == 7 || x == 10 || x == 11 || x == 6 || x == 9) mid.push_back (x); else top.push_back (x); }
                    if (inv != 0) mid.insert (mid.begin(), 0);
                    for (int e : extPc) top.push_back (e);
                    int last = bass - 12 + 5;
                    for (int pc : mid) { int x = pc; while (x < last + 3) x += 12; v.push_back (x); last = x; }
                    for (int pc : top) { int x = pc; while (x < last + 3) x += 12; v.push_back (x); last = x; }
                    return v;
                }
                case 4:   // Cluster (todo junto, segundas)
                {
                    std::vector<int> pcs = rest; for (int e : extPc) pcs.push_back (e);
                    std::vector<int> v { bass };
                    std::vector<int> folded;
                    for (int pc : pcs) { int x = pc; while (x <= bass) x += 12; while (x > bass + 12) x -= 12; folded.push_back (x); }
                    std::sort (folded.begin(), folded.end());
                    for (int x : folded) v.push_back (x);
                    return v;
                }
                case 5:   // Rootless (3-7-9-13 / 7-3-13-9)
                {
                    std::vector<int> pcs;
                    for (int x : core) if (x != 0 && ! (x == 7 && core.size() >= 4 && ! ext.empty())) pcs.push_back (x);
                    for (int e : extPc) pcs.push_back (e);
                    if (pcs.size() < 3) pcs.push_back (7);
                    std::sort (pcs.begin(), pcs.end());
                    const size_t start = (size_t) (inv % 2 == 0 ? 0 : pcs.size() / 2);
                    std::vector<int> ordered; for (size_t k = 0; k < pcs.size(); ++k) ordered.push_back (pcs[(k + start) % pcs.size()]);
                    std::vector<int> v; int last = ordered[0];
                    v.push_back (last);
                    for (size_t k = 1; k < ordered.size(); ++k) { int x = ordered[k]; while (x <= last) x += 12; v.push_back (x); last = x; }
                    return v;
                }
                case 6:   // Cinematic (quinta grave + triada arriba con novena)
                {
                    std::vector<int> v { bass - 24, (bass == 0 ? 7 : bass + 7) - 24 };
                    std::vector<int> up; for (int x : core) if (x < 12) up.push_back (x);
                    int added9 = ext.empty() ? 2 : extPc[0];
                    int last = -1;
                    for (int pc : up) { int x = pc; while (x <= last) x += 12; v.push_back (x); last = x; }
                    int x = added9; while (x <= last) x += 12; v.push_back (x);
                    for (size_t k = 1; k < extPc.size(); ++k) { int y = extPc[k]; while (y <= x) y += 12; v.push_back (y); x = y; }
                    return v;
                }
                default:  // Close
                {
                    auto v = stackFrom (bass, rest, 1);
                    for (int e : extPc) { int x = e; while (x <= v.back()) x += 12; v.push_back (x); }
                    return v;
                }
            }
        }

        // convierte un token en acorde
        void resolve (Chord& c, const Tok& t, const Tok* next, const Settings& s)
        {
            if (t.secOf > 0) { c.root = (degPc (s.key, s.scale, t.secOf) + 7) % 12; c.degree = 0; c.fam = 2; finishQuality (c, s, false); return; }
            if (t.tritone)
            {
                const int nr = next ? (next->deg > 0 ? degPc (s.key, s.scale, next->deg) : (s.key + juce::jmax (0, next->semi)) % 12) : s.key;
                c.root = (nr + 1) % 12; c.degree = 0; c.fam = 2; finishQuality (c, s, false); return;
            }
            if (t.deg > 0) { c.root = degPc (s.key, s.scale, t.deg); c.degree = t.deg; }
            else
            {
                c.root = (s.key + t.semi) % 12; c.degree = 0;
                // si el cromatico cae dentro de la escala, se trata como grado
                for (int d = 1; d <= 7; ++d) if (degPc (s.key, s.scale, d) == c.root) { c.degree = d; break; }
            }
            c.fam = -1;
            if (t.fam != 0)
            {
                const char f = t.fam;
                c.fam = f == 'M' ? 0 : f == 'm' ? 1 : f == 'D' ? 2 : f == 'd' ? 3 : f == 's' ? 4 : f == 'a' ? 5 : f == 'h' ? 3 : -1;
                if (f == 'h') c.fam = 6;   // semidisminuido (interno)
            }
            finishQuality (c, s, false);
        }

        // elige la calidad (triada, septima, novena...) desde la escala y los controles
        void finishQuality (Chord& c, const Settings& s, bool forceDominant)
        {
            const auto& st = styles()[(size_t) s.style];
            const auto& steps = hk::scaleSteps (s.scale);
            const bool diatonic = c.degree >= 1 && c.fam < 0 && ! forceDominant;
            int third = 4, fifth = 7, seventh = 10, ninth = 2, eleventh = 5, thirteenth = 9;
            if (c.degree >= 1)
            {
                const int d = c.degree - 1;
                auto iv = [&] (int k) { return ((steps[(size_t) ((d + k) % 7)] - steps[(size_t) d]) % 12 + 12) % 12; };
                third = iv (2); fifth = iv (4); seventh = iv (6); ninth = iv (1); eleventh = iv (3); thirteenth = iv (5);
            }
            int fam = c.fam;
            if (forceDominant) fam = 2;
            if (! diatonic)
            {
                switch (fam)
                {
                    case 0: third = 4; fifth = 7; seventh = 11; if (ninth != 2) ninth = 2; eleventh = 6; thirteenth = 9; break;
                    case 1: third = 3; fifth = 7; seventh = 10; ninth = 2; eleventh = 5; thirteenth = 9; break;
                    case 2: third = 4; fifth = 7; seventh = 10; if (ninth != 1 && ninth != 3) ninth = 2; eleventh = 6; if (thirteenth != 8) thirteenth = 9; break;
                    case 3: third = 3; fifth = 6; seventh = 9; ninth = 2; eleventh = 5; thirteenth = -1; break;
                    case 4: third = 5; fifth = 7; seventh = 10; ninth = 2; eleventh = -1; thirteenth = 9; break;
                    case 5: third = 4; fifth = 8; seventh = 10; ninth = 2; eleventh = -1; thirteenth = -1; break;
                    case 6: third = 3; fifth = 6; seventh = 10; ninth = 2; eleventh = 5; thirteenth = -1; break;
                    default: break;
                }
            }
            // cuanto se extiende
            const float base = st.extBias * (0.3f + 0.7f * s.complexity) * (0.45f + s.extensions);
            int level = juce::jlimit (0, 3, (int) std::round (base + (rnd.nextFloat() - 0.5f) * 1.1f));
            if (s.complexity < 0.15f) level = juce::jmin (level, 0);
            else if (s.complexity < 0.35f) level = juce::jmin (level, 1);

            const bool majThird = third == 4, minThird = third == 3;
            const bool dom = majThird && seventh == 10 && fifth == 7;
            std::vector<int> want { 0, third, fifth };
            // suspension
            if (fifth == 7 && rnd.nextFloat() < st.susBias * (0.4f + s.tension) && (majThird || minThird) && c.degree != 3)
            { want[1] = rnd.nextBool() ? 5 : 2; }
            const bool sus = want[1] == 5 || want[1] == 2;
            if (level >= 1)
            {
                if (! sus && (majThird || minThird) && fifth == 7 && seventh == 11 && rnd.nextFloat() < st.sixBias + (s.mood() == 4 ? 0.15f : 0.0f)) want.push_back (9);   // sexta
                else want.push_back (seventh);
            }
            if (level >= 2 && ninth >= 0)
            {
                int n9 = ninth;
                if (n9 == 1 && ! dom) n9 = -1;            // b9 solo en dominantes
                if (n9 >= 0) want.push_back (n9 + 12);
                if (level == 2 && s.complexity < 0.45f && want.size() == 5 && rnd.nextFloat() < 0.5f) want.erase (want.begin() + 3);   // add9 sin septima
            }
            if (level >= 3)
            {
                if (minThird && eleventh == 5) want.push_back (17);
                else if (majThird && eleventh == 6 && seventh == 11) want.push_back (18);
                else if ((dom || seventh == 11) && thirteenth == 9) want.push_back (21);
                else if (dom && thirteenth == 8) want.push_back (20);
                else if (minThird && thirteenth == 9 && seventh == 10) want.push_back (21);
            }
            // alteraciones en dominantes (tension)
            if (dom && ! sus && rnd.nextFloat() < st.altBias + juce::jmax (0.0f, s.tension - 0.45f) * 1.2f)
            {
                const int alts[] = { 28, 29, 32, 31, 40, 30 };
                const int maxPick = s.tension > 0.75f ? 6 : 4;
                const int q = alts[rnd.nextInt (maxPick)];
                c.quality = q; c.fam = 2; c.roman = romanFor (s.key, s.scale, c.root, 2, c.degree); return;
            }
            const int q = matchQuality (want);
            c.quality = q; c.fam = hk::qualities()[(size_t) q].family;
            if (fam == 6 || (minThird && fifth == 6 && seventh == 10 && want.size() >= 4)) c.fam = 3;
            c.roman = romanFor (s.key, s.scale, c.root, c.fam, c.degree);
        }

        static int matchQuality (std::vector<int> want)
        {
            const auto& Q = hk::qualities();
            while (! want.empty())
            {
                std::vector<int> w = want; for (auto& x : w) x %= 12; std::sort (w.begin(), w.end()); w.erase (std::unique (w.begin(), w.end()), w.end());
                for (int qi = 0; qi < (int) Q.size(); ++qi)
                {
                    std::vector<int> v = Q[(size_t) qi].iv; for (auto& x : v) x %= 12; std::sort (v.begin(), v.end());
                    if (v == w) return qi;
                }
                want.pop_back();
            }
            return 0;
        }

        void alternateQuality (Chord& c)
        {
            static const std::vector<std::vector<int>> groups {
                { 0, 6, 12, 15, 18, 20 }, { 1, 7, 16, 19, 21, 13 }, { 8, 17, 25, 14, 28, 31 }, { 2, 10, 11 }, { 4, 5, 14, 38 } };
            for (auto& g : groups)
                if (std::find (g.begin(), g.end(), c.quality) != g.end())
                {
                    int q = c.quality; int guard = 0;
                    while (q == c.quality && guard++ < 10) q = g[(size_t) rnd.nextInt ((int) g.size())];
                    c.quality = q; c.fam = hk::qualities()[(size_t) q].family; return;
                }
        }

        void altResolution (Progression& p, int i, const Settings& s)
        {
            auto& c = p[(size_t) i];
            // sustituciones funcionales: misma funcion, otro grado
            static const int sub[8] = { 0, 6, 4, 1, 2, 7, 1, 5 };   // I->vi, ii->IV, iii->I, IV->ii, V->vii, vi->I, vii->V
            if (c.degree >= 1) { c.degree = sub[c.degree]; c.root = degPc (s.key, s.scale, c.degree); c.fam = -1; finishQuality (c, s, false); }
            else { c.degree = 5; c.root = degPc (s.key, s.scale, 5); c.fam = 2; finishQuality (c, s, true); }
        }

        void colorPass (Progression& p, const Settings& s)
        {
            if (s.color <= 0.01f) return;
            const int n = (int) p.size();
            for (int i = 0; i < n; ++i)
            {
                auto& c = p[(size_t) i];
                if (c.locked || rnd.nextFloat() > s.color * 0.45f) continue;
                const auto& next = p[(size_t) ((i + 1) % n)];
                const int kind = rnd.nextInt (5);
                if (kind == 0 && c.degree == 4 && c.fam == 0) { c.fam = 1; finishQuality (c, s, false); }                         // iv prestado
                else if (kind == 1 && i < n - 1 && next.degree >= 2 && next.degree <= 6) { c.root = (next.root + 7) % 12; c.degree = 0; c.fam = 2; finishQuality (c, s, false); }   // dominante secundaria
                else if (kind == 2 && c.fam == 2) { c.root = (c.root + 6) % 12; c.degree = 0; finishQuality (c, s, false); }    // tritono
                else if (kind == 3 && c.degree == 2 && (s.style == darkTrap || s.style == cinematic || s.style == experimental)) { c.root = (s.key + 1) % 12; c.degree = 0; c.fam = 0; finishQuality (c, s, false); }   // napolitano
                else if (kind == 4 && (s.style == experimental || s.style == cinematic)) { c.root = (c.root + (rnd.nextBool() ? 3 : 8)) % 12; c.degree = 0; c.fam = 0; finishQuality (c, s, false); }   // mediante cromatica
            }
        }
    };

    // ---------------------------------------------------------------- acordes -> notas MIDI
    struct NoteOpts { int rhythm = 0; float strum = 0, humanize = 0; int velocity = 96; juce::uint32 seed = 1; };

    inline void chordNotes (hk::Notes& out, const Chord& c, double start, const NoteOpts& o, juce::Random& r, bool isFirst)
    {
        std::vector<int> ps = c.pitches; std::sort (ps.begin(), ps.end());
        const double L = c.beats;
        std::vector<std::pair<double, double>> hits;   // (inicio relativo, largo)
        switch (o.rhythm)
        {
            case 1: for (double b = 0; b < L - 1e-6; b += 2) hits.push_back ({ b, juce::jmin (2.0, L - b) * 0.96 }); break;
            case 2: for (double b = 0; b < L - 1e-6; b += 1) hits.push_back ({ b, 0.9 }); break;
            case 3: for (double b = 0; b < L - 1e-6; b += 0.5) hits.push_back ({ b, 0.42 }); break;
            case 4: hits.push_back ({ isFirst ? 0.0 : -0.5, isFirst ? L * 0.98 : L * 0.98 + 0.5 }); break;
            case 5: { const double pat[] = { 0, 1.5, 3 }; for (double bar = 0; bar < L - 1e-6; bar += 4) for (double p : pat) if (bar + p < L) hits.push_back ({ bar + p, (p == 3 ? 0.95 : 1.4) }); break; }
            default: hits.push_back ({ 0, L * 0.98 }); break;
        }
        for (auto& [hs, hl] : hits)
            for (size_t k = 0; k < ps.size(); ++k)
            {
                hk::Note n; n.pitch = ps[k];
                n.start = juce::jmax (0.0, start + hs + o.strum * 0.08 * (double) k + (r.nextFloat() - 0.5) * 0.04 * o.humanize);
                n.len = juce::jmax (0.08, hl - o.strum * 0.08 * (double) k);
                int v = o.velocity + (k == ps.size() - 1 ? 6 : 0) + (k == 0 ? 3 : 0) - (int) (k > 0 && k < ps.size() - 1 ? 4 : 0);
                v += (int) std::round ((r.nextFloat() - 0.5f) * 26.0f * o.humanize);
                n.vel = juce::jlimit (1, 127, v);
                out.push_back (n);
            }
    }

    inline hk::Notes buildNotes (const Progression& p, const NoteOpts& o)
    {
        hk::Notes out; juce::Random r ((juce::int64) o.seed); double t = 0;
        for (size_t i = 0; i < p.size(); ++i) { chordNotes (out, p[i], t, o, r, i == 0); t += p[i].beats; }
        return out;
    }

    inline double startOf (const Progression& p, int i) { double t = 0; for (int k = 0; k < i && k < (int) p.size(); ++k) t += p[(size_t) k].beats; return t; }
    inline double totalBeats (const Progression& p) { return startOf (p, (int) p.size()); }
}
