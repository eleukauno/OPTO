#pragma once
#include "ZFSynth.h"

// ZF - FILTERSWEEP: filtros para intros y transiciones de drumless.
// El sample entra "debajo del agua" y se abre, sincronizado a 4, 8 o 16 compases (con la posicion del DAW).
class FilterSweepProcessor : public zf::ProcessorBase
{
public:
    FilterSweepProcessor();
    void prepareToPlay (double fs, int block) override;
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;

    zf::MeterValue mIn, mOut;
    std::atomic<float> progress { 0 }, cutoffNow { 1000 };
    static const int barsOpt[5];

private:
    static zf::Layout layout();
    double fs = 48000.0;
    zf::HostTime host;
    zf::SVF f1[2], f2[2], lowKeep[2];
    std::vector<float> wob[2]; int wobW = 0;
    float lfo = 0, smoothCut = 0.0f;
};
