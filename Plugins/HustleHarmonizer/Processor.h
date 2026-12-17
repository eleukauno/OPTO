#pragma once
#include "ZFSynth.h"
#include <juce_audio_formats/juce_audio_formats.h>
#include "Harmony.h"

// HUSTLE HARMONIZER: generador de progresiones de acordes (2 a 8 acordes) con teoria real.
// Saca MIDI de verdad (salida MIDI del plugin, archivo .mid y arrastre al DAW) y tiene un piano
// electrico de escucha. Cada acorde se edita, se bloquea o se regenera por separado.

// piano electrico simple para escuchar (FM de 2 operadores + campanita de la pua)
struct HHPreview
{
    struct V { int note = -1; float vel = 0, env = 0, idx = 0, tine = 0, pan = 0.5f; bool rel = false; double ph = 0, pm = 0, pt = 0, f = 0; juce::uint32 age = 0; };
    static constexpr int NV = 40;
    V v[NV]; double fs = 48000; juce::uint32 counter = 0; float spread = 0.7f; double trem = 0;
    void prepare (double s) { fs = s; for (auto& x : v) x = V(); }
    void on (int note, int vel)
    {
        V* t = nullptr;
        for (auto& x : v) if (x.note == note && x.env > 0) { t = &x; break; }
        if (! t) for (auto& x : v) if (x.env <= 0.0001f) { t = &x; break; }
        if (! t) { t = &v[0]; for (auto& x : v) if (x.age < t->age) t = &x; }
        t->note = note; t->vel = vel / 127.0f; t->env = juce::jmax (t->env, 0.0001f); t->rel = false;
        t->f = 440.0 * std::pow (2.0, (note - 69) / 12.0); t->idx = 1.6f + 1.8f * t->vel; t->tine = 0.5f * t->vel;
        t->pan = juce::jlimit (0.0f, 1.0f, 0.5f + (note - 60) / 48.0f * spread); t->age = ++counter;
    }
    void off (int note) { for (auto& x : v) if (x.note == note && ! x.rel) x.rel = true; }
    void allOff() { for (auto& x : v) x.rel = true; }
    void hardStop() { for (auto& x : v) { x.env = 0; x.note = -1; } }
    void render (float* L, float* R, int n, float gain)
    {
        const double tp = juce::MathConstants<double>::twoPi;
        const float decay = (float) std::exp (-1.0 / (fs * 2.6)), relK = (float) std::exp (-1.0 / (fs * 0.28));
        const float idxK = (float) std::exp (-1.0 / (fs * 0.35)), tineK = (float) std::exp (-1.0 / (fs * 0.05));
        for (int i = 0; i < n; ++i)
        {
            trem += 4.6 / fs; if (trem > 1) trem -= 1;
            const float tr = 1.0f - 0.08f * (float) (0.5 + 0.5 * std::sin (tp * trem));
            float l = 0, r = 0;
            for (auto& x : v)
            {
                if (x.env <= 0.00001f) continue;
                if (x.rel) x.env *= relK; else { x.env = juce::jmin (1.0f, x.env + 0.004f); if (x.env >= 0.999f) x.env = 0.999f; x.env *= decay; }
                x.idx = 0.35f + (x.idx - 0.35f) * idxK; x.tine *= tineK;
                x.pm += x.f / fs; if (x.pm > 1) x.pm -= 1;
                x.pt += x.f * 14.0 / fs; if (x.pt > 1) x.pt -= 1;
                const double m = std::sin (tp * x.pm) * x.idx;
                x.ph += x.f / fs; if (x.ph > 1) x.ph -= 1;
                const float s = ((float) std::sin (tp * x.ph + m) + x.tine * (float) std::sin (tp * x.pt)) * x.env * x.vel * tr;
                l += s * (1.0f - x.pan); r += s * x.pan;
                if (x.env < 0.00002f) { x.env = 0; x.note = -1; }
            }
            L[i] = std::tanh (l * gain); R[i] = std::tanh (r * gain);
        }
    }
};

class HarmonizerProcessor : public zf::SynthBase
{
public:
    HarmonizerProcessor();
    void prepareToPlay (double fs, int block) override;
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool producesMidi() const override { return true; }
    double getTailLengthSeconds() const override { return 1.0; }
    bool isBusesLayoutSupported (const BusesLayout& l) const override
    {
        const auto o = l.getMainOutputChannelSet();
        return (o == juce::AudioChannelSet::stereo() || o == juce::AudioChannelSet::mono()) && l.getMainInputChannelSet().isDisabled();
    }
    void getStateInformation (juce::MemoryBlock& d) override { writeProgToState(); ProcessorBase::getStateInformation (d); }
    void setStateInformation (const void* data, int size) override { ProcessorBase::setStateInformation (data, size); readProgFromState(); }

    // ---------------------------------------------------- estado musical (solo desde el hilo de la interfaz)
    struct Snapshot { hh::Progression prog; hk::Notes notes; int rk = 9, rs = 1; bool operator== (const Snapshot&) const { return false; } };
    hh::Engine engine;
    hh::Progression prog;
    hk::Notes notes;
    int resolvedKey = 9, resolvedScale = 1;          // tonalidad real (cuando esta en Random)
    std::vector<hh::Progression> variations;
    hh::Progression original;                         // para volver despues de probar variaciones
    hk::History<Snapshot> history;
    bool notesEdited = false;

    hh::Settings settings() const;
    hh::NoteOpts noteOpts() const;
    void pushHistory();
    void undo(); void redo();
    void generate (bool newKey);
    void regenerateChord (int i);
    void rebuildNotes();                              // acordes -> notas (pierde ediciones a mano)
    void rebuildChordNotes (int i);                   // solo el tramo de un acorde
    void makeVariations (int n);
    void loadVariation (int i);                       // -1 = original
    void chordsFromNotes();                           // despues de editar notas: renombra los acordes
    void setChordBeats (int i, double beats);
    void duplicateChord (int i);
    void deleteChord (int i);
    void publish();                                   // manda las notas al hilo de audio
    bool flats() const { return hk::keyUsesFlats (resolvedKey, resolvedScale); }
    double loopBeats() const { return hh::totalBeats (prog); }
    double exportBpm() const { return hostBpm.load() > 0 ? hostBpm.load() : (double) val ("bpm"); }
    juce::File writeMidiFile (const juce::String& name = {});
    juce::File renderAudioFile();
    juce::String presetLabel() const;
    void syncProg() { writeProgToState(); }

    // ---------------------------------------------------- transporte / escucha
    std::atomic<bool> previewPlaying { false };
    std::atomic<double> playBeat { -1.0 }, hostBpm { 0.0 };
    std::atomic<float> level { 0.0f };
    void audition (const std::vector<int>& pitches);
    void stopAll() { stopRequest = true; }

    static juce::String keyNameFull (int k) { return k >= 12 ? juce::String ("Random") : hk::noteName (k, false); }

private:
    static zf::Layout layout();
    void writeProgToState();
    void readProgFromState();
    double fs = 48000.0;
    zf::HostTime host;
    juce::SpinLock lock;
    hk::Notes pending, active; bool hasPending = false; double pendingLen = 16, activeLen = 16;
    bool sounding[128] {};
    double internalBeat = 0, lastEnd = -1;
    bool wasPlaying = false;
    HHPreview synth;
    std::array<int, 16> audPitch {}; int audCount = 0; bool audNew = false; int audLeft = 0; std::array<int, 16> audOn {}; int audOnCount = 0;
    std::atomic<bool> stopRequest { false };
    std::atomic<float> *pPower, *pMidiOut, *pPreview, *pSpread, *pBpm, *pContinuous, *pVolume;   // sin Strings en el hilo de audio
};
