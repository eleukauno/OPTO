#pragma once
#include "ZFSynth.h"

// ZF - DUSTKEYS: escucha el sample y te dice la NOTA, el ACORDE y la TONALIDAD.
// El audio pasa sin cambios. Analiza con FFT, arma un cromagrama (12 notas) y lo compara con plantillas.
class DustKeysProcessor : public zf::ProcessorBase
{
public:
    DustKeysProcessor();
    void prepareToPlay (double fs, int block) override;
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;

    static const char* noteNames[12];
    // resultados (los lee la interfaz)
    std::atomic<float> chroma[12];
    std::atomic<float> keyChroma[12];
    std::atomic<int> note { -1 }, chordRoot { -1 }, chordType { -1 }, keyRoot { -1 }, keyMinor { 0 };
    std::atomic<float> confidence { 0 }, keyConf { 0 };
    std::atomic<bool> resetKey { false };
    static const char* chordNames[8];

private:
    static zf::Layout layout();
    void analyse();
    double fs = 48000.0;
    static constexpr int order = 13, size = 1 << order;
    juce::dsp::FFT fft { order };
    std::vector<float> ring, work, window;
    int ringW = 0, hop = 0;
    float smooth[12] {}, longTerm[12] {};
};
