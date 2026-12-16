#pragma once
#include "ZFBase.h"

// ZF - TURNTABLIST: scratch con tecnicas reales.
// Captura el audio en un "vinilo" virtual y mueve la puaa con curvas de mano y de crossfader
// de cada tecnica (baby, chirp, transform, flares, crab, tear, scribble, stab...),
// sincronizado al tempo, o a mano con el plato y el crossfader de la pantalla.
class TurntablistProcessor : public zf::ProcessorBase
{
public:
    TurntablistProcessor();
    void prepareToPlay (double fs, int block) override;
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;

    static const juce::StringArray patterns, rates;

    // ---- interfaz
    zf::MeterValue mIn, mOut;
    std::atomic<float> platterPos { 0 };       // posicion de la puaa (segundos sobre el vinilo)
    std::atomic<float> faderNow { 1 };         // crossfader actual 0..1
    std::atomic<float> speedNow { 0 };         // velocidad del plato
    std::atomic<int> patternNow { 0 };
    std::atomic<bool> activeNow { false };
    std::atomic<double> manualPos { 0.0 };     // modo MANUAL: lo escribe el plato de la pantalla
    std::array<float, 400> wave {};            // forma de onda del vinilo capturado
    std::atomic<int> waveVersion { 0 };
    static constexpr double vinylSeconds = 4.0;

private:
    static zf::Layout layout();
    double fs = 48000.0;
    juce::Random rnd { 4242 };

    std::vector<float> ring[2]; int rW = 0, rSize = 0;
    std::vector<float> vinyl[2]; int vSize = 0;
    bool hasVinyl = false, lastCapBtn = false;
    double lastCapBar = -1.0;

    double smPos = 0, lastPos = 0;
    float gate = 1, crackle = 0, hissLp[2] {}, toneLp[2] {};
    zf::Biquad needle[2], hissHp[2];
    float lastCut = -1;
    int cycleIndex = -1, comboPattern = 0;
    float cycleAmp = 1, cycleJit = 0;
    double internalPpq = 0;

    void capture (int cueSamples);
    static void shape (int pattern, double ph, double& pos, float& fader) noexcept;
};
