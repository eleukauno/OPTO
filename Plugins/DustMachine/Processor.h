#pragma once
#include "ZFBase.h"

// ZF - DUSTMACHINE: sistema de degradacion de doble sampler.
// IN -> filtro PRE -> transitorios -> [PERFORMANCE FX] -> [GRAIN] -> ENGINE A / B (x generaciones)
//    -> ANALOG DUST -> filtro POST -> SPACE -> estereo -> master (+ resampleo interno)
class DustMachineProcessor : public zf::ProcessorBase
{
public:
    DustMachineProcessor();
    void prepareToPlay (double fs, int block) override;
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    double getTailLengthSeconds() const override { return 6.0; }
    juce::AudioProcessorParameter* getBypassParameter() const override { return apvts.getParameter ("bypass"); }

    static std::vector<zf::FactoryPreset> factoryList();
    static const juce::StringArray dacNames, pfModes, divisions;

    // ---- para la pantalla
    zf::MeterValue mIn, mOut;
    std::array<float, 512> scope {};
    std::atomic<int> scopeW { 0 };
    std::atomic<int> pfEvent { -1 };
    std::atomic<float> pfFlash { 0 };
    std::atomic<float> resFill { 0 };        // 0..1 cuanto se grabo del buffer
    std::atomic<bool> resRecording { false }, resHasCapture { false };
    std::atomic<float> motionPos { 0 };
    std::atomic<bool> motionHas { false };

    // ---- buffer de resampleo (la interfaz lo exporta a WAV)
    juce::AudioBuffer<float> resBuf;
    std::atomic<int> resLen { 0 };

    // ---- configuraciones de un motor de degradacion
    struct DecayParams
    {
        bool on = true;
        float bits = 12, rate = 22050, jitter = 0, alias = 0.4f, quant = 0, noise = 0;
        int dac = 1;
        float inG = 1, outG = 1, drift = 0, noiseScale = 1;
    };

private:
    static zf::Layout layout();
    double fs = 48000.0;
    juce::Random rnd { 777 };
    zf::OS os;

    // ---- motores de degradacion (por generacion y canal)
    struct Decay
    {
        zf::Biquad pre, post1, post2, color;
        float phase = 0, hold = 0;
        double lastRate = -1; int lastDac = -1; float lastAlias = -1;
        void reset() { pre.reset(); post1.reset(); post2.reset(); color.reset(); phase = 0; hold = 0; lastRate = -1; }
        float process (float x, const DecayParams& p, double fs, juce::Random& r) noexcept;
    };
    static constexpr int maxGen = 4;
    Decay engA[maxGen][2], engB[maxGen][2];

    // ---- performance
    std::vector<float> pBuf[2]; int pW = 0, pSize = 0;
    int sliceLen = 0, slicePos = 0, action = -1, capStart = 0, evtLen = 1;
    float evtPos = 0, evtSpeed = 1, evtRatio = 1, loopGain = 1;
    int lastMode = -1;
    bool armed = false;   // LOOPER / FREEZE: primero escucha una porcion, despues la repite

    // ---- grain
    struct Grain { bool active = false; float pos = 0, inc = 1, len = 1, age = 0, panL = 1, panR = 1; };
    Grain grains[24];
    std::vector<float> gBuf[2]; int gW = 0, gSize = 0;
    float nextGrain = 0, playhead = 0;

    // ---- analog
    std::vector<float> wBuf[2]; int wW = 0, wSize = 0;
    float wowPh = 0, flutPh = 0, flutN = 0, driftV = 0, driftT = 0;
    float compEnv = 0, crackle = 0, hissLp[2] {}, degGain[2] { 1, 1 }, degTarget[2] { 1, 1 };
    zf::Biquad lowSh[2], highSh[2], hissHp[2], degLp[2];
    zf::DCBlock dc[2];

    // ---- filtros, transitorios, espacio, estereo
    float svf1[2][2] {}, svf2[2][2] {};
    float trFast = 0, trSlow = 0;
    std::vector<float> chBuf[2]; int chW = 0; float chPh = 0;
    std::vector<float> rsnBuf[2]; int rsnW = 0;
    std::vector<float> dlBuf[2]; int dlW = 0; zf::Biquad dlLp[2]; float dlPh = 0;
    std::vector<float> offBuf; int offW = 0;
    juce::Reverb reverb;
    zf::Biquad revLp[2];
    juce::AudioBuffer<float> dryBuf, work;

    // ---- resampleo
    bool lastRec = false; int recPos = 0, playPos = 0, capLen = 0;

    // ---- motion (3 carriles: post cutoff, sample rate A, drive)
    static constexpr int maxSteps = 256;
    float lane[3][maxSteps] {};
    bool laneRec[maxSteps] {};
    double internalPpq = 0;
};
