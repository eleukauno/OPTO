#pragma once
#include "ZFSynth.h"

// ZF - REVERSEVERB: la reverb que entra ANTES de la voz (efecto "succion" de las intros).
// La reverb se graba en tramos sincronizados al tempo y cada tramo se reproduce al reves.
// Con ALIGN la voz se atrasa (y se informa la latencia al DAW) para que la succion termine justo donde arranca la voz.
class ReverseVerbProcessor : public zf::ProcessorBase
{
public:
    ReverseVerbProcessor();
    void prepareToPlay (double fs, int block) override;
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    double getTailLengthSeconds() const override { return 8.0; }

    static const float lenBeats[6];
    zf::MeterValue mIn, mOut;
    std::atomic<float> swell { 0 };

private:
    static zf::Layout layout();
    double fs = 48000.0;
    zf::HostTime host;
    juce::dsp::Reverb verb;
    zf::SVF hp[2], lp[2];
    std::vector<float> rec[2], play[2], dryBuf[2];
    int L = 24000, pos = 0, dryW = 0, maxL = 1;
    int lastLatency = -1;
};
