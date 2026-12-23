#pragma once
#include "ZFBase.h"
#include "ZFDsp.h"
#include "ZFSynth.h"
#include <array>

// =====================================================================================
//  ZF - VOXMOD: procesador de modulacion para voces (sin delay ni reverb).
//  CHORUS / FLANGER / PHASER / ENSEMBLE + herramientas vocales (DOUBLER, HARMONIZER,
//  VIBRATO, TREMOLO, RING MOD, FORMANT, ROTARY) + VOX DIMENSION, MICRO PITCH, STEREO WIDTH,
//  matriz de modulacion (LFO1, LFO2, ENV, FOLLOW, STEP, VELOCITY, MODWHEEL) y secuenciador de 16 pasos.
// =====================================================================================
namespace vm
{
    // linea de retardo corta con lectura fraccional (solo para modulacion, nunca como eco)
    struct DL
    {
        std::vector<float> b; int w = 0, n = 1;
        void prep (int len) { n = juce::jmax (8, len); b.assign ((size_t) n, 0.0f); w = 0; }
        inline void push (float x) noexcept { b[(size_t) w] = x; if (++w >= n) w = 0; }
        inline float read (float d) const noexcept
        {
            float r = (float) w - 1.0f - d; while (r < 0) r += (float) n;
            int i0 = (int) r; if (i0 >= n) i0 -= n; const float f = juce::jlimit (0.0f, 1.0f, r - (float) i0); const int i1 = (i0 + 1 == n) ? 0 : i0 + 1;
            return b[(size_t) i0] + f * (b[(size_t) i1] - b[(size_t) i0]);
        }
    };
    // pitch shifter granular de 2 cabezas
    struct Shifter
    {
        std::vector<float> b; int w = 0; float d = 0;
        void prep() { b.assign (8192, 0.0f); w = 0; d = 0; }
        inline float run (float x, float ratio, float win) noexcept
        {
            const int N = (int) b.size();
            b[(size_t) w] = x;
            d += 1.0f - ratio; if (d < 0) d += win; if (d >= win) d -= win;
            float acc = 0;
            for (int h = 0; h < 2; ++h)
            {
                float dd = d + h * 0.5f * win; if (dd >= win) dd -= win;
                const float wv = std::sin (juce::MathConstants<float>::pi * dd / win);
                float r = (float) w - dd - 2.0f; while (r < 0) r += (float) N;
                int i0 = (int) r; if (i0 >= N) i0 -= N; const float f = juce::jlimit (0.0f, 1.0f, r - (float) i0);
                acc += wv * wv * (b[(size_t) i0] + f * (b[(size_t) ((i0 + 1) % N)] - b[(size_t) i0]));
            }
            w = (w + 1) % N;
            return acc;
        }
    };
    enum Dest { dNone, dChDepth, dChRate, dFlDepth, dFlFb, dPhDepth, dPhRate, dEnDetune, dWidth, dVoxSize, dMicro,
                dTrem, dVib, dFormant, dHarm, dRing, dDoubler, dDrive, dTone, dMix, dGain, dCount };
}

class VoxModProcessor : public zf::ProcessorBase
{
public:
    VoxModProcessor();
    void prepareToPlay (double fs, int block) override;
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    bool acceptsMidi() const override { return true; }
    juce::AudioProcessorEditor* createEditor() override;
    double getTailLengthSeconds() const override { return 0.1; }

    static const juce::StringArray destNames, srcIds, srcNames;
    static const juce::StringArray toolIds, toolNames;

    // para la interfaz
    static constexpr int scopeN = 1024;
    std::array<float, scopeN> scope {}; std::atomic<int> scopeW { 0 };
    zf::MeterValue mInL, mOutL, mOutR;
    std::array<std::atomic<float>, 7> srcView;   // valor actual de cada fuente de modulacion
    std::atomic<int> stepNow { 0 };
    std::atomic<float> lfoPhaseView[4];          // fases de chorus, flanger, phaser, ensemble (para dibujar)

private:
    static zf::Layout layout();
    void buildPresets();
    double fs = 48000.0;
    juce::Random rnd { 77 };

    // modulos
    vm::DL chDL[2], flDL[2], enDL[2], vdDL[2], dbDL[2], viDL[2], roDL[2], foIn;
    float chPh = 0, flPh = 0, phPh = 0, enPh = 0, enPh2 = 0, vdPh = 0, viPh = 0, trPh = 0, rmPh = 0, roPhH = 0, roPhD = 0, roSpeedNow = 1;
    float flFbState[2] {};
    float apZ[2][24] {}; float phFbState[2] {};
    vm::Shifter hzSh[2][2], dbSh[2], mpSh[2];
    float roLp[2] {};
    // formant (PSOLA): analisis de periodo + granos re-muestreados
    std::vector<float> foBuf; int foW = 0; int foPeriod = 240; float foNextGrain = 0; int foAnalyse = 0;
    struct FoGrain { bool on = false; float centre = 0; int age = 0, len = 0; };
    FoGrain foGr[8];
    std::vector<float> foOut; int foOutR = 0;
    // color / tono
    float toneLp[2] {}, colLp[2] {}, colHp[2] {}; zf::DCBlock dc[2];
    // modulacion
    float lfoPh[2] {}, lfoRnd[2] {}, lfoPrevPh[2] {};
    float envVal = 0, envStage = 0, follow = 0, stepVal = 0, vel = 0.8f, modWheel = 0, lastLvl = 0;
    double clock = 0;
    float modSm[vm::dCount] {};
};
