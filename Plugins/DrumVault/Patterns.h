#pragma once
#include "DrumSynth.h"

// =====================================================================================
//  ZF DRUMVAULT - generador de patrones MIDI. Cada instrumento tiene su propia logica y cada
//  genero un conjunto de perfiles ritmicos; la probabilidad se usa dentro de reglas musicales.
// =====================================================================================
namespace dv
{
    struct Hit { double pos = 0, len = 0.25; int vel = 100; };
    struct Pattern { std::vector<Hit> hits; };

    struct GenSettings
    {
        int genre = 3, bars = 2, beatsPerBar = 4, resolution = 0;     // 0 = 1/16, 1 = 1/32, 2 = 1/16T
        float density = 0.5f, complexity = 0.5f, swing = 0.0f, humanize = 0.2f, velVar = 0.3f, probability = 1.0f,
              syncopation = 0.4f, repetition = 0.6f, variation = 0.3f, intensity = 0.6f;
        double bpm = 140;
    };
    inline const juce::StringArray& resolutions() { static const juce::StringArray s { "1/16", "1/32", "1/16T" }; return s; }

    struct Profile
    {
        std::vector<const char*> kicks;    // 16 pasos por compas de 4/4 ('X' fuerte, 'x' normal, 'o' suave, '.' nada)
        int snare;                         // 0 backbeat 2 y 4, 1 half-time (3), 2 drill, 3 dembow, 4 jazz (2 y 4 + ghost), 5 afro
        float ghost;                       // probabilidad de ghost notes
        int hat;                           // 0 corcheas, 1 semicorcheas, 2 semis con rolls (trap), 3 tresillos, 4 ride de jazz
        float roll;                        // probabilidad de rolls
        float swing;                       // swing sugerido
        std::vector<const char*> percs;    // contrapatrones de percusion
        double bpm;
    };
    inline const Profile& profile (int g)
    {
        static const Profile p[kGenres] = {
            /* Boom Bap */ { { "X.....x..x......", "X......xX.x.....", "X.x.......x...o.", "X......x..x..x..", "X.....X...x.x..." }, 0, 0.35f, 0, 0.0f, 0.55f, { "..x...x...x...x.", "....x.......x..x" }, 90 },
            /* Soul */     { { "X.......x.x.....", "X......x..x.....", "X.....x...x..x.." }, 0, 0.45f, 1, 0.0f, 0.35f, { "x.x.x.x.x.x.x.x.", "...x.......x...." }, 96 },
            /* Jazz */     { { "o.......o.......", "o.....o.........", "o..........o...." }, 4, 0.5f, 4, 0.0f, 0.6f, { "..x...x...x...x." }, 120 },
            /* Trap */     { { "X.....x...x.....", "X......x..x.x...", "X.......X.x.....", "X..x......x....x", "X.....X.....x..." }, 1, 0.1f, 2, 0.5f, 0.05f, { "...x.....x......", ".......x.......x" }, 140 },
            /* Dark Trap */{ { "X.......X.x.....", "X..X......X.....", "X.....X..X......" }, 1, 0.05f, 2, 0.45f, 0.0f, { "......x.......x.", "..x.......x....." }, 145 },
            /* Drill */    { { "X.....x.......x.", "X..x......x...x.", "X.....x...x...x.", "X......x.x....x." }, 2, 0.15f, 3, 0.35f, 0.0f, { "...x..x....x..x.", ".x.....x.x......" }, 142 },
            /* R&B */      { { "X......x.x......", "X.....x..x...x..", "X.......x..x...." }, 0, 0.3f, 1, 0.1f, 0.25f, { "x.xx.x.xx.x.x.xx", "....x.......x..." }, 85 },
            /* New Jazz */ { { "X..x....X.x.....", "X.....x.x..x....", "X....x....x..x.." }, 1, 0.2f, 2, 0.6f, 0.1f, { ".x..x..x..x..x..", "...x...x...x...x" }, 150 },
            /* Afrobeat */ { { "X.....x...x..x..", "X..x...x..x.....", "X......x...x...." }, 5, 0.3f, 1, 0.05f, 0.3f, { "x..x..x...x.x...", "..x...x...x..x.x" }, 105 },
            /* Reggaeton */{ { "X...x...X...x...", "X...x...X...x..x" }, 3, 0.1f, 0, 0.05f, 0.0f, { "...x..x....x..x.", "..x...x...x...x." }, 94 },
            /* Lo-Fi */    { { "X......x..x.....", "X.......x.x.....", "X.....x...x....." }, 0, 0.4f, 0, 0.0f, 0.6f, { "....x.......x...", "..x.....x......." }, 82 },
            /* Acoustic */ { { "X.......X.x.....", "X......x..x.....", "X.x.....x......." }, 0, 0.4f, 1, 0.05f, 0.2f, { "x...x...x...x..." }, 100 },
            /* Electronic */{ { "X...x...X...x...", "X...x...X...x.x.", "X..x..x.X...x..." }, 0, 0.1f, 1, 0.2f, 0.1f, { "..x...x...x...x.", ".x.x.x.x.x.x.x.x" }, 124 },
            /* Industrial */{ { "X..X..X.X..X....", "X.x.X...X.x.X..." }, 0, 0.2f, 1, 0.2f, 0.0f, { "x..x..x..x..x...", "...x...x...x..xx" }, 130 },
            /* Experimental */{ { "X....x.x..X..x..", "X..x.x....x...x.", "X.x....x.x...x.." }, 1, 0.3f, 3, 0.4f, 0.2f, { ".x..x...x.x...x.", "x....x.x....x..x" }, 128 },
            /* Cinematic */{ { "X.......X.......", "X.........X.....", "X...........x..." }, 1, 0.1f, 0, 0.1f, 0.0f, { "x.......x.......", "....x.......x..." }, 100 },
            /* Vintage */  { { "X.......x.x.....", "X..x....x.......", "X.....x.x......." }, 0, 0.2f, 1, 0.05f, 0.15f, { "..x...x...x...x." }, 110 },
            /* Modern */   { { "X.....x...x.....", "X...x...X...x...", "X......x..x.x..." }, 0, 0.15f, 2, 0.3f, 0.05f, { "...x.....x.....x" }, 128 } };
        return p[juce::jlimit (0, kGenres - 1, g)];
    }

    // instrumentos de las 8 ranuras para el generador
    enum Slot { sKick, sSnare, sHat, sClap, sPerc1, sPerc2, sFx, sOpenHat };

    class PatternGen
    {
    public:
        // genera un instrumento teniendo en cuenta lo que ya tocan los demas (para que encajen)
        static Pattern generate (int slot, const GenSettings& S, juce::uint32 seed, const std::array<const Pattern*, 8>& others)
        {
            Rng r (seed * 7 + (juce::uint32) slot * 1013u);
            const auto& P = profile (S.genre);
            const int stepsPerBeat = S.resolution == 1 ? 8 : (S.resolution == 2 ? 6 : 4);
            const int stepsBar = S.beatsPerBar * stepsPerBeat;
            const double stepLen = 1.0 / stepsPerBeat;
            const int bars = juce::jlimit (1, 16, S.bars);
            Pattern out;
            auto occupied = [&] (int which, double pos, double tol) { if (others[(size_t) which] == nullptr) return false; for (auto& h : others[(size_t) which]->hits) if (std::abs (h.pos - pos) < tol) return true; return false; };
            auto vel = [&] (float base) { return juce::jlimit (1, 127, (int) std::lround (base * (0.75f + 0.25f * S.intensity) * 127.0f * (1.0f + r.b() * S.velVar * 0.35f))); };
            auto add = [&] (double pos, float v, double len = 0.2)
            {
                if (r.u() > juce::jlimit (0.2f, 1.0f, S.probability + 0.15f)) return;   // probabilidad general
                out.hits.push_back ({ pos, len, vel (v) });
            };
            // un compas base y despues variaciones por compas
            std::vector<std::vector<std::pair<int, float>>> barSteps ((size_t) bars);
            const int tpl = (int) (r.u() * 1000) % juce::jmax (1, (int) P.kicks.size());
            const float dens = S.density, comp = S.complexity, sync = S.syncopation;
            auto stepOf16 = [&] (int s16) { return (int) std::lround (s16 * stepsPerBeat / 4.0); };
            auto isMain = [&] (int st) { return st % stepsPerBeat == 0; };

            for (int b = 0; b < bars; ++b)
            {
                const bool repeatBar = b > 0 && r.u() < S.repetition;
                if (repeatBar && b % 2 == 1 && ! barSteps[0].empty()) { barSteps[(size_t) b] = barSteps[(size_t) (b % 2 == 1 ? b - 1 : 0)]; }
                else if (repeatBar) { barSteps[(size_t) b] = barSteps[0]; }
                else
                {
                    auto& v = barSteps[(size_t) b];
                    switch (slot)
                    {
                        case sKick:
                        {
                            const char* t = P.kicks[(size_t) ((tpl + (b > 0 && r.u() < S.variation ? 1 + (int) (r.u() * 3) : 0)) % P.kicks.size())];
                            for (int s = 0; s < 16 && s < S.beatsPerBar * 4; ++s)
                            {
                                const char c = t[s];
                                if (c == '.') { if (! isMain (stepOf16 (s)) && r.u() < sync * dens * 0.12f) v.push_back ({ stepOf16 (s), 0.7f }); continue; }
                                if (c != 'X' && r.u() > 0.55f + dens * 0.45f) continue;   // densidad quita golpes secundarios
                                v.push_back ({ stepOf16 (s), c == 'X' ? 1.0f : (c == 'x' ? 0.85f : 0.6f) });
                            }
                            // complejidad: kicks de anticipacion / dobles
                            if (r.u() < comp * 0.6f) { const int s = 1 + 2 * (int) (r.u() * 7); v.push_back ({ stepOf16 (s), 0.75f }); }
                            break;
                        }
                        case sSnare:
                        {
                            const int bpb = S.beatsPerBar;
                            switch (P.snare)
                            {
                                case 1: v.push_back ({ stepOf16 (bpb >= 4 ? 8 : 4), 1.0f }); if (r.u() < comp * 0.5f) v.push_back ({ stepOf16 (bpb >= 4 ? 15 : 11), 0.6f }); break;
                                case 2: { const bool second = (b % 2 == 1); v.push_back ({ stepOf16 (8), 1.0f }); if (second) v.push_back ({ stepOf16 (bpb >= 4 ? 14 : 10), 0.95f }); else if (r.u() < 0.5f) v.push_back ({ stepOf16 (bpb >= 4 ? 13 : 9), 0.85f }); break; }
                                case 3: for (int s : { 3, 6, 11, 14 }) if (s < bpb * 4) v.push_back ({ stepOf16 (s), s == 3 || s == 11 ? 0.95f : 0.85f }); break;
                                case 5: v.push_back ({ stepOf16 (4), 0.9f }); if (bpb >= 4) v.push_back ({ stepOf16 (12), 1.0f }); if (r.u() < 0.6f) v.push_back ({ stepOf16 (bpb >= 4 ? 10 : 6), 0.7f }); break;
                                default: for (int bt = 1; bt < bpb; bt += 2) v.push_back ({ stepOf16 (bt * 4), 1.0f }); break;
                            }
                            // ghost notes: en posiciones debiles cerca de la caja
                            const float gp = P.ghost * (0.4f + comp) * (0.5f + dens);
                            for (int s = 0; s < bpb * 4; ++s) if (s % 4 != 0 && r.u() < gp * 0.22f) v.push_back ({ stepOf16 (s), 0.32f + r.u() * 0.12f });
                            break;
                        }
                        case sHat: case sOpenHat:
                        {
                            if (slot == sOpenHat)
                            {
                                // acentos en contratiempo, transiciones al final del compas
                                for (int bt = 0; bt < S.beatsPerBar; ++bt)
                                    if (r.u() < 0.25f + dens * 0.45f) v.push_back ({ bt * stepsPerBeat + stepsPerBeat / 2, 0.85f });
                                if (r.u() < comp * 0.5f) v.push_back ({ stepsBar - stepsPerBeat / 4, 0.7f });
                                break;
                            }
                            int rate = P.hat;
                            if (rate == 1 && dens < 0.3f) rate = 0;
                            if (rate == 0 && dens > 0.75f) rate = 1;
                            if (rate == 4)   // ride de jazz: negra, negra, tresillo
                            {
                                for (int bt = 0; bt < S.beatsPerBar; ++bt) { v.push_back ({ bt * stepsPerBeat, bt % 2 ? 0.95f : 0.8f }); if (bt % 2 == 1) v.push_back ({ bt * stepsPerBeat + (stepsPerBeat * 2) / 3, 0.6f }); }
                                break;
                            }
                            const int every = rate == 0 ? stepsPerBeat / 2 : (rate == 3 ? 0 : stepsPerBeat / 4);
                            if (rate == 3)
                            {
                                // tresillos (drill): grilla de tresillo con huecos
                                for (int bt = 0; bt < S.beatsPerBar; ++bt) for (int k = 0; k < 3; ++k)
                                    if (k == 0 || r.u() < 0.45f + dens * 0.4f) v.push_back ({ bt * stepsPerBeat + (int) std::lround (k * stepsPerBeat / 3.0), k == 0 ? 0.9f : 0.65f });
                            }
                            else
                                for (int st = 0; st < stepsBar; st += juce::jmax (1, every))
                                {
                                    const bool onBeat = st % stepsPerBeat == 0;
                                    if (! onBeat && r.u() > 0.6f + dens * 0.4f) continue;
                                    v.push_back ({ st, onBeat ? 0.9f : (st % (stepsPerBeat / 2 == 0 ? 1 : stepsPerBeat / 2) == 0 ? 0.72f : 0.55f) });
                                }
                            break;
                        }
                        case sClap:
                        {
                            // capa sobre la caja o acentos propios
                            if (others[sSnare] != nullptr && r.u() < 0.7f)
                            {
                                for (auto& h : others[sSnare]->hits)
                                    if (h.pos >= b * S.beatsPerBar && h.pos < (b + 1) * S.beatsPerBar && h.vel > 90) v.push_back ({ (int) std::lround ((h.pos - b * S.beatsPerBar) * stepsPerBeat), 0.95f });
                            }
                            else for (int bt = 1; bt < S.beatsPerBar; bt += 2) v.push_back ({ bt * stepsPerBeat, 0.95f });
                            if (r.u() < comp * 0.5f && ! v.empty()) { auto d = v.back(); d.first = juce::jmax (0, d.first - juce::jmax (1, stepsPerBeat / 4)); d.second = 0.6f; v.push_back (d); }   // golpe doble
                            break;
                        }
                        case sPerc1: case sPerc2:
                        {
                            const char* t = P.percs[(size_t) ((slot == sPerc2 ? 1 : 0) % P.percs.size())];
                            for (int s = 0; s < 16 && s < S.beatsPerBar * 4; ++s)
                            {
                                const bool on = t[s] == 'x';
                                if (on ? r.u() < 0.55f + dens * 0.4f : r.u() < sync * dens * 0.15f) v.push_back ({ stepOf16 (s), on ? 0.75f : 0.55f });
                            }
                            break;
                        }
                        default:   // FX: impacto al inicio de frase y algun detalle
                        {
                            if (b % 4 == 0 && r.u() < 0.5f + dens * 0.3f) v.push_back ({ 0, 0.9f });
                            if (r.u() < comp * 0.4f) v.push_back ({ stepsBar - stepsPerBeat, 0.7f });
                            break;
                        }
                    }
                }
            }
            // rolls de hats (trap, drill)
            for (int b = 0; b < bars; ++b)
                for (auto [st, v] : barSteps[(size_t) b])
                {
                    const double pos = b * S.beatsPerBar + st * stepLen;
                    double len = slot == sOpenHat ? stepLen * 2 : stepLen * 0.9;
                    add (pos, v, len);
                }
            if (slot == sHat && (P.roll > 0 || S.complexity > 0.6f))
            {
                const float rp = juce::jmax (P.roll, (S.complexity - 0.6f)) * (0.5f + S.complexity);
                for (int b = 0; b < bars; ++b)
                    for (int bt = 0; bt < S.beatsPerBar; ++bt)
                        if (r.u() < rp * 0.3f)
                        {
                            const int kind = (int) (r.u() * 3.0f);   // 0: 1/32, 1: tresillo 1/16, 2: 1/64 corto
                            const double start = b * S.beatsPerBar + bt + (r.u() < 0.5f ? 0.5 : 0.0);
                            const double sub = kind == 0 ? 0.125 : (kind == 1 ? 1.0 / 6.0 : 0.0625);
                            const int n = kind == 2 ? 4 : (kind == 1 ? 3 : 4);
                            out.hits.erase (std::remove_if (out.hits.begin(), out.hits.end(), [&] (const Hit& h) { return h.pos >= start && h.pos < start + 0.5; }), out.hits.end());
                            for (int k = 0; k < n; ++k) out.hits.push_back ({ start + k * sub, sub * 0.8, vel (0.5f + 0.4f * (float) k / n) });
                        }
            }
            // relleno en el ultimo compas
            if (bars >= 2 && slot == sSnare && r.u() < S.complexity * 0.8f)
            {
                const double start = bars * S.beatsPerBar - 1.0;
                for (int k = 0; k < 4; ++k) if (r.u() < 0.7f) out.hits.push_back ({ start + k * 0.25, 0.2, vel (0.5f + 0.12f * k) });
            }
            // encajar: el kick evita pisar la caja; los hats cerrados ceden al abierto; la percusion evita al kick
            out.hits.erase (std::remove_if (out.hits.begin(), out.hits.end(), [&] (const Hit& h)
            {
                if (slot == sKick && occupied (sSnare, h.pos, 0.01) && std::fmod (h.pos, 1.0) > 0.01) return true;
                if (slot == sHat && occupied (sOpenHat, h.pos, 0.01)) return true;
                if ((slot == sPerc1 || slot == sPerc2) && occupied (sKick, h.pos, 0.01) && r.u() < 0.7f) return true;
                return false;
            }), out.hits.end());
            // swing + humanizacion
            const double sw = juce::jlimit (0.0, 1.0, (double) S.swing);
            const double hum = S.humanize * 0.012 * S.bpm / 60.0;   // hasta 12 ms en beats
            for (auto& h : out.hits)
            {
                const double s16 = h.pos * 4.0; const double frac = s16 - std::floor (s16 + 1e-6);
                if (S.resolution != 2 && frac < 0.01 && ((int) std::floor (s16 + 1e-6)) % 2 == 1) h.pos += sw * 0.25 * 0.33;
                if (slot != sKick) h.pos += r.b() * hum;
                h.pos = juce::jmax (0.0, h.pos);
                h.vel = juce::jlimit (1, 127, h.vel + (int) (r.b() * S.humanize * 8));
            }
            std::sort (out.hits.begin(), out.hits.end(), [] (const Hit& a, const Hit& b) { return a.pos < b.pos; });
            // sin duplicados
            out.hits.erase (std::unique (out.hits.begin(), out.hits.end(), [] (const Hit& a, const Hit& b) { return std::abs (a.pos - b.pos) < 0.004; }), out.hits.end());
            return out;
        }
    };
}
