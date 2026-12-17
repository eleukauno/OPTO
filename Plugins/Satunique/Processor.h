#pragma once
#include "ZFBase.h"
#include "ZFAnalyzer.h"

// ZF - SATUNIQUE: saturador de consola/valvula/cinta/transformador con seleccion de frecuencias:
// 3 bandas con su propio drive + un FOCUS (campana) para elegir exactamente que frecuencias se ensucian.
class SatuniqueProcessor : public zf::ProcessorBase
{
public:
    SatuniqueProcessor();
    void prepareToPlay (double fs, int block) override;
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;

    static float shape (int model, float x, float character) noexcept;
    static const juce::StringArray models;

    zf::MeterValue mIn, mOut;
    zf::SpectrumTap tapIn, tapOut;   // espectro de entrada y salida (para la pantalla)
    double sampleRate() const { return getSampleRate() > 0 ? getSampleRate() : 48000.0; }
    std::atomic<float> bandLvl[3] { {0}, {0}, {0} }, focusLvl { 0 }, autoNow { 0 };

private:
    static zf::Layout layout();
    double fs = 48000.0;
    zf::OS os;
    zf::Biquad lp1[2][2], hp2[2][2], focusBp[2], toneLo[2], toneHi[2], tapeHf[2];
    zf::DCBlock dc[2][4];
    float rIn = 0, rOut = 0, agDb = 0;
};
