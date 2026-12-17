#pragma once
#include "ZFSynth.h"

// ZF - HATROLLER: rolls de hi-hat de trap sobre cualquier loop de hats.
// Captura el ultimo golpe y lo redispara a 1/16, tresillos, 1/32 o 1/64 en los momentos del compas
// que elijas, con rampa de afinacion, de volumen y paneo.
class HatRollerProcessor : public zf::ProcessorBase
{
public:
    HatRollerProcessor();
    void prepareToPlay (double fs, int block) override;
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;

    zf::MeterValue mIn, mOut;
    std::atomic<bool> rolling { false };
    static const float rates[6];

private:
    static zf::Layout layout();
    double fs = 48000.0;
    zf::HostTime host;
    std::vector<float> cap[2], hit[2];
    int capW = 0, hitLen = 0;
    float env = 0, envSlow = 0, hold = 0;
    // reproduccion de rolls
    double playPos = -1; float playRate = 1, playGain = 0, playPan = 0;
    int lastStep = -1; bool rollActive = false; double rollStart = 0;
    juce::Random rnd;
    float duckG = 1.0f;
};
