#pragma once
#include "ZFBase.h"

// ZF - REALVOCALCOMP: compresor de voz "de un solo knob".
// GATE + COMP + GAIN como el clasico, con makeup automatico y limitador final,
// mas modos, de-esser, filtro, calidez, mezcla paralela y techo.
class RealVocalCompProcessor : public zf::ProcessorBase
{
public:
    RealVocalCompProcessor();
    void prepareToPlay (double fs, int block) override;
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;

    zf::MeterValue mIn, mOut;
    std::atomic<float> grGate { 0 }, grComp { 0 }, grLim { 0 }, grEss { 0 };

private:
    static zf::Layout layout();
    double fs = 48000.0;
    zf::Biquad hpf[2], essBand[2], essDet;
    zf::DCBlock dc[2];
    float gateEnv = 0, gateGainDb = 0, compSq = 0, compGrDb = 0, slowGr = 0, essEnv = 0, essGrDb = 0, limEnv = 0;
};
