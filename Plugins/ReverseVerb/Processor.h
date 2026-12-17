#pragma once
#include "ZFSynth.h"

// ZF - REVERSEVERB v2: la reverb que entra ANTES de la voz.
// La pantalla muestra el audio que va pasando (1 a 8 compases, sincronizado al DAW) y con la
// seleccion (rejilla movil) elegis que parte alimenta la reverb. Modos:
//  REVERSE  = succion al reves que termina justo donde arranca la parte elegida (con ALIGN)
//  GATE     = reverse cortado, plano y seco (estilo 80s)
//  TAIL     = cola normal de la parte elegida
//  INFINITE = congela la parte elegida en una cola infinita
class ReverseVerbProcessor : public zf::ProcessorBase
{
public:
    ReverseVerbProcessor();
    void prepareToPlay (double fs, int block) override;
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    double getTailLengthSeconds() const override { return 20.0; }

    static constexpr int wavePts = 900;
    std::atomic<float> wave[wavePts], wetWave[wavePts];
    std::atomic<float> playPos { 0 };    // 0..1 dentro del ciclo de la pantalla
    std::atomic<float> cycleSeconds { 4 };
    static const float loopBars[4];

    // ---- exportar: arma un WAV con la succion al reves de la parte elegida (para arrastrar al playlist)
    // wetOnly = solo la reverb; si no, la reverb + la parte original al final
    juce::File renderSelection (bool wetOnly, juce::String& error);
    std::atomic<int> cycleLen { 0 };     // muestras que ocupa la pantalla
    std::atomic<bool> cycleFilled { false };
    static const float gridBeats[4];

private:
    static zf::Layout layout();
    double fs = 48000.0;
    zf::HostTime host;
    // reverb FDN (decay en segundos real y congelado)
    static constexpr int N = 8;
    std::vector<float> line[N]; int w[N] {}; float len[N] {}; float lp[N] {};
    float modPh[N] {};
    std::vector<float> pre[2]; int preW = 0;
    zf::SVF hpIn[2], lpOut[2];
    // reverse por tramos
    std::vector<float> rec[2], play[2], dryBuf[2];
    int L = 24000, pos = 0, dryW = 0, maxL = 1, lastLatency = -1;
    float selEnv = 0;
    bool frozen = false;
    int waveLastK = -1;
    std::vector<float> cycleBuf[2];      // el audio real de la pantalla (hasta ~40 s)
    float filledMax = 0;
};
