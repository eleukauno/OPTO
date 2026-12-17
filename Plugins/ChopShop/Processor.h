#pragma once
#include "ZFSynth.h"

// ZFIVECHOPPER (antes CHOPSHOP): chopea el loop solo, SIN RETRASO.
// Cada paso del patron toca un slice que ya sono en este mismo compas (o en el compas anterior si el
// slice todavia no paso), asi el chop queda pegado al tempo desde el primer compas.
// Cadena: INPUT -> HPF/LPF -> DRIVE/TAPE -> CHOP -> EQ -> COMP -> OUTPUT.
class ChopShopProcessor : public zf::ProcessorBase
{
public:
    ChopShopProcessor();
    void prepareToPlay (double fs, int block) override;
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;

    struct Step { int src = 0; bool rev = false; bool half = false; int stut = 1; bool mute = false; };
    static constexpr int maxSlices = 32;
    Step pattern[maxSlices];          // patron en uso (lo arma el audio)
    Step manual[maxSlices];           // patron editado a mano (modo MANUAL)
    std::atomic<int> curSlice { 0 }, numSlicesNow { 16 }, patternStamp { 0 };
    std::atomic<bool> regenerate { false };
    // forma de onda del ultimo compas completo (para las casillas)
    static constexpr int wavePts = 1024;
    std::atomic<float> wave[wavePts];
    std::atomic<float> vuDb { -60.0f }, grDb { 0.0f };
    double bpmNow = 90.0;

    void saveManual();          // guarda el patron manual en el estado del proyecto
    void loadManual();
    void copyPatternToManual() { for (int i = 0; i < maxSlices; ++i) manual[i] = pattern[i]; saveManual(); }
    void setStateInformation (const void* data, int size) override { ProcessorBase::setStateInformation (data, size); loadManual(); }

private:
    static zf::Layout layout();
    void buildPattern (int nSl);
    double fs = 48000.0;
    zf::HostTime host;
    std::vector<float> cur[2], prev[2];
    std::vector<int> curOn, prevOn;
    int curLen = 0, prevLen = 0, wIdx = 0;
    long long lastCycle = -999;
    int seedUsed = -1, slicesUsed = -1, orderUsed = -1;
    float env = 0, envSlow = 0, hold = 0, compEnv = 0;
    juce::Random rnd;
    zf::SVF hp[2], lp[2];
    zf::Biquad eqL[2], eqM[2], eqH[2];
    float lastEq[3] { -99, -99, -99 };
    float tapeLp[2] {};
    int lastWhich = 0, lastStep = -1; float xf = 0, lastCh[2] {};
    float rmsAcc = 0; int rmsN = 0;
};
