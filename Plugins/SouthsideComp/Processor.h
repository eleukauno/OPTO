#pragma once
#include "ZFBase.h"

// ZF - SOUTHSIDECOMP: compresor de uso general con 8 estilos,
// rodilla, range, hold, lookahead, auto release, auto gain, mezcla,
// sidechain interno/externo con filtros, link estereo, M/S, saturacion y oversampling.
class SouthsideCompProcessor : public zf::ProcessorBase
{
public:
    SouthsideCompProcessor();
    void prepareToPlay (double fs, int block) override;
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;

    struct Frame { float in, out, gr; };
    juce::AbstractFifo fifo { 2048 };
    std::array<Frame, 2048> frames {};
    zf::MeterValue mIn, mOut;
    std::atomic<float> grNow { 0 };

    static const juce::StringArray styleNames;

private:
    static zf::Layout layout();
    void updateOversampling (int index, int block);

    double fs = 48000.0;
    int maxBlock = 512;
    std::unique_ptr<juce::dsp::Oversampling<float>> os[3];
    int osIndex = -1, laNow = -1;
    zf::Delay delay[2];
    zf::Biquad scHp[2], scLp[2], scHp2[2];
    juce::AudioBuffer<float> gainBuf, dryBuf;
    float env[2] {}, gr[2] {}, slowGr[2] {}, lastGain[2] { 1, 1 };
    int holdC[2] {};
    zf::DCBlock dc[2];
    // historial para la pantalla
    float accIn = 0, accOut = 0, accGr = 0;
    int accN = 0;
    void pushFrame (float in, float out, float g);
};
