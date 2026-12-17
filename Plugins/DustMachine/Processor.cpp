#include "Processor.h"
#include "Editor.h"

using namespace zf;

// Perfiles de conversor ficticios (cada uno con su respuesta y su suciedad)
const juce::StringArray DustMachineProcessor::dacNames { "CLEAN", "MK-12", "S-26", "CRUNCH-8", "TOY-4", "VHS" };
const juce::StringArray DustMachineProcessor::pfModes  { "LOOPER", "STUTTER", "SCATTER", "REVERSE", "TAPE STOP", "PITCH DROP", "GATE", "FREEZE" };
const juce::StringArray DustMachineProcessor::divisions { "1/1", "1/2", "1/4", "1/8", "1/8T", "1/16", "1/16T", "1/32" };
static const float dmDivBeats[] = { 4.0f, 2.0f, 1.0f, 0.5f, 1.0f / 3.0f, 0.25f, 1.0f / 6.0f, 0.125f };

struct DacProfile { float recon, sat, hiCut, noise, instab; };
//                                recon  sat   hiCut   noise  inestabilidad
static const DacProfile dacs[] = { { 1.0f, 0.00f, 20000, 0.000f, 0.000f },   // CLEAN: reconstruccion completa, neutro
                                   { 0.7f, 0.25f, 13000, 0.002f, 0.002f },   // MK-12: 12 bits tibio, grave gordo
                                   { 0.9f, 0.15f,  9500, 0.004f, 0.001f },   // S-26: opaco y suave
                                   { 0.0f, 0.40f, 20000, 0.003f, 0.004f },   // CRUNCH-8: sin filtro, escalones y aliasing
                                   { 0.0f, 0.10f, 20000, 0.008f, 0.010f },   // TOY-4: brillante y roto
                                   { 0.8f, 0.30f,  6500, 0.010f, 0.020f } }; // VHS: oscuro, ruidoso, inestable

// ================================================================= presets
std::vector<FactoryPreset> DustMachineProcessor::factoryList()
{
    using V = std::vector<std::pair<juce::String, float>>;
    std::vector<FactoryPreset> f;
    auto add = [&f] (const char* cat, const char* name, V v) { f.push_back ({ cat, name, std::move (v) }); };
    const V exp { { "mode", 1 } };
    auto join = [] (V a, const V& b) { a.insert (a.end(), b.begin(), b.end()); return a; };

    // ---- los del documento
    add ("Degradation", "DIRTY BOOMBAP",   { { "aBits", 12 }, { "aRate", 26000 }, { "aDac", 1 }, { "aAlias", 45 }, { "drive", 8 }, { "sat", 40 }, { "crackle", 35 }, { "hiss", 15 }, { "postType", 1 }, { "postCut", 9000 }, { "trAttack", -20 } });
    add ("Degradation", "SOUL DEGRADATION",{ { "aBits", 13 }, { "aRate", 24000 }, { "aDac", 2 }, { "wow", 30 }, { "flutter", 25 }, { "sat", 30 }, { "postType", 1 }, { "postCut", 6500 }, { "crackle", 20 }, { "rvMix", 15 }, { "rvDecay", 45 } });
    add ("Degradation", "MEMPHIS TAPE",    { { "aBits", 10 }, { "aRate", 18000 }, { "aDac", 5 }, { "wow", 40 }, { "hiss", 40 }, { "tapeComp", 70 }, { "sat", 45 }, { "drive", 10 }, { "lowF", 4 }, { "highF", -5 }, { "pfOn", 1 }, { "pfMode", 5 }, { "pfPitch", -5 }, { "pfProb", 15 } });
    add ("Degradation", "WESTSIDE DUST",   { { "aBits", 8 }, { "aRate", 16000 }, { "aDac", 3 }, { "aAlias", 90 }, { "aQuant", 40 }, { "drive", 14 }, { "sat", 60 }, { "dIn", 6 } });
    add ("Degradation", "DARK R&B",        { { "aBits", 14 }, { "aRate", 30000 }, { "aDac", 2 }, { "stDeg", 50 }, { "chMix", 30 }, { "chDepth", 50 }, { "rvMix", 30 }, { "rvDecay", 65 }, { "postType", 1 }, { "postCut", 7000 }, { "width", 140 } });
    add ("Experimental", "TRAP GLITCH",    join (exp, { { "pfOn", 1 }, { "pfMode", 2 }, { "pfDiv", 5 }, { "pfProb", 45 }, { "aBits", 12 }, { "aRate", 30000 }, { "pfPitch", -7 } }));
    add ("Degradation", "VINTAGE KEYS",    { { "aBits", 12 }, { "aRate", 22050 }, { "aDac", 1 }, { "wow", 15 }, { "flutter", 15 }, { "sat", 25 }, { "chMix", 25 }, { "chDepth", 35 }, { "postType", 1 }, { "postCut", 8500 } });
    add ("Degradation", "DUSTY DRUMS",     { { "aBits", 12 }, { "aRate", 26000 }, { "aDac", 1 }, { "trAttack", -35 }, { "trSustain", 20 }, { "sat", 45 }, { "tapeComp", 55 }, { "crackle", 25 }, { "postType", 1 }, { "postCut", 10000 } });
    add ("Degradation", "OLD SAMPLER",     { { "aBits", 12 }, { "aRate", 26040 }, { "aDac", 1 }, { "aAlias", 35 }, { "bOn", 1 }, { "bBits", 16 }, { "bRate", 32000 }, { "bDac", 2 }, { "route", 0 }, { "sat", 20 } });
    add ("Degradation", "BROKEN CASSETTE", { { "aBits", 14 }, { "aRate", 30000 }, { "aDac", 5 }, { "wow", 70 }, { "flutter", 60 }, { "hiss", 50 }, { "sat", 50 }, { "stDeg", 60 }, { "drift", 50 }, { "highF", -6 } });
    add ("Experimental", "DARK TEXTURES",  join (exp, { { "grOn", 1 }, { "grSize", 220 }, { "grDens", 14 }, { "grRand", 40 }, { "grMix", 50 }, { "rsnMix", 35 }, { "rsnFreq", 110 }, { "rsnFb", 80 }, { "rvMix", 45 }, { "rvDecay", 80 }, { "postType", 1 }, { "postCut", 3500 }, { "aBits", 10 } }));
    add ("Degradation", "VHS MEMORY",      { { "aBits", 12 }, { "aRate", 20000 }, { "aDac", 5 }, { "wow", 35 }, { "drift", 60 }, { "hiss", 45 }, { "highF", -8 }, { "stDeg", 40 }, { "chMix", 20 } });
    // ---- degradacion
    add ("Degradation", "Sutil Calido",    { { "aBits", 16 }, { "aRate", 36000 }, { "aDac", 1 }, { "sat", 20 }, { "mix", 70 } });
    add ("Degradation", "Dos Generaciones",{ { "aBits", 12 }, { "aRate", 24000 }, { "gens", 2 }, { "aDac", 1 } });
    add ("Degradation", "Cuatro Generaciones", { { "aBits", 12 }, { "aRate", 22050 }, { "gens", 4 }, { "aDac", 2 }, { "sat", 25 } });
    add ("Degradation", "12 + 8 En Serie", { { "aBits", 12 }, { "aRate", 22050 }, { "aDac", 1 }, { "bOn", 1 }, { "bBits", 8 }, { "bRate", 11025 }, { "bDac", 3 }, { "bQuant", 50 }, { "bNoise", 30 }, { "route", 0 }, { "bMix", 60 } });
    add ("Degradation", "Paralelo Sucio",  { { "aBits", 14 }, { "aRate", 30000 }, { "bOn", 1 }, { "bBits", 6 }, { "bRate", 8000 }, { "bDac", 3 }, { "route", 1 }, { "balance", -30 } });
    add ("Degradation", "Mid Limpio Side Roto", { { "aBits", 16 }, { "aRate", 44100 }, { "bOn", 1 }, { "bBits", 6 }, { "bRate", 9000 }, { "bDac", 4 }, { "route", 2 } });
    add ("Degradation", "8 Bit Juego",     { { "aBits", 8 }, { "aRate", 11025 }, { "aDac", 3 }, { "aAlias", 100 } });
    add ("Degradation", "Telefono Roto",   { { "aBits", 8 }, { "aRate", 8000 }, { "aDac", 4 }, { "preType", 3 }, { "preCut", 1500 }, { "preRes", 30 }, { "sat", 50 }, { "outGain", 7 } });
    add ("Degradation", "Destruccion 4 Bit", { { "aBits", 4 }, { "aRate", 6000 }, { "aDac", 4 }, { "aQuant", 80 }, { "aJit", 60 }, { "drive", 16 }, { "limiter", 1 } });
    add ("Degradation", "Vinilo 45",       { { "aBits", 16 }, { "aRate", 40000 }, { "crackle", 60 }, { "hiss", 20 }, { "wow", 10 }, { "lowF", 2 }, { "highF", -3 } });
    add ("Degradation", "Mono Viejo",      { { "aBits", 12 }, { "aRate", 22050 }, { "mono", 100 }, { "postType", 3 }, { "postCut", 2000 }, { "crackle", 30 }, { "outGain", 8 } });
    add ("Degradation", "Bajo Gordo",      { { "aBits", 12 }, { "aRate", 16000 }, { "aDac", 1 }, { "sat", 55 }, { "drive", 10 }, { "lowF", 5 }, { "tapeComp", 50 }, { "mono", 60 } });
    add ("Degradation", "Voz De Archivo",  { { "aBits", 11 }, { "aRate", 16000 }, { "aDac", 2 }, { "preType", 2 }, { "preCut", 250 }, { "hiss", 30 }, { "crackle", 20 }, { "rvMix", 15 } });
    // ---- experimental
    add ("Experimental", "Beat Repeat 1/8", join (exp, { { "pfOn", 1 }, { "pfMode", 1 }, { "pfDiv", 3 }, { "pfProb", 50 }, { "pfRepLen", 50 } }));
    add ("Experimental", "Looper 1 Compas",join (exp, { { "pfOn", 1 }, { "pfMode", 0 }, { "pfDiv", 0 }, { "pfFb", 90 } }));
    add ("Experimental", "Micro Chop",     join (exp, { { "pfOn", 1 }, { "pfMode", 1 }, { "pfDiv", 7 }, { "pfProb", 60 }, { "pfRepLen", 25 }, { "pfRand", 60 } }));
    add ("Experimental", "Reversa Al Azar",join (exp, { { "pfOn", 1 }, { "pfMode", 3 }, { "pfDiv", 2 }, { "pfProb", 45 } }));
    add ("Experimental", "Tape Stop Final",join (exp, { { "pfOn", 1 }, { "pfMode", 4 }, { "pfDiv", 1 }, { "pfProb", 35 } }));
    add ("Experimental", "Pitch Drop Trap",join (exp, { { "pfOn", 1 }, { "pfMode", 5 }, { "pfDiv", 2 }, { "pfProb", 40 }, { "pfPitch", -12 } }));
    add ("Experimental", "Gate Slicer",    join (exp, { { "pfOn", 1 }, { "pfMode", 6 }, { "pfDiv", 3 }, { "pfGate", 45 }, { "pfRand", 30 } }));
    add ("Experimental", "Freeze Textura", join (exp, { { "pfOn", 1 }, { "pfMode", 7 }, { "pfRepLen", 30 }, { "rvMix", 40 }, { "rvDecay", 75 } }));
    add ("Experimental", "Granos Rotos",   join (exp, { { "grOn", 1 }, { "grSize", 60 }, { "grDens", 30 }, { "grRand", 70 }, { "grRev", 40 }, { "grMix", 60 }, { "aBits", 10 }, { "aRate", 18000 } }));
    add ("Experimental", "Time Stretch Lento", join (exp, { { "grOn", 1 }, { "grSize", 180 }, { "grDens", 18 }, { "grSpeed", 40 }, { "grMix", 80 } }));
    add ("Experimental", "Melodia En Pedazos", join (exp, { { "grOn", 1 }, { "grSize", 90 }, { "grDens", 12 }, { "grPos", 1200 }, { "grRand", 90 }, { "grPitch", 0 }, { "grMix", 70 }, { "pfOn", 1 }, { "pfMode", 2 }, { "pfProb", 30 } }));
    add ("Experimental", "Octava Granular",join (exp, { { "grOn", 1 }, { "grPitch", 12 }, { "grSize", 120 }, { "grDens", 20 }, { "grMix", 40 }, { "rvMix", 35 } }));
    add ("Experimental", "Eco Oscuro Roto",join (exp, { { "dlMix", 45 }, { "dlTime", 375 }, { "dlFb", 65 }, { "dlTone", 2500 }, { "pfOn", 1 }, { "pfMode", 2 }, { "pfProb", 25 }, { "aBits", 10 } }));
    add ("Experimental", "Resonador Metalico", join (exp, { { "rsnMix", 55 }, { "rsnFreq", 220 }, { "rsnFb", 90 }, { "aBits", 8 }, { "aRate", 16000 } }));
    add ("Experimental", "Caos Total",     join (exp, { { "pfOn", 1 }, { "pfMode", 2 }, { "pfDiv", 7 }, { "pfProb", 75 }, { "pfRand", 100 }, { "grOn", 1 }, { "grMix", 40 }, { "grRand", 100 }, { "aBits", 6 }, { "aRate", 9000 }, { "drive", 14 }, { "limiter", 1 } }));
    // ---- 20 mas (v1.1)
    add ("Degradation", "LOFI PIANO ROOM",   { { "aBits", 12 }, { "aRate", 22050 }, { "aDac", 2 }, { "wow", 25 }, { "flutter", 15 }, { "hiss", 20 }, { "rvMix", 25 }, { "rvDecay", 50 }, { "postType", 1 }, { "postCut", 6500 } });
    add ("Degradation", "JAZZ SAMPLE 45",    { { "aBits", 12 }, { "aRate", 26040 }, { "aDac", 1 }, { "crackle", 45 }, { "hiss", 15 }, { "sat", 30 }, { "lowF", 2 }, { "highF", -4 } });
    add ("Degradation", "GOLDEN ERA DRUMS",  { { "aBits", 12 }, { "aRate", 26040 }, { "aDac", 1 }, { "aAlias", 55 }, { "sat", 40 }, { "tapeComp", 45 }, { "trAttack", 15 }, { "postType", 1 }, { "postCut", 11000 } });
    add ("Degradation", "DETROIT DUST",      { { "aBits", 12 }, { "aRate", 24000 }, { "aDac", 1 }, { "wow", 10 }, { "flutter", 10 }, { "sat", 35 }, { "crackle", 25 }, { "trAttack", -15 }, { "mono", 30 } });
    add ("Degradation", "CHOPPED SOUL",      { { "aBits", 13 }, { "aRate", 22050 }, { "aDac", 2 }, { "wow", 20 }, { "sat", 30 }, { "postType", 1 }, { "postCut", 5500 }, { "crackle", 30 } });
    add ("Degradation", "DARK DRILL KEYS",   { { "aBits", 14 }, { "aRate", 32000 }, { "aDac", 2 }, { "stDeg", 35 }, { "rvMix", 25 }, { "rvDecay", 70 }, { "postType", 1 }, { "postCut", 5000 }, { "highF", -3 } });
    add ("Degradation", "PHONK CASSETTE",    { { "aBits", 10 }, { "aRate", 18000 }, { "aDac", 5 }, { "wow", 45 }, { "hiss", 40 }, { "sat", 55 }, { "drive", 12 }, { "highF", -6 }, { "lowF", 3 } });
    add ("Degradation", "RADIO DE AUTO",     { { "aBits", 11 }, { "aRate", 16000 }, { "aDac", 2 }, { "preType", 3 }, { "preCut", 1800 }, { "preRes", 25 }, { "hiss", 30 }, { "sat", 40 }, { "outGain", 5 } });
    add ("Degradation", "WALKMAN",           { { "aBits", 14 }, { "aRate", 30000 }, { "aDac", 5 }, { "wow", 35 }, { "flutter", 40 }, { "hiss", 35 }, { "highF", -5 }, { "stDeg", 30 } });
    add ("Degradation", "BAJO SAMPLEADO",    { { "aBits", 12 }, { "aRate", 12000 }, { "aDac", 1 }, { "sat", 45 }, { "lowF", 4 }, { "mono", 80 }, { "noiseKill", 1 } });
    add ("Degradation", "VOZ GUARDADA EN DISCO", { { "aBits", 12 }, { "aRate", 20000 }, { "aDac", 2 }, { "preType", 2 }, { "preCut", 200 }, { "crackle", 35 }, { "hiss", 20 }, { "rvMix", 15 } });
    add ("Degradation", "LIMPIO PERO VIEJO", { { "aBits", 16 }, { "aRate", 40000 }, { "aDac", 1 }, { "sat", 20 }, { "noiseKill", 1 }, { "mix", 80 } });
    add ("Experimental", "SOUL FLIP 1/4",    { { "mode", 1 }, { "pfOn", 1 }, { "pfMode", 2 }, { "pfDiv", 2 }, { "pfProb", 30 }, { "aBits", 12 }, { "aRate", 24000 }, { "crackle", 25 } });
    add ("Experimental", "STUTTER DE CINTA", { { "mode", 1 }, { "pfOn", 1 }, { "pfMode", 1 }, { "pfDiv", 5 }, { "pfProb", 35 }, { "wow", 35 }, { "hiss", 25 } });
    add ("Experimental", "BREAK EN REVERSA", { { "mode", 1 }, { "pfOn", 1 }, { "pfMode", 3 }, { "pfDiv", 3 }, { "pfProb", 40 }, { "aBits", 12 }, { "aRate", 26000 } });
    add ("Experimental", "PITCH DROP MEMPHIS", { { "mode", 1 }, { "pfOn", 1 }, { "pfMode", 5 }, { "pfDiv", 1 }, { "pfProb", 30 }, { "pfPitch", -7 }, { "aDac", 5 }, { "hiss", 30 } });
    add ("Experimental", "GRANOS DE VINILO", { { "mode", 1 }, { "grOn", 1 }, { "grSize", 140 }, { "grDens", 16 }, { "grRand", 35 }, { "grMix", 45 }, { "crackle", 45 } });
    add ("Experimental", "TEXTURA DE PIANO ROTO", { { "mode", 1 }, { "grOn", 1 }, { "grSize", 300 }, { "grDens", 12 }, { "grSpeed", 50 }, { "grMix", 60 }, { "rvMix", 35 }, { "rvDecay", 75 }, { "aBits", 10 } });
    add ("Experimental", "GATE DUSTY 1/16",  { { "mode", 1 }, { "pfOn", 1 }, { "pfMode", 6 }, { "pfDiv", 5 }, { "pfGate", 55 }, { "aBits", 12 }, { "aRate", 22050 }, { "sat", 30 } });
    add ("Experimental", "ECO DE OTRA EPOCA",{ { "mode", 1 }, { "dlMix", 35 }, { "dlTime", 500 }, { "dlFb", 55 }, { "dlTone", 2200 }, { "wow", 30 }, { "aBits", 11 }, { "aRate", 18000 } });
    return f;
}

// ================================================================= parametros
Layout DustMachineProcessor::layout()
{
    Layout l;
    juce::StringArray presetNames;
    for (auto& p : factoryList()) presetNames.add (p.name);

    // ---- master
    l.add (pChoice ("mode",    "Mode",        { "DEGRADATION", "EXPERIMENTAL" }, 0));
    l.add (pBool  ("bypass",   "Bypass",      false));
    l.add (pFloat ("inGain",   "Input",       { -24.0f, 24.0f, 0.1f }, 0.0f, "dB"));
    l.add (pFloat ("outGain",  "Output",      { -24.0f, 24.0f, 0.1f }, 0.0f, "dB"));
    l.add (pFloat ("mix",      "Global Mix",  { 0.0f, 100.0f, 1.0f }, 100.0f, "%", 0));
    l.add (pBool  ("limiter",  "Limiter",     true));
    l.add (pChoice ("os",      "Oversample",  { "OFF", "2X", "4X", "8X" }, 1));
    l.add (pFloat ("drift",    "Analog Drift",{ 0.0f, 100.0f, 1.0f }, 10.0f, "%", 0));
    // ---- digital decay A / B
    for (auto e : { 'a', 'b' })
    {
        const juce::String P (juce::String::charToString (e)), N (e == 'a' ? "A " : "B ");
        const bool isA = e == 'a';
        l.add (pBool  (P + "On",    N + "On",          isA));
        l.add (pFloat (P + "Bits",  N + "Bits",        { 1.0f, 24.0f, 0.1f }, isA ? 12.0f : 8.0f, "bit", 1));
        l.add (pFloat (P + "Rate",  N + "Sample Rate", rangeSkew (500.0f, 48000.0f, 12000.0f), isA ? 22050.0f : 11025.0f, "Hz", 0));
        l.add (pFloat (P + "Jit",   N + "Jitter",      { 0.0f, 100.0f, 1.0f }, 0.0f, "%", 0));
        l.add (pFloat (P + "Alias", N + "Aliasing",    { 0.0f, 100.0f, 1.0f }, 40.0f, "%", 0));
        l.add (pFloat (P + "Quant", N + "Quantize",    { 0.0f, 100.0f, 1.0f }, 0.0f, "%", 0));
        l.add (pChoice (P + "Dac",  N + "DAC",         dacNames, isA ? 1 : 3));
        l.add (pFloat (P + "Noise", N + "Noise",       { 0.0f, 100.0f, 1.0f }, 0.0f, "%", 0));
    }
    l.add (pChoice ("route",   "Routing",     { "SERIAL", "PARALLEL", "MID/SIDE" }, 0));
    l.add (pFloat ("balance",  "Balance",     { -100.0f, 100.0f, 1.0f }, 0.0f, "", 0));
    l.add (pFloat ("aMix",     "A Mix",       { 0.0f, 100.0f, 1.0f }, 100.0f, "%", 0));
    l.add (pFloat ("bMix",     "B Mix",       { 0.0f, 100.0f, 1.0f }, 100.0f, "%", 0));
    l.add (pFloat ("gens",     "Generations", { 1.0f, 4.0f, 1.0f }, 1.0f, "x", 0));
    l.add (pFloat ("dIn",      "Input Drive", { 0.0f, 24.0f, 0.1f }, 0.0f, "dB"));
    l.add (pFloat ("dOut",     "Output Drive",{ -12.0f, 12.0f, 0.1f }, 0.0f, "dB"));
    // ---- analog dust
    l.add (pFloat ("drive",    "Drive",       { 0.0f, 24.0f, 0.1f }, 3.0f, "dB"));
    l.add (pFloat ("sat",      "Saturation",  { 0.0f, 100.0f, 1.0f }, 20.0f, "%", 0));
    l.add (pFloat ("wow",      "Wow",         { 0.0f, 100.0f, 1.0f }, 0.0f, "%", 0));
    l.add (pFloat ("flutter",  "Flutter",     { 0.0f, 100.0f, 1.0f }, 0.0f, "%", 0));
    l.add (pFloat ("hiss",     "Noise",       { 0.0f, 100.0f, 1.0f }, 0.0f, "%", 0));
    l.add (pFloat ("crackle",  "Crackle",     { 0.0f, 100.0f, 1.0f }, 0.0f, "%", 0));
    l.add (pFloat ("tapeComp", "Tape Comp",   { 0.0f, 100.0f, 1.0f }, 0.0f, "%", 0));
    l.add (pFloat ("lowF",     "Low Freq",    { -12.0f, 12.0f, 0.1f }, 0.0f, "dB"));
    l.add (pFloat ("highF",    "High Freq",   { -12.0f, 12.0f, 0.1f }, 0.0f, "dB"));
    l.add (pFloat ("stDeg",    "Stereo Degr", { 0.0f, 100.0f, 1.0f }, 0.0f, "%", 0));
    // ---- performance
    l.add (pBool  ("pfOn",     "Perform On",  false));
    l.add (pChoice ("pfMode",  "FX",          pfModes, 1));
    l.add (pChoice ("pfDiv",   "Division",    divisions, 5));
    l.add (pFloat ("pfProb",   "Scatter",     { 0.0f, 100.0f, 1.0f }, 40.0f, "%", 0));
    l.add (pFloat ("pfRepLen", "Repeat Len",  { 5.0f, 100.0f, 1.0f }, 50.0f, "%", 0));
    l.add (pFloat ("pfGate",   "Gate Len",    { 5.0f, 95.0f, 1.0f }, 50.0f, "%", 0));
    l.add (pFloat ("pfPitch",  "Pitch",       { -24.0f, 12.0f, 1.0f }, 0.0f, "st", 0));
    l.add (pFloat ("pfRand",   "Randomness",  { 0.0f, 100.0f, 1.0f }, 20.0f, "%", 0));
    l.add (pFloat ("pfFb",     "Feedback",    { 0.0f, 100.0f, 1.0f }, 80.0f, "%", 0));
    l.add (pFloat ("pfMix",    "FX Mix",      { 0.0f, 100.0f, 1.0f }, 100.0f, "%", 0));
    // ---- grain
    l.add (pBool  ("grOn",     "Grain On",    false));
    l.add (pFloat ("grSize",   "Grain Size",  rangeSkew (10.0f, 500.0f, 90.0f), 90.0f, "ms", 0));
    l.add (pFloat ("grDens",   "Density",     rangeSkew (1.0f, 60.0f, 12.0f), 14.0f, "/s", 0));
    l.add (pFloat ("grPos",    "Position",    rangeSkew (0.0f, 3000.0f, 400.0f), 200.0f, "ms", 0));
    l.add (pFloat ("grPitch",  "Grain Pitch", { -24.0f, 24.0f, 1.0f }, 0.0f, "st", 0));
    l.add (pFloat ("grRand",   "Grain Random",{ 0.0f, 100.0f, 1.0f }, 30.0f, "%", 0));
    l.add (pFloat ("grRev",    "Reverse Amt", { 0.0f, 100.0f, 1.0f }, 10.0f, "%", 0));
    l.add (pFloat ("grSpeed",  "Speed",       { 0.0f, 200.0f, 1.0f }, 100.0f, "%", 0));
    l.add (pFloat ("grMix",    "Grain Mix",   { 0.0f, 100.0f, 1.0f }, 50.0f, "%", 0));
    // ---- resampleo
    l.add (pBool  ("rsRec",    "Resample",    false));
    l.add (pBool  ("rsPlay",   "Play Buffer", false));
    l.add (pChoice ("rsBars",  "Length",      { "1 BAR", "2 BARS", "4 BARS" }, 1));
    l.add (pBool  ("rsRev",    "Reverse",     false));
    l.add (pBool  ("rsLayer",  "Layer",       false));
    l.add (pFloat ("rsMix",    "Buffer Mix",  { 0.0f, 100.0f, 1.0f }, 100.0f, "%", 0));
    // ---- space & movement
    l.add (pFloat ("dlTime",   "Delay Time",  rangeSkew (20.0f, 1500.0f, 300.0f), 375.0f, "ms", 0));
    l.add (pFloat ("dlFb",     "Delay Fb",    { 0.0f, 95.0f, 1.0f }, 40.0f, "%", 0));
    l.add (pFloat ("dlTone",   "Delay Tone",  rangeSkew (500.0f, 12000.0f, 3000.0f), 3500.0f, "Hz", 0));
    l.add (pFloat ("dlMix",    "Delay Mix",   { 0.0f, 100.0f, 1.0f }, 0.0f, "%", 0));
    l.add (pFloat ("rvDecay",  "Decay",       { 0.0f, 100.0f, 1.0f }, 55.0f, "%", 0));
    l.add (pFloat ("rvDiff",   "Diffusion",   { 0.0f, 100.0f, 1.0f }, 60.0f, "%", 0));
    l.add (pFloat ("rvMix",    "Reverb Mix",  { 0.0f, 100.0f, 1.0f }, 0.0f, "%", 0));
    l.add (pFloat ("chRate",   "Chorus Rate", rangeSkew (0.05f, 5.0f, 0.6f), 0.5f, "Hz", 2));
    l.add (pFloat ("chDepth",  "Chorus Depth",{ 0.0f, 100.0f, 1.0f }, 40.0f, "%", 0));
    l.add (pFloat ("chMix",    "Chorus Mix",  { 0.0f, 100.0f, 1.0f }, 0.0f, "%", 0));
    l.add (pFloat ("rsnFreq",  "Resonator",   rangeSkew (40.0f, 2000.0f, 200.0f), 150.0f, "Hz", 0));
    l.add (pFloat ("rsnFb",    "Reso Fb",     { 0.0f, 97.0f, 1.0f }, 70.0f, "%", 0));
    l.add (pFloat ("rsnMix",   "Reso Mix",    { 0.0f, 100.0f, 1.0f }, 0.0f, "%", 0));
    l.add (pFloat ("width",    "Width",       { 0.0f, 200.0f, 1.0f }, 100.0f, "%", 0));
    // ---- filtros, transitorios, estereo
    for (auto pre : { true, false })
    {
        const juce::String P = pre ? "pre" : "post", N = pre ? "Pre " : "Post ";
        l.add (pChoice (P + "Type", N + "Filter", { "OFF", "LP", "HP", "BP", "NOTCH" }, 0));
        l.add (pFloat (P + "Cut",  N + "Cutoff",  rangeSkew (30.0f, 18000.0f, 1500.0f), pre ? 200.0f : 8000.0f, "Hz", 0));
        l.add (pFloat (P + "Res",  N + "Reso",    { 0.0f, 100.0f, 1.0f }, 20.0f, "%", 0));
    }
    l.add (pFloat ("trAttack", "Attack",      { -100.0f, 100.0f, 1.0f }, 0.0f, "", 0));
    l.add (pFloat ("trSustain","Sustain",     { -100.0f, 100.0f, 1.0f }, 0.0f, "", 0));
    l.add (pFloat ("mono",     "Stereo>Mono", { 0.0f, 100.0f, 1.0f }, 0.0f, "%", 0));
    l.add (pFloat ("chOff",    "Ch Offset",   { 0.0f, 20.0f, 0.1f }, 0.0f, "ms"));
    l.add (pFloat ("lrBal",    "L/R Balance", { -100.0f, 100.0f, 1.0f }, 0.0f, "", 0));
    // ---- motion, morph, randomizer
    l.add (pBool  ("mtRec",    "Record Motion", false));
    l.add (pBool  ("mtPlay",   "Play Motion", false));
    l.add (pChoice ("mtBars",  "Motion Loop", { "1 BAR", "2 BARS", "4 BARS" }, 2));
    l.add (pChoice ("mpA",     "Morph A",     presetNames, 0));
    l.add (pChoice ("mpB",     "Morph B",     presetNames, 9));
    l.add (pFloat ("mpAmt",    "Morph",       { 0.0f, 100.0f, 1.0f }, 0.0f, "%", 0));
    l.add (pChoice ("rndInt",  "Randomizer",  { "SUBTLE", "MEDIUM", "EXTREME" }, 1));
    // control maestro de ruido: escala TODO el ruido de la cadena (motores, conversores, hiss, crackle)
    l.add (pFloat ("noiseMaster", "Noise Master", { 0.0f, 200.0f, 1.0f }, 100.0f, "%", 0));
    l.add (pBool  ("noiseKill",   "Noise Off",    false));
    return l;
}

DustMachineProcessor::DustMachineProcessor()
    : ProcessorBase (BusesProperties()
                        .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true),
                     layout(), "DustMachine")
{
    factory = factoryList();
}

// ================================================================= motor de degradacion
float DustMachineProcessor::Decay::process (float x, const DecayParams& p, double fs, juce::Random& r) noexcept
{
    const auto& d = dacs[juce::jlimit (0, 5, p.dac)];
    // filtros dependen del sample rate y del perfil: recalcular solo si cambian
    if (p.rate != lastRate || p.dac != lastDac || p.alias != lastAlias)
    {
        lastRate = p.rate; lastDac = p.dac; lastAlias = p.alias;
        const double ny = p.rate * 0.5;
        // pre-filtro antialias: con aliasing al 0 % corta en la mitad del sample rate; al 100 % no filtra
        const double preCut = juce::jmin (fs * 0.45, ny * 0.9 + (20000.0 - ny * 0.9) * p.alias);
        pre.setLowPass (fs, preCut, 0.707);
        // filtro de reconstruccion segun el perfil (0 = escalones crudos)
        const double recCut = 20000.0 + (ny * 0.95 - 20000.0) * d.recon;
        post1.setLowPass (fs, juce::jmin (fs * 0.45, recCut), 0.6);
        post2.setLowPass (fs, juce::jmin (fs * 0.45, recCut * 1.1), 0.9);
        color.setLowPass (fs, juce::jmin (fs * 0.45, (double) d.hiCut), 0.6);
    }
    x *= p.inG;
    x = pre.process (x);
    x += (r.nextFloat() * 2.0f - 1.0f) * (p.noise * 0.02f + d.noise) * p.noiseScale;

    // reduccion de sample rate con jitter de reloj e inestabilidad
    const float inst = 1.0f + d.instab * p.drift * 2.0f * (r.nextFloat() * 2.0f - 1.0f) + p.drift * 0.01f;
    phase += (float) (p.rate / fs) * inst * (1.0f + p.jitter * 0.35f * (r.nextFloat() * 2.0f - 1.0f));
    if (phase >= 1.0f)
    {
        phase -= std::floor (phase);
        float v = x;
        if (p.bits < 23.9f)
        {
            const float L = std::pow (2.0f, juce::jmax (1.0f, p.bits) - 1.0f);
            if (p.quant > 0.001f)
            {
                // cuantizacion no lineal (companding): mas ruido en lo suave, mas "grano"
                const float mu = 1.0f + p.quant * 254.0f, a = juce::jmin (1.0f, std::abs (v));
                float c = std::log1p (mu * a) / std::log1p (mu);
                c = std::round (c * L) / L;
                v = (v < 0 ? -1.0f : 1.0f) * (std::pow (1.0f + mu, c) - 1.0f) / mu;
            }
            else v = std::round (v * L) / L;
        }
        hold = v;
    }
    float y = post2.process (post1.process (hold));
    if (d.sat > 0) y = std::tanh (y * (1.0f + d.sat * 2.0f)) / (1.0f + d.sat * 1.2f);
    y = color.process (y);
    return y * p.outG;
}

// ================================================================= prepare
void DustMachineProcessor::prepareToPlay (double sampleRate, int block)
{
    fs = sampleRate;
    os.prepare (block, 3);
    for (auto& g : engA) for (auto& e : g) e.reset();
    for (auto& g : engB) for (auto& e : g) e.reset();
    pSize = (int) (fs * 8.0); gSize = (int) (fs * 4.0); wSize = (int) (fs * 0.08);
    for (int c = 0; c < 2; ++c)
    {
        pBuf[c].assign ((size_t) pSize, 0.0f); gBuf[c].assign ((size_t) gSize, 0.0f); wBuf[c].assign ((size_t) wSize, 0.0f);
        chBuf[c].assign ((size_t) (fs * 0.05), 0.0f); rsnBuf[c].assign ((size_t) (fs * 0.03), 0.0f); dlBuf[c].assign ((size_t) (fs * 1.6), 0.0f);
        lowSh[c].reset(); highSh[c].reset(); hissHp[c].reset(); degLp[c].reset(); dlLp[c].reset(); revLp[c].reset();
        dc[c].prepare (fs * 8.0);
        svf1[c][0] = svf1[c][1] = svf2[c][0] = svf2[c][1] = 0;
    }
    offBuf.assign ((size_t) (fs * 0.025), 0.0f);
    pW = gW = wW = chW = rsnW = dlW = offW = 0;
    sliceLen = slicePos = 0; action = -1; lastMode = -1;
    for (auto& g : grains) g.active = false;
    reverb.setSampleRate (fs); reverb.reset();
    resBuf.setSize (2, (int) (fs * 16.0)); resBuf.clear();
    resLen = 0; recPos = playPos = 0; lastRec = false; resHasCapture = false;
    dryBuf.setSize (2, juce::jmax (16, block)); work.setSize (2, juce::jmax (16, block));
    trFast = trSlow = compEnv = 0;
}

static inline float rd (const std::vector<float>& b, float pos) noexcept
{
    const int n = (int) b.size();
    pos = std::fmod (pos, (float) n); if (pos < 0) pos += (float) n;
    if (pos >= (float) n) pos -= (float) n;                       // redondeo: nunca leer fuera
    const int i0 = juce::jlimit (0, n - 1, (int) pos), i1 = (i0 + 1) % n; const float f = pos - (float) i0;
    return b[(size_t) i0] + (b[(size_t) i1] - b[(size_t) i0]) * f;
}

// filtro de estado variable (TPT): tipo 1 LP, 2 HP, 3 BP, 4 NOTCH
static inline float svf (float* st, int type, float x, float g, float k) noexcept
{
    const float a1 = 1.0f / (1.0f + g * (g + k)), a2 = g * a1, a3 = g * a2;
    const float v3 = x - st[1], v1 = a1 * st[0] + a2 * v3, v2 = st[1] + a2 * st[0] + a3 * v3;
    st[0] = 2.0f * v1 - st[0]; st[1] = 2.0f * v2 - st[1];
    switch (type)
    {
        case 1: return v2;
        case 2: return x - k * v1 - v2;
        case 3: return v1 * k;
        default: return x - k * v1;
    }
}

// ================================================================= proceso
void DustMachineProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals nd;
    const int n = buffer.getNumSamples();
    const int nch = juce::jmin (2, getTotalNumInputChannels(), buffer.getNumChannels());
    if (nch == 0 || n == 0) return;
    if (dryBuf.getNumSamples() < n) { dryBuf.setSize (2, n); work.setSize (2, n); }
    if (n > os.maxBlock) os.prepare (n, 3);
    if (on ("bypass")) return;

    for (int c = 0; c < 2; ++c) dryBuf.copyFrom (c, 0, buffer, juce::jmin (c, nch - 1), 0, n);
    for (int c = 0; c < 2; ++c) work.copyFrom (c, 0, buffer, juce::jmin (c, nch - 1), 0, n);
    float* x[2] = { work.getWritePointer (0), work.getWritePointer (1) };

    // ---- tempo y posicion
    double bpm = 120.0, ppq = -1.0; bool playing = false;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            if (auto b = pos->getBpm()) bpm = juce::jlimit (40.0, 300.0, *b);
            if (auto q = pos->getPpqPosition()) ppq = *q;
            playing = pos->getIsPlaying();
        }
    if (! playing || ppq < 0) { ppq = internalPpq; internalPpq += n / fs * bpm / 60.0; }
    else internalPpq = ppq;

    const bool experimental = idx ("mode") == 1;
    const float chaosDrift = val ("drift") * 0.01f;

    // ---- MOTION: grabar / reproducir 3 carriles (post cutoff, sample rate A, drive)
    const int mtBars = 1 << idx ("mtBars");
    const int steps = juce::jmin (maxSteps, mtBars * 64);
    const int step = (int) std::fmod (ppq * 16.0, (double) steps);
    float motCut = val ("postCut"), motRate = val ("aRate"), motDrive = val ("drive");
    if (on ("mtRec"))
    {
        lane[0][step] = motCut; lane[1][step] = motRate; lane[2][step] = motDrive; laneRec[step] = true;
        motionHas = true;
    }
    else if (on ("mtPlay") && laneRec[step])
    {
        motCut = lane[0][step]; motRate = lane[1][step]; motDrive = lane[2][step];
    }
    motionPos = (float) step / (float) steps;

    // ---- entrada + RESAMPLE PLAY (el buffer capturado reemplaza o se mezcla con la entrada)
    const float inG = dbToGain (val ("inGain"));
    const bool rsPlay = on ("rsPlay") && experimental && resHasCapture.load() && resLen.load() > 0;
    const float rsMix = val ("rsMix") * 0.01f;
    const bool rsRev = on ("rsRev");
    for (int s = 0; s < n; ++s)
        for (int c = 0; c < 2; ++c)
        {
            float v = x[c][s] * inG;
            if (rsPlay)
            {
                const int L = resLen.load();
                const int ps = rsRev ? L - 1 - (playPos % L) : playPos % L;
                v += (resBuf.getSample (c, ps) - v) * rsMix;
            }
            x[c][s] = v;
            if (c == 1 && rsPlay) ++playPos;
        }

    // ---- filtro PRE + transitorios
    const int preT = idx ("preType");
    const float preG = std::tan (juce::MathConstants<float>::pi * juce::jmin (val ("preCut"), (float) fs * 0.45f) / (float) fs);
    const float preK = 2.0f - 1.9f * val ("preRes") * 0.01f;
    const float trA = val ("trAttack") * 0.01f, trS = val ("trSustain") * 0.01f;
    const float cF1 = coefMs (1.0, fs), cF2 = coefMs (40.0, fs), cS1 = coefMs (25.0, fs), cS2 = coefMs (300.0, fs);
    float inPk = 0;
    for (int s = 0; s < n; ++s)
    {
        inPk = juce::jmax (inPk, std::abs (dryBuf.getSample (0, s)), std::abs (dryBuf.getSample (1, s)));
        if (preT > 0) for (int c = 0; c < 2; ++c) x[c][s] = svf (svf1[c], preT, x[c][s], preG, preK);
        if (std::abs (trA) > 0.005f || std::abs (trS) > 0.005f)
        {
            const float a = juce::jmax (std::abs (x[0][s]), std::abs (x[1][s]));
            trFast = a > trFast ? a + cF1 * (trFast - a) : a + cF2 * (trFast - a);
            trSlow = a > trSlow ? a + cS1 * (trSlow - a) : a + cS2 * (trSlow - a);
            const float diff = gainToDb (trFast + 1e-9f) - gainToDb (trSlow + 1e-9f);
            const float gDb = trA * 0.5f * juce::jlimit (0.0f, 24.0f, diff) + trS * 0.5f * juce::jlimit (0.0f, 24.0f, -diff);
            const float g = dbToGain (juce::jlimit (-18.0f, 18.0f, gDb));
            x[0][s] *= g; x[1][s] *= g;
        }
    }

    // ---- PERFORMANCE FX
    const bool pfOn = on ("pfOn") && experimental;
    const int pfMode = idx ("pfMode");
    if (pfMode != lastMode) { action = -1; slicePos = sliceLen; lastMode = pfMode; armed = false; }
    if (! (on ("pfOn") && experimental)) { armed = false; if (pfMode == 0 || pfMode == 7) action = -1; }
    {
        const int sl = juce::jmax (64, (int) (60.0 / bpm * dmDivBeats[idx ("pfDiv")] * fs));
        const float prob = val ("pfProb") * 0.01f, repLen = val ("pfRepLen") * 0.01f, gateLen = val ("pfGate") * 0.01f;
        const float pitchRatio = std::pow (2.0f, val ("pfPitch") / 12.0f), rnds = val ("pfRand") * 0.01f;
        const float fb = val ("pfFb") * 0.01f, pfMix = val ("pfMix") * 0.01f;
        for (int s = 0; s < n; ++s)
        {
            pBuf[0][(size_t) pW] = x[0][s]; pBuf[1][(size_t) pW] = x[1][s];
            if (pfOn)
            {
                if (slicePos >= sliceLen)
                {
                    const bool keepLoop = (pfMode == 0 || pfMode == 7) && action >= 0;   // LOOPER / FREEZE siguen en la misma porcion
                    sliceLen = sl; slicePos = 0;
                    if (! keepLoop)
                    {
                        action = -1;
                        int a = -1;
                        switch (pfMode)
                        {
                            case 0: if (armed) a = 0; armed = true; break;          // LOOPER: graba una porcion y la repite
                            case 6: a = 6; break;                                   // GATE: siempre
                            case 7: if (armed) a = 7; armed = true; break;          // FREEZE: idem, con una ventana chica
                            case 2: if (rnd.nextFloat() < prob) a = 1 + rnd.nextInt (5); break;   // SCATTER: cualquiera
                            default: if (rnd.nextFloat() < prob) a = pfMode; break;
                        }
                        if (a >= 0)
                        {
                            action = a; evtPos = 0; evtSpeed = 1; loopGain = 1;
                            const float rl = juce::jlimit (0.05f, 1.0f, repLen * (1.0f + (rnd.nextFloat() - 0.5f) * rnds));
                            evtLen = juce::jmax (64, (int) (sliceLen * (a == 1 ? rl : (a == 7 ? juce::jmax (0.05f, rl * 0.25f) : 1.0f))));
                            capStart = pW - sliceLen;                // la porcion anterior (ya grabada)
                            if (a == 4 || a == 5) capStart = pW;     // tape stop / pitch drop arrancan desde ahora
                            evtRatio = a == 1 || a == 0 ? pitchRatio * (1.0f + (rnd.nextFloat() - 0.5f) * rnds * 0.3f) : pitchRatio;
                            pfEvent = a; pfFlash = 1.0f;
                        }
                    }
                }
                if (action >= 0)
                {
                    float y[2] = { x[0][s], x[1][s] };
                    switch (action)
                    {
                        case 0: case 1: case 7:   // LOOPER / STUTTER / FREEZE: repite una region
                        {
                            evtPos += evtRatio;
                            if (evtPos >= (float) evtLen)
                            {
                                evtPos -= (float) evtLen;
                                if (action == 0) loopGain *= (0.4f + 0.6f * fb);   // feedback: cuanto se mantiene cada vuelta
                            }
                            const float edge = juce::jmin (evtPos, (float) evtLen - evtPos);
                            const float env = juce::jmin (1.0f, edge / 64.0f);
                            for (int c = 0; c < 2; ++c) y[c] = rd (pBuf[c], (float) capStart + evtPos) * env * (action == 0 ? loopGain : 1.0f);
                            break;
                        }
                        case 3:   // REVERSE
                        {
                            const float env = juce::jmin (1.0f, juce::jmin ((float) slicePos, (float) (sliceLen - slicePos)) / 64.0f);
                            for (int c = 0; c < 2; ++c) y[c] = rd (pBuf[c], (float) (capStart + sliceLen - 1 - slicePos)) * env;
                            break;
                        }
                        case 4: case 5:   // TAPE STOP (cae a 0) / PITCH DROP (cae al pitch elegido)
                        {
                            const float t = (float) slicePos / (float) sliceLen;
                            const float target = action == 4 ? 0.0f : juce::jmin (1.0f, pitchRatio);
                            evtSpeed = 1.0f + (target - 1.0f) * (action == 4 ? t * t : t);
                            evtPos += evtSpeed;
                            for (int c = 0; c < 2; ++c) y[c] = rd (pBuf[c], (float) capStart + evtPos) * (action == 4 ? juce::jmin (1.0f, evtSpeed * 3.0f) : 1.0f);
                            break;
                        }
                        case 6:   // GATE: cortes ritmicos con largo de compuerta
                        {
                            const int sub = juce::jmax (32, sliceLen / 4);
                            const float ph = (float) (slicePos % sub) / (float) sub;
                            const float g = ph < gateLen ? juce::jmin (1.0f, (gateLen - ph) * 40.0f) : 0.0f;
                            for (int c = 0; c < 2; ++c) y[c] = x[c][s] * g;
                            break;
                        }
                        default:  // SCATTER usa las de arriba
                            break;
                    }
                    for (int c = 0; c < 2; ++c) x[c][s] += (y[c] - x[c][s]) * pfMix;
                }
                ++slicePos;
            }
            if (++pW >= pSize) pW = 0;
        }
    }

    // ---- GRAIN (time stretch, posicion, pitch, reverse)
    const bool grOn = on ("grOn") && experimental;
    {
        const float len = val ("grSize") * 0.001f * (float) fs, dens = val ("grDens");
        const float posS = val ("grPos") * 0.001f * (float) fs, rndA = val ("grRand") * 0.01f;
        const float pitch = val ("grPitch"), rev = val ("grRev") * 0.01f, speed = val ("grSpeed") * 0.01f, gMix = val ("grMix") * 0.01f;
        const float twoPi = juce::MathConstants<float>::twoPi;
        for (int s = 0; s < n; ++s)
        {
            gBuf[0][(size_t) gW] = x[0][s]; gBuf[1][(size_t) gW] = x[1][s];
            if (grOn)
            {
                // cabezal: a 100 % sigue a la entrada; menos = se estira, 0 = congelado
                const float minBack = posS + len * 2.0f + 64.0f;
                playhead += speed;
                float back = (float) gW - playhead; if (back < 0) back += (float) gSize;
                if (std::abs (speed - 1.0f) < 0.001f || back < minBack || back > (float) gSize * 0.9f) playhead = (float) gW - minBack;
                nextGrain -= 1.0f;
                if (nextGrain <= 0)
                {
                    nextGrain = (float) fs / dens * (1.0f + (rnd.nextFloat() - 0.5f) * rndA);
                    for (auto& g : grains)
                        if (! g.active)
                        {
                            const float semis = pitch + (rnd.nextFloat() * 2 - 1) * rndA * 7.0f;
                            const float ratio = std::pow (2.0f, semis / 12.0f);
                            const bool r = rnd.nextFloat() < rev;
                            g.inc = r ? -ratio : ratio; g.len = len; g.age = 0;
                            g.pos = playhead - rndA * (float) fs * 0.8f * rnd.nextFloat() - len * juce::jmax (0.0f, ratio - 1.0f) + (r ? len * ratio : 0.0f);
                            const float p = (rnd.nextFloat() * 2 - 1) * 0.7f;
                            g.panL = std::sqrt (0.5f * (1 - p)); g.panR = std::sqrt (0.5f * (1 + p));
                            g.active = true; break;
                        }
                }
                float gl = 0, gr = 0;
                for (auto& g : grains)
                {
                    if (! g.active) continue;
                    const float w = 0.5f - 0.5f * std::cos (twoPi * g.age / g.len);
                    const float v = 0.5f * (rd (gBuf[0], g.pos) + rd (gBuf[1], g.pos)) * w;
                    gl += v * g.panL * 1.41f; gr += v * g.panR * 1.41f;
                    g.pos += g.inc; g.age += 1.0f;
                    if (g.age >= g.len) g.active = false;
                }
                const float norm = 1.0f / std::sqrt (juce::jmax (1.0f, dens * len / (float) fs));
                x[0][s] += (gl * norm - x[0][s]) * gMix;
                x[1][s] += (gr * norm - x[1][s]) * gMix;
            }
            if (++gW >= gSize) gW = 0;
        }
    }

    // ---- DIGITAL DECAY: motores A y B, en serie / paralelo / M-S, por generaciones
    DecayParams pa, pb;
    auto fill = [this, chaosDrift] (DecayParams& p, const char* e, float rateOverride)
    {
        const juce::String P (e);
        p.on = on (P + "On"); p.bits = val (P + "Bits"); p.rate = rateOverride; p.jitter = val (P + "Jit") * 0.01f;
        p.alias = val (P + "Alias") * 0.01f; p.quant = val (P + "Quant") * 0.01f; p.dac = idx (P + "Dac");
        p.noise = val (P + "Noise") * 0.01f; p.inG = dbToGain (val ("dIn")); p.outG = dbToGain (val ("dOut")); p.drift = chaosDrift;
        p.noiseScale = on ("noiseKill") ? 0.0f : val ("noiseMaster") * 0.01f;
    };
    fill (pa, "a", motRate); fill (pb, "b", val ("bRate"));
    const int route = idx ("route"), gens = juce::jlimit (1, maxGen, (int) std::round (val ("gens")));
    const float aMix = val ("aMix") * 0.01f, bMix = val ("bMix") * 0.01f, engBal = val ("balance") * 0.01f;
    if (pa.on || pb.on)
        for (int s = 0; s < n; ++s)
        {
            float l = x[0][s], r = x[1][s];
            for (int g = 0; g < gens; ++g)
            {
                auto A = [&] (float v, int c) { return pa.on ? v + (engA[g][c].process (v, pa, fs, rnd) - v) * aMix : v; };
                auto B = [&] (float v, int c) { return pb.on ? v + (engB[g][c].process (v, pb, fs, rnd) - v) * bMix : v; };
                if (route == 0) { l = B (A (l, 0), 0); r = B (A (r, 1), 1); }
                else if (route == 1)
                {
                    const float wa = 0.5f * (1.0f - engBal), wb = 0.5f * (1.0f + engBal);
                    const float la = A (l, 0), ra = A (r, 1), lb = B (l, 0), rb = B (r, 1);
                    l = (la * wa + lb * wb) * 1.0f; r = (ra * wa + rb * wb) * 1.0f;
                }
                else
                {
                    const float m = A (0.5f * (l + r), 0), sd = B (0.5f * (l - r), 1);
                    l = m + sd; r = m - sd;
                }
            }
            x[0][s] = l; x[1][s] = r;
        }

    // ---- ANALOG DUST
    {
        const float wow = val ("wow") * 0.01f + chaosDrift * 0.15f, flt = val ("flutter") * 0.01f;
        const float nm = on ("noiseKill") ? 0.0f : val ("noiseMaster") * 0.01f;
        const float stDeg = val ("stDeg") * 0.01f, hiss = val ("hiss") * 0.01f * nm, crk = juce::jmin (1.0f, val ("crackle") * 0.01f * nm);
        const float twoPi = juce::MathConstants<float>::twoPi;
        for (int c = 0; c < 2; ++c)
        {
            lowSh[c].setLowShelf (fs, 120.0, val ("lowF"));
            highSh[c].setHighShelf (fs, 6000.0, val ("highF"));
            hissHp[c].setHighPass (fs, 500.0);
            degLp[c].setLowPass (fs, 20000.0 - 12000.0 * stDeg * (c == 0 ? 0.6f : 1.0f), 0.7);
        }
        // wow / flutter / deriva (frecuencia base)
        if (wow > 0.001f || flt > 0.001f || stDeg > 0.001f)
            for (int s = 0; s < n; ++s)
            {
                wBuf[0][(size_t) wW] = x[0][s]; wBuf[1][(size_t) wW] = x[1][s];
                wowPh += twoPi * 0.5f / (float) fs; if (wowPh > twoPi) wowPh -= twoPi;
                flutPh += twoPi * 7.5f / (float) fs; if (flutPh > twoPi) flutPh -= twoPi;
                flutN += 0.0004f * ((rnd.nextFloat() * 2 - 1) - flutN * 0.1f);
                driftT += 1.0f;
                if (driftT > (float) fs * 0.5f) { driftT = 0; driftV = rnd.nextFloat() * 2 - 1; }
                for (int c = 0; c < 2; ++c)
                {
                    const float off = c == 1 ? stDeg * 1.3f : 0.0f;
                    const float d = (float) fs * (0.01f + wow * 0.006f * std::sin (wowPh + off) + flt * 0.0008f * std::sin (flutPh + off * 2) + (wow + flt) * 0.003f * flutN + chaosDrift * 0.002f * driftV);
                    x[c][s] = rd (wBuf[c], (float) wW - juce::jlimit (2.0f, (float) wSize - 2.0f, d));
                }
                if (++wW >= wSize) wW = 0;
            }

        // saturacion + compresion de cinta (con oversampling)
        if (os.select (idx ("os"))) setLatencySamples (os.latency());
        const float drv = dbToGain (motDrive), sat = val ("sat") * 0.01f, tc = val ("tapeComp") * 0.01f;
        const double ofs = fs * OS::factor (os.current);
        const float cCa = coefMs (15.0, ofs), cCr = coefMs (250.0, ofs);
        os.process (work, 2, n, [&] (float** ch, int nc, int un)
        {
            for (int s = 0; s < un; ++s)
            {
                float a = 0;
                for (int c = 0; c < nc; ++c) a = juce::jmax (a, std::abs (ch[c][s]));
                compEnv = a > compEnv ? a + cCa * (compEnv - a) : a + cCr * (compEnv - a);
                const float cg = tc > 0.001f ? dbToGain (-tc * 0.6f * juce::jmax (0.0f, gainToDb (compEnv + 1e-9f) + 24.0f)) * dbToGain (tc * 6.0f) : 1.0f;
                for (int c = 0; c < nc; ++c)
                {
                    float v = ch[c][s] * drv;
                    const float k = 1.0f + sat * 4.0f;
                    v = v + (std::tanh ((v + 0.15f * sat * v * v) * k) / k - v) * juce::jmin (1.0f, sat * 1.5f + (drv > 1.01f ? 0.3f : 0.0f));
                    ch[c][s] = v * cg / std::sqrt (drv);
                }
            }
        });

        // tono, ruido, crackle y degradacion estereo
        for (int s = 0; s < n; ++s)
        {
            if (crk > 0.001f && rnd.nextFloat() < 0.0005f * crk) crackle = (rnd.nextFloat() * 2 - 1) * 0.5f * crk;
            if (stDeg > 0.001f && rnd.nextFloat() < 0.0002f)
                for (auto& t : degTarget) t = 1.0f - stDeg * 0.35f * rnd.nextFloat();
            for (int c = 0; c < 2; ++c)
            {
                float v = dc[c].process (x[c][s]);
                v = highSh[c].process (lowSh[c].process (v));
                if (hiss > 0.001f) { const float w = rnd.nextFloat() * 2 - 1; hissLp[c] += 0.3f * (w - hissLp[c]); v += hissHp[c].process (hissLp[c]) * hiss * 0.04f; }
                v += crackle * (c == 0 ? 1.0f : 0.8f);
                if (stDeg > 0.001f) { degGain[c] += (degTarget[c] - degGain[c]) * 0.0005f; v = degLp[c].process (v) * degGain[c]; }
                x[c][s] = v;
            }
            crackle *= 0.82f;
        }
    }

    // ---- filtro POST
    {
        const int postT = idx ("postType");
        const float pg = std::tan (juce::MathConstants<float>::pi * juce::jmin (motCut, (float) fs * 0.45f) / (float) fs);
        const float pk = 2.0f - 1.9f * val ("postRes") * 0.01f;
        if (postT > 0)
            for (int s = 0; s < n; ++s)
                for (int c = 0; c < 2; ++c) x[c][s] = svf (svf2[c], postT, x[c][s], pg, pk);
    }

    // ---- SPACE & MOVEMENT: chorus lo-fi, resonador, eco oscuro, reverb oscura
    {
        const float chMix = val ("chMix") * 0.01f, chDepth = val ("chDepth") * 0.01f, chRate = val ("chRate");
        const float rsnMix = val ("rsnMix") * 0.01f, rsnFb = val ("rsnFb") * 0.01f;
        const int rsnD = juce::jlimit (2, (int) rsnBuf[0].size() - 1, (int) (fs / val ("rsnFreq")));
        const float dlMix = val ("dlMix") * 0.01f, dlFb = val ("dlFb") * 0.01f;
        const int dlD = juce::jlimit (2, (int) dlBuf[0].size() - 1, (int) (val ("dlTime") * 0.001 * fs));
        for (int c = 0; c < 2; ++c) { dlLp[c].setLowPass (fs, val ("dlTone"), 0.6); revLp[c].setLowPass (fs, 5500.0, 0.6); }
        const int chSize = (int) chBuf[0].size(), rsnSize = (int) rsnBuf[0].size(), dlSize = (int) dlBuf[0].size();
        const float twoPi = juce::MathConstants<float>::twoPi;
        for (int s = 0; s < n; ++s)
        {
            if (chMix > 0.001f)
            {
                chBuf[0][(size_t) chW] = x[0][s]; chBuf[1][(size_t) chW] = x[1][s];
                chPh += twoPi * chRate / (float) fs; if (chPh > twoPi) chPh -= twoPi;
                for (int c = 0; c < 2; ++c)
                {
                    const float d = (float) fs * (0.012f + 0.008f * chDepth * std::sin (chPh + c * 1.6f));
                    const float y = rd (chBuf[c], (float) chW - d);
                    x[c][s] += (y - x[c][s]) * chMix * 0.6f;
                }
                if (++chW >= chSize) chW = 0;
            }
            if (rsnMix > 0.001f)
            {
                for (int c = 0; c < 2; ++c)
                {
                    int rp = rsnW - rsnD; if (rp < 0) rp += rsnSize;
                    const float y = rsnBuf[c][(size_t) rp];
                    rsnBuf[c][(size_t) rsnW] = std::tanh (x[c][s] * 0.5f + y * rsnFb);
                    x[c][s] += (y - x[c][s] * 0.3f) * rsnMix;
                }
                if (++rsnW >= rsnSize) rsnW = 0;
            }
            if (dlMix > 0.001f)
            {
                dlPh += twoPi * 0.3f / (float) fs; if (dlPh > twoPi) dlPh -= twoPi;
                for (int c = 0; c < 2; ++c)
                {
                    const float y = rd (dlBuf[c], (float) dlW - (float) dlD - 30.0f * std::sin (dlPh + c));
                    dlBuf[c][(size_t) dlW] = std::tanh (x[c][s] + dlLp[c].process (y) * dlFb);
                    x[c][s] += y * dlMix;
                }
                if (++dlW >= dlSize) dlW = 0;
            }
        }
        const float rvMix = val ("rvMix") * 0.01f;
        if (rvMix > 0.001f)
        {
            juce::Reverb::Parameters rp;
            rp.roomSize = 0.3f + 0.69f * val ("rvDecay") * 0.01f;
            rp.damping = 0.85f - 0.45f * val ("rvDiff") * 0.01f;   // oscura por defecto
            rp.width = 1.0f; rp.wetLevel = 1.0f; rp.dryLevel = 0.0f;
            reverb.setParameters (rp);
            juce::AudioBuffer<float> rv (2, n);
            for (int c = 0; c < 2; ++c) for (int s = 0; s < n; ++s) rv.setSample (c, s, revLp[c].process (x[c][s]));
            reverb.processStereo (rv.getWritePointer (0), rv.getWritePointer (1), n);
            for (int c = 0; c < 2; ++c) work.addFrom (c, 0, rv, c, 0, n, rvMix * 0.6f);
        }
    }

    // ---- estereo + master
    const float width = val ("width") * 0.01f * (1.0f - val ("mono") * 0.01f);
    const int off = (int) (val ("chOff") * 0.001 * fs);
    const float bal = val ("lrBal") * 0.01f;
    const float gl = bal > 0 ? 1.0f - bal : 1.0f, gr = bal < 0 ? 1.0f + bal : 1.0f;
    const float mix = val ("mix") * 0.01f, outG = dbToGain (val ("outGain"));
    const bool lim = on ("limiter");
    const int offSize = (int) offBuf.size();
    float outPk = 0;

    // resampleo: grabar la salida procesada
    const bool rec = on ("rsRec");
    if (rec && ! lastRec)
    {
        const int bars = 1 << idx ("rsBars");
        capLen = juce::jlimit (256, resBuf.getNumSamples(), (int) (bars * 4 * 60.0 / bpm * fs));
        recPos = 0; resRecording = true;
        if (! on ("rsLayer")) { resLen = 0; resHasCapture = false; }
    }
    if (! rec && lastRec) resRecording = false;
    lastRec = rec;

    for (int s = 0; s < n; ++s)
    {
        float l = x[0][s], r = x[1][s];
        const float m = 0.5f * (l + r), sd = 0.5f * (l - r) * width;
        l = m + sd; r = m - sd;
        offBuf[(size_t) offW] = r;
        if (off > 0) { int rp = offW - off; if (rp < 0) rp += offSize; r = offBuf[(size_t) rp]; }
        if (++offW >= offSize) offW = 0;
        l *= gl; r *= gr;
        float o[2] = { l, r };
        for (int c = 0; c < 2; ++c)
        {
            float y = (dryBuf.getSample (c, s) + (o[c] - dryBuf.getSample (c, s)) * mix) * outG;
            if (lim)
            {
                const float a = std::abs (y);
                if (a > 0.89f) y = (y < 0 ? -1.0f : 1.0f) * (0.89f + 0.11f * std::tanh ((a - 0.89f) / 0.11f));
            }
            if (! std::isfinite (y)) y = 0;
            o[c] = y;
            outPk = juce::jmax (outPk, std::abs (y));
        }
        if (resRecording.load() && recPos < capLen)
        {
            for (int c = 0; c < 2; ++c)
            {
                const float prev = on ("rsLayer") && resHasCapture.load() ? resBuf.getSample (c, recPos) * 0.7f : 0.0f;
                resBuf.setSample (c, recPos, prev + o[c]);
            }
            if (++recPos >= capLen) { resRecording = false; resHasCapture = true; resLen = capLen; playPos = 0; }
        }
        buffer.setSample (0, s, o[0]);
        if (nch > 1) buffer.setSample (1, s, o[1]);
        if ((s & 3) == 0) { const int w = scopeW.load(); scope[(size_t) w] = o[0]; scopeW = (w + 1) % (int) scope.size(); }
    }
    resFill = capLen > 0 ? (float) recPos / (float) capLen : 0.0f;
    mIn.pushMax (gainToDb (inPk));
    mOut.pushMax (gainToDb (outPk));
}

juce::AudioProcessorEditor* DustMachineProcessor::createEditor()
{
    zfc::setTheme (zfc::rackTheme);
    zfc::tagTitles = true;
    zfc::grime = true;
    return new DustMachineEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new DustMachineProcessor(); }
