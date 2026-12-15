#pragma once

// Presets de fabrica de OPTO.
// Pensados para pistas que pican alrededor de -6 dBFS.
// Si tu pista entra mas baja, subi PEAK REDUCTION; si entra mas alta, bajalo.
struct OptoPreset
{
    const char* category;
    const char* name;
    float peak;    // 0..100
    float gain;    // dB
    bool  limit;   // false = Compress, true = Limit
    float emph;    // 0..100  enfasis de agudos en el detector
    float speed;   // 0..100  50 = clasico, menos = mas rapido
    float scHpf;   // Hz      filtro del detector (20 = apagado)
    float tube;    // 0..100  color de valvula
    float mix;     // 0..100  paralelo
};

static const OptoPreset optoPresets[] =
{
    // ---------------- INIT ----------------
    { "Init",   "Opto clasico",                 40.f,  3.0f, false,  0.f, 50.f,  20.f, 20.f, 100.f },

    // ---------------- DRUMS ----------------
    { "Drums",  "Kick - Punch",                 38.f,  3.5f, false,  0.f, 42.f,  20.f, 30.f, 100.f },
    { "Drums",  "Kick - Aplastado (Trap)",      62.f,  9.5f, true,   0.f, 20.f,  20.f, 45.f,  70.f },
    { "Drums",  "Snare - Cuerpo",               45.f,  4.5f, false, 10.f, 35.f,  80.f, 35.f, 100.f },
    { "Drums",  "Snare - Crack (Paralelo)",     78.f, 11.0f, true,  30.f, 15.f, 120.f, 55.f,  45.f },
    { "Drums",  "Clap",                         42.f,  4.0f, false, 15.f, 25.f, 150.f, 30.f, 100.f },
    { "Drums",  "Hi-Hat - Control",             30.f,  2.0f, false, 40.f, 10.f, 300.f, 10.f, 100.f },
    { "Drums",  "Hi-Hat - Suave",               24.f,  1.5f, false, 60.f, 20.f, 300.f,  5.f,  80.f },
    { "Drums",  "Toms",                         40.f,  4.0f, false,  0.f, 40.f,  60.f, 30.f, 100.f },
    { "Drums",  "Overheads",                    28.f,  2.5f, false, 20.f, 55.f, 150.f, 20.f, 100.f },
    { "Drums",  "Room - Destruido",             88.f, 14.0f, true,   0.f, 20.f, 100.f, 70.f,  35.f },
    { "Drums",  "Percusion",                    35.f,  3.0f, false, 20.f, 25.f, 150.f, 20.f, 100.f },
    { "Drums",  "808 - Sostener",               45.f,  4.0f, false,  0.f, 55.f,  20.f, 50.f, 100.f },
    { "Drums",  "Drum Bus - Glue",              25.f,  2.0f, false,  0.f, 60.f,  90.f, 25.f, 100.f },

    // ---------------- VOCES ----------------
    { "Voces",  "Voz Pop - Lead",               50.f,  5.0f, false, 35.f, 50.f, 100.f, 25.f, 100.f },
    { "Voces",  "Voz Trap - Lead",              60.f,  6.5f, false, 30.f, 35.f, 120.f, 35.f, 100.f },
    { "Voces",  "Voz Reggaeton - Lead",         55.f,  6.0f, false, 40.f, 40.f, 110.f, 30.f, 100.f },
    { "Voces",  "Voz R&B - Suave",              42.f,  4.0f, false, 45.f, 65.f,  90.f, 30.f, 100.f },
    { "Voces",  "Voz Rap - Al frente",          65.f,  9.5f, true,  25.f, 30.f, 120.f, 40.f, 100.f },
    { "Voces",  "Voz Rock",                     70.f, 11.0f, true,  20.f, 40.f, 100.f, 55.f, 100.f },
    { "Voces",  "Coros / Backs",                55.f,  5.0f, false, 55.f, 60.f, 150.f, 20.f, 100.f },
    { "Voces",  "Adlibs - Aplastados",          80.f, 13.5f, true,  30.f, 20.f, 200.f, 60.f, 100.f },
    { "Voces",  "Voz - Paralelo",               85.f, 12.0f, true,  30.f, 30.f, 100.f, 40.f,  40.f },
};

static constexpr int numOptoPresets = (int) (sizeof (optoPresets) / sizeof (optoPresets[0]));
