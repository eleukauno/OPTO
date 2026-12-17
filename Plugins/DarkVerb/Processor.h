#pragma once
#include "ZFSynth.h"

// ZF - DARKVERB: reverb oscura de 8 lineas (FDN) con mucho amortiguamiento, modulacion lenta,
// drive a la entrada, congelado (FREEZE) y ducking para que la cola respire bajo la voz.
class DarkVerbProcessor : public zf::ProcessorBase
{
public:
    DarkVerbProcessor();
    void prepareToPlay (double fs, int block) override;
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    double getTailLengthSeconds() const override { return 20.0; }

    zf::MeterValue mIn, mOut;
    std::atomic<float> duckNow { 0 };

private:
    static zf::Layout layout();
    static constexpr int N = 8;
    double fs = 48000.0;
    std::vector<float> line[N]; int w[N] {}; float len[N] {}; float lpState[N] {}, hpState[N] {};
    std::vector<float> pre[2]; int preW = 0;
    float modPh[N] {}; float duckEnv = 0;
    zf::SVF outLp[2], inHp[2];
};
