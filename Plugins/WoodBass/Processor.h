#pragma once
#include <juce_audio_formats/juce_audio_formats.h>
#include "ZFBase.h"
#include "ZFDsp.h"
#include "ZFSynth.h"
#include <array>

// =====================================================================================
//  ZF - WOODBASS: bajo acustico multisample.
//  Grabaciones reales (CC0) incluidas en el plugin:
//    UPR1  contrabajo Otto Rubner 1958 (D. Smolken) pizzicato, 3 capas x 4 round robin
//    UPR2  contrabajo solo VSCO-2 pizzicato, 2 capas x 2 RR
//    ARC1  Rubner arco (p / f / ff, arco arriba / abajo) con loop
//    ARC2  contrabajo VSCO-2 arco con vibrato, con loop
//    SPIC  contrabajo VSCO-2 spiccato     TREM  contrabajo VSCO-2 tremolo
//    CPIZ  seccion de cellos VSCO-2 pizzicato      NOIS  ruidos reales del Rubner (slaps, golpes, mute, dedos)
//  Los instrumentos sin grabacion propia estan marcados PROVISIONAL y se pueden reemplazar
//  con grabaciones del usuario (carpeta por instrumento). Ver docs/WOODBASS_SAMPLE_SPEC.md
// =====================================================================================
namespace wb
{
    enum Set { UPR1, UPR2, ARC1, ARC2, SPIC, TREM, CPIZ, NOIS, USER, numSets };
    enum Cls { REAL, VOICED, PROVISIONAL };
    enum Art { aUpright, aPizz, aFinger, aMuted, aBowed, aDeep, aStacc, aTrem, aSlap, numArts };

    struct Zone { int set = 0, root = 60, vel = 0, rr = 0, loopA = 0, loopB = 0; float gain = 1; std::vector<juce::int16> data; juce::String name; };

    struct InstDef
    {
        const char* name; const char* cat; int pizz, arco, cls;
        float bodyHz, bodyDb, woodHz, woodDb, brightDb, lpHz, decay, attackDb, subDb, mwah, pickup, noiseDb;
        const char* note;   // que es / que falta
    };
}

class WoodBassProcessor : public zf::SynthBase, private juce::Thread
{
public:
    WoodBassProcessor();
    ~WoodBassProcessor() override;
    bool isBusesLayoutSupported (const BusesLayout& l) const override
    {
        const auto o = l.getMainOutputChannelSet();
        return (o == juce::AudioChannelSet::stereo() || o == juce::AudioChannelSet::mono()) && l.getMainInputChannelSet().isDisabled();
    }
    void prepareToPlay (double fs, int block) override;
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    double getTailLengthSeconds() const override { return 3.0; }
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    static const std::array<wb::InstDef, 50>& instruments();
    static const juce::StringArray artNames, roomNames;

    std::atomic<bool> ready { false };
    std::atomic<int> zonesLoaded { 0 };
    juce::MidiKeyboardState keyboard;
    std::atomic<float> vu { 0 }, pitchUi { 0 }, modUi { 0 }, uiBend { -2.0f }, uiMod { -2.0f };
    std::atomic<int> activeArt { 0 };

    // grabaciones del usuario por instrumento
    juce::String userFolderFor (int slot) const;
    void setUserFolder (int slot, const juce::String& path);
    int userZoneCount() const { return userCount.load(); }
    bool waitUntilReady (int ms) { for (int i = 0; i < ms / 10 && ! ready.load(); ++i) juce::Thread::sleep (10); return ready.load(); }

private:
    static zf::Layout layout();
    void buildPresets();
    void run() override;               // carga de samples en segundo plano
    void loadUserZones (int slot);
    const wb::Zone* pick (int set, int note, int velLayer, int& rrCounter) const;

    double fs = 48000.0;
    std::vector<wb::Zone> zones;                       // de fabrica (no se tocan despues de cargar)
    std::shared_ptr<std::vector<wb::Zone>> userZones;  // del usuario (se cambian con un SpinLock)
    juce::SpinLock userLock; std::atomic<int> userCount { 0 }; int userSlotLoaded = -1;
    std::map<int, juce::String> userFolders;
    int rrCount[wb::numSets][128] {};

    struct Voice
    {
        bool on = false, released = false; int note = 0; float vel = 0;
        const wb::Zone* z = nullptr; double pos = 0, inc = 1; float gain = 1, env = 0, rel = 0.999f, decayC = 1.0f, decayEnv = 1.0f;
        float atkEnv = 0, atkC = 0.5f; float fade = 1.0f; bool fading = false; int age = 0;
        float glideFrom = 0; float humanCents = 0;
        // capa de ruido (dedo / slap / mute)
        const wb::Zone* nz = nullptr; double npos = 0; float ngain = 0;
        // sub octava y mwah
        float subPh = 0, subInc = 0, subG = 0; float mwahEnv = 0;
        std::shared_ptr<std::vector<wb::Zone>> keep;   // mantiene vivas las zonas de usuario
    };
    static constexpr int maxVoices = 24;
    Voice voices[maxVoices];
    int lastNote = -1; float bend = 0, modWheel = 0; juce::Random rnd { 11 };
    void noteOn (int note, float velocity);
    void noteOff (int note);

    // cadena de tono
    zf::SVF body[2], wood[2], bright[2], lp[2], mwahF[2], pick1[2], pick2[2], eqLo[2], eqMid[2], eqHi[2], dustLp[2], dustHp[2], roomLp[2];
    float proxLp[2] {};
    // reverb de sala (FDN 4 lineas)
    std::vector<float> rvLine[4]; int rvW[4] {}; float rvDamp[4] {}; std::vector<float> rvPre; int rvPreW = 0;
    float compEnv = 0, wowPh = 0, crackle = 0, vuEnv = 0;
};
