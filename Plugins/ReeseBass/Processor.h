#pragma once
#include "ZFSynth.h"

// ZF - REESEBASS: bajo reese monofonico: varias sierras desafinadas que se mueven, sub,
// filtro con envolvente, distorsion y glide. 40 presets (limpios, sucios, drill, dnb, trap).
class ReeseBassProcessor : public zf::SynthBase
{
public:
    ReeseBassProcessor();
    void prepareToPlay (double fs, int block) override;
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;

    zf::MeterValue mOut;

private:
    static zf::Layout layout();
    double fs = 48000.0;
    std::vector<int> stack;              // notas apretadas (legato)
    float curNote = 36, targetNote = 36, vel = 1;
    float env = 0, fEnv = 0; bool gate = false;
    float ph[7] {}, subPh = 0, lfoPh = 0;
    zf::SVF f1[2], f2[2]; zf::SVF hpSub;
    zf::DCBlock dc[2];
};
