#pragma once
#include "ZFSynth.h"

// ZF - DRUMLESSBOX: "bateria fantasma" para tracks sin drums.
// Sigue los transitorios del sample y le da pulso con ducking ritmico, satura un poco los ataques
// y suma un sub que marca el tempo. Sin agregar bateria de verdad.
class DrumlessBoxProcessor : public zf::ProcessorBase
{
public:
    DrumlessBoxProcessor();
    void prepareToPlay (double fs, int block) override;
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;

    zf::MeterValue mIn, mOut;
    std::atomic<float> pumpNow { 0 }, subNow { 0 };

private:
    static zf::Layout layout();
    double fs = 48000.0;
    zf::HostTime host;
    float fastEnv = 0, slowEnv = 0, transient = 0, hold = 0;
    float subPh = 0, subAmp = 0, subPitch = 0;
    int lastPulse = -1;
    zf::SVF lowSplit[2];
};
