#include "Processor.h"
#include "Editor.h"

using namespace zf;

const juce::StringArray& DarkVerbProcessor::typeNames()
{
    static const juce::StringArray t { "ROOM", "HALL", "PLATE", "CHAMBER", "CATHEDRAL", "SPRING",
                                       "SHIMMER", "GATED", "REVERSE", "LO-FI", "INFINITE", "BLOOM" };
    return t;
}

namespace
{
    enum { tRoom, tHall, tPlate, tChamber, tCath, tSpring, tShimmer, tGated, tReverse, tLofi, tInf, tBloom };
    struct TypeDef { float sizeScale, diffScale, dampBias, bassBias, modBias; int er; };
    //                                size  diff  damp  bass  mod  er
    const TypeDef kTypes[12] = { { 0.45f, 0.9f, 0.10f, 1.0f, 0.3f, 0 },   // room
                                 { 1.20f, 1.0f, 0.00f, 1.2f, 0.6f, 1 },   // hall
                                 { 0.70f, 1.3f,-0.25f, 0.8f, 0.4f,-1 },   // plate (sin tempranas, brillante, densa)
                                 { 0.60f, 1.1f,-0.10f, 1.0f, 0.3f, 2 },   // chamber
                                 { 2.10f, 1.0f, 0.10f, 1.4f, 0.7f, 3 },   // cathedral
                                 { 0.30f, 0.5f, 0.15f, 0.6f, 0.2f,-1 },   // spring
                                 { 1.40f, 1.0f,-0.05f, 1.0f, 0.8f, 1 },   // shimmer
                                 { 0.55f, 1.2f, 0.00f, 1.0f, 0.2f, 4 },   // gated
                                 { 0.80f, 1.0f, 0.05f, 1.0f, 0.3f, 5 },   // reverse
                                 { 0.75f, 0.9f, 0.30f, 1.1f, 1.0f, 0 },   // lo-fi
                                 { 1.60f, 1.0f, 0.05f, 1.0f, 0.9f, 1 },   // infinite
                                 { 1.30f, 1.0f, 0.00f, 1.1f, 0.6f, 1 } }; // bloom
    // reflexiones tempranas: tiempo (ms), ganancia, paneo (-1..1)
    struct Tap { float ms, g, pan; };
    const Tap kER[6][14] = {
        { {3.1f,.80f,-.6f},{5.3f,.72f,.5f},{7.9f,.66f,-.3f},{10.2f,.60f,.7f},{12.7f,.52f,-.8f},{15.1f,.46f,.2f},{17.9f,.41f,-.1f},{21.3f,.36f,.6f},{24.6f,.31f,-.5f},{28.0f,.27f,.4f},{31.7f,.22f,-.7f},{35.2f,.18f,.1f},{39.1f,.15f,.8f},{43.0f,.12f,-.2f} },
        { {9.0f,.70f,-.7f},{14.5f,.64f,.6f},{19.8f,.58f,-.2f},{26.1f,.52f,.8f},{31.9f,.47f,-.6f},{38.4f,.42f,.3f},{44.7f,.37f,-.4f},{51.2f,.33f,.7f},{57.9f,.29f,-.8f},{63.5f,.25f,.1f},{69.8f,.22f,-.3f},{75.1f,.19f,.5f},{81.6f,.16f,-.6f},{88.0f,.13f,.4f} },
        { {1.9f,.90f,.4f},{3.4f,.82f,-.5f},{4.8f,.74f,.6f},{6.6f,.68f,-.7f},{8.1f,.62f,.2f},{9.9f,.57f,-.2f},{11.6f,.52f,.8f},{13.8f,.47f,-.6f},{15.7f,.43f,.3f},{18.2f,.38f,-.4f},{20.6f,.34f,.7f},{23.3f,.30f,-.8f},{26.1f,.26f,.1f},{29.0f,.22f,-.1f} },
        { {18.f,.60f,-.8f},{31.f,.57f,.7f},{43.f,.54f,-.3f},{57.f,.50f,.5f},{68.f,.47f,-.6f},{81.f,.44f,.2f},{94.f,.40f,-.1f},{108.f,.37f,.8f},{119.f,.33f,-.7f},{131.f,.30f,.4f},{142.f,.27f,-.4f},{155.f,.24f,.6f},{168.f,.21f,-.2f},{181.f,.18f,.3f} },
        // gated: denso y plano, se corta en seco (~120 ms)
        { {4.f,.55f,-.7f},{12.f,.56f,.6f},{20.f,.57f,-.3f},{29.f,.58f,.8f},{37.f,.58f,-.6f},{46.f,.59f,.2f},{55.f,.59f,-.2f},{63.f,.60f,.5f},{72.f,.60f,-.8f},{81.f,.60f,.3f},{90.f,.58f,-.4f},{99.f,.55f,.7f},{108.f,.48f,-.5f},{117.f,.35f,.1f} },
        // reverse: crece en vez de caer (programa reverse clasico)
        { {20.f,.06f,-.6f},{45.f,.09f,.5f},{70.f,.13f,-.3f},{95.f,.17f,.7f},{120.f,.22f,-.8f},{145.f,.27f,.2f},{170.f,.33f,-.1f},{195.f,.39f,.6f},{220.f,.46f,-.5f},{245.f,.54f,.4f},{270.f,.62f,-.7f},{295.f,.71f,.1f},{320.f,.80f,.8f},{345.f,.90f,-.2f} } };
    const float kBase[8] = { 37.1f, 41.3f, 47.9f, 53.3f, 59.7f, 67.1f, 73.9f, 83.3f };
    const float kDiff[4] = { 4.77f, 3.59f, 12.73f, 9.31f };
    const float kBloom[4] = { 31.f, 47.f, 67.f, 89.f };
}

Layout DarkVerbProcessor::layout()
{
    Layout l;
    l.add (pChoice ("type",    "Algorithm", typeNames(), 1));
    l.add (pFloat ("predelay", "Pre-Delay", rangeSkew (0.0f, 500.0f, 60.0f), 20.0f, "ms", 0));
    l.add (pFloat ("size",     "Size",      { 0.0f, 100.0f, 1.0f }, 60.0f, "%", 0));
    l.add (pFloat ("decay",    "Decay",     rangeSkew (0.1f, 60.0f, 4.0f), 3.0f, "s", 1));
    l.add (pFloat ("diffuse",  "Diffusion", { 0.0f, 100.0f, 1.0f }, 70.0f, "%", 0));
    l.add (pFloat ("early",    "Early Ref", { 0.0f, 100.0f, 1.0f }, 40.0f, "%", 0));
    l.add (pFloat ("dark",     "Darkness",  { 0.0f, 100.0f, 1.0f }, 45.0f, "%", 0));
    l.add (pFloat ("lowcut",   "Low Cut",   rangeSkew (20.0f, 1000.0f, 150.0f), 100.0f, "Hz", 0));
    l.add (pFloat ("bass",     "Bass Decay",{ 0.3f, 2.5f, 0.01f }, 1.0f, "x", 2));
    l.add (pFloat ("mod",      "Modulation",{ 0.0f, 100.0f, 1.0f }, 30.0f, "%", 0));
    l.add (pFloat ("modRate",  "Mod Rate",  rangeSkew (0.05f, 6.0f, 0.8f), 0.6f, "Hz", 2));
    l.add (pFloat ("shimmer",  "Shimmer",   { 0.0f, 100.0f, 1.0f }, 0.0f, "%", 0));
    l.add (pChoice ("shPitch", "Shimmer Pitch", { "+12", "+7", "+19", "+24", "-12" }, 0));
    l.add (pFloat ("bloom",    "Bloom",     { 0.0f, 100.0f, 1.0f }, 0.0f, "%", 0));
    l.add (pFloat ("lofi",     "Lo-Fi",     { 0.0f, 100.0f, 1.0f }, 0.0f, "%", 0));
    l.add (pFloat ("gate",     "Gate Time", rangeSkew (30.0f, 800.0f, 200.0f), 180.0f, "ms", 0));
    l.add (pFloat ("drive",    "Drive",     { 0.0f, 24.0f, 0.1f }, 0.0f, "dB"));
    l.add (pFloat ("duck",     "Ducking",   { 0.0f, 100.0f, 1.0f }, 0.0f, "%", 0));
    l.add (pFloat ("width",    "Width",     { 0.0f, 150.0f, 1.0f }, 100.0f, "%", 0));
    l.add (pBool  ("freeze",   "Freeze",    false));
    l.add (pFloat ("mix",      "Mix",       { 0.0f, 100.0f, 1.0f }, 30.0f, "%", 0));
    l.add (pFloat ("output",   "Output",    { -24.0f, 12.0f, 0.1f }, 0.0f, "dB"));
    return l;
}

DarkVerbProcessor::DarkVerbProcessor()
    : ProcessorBase (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                      .withOutput ("Output", juce::AudioChannelSet::stereo(), true), layout(), "DarkVerb")
{
    // type: 0 room 1 hall 2 plate 3 chamber 4 cathedral 5 spring 6 shimmer 7 gated 8 reverse 9 lofi 10 infinite 11 bloom
    using P = std::vector<std::pair<juce::String, float>>;
    auto add = [this] (const char* cat, const char* nm, int type, P v)
    {
        v.insert (v.begin(), { "type", (float) type });
        factory.push_back ({ cat, nm, v });
    };
    // ROOMS
    add ("Rooms", "Booth Vocal Seco",     0, { {"size",15},{"decay",0.35f},{"early",70},{"dark",40},{"mix",18},{"diffuse",60} });
    add ("Rooms", "Pieza De Madera",      0, { {"size",35},{"decay",0.8f},{"early",60},{"dark",55},{"bass",1.3f},{"mix",22} });
    add ("Rooms", "Room De Bateria",      0, { {"size",50},{"decay",1.1f},{"early",80},{"dark",30},{"lowcut",180},{"drive",4},{"mix",28} });
    add ("Rooms", "Garage Crudo",         0, { {"size",60},{"decay",1.6f},{"early",85},{"dark",20},{"diffuse",35},{"drive",8},{"mix",30} });
    add ("Rooms", "Sotano Oscuro",        0, { {"size",45},{"decay",1.3f},{"early",55},{"dark",85},{"bass",1.8f},{"lowcut",60},{"mix",30} });
    add ("Rooms", "Baño De Azulejos",     0, { {"size",25},{"decay",1.4f},{"early",90},{"dark",5},{"diffuse",30},{"mix",25} });
    add ("Rooms", "Rap Room Pegado",      0, { {"size",30},{"decay",0.6f},{"early",50},{"dark",50},{"lowcut",250},{"duck",60},{"mix",20} });
    add ("Rooms", "Living Ancho",         0, { {"size",70},{"decay",1.0f},{"early",40},{"dark",45},{"width",150},{"mix",25} });
    // HALLS
    add ("Halls", "Hall De Concierto",    1, { {"size",80},{"decay",2.8f},{"predelay",25},{"early",45},{"dark",40},{"mix",28} });
    add ("Halls", "Hall Oscuro Grande",   1, { {"size",95},{"decay",5.5f},{"predelay",40},{"dark",80},{"bass",1.6f},{"mix",32} });
    add ("Halls", "Hall Vocal Brillante", 1, { {"size",70},{"decay",2.2f},{"predelay",60},{"dark",10},{"lowcut",300},{"duck",45},{"mix",24} });
    add ("Halls", "Hall Lento Modulado",  1, { {"size",85},{"decay",4.0f},{"mod",80},{"modRate",0.25f},{"dark",50},{"mix",35} });
    add ("Halls", "Hall Pad Ancho",       1, { {"size",100},{"decay",7.0f},{"width",150},{"dark",55},{"mod",50},{"mix",45} });
    add ("Halls", "Hall Corto Pop",       1, { {"size",50},{"decay",1.5f},{"predelay",15},{"dark",30},{"mix",20} });
    add ("Halls", "Hall Saturado",        1, { {"size",80},{"decay",3.5f},{"drive",14},{"dark",60},{"mix",30} });
    add ("Halls", "Hall Lejano",          1, { {"size",90},{"decay",4.5f},{"predelay",180},{"early",10},{"dark",70},{"lowcut",400},{"mix",40} });
    // PLATES
    add ("Plates", "Plate Vocal Clasico", 2, { {"size",55},{"decay",1.8f},{"predelay",30},{"dark",25},{"lowcut",200},{"mix",22} });
    add ("Plates", "Plate Snare 80s",     2, { {"size",45},{"decay",1.4f},{"dark",5},{"diffuse",95},{"lowcut",250},{"mix",30} });
    add ("Plates", "Plate Oscura",        2, { {"size",65},{"decay",2.6f},{"dark",75},{"bass",1.4f},{"mix",28} });
    add ("Plates", "Plate Larga RnB",     2, { {"size",80},{"decay",3.8f},{"predelay",70},{"dark",35},{"mod",45},{"duck",50},{"mix",26} });
    add ("Plates", "Plate Metalica",      2, { {"size",30},{"decay",2.0f},{"dark",0},{"diffuse",40},{"mod",0},{"mix",30} });
    add ("Plates", "Plate Trap Adlib",    2, { {"size",60},{"decay",2.2f},{"predelay",90},{"dark",20},{"lowcut",450},{"width",140},{"mix",35} });
    add ("Plates", "Plate Tibia",         2, { {"size",50},{"decay",1.2f},{"dark",55},{"mix",18} });
    add ("Plates", "Plate Sucia",         2, { {"size",55},{"decay",2.0f},{"drive",16},{"lofi",30},{"dark",50},{"mix",30} });
    // CHAMBERS
    add ("Chambers", "Camara Abbey",      3, { {"size",60},{"decay",1.9f},{"early",65},{"dark",35},{"mix",25} });
    add ("Chambers", "Camara De Eco",     3, { {"size",75},{"decay",2.6f},{"early",85},{"diffuse",50},{"dark",30},{"mix",28} });
    add ("Chambers", "Camara Soul 60s",   3, { {"size",55},{"decay",1.6f},{"early",70},{"dark",60},{"lowcut",220},{"mix",26} });
    add ("Chambers", "Camara Piedra",     3, { {"size",80},{"decay",3.2f},{"early",75},{"dark",15},{"bass",1.2f},{"mix",30} });
    add ("Chambers", "Camara Chica",      3, { {"size",25},{"decay",0.9f},{"early",80},{"dark",40},{"mix",22} });
    add ("Chambers", "Camara Boom Bap",   3, { {"size",50},{"decay",1.3f},{"early",60},{"dark",65},{"drive",6},{"lofi",20},{"mix",24} });
    // CATHEDRAL
    add ("Cathedral", "Catedral",         4, { {"size",90},{"decay",8.0f},{"predelay",50},{"early",50},{"dark",40},{"mix",35} });
    add ("Cathedral", "Iglesia De Pueblo",4, { {"size",60},{"decay",4.5f},{"early",60},{"dark",50},{"mix",30} });
    add ("Cathedral", "Cripta",           4, { {"size",70},{"decay",6.0f},{"early",40},{"dark",90},{"bass",2.0f},{"mix",40} });
    add ("Cathedral", "Coro Celestial",   4, { {"size",100},{"decay",12.0f},{"predelay",80},{"dark",20},{"mod",60},{"lowcut",300},{"mix",45} });
    add ("Cathedral", "Catedral Lejana",  4, { {"size",95},{"decay",9.0f},{"predelay",250},{"early",15},{"dark",65},{"mix",50} });
    add ("Cathedral", "Ruinas Gothicas",  4, { {"size",85},{"decay",10.0f},{"drive",10},{"dark",75},{"lofi",25},{"mix",45} });
    // SPRING
    add ("Spring", "Spring Guitarra",     5, { {"size",40},{"decay",1.8f},{"dark",20},{"lowcut",250},{"mix",30} });
    add ("Spring", "Spring Dub",          5, { {"size",55},{"decay",3.5f},{"dark",30},{"lowcut",300},{"drive",8},{"mix",45} });
    add ("Spring", "Spring Chico Boing",  5, { {"size",20},{"decay",1.0f},{"dark",0},{"lowcut",400},{"mix",35} });
    add ("Spring", "Spring Oscuro",       5, { {"size",45},{"decay",2.5f},{"dark",70},{"lowcut",150},{"mix",35} });
    add ("Spring", "Spring Surf",         5, { {"size",60},{"decay",2.8f},{"dark",10},{"lowcut",350},{"mod",40},{"mix",40} });
    add ("Spring", "Spring Roto",         5, { {"size",40},{"decay",2.0f},{"drive",20},{"lofi",40},{"dark",40},{"mix",40} });
    // SHIMMER
    add ("Shimmer", "Shimmer Octava",     6, { {"size",90},{"decay",7.0f},{"shimmer",45},{"dark",30},{"mod",60},{"mix",40} });
    add ("Shimmer", "Shimmer Quinta",     6, { {"size",85},{"decay",6.0f},{"shimmer",40},{"shPitch",1},{"dark",35},{"mix",40} });
    add ("Shimmer", "Shimmer Cielo",      6, { {"size",100},{"decay",8.0f},{"shimmer",60},{"shPitch",2},{"dark",20},{"lowcut",350},{"mix",50} });
    add ("Shimmer", "Shimmer Oscuro",     6, { {"size",90},{"decay",8.0f},{"shimmer",35},{"shPitch",4},{"dark",75},{"bass",1.5f},{"mix",45} });
    add ("Shimmer", "Shimmer Sutil Voz",  6, { {"size",70},{"decay",3.5f},{"shimmer",20},{"predelay",60},{"duck",55},{"lowcut",300},{"mix",25} });
    add ("Shimmer", "Shimmer Doble Oct",  6, { {"size",95},{"decay",9.0f},{"shimmer",50},{"shPitch",3},{"dark",25},{"mix",45} });
    add ("Shimmer", "Shimmer Pad Bloom",  6, { {"size",100},{"decay",8.0f},{"shimmer",45},{"bloom",70},{"mod",70},{"mix",55} });
    add ("Shimmer", "Shimmer Lofi",       6, { {"size",80},{"decay",6.0f},{"shimmer",40},{"lofi",55},{"dark",50},{"mix",45} });
    // GATED
    add ("Gated", "Gated Snare 80s",      7, { {"size",55},{"decay",2.5f},{"gate",180},{"dark",15},{"lowcut",200},{"mix",40} });
    add ("Gated", "Gated Corto",          7, { {"size",40},{"decay",1.5f},{"gate",80},{"dark",30},{"mix",40} });
    add ("Gated", "Gated Largo",          7, { {"size",70},{"decay",4.0f},{"gate",450},{"dark",25},{"mix",40} });
    add ("Gated", "Gated Oscuro",         7, { {"size",60},{"decay",3.0f},{"gate",250},{"dark",80},{"drive",8},{"mix",45} });
    add ("Gated", "Gated Kick Room",      7, { {"size",35},{"decay",1.8f},{"gate",120},{"dark",55},{"bass",1.6f},{"lowcut",40},{"mix",35} });
    add ("Gated", "Gated Vocal Chop",     7, { {"size",50},{"decay",2.0f},{"gate",60},{"dark",10},{"lowcut",400},{"mix",45} });
    // REVERSE
    add ("Reverse", "Reverse Clasico",    8, { {"size",60},{"decay",2.0f},{"early",90},{"dark",30},{"mix",40} });
    add ("Reverse", "Reverse Vocal",      8, { {"size",50},{"decay",1.5f},{"early",100},{"predelay",30},{"lowcut",300},{"mix",45} });
    add ("Reverse", "Reverse Oscuro",     8, { {"size",70},{"decay",3.0f},{"early",85},{"dark",80},{"mix",45} });
    add ("Reverse", "Reverse Swell Largo",8, { {"size",90},{"decay",5.0f},{"early",80},{"bloom",60},{"dark",40},{"mix",50} });
    add ("Reverse", "Reverse Brillante",  8, { {"size",45},{"decay",1.2f},{"early",100},{"dark",0},{"lowcut",500},{"mix",45} });
    add ("Reverse", "Reverse Saturado",   8, { {"size",60},{"decay",2.5f},{"early",90},{"drive",16},{"lofi",30},{"mix",45} });
    // LO-FI
    add ("Lo-Fi", "Cassette Verb",        9, { {"size",65},{"decay",2.5f},{"lofi",50},{"dark",55},{"mod",70},{"mix",35} });
    add ("Lo-Fi", "Vinilo Hundido",       9, { {"size",75},{"decay",3.5f},{"lofi",65},{"dark",70},{"lowcut",250},{"mix",40} });
    add ("Lo-Fi", "Radio AM Verb",        9, { {"size",50},{"decay",2.0f},{"lofi",80},{"dark",40},{"lowcut",600},{"mix",45} });
    add ("Lo-Fi", "Sampler 12 Bit",       9, { {"size",60},{"decay",2.2f},{"lofi",90},{"dark",30},{"mix",40} });
    add ("Lo-Fi", "Lofi Bedroom",         9, { {"size",40},{"decay",1.4f},{"lofi",40},{"dark",65},{"drive",6},{"mix",30} });
    add ("Lo-Fi", "Video Juego Viejo",    9, { {"size",55},{"decay",2.8f},{"lofi",100},{"dark",10},{"lowcut",400},{"mix",45} });
    // INFINITE
    add ("Infinite", "Infinito Oscuro",   10, { {"size",100},{"decay",60},{"dark",75},{"mod",60},{"mix",50} });
    add ("Infinite", "Infinito Brillante",10, { {"size",90},{"decay",60},{"dark",15},{"lowcut",350},{"mix",45} });
    add ("Infinite", "Drone Shimmer",     10, { {"size",100},{"decay",60},{"shimmer",35},{"dark",40},{"mix",55} });
    add ("Infinite", "Pad Infinito Bloom", 10, { {"size",100},{"decay",60},{"bloom",90},{"dark",50},{"width",150},{"mix",60} });
    add ("Infinite", "Nube Infinita Lofi",10, { {"size",80},{"decay",60},{"lofi",55},{"dark",55},{"mod",80},{"mix",50} });
    // BLOOM
    add ("Bloom", "Bloom Suave",          11, { {"size",80},{"decay",5.0f},{"bloom",70},{"dark",40},{"mix",40} });
    add ("Bloom", "Bloom Gigante",        11, { {"size",100},{"decay",10.0f},{"bloom",100},{"dark",45},{"mod",60},{"mix",50} });
    add ("Bloom", "Bloom Vocal Aire",     11, { {"size",70},{"decay",3.5f},{"bloom",50},{"predelay",50},{"dark",15},{"lowcut",350},{"duck",50},{"mix",30} });
    add ("Bloom", "Bloom Oscuro",         11, { {"size",90},{"decay",7.0f},{"bloom",85},{"dark",85},{"bass",1.7f},{"mix",45} });
    add ("Bloom", "Bloom Ancho Piano",    11, { {"size",85},{"decay",6.0f},{"bloom",60},{"width",150},{"dark",35},{"mix",40} });
    add ("Bloom", "Bloom Saturado",       11, { {"size",80},{"decay",5.5f},{"bloom",75},{"drive",14},{"dark",55},{"mix",40} });
    add ("Bloom", "Bloom Ducking Trap",   11, { {"size",90},{"decay",6.0f},{"bloom",80},{"duck",85},{"dark",30},{"lowcut",300},{"mix",45} });
}

void DarkVerbProcessor::prepareToPlay (double sr, int block)
{
    fs = sr;
    for (int i = 0; i < N; ++i) { line[i].assign ((size_t) (0.75 * fs) + 64, 0.0f); w[i] = 0; lp[i] = lo[i] = 0; modPh[i] = (float) i * 0.77f; }
    for (int c = 0; c < 2; ++c)
    {
        pre[c].assign ((size_t) (0.9 * fs) + 8, 0.0f);
        for (int a = 0; a < NAP; ++a) { diff[c][a].b.assign ((size_t) (0.06 * fs), 0.0f); diff[c][a].w = 0; }
        for (int a = 0; a < NBL; ++a) { bloomAp[c][a].b.assign ((size_t) (0.12 * fs), 0.0f); bloomAp[c][a].w = 0; }
        for (auto& v : spring[c]) v = 0;
        inHp[c].reset(); outLp[c].reset(); outHp[c].reset(); lofiLp[c].reset();
    }
    preW = 0;
    shBuf.assign (8192, 0.0f); shW = 0; shD = 0; shFb = 0;
    holdL = holdR = holdPh = 0; duckEnv = gateEnv = 0; gateGain = 1; gateHold = 0; limEnv = 0; swell = 0;
    juce::ignoreUnused (block);
}

void DarkVerbProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals nd;
    const int n = buffer.getNumSamples(), nch = juce::jmin (2, buffer.getNumChannels());
    if (nch == 0) { buffer.clear(); return; }
    for (int c = getTotalNumInputChannels(); c < buffer.getNumChannels(); ++c) buffer.clear (c, 0, n);

    const int type = juce::jlimit (0, 11, idx ("type"));
    const auto& T = kTypes[type];
    const bool freeze = on ("freeze");
    const float size01 = val ("size") * 0.01f;
    float decay = val ("decay");
    const bool infinite = type == tInf;
    if (infinite) decay = juce::jmax (decay, 40.0f);
    const float dark = juce::jlimit (0.0f, 1.0f, val ("dark") * 0.01f + T.dampBias);
    const float bassM = val ("bass") * T.bassBias;
    const float diffuse = juce::jlimit (0.0f, 0.85f, val ("diffuse") * 0.01f * 0.75f * T.diffScale);
    const float early = val ("early") * 0.01f;
    const float modAmt = juce::jlimit (0.0f, 1.0f, val ("mod") * 0.01f * (0.5f + T.modBias));
    const float modRate = val ("modRate");
    float shimmer = val ("shimmer") * 0.01f; if (type == tShimmer) shimmer = juce::jmax (shimmer, 0.3f);
    float bloom = val ("bloom") * 0.01f;     if (type == tBloom) bloom = juce::jmax (bloom, 0.6f);
    float lofi = val ("lofi") * 0.01f;       if (type == tLofi) lofi = juce::jmax (lofi, 0.4f);
    const float shRatio = std::pow (2.0f, std::array<float,5> { 12, 7, 19, 24, -12 }[(size_t) juce::jlimit (0, 4, idx ("shPitch"))] / 12.0f);
    const float drive = juce::Decibels::decibelsToGain (val ("drive"));
    const float duck = val ("duck") * 0.01f;
    const float width = val ("width") * 0.01f;
    const float mix = val ("mix") * 0.01f;
    const float outG = juce::Decibels::decibelsToGain (val ("output"));
    const int preS = juce::jlimit (1, (int) pre[0].size() - 2, (int) (val ("predelay") * 0.001 * fs));

    // longitudes de las lineas
    const float scale = (0.25f + 1.75f * size01) * T.sizeScale;
    float L[N], gHi[N], gLo[N];
    float gAvg = 0;
    const float maxLen = (float) line[0].size() - 40.0f;
    for (int i = 0; i < N; ++i)
    {
        L[i] = juce::jlimit (8.0f, maxLen, kBase[i] * 0.001f * scale * (float) fs);
        const float secs = L[i] / (float) fs;
        gHi[i] = freeze ? 1.0f : std::pow (10.0f, -3.0f * secs / decay);
        gLo[i] = freeze ? 1.0f : juce::jmin (0.9995f, std::pow (10.0f, -3.0f * secs / (decay * bassM)));
        if (! freeze) gHi[i] = juce::jmin (gHi[i], 0.9995f);
        gAvg += gHi[i] / N;
    }
    for (int c = 0; c < 2; ++c)
    {
        for (int a = 0; a < NAP; ++a) diff[c][a].d = juce::jlimit (1, (int) diff[c][a].b.size() - 1, (int) (kDiff[a] * (c ? 1.13f : 1.0f) * (0.5f + size01) * 0.001f * fs));
        for (int a = 0; a < NBL; ++a) bloomAp[c][a].d = juce::jlimit (1, (int) bloomAp[c][a].b.size() - 1, (int) (kBloom[a] * (c ? 1.07f : 1.0f) * 0.001f * fs));
        inHp[c].set (fs, val ("lowcut"), 0.707f);
        outLp[c].set (fs, freeze ? 16000.0 : 18000.0 * std::pow (0.08, (double) dark), 0.6f);
        outHp[c].set (fs, type == tSpring ? 220.0 : 25.0, 0.707f);
        lofiLp[c].set (fs, 9000.0 * std::pow (0.25, (double) lofi), 0.8f);
    }
    // amortiguamiento dentro del tanque (1 polo)
    const float dampHz = freeze ? 20000.0f : 16000.0f * std::pow (0.07f, dark);
    const float dampC = std::exp (-2.0f * juce::MathConstants<float>::pi * dampHz / (float) fs);
    const float loC = std::exp (-2.0f * juce::MathConstants<float>::pi * 250.0f / (float) fs);
    const float modDepth = modAmt * 0.0035f * (float) fs * (0.4f + size01);
    const float modInc = juce::MathConstants<float>::twoPi * modRate / (float) fs;
    // ganancia de la cola: compensa en parte la energia de colas largas
    float wetNorm = std::pow (juce::jmax (1.0e-4f, 1.0f - gAvg * gAvg), 0.3f) * 1.6f;
    if (infinite || freeze) wetNorm *= 0.6f;
    const float inGain = freeze ? 0.0f : (infinite ? 0.35f : 1.0f);
    const float spA = 0.55f + 0.2f * size01;
    const float shWin = 0.045f * (float) fs;
    const int shN = (int) shBuf.size();
    const float gateT = val ("gate") * 0.001f * (float) fs;
    const float duckAtk = coefMs (10.0, fs), duckRel = coefMs (250.0, fs);
    const float gateClose = coefMs (12.0, fs), gateOpen = coefMs (1.0, fs);
    const float limRel = coefMs (150.0, fs);
    const int pl = (int) pre[0].size();
    const float lofiStep = lofi > 0.01f ? 1.0f + lofi * 7.0f : 1.0f;
    const float bits = std::pow (2.0f, 16.0f - lofi * 10.0f);
    const auto* er = T.er >= 0 ? kER[T.er] : nullptr;
    const float erG = early * 0.55f;
    const float swellC = coefMs (type == tReverse ? 220.0 : 5.0, fs);

    float pin = 0; for (int c = 0; c < nch; ++c) pin = juce::jmax (pin, buffer.getMagnitude (c, 0, n));
    mIn.pushMax (gainToDb (pin));
    float wetPk = 0;
    bool bad = false;

    for (int s = 0; s < n; ++s)
    {
        const float xl = buffer.getSample (0, s), xr = buffer.getSample (nch > 1 ? 1 : 0, s);
        const float lvl = juce::jmax (std::abs (xl), std::abs (xr));
        duckEnv = lvl > duckEnv ? lvl + duckAtk * (duckEnv - lvl) : lvl + duckRel * (duckEnv - lvl);

        pre[0][(size_t) preW] = xl; pre[1][(size_t) preW] = xr;
        int rp = preW - preS; if (rp < 0) rp += pl;
        float il = inHp[0].hp (pre[0][(size_t) rp]), ir = inHp[1].hp (pre[1][(size_t) rp]);
        if (drive > 1.01f) { il = std::tanh (il * drive) / std::sqrt (drive); ir = std::tanh (ir * drive) / std::sqrt (drive); }

        // tempranas (desde el pre-delay)
        float el = 0, eR = 0;
        if (er != nullptr && erG > 0.001f)
            for (int k = 0; k < NER; ++k)
            {
                int tp = rp - (int) (er[k].ms * 0.001f * (0.6f + 0.8f * size01) * (float) fs); while (tp < 0) tp += pl;
                const float v = 0.5f * (pre[0][(size_t) tp] + pre[1][(size_t) tp]) * er[k].g;
                el += v * (1.0f - er[k].pan); eR += v * (1.0f + er[k].pan);
            }
        el *= erG; eR *= erG;

        il *= inGain; ir *= inGain;
        // resorte: cascada dispersiva
        if (type == tSpring)
        {
            float a = il, b = ir;
            for (int k = 0; k < NSP; ++k)
            {
                const float ya = spring[0][k] - spA * a; spring[0][k] = a + spA * ya; a = ya;
                const float yb = spring[1][k] - spA * b; spring[1][k] = b + spA * yb; b = yb;
            }
            il = a; ir = b;
        }
        // difusion de entrada
        for (int a = 0; a < NAP; ++a) { il = diff[0][a].run (il, diffuse); ir = diff[1][a].run (ir, diffuse); }
        // bloom: difusores largos en serie que hacen crecer la cola
        if (bloom > 0.01f)
        {
            float bl = il, br = ir;
            for (int a = 0; a < NBL; ++a) { bl = bloomAp[0][a].run (bl, 0.62f); br = bloomAp[1][a].run (br, 0.62f); }
            il = il * (1.0f - bloom) + bl * bloom * 1.2f; ir = ir * (1.0f - bloom) + br * bloom * 1.2f;
        }
        // shimmer: realimenta la cola subida de tono
        const float shIn = shFb * shimmer * 0.30f;
        il += shIn; ir += shIn;

        // tanque
        float o[N], sum = 0;
        for (int i = 0; i < N; ++i)
        {
            modPh[i] += modInc * (0.7f + 0.11f * i); if (modPh[i] > juce::MathConstants<float>::twoPi) modPh[i] -= juce::MathConstants<float>::twoPi;
            const int sz = (int) line[i].size();
            float rpos = (float) w[i] - L[i] - modDepth * (1.0f + std::sin (modPh[i])) * 0.5f;
            while (rpos < 0) rpos += (float) sz;
            int i0 = (int) rpos; if (i0 >= sz) i0 -= sz; const float fr = rpos - (float) i0;
            const int i1 = (i0 + 1) % sz;
            float v = line[i][(size_t) i0] + fr * (line[i][(size_t) i1] - line[i][(size_t) i0]);
            lp[i] = v + dampC * (lp[i] - v);                      // agudos que se apagan
            lo[i] = lp[i] + loC * (lo[i] - lp[i]);                  // division graves/medios
            o[i] = lo[i] * gLo[i] + (lp[i] - lo[i]) * gHi[i];
            sum += o[i];
        }
        const float hh = sum * (2.0f / N);
        for (int i = 0; i < N; ++i)
        {
            float fb = o[i] - hh + ((i & 1) ? ir : il) * ((i & 2) ? -0.5f : 0.5f);
            line[i][(size_t) w[i]] = fb;
            w[i] = (w[i] + 1) % (int) line[i].size();
        }
        float wl = (o[0] - o[2] + o[4] - o[6] + o[1] * 0.6f) * 0.5f;
        float wr = (o[1] - o[3] + o[5] - o[7] + o[2] * 0.6f) * 0.5f;

        // shimmer pitch shifter (2 cabezas con fundido)
        if (shimmer > 0.001f)
        {
            shBuf[(size_t) shW] = 0.5f * (wl + wr);
            shD += 1.0f - shRatio; if (shD < 0) shD += shWin; if (shD >= shWin) shD -= shWin;
            float acc = 0;
            for (int h = 0; h < 2; ++h)
            {
                float d = shD + h * 0.5f * shWin; if (d >= shWin) d -= shWin;
                const float win = std::sin (juce::MathConstants<float>::pi * d / shWin);
                float rpp = (float) shW - d - 2.0f; while (rpp < 0) rpp += (float) shN;
                int j0 = (int) rpp; if (j0 >= shN) j0 -= shN; const float f = juce::jlimit (0.0f, 1.0f, rpp - (float) j0);
                acc += win * (shBuf[(size_t) j0] + f * (shBuf[(size_t) ((j0 + 1) % shN)] - shBuf[(size_t) j0]));
            }
            shFb = std::tanh (acc * 0.8f);
            shW = (shW + 1) % shN;
        }
        else shFb = 0;

        wl = wl * wetNorm + el; wr = wr * wetNorm + eR;
        wl = outHp[0].hp (outLp[0].lp (wl)); wr = outHp[1].hp (outLp[1].lp (wr));

        // lo-fi: reduccion de frecuencia y bits + banda angosta
        if (lofi > 0.01f)
        {
            holdPh += 1.0f; if (holdPh >= lofiStep) { holdPh -= lofiStep; holdL = wl; holdR = wr; }
            wl = std::round (holdL * bits) / bits; wr = std::round (holdR * bits) / bits;
            wl = lofiLp[0].lp (wl); wr = lofiLp[1].lp (wr);
        }
        // gate (gated): abre con la senal, se corta en seco tras el tiempo
        if (type == tGated)
        {
            if (lvl > 0.03f) gateHold = gateT;
            else gateHold = juce::jmax (0.0f, gateHold - 1.0f);
            const float tgt = gateHold > 0 ? 1.0f : 0.0f;
            gateGain = tgt + (tgt > gateGain ? gateOpen : gateClose) * (gateGain - tgt);
            wl *= gateGain; wr *= gateGain;
        }
        // reverse: la cola entra creciendo
        if (type == tReverse)
        {
            const float tgt = lvl > 0.02f ? 1.0f : 0.0f;
            swell = tgt + swellC * (swell - tgt);
            const float sw = 0.25f + 0.75f * swell * swell;
            wl *= sw; wr *= sw;
        }
        if (duck > 0.001f)
        {
            const float g = 1.0f - duck * juce::jlimit (0.0f, 0.92f, duckEnv * 4.0f);
            wl *= g; wr *= g;
        }
        // ancho
        const float m = 0.5f * (wl + wr), sd = 0.5f * (wl - wr) * width;
        wl = m + sd; wr = m - sd;
        // limitador de la cola a -1 dBFS
        const float pk = juce::jmax (std::abs (wl), std::abs (wr));
        limEnv = pk > limEnv ? pk : pk + limRel * (limEnv - pk);
        const float lg = limEnv > 0.89f ? 0.89f / limEnv : 1.0f;
        wl *= lg; wr *= lg;
        wetPk = juce::jmax (wetPk, pk);

        float yl = (xl * (1.0f - mix) + wl * mix) * outG;
        float yr = (xr * (1.0f - mix) + wr * mix) * outG;
        if (! std::isfinite (yl) || ! std::isfinite (yr)) { bad = true; yl = yr = 0; }
        buffer.setSample (0, s, yl);
        if (nch > 1) buffer.setSample (1, s, yr);
        preW = (preW + 1) % pl;
    }
    if (bad) prepareToPlay (fs, n);
    duckNow.store (duck * juce::jlimit (0.0f, 0.92f, duckEnv * 4.0f));
    wetLevel.store (wetPk);
    float pout = 0; for (int c = 0; c < nch; ++c) pout = juce::jmax (pout, buffer.getMagnitude (c, 0, n));
    mOut.pushMax (gainToDb (pout));
}

juce::AudioProcessorEditor* DarkVerbProcessor::createEditor()
{
    return new DarkVerbEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new DarkVerbProcessor(); }
