#pragma once
#include "ZFSynth.h"

// ZF - CRATEDIGGER: hace que cualquier cosa suene sampleada de un disco viejo.
// Elegis la EPOCA (40s, 60s, 70s, 80s, sampler 12 bits) y ajustas ancho de banda, wow & flutter,
// crackle, hiss, bits y frecuencia de muestreo, mono y saturacion.
class CrateDiggerProcessor : public zf::ProcessorBase
{
public:
    CrateDiggerProcessor();
    void prepareToPlay (double fs, int block) override;
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;

    zf::MeterValue mIn, mOut;

private:
    static zf::Layout layout();
    double fs = 48000.0;
    zf::SVF hp[2][2], lp[2][2], mid[2];
    std::vector<float> dl[2]; int dw = 0;
    float wowPh = 0, flutPh = 0, holdL = 0, holdR = 0, holdCnt = 0, crackleLp = 0;
    zf::Noise nz;
    juce::Random rnd;
};
