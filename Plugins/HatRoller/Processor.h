#pragma once
#include <juce_audio_formats/juce_audio_formats.h>
#include "ZFSynth.h"

// ZF - HATROLLER v2: instrumento de hi-hats de trap con mapa MIDI de rolls.
//   C1..B1  : golpe simple en 12 alturas (F1 = afinacion original)
//   C2..B2  : rolls por velocidad (1/8 ... 1/64T, rampas que aceleran/frenan, random)
//   C3..C5  : rolls afinados (C3 = original) a la velocidad "Main Rate": se pueden tocar melodias de rolls
// Solo suena mientras hay notas: con el DAW parado y sin notas, silencio total.
class HatRollerProcessor : public zf::SynthBase
{
public:
    bool isBusesLayoutSupported (const BusesLayout& l) const override
    {
        const auto o = l.getMainOutputChannelSet();
        return (o == juce::AudioChannelSet::stereo() || o == juce::AudioChannelSet::mono()) && l.getMainInputChannelSet().isDisabled();
    }
    HatRollerProcessor();
    void prepareToPlay (double fs, int block) override;
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    double getTailLengthSeconds() const override { return 1.5; }
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    zf::MeterValue mOut;
    std::atomic<int> activeKeys { 0 };
    std::atomic<float> lastHitPitch { 0 }, lastHitVel { 0 };
    std::atomic<int> hitCounter { 0 };

    // muestra del usuario (se carga en el hilo de mensajes)
    bool loadUserSample (const juce::File& f);
    void clearUserSample();
    juce::String userSampleName() const { const juce::SpinLock::ScopedLockType l (sampleLock); return userName; }

    static constexpr int numKits = 8;
    static const char* kitNames[numKits];

private:
    static zf::Layout layout();
    double fs = 48000.0;
    zf::HostTime host;
    bool wasPlaying = false;

    // ---- sonido: golpe cerrado y abierto pre-renderizados
    std::vector<float> hitClosed, hitOpen;
    int renderedKit = -1; float renderedDecay = -1, renderedTone = -1, renderedOpen = -1;
    void renderKit (int kit, float decayMs, float tone, float openMs);

    mutable juce::SpinLock sampleLock;
    std::shared_ptr<std::vector<float>> userSample;   // mono, ya remuestreado a fs
    juce::String userName, userPath;

    // ---- voces (cada golpe es una voz)
    struct HitVoice { bool on = false; double pos = 0, rate = 1; float gain = 0, panL = 1, panR = 1; bool open = false; int age = 0; };
    static constexpr int maxVoices = 24;
    HitVoice voices[maxVoices];
    int voiceAge = 0;
    void fire (float pitchSt, float vel, float pan, bool open);

    // ---- rolls activos (uno por tecla apretada)
    struct Roll
    {
        bool on = false; int note = 0; float vel = 0; int mode = 0; float rateHits = 8;   // golpes por negra
        float pitchBase = 0; double nextHit = 0; double startSample = 0; int count = 0; bool single = false;
    };
    Roll rolls[16];
    double sampleClock = 0;
    juce::Random rnd;
    float bend = 0, modWheel = 0;
    float limEnv = 0;
    zf::SVF hpS[2];
};
