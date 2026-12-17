#pragma once
#include "ZFSynth.h"

// ZF - CHOPSHOP: chopea el loop solo. Graba cada compas (o cada 2), lo corta en partes iguales
// o en los golpes, y en el compas siguiente lo reproduce reordenado: al reves, a media velocidad,
// repitiendo slices, mezclado o con stutter.
class ChopShopProcessor : public zf::ProcessorBase
{
public:
    ChopShopProcessor();
    void prepareToPlay (double fs, int block) override;
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;

    zf::MeterValue mIn, mOut;
    std::atomic<int> curSlice { 0 }, numSlicesNow { 8 };
    struct Step { int src = 0; bool rev = false; bool half = false; int stut = 1; bool mute = false; };
    Step pattern[32];
    std::atomic<int> patternStamp { 0 };

private:
    static zf::Layout layout();
    void buildPattern (int nSl);
    double fs = 48000.0;
    zf::HostTime host;
    std::vector<float> rec[2], loop[2];
    std::vector<int> onsets;
    int recLen = 0, loopLen = 0;
    long long lastCycle = -999;
    int seedUsed = -1;
    float env = 0, envSlow = 0, hold = 0;
    std::vector<int> recOnsets;
    juce::Random rnd;
    double lastBeatInCycle = 0;
};
