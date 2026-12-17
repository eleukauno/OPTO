#pragma once
#include "ZFSynth.h"

// ZF - CHORDMACHINE: tocas una tecla y suena un acorde completo.
// Modo FIXED (siempre el mismo tipo de acorde) o KEY (acordes de la tonalidad elegida).
// Voicings de piano, inversion, strum y humanizado. Manda los acordes por MIDI y tambien tiene sonido propio.
class ChordMachineProcessor : public zf::SynthBase
{
public:
    ChordMachineProcessor();
    void prepareToPlay (double fs, int block) override;
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool producesMidi() const override { return true; }

    static const juce::StringArray chordTypes;
    std::vector<int> buildChord (int note) const;
    zf::MeterValue mOut;
    std::atomic<int> lastRoot { -1 }, lastCount { 0 };
    std::atomic<int> lastNotes[8];

private:
    static zf::Layout layout();
    double fs = 48000.0;
    struct Pending { int note; float vel; int delay; int source; };
    std::vector<Pending> pending;
    std::vector<std::pair<int, int>> active;   // (nota tocada, nota del acorde)
    struct Voice { int note = -1; float vel = 0, env = 0; bool rel = false; bool atk = true; float ph[3] {}; juce::uint32 age = 0; zf::SVF f; };
    static constexpr int NV = 24;
    Voice v[NV]; juce::uint32 counter = 0;
    juce::Random rnd;
    juce::dsp::Reverb verb;
    void voiceOn (int note, float vel);
    void voiceOff (int note);
};
