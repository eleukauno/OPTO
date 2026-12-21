#pragma once
#include "../HustleAbyss/Samples.h"
#include "../HustleAbyss/Effects.h"
#include <array>

// =====================================================================================
//  ZF VELVET - sintetizador R&B de 4 motores por voz:
//   ANALOG   osciladores analogicos (saw/square/tri/sine + 2do osc, sub, unison, deriva, calor)
//   ELECTRIC piano electrico por modelado (tine FM, campana, ruido mecanico, timbre por velocidad)
//   DIGITAL  wavetable / FM / aditivo con forma armonica y movimiento
//   ORGANIC  samples generados (cuerdas, coros, voces, texturas) + ruido organico y movimiento
//  Filtro (6 tipos), 3 ADSR, 2 LFO, velocidad / mod wheel / aftertouch y matriz de 6 slots.
//  Firmas: VELVET MORPH, SOUL HUMANIZE, DARK COLOR, CHORD RESONANCE, INFINITE TEXTURE.
// =====================================================================================
namespace vv
{
    constexpr int kVoices = 32, kEng = 4;
    inline const char* engId (int e) { static const char* s[] = { "an", "el", "dg", "og" }; return s[e]; }
    inline const char* engName (int e) { static const char* s[] = { "ANALOG", "ELECTRIC", "DIGITAL", "ORGANIC" }; return s[e]; }
    inline const juce::StringArray& engTypes (int e)
    {
        static const juce::StringArray t[4] = {
            { "Saw", "Square", "Triangle", "Sine", "Pulse", "Saw + Square" },
            { "Suitcase", "Stage Tine", "Reed (Wurli)", "Bell EP", "Dark EP", "Toy Tine", "Clav Pluck", "Glass EP" },
            { "WT Glass", "WT Vocal", "WT Metal", "WT Hollow", "WT Digital", "Additive Organ", "FM Bell", "FM Pluck" },
            { "Strings", "Choir", "Ghost Vox", "Air", "Drone", "Glass Pad", "Bowed Metal", "Dark Harp" } };
        return t[e];
    }
    inline int organicInstrument (int t) { static const int m[8] = { 9, 10, 11, 13, 12, 19, 14, 18 }; return m[juce::jlimit (0, 7, t)]; }
    // nombres de las tres perillas extra de cada motor
    inline const char* extraName (int e, int k)
    {
        static const char* n[4][3] = { { "SUB", "DRIFT", "WARMTH" }, { "TINE", "TINE DECAY", "BELL" }, { "POSITION", "SHAPE", "MOTION" }, { "NOISE", "MOVEMENT", "AIR" } };
        return n[e][k];
    }
    inline const juce::StringArray& dests()
    {
        static const juce::StringArray s { "Off", "Pitch", "Cutoff", "Resonance", "Drive", "Volume", "Pan", "Morph", "Analog Level", "Electric Level", "Digital Level", "Organic Level",
                                           "Digital Position", "Tine", "Unison Detune", "LFO1 Depth", "LFO1 Rate", "Texture", "Dark Color" };
        return s;
    }
    enum Dst { dOff, dPitch, dCut, dRes, dDrive, dVol, dPan, dMorph, dAn, dEl, dDg, dOg, dPos, dTine, dDet, dL1Depth, dL1Rate, dTex, dDark, numDst };
    inline const juce::StringArray& sources() { static const juce::StringArray s { "Off", "LFO 1", "LFO 2", "ENV 1", "ENV 2", "Velocity", "Mod Wheel", "Aftertouch", "Key Track", "Random" }; return s; }
    inline const juce::StringArray& lfoWaves() { static const juce::StringArray s { "Sine", "Triangle", "Saw", "Square", "Random", "Smooth Random" }; return s; }
    inline const juce::StringArray& divs() { static const juce::StringArray s { "1/16", "1/8T", "1/8", "1/4T", "1/4", "1/2", "1 Bar", "2 Bars", "4 Bars" }; return s; }
    inline double divBeats (int i) { static const double d[] = { 0.25, 1.0 / 3.0, 0.5, 2.0 / 3.0, 1, 2, 4, 8, 16 }; return d[juce::jlimit (0, 8, i)]; }
    inline const juce::StringArray& filterTypes() { static const juce::StringArray s { "LP12", "LP24", "HP12", "BP", "NOTCH", "LADDER" }; return s; }
    inline const juce::StringArray& morphPairs() { static const juce::StringArray s { "AN+EL  <>  DG+OG", "ANALOG <> DIGITAL", "ELECTRIC <> ORGANIC", "ANALOG <> ORGANIC", "ELECTRIC <> DIGITAL" }; return s; }

    struct Env
    {
        int stage = 0; float v = 0;
        void on() { stage = 1; }
        void off() { if (stage != 0) stage = 4; }
        void kill() { stage = 0; v = 0; }
        inline float next (float aInc, float dCoef, float s, float rCoef) noexcept
        {
            switch (stage)
            {
                case 1: v += aInc; if (v >= 1.0f) { v = 1.0f; stage = 2; } break;
                case 2: v = s + (v - s) * dCoef; if (std::abs (v - s) < 1e-4f) { v = s; stage = 3; } break;
                case 3: v = s; break;
                case 4: v *= rCoef; if (v < 2e-5f) { v = 0; stage = 0; } break;
                default: break;
            }
            return v;
        }
    };

    // tablas de ondas con mipmaps (una por octava) generadas al arrancar
    struct Wavetables
    {
        static constexpr int N = 2048, kTables = 6, kFrames = 8, kMips = 10;
        std::vector<float> data;   // [table][frame][mip][N]
        void build();
        inline const float* get (int t, int f, int m) const noexcept { return data.data() + (size_t) (((t * kFrames + f) * kMips + m) * N); }
        static inline int mipFor (float hz, double fs) noexcept
        {
            // mip m tiene como maximo 512 >> m armonicos
            const float maxH = (float) (fs * 0.45) / juce::jmax (1.0f, hz);
            int m = 0; while (m < kMips - 1 && (float) (512 >> m) > maxH) ++m;
            return m;
        }
    };

    struct Voice
    {
        int note = -1; float vel = 0, velRaw = 0; bool gate = false, sustained = false; juce::uint32 age = 0;
        float pitch = 60, pitchTarget = 60;
        int delaySamples = 0;              // SOUL HUMANIZE timing
        float humTune = 0, randVal = 0;
        Env amp, e1, e2;
        double lph[2] {}; float lfade = 0, lrand[2] {}, lrandPrev[2] {}, lval[2] {};
        // analog
        float ph[7] {}, ph2[7] {}, subPh = 0, drift = 0, driftT = 0; int driftTimer = 0; float uniVar[7] {};
        // electric
        double eph[3] {}, emph[3] {}; float tineEnv = 1, bellEnv = 1, noiseEnv = 0, relThump = 0, elT = 0;
        // digital
        float dph[5] {}, dmph[5] {}, dEnv = 1;
        // organic
        double sPos[3] {}; const ab::Zone* zone = nullptr; bool sDone = true; float orgN = 0, orgBp1 = 0, orgBp2 = 0, thumpLp = 0, mov = 0, movT = 0; int movTimer = 0;
        // filtro
        zf::SVF svf[2]; float lad[4] {};
        juce::uint32 seed = 1;
        bool active() const { return amp.stage != 0 || delaySamples > 0; }
    };

    struct PresetMeta { juce::String desc; };
}

class VelvetProcessor : public zf::SynthBase
{
public:
    VelvetProcessor();
    void prepareToPlay (double fs, int block) override;
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    double getTailLengthSeconds() const override { return 8.0; }
    bool isBusesLayoutSupported (const BusesLayout& l) const override
    {
        const auto o = l.getMainOutputChannelSet();
        return (o == juce::AudioChannelSet::stereo() || o == juce::AudioChannelSet::mono()) && l.getMainInputChannelSet().isDisabled();
    }

    void loadPreset (int i);
    juce::StringArray categories() const;
    std::vector<vv::PresetMeta> meta;

    // interfaz
    juce::MidiKeyboardState keyboard;
    std::array<std::atomic<float>, 512> scope {}; std::atomic<int> scopePos { 0 };
    std::atomic<int> activeVoices { 0 };
    std::atomic<float> lfoOut[2] {}, env1Out { 0 }, env2Out { 0 };
    ab::SampleBank bank;
    std::atomic<float> uiBend { 0 }, uiMod { 0 };   // ruedas de la interfaz
    void requestSamples();

private:
    static zf::Layout layout();
    using AP = std::atomic<float>*;
    static float F (AP p) { return p->load(); }
    static int I (AP p) { return (int) std::lround (p->load()); }
    static bool B (AP p) { return p->load() > 0.5f; }
    struct EP { AP on, type, tune, det, uni, level, x[3], pan; } ep[4];
    AP an2Wave, an2Semi, an2Mix, elNoise, elVelT, dgRatio, ogStart;
    AP master, trim, voicesP, modeP, glide, bendRange, velSens, morph, morphPair, hTime, hVelo, hTune, dark, crRange, crMix, texMix, texRate;
    AP fOn, fType, fCut, fRes, fDrive, fKey;
    AP aA, aD, aS, aR, eA[2], eD[2], eS[2], eR[2], eAmt[2], eDst[2];
    AP lW[2], lRate[2], lSync[2], lDiv[2], lDepth[2], lFade[2], lDst[2], lRetrig[2];
    AP velAmt, velDst, mwAmt, mwDst, atAmt, atDst, mSrc[6], mDst[6], mAmt[6];
    AP fxCh, fxDly, fxRev, fxSpace, chRate, chDepth, dlyDiv, dlyFb, dlyTone, rvSize, rvDamp, phMix, phRate, phDepth, satAmt, distAmt, compAmt, eqLow, eqHigh, width;

    double fs = 48000.0; int maxBlock = 512;
    zf::HostTime host;
    vv::Wavetables wt;
    vv::Voice voices[vv::kVoices];
    juce::uint32 ageCounter = 0, rng = 12345;
    float nextRand() { rng = rng * 1664525u + 1013904223u; return (float) (rng >> 8) / 16777216.0f; }
    std::vector<int> monoStack;
    bool sustainPedal = false;
    float bend = 0, modWheel = 0, bendEff = 0, mwEff = 0, aftertouch = 0, lastPitch = 60;
    ab::FxRack rack;
    juce::AudioBuffer<float> bus;
    // firmas globales
    float darkLp[2] {}, darkHs[2] {}, darkSm = 0;
    struct Comb { std::vector<float> b; int w = 0; float len = 100, lp = 0, gain = 0, target = 0; };
    std::array<Comb, 12> combs; std::array<int, 128> heldVel {}; int crCount = 0;
    std::vector<float> texBuf[2]; int texW = 0;
    struct Grain { double pos = 0, inc = 1; int len = 0, age = 0; float pan = 0.5f, gain = 0; bool on = false; };
    std::array<Grain, 8> grains; int grainTimer = 0; float texLp[2] {};
    float smMaster = -1;
    double freeBeat = 0;
    float fadeGain = 1; int fadeState = 0; std::atomic<bool> fadeRequest { false };

    void noteOn (int note, float vel);
    void noteOff (int note);
    void startVoice (vv::Voice& v, int note, float vel, bool retrig);
    void allOff (bool hard);
    void render (int start, int n);
    void signatures (float* L, float* R, int n);
};
