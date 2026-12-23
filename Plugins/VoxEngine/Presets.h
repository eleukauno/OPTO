// Presets de fabrica: cada uno lo arma el mismo asistente a partir de una descripcion
// (asi los presets y el boton GENERATE hablan el mismo idioma). Se ajustan a mano algunos valores.
#include "Brain.h"

void VoxEngineProcessor::buildPresets()
{
    struct P { const char* cat; const char* name; const char* prompt; int intensity; std::initializer_list<std::pair<const char*, float>> tweak; };
    const P list[] = {
        // TRAP
        { "TRAP", "Trap Lead Vocal",        "bright aggressive upfront trap vocal", 1, {} },
        { "TRAP", "Trap Hook Wide",         "trap hook ancho doblado con aire", 1, { { "mMix", 40 } } },
        { "TRAP", "Trap Crispy Air",        "trap muy brillante con mucho aire y presencia", 1, {} },
        { "TRAP", "Trap Hard Comp",         "trap comprimido agresivo en la cara", 2, {} },
        { "TRAP", "Trap Smooth",            "trap suave calido", 0, {} },
        { "TRAP", "Trap Saturated",         "trap saturado sucio agresivo", 2, {} },
        { "TRAP", "Trap Slapback",          "trap seco con slapback", 1, {} },
        { "TRAP", "Trap Ping Pong",         "trap brillante con delay ping pong", 1, { { "dMix", 45 } } },
        { "TRAP", "Trap Octave Thick",      "trap grueso con octava abajo", 1, {} },
        { "TRAP", "Trap Subtle Polish",     "trap natural pulido", 0, {} },
        // DARK TRAP
        { "DARK TRAP", "Dark Trap Lead",    "dark trap vocal oscuro con cuerpo", 1, {} },
        { "DARK TRAP", "Dark Trap Haunted", "dark trap atmosferico con mucho reverb hall", 1, {} },
        { "DARK TRAP", "Dark Trap Distorted","dark trap distorsionado sucio", 2, {} },
        { "DARK TRAP", "Dark Trap Sub Octave","dark trap profundo con octava", 2, { { "mOctMix", 30 } } },
        { "DARK TRAP", "Dark Trap Tape Echo","dark trap con eco de cinta", 1, { { "dMode", 0 }, { "dFb", 50 } } },
        { "DARK TRAP", "Dark Trap Whisper", "dark trap intimo seco susurro", 0, {} },
        { "DARK TRAP", "Dark Trap Wide Doom","dark trap ancho oscuro doblado", 1, {} },
        { "DARK TRAP", "Dark Trap Cold",    "dark trap frio brillante comprimido", 1, { { "eTilt", 1 } } },
        { "DARK TRAP", "Dark Trap Cathedral","dark trap catedral lejano", 1, { { "rDecay", 4.0f } } },
        { "DARK TRAP", "Dark Trap Raw",     "dark trap crudo natural sin reverb", 0, {} },
        // DRILL
        { "DRILL", "Drill Punch",           "punchy saturated drill vocal", 1, {} },
        { "DRILL", "Drill UK Dry",          "drill seco al frente", 1, {} },
        { "DRILL", "Drill Aggressive",      "drill muy agresivo comprimido", 2, {} },
        { "DRILL", "Drill Gritty",          "drill sucio con distorsion", 2, { { "gSat", 70 } } },
        { "DRILL", "Drill Room",            "drill con room corto", 1, {} },
        { "DRILL", "Drill Doubled",         "drill doblado ancho", 1, {} },
        { "DRILL", "Drill Clean",           "drill limpio natural", 0, {} },
        { "DRILL", "Drill Dark",            "drill oscuro grave", 1, {} },
        { "DRILL", "Drill Radio",           "drill radio comprimido", 1, {} },
        { "DRILL", "Drill Echo Tail",       "drill con delay de cola", 1, { { "dFb", 40 } } },
        // R&B
        { "R&B", "RnB Silk",                "clean airy r&b vocal sedoso", 1, {} },
        { "R&B", "RnB Warm Intimate",       "r&b calido intimo suave", 0, {} },
        { "R&B", "RnB Wide Chorus",         "r&b ancho con chorus", 1, {} },
        { "R&B", "RnB Lush Hall",           "r&b atmosferico hall", 1, {} },
        { "R&B", "RnB Bright Pop",          "r&b brillante con aire", 1, {} },
        { "R&B", "RnB Neo Soul Tape",       "neo soul tape calido saturado", 1, {} },
        { "R&B", "RnB Whisper Close",       "r&b susurro seco cerca", 0, {} },
        { "R&B", "RnB Slow Jam",            "r&b oscuro suave con reverb", 1, {} },
        { "R&B", "RnB Glossy",              "r&b muy brillante comprimido", 2, {} },
        { "R&B", "RnB Natural",             "r&b natural transparente", 0, {} },
        // BOOM BAP
        { "BOOM BAP", "Boom Bap Classic",   "boom bap clasico con cuerpo", 1, {} },
        { "BOOM BAP", "Boom Bap Dusty",     "boom bap sucio lofi saturado", 1, {} },
        { "BOOM BAP", "Boom Bap Dry Rap",   "boom bap seco al frente", 1, {} },
        { "BOOM BAP", "Boom Bap Room",      "boom bap con room", 1, { { "sAmt", 22 } } },
        { "BOOM BAP", "Boom Bap Radio",     "boom bap radio telefono", 1, {} },
        { "BOOM BAP", "Boom Bap Warm",      "boom bap calido analogico", 0, {} },
        { "BOOM BAP", "Boom Bap Punch",     "boom bap agresivo punchy", 2, {} },
        { "BOOM BAP", "Boom Bap Doubled",   "boom bap doblado", 1, {} },
        { "BOOM BAP", "Boom Bap Slap",      "boom bap slapback", 1, {} },
        { "BOOM BAP", "Boom Bap Natural",   "boom bap natural", 0, {} },
        // MELODIC RAP
        { "MELODIC RAP", "Melodic Rap Lead","dark melodic rap vocal", 1, {} },
        { "MELODIC RAP", "Melodic Wide Dream","melodico atmosferico ancho sueño", 1, {} },
        { "MELODIC RAP", "Melodic Bright",  "melodico brillante con aire", 1, {} },
        { "MELODIC RAP", "Melodic Ping Pong","melodico con delay ping pong", 1, {} },
        { "MELODIC RAP", "Melodic Hall",    "melodico hall grande", 1, { { "rDecay", 3.0f } } },
        { "MELODIC RAP", "Melodic Warm",    "melodico calido suave", 0, {} },
        { "MELODIC RAP", "Melodic Octave",  "melodico con octava arriba", 1, { { "mOct", 2 }, { "mOctMix", 20 } } },
        { "MELODIC RAP", "Melodic Aggressive","melodico agresivo comprimido", 2, {} },
        { "MELODIC RAP", "Melodic Tape",    "melodico con eco de cinta saturado", 1, {} },
        { "MELODIC RAP", "Melodic Natural", "melodico natural", 0, {} },
        // REGGAETON
        { "REGGAETON", "Reggaeton Lead",    "reggaeton brillante al frente", 1, {} },
        { "REGGAETON", "Reggaeton Perreo",  "perreo agresivo comprimido", 2, {} },
        { "REGGAETON", "Reggaeton Smooth",  "reggaeton suave calido", 0, {} },
        { "REGGAETON", "Reggaeton Wide Hook","reggaeton hook ancho doblado", 1, {} },
        { "REGGAETON", "Reggaeton Echo",    "reggaeton con delay ping pong", 1, { { "dMix", 45 } } },
        { "REGGAETON", "Reggaeton Air",     "reggaeton con mucho aire", 1, {} },
        { "REGGAETON", "Reggaeton Dark",    "reggaeton oscuro", 1, {} },
        { "REGGAETON", "Reggaeton Radio",   "reggaeton radio", 1, {} },
        { "REGGAETON", "Reggaeton Saturated","reggaeton saturado", 2, {} },
        { "REGGAETON", "Reggaeton Natural", "reggaeton natural", 0, {} },
        // AFROBEAT
        { "AFROBEAT", "Afro Lead",          "afrobeat calido con aire", 1, {} },
        { "AFROBEAT", "Afro Wide",          "afro ancho con chorus", 1, {} },
        { "AFROBEAT", "Afro Echo",          "afro con delay ping pong", 1, {} },
        { "AFROBEAT", "Afro Bright",        "afro brillante", 1, {} },
        { "AFROBEAT", "Afro Room",          "afro con room", 1, {} },
        { "AFROBEAT", "Afro Smooth",        "afro suave intimo", 0, {} },
        { "AFROBEAT", "Afro Punchy",        "afro punchy comprimido", 2, {} },
        { "AFROBEAT", "Afro Tape",          "afro con cinta saturado", 1, {} },
        { "AFROBEAT", "Afro Dreamy",        "afro atmosferico sueño", 1, {} },
        { "AFROBEAT", "Afro Natural",       "afro natural", 0, {} },
        // POP
        { "POP", "Pop Radio Lead",          "radio-style compressed pop vocal", 1, {} },
        { "POP", "Pop Shiny",               "pop muy brillante con aire", 1, {} },
        { "POP", "Pop Ballad Hall",         "pop balada hall", 1, { { "rDecay", 2.6f } } },
        { "POP", "Pop Wide Doubles",        "pop ancho doblado", 1, {} },
        { "POP", "Pop Intimate",            "pop intimo calido seco", 0, {} },
        { "POP", "Pop Glossy Hard",         "pop comprimido agresivo brillante", 2, {} },
        { "POP", "Pop Plate",               "pop con plate", 1, {} },
        { "POP", "Pop Echo",                "pop con delay", 1, {} },
        { "POP", "Pop Warm",                "pop calido", 0, {} },
        { "POP", "Pop Natural",             "pop natural transparente", 0, {} },
        // AD-LIBS
        { "AD-LIBS", "Adlib Wide Echo",     "adlib ancho con delay ping pong", 1, {} },
        { "AD-LIBS", "Adlib Radio",         "adlib radio telefono", 1, {} },
        { "AD-LIBS", "Adlib Octave Up",     "adlib con octava arriba", 1, { { "mOct", 2 }, { "mOctMix", 35 } } },
        { "AD-LIBS", "Adlib Dark Down",     "adlib oscuro con octava", 1, { { "mOct", 1 }, { "mOctMix", 35 } } },
        { "AD-LIBS", "Adlib Distorted",     "adlib distorsionado", 2, {} },
        { "AD-LIBS", "Adlib Hall Far",      "adlib hall lejano atmosferico", 1, {} },
        { "AD-LIBS", "Adlib Chorus",        "adlib chorus ancho", 1, {} },
        { "AD-LIBS", "Adlib Tape Echo",     "adlib eco de cinta", 1, { { "dMode", 0 } } },
        { "AD-LIBS", "Adlib Crispy",        "adlib brillante agresivo", 2, {} },
        { "AD-LIBS", "Adlib Subtle",        "adlib suave", 0, {} },
        // BACKGROUND VOCALS
        { "BACKGROUND VOCALS", "BGV Wide Atmos","wide atmospheric backing vocals", 1, {} },
        { "BACKGROUND VOCALS", "BGV Choir Hall","coros hall grande ancho", 1, {} },
        { "BACKGROUND VOCALS", "BGV Airy Stack","coros con mucho aire", 1, {} },
        { "BACKGROUND VOCALS", "BGV Dark Pad","coros oscuros atmosfericos", 1, {} },
        { "BACKGROUND VOCALS", "BGV Doubled", "coros doblados", 1, { { "mMode", 1 } } },
        { "BACKGROUND VOCALS", "BGV Tight",   "coros secos comprimidos", 1, {} },
        { "BACKGROUND VOCALS", "BGV Warm",    "coros calidos suaves", 0, {} },
        { "BACKGROUND VOCALS", "BGV Octaves", "coros con octavas", 1, { { "mOct", 3 }, { "mOctMix", 25 } } },
        { "BACKGROUND VOCALS", "BGV Echo Wash","coros con delay y reverb", 1, {} },
        { "BACKGROUND VOCALS", "BGV Subtle",  "coros naturales", 0, {} },
        // CLEAN VOCALS
        { "CLEAN VOCALS", "Clean Natural",  "natural, transparent vocal processing", 0, {} },
        { "CLEAN VOCALS", "Clean Warm",     "clean calido suave", 0, {} },
        { "CLEAN VOCALS", "Clean Bright",   "clean brillante con aire", 0, {} },
        { "CLEAN VOCALS", "Clean Podcast",  "podcast limpio con reduccion de ruido", 1, {} },
        { "CLEAN VOCALS", "Clean Room",     "clean con room", 0, {} },
        { "CLEAN VOCALS", "Clean Plate",    "clean con plate", 0, {} },
        { "CLEAN VOCALS", "Clean Controlled","clean comprimido parejo", 1, {} },
        { "CLEAN VOCALS", "Clean Body",     "clean con cuerpo", 0, {} },
        { "CLEAN VOCALS", "Clean Dry",      "clean seco", 0, {} },
        { "CLEAN VOCALS", "Clean Polish",   "clean pulido presente", 1, {} },
    };
    for (auto& e : list)
    {
        auto r = vxb::generate (e.prompt, e.intensity, nullptr);
        for (auto& kv : e.tweak) r.p[kv.first] = kv.second;
        r.p["intensity"] = (float) e.intensity;
        zf::FactoryPreset pr; pr.category = e.cat; pr.name = e.name;
        for (auto& kv : r.p) pr.values.push_back ({ kv.first, kv.second });
        factory.push_back (pr);
    }
}
