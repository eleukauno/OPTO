#pragma once
#include "ZFBase.h"

// ZF - NEBULA: multi-efecto creativo.
// GLITCH (cortes sincronizados al tempo: stutter, reverse, gate, tape-stop) ->
// GRAIN (nube granular con pitch, scatter, reverse y feedback) ->
// COLOR (wobble, digital, distorsion, magnetico, ruido) -> FILTER con LFO -> SPACE -> salida.
// CHAOS escala toda la aleatoriedad a la vez.
class NebulaProcessor : public zf::ProcessorBase
{
public:
    NebulaProcessor();
    void prepareToPlay (double fs, int block) override;
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    double getTailLengthSeconds() const override { return 6.0; }

    static const juce::StringArray divisions;
    static const juce::StringArray seqPatterns;
    zf::MeterValue mIn, mOut;

    // para la pantalla
    struct GrainView { float pos, pitch, pan, life; };
    std::array<GrainView, 32> grainView {};
    std::atomic<int> glitchEvent { -1 };     // ultimo evento: 0 stutter, 1 reverse, 2 gate, 3 stop
    std::atomic<float> glitchFlash { 0 }, colorEnergy { 0 };

private:
    static zf::Layout layout();
    double fs = 48000.0;
    juce::Random rnd { 1234 };

    // ---- GLITCH
    std::vector<float> gBuf[2]; int gW = 0, gSize = 0;
    int sliceLen = 0, slicePos = 0, action = -1, stutterLen = 1;
    int sliceStartW = 0;
    float stopSpeed = 1.0f, stopPos = 0.0f;

    // ---- GRAIN
    struct Grain { bool active = false; float pos = 0, inc = 1, len = 1, age = 0, panL = 1, panR = 1; };
    static constexpr int maxGrains = 32;
    Grain grains[maxGrains];
    std::vector<float> rBuf[2]; int rW = 0, rSize = 0;
    float nextGrain = 0;

    // ---- COLOR
    std::vector<float> wBuf[2]; int wW = 0, wSize = 0;
    float wowPh = 0, flutPh = 0, flutNoise = 0;
    float holdS[2] {}; int holdC = 0;
    float dropEnv = 1.0f, dropTarget = 1.0f;
    float hissLp[2] {}, crackle = 0;
    zf::Biquad tapeLp[2], noiseHp[2];
    zf::DCBlock dc[2];

    // ---- FILTER (state variable TPT)
    float ic1[2] {}, ic2[2] {}, lfoPh = 0;

    // ---- ECHO con pitch en la realimentacion
    struct Shifter { std::vector<float> b; int w = 0; float d = 0;
        void prep() { b.assign (4096, 0.0f); w = 0; d = 0; }
        float run (float x, float ratio, float win) noexcept;
    };
    std::vector<float> eBuf[2]; int eW = 0, eSize = 0; Shifter eSh[2]; float eLp[2] {}, eHp[2] {}, eModPh = 0;
    // ---- LOOP / BEAT REPEAT
    std::vector<float> lBuf[2]; int lSize = 0; int lPhrasePos = 0, lPhraseLen = 0, lSlice = 0; bool lActive = false; float lLp[2] {};
    // ---- RESONADOR (peines afinados) y RING
    std::vector<float> rsBuf[2][4]; int rsW = 0; float rsLp[2][4] {}; float ringPh = 0;
    // ---- STEP SEQ
    double clock = 0; float sqVal = 0; float sqLp[2][2] {}; float sqPan = 0;
    float inEnv = 0;
    juce::Reverb reverb;
    juce::AudioBuffer<float> dry;
};
