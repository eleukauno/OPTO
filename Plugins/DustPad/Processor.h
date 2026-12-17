#pragma once
#include "ZFSynth.h"

// ZF - DUSTPAD: pads que ya salen sucios y vintage: cinta, wow, ruido y filtro oscuro.
// Ideales para drumless y lo-fi.
class DustPadProcessor : public zf::SynthBase
{
public:
    DustPadProcessor();
    void prepareToPlay (double fs, int block) override;
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    double getTailLengthSeconds() const override { return 6.0; }

    zf::MeterValue mOut;
    struct Voice { int note = -1; float vel = 0; bool rel = false; juce::uint32 age = 0; float ph[4] {}; float env = 0; bool attacking = true; zf::SVF f[2]; };

private:
    static zf::Layout layout();
    double fs = 48000.0;
    static constexpr int NV = 12;
    Voice v[NV]; juce::uint32 counter = 0;
    std::vector<float> dl[2]; int dw = 0;
    float wowPh = 0, flutPh = 0, lfoPh = 0;
    zf::Noise nz; zf::SVF hissF[2];
    juce::dsp::Reverb verb;
};
