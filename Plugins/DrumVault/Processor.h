#pragma once
#include "Patterns.h"
#include "HustleKit.h"

// =====================================================================================
//  ZF DRUMVAULT - sampler de bateria de 8 canales + 64 pads + generador de sonidos y de MIDI
// =====================================================================================
namespace dv
{
    constexpr int kCh = 8, kPads = 64, kVoices = 64;
    inline juce::String cp (int c, const char* id) { return "c" + juce::String (c + 1) + id; }

    struct PadSlot
    {
        juce::String key; int link = -1;       // link: canal que dispara (-1 = sonido propio)
        float pitch = 0, vol = 0, pan = 0, a = 0, d = 2000, s = 100, r = 60, start = 0, end = 1, vsens = 0.7f; bool rev = false; int choke = 0;
    };

    struct Voice
    {
        const Sample* s = nullptr; int ch = -1, pad = -1, note = -1; double pos = 0, inc = 1, startS = 0, endS = 0; bool rev = false, loop = false, gate = true, gateMode = false;
        float vel = 1, gainL = 1, gainR = 1, env = 0, a = 0, d = 0, sus = 1, rr = 0, pEnv = 0, pEnvC = 0, fade = 1, fadeStep = 0; int stage = 0; juce::uint32 age = 0; int choke = 0;
        bool on() const { return s != nullptr; }
    };

    // efectos de canal (cada uno con su encendido)
    struct ChannelFx
    {
        double fs = 48000;
        BQ eq[2][4]; float lastEq[4] { 99, 99, 99, 99 };
        zf::SVF svf[2]; float compEnv = 0, trF = 0, trS = 0, crushHold[2] {}; int crushCnt = 0;
        std::vector<float> dly[2], rv[2]; int dw = 0, rw = 0; float dlp[2] {};
        float revPhase = 0;
        void prepare (double sr)
        {
            fs = sr; for (auto& d : dly) d.assign ((size_t) (sr * 2.1), 0.0f); for (auto& d : rv) d.assign ((size_t) (sr * 1.2), 0.0f);
            dw = rw = 0; compEnv = trF = trS = 0; for (auto& s : svf) s.reset(); for (auto& c : eq) for (auto& b : c) b.z1 = b.z2 = 0; for (auto& l : lastEq) l = 99;
        }
    };
}

class DrumVaultProcessor : public zf::ProcessorBase, private juce::Timer
{
public:
    DrumVaultProcessor();
    ~DrumVaultProcessor() override;
    void prepareToPlay (double fs, int block) override;
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool acceptsMidi() const override { return true; }
    double getTailLengthSeconds() const override { return 3.0; }
    bool isBusesLayoutSupported (const BusesLayout& l) const override;
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // ---- sonidos
    dv::SoundCache cache;
    std::array<juce::String, dv::kCh> chKey;           // clave del sonido de cada canal
    std::array<std::atomic<const dv::Sample*>, dv::kCh> chSample {};
    std::array<juce::String, dv::kCh> chName;
    void setChannelSound (int ch, const juce::String& key, const juce::String& name, const dv::DrumParams* p = nullptr);
    juce::String keyName (const juce::String& key) const;
    void preview (const juce::String& key, const dv::DrumParams* p = nullptr);
    std::atomic<const dv::Sample*> previewSample { nullptr };
    std::atomic<bool> previewStart { false };

    // ---- pads
    std::array<dv::PadSlot, dv::kPads> pads;
    std::array<std::atomic<const dv::Sample*>, dv::kPads> padSample {};
    std::atomic<int> bank { 0 };
    void setPadSound (int pad, const juce::String& key);
    void triggerPad (int pad, float vel);            // desde la interfaz
    std::array<std::atomic<float>, dv::kPads> padFlash {};
    struct PadQueue
    {
        juce::AbstractFifo fifo { 64 }; std::array<int, 64> p {}; std::array<float, 64> v {};
        void push (int pad, float vel) { int a, b, c, d; fifo.prepareToWrite (1, a, b, c, d); if (b > 0) { p[(size_t) a] = pad; v[(size_t) a] = vel; } fifo.finishedWrite (b); }
        bool pop (int& pad, float& vel) { int a, b, c, d; fifo.prepareToRead (1, a, b, c, d); if (b == 0) return false; pad = p[(size_t) a]; vel = v[(size_t) a]; fifo.finishedRead (1); return true; }
    } padQueue;
    void setCurrentProgram (int i) override { loadKit (i); }

    // ---- kits
    struct Kit { juce::String name, genre; std::array<int, 8> ids; std::vector<std::pair<juce::String, float>> values; };
    static const std::vector<Kit>& factoryKits();
    void loadKit (int i);
    juce::String kitName { "Init" };
    bool saveUserKit (const juce::String& name);
    bool loadUserKit (const juce::File& f);
    juce::File kitDir() const { auto d = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("zerofive").getChildFile ("DRUMVAULT").getChildFile ("Kits"); d.createDirectory(); return d; }
    juce::File generatedDir() const { auto d = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("zerofive").getChildFile ("DRUMVAULT").getChildFile ("Generated"); d.createDirectory(); return d; }
    juce::StringArray favorites, recent;
    void toggleFavorite (const juce::String& key); void addRecent (const juce::String& key);
    void saveLists();

    // ---- generador de sonidos
    dv::DrumParams genParams; std::array<bool, 16> genLock {};
    std::vector<std::pair<juce::String, dv::DrumParams>> generated;   // clave gen:* -> receta
    juce::String generateSound (int variationSeed, bool toChannel, int ch);
    void generateVariations (std::array<juce::String, 4>& out);
    void generateKit();
    juce::File saveGenerated (const juce::String& key);

    // ---- patrones
    dv::GenSettings gen;
    juce::SpinLock patLock;
    std::array<std::array<dv::Pattern, 4>, dv::kCh> pats;
    std::array<int, dv::kCh> varSel {};
    std::array<bool, dv::kCh> patLock8 {};
    std::array<juce::uint32, dv::kCh> patSeed {};
    void generatePattern (int ch, bool allVariations);
    void generateAll (bool onlyUnlocked = true);
    void setVariation (int v);
    hk::Notes patternNotes (int ch) const;            // ch < 0 = todos
    juce::File exportMidi (int ch, const juce::String& suffix = {});
    std::atomic<double> playBeat { -1.0 };
    std::atomic<bool> internalPlay { false };
    std::atomic<double> hostBpm { 0.0 };

    // ---- analisis de referencia
    struct RefResult { bool ok = false; double bpm = 0; float swing = 0, density = 0, velVar = 0, bright = 0.5f, lowRatio = 0.3f, transient = 0.5f, decay = 0.5f; int genre = 0; juce::String report; };
    RefResult analyzeReference (const juce::File& f);
    void applyReference (const RefResult& r);
    RefResult lastRef;

    // ---- midi
    std::atomic<int> learnCh { -1 };
    void mapPreset (int base);   // 48 FL (C4), 60 estandar, 72 Ableton
    std::array<std::atomic<float>, dv::kCh> meter {}, chFlash {};
    std::atomic<float> masterMeter[2] {};

private:
    static zf::Layout layout();
    void timerCallback() override;
    void trigger (int ch, int pad, const dv::Sample* s, float vel, int note);
    void chokeGroup (int group, int exceptVoice);
    void processChannelFx (int c, float* L, float* R, int n);
    void processMaster (float* L, float* R, int n);
    double fs = 48000.0; int maxBlock = 512;
    zf::HostTime host;
    dv::Voice voices[dv::kVoices]; juce::uint32 ageCounter = 0;
    dv::ChannelFx fx[dv::kCh];
    juce::AudioBuffer<float> chBuf, padBuf;
    // vista previa
    const dv::Sample* prevS = nullptr; double prevPos = 0;
    // master
    float mEnv = 0, mTrF = 0, mTrS = 0; dv::BQ mEq[2][2]; float mLast[2] { 99, 99 }; float limG = 1; std::vector<float> limBuf[2]; int limW = 0;
    double lastBeat = -1, freeBeat = 0; bool wasPlaying = false;
    float smoothVol[dv::kCh] {}, smoothPan[dv::kCh] {};
    struct CP { std::atomic<float> *tune, *penv, *ptime, *vol, *pan, *start, *end, *atk, *dec, *sus, *rel, *rev, *loop, *choke, *vsens, *poly, *out, *solo, *mute, *gate, *note,
                *satOn, *satDrive, *satTone, *cmpOn, *cmpThr, *cmpRat, *cmpAtt, *cmpRel, *eqOn, *eqLow, *eqLM, *eqHM, *eqHigh, *filOn, *filType, *filCut, *filRes,
                *rvsOn, *rvsMix, *dlyOn, *dlyTime, *dlyFb, *dlyMix, *trnOn, *trnAtk, *trnSus, *dstOn, *dstAmt, *crsOn, *crsBits, *crsRate; } cpar[dv::kCh];
    std::atomic<float> *pMidiCh, *pPadBase, *pPatPlay, *mSat, *mCompOn, *mThr, *mRatio, *mLow, *mHigh, *mTrans, *mLimOn, *mCeil, *mOut;
};
