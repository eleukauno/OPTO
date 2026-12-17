#pragma once
#include "ZFSynth.h"
#include <juce_audio_formats/juce_audio_formats.h>
#include "Analysis.h"

// HUSTLE AUDIO TO MIDI: graba el audio que entra (pista del DAW, o el microfono en la version standalone),
// lo analiza en un hilo aparte y lo convierte en notas MIDI editables. Modo una nota (voz, tarareo, bajo,
// guitarra) y modo acordes (piano, rhodes, guitarra, pads). Exporta .mid, arrastra al DAW y copia.
class AudioToMidiProcessor : public zf::ProcessorBase, private juce::Thread
{
public:
    AudioToMidiProcessor();
    ~AudioToMidiProcessor() override;
    void prepareToPlay (double fs, int block) override;
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    double getTailLengthSeconds() const override { return 0.0; }
    void getStateInformation (juce::MemoryBlock& d) override { writeNotesToState(); ProcessorBase::getStateInformation (d); }
    void setStateInformation (const void* data, int size) override { ProcessorBase::setStateInformation (data, size); readNotesFromState(); }

    // ---------------------------------------------------- grabacion (audio thread escribe, el resto lee)
    static constexpr int maxSeconds = 180, ovBlock = 256;
    std::vector<float> rec;                 // mono
    std::vector<float> overview;            // pico por bloque de 256 muestras
    std::atomic<int> recLen { 0 };
    std::atomic<bool> recording { false }, playing { false }, loading { false };
    std::atomic<int> playPos { 0 };
    std::atomic<float> inLevel { 0 }, outLevel { 0 };
    std::atomic<int> clipHold { 0 };
    std::atomic<double> recBpm { 120.0 }, recOffsetBeats { 0.0 };
    double sampleRate() const { return fs; }
    double seconds() const { return recLen.load() / fs; }

    void startRecording();
    void stopAll();
    void togglePlay();
    void clearAll();
    bool loadAudioFile (const juce::File& f, juce::String& err);
    juce::File saveSession();

    // ---------------------------------------------------- analisis
    void requestAnalysis();               // completo (ANALYZE)
    void requestResegment();              // solo volver a cortar notas (cambio de sensibilidad)
    std::atomic<float> progress { -1.0f };
    std::atomic<int> resultVersion { 0 };
    int pulledVersion = 0;
    bool pullResults();                   // hilo de la interfaz: true si hubo resultados nuevos

    // ---------------------------------------------------- modelo de edicion (hilo de la interfaz)
    std::vector<a2m::DNote> detected;
    std::vector<a2m::ChordSeg> chords;
    a2m::KeyResult keyRes;
    hk::Notes notes;
    hk::History<hk::Notes> history;
    hk::Notes preTransform; bool hasPre = false;   // para que cuantizar / swing / humanize / velocidad se puedan mover en vivo
    bool manualEdits = false;
    int correctedCount = 0;
    int vibratoCount = 0, slideCount = 0;
    void rebuildNotes();                  // detectadas -> notas (con correccion de escala si corresponde)
    void beginTransform();                // primer toque de los controles de edicion
    void applyTransform();
    void commitManualEdit() { hasPre = false; manualEdits = true; publish(); }
    void pushHistory() { history.push (notes); }
    void undo() { if (history.doUndo (notes)) { hasPre = false; publish(); } }
    void redo() { if (history.doRedo (notes)) { hasPre = false; publish(); } }
    double bpm() const { return recBpm.load(); }
    double beatsToSec (double b) const { return (b - recOffsetBeats.load()) * 60.0 / bpm(); }
    double secToBeats (double s) const { return s * bpm() / 60.0 + recOffsetBeats.load(); }
    int activeKey() const;                // tonalidad usada para corregir (-1 = libre)
    int activeScale() const;
    juce::File writeMidiFile (bool selectedOnly = false);
    void publish();                       // notas -> hilo de audio (para escucharlas)
    bool flats() const { const int k = activeKey(); return k >= 0 ? hk::keyUsesFlats (k, activeScale()) : true; }
    static const juce::StringArray quantNames;
    double gridBeats() const;

private:
    static zf::Layout layout();
    void run() override;
    void writeNotesToState();
    void readNotesFromState();
    a2m::Params params() const;
    double fs = 48000.0;
    zf::HostTime host;
    bool wasHostPlaying = false;

    // hilo de analisis
    a2m::Analyzer an;
    int fedSamples = 0;
    std::atomic<int> job { 0 };           // 1 = completo, 2 = recortar
    std::atomic<int> generation { 0 };
    std::atomic<int> lastJob { 0 };
    std::atomic<bool> armFlag { false };
    int anGeneration = -1;
    juce::CriticalSection resLock;
    std::vector<a2m::DNote> resNotes; std::vector<a2m::ChordSeg> resChords; a2m::KeyResult resKey;

    // escucha MIDI
    struct PV { int note = -1; float env = 0, vel = 0; double ph = 0, f = 0; bool rel = false; };
    PV voices[24];
    juce::SpinLock nlock; std::vector<std::array<float, 4>> pendingEv, activeEv; bool hasPendingEv = false; size_t evIdx = 0;
    bool sounding[128] {};
    std::atomic<float> *pGain, *pMonitor, *pPower, *pListen, *pPlayVol, *pBpm, *pAlign;   // sin Strings en el hilo de audio
};
