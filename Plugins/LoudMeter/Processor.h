#pragma once
#include "ZFSynth.h"
#include "Meter.h"
#include <juce_audio_formats/juce_audio_formats.h>

// ZF - LOUDMETER: medidor de loudness (LUFS momentaneo / short-term / integrado, LRA, true peak,
// PLR / PSR, correlacion y graves en mono, historia, distribucion, tabla de plataformas y reporte).
// No toca el audio: pasa limpio.
class LoudMeterProcessor : public zf::ProcessorBase
{
public:
    LoudMeterProcessor();
    void prepareToPlay (double fs, int block) override;
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    double getTailLengthSeconds() const override { return 0.0; }

    lm::Loudness meter;
    std::atomic<bool> resetRequest { false };
    std::atomic<bool> hostPlaying { false };
    double sampleRate() const { return fs; }
    float targetLufs() const;
    float targetTp() const;
    juce::String targetName() const;
    juce::File exportReport (juce::Component* snapshotOf);

private:
    static zf::Layout layout();
    double fs = 48000.0;
    zf::HostTime host;
    bool wasPlaying = false;
    int lastMode = -1;
    std::atomic<float> *pMode, *pMeasure, *pAutoReset, *pPause, *pCeil, *pTarget, *pCustom;
};
