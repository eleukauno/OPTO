#include "Processor.h"
#include "Editor.h"

zf::Layout ScreenRecProcessor::layout()
{
    zf::Layout l;
    l.add (zf::pChoice ("role", "Role", { "BEAT (Master)", "MIC (Voice)", "AUX 1", "AUX 2" }, 0));
    l.add (zf::pBool ("capture", "Capture", true));
    l.add (zf::pFloat ("gain", "Record Gain", { -24.0f, 24.0f, 0.1f }, 0.0f, "dB"));
    l.add (zf::pBool ("tomaster", "To Master", true));
    return l;
}

ScreenRecProcessor::ScreenRecProcessor()
    : zf::ProcessorBase (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true).withOutput ("Output", juce::AudioChannelSet::stereo(), true), layout(), "ZFScreenRec")
{
    pRole = apvts.getRawParameterValue ("role"); pCap = apvts.getRawParameterValue ("capture");
    pGain = apvts.getRawParameterValue ("gain"); pMaster = apvts.getRawParameterValue ("tomaster");
    for (auto id : { "role", "capture", "gain", "tomaster" }) apvts.addParameterListener (id, this);
    syncTap();
    zfr::Session::get().addTap (&tap);
}

ScreenRecProcessor::~ScreenRecProcessor()
{
    for (auto id : { "role", "capture", "gain", "tomaster" }) apvts.removeParameterListener (id, this);
    zfr::Session::get().removeTap (&tap);
}

void ScreenRecProcessor::syncTap()
{
    tap.role = (int) std::lround (pRole->load());
    tap.capture = pCap->load() > 0.5f;
    tap.gain = juce::Decibels::decibelsToGain (pGain->load());
    tap.toMaster = pMaster->load() > 0.5f;
}

void ScreenRecProcessor::parameterChanged (const juce::String&, float) { syncTap(); }

void ScreenRecProcessor::prepareToPlay (double fs, int block) { tap.prepare (fs, block); }

void ScreenRecProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd;
    midi.clear();
    const int n = buffer.getNumSamples();
    for (int c = getTotalNumInputChannels(); c < buffer.getNumChannels(); ++c) buffer.clear (c, 0, n);
    if (auto* ph = getPlayHead()) if (auto pos = ph->getPosition()) if (auto b = pos->getBpm()) tap.bpm = *b;
    if (! tap.capture.load()) return;                     // apagado: el audio pasa intacto y no se graba
    tap.process (buffer.getArrayOfReadPointers(), buffer.getNumChannels(), n);
    // MIC / AUX sin "TO MASTER": se graba aparte y no llega al Master (asi la voz nunca se duplica)
    if (tap.role.load() != zfr::roleBeat && ! tap.toMaster.load()) buffer.clear();
}

juce::AudioProcessorEditor* ScreenRecProcessor::createEditor() { return new ScreenRecEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ScreenRecProcessor(); }
