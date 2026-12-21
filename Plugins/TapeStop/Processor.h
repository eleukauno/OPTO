#pragma once
#include "ZFBase.h"
#include "ZFDsp.h"
#include "ZFSynth.h"
#include <array>
#include <atomic>

// =====================================================================================
//  ZF TAPE STOP: slow down, reverse, pitch ramp y stop con cinta real (buffer + cabezal
//  de lectura de velocidad variable). Disparo por boton, automatizacion o nota MIDI.
// =====================================================================================
namespace ts
{
    enum Mode { kSlow = 0, kReverse, kPitch, kStop };
    enum Curve { cSmooth = 0, cLinear, cExpo, cS, cMech, cCustom };
    inline float shapeCurve (int c, float t)
    {
        t = juce::jlimit (0.0f, 1.0f, t);
        switch (c)
        {
            case cLinear: return t;
            case cExpo:   return (1.0f - std::exp (-4.5f * t)) / (1.0f - std::exp (-4.5f));
            case cS:      return t * t * t * (t * (t * 6.0f - 15.0f) + 10.0f);
            case cMech:   return t * t * (1.6f - 0.6f * t);
            default:      return 0.5f - 0.5f * std::cos (juce::MathConstants<float>::pi * t);
        }
    }
    inline double syncBeats (int i) { static const double b[7] = { 0.25, 0.5, 1, 2, 4, 8, 16 }; return b[juce::jlimit (0, 6, i)]; }
    struct Pt { float x, y; };

    // pitch shifter de dos cabezales con ventanas cruzadas (para pitch ramp digital y modo sin LINK)
    struct Shifter
    {
        std::vector<float> buf; int w = 0, size = 0; float phase = 0, win = 1000;
        void prepare (double fs) { size = (int) (fs * 0.12) + 8; buf.assign ((size_t) size, 0.0f); w = 0; phase = 0; win = (float) (fs * 0.03); }
        void clear() { std::fill (buf.begin(), buf.end(), 0.0f); phase = 0; }
        inline float read (float d) const noexcept
        {
            float pos = (float) w - d; while (pos < 0) pos += (float) size; while (pos >= (float) size) pos -= (float) size;
            const int i0 = juce::jlimit (0, size - 1, (int) pos), i1 = (i0 + 1) % size; const float f = pos - (float) i0;
            return buf[(size_t) i0] + (buf[(size_t) i1] - buf[(size_t) i0]) * f;
        }
        inline float process (float x, float ratio) noexcept
        {
            buf[(size_t) w] = x;
            phase += 1.0f - ratio; while (phase >= win) phase -= win; while (phase < 0) phase += win;
            const float p2 = std::fmod (phase + win * 0.5f, win);
            const float g1 = std::sin (juce::MathConstants<float>::pi * phase / win), g2 = std::sin (juce::MathConstants<float>::pi * p2 / win);
            const float y = read (2.0f + phase) * g1 * g1 + read (2.0f + p2) * g2 * g2;
            if (++w >= size) w = 0;
            return y;
        }
    };
}

class TapeStopProcessor : public zf::ProcessorBase
{
public:
    TapeStopProcessor();
    void prepareToPlay (double fs, int block) override;
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool acceptsMidi() const override { return true; }
    double getTailLengthSeconds() const override { return 0.0; }
    void setStateInformation (const void* data, int size) override;

    // curva personalizada (hilo de mensajes)
    std::vector<ts::Pt> points;
    void setPoints (const std::vector<ts::Pt>& p);
    void loadTsPreset (int i);
    void pointsFromState();
    void rebuildTable();
    float curveAt (float t) const;     // progreso 0..1 segun la curva elegida (para la UI)

    // disparo desde la UI
    std::atomic<bool> uiTrigger { false }, uiRelease { false };
    // estado para la UI
    std::atomic<float> rateNow { 1.0f }, progress { 0.0f }, valueNow { 1.0f };
    std::atomic<int> stage { 0 };      // 0 en vivo, 1 rampa, 2 sostenido, 3 volviendo
    std::atomic<bool> active { false };
    static constexpr int ovSize = 2048;
    std::array<std::atomic<float>, ovSize> overview {}; std::atomic<int> ovPos { 0 };
    // render del ultimo efecto
    juce::AudioBuffer<float> render; std::atomic<int> renderLen { 0 }; std::atomic<bool> renderReady { false };
    juce::File writeRender();
    double sampleRate() const { return fs; }

private:
    static zf::Layout layout();
    void startEffect();
    void beginRelease();
    float evalTable (float t) const noexcept;
    double fs = 48000.0;
    zf::HostTime host;
    std::vector<float> ring[2]; int wpos = 0, ringSize = 1;
    double rpos = 0; int state = 0; double t = 0, tStep = 0, holdLeft = 0, relT = 0;
    float xf = 0, startRate = 1, curRate = 1, relStartRate = 1, curSemis = 0;
    float lp1[2] {}, lp2[2] {}, outG = 1, mixG = 1, inG = 1;
    bool engagedPrev = false, midiDown = false, uiHeld = false;
    ts::Shifter shifter[2];
    std::array<float, 513> table[2]; std::atomic<int> tableIdx { 0 };
    float ovAcc = 0; int ovCnt = 0;
    int renderPos = 0; bool recording = false;
    std::atomic<float> *pMode, *pEngage, *pOneshot, *pHold, *pSpeed, *pPitch, *pStartSpd, *pStartPitch, *pRamp, *pRampSync, *pSync, *pLink, *pCurve, *pDir, *pPitchMode, *pRelease, *pMix, *pOut, *pIn, *pMidi;
};
