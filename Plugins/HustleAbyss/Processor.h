#pragma once
#include "Samples.h"
#include "Effects.h"

// =====================================================================================
//  HUSTLE ABYSS — sintetizador de 3 capas (A principal, B atmosfera, C sub/soporte).
//  Cada capa: analogico (2 osciladores + unison + sub + ruido + deriva), samples (instrumentos
//  generados o WAV propio) o hibrido. Filtro con 7 tipos, 2 envolventes, 2 LFO, envios.
//  Global: rack de 15 efectos reordenable, 4 macros, arpegiador, secuenciador de 16 pasos,
//  mono / legato / glide, hasta 64 voces.
// =====================================================================================
namespace ab
{
    // indices de los parametros por capa (mismo orden que los nombres de abajo)
    enum LPi { pOn, pSolo, pMute, pVol, pPan, pOct, pSemi, pFine, pSrc, pW1, pW2, pO2Semi, pO2Fine, pOMix, pPW, pUni, pDet, pSpread, pSub, pNoise, pDrift, pPhase,
               pSmp, pSmpStart, pSmpEnd, pSmpRev, pSmpLoop, pSmpMix, pSmpRoot, pFType, pCut, pRes, pDrive, pKt, pFEnv, pFVel, pAA, pAD, pAS, pAR, pFA, pFD, pFS, pFR,
               pL1W, pL1Rate, pL1Sync, pL1Div, pL1Depth, pL1Dest, pL1Fade, pL1Retrig, pL1Phase,
               pL2W, pL2Rate, pL2Sync, pL2Div, pL2Depth, pL2Dest, pL2Fade, pL2Retrig, pL2Phase, pSendD, pSendR, numLP };
    inline const char* lpName (int i)
    {
        static const char* n[] = { "on", "solo", "mute", "vol", "pan", "oct", "semi", "fine", "src", "w1", "w2", "o2semi", "o2fine", "omix", "pw", "uni", "det", "spread", "sub", "noise", "drift", "phase",
                                   "smp", "smpStart", "smpEnd", "smpRev", "smpLoop", "smpMix", "smpRoot", "ftype", "cut", "res", "drive", "kt", "fenv", "fvel", "aA", "aD", "aS", "aR", "fA", "fD", "fS", "fR",
                                   "l1W", "l1Rate", "l1Sync", "l1Div", "l1Depth", "l1Dest", "l1Fade", "l1Retrig", "l1Phase",
                                   "l2W", "l2Rate", "l2Sync", "l2Div", "l2Depth", "l2Dest", "l2Fade", "l2Retrig", "l2Phase", "sendD", "sendR" };
        return n[i];
    }

    struct Env
    {
        int stage = 0; float v = 0;
        void on() { stage = 1; }
        void off() { if (stage != 0) stage = 4; }
        void kill() { stage = 0; v = 0; }
        inline float next (float aInc, float dCoef, float s, float rCoef)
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

    struct LayerVoice
    {
        float ph1[7] {}, ph2[7] {}, subPh = 0;
        juce::uint32 seed = 12345;
        double smpPos = 0; bool smpDone = true; const Zone* zone = nullptr; const Instrument* inst = nullptr;
        zf::SVF svf[3]; float lad[4] {}; float ladFb = 0;
        Env amp, fenv;
        double lph[2] {}; float lrand[2] {}, lrandNext[2] {}, lfade = 0, lval[2] {};
        float drift = 0, driftTarget = 0; int driftTimer = 0;
        float uniVar[7] {};
        bool active() const { return amp.stage != 0; }
    };

    struct Voice
    {
        int note = -1; float vel = 0; bool gate = false, sustained = false; juce::uint32 age = 0;
        float pitch = 60, pitchTarget = 60;
        LayerVoice lv[3];
        int killing = 0; int pendNote = -1; float pendVel = 0; bool pendRetrig = true;
        bool active() const { return lv[0].active() || lv[1].active() || lv[2].active(); }
    };

    struct PresetMeta { juce::String tags, desc; };
    struct Snap;
}

class AbyssProcessor : public zf::SynthBase, private juce::Timer
{
public:
    AbyssProcessor();
    void prepareToPlay (double fs, int block) override;
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    double getTailLengthSeconds() const override { return 6.0; }
    bool isBusesLayoutSupported (const BusesLayout& l) const override
    {
        const auto o = l.getMainOutputChannelSet();
        return (o == juce::AudioChannelSet::stereo() || o == juce::AudioChannelSet::mono()) && l.getMainInputChannelSet().isDisabled();
    }
    void getStateInformation (juce::MemoryBlock& d) override;
    void setStateInformation (const void* data, int size) override;

    // presets
    std::vector<ab::PresetMeta> meta;
    void loadPreset (int i);           // con fundido (sin clicks)
    juce::StringArray categories() const;
    juce::File favFile() const { return userDir().getChildFile ("favorites.txt"); }
    juce::File recentFile() const { return userDir().getChildFile ("recent.txt"); }
    void addRecent (const juce::String& name);
    void requestSamplesForCurrent();   // pide al banco los instrumentos que usa el preset actual

    // samples propios
    ab::SampleBank bank;
    void loadUserSample (int layer, const juce::File& f);

    // efectos
    std::array<std::atomic<int>, ab::numFx> fxOrder;
    void setFxOrder (const std::array<int, ab::numFx>& o);

    // interfaz
    juce::MidiKeyboardState keyboard;
    std::array<float, 2048> scope {}; std::atomic<int> scopePos { 0 };
    std::atomic<float> level { 0 };
    std::atomic<int> activeVoices { 0 };
    std::array<std::atomic<int>, 4> macroCC;        // CC aprendido por macro (-1 = ninguno)
    std::array<std::atomic<float>, 4> macroCCValue;
    std::atomic<int> learnMacro { -1 };
    std::atomic<int> seqStep { -1 };
    juce::String validationReport;                   // completo en el test

private:
    // punteros directos a los parametros: en el hilo de audio no se arman Strings (cero reservas de memoria)
    using AP = std::atomic<float>*;
    struct GP
    {
        AP master, voices, polyMode, glide, bend, velSens, mwDest, pitchWheel, modWheel;
        AP fxOn[ab::numFx], fxMix[ab::numFx], fxOut[ab::numFx];
        AP distDrive, distTone, satAmount, tapeDrive, tapeWow, crushBits, crushRate, chRate, chDepth, phRate, phDepth, phFb, flRate, flDepth, flFb,
           dlyDiv, dlyFb, dlyTone, ppDiv, ppFb, rvSize, rvDamp, widthAmt, eqLow, eqMid, eqMidF, eqHigh, compThr, compRatio, trAtk, trSus;
        AP mVal[4], mT[4][3], mA[4][3];
        AP arpOn, arpMode, arpOct, arpRate, arpGate, arpSwing, arpVel, arpLatch;
        AP seqOn, seqDest, seqRate, seqSwing, seqDepth, seqAccent, seqLen, seqGlide, seqV[16], seqG[16], seqA[16];
    } gp;
    static float F (AP p) { return p->load(); }
    static int I (AP p) { return (int) std::lround (p->load()); }
    static bool B (AP p) { return p->load() > 0.5f; }
    float midiBend = 0;
    double fs = 48000.0; int maxBlock = 512;
    zf::HostTime host;
    ab::Voice voices[64];
    juce::uint32 ageCounter = 0;
    std::array<std::array<std::atomic<float>*, ab::numLP>, 3> lp;
    ab::FxRack rack;
    juce::AudioBuffer<float> bus, sendDBus, sendRBus;
    float lastPitch = 60;
    std::vector<int> monoStack;
    bool sustainPedal = false;
    float bend = 0, modWheel = 0, aftertouch = 0;
    float smVol[3] { -1, -1, -1 }, smPan[3] {}, smMaster = -1;
    double globalLfo[3][2] {};
    float wobblePh = 0;
    std::atomic<bool> fadeRequest { false };
    int fadeState = 0; float fadeGain = 1.0f;
    // arpegiador
    std::vector<int> held, heldOrder; bool latchedRelease = false;
    int arpIndex = 0, arpDir = 1; double arpNextBeat = -1; std::vector<std::pair<int, double>> arpOff;   // nota, beat de apagado
    double freeBeat = 0;
    // secuenciador
    float seqValue = 0, seqAccent = 1;
    int lastConvIr = -1;

    void noteOn (int note, float vel);
    void noteOff (int note);
    void startVoice (ab::Voice& v, int note, float vel, bool retrig);
    void allOff (bool hard);
    void render (int start, int n, const ab::Snap& s);
    void timerCallback() override;
    juce::MidiBuffer arpOut;
    std::array<float, 128> heldVel {};
    std::vector<int> arpSounding;
    std::vector<int> physDown;
    void handleArp (juce::MidiBuffer& in, int n, double beat0, double beatsPerSample, bool running);
    static zf::Layout layout();
};
