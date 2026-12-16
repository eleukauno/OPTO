#pragma once
#include "ZFBase.h"

// ZF - CLEANVOCALEQ: channel strip de consola.
// Filtros HPF/LPF, EQ de 4 bandas (LF, LMF, HMF, HF) con curvas E / G,
// compresor y gate/expansor de canal, ruteo y color analogico.
class CleanVocalEqProcessor : public zf::ProcessorBase
{
public:
    CleanVocalEqProcessor();
    void prepareToPlay (double fs, int block) override;
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;

    // Configura los 6 filtros (hpf, lf, lmf, hmf, hf, lpf) desde los parametros.
    // La usa el audio y la pantalla de la curva.
    static void configure (const zf::ProcessorBase& p, double fs, zf::Biquad* f, zf::Biquad* hpf2, zf::Biquad* lpf2);

    zf::MeterValue mIn, mOut;
    std::atomic<float> grComp { 0 }, grGate { 0 };

private:
    static zf::Layout layout();
    double fs = 48000.0;
    zf::Biquad eq[2][6], hpf2[2], lpf2[2];
    zf::DCBlock dc[2];
    float compEnv = 0, compGr = 0, gateEnv = 0, gateGr = 0;
    bool gateOpen = false;
    zf::Smooth inS, outS;
};
