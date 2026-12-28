#pragma once
#include "Theory.h"

// =====================================================================================
//  SOUL THEORY — arma la composicion completa (loop o cancion con secciones)
// =====================================================================================
namespace st
{
    struct Flags { bool chords = true, melody = true, counter = true, bass = true, strum = true, arp = true; };

    struct SectionPlan { const char* name; int bars; int kind; bool mel, sec, ctr, bass, strum, arp; float melVar, melDens; };

    inline std::vector<SectionPlan> songPlan()
    {
        //        nombre        compases tipo  mel   sec    ctr    bass   strum  arp   var   dens
        return { { "INTRO",        4, 1, false, true,  false, false, false, true,  0.0f, 0.6f },
                 { "THEME A",      8, 0, true,  false, false, true,  true,  false, 0.0f, 1.0f },
                 { "THEME B",      8, 2, true,  true,  true,  true,  true,  true,  0.2f, 0.85f },
                 { "TRANSITION",   2, 4, true,  false, false, true,  false, true,  0.5f, 1.25f },
                 { "THEME A'",     8, 0, true,  false, true,  true,  true,  true,  0.55f, 1.05f },
                 { "OUTRO",        4, 3, true,  true,  false, true,  false, true,  0.35f, 0.5f } };
    }

    inline Notes layerOf (const Notes& n, std::initializer_list<int> parts, bool voices = false)
    {
        Notes o; for (auto& x : n) { bool ok = voices && isVoice (x.part); for (int p : parts) ok |= x.part == p; if (ok) o.push_back (x); } return o;
    }

    // lleva una nota al rango [lo, hi] moviendola por octavas
    inline int foldInto (int p, int lo, int hi)
    {
        if (hi - lo < 12) hi = lo + 12;
        while (p < lo) p += 12;
        while (p > hi) p -= 12;
        return p;
    }

    // tipos de acorde para la perilla TYPE
    struct ChordType { juce::String label; int fam; std::vector<int> iv; };
    inline const std::vector<ChordType>& chordTypes()
    {
        static const std::vector<ChordType> t = [] {
            const juce::String b5 (juce::CharPointer_UTF8 ("\xe2\x99\xad" "5")), b9 (juce::CharPointer_UTF8 ("\xe2\x99\xad" "9")), deg (juce::CharPointer_UTF8 ("\xc2\xb0"));
            return std::vector<ChordType> {
                { "", fMaj, { 0, 4, 7 } }, { "m", fMin, { 0, 3, 7 } },
                { "maj7", fMaj, { 0, 4, 7, 11 } }, { "maj9", fMaj, { 0, 4, 7, 11, 14 } }, { "maj9(#11)", fMaj, { 0, 4, 7, 11, 14, 18 } }, { "maj13", fMaj, { 0, 4, 7, 11, 14, 21 } },
                { "6", fSix9, { 0, 4, 7, 9 } }, { "6/9", fSix9, { 0, 4, 7, 9, 14 } },
                { "m7", fMin, { 0, 3, 7, 10 } }, { "m9", fMin, { 0, 3, 7, 10, 14 } }, { "m11", fMin, { 0, 3, 7, 10, 14, 17 } }, { "m13", fMin, { 0, 3, 7, 10, 14, 21 } }, { "m6", fMin, { 0, 3, 7, 9 } },
                { "7", fDom, { 0, 4, 7, 10 } }, { "9", fDom, { 0, 4, 7, 10, 14 } }, { "13", fDom, { 0, 4, 7, 10, 14, 21 } },
                { "7" + b9, fDom, { 0, 4, 7, 10, 13 } }, { "7#9", fDom, { 0, 4, 7, 10, 15 } }, { "7alt", fDom, { 0, 4, 10, 13, 15, 20 } }, { "13" + b9, fDom, { 0, 4, 10, 13, 21 } },
                { "7sus4", fSus, { 0, 5, 7, 10 } }, { "9sus4", fSus, { 0, 5, 7, 10, 14 } }, { "sus2", fSus, { 0, 2, 7 } }, { "sus4", fSus, { 0, 5, 7 } },
                { "m7" + b5, fHdim, { 0, 3, 6, 10 } }, { "m9" + b5, fHdim, { 0, 3, 6, 10, 14 } }, { deg + "7", fDim, { 0, 3, 6, 9 } }, { deg, fDim, { 0, 3, 6 } },
                { "m(maj7)", fMinMaj, { 0, 3, 7, 11 } }, { "maj7#5", fAug, { 0, 4, 8, 11 } }, { "+", fAug, { 0, 4, 8 } }, { " quartal", fQuartal, { 0, 5, 10, 15, 19 } } };
        }();
        return t;
    }
    inline int chordTypeOf (const Chord& c)
    {
        const auto& t = chordTypes();
        for (int i = 0; i < (int) t.size(); ++i) if (t[(size_t) i].iv == c.iv) return i;
        for (int i = 0; i < (int) t.size(); ++i) if (t[(size_t) i].label == c.suffix) return i;
        return -1;
    }

    // ------------------------------------------------------------------ SCALE LOCK
    inline bool pcInScale (int pc, const Settings& s) { for (int st : scaleSteps (s.scale)) if (pcOf (pc - s.key) == st) return true; return false; }
    inline bool chordInScale (const Chord& c, const Settings& s) { for (int p : c.pcs()) if (! pcInScale (p, s)) return false; return c.bass < 0 || pcInScale (c.bass, s); }

    // convierte un acorde en el acorde diatonico mas parecido (misma cantidad de notas, apilando terceras de la escala)
    inline void diatonize (Chord& c, const Settings& s, int forceDeg = -1)
    {
        if (forceDeg < 0 && chordInScale (c, s)) return;
        const auto& sc = scaleSteps (s.scale);
        int rel = pcOf (c.root - s.key), deg = 0, best = 99;
        for (int i = 0; i < 7; ++i) { const int d = std::abs (sc[(size_t) i] - rel); const int dd = juce::jmin (d, 12 - d); if (dd < best || (dd == best && sc[(size_t) i] < rel)) { best = dd; deg = i; } }
        if (forceDeg >= 0) deg = forceDeg % 7;
        // terceras apiladas desde ese grado: 1 3 5 7 9 11 13
        std::vector<int> stack;
        for (int k = 0; k < 7; ++k) { const int di = deg + k * 2; int semi = sc[(size_t) (di % 7)] + 12 * (di / 7) - sc[(size_t) deg]; stack.push_back (semi); }
        const int want = juce::jlimit (3, 6, (int) c.iv.size());
        const auto& types = chordTypes();
        Chord r = c; r.root = pcOf (s.key + sc[(size_t) deg]); r.deg = deg + 1;
        for (int n = want; n >= 3; --n)
        {
            std::vector<int> iv (stack.begin(), stack.begin() + n);
            // en acordes mayores / dominantes la 11 choca con la 3: se usa la 13
            if (n >= 6 && iv.size() >= 6 && pcOf (iv[5] - iv[1]) == 1) iv[5] = stack[6];
            if (n == 6 && iv[1] == 4) iv[5] = stack[6];
            for (auto& t : types)
                if (t.iv == iv) { r.fam = t.fam; r.iv = t.iv; r.suffix = t.label; goto done; }
            if (n == 6) { std::vector<int> iv2 { iv[0], iv[1], iv[2], iv[3], iv[4], stack[6] }; for (auto& t : types) if (t.iv == iv2) { r.fam = t.fam; r.iv = t.iv; r.suffix = t.label; goto done; } }
        }
        r.fam = fMaj; r.iv = { 0, 4, 7 }; r.suffix = "";
    done:
        if (r.bass >= 0 && ! pcInScale (r.bass, s)) r.bass = -1;
        r.roman = romanFor (pcOf (r.root - s.key), r.fam);
        c = r;
    }

    inline int nearestInScale (int pitch, const Settings& s, const std::vector<int>& prefer)
    {
        auto ok = [&] (int p) { return pcInScale (pcOf (p), s); };
        auto pref = [&] (int p) { for (int q : prefer) if (pcOf (p) == q) return true; return false; };
        for (int d = 0; d <= 2; ++d) { if (pref (pitch - d) && ok (pitch - d)) return pitch - d; if (pref (pitch + d) && ok (pitch + d)) return pitch + d; }
        if (ok (pitch)) return pitch;
        for (int d = 1; d <= 6; ++d) { if (ok (pitch - d)) return pitch - d; if (ok (pitch + d)) return pitch + d; }
        return pitch;
    }

    inline const Chord* chordAt (const std::vector<Chord>& ch, double t)
    {
        const Chord* r = ch.empty() ? nullptr : &ch.front();
        for (auto& c : ch) if (c.start <= t + 1e-6) r = &c;
        return r;
    }

    // todas las capas en la escala; el bajo cae en la fundamental de cada acorde y la melodia en notas del acorde en los tiempos fuertes
    inline void applyScaleLock (Composition& comp, const Settings& s)
    {
        if (! s.scaleLock) return;
        for (auto& n : comp.notes)
        {
            if (isVoice (n.part)) continue;
            const Chord* c = chordAt (comp.chords, n.start);
            if (c == nullptr) continue;
            const auto tones = c->pcs();
            if (n.part == pBass)
            {
                const int target = c->bass >= 0 ? c->bass : c->root;
                const bool onChange = std::abs (n.start - c->start) < 0.12;
                if (onChange) { int p = n.pitch; int bestP = p, bd = 99; for (int d = -6; d <= 6; ++d) if (pcOf (p + d) == target && std::abs (d) < bd) { bd = std::abs (d); bestP = p + d; } n.pitch = bestP; }
                else n.pitch = nearestInScale (n.pitch, s, tones);
                continue;
            }
            const double beatPos = n.start - std::floor (n.start + 1e-6);
            const bool strong = beatPos < 0.06 && (std::abs (n.start - c->start) < 0.06 || std::fmod (n.start + 1e-6, s.barBeats) < 0.06 || n.len >= 0.75);
            bool isTone = false; for (int t : tones) if (pcOf (n.pitch) == t) isTone = true;
            if (strong && ! isTone)
            {
                int bestP = n.pitch, bd = 99;
                for (int d = -2; d <= 2; ++d) for (int t : tones) if (pcOf (n.pitch + d) == t && std::abs (d) < bd) { bd = std::abs (d); bestP = n.pitch + d; }
                n.pitch = bestP;
            }
            if (! pcInScale (pcOf (n.pitch), s)) n.pitch = nearestInScale (n.pitch, s, tones);
        }
        // notas repetidas que quedaron encimadas en la misma capa
        std::stable_sort (comp.notes.begin(), comp.notes.end(), [] (const Note& a, const Note& b) { return a.start < b.start; });
        Notes out;
        for (auto& n : comp.notes)
        {
            bool dup = false;
            for (auto it = out.rbegin(); it != out.rend() && n.start - it->start < 0.01; ++it) if (it->part == n.part && it->pitch == n.pitch) { dup = true; break; }
            if (! dup) out.push_back (n);
        }
        comp.notes.swap (out);
    }

    inline void revoice (Composition& comp, const Settings& s)
    {
        const auto& g = genres()[(size_t) juce::jlimit (0, (int) genres().size() - 1, s.genre)];
        const int type = s.voicing < 0 ? g.voicing : s.voicing;
        Rng r (s.seed * 31 + 7);
        comp.voicings.clear();
        std::vector<int> prev;
        const int centre = 50 + (int) std::round (s.register_ * 22);
        for (auto& c : comp.chords)
        {
            auto v = voiceChord (c, type, s.numVoices, centre, prev, s.voiceLead, r);
            for (auto& p : v) p = foldInto (p, s.rangeLo, s.rangeHi);
            std::sort (v.begin(), v.end()); v.erase (std::unique (v.begin(), v.end()), v.end());
            comp.voicings.push_back (v); prev = v;
        }
    }

    inline void rebuildChordNotes (Composition& comp, const Settings& s, const std::array<VoiceCfg, 10>& vc, double bpm)
    {
        comp.notes.erase (std::remove_if (comp.notes.begin(), comp.notes.end(), [] (const Note& n) { return isVoice (n.part); }), comp.notes.end());
        auto cn = renderChordVoices (comp, s, vc, bpm, s.detailSeed * 13 + 5);
        // la octava de cada voz tampoco puede sacar notas del rango elegido
        for (auto& n : cn) n.pitch = foldInto (n.pitch, s.rangeLo, s.rangeHi);
        std::stable_sort (cn.begin(), cn.end(), [] (const Note& a, const Note& b) { return a.start < b.start; });
        Notes dedup;
        for (auto& n : cn)
        {
            bool dup = false;
            for (auto it = dedup.rbegin(); it != dedup.rend() && n.start - it->start < 0.02; ++it) if (it->pitch == n.pitch) { dup = true; break; }
            if (! dup) dedup.push_back (n);
        }
        cn.swap (dedup);
        humanizeNotes (cn, -2, s.humanize * 0.6f, s.detailSeed + 99);
        for (auto& n : cn) comp.notes.push_back (n);
    }

    // regenera las capas pedidas (y no bloqueadas). Las demas quedan como estaban.
    inline void compose (Composition& comp, const Settings& s, const Flags& want, const Flags& locked, const std::array<VoiceCfg, 10>& vc, double bpm)
    {
        const auto& g = genres()[(size_t) juce::jlimit (0, (int) genres().size() - 1, s.genre)];
        const bool doChords = want.chords && ! locked.chords;
        // ----- estructura
        std::vector<SectionPlan> plan;
        if (s.song) plan = songPlan();
        else plan = { { "LOOP", s.bars, 0, true, true, true, true, true, true, 0.0f, 1.0f } };
        double total = 0; for (auto& p : plan) total += p.bars * s.barBeats;
        const bool lengthChanged = std::abs (total - comp.length) > 1e-6 || comp.sections.size() != plan.size();
        Notes oldMel = layerOf (comp.notes, { pMelody });

        if (doChords || lengthChanged || comp.chords.empty())
        {
            std::vector<Chord> all; std::vector<Section> secs;
            double t = 0; std::vector<Chord> themeA;
            Rng rc (s.seed * 7919 + 1);
            for (auto& p : plan)
            {
                std::vector<Chord> part;
                const bool melLocked = locked.melody && ! oldMel.empty() && ! lengthChanged;
                auto gen = [&] (int kind) {
                    if (! melLocked) return generateProgression (s, t, p.bars, rc, kind, &comp.chords);
                    // con la melodia bloqueada: varias opciones, se queda con la que mejor le sienta
                    std::vector<Chord> best; float bs = -1e9f;
                    for (int k = 0; k < 10; ++k) { auto c = generateProgression (s, t, p.bars, rc, kind, &comp.chords); float sc = clashScore (c, oldMel); if (sc > bs) { bs = sc; best = c; } }
                    return best; };
                if (s.song && (p.kind == 0) && ! themeA.empty())
                {
                    // A': el tema vuelve (mismos acordes, un poco mas de color)
                    for (auto c : themeA) { c.start = c.start - themeA.front().start + t; part.push_back (c); }
                }
                else if (s.song && p.kind == 1)
                {
                    // intro: los primeros compases del tema A (se generan antes)
                    auto a = generateProgression (s, t, p.bars, rc, 0, nullptr);
                    part = a;
                }
                else part = gen (p.kind);
                if (s.song && p.kind == 0 && themeA.empty()) themeA = part;
                for (auto& c : part) all.push_back (c);
                secs.push_back ({ p.name, t, p.bars * s.barBeats });
                t += p.bars * s.barBeats;
            }
            // el intro anticipa el tema A
            if (s.song && ! themeA.empty())
            {
                const double introEnd = plan[0].bars * s.barBeats;
                std::vector<Chord> fixed;
                for (auto& c : all) if (c.start >= introEnd - 1e-6) fixed.push_back (c);
                std::vector<Chord> intro;
                for (auto c : themeA) { const double rel = c.start - themeA.front().start; if (rel < introEnd - 1e-6) { c.start = rel; c.len = juce::jmin (c.len, introEnd - rel); c.locked = false; intro.push_back (c); } }
                all = intro; for (auto& c : fixed) all.push_back (c);
            }
            if (s.scaleLock)
            {
                // acordes diatonicos; si al ajustarlo queda igual al anterior, pasa al grado de subdominante (i -> iv, ii -> V...)
                const auto& sc = scaleSteps (s.scale);
                std::vector<bool> changed (all.size(), false);
                for (size_t k = 0; k < all.size(); ++k) { if (all[k].locked) continue; changed[k] = ! chordInScale (all[k], s); diatonize (all[k], s); }
                auto degOf = [&] (int root) { int d = 0; for (int i = 0; i < 7; ++i) if (pcOf (s.key + sc[(size_t) i]) == root) d = i; return d; };
                for (size_t k = 1; k < all.size(); ++k)
                    if (all[k - 1].root == all[k].root && (changed[k] || changed[k - 1]))
                    {
                        auto& c = changed[k] && ! all[k].locked ? all[k] : all[k - 1];
                        if (c.locked) continue;
                        diatonize (c, s, (degOf (c.root) + 3) % 7);
                    }
            }
            comp.chords = all; comp.sections = secs; comp.length = total;
        }
        revoice (comp, s);

        auto keepOrClear = [&] (bool regen, std::initializer_list<int> parts) {
            if (! regen && ! lengthChanged) return false;
            comp.notes.erase (std::remove_if (comp.notes.begin(), comp.notes.end(), [&] (const Note& n) { for (int p : parts) if (n.part == p) return true; return false; }), comp.notes.end());
            return true; };

        // ----- acordes (voces)
        if (doChords || lengthChanged || want.chords) rebuildChordNotes (comp, s, vc, bpm);

        const int melLo[3] = { 45, 57, 65 }, melHi[3] = { 67, 79, 86 };
        // ----- melodia principal
        if (keepOrClear (want.melody && ! locked.melody, { pMelody }))
        {
            for (size_t i = 0; i < plan.size(); ++i)
            {
                const auto& p = plan[i]; if (! p.mel) continue;
                MelCfg c; c.part = pMelody; c.lo = melLo[juce::jlimit (0, 2, s.melRegister)]; c.hi = melHi[juce::jlimit (0, 2, s.melRegister)];
                c.density = juce::jlimit (0.05f, 1.0f, s.melDensity * p.melDens * (0.7f + g.density * 0.6f)); c.complexity = s.melComplexity; c.movement = s.melMovement;
                c.rhythmVar = s.melRhythm; c.intensity = s.melIntensity * (p.kind == 3 ? 0.75f : 1.0f); c.phraseBars = juce::jmin (s.phraseBars, p.bars);
                c.motifSeed = s.melSeed * 101 + (p.kind == 2 ? 55 : 0); c.detailSeed = s.detailSeed * 17 + (juce::uint32) i; c.variation = p.melVar;
                auto m = generateMelody (comp.chords, s, c, comp.sections[i].start, comp.sections[i].start + comp.sections[i].len);
                applySwing (m, pMelody, s.swing * g.swing, 0.5);
                humanizeNotes (m, pMelody, s.humanize, s.detailSeed + (juce::uint32) i * 3);
                for (auto& n : m) comp.notes.push_back (n);
            }
        }
        Notes mel = layerOf (comp.notes, { pMelody });
        // ----- melodia secundaria + contramelodia
        if (keepOrClear (want.counter && ! locked.counter, { pSecond, pCounter }))
        {
            for (size_t i = 0; i < plan.size(); ++i)
            {
                const auto& p = plan[i];
                const double a = comp.sections[i].start, b = a + comp.sections[i].len;
                if (p.sec)
                {
                    MelCfg c; c.part = pSecond; c.lo = 43; c.hi = 64; c.density = juce::jlimit (0.05f, 1.0f, s.melDensity * 0.8f); c.complexity = s.melComplexity * 0.6f;
                    c.movement = s.melMovement * 0.7f; c.rhythmVar = s.melRhythm; c.intensity = s.melIntensity * 0.85f; c.phraseBars = juce::jmin (s.phraseBars, p.bars);
                    c.motifSeed = s.melSeed * 331 + 9; c.detailSeed = s.detailSeed * 23 + (juce::uint32) i; c.avoid = &mel; c.variation = p.melVar;
                    Settings s2 = s; s2.runs = false;
                    auto m = generateMelody (comp.chords, s2, c, a, b);
                    humanizeNotes (m, pSecond, s.humanize, s.detailSeed + 7 + (juce::uint32) i);
                    for (auto& n : m) comp.notes.push_back (n);
                }
                if (p.ctr || ! s.song)
                {
                    auto m = generateCounter (comp.chords, s, mel, a, b, s.detailSeed * 5 + (juce::uint32) i);
                    humanizeNotes (m, pCounter, s.humanize * 0.6f, s.detailSeed + 11 + (juce::uint32) i);
                    for (auto& n : m) comp.notes.push_back (n);
                }
            }
        }
        // ----- bajo
        if (keepOrClear (want.bass && ! locked.bass, { pBass }))
            for (size_t i = 0; i < plan.size(); ++i)
                if (plan[i].bass)
                {
                    auto m = generateBass (comp.chords, s, mel, comp.sections[i].start, comp.sections[i].start + comp.sections[i].len, s.detailSeed * 3 + (juce::uint32) i);
                    applySwing (m, pBass, s.swing * g.swing, 0.5);
                    humanizeNotes (m, pBass, s.humanize * 0.7f, s.detailSeed + 21 + (juce::uint32) i);
                    for (auto& n : m) comp.notes.push_back (n);
                }
        // ----- strum
        if (keepOrClear (want.strum && ! locked.strum, { pStrum }))
            for (size_t i = 0; i < plan.size(); ++i)
                if (plan[i].strum)
                {
                    auto m = generateStrum (comp.chords, comp.voicings, s, comp.sections[i].start, comp.sections[i].start + comp.sections[i].len, s.detailSeed * 19 + (juce::uint32) i);
                    humanizeNotes (m, pStrum, s.humanize, s.detailSeed + 31 + (juce::uint32) i);
                    for (auto& n : m) comp.notes.push_back (n);
                }
        // ----- arpegio
        if (keepOrClear (want.arp && ! locked.arp, { pArp }))
            for (size_t i = 0; i < plan.size(); ++i)
                if (plan[i].arp)
                {
                    auto m = generateArp (comp.chords, comp.voicings, s, comp.sections[i].start, comp.sections[i].start + comp.sections[i].len, s.detailSeed * 29 + (juce::uint32) i);
                    humanizeNotes (m, pArp, s.humanize * 0.5f, s.detailSeed + 41 + (juce::uint32) i);
                    for (auto& n : m) comp.notes.push_back (n);
                }
        // en el outro todo baja de intensidad
        if (s.song && ! comp.sections.empty())
        {
            const auto& o = comp.sections.back();
            for (auto& n : comp.notes) if (n.start >= o.start) { const double k = 1.0 - 0.35 * (n.start - o.start) / juce::jmax (1.0, o.len); n.vel = juce::jlimit (1, 127, (int) std::round (n.vel * k)); }
        }
        applyScaleLock (comp, s);
        for (auto& n : comp.notes) n.sel = false;
        std::sort (comp.notes.begin(), comp.notes.end(), [] (const Note& a, const Note& b) { return a.start < b.start; });
    }

    // alternativas para un acorde (menu de cada tarjeta)
    struct Alt { juce::String label; Chord c; };
    inline std::vector<Alt> chordAlternatives (const Chord& base, const Chord& next, const Settings& s)
    {
        std::vector<Alt> out;
        const auto& g = genres()[(size_t) juce::jlimit (0, (int) genres().size() - 1, s.genre)];
        QualCtx x = qualCtx (s, g); x.altP = 0; x.susP = 0; x.six9P = 0; x.quartalP = 0;
        Rng r (s.seed + 3);
        const int semis = pcOf (base.root - s.key);
        auto mk = [&] (const juce::String& lab, int sm, char q, int sec = -1) { Chord c; c.start = base.start; c.len = base.len; finishChord (c, s.key, sm, q, r, x, sec); out.push_back ({ lab + "   " + c.name (hk::keyUsesFlats (s.key, minorScale (s.scale) ? 1 : 0)), c }); };
        // cambios de calidad sobre la misma fundamental
        const char quals[] = { 'M', 'm', '7', 's', '6', 'h', 'o', 'n', '+', 'q' };
        const char* qn[] = { "maj", "min", "dom", "sus", "6/9", "half-dim", "dim", "min(maj7)", "aug", "quartal" };
        for (int i = 0; i < 10; ++i) mk (juce::String ("Quality: ") + qn[i], semis, quals[i]);
        for (int L = 0; L <= 2; ++L) { QualCtx y = x; y.extLevel = L; Chord c = base; buildQuality (c, base.fam == fMin ? 'm' : base.fam == fDom ? '7' : base.fam == fSus ? 's' : base.fam == fHdim ? 'h' : 'M', r, y); c.roman = base.roman; out.push_back ({ juce::String ("Extensions: ") + (L == 0 ? "7ths" : L == 1 ? "9ths" : "11/13ths") + "   " + c.name (true), c }); }
        // sustituciones funcionales
        const int nx = pcOf (next.root - s.key);
        mk ("Secondary dominant (V7/next)", pcOf (nx + 7), '7', nx);
        mk ("Tritone substitution", pcOf (nx + 1), '7');
        mk ("ii of next", pcOf (nx + 2), next.fam == fMin ? 'h' : 'm');
        mk ("Diminished passing", pcOf (nx - 1), 'o');
        mk ("Chromatic approach", pcOf (nx + 1), next.fam == fMin ? 'm' : 'M');
        mk ("Borrowed iv", 5, 'm');
        mk ("Borrowed bVI", 8, 'M');
        mk ("Borrowed bVII", 10, '7');
        mk ("Neapolitan bII", 1, 'M');
        mk ("Relative (vi / bIII)", minorScale (s.scale) ? 3 : 9, minorScale (s.scale) ? 'M' : 'm');
        mk ("Tonic", 0, minorScale (s.scale) ? 'm' : 'M');
        mk ("Subdominant", 5, minorScale (s.scale) ? 'm' : 'M');
        mk ("Dominant", 7, '7');
        return out;
    }
}
