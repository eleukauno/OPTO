#pragma once
#include "ZFSynth.h"

// ZF - DARKVERB v2: reverb con caracter. 12 algoritmos (Room, Hall, Plate, Chamber, Cathedral, Spring,
// Shimmer, Gated, Reverse, Lo-Fi, Infinite, Bloom) sobre un tanque FDN de 8 lineas modulado, con
// reflexiones tempranas por algoritmo, difusion de entrada, bloom, shimmer, lo-fi, gate, ducking y freeze.
class DarkVerbProcessor : public zf::ProcessorBase
{
public:
    DarkVerbProcessor();
    void prepareToPlay (double fs, int block) override;
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    double getTailLengthSeconds() const override { return 30.0; }

    zf::MeterValue mIn, mOut;
    std::atomic<float> duckNow { 0 }, wetLevel { 0 };
    static const juce::StringArray& typeNames();

private:
    static zf::Layout layout();
    static constexpr int N = 8, NAP = 4, NBL = 4, NSP = 48, NER = 14;
    double fs = 48000.0;
    // tanque
    std::vector<float> line[N]; int w[N] {}; float lp[N] {}, lo[N] {}; float modPh[N] {};
    // pre-delay (tambien alimenta las tempranas)
    std::vector<float> pre[2]; int preW = 0;
    // difusores de entrada y bloom
    struct AP { std::vector<float> b; int w = 0; int d = 1;
        inline float run (float x, float g) noexcept { const int n = (int) b.size(); int r = w - d; if (r < 0) r += n;
            const float y = b[(size_t) r]; const float v = x + g * y; b[(size_t) w] = v; w = (w + 1 == n) ? 0 : w + 1; return y - g * v; } };
    AP diff[2][NAP], bloomAp[2][NBL];
    float spring[2][NSP] {};          // cascada dispersiva (chirp de resorte)
    // shimmer
    std::vector<float> shBuf; int shW = 0; float shD = 0; float shFb = 0;
    // lo-fi
    float holdL = 0, holdR = 0, holdPh = 0;
    // gate / ducking / limitador
    float duckEnv = 0, gateEnv = 0, gateGain = 1, gateHold = 0, limEnv = 0;
    float swell = 0;
    zf::SVF inHp[2], outLp[2], outHp[2], lofiLp[2];
};
