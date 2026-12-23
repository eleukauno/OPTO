#pragma once
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_dsp/juce_dsp.h>
#include "ZFBase.h"
#include "../VocalEngine/DspCore.h"
#include <array>

// =====================================================================================
//  ZF - VOX ENGINE: cadena de voz de 6 modulos fijos (COMPRESS, EQ, ENHANCE, MULTIPLY,
//  SPACE, GAIN) con un asistente que traduce una descripcion en texto a valores reales
//  de cada parametro (motor local, sin internet; corre fuera del hilo de audio).
// =====================================================================================
class VoxEngineProcessor : public zf::ProcessorBase
{
public:
    VoxEngineProcessor();
    void prepareToPlay (double fs, int block) override;
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    double getTailLengthSeconds() const override { return 6.0; }

    // ---- medicion para la interfaz
    zf::MeterValue mIn, mOut;
    std::atomic<float> grNow { 0 }, gateNow { 0 }, dessNow { 0 }, limNow { 0 };
    static constexpr int scopeN = 2048;
    std::array<float, scopeN> scope {}; std::atomic<int> scopeW { 0 };
    static constexpr int fftOrder = 11, fftN = 1 << fftOrder;
    std::array<float, fftN> fftFifo {}; std::atomic<int> fftW { 0 };

    // ---- captura para el analisis (la lee el asistente desde otro hilo)
    static constexpr int capSeconds = 12;
    std::vector<float> capture; std::atomic<int> capW { 0 }, capFilled { 0 };
    double sampleRate() const { return fs; }

    // ---- valores que puso el asistente (para marcar en las perillas)
    std::map<juce::String, float> aiValues;   // solo se toca desde el hilo de mensajes
    juce::String lastPrompt, lastReport;

    static const juce::StringArray categories;

private:
    static zf::Layout layout();
    void buildPresets();
    double fs = 48000.0;

    // modulos
    ve::Env cEnv; float cGrSm = 0;
    ve::Biquad dessDet[2], clarDet[2], presF[2], airF[2], clarF[2], eqHp[2], eqLo[2], eqMid[2], eqHi[2], tiltLo[2], tiltHi[2], adlibHp[2], adlibMid[2];
    ve::Biquad abLo[2], abHi[2];  ve::Env dessEnv, clarEnv, gateEnv, abEnvL, abEnvM, abEnvH; float gateGain = 1, abLoDb = 0, abHiDb = 0;
    ve::OnePole dessSplit[2], exHp[2];
    ve::DLine chDL[2], dbDL[2]; ve::Shifter dbSh[2], octSh[2][2]; float chPh = 0;
    ve::FDN fdn; ve::DLine dly[2]; ve::OnePole dlyLp[2], dlyHp[2]; float dlyModPh = 0;
    ve::LookLimiter lim; ve::DLine dryDL[2];
    zf::DCBlock dc[2];
};
