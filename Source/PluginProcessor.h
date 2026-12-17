#pragma once
#include "Look.h"
#include "Presets.h"
#include <atomic>

class OptoProcessor : public juce::AudioProcessor
{
public:
    OptoProcessor();
    ~OptoProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "OPTO"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return numOptoPresets; }
    int getCurrentProgram() override { return currentPreset; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    // medidores (los lee la interfaz)
    std::atomic<float> meterGR { 0.0f };    // dB de reduccion (positivo)
    std::atomic<float> meterIn { 0.0f };    // pico lineal
    std::atomic<float> meterOut { 0.0f };   // pico lineal
    std::atomic<int>   presetChanged { 0 };

    int currentPreset = 0;
    float uiScale = 1.0f;      // tamano de la ventana (se guarda con el proyecto)
    int skin = 0;              // color: 0 claro, 1 invertido, 2 azul, 3 bordo, 4 naranja, 5 jade (se guarda con el proyecto)

private:
    void updateFilters();

    // oversampling seleccionable: OFF / 2x / 4x
    juce::dsp::Oversampling<float> os2 { 2, 1, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, true };
    juce::dsp::Oversampling<float> os4 { 2, 2, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, true };
    int osIndex = -1, maxBlock = 0;
    double baseRate = 44100.0;
    double osRate = 88200.0;
    void selectOversampling (int index);

    // detector
    dsp111::Biquad scHpf[2], scEmph[2];
    dsp111::DCBlock dc[2];
    float detEnv = 0.0f;
    float grState = 0.0f;   // dB
    float memory = 0.0f;    // "memoria" de la celda optica (0..1)

    float lastHpf = -1.0f, lastEmph = -1.0f;

    juce::SmoothedValue<float> gainSm, mixSm, threshSm;

    std::atomic<float>* pPeak;
    std::atomic<float>* pGain;
    std::atomic<float>* pLimit;
    std::atomic<float>* pEmph;
    std::atomic<float>* pSpeed;
    std::atomic<float>* pHpf;
    std::atomic<float>* pTube;
    std::atomic<float>* pMix;
    std::atomic<float>* pMode;
    std::atomic<float>* pAttack;
    std::atomic<float>* pRelease;
    std::atomic<float>* pSmooth;
    std::atomic<float>* pOs;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (OptoProcessor)
};
