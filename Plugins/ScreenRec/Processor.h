#pragma once
#include "ZFBase.h"
#include "Session.h"

// =====================================================================================
//  ZF SCREEN RECORDER — cada instancia es un "tap" de un canal de la mixer de FL.
//  Ponelo en el Master (BEAT) y en el canal de tu microfono despues de su cadena (MIC).
// =====================================================================================
class ScreenRecProcessor : public zf::ProcessorBase, private juce::AudioProcessorValueTreeState::Listener
{
public:
    ScreenRecProcessor();
    ~ScreenRecProcessor() override;
    void prepareToPlay (double fs, int block) override;
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool isBusesLayoutSupported (const BusesLayout& l) const override
    {
        const auto o = l.getMainOutputChannelSet();
        return (o == juce::AudioChannelSet::stereo() || o == juce::AudioChannelSet::mono()) && l.getMainInputChannelSet() == o;
    }
    static zf::Layout layout();
    zfr::Tap tap;
private:
    void parameterChanged (const juce::String& id, float v) override;
    void syncTap();
    std::atomic<float>* pRole = nullptr; std::atomic<float>* pCap = nullptr; std::atomic<float>* pGain = nullptr; std::atomic<float>* pMaster = nullptr;
};
