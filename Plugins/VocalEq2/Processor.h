#pragma once
#include "ZFBase.h"
#include "ZFAnalyzer.h"

// ZF - CLEANVOCALEQ (v2): EQ parametrico de 6 bandas en blanco y negro.
// Cada banda: tipo (BELL, LOW SHELF, HIGH SHELF, HIGH PASS, LOW PASS, NOTCH, BAND PASS), canal
// (STEREO, MID, SIDE, LEFT, RIGHT) y modo DINAMICO (la banda se mueve sola segun el volumen).
// Al final, el modulo PUSH le da color (TUBE, TAPE, CONSOLE, IRON) y aire.
class VocalEqProcessor : public zf::ProcessorBase
{
public:
    VocalEqProcessor();
    void prepareToPlay (double fs, int block) override;
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;

    static constexpr int NB = 6;
    static juce::String bid (int b, const char* p) { return "b" + juce::String (b + 1) + p; }
    static const juce::StringArray types, chans;
    enum Type { bell, lowShelf, highShelf, highPass, lowPass, notch, bandPass };
    // coeficientes de una banda con una ganancia dada (lo usa tambien la pantalla)
    static void design (zf::Biquad& b, int type, double fs, double f, double gainDb, double q);
    std::atomic<float> dynGain[NB];          // cuanto se esta moviendo cada banda dinamica (dB)
    zf::SpectrumTap tapIn, tapOut;
    zf::MeterValue mIn, mOut;
    double sampleRate() const { return fs; }

private:
    static zf::Layout layout();
    double fs = 48000.0;
    zf::Biquad flt[NB][2][4];                // banda, canal (L/R o M/S), etapas
    zf::Biquad side[NB];                     // filtro del detector dinamico
    float env[NB] {}, dynNow[NB] {};
    float last[NB][7] {};
    int counter = 0;
    zf::Biquad airHp[2];
    zf::Biquad ironLo[2], tapeLp[2];
    zf::DCBlock dc[2];
    float lastPush = -1;
};
