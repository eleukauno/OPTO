#pragma once
#include "ZFBase.h"
#include "ZFSynth.h"
#include "Modules.h"
#include "../LoudMeter/Meter.h"

// =====================================================================================
//  ZF- VOCAL ENGINE: rack modular de voz (12 ranuras), efectos de abajo, master con
//  limitador de seguridad true peak (nada clipea), calibracion de entrada y analisis.
// =====================================================================================
struct VEPresetInfo
{
    const char* genre; const char* artist; const char* character; const char* name; const char* voice; const char* desc; const char* chain;
    std::vector<std::pair<const char*, float>> values;
};

class VocalEngineProcessor : public zf::ProcessorBase, private juce::Timer
{
public:
    struct TypeRef { std::array<std::atomic<int>, ve::kSlots> t {}; };

    VocalEngineProcessor() : VocalEngineProcessor (std::make_shared<TypeRef>()) {}
    ~VocalEngineProcessor() override;

    void prepareToPlay (double fs, int block) override;
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    double getTailLengthSeconds() const override { return 6.0; }
    void setStateInformation (const void* data, int size) override;

    // ------------------------------------------------ rack (hilo de mensajes)
    struct SlotState { int type = 0; bool on = true; float mix = 100, trim = 0; float p[ve::kParams] {}; };
    std::vector<SlotState> readChain() const;              // solo las ranuras ocupadas, en orden
    void writeChain (const std::vector<SlotState>& c);     // compacta y escribe
    static SlotState defaultState (int type);
    void insertModule (int pos, int type);
    void removeModule (int pos);
    void moveModule (int from, int to);
    void duplicateModule (int pos);
    void replaceModule (int pos, int type);
    void randomizeModule (int pos);
    void resetModule (int pos);
    int  slotIndexOf (int pos) const;                       // posicion visible -> ranura real
    juce::String pid (int slot, const char* what) const { return "s" + juce::String (slot) + "_" + what; }
    void syncTypeRef();
    float moduleMeter (int pos) const;

    // ------------------------------------------------ presets / cadenas
    static const std::vector<VEPresetInfo>& presetInfo();
    int findPreset (const juce::String& name) const;
    void loadPreset (int i);
    juce::File chainDir() const;
    juce::StringArray chainNames() const;
    bool saveChain (const juce::String& name);
    bool loadChain (const juce::String& name);
    juce::String currentGenre;

    // ------------------------------------------------ medidores (UI)
    std::atomic<float> inPeak { -100 }, inRms { -100 }, outPeakL { -100 }, outPeakR { -100 }, vu { -100 }, limGr { 0 }, gmDb { 0 }, agcDb { 0 };
    std::atomic<bool> outHit { false }, inClip { false };
    std::atomic<int> latencyNow { 0 };
    lm::Loudness inMeter, outMeter;

    // ------------------------------------------------ analisis de entrada
    struct Analysis
    {
        float lufs = -100, peak = -100, low = 0, mud = 0, harsh = 0, sib = 0, air = 0, dr = 0, corr = 1;
        float bands[24] {}; bool valid = false; juce::StringArray notes; float suggestIn = 0;
        std::vector<float> stHist;
    } an;
    void analyse();                 // hilo de mensajes (lo llama el editor)
    void calibrateInput();
    double sampleRate() const { return fs; }

    juce::StringArray recent;       // presets usados hace poco (nombres)
    // copia las muestras nuevas de la entrada (mono) desde lastPos; devuelve cuantas copio
    int readAnalysis (float* dst, int maxN, int& lastPos) const
    {
        const int sz = (int) anRing.size(), w = anPos.load();
        if (lastPos < 0) { lastPos = w; return 0; }
        int n = (w - lastPos + sz) % sz; n = juce::jmin (n, maxN);
        for (int i = 0; i < n; ++i) dst[i] = anRing[(size_t) ((lastPos + i) % sz)];
        lastPos = (lastPos + n) % sz;
        return n;
    }
    void serviceModules() { timerCallback(); }   // lo mismo que hace el timer (tambien lo usa el test)
    int installedType (int slot) const { return rack[slot].curType.load(); }

private:
    explicit VocalEngineProcessor (std::shared_ptr<TypeRef> ref);
    static zf::Layout layout (std::shared_ptr<TypeRef> ref);
    std::shared_ptr<TypeRef> typeRef;

    struct Slot
    {
        std::unique_ptr<ve::Module> mod;
        std::atomic<int> curType { 0 }, curOs { 0 }, lat { 0 };
        std::atomic<bool> hasPending { false };
        ve::Module* pendMod = nullptr; int pendType = 0, pendOs = 0;
        std::atomic<ve::Module*> retired { nullptr };
        std::unique_ptr<juce::dsp::Oversampling<float>> ovs[3];
        float norm[ve::kParams] {}; bool primed = false;
        float eff = 0, mixS = 1, trimS = 1; bool swapWanted = false;
        ve::DLine dry[2];
        bool dropLatencyWhenOff = false;
        float dbuf[2][64] {};
        std::atomic<float> meterOut { 0.0f };
    };
    Slot rack[ve::kSlots], bottom[6];
    int bottomType (int i) const;

    void timerCallback() override;
    void syncModules (bool immediate);
    ve::Module* makeModule (int type, int osIdx);
    void install (Slot& s, ve::Module* m, int type, int osIdx);
    int  slotLatency (const Slot& s) const;
    void runSlot (Slot& s, float* const* ch, int nch, int n, const float* targetNorm, bool on, float mix, float trimDb);
    int  totalChainLatency() const;
    void updateHostLatency();

    double fs = 48000.0; int blockMax = 512; bool prepared = false;
    ve::Shared shared; zf::HostTime host;

    // parametros cacheados
    std::atomic<float>* pType[ve::kSlots] {}; std::atomic<float>* pOn[ve::kSlots] {}; std::atomic<float>* pMix[ve::kSlots] {}; std::atomic<float>* pTrim[ve::kSlots] {};
    std::atomic<float>* pP[ve::kSlots][ve::kParams] {};
    std::atomic<float> *pIn, *pAuto, *pOut, *pMixAll, *pPower, *pGm, *pOs, *pCeil;
    std::atomic<float> *fPon, *fPamt, *fKey, *fScale, *fForm, *fDon, *fDtime, *fDfb, *fDmix, *fRon, *fRsize, *fRmix, *fBon, *fBamt, *fWidth, *fDtype, *fRtype, *fDtone, *fRpre, *fRdamp;

    // estado del master
    std::vector<float> rawRing[2], dryRing[2]; int ringPos = 0; static constexpr int ringSize = 1 << 15;
    float inG = 1, outG = 1, mixG = 1, powerG = 1, gmG = 1, agcG = 1;
    float agcLvl = 0, momLvl = 0, preLvl = 0, postLvl = 0, gmCorr = 0;
    zf::Biquad gmHp[2]; lm::Biquad kPreA[2], kRlbA[2], kPreB[2], kRlbB[2];
    ve::LookLimiter safety; lm::TruePeak tp[2];
    float vuState = 0, pkL = 0, pkR = 0;
    std::vector<float> anRing; std::atomic<int> anPos { 0 };
    juce::AudioBuffer<float> work;
    int lastReportedLatency = -1;
    double silentSamples = 0; float idleG = 1.0f;
    float ngEnv = 0, ngG = 1, ngHold = 0; std::atomic<float>* pNg = nullptr;   // guardia de piso de ruido   // guardia de silencio: con el transporte parado la salida queda en cero
};
