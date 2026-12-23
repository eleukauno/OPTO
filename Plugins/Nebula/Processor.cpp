#include "Processor.h"
#include "Editor.h"

using namespace zf;

const juce::StringArray NebulaProcessor::seqPatterns { "TRANCE 1/16", "OFFBEAT", "TRESILLO", "DEMBOW", "STUTTER", "RAMPA", "ROLL", "BROKEN", "PULSO 1/4", "SYNCOPA", "GALOPE", "RANDOM" };
static const float kSeq[12][16] = {
    { 1,0,1,0, 1,0,1,0, 1,0,1,0, 1,0,1,0 },
    { 0,0,1,0, 0,0,1,0, 0,0,1,0, 0,0,1,1 },
    { 1,0,0,1, 0,0,1,0, 1,0,0,1, 0,0,1,0 },
    { 1,0,0,1, 0,0,1,0, 1,0,0,1, 0,0,1,0.6f },
    { 1,1,1,1, 0,0,0,0, 1,1,0,0, 1,0,1,0 },
    { 0.1f,.2f,.3f,.4f, .5f,.6f,.7f,.8f, .9f,1,.9f,.8f, .6f,.4f,.3f,.2f },
    { 1,0,0,0, 1,0,1,0, 1,1,1,1, 1,1,1,1 },
    { 1,0,1,1, 0,1,0,0, 1,1,0,1, 0,0,1,0 },
    { 1,1,1,0, 0,0,0,0, 1,1,1,0, 0,0,0,0 },
    { 0,1,0,0, 1,0,0,1, 0,0,1,0, 0,1,0,1 },
    { 1,0,1,1, 1,0,1,1, 1,0,1,1, 1,0,1,1 },
    { 1,.3f,.8f,0, .5f,1,.1f,.7f, 0,.9f,.4f,.6f, 1,0,.2f,.8f } };

float NebulaProcessor::Shifter::run (float x, float ratio, float win) noexcept
{
    const int N = (int) b.size();
    b[(size_t) w] = x;
    d += 1.0f - ratio; if (d < 0) d += win; if (d >= win) d -= win;
    float acc = 0;
    for (int h = 0; h < 2; ++h)
    {
        float dd = d + h * 0.5f * win; if (dd >= win) dd -= win;
        const float wv = std::sin (juce::MathConstants<float>::pi * dd / win);
        float r = (float) w - dd - 2.0f; while (r < 0) r += (float) N;
        int i0 = (int) r; if (i0 >= N) i0 -= N; const float f = juce::jlimit (0.0f, 1.0f, r - (float) i0);
        acc += wv * (b[(size_t) i0] + f * (b[(size_t) ((i0 + 1) % N)] - b[(size_t) i0]));
    }
    w = (w + 1) % N;
    return acc;
}

const juce::StringArray NebulaProcessor::divisions { "1/2", "1/4", "1/8", "1/8T", "1/16", "1/16T", "1/32" };
static const float divBeats[] = { 2.0f, 1.0f, 0.5f, 1.0f / 3.0f, 0.25f, 1.0f / 6.0f, 0.125f };

Layout NebulaProcessor::layout()
{
    Layout l;
    // GLITCH
    l.add (pBool  ("glOn",     "Glitch On",    false));
    l.add (pChoice ("glDiv",   "Division",     divisions, 4));
    l.add (pFloat ("glProb",   "Probability",  { 0.0f, 100.0f, 1.0f }, 35.0f, "%", 0));
    l.add (pFloat ("glStut",   "Stutter",      { 0.0f, 100.0f, 1.0f }, 60.0f, "%", 0));
    l.add (pFloat ("glRev",    "Reverse",      { 0.0f, 100.0f, 1.0f }, 30.0f, "%", 0));
    l.add (pFloat ("glGate",   "Gate",         { 0.0f, 100.0f, 1.0f }, 25.0f, "%", 0));
    l.add (pFloat ("glStop",   "Tape Stop",    { 0.0f, 100.0f, 1.0f }, 15.0f, "%", 0));
    l.add (pFloat ("glRepeat", "Repeats",      { 2.0f, 16.0f, 1.0f }, 4.0f, "x", 0));
    l.add (pFloat ("glMix",    "Glitch Mix",   { 0.0f, 100.0f, 1.0f }, 100.0f, "%", 0));
    // GRAIN
    l.add (pBool  ("grOn",     "Grain On",     false));
    l.add (pFloat ("grSize",   "Grain Size",   rangeSkew (10.0f, 600.0f, 90.0f), 90.0f, "ms", 0));
    l.add (pFloat ("grDens",   "Density",      rangeSkew (1.0f, 80.0f, 12.0f), 14.0f, "/s", 0));
    l.add (pFloat ("grPitch",  "Pitch",        { -24.0f, 24.0f, 1.0f }, 0.0f, "st", 0));
    l.add (pFloat ("grRand",   "Pitch Rand",   { 0.0f, 12.0f, 0.1f }, 0.0f, "st"));
    l.add (pFloat ("grScat",   "Scatter",      { 0.0f, 100.0f, 1.0f }, 40.0f, "%", 0));
    l.add (pFloat ("grRev",    "Grain Rev",    { 0.0f, 100.0f, 1.0f }, 20.0f, "%", 0));
    l.add (pFloat ("grFb",     "Grain Fb",     { 0.0f, 90.0f, 1.0f }, 0.0f, "%", 0));
    l.add (pFloat ("grSpread", "Grain Spread", { 0.0f, 100.0f, 1.0f }, 70.0f, "%", 0));
    l.add (pFloat ("grMix",    "Grain Mix",    { 0.0f, 100.0f, 1.0f }, 50.0f, "%", 0));
    // COLOR
    l.add (pFloat ("wobble",   "Wobble",       { 0.0f, 100.0f, 1.0f }, 0.0f, "%", 0));
    l.add (pFloat ("bits",     "Bits",         { 2.0f, 16.0f, 0.1f }, 16.0f, "bit", 1));
    l.add (pFloat ("downs",    "Downsample",   rangeSkew (1.0f, 40.0f, 6.0f), 1.0f, "x", 1));
    l.add (pFloat ("dist",     "Distortion",   { 0.0f, 100.0f, 1.0f }, 0.0f, "%", 0));
    l.add (pChoice ("distType","Dist Type",    { "WARM", "FUZZ", "FOLD", "RECT" }, 0));
    l.add (pFloat ("magnetic", "Magnetic",     { 0.0f, 100.0f, 1.0f }, 0.0f, "%", 0));
    l.add (pFloat ("noise",    "Noise",        { 0.0f, 100.0f, 1.0f }, 0.0f, "%", 0));
    l.add (pFloat ("crackle",  "Crackle",      { 0.0f, 100.0f, 1.0f }, 0.0f, "%", 0));
    // FILTER
    l.add (pChoice ("fType",   "Filter",       { "OFF", "LP", "HP", "BP" }, 0));
    l.add (pFloat ("fCut",     "Cutoff",       rangeSkew (30.0f, 18000.0f, 1200.0f), 4000.0f, "Hz", 0));
    l.add (pFloat ("fRes",     "Resonance",    { 0.0f, 100.0f, 1.0f }, 20.0f, "%", 0));
    l.add (pFloat ("fLfoRate", "LFO Rate",     rangeSkew (0.02f, 12.0f, 1.0f), 0.5f, "Hz", 2));
    l.add (pFloat ("fLfoAmt",  "LFO Depth",    { 0.0f, 100.0f, 1.0f }, 0.0f, "%", 0));
    // SPACE

    // ECHO (delay con pitch, ping-pong y color en la realimentacion)
    l.add (pBool  ("ecOn",     "Echo On",      false));
    l.add (pChoice ("ecDiv",   "Echo Time",    { "1/2", "1/4D", "1/4", "1/8D", "1/8", "1/8T", "1/16D", "1/16" }, 3));
    l.add (pFloat ("ecFb",     "Echo Fb",      { 0.0f, 95.0f, 1.0f }, 45.0f, "%", 0));
    l.add (pFloat ("ecPitch",  "Echo Pitch",   { -12.0f, 12.0f, 1.0f }, 0.0f, "st", 0));
    l.add (pFloat ("ecPP",     "Ping Pong",    { 0.0f, 100.0f, 1.0f }, 50.0f, "%", 0));
    l.add (pFloat ("ecTone",   "Echo Tone",    { -100.0f, 100.0f, 1.0f }, -20.0f, "", 0));
    l.add (pFloat ("ecWarp",   "Echo Warp",    { 0.0f, 100.0f, 1.0f }, 10.0f, "%", 0));
    l.add (pFloat ("ecMix",    "Echo Mix",     { 0.0f, 100.0f, 1.0f }, 35.0f, "%", 0));
    // LOOP / BEAT REPEAT (captura un pedazo y lo repite bajando/subiendo de tono)
    l.add (pBool  ("lpOn",     "Loop On",      false));
    l.add (pChoice ("lpDiv",   "Loop Size",    { "1/2", "1/4", "1/8", "1/16", "1/32" }, 2));
    l.add (pFloat ("lpProb",   "Loop Chance",  { 0.0f, 100.0f, 1.0f }, 50.0f, "%", 0));
    l.add (pFloat ("lpRep",    "Loop Repeats", { 2.0f, 16.0f, 1.0f }, 4.0f, "x", 0));
    l.add (pFloat ("lpPitch",  "Repeat Pitch", { -12.0f, 12.0f, 0.5f }, 0.0f, "st", 1));
    l.add (pFloat ("lpDecay",  "Repeat Decay", { 0.0f, 100.0f, 1.0f }, 20.0f, "%", 0));
    l.add (pFloat ("lpFilt",   "Repeat Filter",{ 0.0f, 100.0f, 1.0f }, 0.0f, "%", 0));
    l.add (pFloat ("lpMix",    "Loop Mix",     { 0.0f, 100.0f, 1.0f }, 100.0f, "%", 0));
    // RESONADOR + RING
    l.add (pBool  ("rsOn",     "Resonator On", false));
    l.add (pChoice ("rsKey",   "Res Key",      { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }, 0));
    l.add (pChoice ("rsChord", "Res Chord",    { "OCTAVES", "FIFTHS", "MINOR", "MAJOR", "SUS4", "MIN7", "MAJ7", "CLUSTER" }, 2));
    l.add (pFloat ("rsOct",    "Res Octave",   { 1.0f, 6.0f, 1.0f }, 3.0f, "", 0));
    l.add (pFloat ("rsDecay",  "Res Decay",    { 0.0f, 100.0f, 1.0f }, 60.0f, "%", 0));
    l.add (pFloat ("rsBright", "Res Bright",   { 0.0f, 100.0f, 1.0f }, 50.0f, "%", 0));
    l.add (pFloat ("rsMix",    "Res Mix",      { 0.0f, 100.0f, 1.0f }, 50.0f, "%", 0));
    l.add (pFloat ("rgFreq",   "Ring Freq",    rangeSkew (0.5f, 3000.0f, 120.0f), 80.0f, "Hz", 1));
    l.add (pFloat ("rgMix",    "Ring Mix",     { 0.0f, 100.0f, 1.0f }, 0.0f, "%", 0));
    // STEP SEQ (movimiento ritmico)
    l.add (pBool  ("sqOn",     "Motion On",    false));
    l.add (pChoice ("sqPat",   "Pattern",      seqPatterns, 0));
    l.add (pChoice ("sqDiv",   "Step",         { "1/4", "1/8", "1/8T", "1/16", "1/16T", "1/32" }, 3));
    l.add (pChoice ("sqTgt",   "Target",       { "GATE", "FILTER", "PAN", "CRUSH" }, 0));
    l.add (pFloat ("sqDepth",  "Motion Depth", { 0.0f, 100.0f, 1.0f }, 80.0f, "%", 0));
    l.add (pFloat ("sqSmooth", "Smooth",       { 0.0f, 100.0f, 1.0f }, 15.0f, "%", 0));
    l.add (pFloat ("space",    "Space",        { 0.0f, 100.0f, 1.0f }, 0.0f, "%", 0));
    l.add (pFloat ("spSize",   "Space Size",   { 0.0f, 100.0f, 1.0f }, 70.0f, "%", 0));
    // SALIDA
    l.add (pFloat ("chaos",    "Chaos",        { 0.0f, 100.0f, 1.0f }, 20.0f, "%", 0));
    l.add (pFloat ("width",    "Width",        { 0.0f, 200.0f, 1.0f }, 110.0f, "%", 0));
    l.add (pFloat ("mix",      "Mix",          { 0.0f, 100.0f, 1.0f }, 100.0f, "%", 0));
    l.add (pFloat ("output",   "Output",       { -24.0f, 12.0f, 0.1f }, 0.0f, "dB"));
    return l;
}

NebulaProcessor::NebulaProcessor()
    : ProcessorBase (BusesProperties()
                        .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true),
                     layout(), "Nebula")
{
    using V = std::vector<std::pair<juce::String, float>>;
    auto add = [this] (const char* cat, const char* name, V v) { factory.push_back ({ cat, name, std::move (v) }); };

    add ("Glitch", "Stutter 1/16 Constante", { { "glOn", 1 }, { "glDiv", 4 }, { "glProb", 75 }, { "glStut", 100 }, { "glRev", 0 }, { "glGate", 0 }, { "glStop", 0 }, { "glRepeat", 4 } });
    add ("Glitch", "Stutter 1/32 Metralla", { { "glOn", 1 }, { "glDiv", 6 }, { "glProb", 70 }, { "glStut", 100 }, { "glRev", 0 }, { "glGate", 0 }, { "glStop", 0 }, { "glRepeat", 8 } });
    add ("Glitch", "Reverse A Cada Rato", { { "glOn", 1 }, { "glDiv", 1 }, { "glProb", 60 }, { "glStut", 0 }, { "glRev", 100 }, { "glGate", 0 }, { "glStop", 0 } });
    add ("Glitch", "Tape Stops Ritmicos", { { "glOn", 1 }, { "glDiv", 1 }, { "glProb", 55 }, { "glStut", 0 }, { "glRev", 0 }, { "glGate", 0 }, { "glStop", 100 } });
    add ("Glitch", "Gate Picadora", { { "glOn", 1 }, { "glDiv", 4 }, { "glProb", 100 }, { "glStut", 0 }, { "glRev", 0 }, { "glGate", 100 }, { "glStop", 0 } });
    add ("Glitch", "Glitch Total Caos", { { "glOn", 1 }, { "glDiv", 5 }, { "glProb", 85 }, { "glRepeat", 6 }, { "chaos", 90 } });
    add ("Glitch", "Glitch 8 Bit", { { "glOn", 1 }, { "glDiv", 4 }, { "glProb", 70 }, { "glRepeat", 8 }, { "bits", 7 }, { "downs", 5 } });
    add ("Glitch", "Glitch Con Eco Pitch", { { "glOn", 1 }, { "ecOn", 1 }, { "glDiv", 4 }, { "glProb", 60 }, { "ecPitch", 7 }, { "ecFb", 55 }, { "ecMix", 40 } });
    add ("Glitch", "Glitch Granos Rotos", { { "glOn", 1 }, { "grOn", 1 }, { "glDiv", 6 }, { "glProb", 65 }, { "grSize", 40 }, { "grDens", 40 }, { "grScat", 70 }, { "grMix", 60 } });
    add ("Glitch", "Rewind Y Stop", { { "glOn", 1 }, { "glDiv", 0 }, { "glProb", 80 }, { "glStut", 0 }, { "glRev", 60 }, { "glGate", 0 }, { "glStop", 60 } });
    add ("Glitch", "Glitch Tresillo", { { "glOn", 1 }, { "glDiv", 5 }, { "glProb", 75 }, { "glStut", 70 }, { "glRev", 30 }, { "glGate", 0 }, { "glStop", 0 }, { "glRepeat", 3 } });
    add ("Glitch", "Glitch Saturado", { { "glOn", 1 }, { "glDiv", 4 }, { "glProb", 70 }, { "dist", 60 }, { "distType", 1 } });
    add ("Loop", "Beat Repeat 1/8", { { "lpOn", 1 }, { "lpDiv", 2 }, { "lpProb", 80 }, { "lpRep", 4 } });
    add ("Loop", "Repeat Que Baja", { { "lpOn", 1 }, { "lpDiv", 2 }, { "lpProb", 85 }, { "lpRep", 6 }, { "lpPitch", -2 }, { "lpDecay", 15 } });
    add ("Loop", "Repeat Que Sube", { { "lpOn", 1 }, { "lpDiv", 3 }, { "lpProb", 85 }, { "lpRep", 8 }, { "lpPitch", 1.5f }, { "lpDecay", 10 } });
    add ("Loop", "Repeat Que Se Apaga", { { "lpOn", 1 }, { "lpDiv", 2 }, { "lpProb", 90 }, { "lpRep", 8 }, { "lpDecay", 50 }, { "lpFilt", 60 } });
    add ("Loop", "Roll 1/32 Build", { { "lpOn", 1 }, { "lpDiv", 4 }, { "lpProb", 90 }, { "lpRep", 16 }, { "lpPitch", 0.5f } });
    add ("Loop", "Loop 1/4 Hipnotico", { { "lpOn", 1 }, { "lpDiv", 1 }, { "lpProb", 70 }, { "lpRep", 4 }, { "lpFilt", 30 } });
    add ("Loop", "Loop 1/2 Freeze", { { "lpOn", 1 }, { "lpDiv", 0 }, { "lpProb", 75 }, { "lpRep", 4 }, { "lpDecay", 5 } });
    add ("Loop", "Repeat Octava Abajo", { { "lpOn", 1 }, { "lpDiv", 2 }, { "lpProb", 80 }, { "lpRep", 2 }, { "lpPitch", -12 } });
    add ("Loop", "Repeat Quinta Arriba", { { "lpOn", 1 }, { "lpDiv", 2 }, { "lpProb", 80 }, { "lpRep", 3 }, { "lpPitch", 7 }, { "lpDecay", 25 } });
    add ("Loop", "Loop Con Eco", { { "lpOn", 1 }, { "ecOn", 1 }, { "lpDiv", 2 }, { "lpProb", 75 }, { "lpRep", 4 }, { "ecDiv", 4 }, { "ecFb", 50 }, { "ecMix", 35 } });
    add ("Loop", "Loop Lofi Sampler", { { "lpOn", 1 }, { "lpDiv", 2 }, { "lpProb", 80 }, { "lpRep", 4 }, { "bits", 10 }, { "downs", 3 }, { "crackle", 30 } });
    add ("Loop", "Loop Glitch Mix", { { "lpOn", 1 }, { "glOn", 1 }, { "lpDiv", 1 }, { "lpProb", 60 }, { "lpRep", 4 }, { "glDiv", 6 }, { "glProb", 50 } });
    add ("Granular", "Nube Densa", { { "grOn", 1 }, { "grSize", 180 }, { "grDens", 30 }, { "grScat", 55 }, { "grMix", 80 }, { "space", 30 } });
    add ("Granular", "Enjambre De Insectos", { { "grOn", 1 }, { "grSize", 20 }, { "grDens", 80 }, { "grScat", 90 }, { "grRand", 3 }, { "grMix", 85 } });
    add ("Granular", "Congelador", { { "grOn", 1 }, { "grSize", 500 }, { "grDens", 30 }, { "grScat", 6 }, { "grFb", 80 }, { "grMix", 90 }, { "space", 40 } });
    add ("Granular", "Granos Al Reves", { { "grOn", 1 }, { "grSize", 260 }, { "grDens", 14 }, { "grRev", 100 }, { "grMix", 85 } });
    add ("Granular", "Octava Granular", { { "grOn", 1 }, { "grPitch", 12 }, { "grSize", 150 }, { "grDens", 22 }, { "grMix", 70 } });
    add ("Granular", "Sub Granular", { { "grOn", 1 }, { "grPitch", -12 }, { "grSize", 200 }, { "grDens", 18 }, { "grMix", 70 }, { "fType", 1 }, { "fCut", 3000 } });
    add ("Granular", "Pitch Disperso", { { "grOn", 1 }, { "grSize", 90 }, { "grDens", 30 }, { "grRand", 9 }, { "grScat", 60 }, { "grMix", 80 }, { "chaos", 50 } });
    add ("Granular", "Cristales Altos", { { "grOn", 1 }, { "grPitch", 19 }, { "grSize", 40 }, { "grDens", 45 }, { "grRand", 5 }, { "grMix", 70 }, { "space", 50 } });
    add ("Granular", "Tela Estirada", { { "grOn", 1 }, { "grSize", 420 }, { "grDens", 35 }, { "grScat", 70 }, { "grFb", 55 }, { "grMix", 85 }, { "wobble", 25 } });
    add ("Granular", "Granos Quinta Eco", { { "grOn", 1 }, { "ecOn", 1 }, { "grPitch", 7 }, { "grSize", 140 }, { "grDens", 20 }, { "grMix", 60 }, { "ecDiv", 3 }, { "ecFb", 45 }, { "ecMix", 30 } });
    add ("Granular", "Granular Ancho", { { "grOn", 1 }, { "grSize", 120 }, { "grDens", 26 }, { "grSpread", 100 }, { "grMix", 75 }, { "width", 190 } });
    add ("Granular", "Polvo Digital", { { "grOn", 1 }, { "grSize", 30 }, { "grDens", 60 }, { "grScat", 50 }, { "grMix", 75 }, { "bits", 9 }, { "downs", 4 } });
    add ("Echo", "Ping Pong 1/8D", { { "ecOn", 1 }, { "ecDiv", 3 }, { "ecFb", 55 }, { "ecPP", 100 }, { "ecMix", 45 } });
    add ("Echo", "Eco Octava Arriba", { { "ecOn", 1 }, { "ecDiv", 3 }, { "ecFb", 60 }, { "ecPitch", 12 }, { "ecTone", 10 }, { "ecMix", 45 } });
    add ("Echo", "Eco Octava Abajo", { { "ecOn", 1 }, { "ecDiv", 2 }, { "ecFb", 55 }, { "ecPitch", -12 }, { "ecTone", -30 }, { "ecMix", 45 } });
    add ("Echo", "Eco Quinta Escalera", { { "ecOn", 1 }, { "ecDiv", 4 }, { "ecFb", 70 }, { "ecPitch", 7 }, { "ecMix", 40 } });
    add ("Echo", "Dub Oscuro", { { "ecOn", 1 }, { "ecDiv", 1 }, { "ecFb", 64 }, { "ecTone", -70 }, { "ecWarp", 40 }, { "ecMix", 50 }, { "dist", 20 } });
    add ("Echo", "Eco Telefono", { { "ecOn", 1 }, { "ecDiv", 4 }, { "ecFb", 65 }, { "ecTone", 80 }, { "ecMix", 50 } });
    add ("Echo", "Slapback", { { "ecOn", 1 }, { "ecDiv", 7 }, { "ecFb", 10 }, { "ecPP", 0 }, { "ecMix", 45 } });
    add ("Echo", "Eco Cinta Warp", { { "ecOn", 1 }, { "ecDiv", 3 }, { "ecFb", 60 }, { "ecWarp", 100 }, { "ecTone", -40 }, { "ecMix", 45 }, { "magnetic", 30 } });
    add ("Echo", "Eco Infinito Pad", { { "ecOn", 1 }, { "ecDiv", 0 }, { "ecFb", 92 }, { "ecTone", -30 }, { "ecMix", 50 }, { "space", 40 } });
    add ("Echo", "Eco Tresillo", { { "ecOn", 1 }, { "ecDiv", 5 }, { "ecFb", 55 }, { "ecPP", 80 }, { "ecMix", 45 } });
    add ("Echo", "Eco Shimmer", { { "ecOn", 1 }, { "ecDiv", 2 }, { "ecFb", 58 }, { "ecPitch", 12 }, { "ecTone", -10 }, { "ecMix", 40 }, { "space", 50 }, { "spSize", 90 } });
    add ("Echo", "Eco Que Cae Semitono", { { "ecOn", 1 }, { "ecDiv", 4 }, { "ecFb", 62 }, { "ecPitch", -1 }, { "ecMix", 45 } });
    add ("Texturas", "Resonador Menor", { { "rsOn", 1 }, { "rsChord", 2 }, { "rsKey", 9 }, { "rsOct", 3 }, { "rsDecay", 70 }, { "rsMix", 65 } });
    add ("Texturas", "Resonador Mayor Brillo", { { "rsOn", 1 }, { "rsChord", 3 }, { "rsKey", 0 }, { "rsOct", 4 }, { "rsDecay", 60 }, { "rsBright", 90 }, { "rsMix", 60 } });
    add ("Texturas", "Campanas Metalicas", { { "rsOn", 1 }, { "rsChord", 7 }, { "rsKey", 2 }, { "rsOct", 5 }, { "rsDecay", 85 }, { "rsBright", 100 }, { "rsMix", 60 } });
    add ("Texturas", "Cuerda Pulsada", { { "rsOn", 1 }, { "rsChord", 0 }, { "rsKey", 4 }, { "rsOct", 2 }, { "rsDecay", 80 }, { "rsBright", 40 }, { "rsMix", 70 } });
    add ("Texturas", "Drone Quintas", { { "rsOn", 1 }, { "rsChord", 1 }, { "rsKey", 7 }, { "rsOct", 2 }, { "rsDecay", 95 }, { "rsBright", 30 }, { "rsMix", 75 }, { "space", 40 } });
    add ("Texturas", "Acorde Min7 Nube", { { "rsOn", 1 }, { "grOn", 1 }, { "rsChord", 5 }, { "rsKey", 5 }, { "rsOct", 3 }, { "rsDecay", 80 }, { "rsMix", 60 }, { "grSize", 250 }, { "grDens", 18 }, { "grMix", 50 } });
    add ("Texturas", "Ring Robot", { { "rgFreq", 90 }, { "rgMix", 80 } });
    add ("Texturas", "Ring Metal Alto", { { "rgFreq", 1300 }, { "rgMix", 70 }, { "fType", 2 }, { "fCut", 300 } });
    add ("Texturas", "Ring Tremolo", { { "rgFreq", 6 }, { "rgMix", 70 } });
    add ("Texturas", "Maj7 Cristal", { { "rsOn", 1 }, { "rsChord", 6 }, { "rsKey", 0 }, { "rsOct", 4 }, { "rsDecay", 75 }, { "rsBright", 80 }, { "rsMix", 55 }, { "space", 45 } });
    add ("Texturas", "Sus4 Oscuro", { { "rsOn", 1 }, { "rsChord", 4 }, { "rsKey", 10 }, { "rsOct", 2 }, { "rsDecay", 85 }, { "rsBright", 15 }, { "rsMix", 65 } });
    add ("Texturas", "Resonador Roto", { { "rsOn", 1 }, { "glOn", 1 }, { "rsChord", 7 }, { "rsKey", 3 }, { "rsOct", 3 }, { "rsDecay", 70 }, { "rsMix", 55 }, { "glDiv", 4 }, { "glProb", 50 } });
    add ("Movimiento", "Trance Gate 1/16", { { "sqOn", 1 }, { "sqPat", 0 }, { "sqDiv", 3 }, { "sqTgt", 0 }, { "sqDepth", 100 }, { "sqSmooth", 10 } });
    add ("Movimiento", "Gate Dembow", { { "sqOn", 1 }, { "sqPat", 3 }, { "sqDiv", 3 }, { "sqTgt", 0 }, { "sqDepth", 95 } });
    add ("Movimiento", "Gate Tresillo", { { "sqOn", 1 }, { "sqPat", 2 }, { "sqDiv", 1 }, { "sqTgt", 0 }, { "sqDepth", 90 } });
    add ("Movimiento", "Filtro Secuenciado", { { "sqOn", 1 }, { "sqPat", 7 }, { "sqDiv", 3 }, { "sqTgt", 1 }, { "sqDepth", 100 }, { "sqSmooth", 30 } });
    add ("Movimiento", "Filtro Rampa", { { "sqOn", 1 }, { "sqPat", 5 }, { "sqDiv", 1 }, { "sqTgt", 1 }, { "sqDepth", 100 }, { "sqSmooth", 60 } });
    add ("Movimiento", "Paneo Ritmico", { { "sqOn", 1 }, { "sqPat", 1 }, { "sqDiv", 3 }, { "sqTgt", 2 }, { "sqDepth", 100 }, { "sqSmooth", 20 } });
    add ("Movimiento", "Crush Secuenciado", { { "sqOn", 1 }, { "sqPat", 4 }, { "sqDiv", 3 }, { "sqTgt", 3 }, { "sqDepth", 100 } });
    add ("Movimiento", "Galope 1/16T", { { "sqOn", 1 }, { "sqPat", 10 }, { "sqDiv", 4 }, { "sqTgt", 0 }, { "sqDepth", 90 } });
    add ("Movimiento", "Random Gate", { { "sqOn", 1 }, { "sqPat", 11 }, { "sqDiv", 3 }, { "sqTgt", 0 }, { "sqDepth", 100 }, { "sqSmooth", 5 } });
    add ("Movimiento", "Roll Gate Build", { { "sqOn", 1 }, { "sqPat", 6 }, { "sqDiv", 5 }, { "sqTgt", 0 }, { "sqDepth", 100 } });
    add ("Movimiento", "Wah Secuenciado", { { "sqOn", 1 }, { "sqPat", 9 }, { "sqDiv", 3 }, { "sqTgt", 1 }, { "sqDepth", 100 }, { "sqSmooth", 40 }, { "dist", 20 } });
    add ("Movimiento", "Pulso Con Eco", { { "sqOn", 1 }, { "ecOn", 1 }, { "sqPat", 8 }, { "sqDiv", 1 }, { "sqTgt", 0 }, { "sqDepth", 100 }, { "ecDiv", 3 }, { "ecFb", 50 }, { "ecMix", 40 } });
    add ("Retro", "Vinilo Viejo", { { "wobble", 15 }, { "noise", 25 }, { "crackle", 60 }, { "fType", 1 }, { "fCut", 8000 } });
    add ("Retro", "Cassette Gastado", { { "wobble", 55 }, { "magnetic", 50 }, { "noise", 30 }, { "fType", 1 }, { "fCut", 7000 } });
    add ("Retro", "Sampler 12 Bit", { { "bits", 12 }, { "downs", 3 }, { "fType", 1 }, { "fCut", 10000 } });
    add ("Retro", "Sampler 8 Bit", { { "bits", 8 }, { "downs", 5 } });
    add ("Retro", "Radio AM", { { "dist", 30 }, { "noise", 40 }, { "fType", 3 }, { "fCut", 1400 }, { "fRes", 35 } });
    add ("Retro", "VHS Derretido", { { "wobble", 70 }, { "magnetic", 45 }, { "noise", 30 }, { "fType", 1 }, { "fCut", 5500 }, { "width", 70 } });
    add ("Retro", "Videojuego", { { "bits", 4 }, { "downs", 12 } });
    add ("Retro", "Cinta Que Se Muere", { { "wobble", 40 }, { "magnetic", 95 }, { "noise", 20 } });
    add ("Retro", "Disco Rayado", { { "lpOn", 1 }, { "lpDiv", 3 }, { "lpProb", 40 }, { "lpRep", 3 }, { "crackle", 70 }, { "noise", 15 } });
    add ("Retro", "Mareo", { { "wobble", 100 }, { "chaos", 70 } });
    add ("Distorsion", "Calida", { { "dist", 35 }, { "distType", 0 } });
    add ("Distorsion", "Fuzz", { { "dist", 70 }, { "distType", 1 }, { "fType", 1 }, { "fCut", 7000 } });
    add ("Distorsion", "Wavefolder", { { "dist", 60 }, { "distType", 2 } });
    add ("Distorsion", "Octava Rectificada", { { "dist", 65 }, { "distType", 3 } });
    add ("Distorsion", "Fold Con Filtro Vivo", { { "dist", 60 }, { "distType", 2 }, { "fType", 1 }, { "fCut", 2000 }, { "fRes", 50 }, { "fLfoRate", 0.4f }, { "fLfoAmt", 60 } });
    add ("Distorsion", "Destruccion Digital", { { "dist", 80 }, { "distType", 1 }, { "bits", 6 }, { "downs", 3 } });
    add ("Distorsion", "Distorsion Ring", { { "dist", 50 }, { "distType", 0 }, { "rgFreq", 220 }, { "rgMix", 40 } });
    add ("Distorsion", "Fuzz Secuenciado", { { "sqOn", 1 }, { "dist", 75 }, { "distType", 1 }, { "sqPat", 0 }, { "sqDiv", 3 }, { "sqTgt", 1 }, { "sqDepth", 90 } });
    add ("Espacios", "Nebulosa", { { "grOn", 1 }, { "grPitch", 7 }, { "grSize", 260 }, { "grDens", 16 }, { "grFb", 40 }, { "grMix", 60 }, { "space", 65 }, { "wobble", 20 } });
    add ("Espacios", "Espacio Profundo", { { "grOn", 1 }, { "ecOn", 1 }, { "grSize", 320 }, { "grDens", 12 }, { "grFb", 45 }, { "grMix", 55 }, { "ecDiv", 0 }, { "ecFb", 60 }, { "ecMix", 30 }, { "space", 70 }, { "spSize", 95 } });
    add ("Espacios", "Catedral Granular", { { "grOn", 1 }, { "grSize", 400 }, { "grDens", 20 }, { "grMix", 55 }, { "space", 80 }, { "spSize", 100 }, { "fType", 1 }, { "fCut", 5000 } });
    add ("Espacios", "Pad De Cualquier Cosa", { { "grOn", 1 }, { "grSize", 500 }, { "grDens", 30 }, { "grScat", 30 }, { "grFb", 60 }, { "grMix", 90 }, { "space", 60 }, { "spSize", 90 } });
    add ("Espacios", "Shimmer Abajo", { { "grOn", 1 }, { "grPitch", -12 }, { "grSize", 260 }, { "grDens", 16 }, { "grFb", 50 }, { "grMix", 60 }, { "space", 60 } });
    add ("Espacios", "Espacio Resonante", { { "rsOn", 1 }, { "rsChord", 1 }, { "rsKey", 2 }, { "rsOct", 3 }, { "rsDecay", 80 }, { "rsMix", 45 }, { "space", 70 }, { "spSize", 90 } });
    add ("Espacios", "Ambiente Roto", { { "glOn", 1 }, { "glDiv", 1 }, { "glProb", 50 }, { "glStut", 0 }, { "glRev", 80 }, { "glGate", 0 }, { "glStop", 0 }, { "crackle", 30 }, { "space", 55 }, { "bits", 12 } });
    add ("Espacios", "Infinito", { { "grOn", 1 }, { "ecOn", 1 }, { "grSize", 500 }, { "grDens", 35 }, { "grScat", 10 }, { "grFb", 85 }, { "grMix", 80 }, { "ecDiv", 0 }, { "ecFb", 85 }, { "ecMix", 30 }, { "space", 75 }, { "spSize", 100 } });
    add ("Transiciones", "Riser Granular", { { "grOn", 1 }, { "grPitch", 12 }, { "grSize", 80 }, { "grDens", 45 }, { "grFb", 65 }, { "grMix", 75 }, { "fType", 2 }, { "fCut", 400 }, { "fLfoRate", 0.05f }, { "fLfoAmt", 60 } });
    add ("Transiciones", "Caida De Cinta", { { "glOn", 1 }, { "glDiv", 0 }, { "glProb", 100 }, { "glStut", 0 }, { "glRev", 0 }, { "glGate", 0 }, { "glStop", 100 } });
    add ("Transiciones", "Rebobinado", { { "glOn", 1 }, { "glDiv", 0 }, { "glProb", 100 }, { "glStut", 0 }, { "glRev", 100 }, { "glGate", 0 }, { "glStop", 0 }, { "space", 30 } });
    add ("Transiciones", "Build Repeat 1/32", { { "lpOn", 1 }, { "lpDiv", 4 }, { "lpProb", 100 }, { "lpRep", 16 }, { "lpPitch", 1 }, { "lpFilt", 0 } });
    add ("Transiciones", "Bajada Al Abismo", { { "lpOn", 1 }, { "ecOn", 1 }, { "lpDiv", 2 }, { "lpProb", 100 }, { "lpRep", 8 }, { "lpPitch", -1.5f }, { "lpDecay", 20 }, { "lpFilt", 40 }, { "ecDiv", 4 }, { "ecPitch", -12 }, { "ecFb", 60 }, { "ecMix", 35 } });
    add ("Transiciones", "Barrido Filtro Gate", { { "sqOn", 1 }, { "sqPat", 5 }, { "sqDiv", 0 }, { "sqTgt", 1 }, { "sqDepth", 100 }, { "sqSmooth", 90 } });
    add ("Voces", "Doble Granular", { { "grOn", 1 }, { "grSize", 140 }, { "grDens", 20 }, { "grRand", 0.3f }, { "grScat", 12 }, { "grMix", 45 }, { "grSpread", 100 }, { "width", 150 } });
    add ("Voces", "Voz Fantasma Octava", { { "grOn", 1 }, { "grPitch", 12 }, { "grSize", 120 }, { "grDens", 18 }, { "grMix", 45 }, { "space", 35 } });
    add ("Voces", "Voz Robot Ring", { { "rgFreq", 140 }, { "rgMix", 65 }, { "fType", 3 }, { "fCut", 1800 }, { "fRes", 30 } });
    add ("Voces", "Adlib Eco Ping Pong", { { "ecOn", 1 }, { "ecDiv", 3 }, { "ecFb", 50 }, { "ecPP", 100 }, { "ecTone", 30 }, { "ecMix", 45 } });
    add ("Voces", "Stutter Fin De Frase", { { "glOn", 1 }, { "glDiv", 4 }, { "glProb", 40 }, { "glStut", 100 }, { "glRev", 0 }, { "glGate", 0 }, { "glStop", 0 }, { "glRepeat", 4 } });
    add ("Voces", "Voz Radio Rota", { { "dist", 35 }, { "magnetic", 30 }, { "noise", 25 }, { "crackle", 20 }, { "fType", 3 }, { "fCut", 1600 }, { "fRes", 35 } });
    add ("Voces", "Voz Resonante Menor", { { "rsOn", 1 }, { "rsChord", 2 }, { "rsKey", 9 }, { "rsOct", 4 }, { "rsDecay", 55 }, { "rsMix", 40 } });
    add ("Voces", "Voz Gate Trance", { { "sqOn", 1 }, { "sqPat", 0 }, { "sqDiv", 3 }, { "sqTgt", 0 }, { "sqDepth", 85 }, { "sqSmooth", 20 }, { "space", 30 } });
    add ("Drums", "Break Destruido", { { "glOn", 1 }, { "glDiv", 4 }, { "glProb", 70 }, { "glRepeat", 6 }, { "dist", 45 }, { "distType", 1 }, { "bits", 10 } });
    add ("Drums", "Rolls De Snare", { { "lpOn", 1 }, { "lpDiv", 3 }, { "lpProb", 60 }, { "lpRep", 8 }, { "lpPitch", 0.5f } });
    add ("Drums", "Drums Lo-Fi Crunch", { { "bits", 11 }, { "downs", 3 }, { "dist", 30 }, { "crackle", 25 }, { "fType", 1 }, { "fCut", 8000 } });
    add ("Drums", "Bus Paralelo Sucio", { { "mix", 45 }, { "dist", 65 }, { "distType", 1 }, { "magnetic", 40 } });
    add ("Drums", "Hats Granulares", { { "grOn", 1 }, { "grSize", 25 }, { "grDens", 50 }, { "grScat", 35 }, { "grMix", 55 }, { "grSpread", 100 }, { "fType", 2 }, { "fCut", 900 } });
    add ("Drums", "Drums En Movimiento", { { "sqOn", 1 }, { "sqPat", 7 }, { "sqDiv", 3 }, { "sqTgt", 1 }, { "sqDepth", 90 }, { "sqSmooth", 20 } });
    add ("Drums", "Drums Metalicos", { { "rsOn", 1 }, { "rsChord", 7 }, { "rsKey", 6 }, { "rsOct", 4 }, { "rsDecay", 50 }, { "rsBright", 90 }, { "rsMix", 45 } });
    add ("Drums", "Drums Dub", { { "ecOn", 1 }, { "ecDiv", 3 }, { "ecFb", 65 }, { "ecTone", -50 }, { "ecWarp", 30 }, { "ecMix", 40 }, { "space", 25 } });
}

void NebulaProcessor::prepareToPlay (double sampleRate, int block)
{
    fs = sampleRate;
    gSize = (int) (fs * 4.0); rSize = (int) (fs * 4.0); wSize = (int) (fs * 0.06);
    for (int c = 0; c < 2; ++c)
    {
        gBuf[c].assign ((size_t) gSize, 0.0f);
        rBuf[c].assign ((size_t) rSize, 0.0f);
        wBuf[c].assign ((size_t) wSize, 0.0f);
        tapeLp[c].reset(); noiseHp[c].reset(); dc[c].prepare (fs);
        ic1[c] = ic2[c] = 0; holdS[c] = 0; hissLp[c] = 0;
    }
    gW = rW = wW = 0; slicePos = 0; sliceLen = 0; action = -1;
    for (auto& g : grains) g.active = false;
    nextGrain = 0; dropEnv = dropTarget = 1.0f;
    eSize = (int) (fs * 2.6); lSize = (int) (fs * 3.2);
    for (int c = 0; c < 2; ++c)
    {
        eBuf[c].assign ((size_t) eSize, 0.0f); eSh[c].prep(); eLp[c] = eHp[c] = 0;
        lBuf[c].assign ((size_t) lSize, 0.0f); lLp[c] = 0;
        for (int k = 0; k < 4; ++k) { rsBuf[c][k].assign ((size_t) (fs / 30.0) + 8, 0.0f); rsLp[c][k] = 0; }
        sqLp[c][0] = sqLp[c][1] = 0;
    }
    eW = 0; eModPh = 0; lPhrasePos = 0; lPhraseLen = 0; lActive = false; rsW = 0; ringPh = 0;
    clock = 0; sqVal = 0; sqPan = 0; inEnv = 0; crackle = 0;
    reverb.setSampleRate (fs); reverb.reset();
    dry.setSize (2, juce::jmax (16, block));
}

static inline float readBuf (const std::vector<float>& b, float pos) noexcept
{
    const int size = (int) b.size();
    while (pos < 0) pos += (float) size; if (pos >= (float) size) pos -= (float) size;
    while (pos >= (float) size) pos -= (float) size;
    const int i0 = (int) pos, i1 = (i0 + 1) % size;
    const float f = pos - (float) i0;
    return b[(size_t) i0] + (b[(size_t) i1] - b[(size_t) i0]) * f;
}

void NebulaProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals nd;
    const int n = buffer.getNumSamples();
    const int nch = juce::jmin (2, getTotalNumInputChannels(), buffer.getNumChannels());
    if (nch == 0 || n == 0) return;
    if (dry.getNumSamples() < n) dry.setSize (2, n, false, false, true);
    for (int c = 0; c < 2; ++c) dry.copyFrom (c, 0, buffer, juce::jmin (c, nch - 1), 0, n);

    // tempo del DAW (120 si no hay)
    double bpm = 120.0;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
            if (auto b = pos->getBpm()) bpm = juce::jlimit (40.0, 300.0, *b);

    const float chaos = val ("chaos") * 0.01f;
    constexpr float twoPiC = juce::MathConstants<float>::twoPi;
    // ---- GLITCH params
    const bool glOn = on ("glOn");
    const int newSlice = juce::jmax (64, (int) (60.0 / bpm * divBeats[idx ("glDiv")] * fs));
    const float prob = juce::jlimit (0.0f, 1.0f, val ("glProb") * 0.01f * (0.6f + 0.8f * chaos));
    const float wSt = val ("glStut"), wRe = val ("glRev"), wGa = val ("glGate"), wSp = val ("glStop");
    const float wSum = wSt + wRe + wGa + wSp;
    const int repeats = (int) val ("glRepeat");
    const float glMix = val ("glMix") * 0.01f;
    // ---- GRAIN params
    const bool grOn = on ("grOn");
    const float grLen = val ("grSize") * 0.001f * (float) fs;
    const float dens = val ("grDens");
    const float pitch = val ("grPitch"), pRand = val ("grRand") * (0.5f + chaos);
    const float scat = val ("grScat") * 0.01f * (0.5f + chaos);
    const float grRev = val ("grRev") * 0.01f, grFb = val ("grFb") * 0.01f;
    const float spread = val ("grSpread") * 0.01f, grMix = val ("grMix") * 0.01f;
    // ---- COLOR params
    const float wob = val ("wobble") * 0.01f;
    const float bits = val ("bits");
    const int downs = juce::jmax (1, (int) std::round (val ("downs")));
    const float dist = val ("dist") * 0.01f;
    const int dType = idx ("distType");
    const float mag = val ("magnetic") * 0.01f, noiseAmt = val ("noise") * 0.01f, crk = val ("crackle") * 0.01f;
    for (int c = 0; c < 2; ++c)
    {
        tapeLp[c].setLowPass (fs, 16000.0 - 9000.0 * mag, 0.6);
        noiseHp[c].setHighPass (fs, 400.0);
    }
    // ---- FILTER params
    const int fType = idx ("fType");
    const float fCut = val ("fCut"), fRes = val ("fRes") * 0.01f;
    const float lfoRate = val ("fLfoRate"), lfoAmt = val ("fLfoAmt") * 0.01f;
    const float k = 2.0f - 1.95f * fRes;   // amortiguamiento (menos = mas resonancia)
    // ---- ECHO
    const bool ecOn = on ("ecOn");
    static const float ecBeats[8] = { 2.0f, 1.5f, 1.0f, 0.75f, 0.5f, 1.0f / 3.0f, 0.375f, 0.25f };
    const float ecLen = juce::jlimit (64.0f, (float) eSize - 8.0f, (float) (60.0 / bpm * ecBeats[idx ("ecDiv")] * fs));
    const float ecFb = val ("ecFb") * 0.01f, ecRatio = std::pow (2.0f, val ("ecPitch") / 12.0f), ecPP = val ("ecPP") * 0.01f;
    const float ecTone = val ("ecTone") * 0.01f, ecWarp = val ("ecWarp") * 0.01f, ecMix = val ("ecMix") * 0.01f;
    const float ecLpC = std::exp (-twoPiC * (ecTone < 0 ? 12000.0f * std::pow (0.06f, -ecTone) : 14000.0f) / (float) fs);
    const float ecHpC = std::exp (-twoPiC * (ecTone > 0 ? 60.0f + 1800.0f * ecTone : 40.0f) / (float) fs);
    // ---- LOOP
    const bool lpOn = on ("lpOn");
    static const float lpBeats[5] = { 2.0f, 1.0f, 0.5f, 0.25f, 0.125f };
    const int lpSlice = juce::jlimit (64, lSize / 2 - 8, (int) (60.0 / bpm * lpBeats[idx ("lpDiv")] * fs));
    const float lpProb = val ("lpProb") * 0.01f; const int lpRep = (int) val ("lpRep");
    const float lpPitch = val ("lpPitch"), lpDecay = val ("lpDecay") * 0.01f, lpFilt = val ("lpFilt") * 0.01f, lpMix = val ("lpMix") * 0.01f;
    // ---- RESONADOR / RING
    const bool rsOn = on ("rsOn");
    static const float chords[8][4] = { {0,12,24,36}, {0,7,12,19}, {0,3,7,12}, {0,4,7,12}, {0,5,7,12}, {0,3,7,10}, {0,4,7,11}, {0,2,3,7} };
    float rsLen[4];
    { const int ch_ = idx ("rsChord"); const float root = 12.0f * (val ("rsOct") + 1.0f) + (float) idx ("rsKey");
      for (int k = 0; k < 4; ++k) rsLen[k] = juce::jlimit (2.0f, (float) rsBuf[0][0].size() - 4.0f, (float) fs / (440.0f * std::pow (2.0f, (root + chords[ch_][k] - 69.0f) / 12.0f))); }
    const float rsFb = 0.85f + 0.145f * val ("rsDecay") * 0.01f;
    const float rsDampC = std::exp (-twoPiC * (1500.0f + 15000.0f * val ("rsBright") * 0.01f) / (float) fs);
    const float rsMix = val ("rsMix") * 0.01f;
    const float rgInc = twoPiC * val ("rgFreq") / (float) fs, rgMix = val ("rgMix") * 0.01f;
    // ---- STEP SEQ
    const bool sqOn = on ("sqOn");
    static const float sqBeats[6] = { 1.0f, 0.5f, 1.0f / 3.0f, 0.25f, 1.0f / 6.0f, 0.125f };
    const double sqStep = 60.0 / bpm * sqBeats[idx ("sqDiv")] * fs;
    const int sqPat = idx ("sqPat"), sqTgt = idx ("sqTgt");
    const float sqDepth = val ("sqDepth") * 0.01f;
    const float sqSm = coefMs (1.0 + val ("sqSmooth") * 0.01f * sqStep / fs * 1000.0 * 0.8, fs);
    // posicion de la grilla: la del DAW si esta corriendo
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
            if (pos->getIsPlaying()) if (auto ppq = pos->getPpqPosition()) clock = *ppq * 60.0 / bpm * fs;
    const float envRel = coefMs (1500.0, fs);
    // ---- SPACE / OUT
    const float space = val ("space") * 0.01f;
    juce::Reverb::Parameters rp;
    rp.roomSize = 0.4f + 0.59f * val ("spSize") * 0.01f; rp.damping = 0.35f; rp.width = 1.0f;
    rp.wetLevel = 1.0f; rp.dryLevel = 0.0f;
    reverb.setParameters (rp);
    const float width = val ("width") * 0.01f, mix = val ("mix") * 0.01f, outG = dbToGain (val ("output"));

    float* ch[2] = { buffer.getWritePointer (0), buffer.getWritePointer (nch > 1 ? 1 : 0) };
    float inPk = 0, colAcc = 0;
    const float twoPi = juce::MathConstants<float>::twoPi;

    for (int s = 0; s < n; ++s)
    {
        float x[2] = { dry.getSample (0, s), dry.getSample (1, s) };
        inPk = juce::jmax (inPk, std::abs (x[0]), std::abs (x[1]));
        { const float lv = juce::jmax (std::abs (x[0]), std::abs (x[1])); inEnv = lv > inEnv ? lv : lv + envRel * (inEnv - lv); }
        const float texGate = juce::jlimit (0.0f, 1.0f, inEnv * 12.0f);

        // ================= GLITCH =================
        gBuf[0][(size_t) gW] = x[0]; gBuf[1][(size_t) gW] = x[1];
        if (glOn)
        {
            if (slicePos >= sliceLen)
            {
                // nueva porcion: decidir accion
                sliceLen = newSlice; slicePos = 0; sliceStartW = gW;
                action = -1;
                if (wSum > 0.01f && rnd.nextFloat() < prob)
                {
                    float r = rnd.nextFloat() * wSum;
                    action = r < wSt ? 0 : (r < wSt + wRe ? 1 : (r < wSt + wRe + wGa ? 2 : 3));
                    const int rep = juce::jlimit (2, 16, repeats + (chaos > 0.5f ? rnd.nextInt (3) - 1 : 0));
                    stutterLen = juce::jmax (32, sliceLen / rep);
                    stopSpeed = 1.0f; stopPos = 0.0f;
                    glitchEvent = action; glitchFlash = 1.0f;
                }
            }
            if (action >= 0)
            {
                float y[2] = { x[0], x[1] };
                switch (action)
                {
                    case 0: // STUTTER: repite el comienzo de la porcion (la porcion anterior ya grabada)
                    {
                        const int off = slicePos % stutterLen;
                        const float env = juce::jmin (1.0f, juce::jmin ((float) off, (float) (stutterLen - off)) / 48.0f);
                        const float pos = (float) (sliceStartW - sliceLen + off);
                        for (int c = 0; c < 2; ++c) y[c] = readBuf (gBuf[c], pos) * env;
                        break;
                    }
                    case 1: // REVERSE: la porcion anterior al reves
                    {
                        const float pos = (float) (sliceStartW - slicePos - 1);
                        const float env = juce::jmin (1.0f, juce::jmin ((float) slicePos, (float) (sliceLen - slicePos)) / 64.0f);
                        for (int c = 0; c < 2; ++c) y[c] = readBuf (gBuf[c], pos) * env;
                        break;
                    }
                    case 2: // GATE: corta en sub-pasos
                    {
                        const int sub = juce::jmax (16, sliceLen / 4);
                        const bool open = ((slicePos / sub) % 2) == 0;
                        for (int c = 0; c < 2; ++c) y[c] = open ? x[c] : 0.0f;
                        break;
                    }
                    default: // TAPE STOP: la velocidad cae a cero
                    {
                        stopSpeed = juce::jmax (0.0f, 1.0f - (float) slicePos / (float) sliceLen);
                        stopPos += stopSpeed;
                        const float pos = (float) (sliceStartW - sliceLen) + stopPos;
                        for (int c = 0; c < 2; ++c) y[c] = readBuf (gBuf[c], pos) * juce::jmin (1.0f, stopSpeed * 4.0f);
                        break;
                    }
                }
                for (int c = 0; c < 2; ++c) x[c] += (y[c] - x[c]) * glMix;
            }
            ++slicePos;
        }
        if (++gW >= gSize) gW = 0;

        // ================= GRAIN =================
        if (grOn)
        {
            float gl = 0, gr = 0;
            // disparar granos
            nextGrain -= 1.0f;
            if (nextGrain <= 0)
            {
                nextGrain = (float) fs / dens * (1.0f + (rnd.nextFloat() - 0.5f) * chaos);
                for (auto& g : grains)
                    if (! g.active)
                    {
                        const float semis = pitch + (rnd.nextFloat() * 2 - 1) * pRand;
                        const float ratio = std::pow (2.0f, semis / 12.0f);
                        const bool rev = rnd.nextFloat() < grRev;
                        g.inc = rev ? -ratio : ratio;
                        g.len = grLen;
                        const float need = grLen * juce::jmax (1.0f, ratio) + 64.0f;
                        const float back = need + scat * (float) fs * 1.5f * rnd.nextFloat();
                        g.pos = (float) rW - back + (rev ? grLen * ratio : 0.0f);
                        g.age = 0;
                        const float p = (rnd.nextFloat() * 2 - 1) * spread;
                        g.panL = std::sqrt (0.5f * (1.0f - p)); g.panR = std::sqrt (0.5f * (1.0f + p));
                        g.active = true;
                        break;
                    }
            }
            int active = 0;
            for (auto& g : grains)
            {
                if (! g.active) continue;
                const float t = g.age / g.len;
                const float w = 0.5f - 0.5f * std::cos (twoPi * t);   // ventana Hann
                const float v = 0.5f * (readBuf (rBuf[0], g.pos) + readBuf (rBuf[1], g.pos)) * w;
                gl += v * g.panL * 1.41f; gr += v * g.panR * 1.41f;
                g.pos += g.inc; g.age += 1.0f; ++active;
                if (g.age >= g.len) g.active = false;
            }
            const float norm = 1.0f / std::sqrt (juce::jmax (1.0f, dens * grLen / (float) fs));
            gl *= norm; gr *= norm;
            // grabar (con feedback de los granos)
            const float fbG = grFb * 0.85f / juce::jmax (1.0f, std::sqrt (dens * grLen / (float) fs));
            rBuf[0][(size_t) rW] = x[0] + std::tanh (gl * fbG);
            rBuf[1][(size_t) rW] = x[1] + std::tanh (gr * fbG);
            x[0] += (gl - x[0]) * grMix * 0.85f + gl * grMix * 0.15f;
            x[1] += (gr - x[1]) * grMix * 0.85f + gr * grMix * 0.15f;
        }
        else { rBuf[0][(size_t) rW] = x[0]; rBuf[1][(size_t) rW] = x[1]; }
        if (++rW >= rSize) rW = 0;

        // ================= COLOR =================
        // WOBBLE: wow lento + flutter rapido con algo de azar
        if (wob > 0.001f)
        {
            wBuf[0][(size_t) wW] = x[0]; wBuf[1][(size_t) wW] = x[1];
            wowPh += twoPi * 0.6f / (float) fs; if (wowPh > twoPi) wowPh -= twoPi;
            flutPh += twoPi * 7.0f / (float) fs; if (flutPh > twoPi) flutPh -= twoPi;
            flutNoise += 0.0005f * ((rnd.nextFloat() * 2 - 1) - flutNoise * 0.2f) * (1.0f + chaos * 3.0f);
            const float d = (float) fs * (0.006f + wob * (0.004f * std::sin (wowPh) + 0.0007f * std::sin (flutPh) + 0.004f * flutNoise));
            for (int c = 0; c < 2; ++c) x[c] = readBuf (wBuf[c], (float) wW - juce::jlimit (2.0f, (float) wSize - 2.0f, d));
            if (++wW >= wSize) wW = 0;
        }
        // DIGITAL: sample & hold + bits
        if (downs > 1)
        {
            if (holdC <= 0) { holdS[0] = x[0]; holdS[1] = x[1]; holdC = downs; }
            --holdC;
            x[0] = holdS[0]; x[1] = holdS[1];
        }
        if (bits < 15.9f)
        {
            const float q = std::pow (2.0f, bits - 1.0f);
            for (auto& v : x) v = std::round (v * q) / q;
        }
        // DISTORSION
        if (dist > 0.001f)
        {
            const float g = 1.0f + dist * 20.0f;
            for (int c = 0; c < 2; ++c)
            {
                const float v = x[c] * g;
                float y;
                switch (dType)
                {
                    case 1:  y = juce::jlimit (-1.0f, 1.0f, v * 1.5f) * 0.7f + std::tanh (v) * 0.3f; break;    // FUZZ
                    case 2:  y = std::sin (v * 0.9f); break;                                                    // FOLD
                    case 3:  y = std::abs (std::tanh (v)) * 1.4f; break;                                 // RECT (octava arriba)
                    default: y = std::tanh (v + 0.2f * v * v / (1.0f + v * v)); break;                          // WARM
                }
                y = dc[c].process (y);
                x[c] += (y / (1.0f + dist * 2.0f) * 1.6f - x[c]) * juce::jmin (1.0f, dist * 1.5f);
            }
        }
        // MAGNETICO: saturacion de cinta, agudos que se pierden y caidas de nivel
        if (mag > 0.001f)
        {
            if (rnd.nextFloat() < 0.00002f * (1.0f + chaos * 4.0f) * mag) dropTarget = 1.0f - mag * (0.4f + 0.5f * rnd.nextFloat());
            if (dropEnv < 1.0f && rnd.nextFloat() < 0.0005f) dropTarget = 1.0f;
            dropEnv += (dropTarget - dropEnv) * 0.002f;
            for (int c = 0; c < 2; ++c)
            {
                float v = std::tanh (x[c] * (1.0f + mag * 2.0f)) / (1.0f + mag);
                x[c] = tapeLp[c].process (v) * dropEnv;
            }
        }
        // RUIDO: hiss + crackle de vinilo
        if (noiseAmt > 0.001f || crk > 0.001f)
        {
            if (crk > 0.001f && rnd.nextFloat() < 0.0004f * crk * (1.0f + chaos)) crackle = (rnd.nextFloat() * 2 - 1) * 0.6f * crk * texGate;
            for (int c = 0; c < 2; ++c)
            {
                const float wn = rnd.nextFloat() * 2 - 1;
                hissLp[c] += 0.25f * (wn - hissLp[c]);
                x[c] += noiseHp[c].process (hissLp[c]) * noiseAmt * 0.05f * texGate + crackle;
            }
            crackle *= 0.85f;
        }

        // ================= FILTER (SVF) =================
        if (fType > 0)
        {
            lfoPh += twoPi * lfoRate / (float) fs; if (lfoPh > twoPi) lfoPh -= twoPi;
            const float cut = juce::jlimit (30.0f, (float) fs * 0.45f, fCut * std::pow (2.0f, std::sin (lfoPh) * lfoAmt * 3.0f));
            const float g = std::tan (juce::MathConstants<float>::pi * cut / (float) fs);
            const float a1 = 1.0f / (1.0f + g * (g + k)), a2 = g * a1, a3 = g * a2;
            for (int c = 0; c < 2; ++c)
            {
                const float v3 = x[c] - ic2[c];
                const float v1 = a1 * ic1[c] + a2 * v3;
                const float v2 = ic2[c] + a2 * ic1[c] + a3 * v3;
                ic1[c] = 2.0f * v1 - ic1[c]; ic2[c] = 2.0f * v2 - ic2[c];
                x[c] = fType == 1 ? v2 : (fType == 2 ? x[c] - k * v1 - v2 : v1 * k);
            }
        }


        // ================= LOOP / BEAT REPEAT =================
        if (lpOn)
        {
            const int wp = lPhrasePos % lSize;
            if (lPhrasePos >= lPhraseLen)
            {
                lPhrasePos = 0; lSlice = lpSlice; lPhraseLen = lpSlice * lpRep;
                lActive = rnd.nextFloat() < lpProb;
                if (lActive) { glitchEvent = 0; glitchFlash = 1.0f; }
            }
            const int rep = lPhrasePos / juce::jmax (1, lSlice), off = lPhrasePos - rep * lSlice;
            if (lPhrasePos < lSlice) { lBuf[0][(size_t) off] = x[0]; lBuf[1][(size_t) off] = x[1]; }
            if (lActive && rep > 0)
            {
                const float ratio = std::pow (2.0f, lpPitch * rep / 12.0f);
                float pos = off * ratio; while (pos >= (float) lSlice) pos -= (float) lSlice;
                int i0 = (int) pos; if (i0 >= lSlice) i0 -= lSlice; const float fr = juce::jlimit (0.0f, 1.0f, pos - (float) i0); const int i1 = (i0 + 1) % lSlice;
                const float edge = juce::jmin (1.0f, juce::jmin ((float) off, (float) (lSlice - off)) / 48.0f);
                const float g = std::pow (1.0f - lpDecay * 0.6f, (float) rep) * edge;
                const float lc = std::exp (-twoPiC * juce::jmax (200.0f, 16000.0f * std::pow (1.0f - lpFilt * 0.9f, (float) rep)) / (float) fs);
                for (int c = 0; c < 2; ++c)
                {
                    float v = (lBuf[c][(size_t) i0] + fr * (lBuf[c][(size_t) i1] - lBuf[c][(size_t) i0])) * g;
                    lLp[c] = v + lc * (lLp[c] - v);
                    x[c] += ((lpFilt > 0.001f ? lLp[c] : v) - x[c]) * lpMix;
                }
            }
            juce::ignoreUnused (wp);
            ++lPhrasePos;
        }

        // ================= RESONADOR =================
        if (rsOn && rsMix > 0.001f)
        {
            const int rn = (int) rsBuf[0][0].size();
            for (int c = 0; c < 2; ++c)
            {
                float acc = 0;
                for (int k = 0; k < 4; ++k)
                {
                    float r = (float) rsW - rsLen[k]; if (r < 0) r += (float) rn;
                    int i0 = (int) r; if (i0 >= rn) i0 -= rn; const float fr = juce::jlimit (0.0f, 1.0f, r - (float) i0);
                    const float v = rsBuf[c][k][(size_t) i0] + fr * (rsBuf[c][k][(size_t) ((i0 + 1) % rn)] - rsBuf[c][k][(size_t) i0]);
                    rsLp[c][k] = v + rsDampC * (rsLp[c][k] - v);
                    rsBuf[c][k][(size_t) rsW] = std::tanh (x[c] * 0.3f + rsLp[c][k] * rsFb);
                    acc += v;
                }
                x[c] += (acc * 0.45f - x[c]) * rsMix;
            }
            rsW = (rsW + 1) % rn;
        }
        if (rgMix > 0.001f)
        {
            ringPh += rgInc; if (ringPh > twoPiC) ringPh -= twoPiC;
            const float m = std::sin (ringPh);
            for (auto& v : x) v += (v * m * 1.4f - v) * rgMix;
        }

        // ================= ECHO =================
        if (ecOn)
        {
            eModPh += twoPiC * 0.35f / (float) fs; if (eModPh > twoPiC) eModPh -= twoPiC;
            const float d = ecLen * (1.0f + ecWarp * 0.012f * std::sin (eModPh));
            float rr = (float) eW - d; while (rr < 0) rr += (float) eSize;
            int i0 = (int) rr; if (i0 >= eSize) i0 -= eSize; const float fr = juce::jlimit (0.0f, 1.0f, rr - (float) i0); const int i1 = (i0 + 1) % eSize;
            float y[2];
            for (int c = 0; c < 2; ++c) y[c] = eBuf[c][(size_t) i0] + fr * (eBuf[c][(size_t) i1] - eBuf[c][(size_t) i0]);
            float fb[2];
            for (int c = 0; c < 2; ++c)
            {
                float v = std::abs (ecRatio - 1.0f) > 0.001f ? eSh[c].run (y[c], ecRatio, 0.05f * (float) fs) : y[c];
                eLp[c] = v + ecLpC * (eLp[c] - v);
                eHp[c] = eLp[c] + ecHpC * (eHp[c] - eLp[c]);
                fb[c] = std::tanh ((eLp[c] - eHp[c] * (ecTone > 0 ? 1.0f : 0.0f)) * ecFb * 1.05f);
            }
            // ping-pong: cruza la realimentacion y entra mono por la izquierda
            const float inM = 0.5f * (x[0] + x[1]);
            eBuf[0][(size_t) eW] = (x[0] * (1.0f - ecPP) + inM * ecPP) + fb[1] * ecPP + fb[0] * (1.0f - ecPP);
            eBuf[1][(size_t) eW] = x[1] * (1.0f - ecPP) + fb[0] * ecPP + fb[1] * (1.0f - ecPP);
            if (++eW >= eSize) eW = 0;
            for (int c = 0; c < 2; ++c) x[c] += y[c] * ecMix * 1.1f - x[c] * ecMix * 0.35f;
        }

        // ================= STEP SEQ =================
        if (sqOn)
        {
            const int stp = (int) std::floor (clock / sqStep) & 15;
            const float tgt = kSeq[sqPat][stp];
            sqVal = tgt + sqSm * (sqVal - tgt);
            switch (sqTgt)
            {
                case 0: { const float g = 1.0f - sqDepth * (1.0f - sqVal); x[0] *= g; x[1] *= g; break; }
                case 1:
                {
                    const float cut = 180.0f * std::pow (2.0f, sqVal * 6.5f);
                    const float gg = std::tan (juce::MathConstants<float>::pi * juce::jmin (cut, (float) fs * 0.45f) / (float) fs);
                    for (int c = 0; c < 2; ++c)
                    {   // 2 polos en cascada
                        const float a = gg / (1.0f + gg);
                        sqLp[c][0] += a * (x[c] - sqLp[c][0]); sqLp[c][1] += a * (sqLp[c][0] - sqLp[c][1]);
                        x[c] += (sqLp[c][1] * 1.1f - x[c]) * sqDepth;
                    }
                    break;
                }
                case 2:
                {
                    const float p = (sqVal * 2.0f - 1.0f) * sqDepth;
                    const float m = 0.5f * (x[0] + x[1]);
                    x[0] = x[0] * (1.0f - std::max (0.0f, p)) + m * std::max (0.0f, -p) * 0.4f;
                    x[1] = x[1] * (1.0f - std::max (0.0f, -p)) + m * std::max (0.0f, p) * 0.4f;
                    break;
                }
                default:
                {
                    const float q = std::pow (2.0f, 3.0f + 9.0f * (1.0f - sqVal * sqDepth));
                    for (auto& v : x) v = std::round (v * q) / q;
                    break;
                }
            }
        }
        clock += 1.0;
        ch[0][s] = x[0]; if (nch > 1) ch[1][s] = x[1];
        colAcc = juce::jmax (colAcc, std::abs (x[0]));
    }

    // ================= SPACE =================
    juce::AudioBuffer<float> wetBuf (2, n);
    for (int c = 0; c < 2; ++c) wetBuf.copyFrom (c, 0, buffer, juce::jmin (c, nch - 1), 0, n);
    if (space > 0.001f)
    {
        juce::AudioBuffer<float> rv; rv.makeCopyOf (wetBuf);
        reverb.processStereo (rv.getWritePointer (0), rv.getWritePointer (1), n);
        for (int c = 0; c < 2; ++c) { wetBuf.applyGain (c, 0, n, 1.0f - space * 0.4f); wetBuf.addFrom (c, 0, rv, c, 0, n, space * 0.6f); }
    }

    // ================= SALIDA =================
    float outPk = 0;
    for (int s = 0; s < n; ++s)
    {
        float l = wetBuf.getSample (0, s), r = wetBuf.getSample (1, s);
        const float m = 0.5f * (l + r), sd = 0.5f * (l - r) * width;
        l = m + sd; r = m - sd;
        for (int c = 0; c < nch; ++c)
        {
            float y = (dry.getSample (c, s) + ((c == 0 ? l : r) - dry.getSample (c, s)) * mix) * outG;
            const float a = std::abs (y);
            if (a > 0.9f) y = (y < 0 ? -1.0f : 1.0f) * (0.9f + 0.1f * std::tanh ((a - 0.9f) / 0.1f));   // limitador suave
            ch[c][s] = y;
            outPk = juce::jmax (outPk, std::abs (y));
        }
    }
    if (nch == 1 && buffer.getNumChannels() > 1) buffer.copyFrom (1, 0, buffer, 0, 0, n);

    // ---- datos para la pantalla
    for (int i = 0; i < maxGrains; ++i)
    {
        const auto& g = grains[i];
        float back = (float) rW - g.pos; while (back < 0) back += (float) rSize; if (back >= (float) rSize) back -= (float) rSize;
        grainView[(size_t) i] = { g.active ? juce::jlimit (0.0f, 1.0f, back / (float) (fs * 1.6)) : -1.0f,
                                  std::log2 (std::abs (g.inc) + 1e-6f) * 12.0f, (g.panR - g.panL), g.active ? g.age / g.len : 0.0f };
    }
    colorEnergy = wob + (16.0f - bits) / 14.0f + (downs - 1) / 39.0f + dist + mag + noiseAmt + crk;
    mIn.pushMax (gainToDb (inPk));
    mOut.pushMax (gainToDb (outPk));
}

juce::AudioProcessorEditor* NebulaProcessor::createEditor()
{
    zfc::setTheme (zfc::spaceTheme);
    return new NebulaEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new NebulaProcessor(); }
