#pragma once
#include "ZFBase.h"

// ZF - HUSTLEQUALIZER: EQ de 4 bandas con frecuencias por pasos y Q proporcional
// (se angosta cuanto mas subis), filtro pasa-banda, y etapas de color:
// op-amp discreto (DRIVE), saturacion de los realces (BOOST COLOR) y transformador (IRON).
class HustleQualizerProcessor : public zf::ProcessorBase
{
public:
    HustleQualizerProcessor();
    void prepareToPlay (double fs, int block) override;
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;

    static const juce::StringArray lfF, lmfF, hmfF, hfF;
    static void configure (const zf::ProcessorBase& p, double fs, zf::Biquad* f);   // 6 filtros: hp, lf, lmf, hmf, hf, lp

    zf::MeterValue mIn, mOut;
    std::atomic<float> colorNow { 0 };

private:
    static zf::Layout layout();
    double fs = 48000.0;
    zf::OS os;
    zf::Biquad eq[2][6], ironLp[2];
    zf::DCBlock dc[2];
    juce::AudioBuffer<float> dry;
    float rIn = 0, rOut = 0, agDb = 0;
};
