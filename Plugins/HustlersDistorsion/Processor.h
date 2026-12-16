#pragma once
#include "ZFBase.h"

// ZF - HUSTLERSDISTORSION: saturacion analogica de 5 estilos.
// DRIVE, STYLE, LOW CUT (+THUMP), HIGH CUT (+STEEP), TONE, PUNISH, AUTO, MIX, OUTPUT,
// mas BIAS (asimetria) y oversampling hasta 8x.
class HustlersDistorsionProcessor : public zf::ProcessorBase
{
public:
    HustlersDistorsionProcessor();
    void prepareToPlay (double fs, int block) override;
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;

    static float shape (int style, float x, float bias) noexcept;
    // DRIVE 0..10 => 0..42 dB (+20 con PUNISH). En 0 no satura una senal normal.
    static float driveGain (float driveDb) noexcept { return zf::dbToGain (driveDb); }
    static const juce::StringArray styleNames;

    zf::MeterValue mIn, mOut;
    std::atomic<float> autoComp { 0 };

private:
    static zf::Layout layout();
    double fs = 48000.0;
    int maxBlock = 512, osIndex = -1;
    std::unique_ptr<juce::dsp::Oversampling<float>> os[4];
    zf::Biquad lowCut[2], pre[2][2], post[2][2], tiltLo[2], tiltHi[2], hiCut[2][2];
    zf::DCBlock dc[2];
    juce::AudioBuffer<float> dry;
    float rmsIn = 0, rmsOut = 0, agDb = 0;
    zf::Smooth driveS;
};
