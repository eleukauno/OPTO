#pragma once
#include "ZFSynth.h"
#include "ZFAnalyzer.h"

// ZF - FILTERSWEEP v2: filtro (LP, HP, BP, NOTCH, PEAK, SHELF, de 12 a 48 dB) + automatizacion a la vez.
// La automatizacion (SWEEP, LFO, ENV o SEQ) sigue una curva editable de 4 puntos, dura TIME y se repite
// cada 4, 8, 16 o 32 compases (sincronizado al DAW), asi se deja siempre prendido.
class FilterSweepProcessor : public zf::ProcessorBase
{
public:
    FilterSweepProcessor();
    void prepareToPlay (double fs, int block) override;
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;

    static const float timeBars[8];
    static const int repeatBars[5];
    float shapeAt (float t) const;              // curva de 4 puntos (0..1)
    float autoValue (float phase) const;        // segun modo y direccion
    std::atomic<float> phaseNow { 0 }, cutoffNow { 1000 }, envNow { 0 };
    zf::SpectrumTap tap;
    double sampleRate() const { return fs; }
    static double qFromRes (float res) { return 0.5 + std::pow (res * 0.01, 2.0) * 7.5; }

private:
    static zf::Layout layout();
    double fs = 48000.0;
    zf::HostTime host;
    static constexpr int maxStages = 4;
    zf::SVF svf[2][maxStages];
    zf::Biquad peak[2];
    std::vector<float> wob[2]; int wobW = 0;
    float lfo = 0, smoothCut = -1, env = 0;
    double freeBeats = 0;
};
