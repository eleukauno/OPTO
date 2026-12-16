#pragma once
#include "ZFBase.h"

// ZF - MULTIPLEMODULE: channel strip modular.
// PRE (ganancia, filtro, transformador) -> 4 modulos en el orden que elijas
// (GATE, COMP, EQ, SAT) -> OUT (ancho estereo y salida).
class MultipleModuleProcessor : public zf::ProcessorBase
{
public:
    MultipleModuleProcessor();
    void prepareToPlay (double fs, int block) override;
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;

    static const juce::StringArray moduleNames;
    zf::MeterValue mIn, mOut;
    std::atomic<float> grGate { 0 }, grComp { 0 }, satNow { 0 };

private:
    static zf::Layout layout();
    double fs = 48000.0;
    zf::OS os;
    zf::Biquad preHp[2], ironLp[2], eq[2][4];
    zf::DCBlock dc[2], dc2[2];
    float gEnv = 0, gGr = 0, cEnv = 0, cGr = 0, cSlow = 0;
};
