#pragma once
#include "ZFSynth.h"

// ZF - SNAREBUILD: le suma capas a cualquier snare o clap como en un pack de drums.
// Detecta cada golpe y dispara: CUERPO (tono con caida de afinacion), RUIDO (cuerdas del redoblante),
// CLAP (rafaga de 3-4 palmadas) y ROOM corto. Ademas: punch del ataque y saturacion.
class SnareBuildProcessor : public zf::ProcessorBase
{
public:
    SnareBuildProcessor();
    void prepareToPlay (double fs, int block) override;
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;

    zf::MeterValue mIn, mOut;
    std::atomic<int> hits { 0 };

private:
    static zf::Layout layout();
    double fs = 48000.0;
    float env = 0, envSlow = 0, holdoff = 0;
    // capas
    float bodyPh = 0, bodyAmp = 0, bodyPitch = 0, noiseAmp = 0, clapT = 1e9f, layerVel = 1, transAmp = 0;
    zf::Noise noise;
    zf::SVF noiseBp[2], clapBp;
    juce::dsp::Reverb room;
};
