#pragma once
#include "ZFBase.h"

// ZF - FASTVOCALCONTROL: rider automatico de volumen de voz.
// Mide el nivel de la voz y mueve un "fader" invisible para mantenerla
// en el TARGET, dentro del RANGE, sin comprimir (no toca los transitorios).
class FastVocalControlProcessor : public zf::ProcessorBase
{
public:
    FastVocalControlProcessor();

    void prepareToPlay (double fs, int block) override;
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;

    zf::MeterValue mIn, mOut, mSc;
    std::atomic<float> rideNow { 0.0f }, levelNow { -100.0f }, targetNow { -18.0f };
    std::atomic<bool> voiceActive { false };

private:
    static zf::Layout layout();
    double fs = 48000.0;
    zf::Biquad hpf[2], lpfDet[2];
    zf::Delay delay[2];
    float rmsSq = 0, scSq = 0, rideDb = 0, outDb = 0, phraseDb = -100;
    zf::Smooth outSmooth;
    int lookaheadNow = -1;
    int holdCount = 0;
};
