#pragma once
#include "ZFBase.h"

// ZF - HUSTLEQUALIZER (v2): EQ grafico de 10 bandas con Q proporcional, color de transformador,
// filtros HPF/LPF y polaridad. Une el viejo CLEANVOCALEQ y el viejo HUSTLEQUALIZER en uno solo.
class HustleGraphicProcessor : public zf::ProcessorBase
{
public:
    HustleGraphicProcessor();
    void prepareToPlay (double fs, int block) override;
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;

    static constexpr int numBands = 10;
    static const float freqs[numBands];
    static juce::String bandId (int i) { return "g" + juce::String (i); }
    static double bandQ (float gainDb) { return 0.55 + std::abs (gainDb) / 12.0 * 1.45; }   // proporcional: mas ganancia, mas angosto

    zf::MeterValue mIn, mOut;

private:
    static zf::Layout layout();
    double fs = 48000.0;
    zf::OS os;
    zf::Biquad band[2][numBands], hp[2][2], lp[2][2], ironLo[2], ironHi[2];
    zf::DCBlock dc[2];
    float last[numBands + 8] {};
    int lastOs = -1;
};
