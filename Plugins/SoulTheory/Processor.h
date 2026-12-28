#pragma once
#include "ZFSynth.h"
#include <juce_audio_formats/juce_audio_formats.h>
#include "Composer.h"
#include "Synth.h"

// =====================================================================================
//  SOUL THEORY — Jazz & Soul Harmonic Engine (Hustle Studios / zerofive)
//  Genera acordes, melodias, contramelodia, bajo, strum y arpegios como MIDI real.
//  Suena con sus propios instrumentos, sale por MIDI y se arrastra / exporta al DAW.
// =====================================================================================
class SoulTheoryProcessor : public zf::SynthBase
{
public:
    SoulTheoryProcessor();
    void prepareToPlay (double fs, int block) override;
    void releaseResources() override { engine.kill(); }
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool producesMidi() const override { return true; }
    double getTailLengthSeconds() const override { return 3.0; }
    bool isBusesLayoutSupported (const BusesLayout& l) const override
    {
        const auto o = l.getMainOutputChannelSet(), i = l.getMainInputChannelSet();
        if (o != juce::AudioChannelSet::stereo() && o != juce::AudioChannelSet::mono()) return false;
        return i.isDisabled() || i == o;
    }
    void processBlockBypassed (juce::AudioBuffer<float>&, juce::MidiBuffer& midi) override { shutDown (midi); }
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;
    void setCurrentProgram (int i) override { loadPreset (i); }

    // ---------------------------------------------------------- composicion (hilo de mensajes)
    st::Composition comp;
    st::Settings settings() const;
    std::array<st::VoiceCfg, 10> voiceCfg() const;
    void generate (bool all);                 // GENERATE: capas marcadas y no bloqueadas
    void regenerateLayer (int which, bool variation);   // 0 acordes 1 melodia 2 contra 3 bajo 4 strum 5 arpegio
    void revoiceOnly();                       // cambios del motor de armonia: reacomoda las voces
    void setChord (int index, const st::Chord& c, bool undoable = true);
    void setChordType (int index, int rootPc, int type, bool undoable);   // perillas ROOT / TYPE
    void notesEdited();                       // despues de editar en el piano roll
    void loadPreset (int i);
    void publish();                           // manda las notas al hilo de audio
    juce::String keyName() const;
    bool flats() const;
    hk::History<st::Composition> history;
    void pushUndo() { history.push (comp); }
    bool undo() { if (history.doUndo (comp)) { publish(); return true; } return false; }
    bool redo() { if (history.doRedo (comp)) { publish(); return true; } return false; }
    std::atomic<int> compSerial { 0 };        // cambia cuando cambia la composicion (la interfaz se refresca)

    // ---------------------------------------------------------- MIDI a archivo
    juce::File exportLayer (int part, bool showFile);   // part: st::Part, 0 = acordes (todas las voces), -1 = arreglo completo
    juce::File exportVoice (int voice, bool showFile);

    // ---------------------------------------------------------- transporte / estado para la interfaz
    std::atomic<bool> previewPlaying { false };
    std::atomic<double> playBeat { -1.0 };
    std::atomic<double> hostBpm { 90.0 };
    std::atomic<float> uiBend { 0 }, uiMod { 0 };
    juce::MidiKeyboardState keyboard;
    bool noteSounding (int n) const { return (activeBits[(size_t) (n >> 5)].load() >> (n & 31)) & 1u; }
    double barBeats() const;
    std::atomic<int> triggeredChord { -1 };
    std::atomic<int> auditionReq { -1 };
    std::atomic<int> listenMask { 0x7f };         // capas que se escuchan / salen por MIDI (boton SOLO TAB)
    std::atomic<bool> soloTab { false };          // escuchar un acorde (clic en la tarjeta)
    void refresh (int group);                     // 0 todo (misma semilla) 1 voicing 2 melodia 3 bajo 4 strum 5 arpegio 6 capas (sin acordes)

    static const juce::StringArray keyNames;
    struct PresetInfo { juce::String cat, name; };
    std::vector<PresetInfo> presetList;

    juce::uint32 melSeed = 11, detailSeed = 23;

private:
    static zf::Layout layout();
    std::atomic<float>* pVol[7] {}; std::atomic<float>* pMute[7] {}; std::atomic<float>* pSolo[7] {}; std::atomic<float>* pInst[7] {};
    std::atomic<float>* pSat = nullptr; std::atomic<float>* pTape = nullptr; std::atomic<float>* pVinyl = nullptr; std::atomic<float>* pRoom = nullptr;
    std::atomic<float>* pPower = nullptr; std::atomic<float>* pSound = nullptr; std::atomic<float>* pMidiCh = nullptr;
    bool poweredDown = false, soundWasOn = false, hostWasPlaying = false;
    std::vector<float> scratchL, scratchR;
    void shutDown (juce::MidiBuffer& midi);
    std::atomic<float>* pMaster = nullptr; std::atomic<float>* pMidiOut = nullptr; std::atomic<float>* pKb = nullptr; std::atomic<float>* pBpm = nullptr;
    void buildPresets();
    st::Engine engine;
    double fs = 48000;

    // eventos para el audio (se cambian enteros con un spinlock)
    struct Ev { double beat; int note, vel, layer; bool on; };
    std::vector<Ev> events, pending; double evLength = 16; std::atomic<bool> hasPending { false };
    juce::SpinLock evLock;
    double pos = 0; bool wasPlaying = false; double lastHostPpq = -1;
    int active[st::numLayers][128] {};
    std::array<std::atomic<juce::uint32>, 4> activeBits {};
    std::vector<std::vector<int>> chordVoicingsAudio, pendingVoicings;   // para el modo "chord trigger" y escuchar acordes
    std::vector<int> triggerHeld[128];
    std::array<int, 12> auditionNotes {}; int auditionN = 0, auditionLeft = 0;
    void stopAll (juce::MidiBuffer& out, int sample);
    int instFor (int layer) const;
};
