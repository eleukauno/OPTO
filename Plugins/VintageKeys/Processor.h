#pragma once
#include "ZFSynth.h"

// ZF - VINTAGEKEYS: piano electrico, wurli, organo y clavinet de los 70 con tremolo y suciedad,
// pensado para soul y drumless. 100 presets.
class VintageKeysProcessor : public zf::SynthBase
{
public:
    VintageKeysProcessor();
    void prepareToPlay (double fs, int block) override;
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;

    zf::MeterValue mOut;

    struct Voice
    {
        int note = -1; float vel = 0; bool on = false; juce::uint32 age = 0;
        float ph[9] {}, mph = 0, bph = 0, env = 0, modEnv = 0, perc = 0, click = 0;
        bool releasing = false; float relCoef = 0.999f;
        zf::SVF clavF;
    };

private:
    static zf::Layout layout();
    void noteOn (int note, float vel);
    void noteOff (int note);
    double fs = 48000.0;
    static constexpr int NV = 16;
    Voice v[NV];
    juce::uint32 counter = 0;
    bool sustain = false; bool held[128] {};
    float tremPh = 0, chorPh = 0, wowPh = 0;
    std::vector<float> chor[2]; int cw = 0;
    zf::SVF tone[2], ageLp[2];
    zf::Noise nz;
    juce::dsp::Reverb verb;
};
