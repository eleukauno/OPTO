#pragma once
#include "ZFBase.h"

// ZF - JADECHOIR: multi-efecto para coros.
// Genera voces (dobles desafinados + dos armonias), las pasa por chorus, filtro,
// delay y reverb, y las mezcla con la voz seca. El DUCK baja los efectos mientras canta.
class JadeChoirProcessor : public zf::ProcessorBase
{
public:
    JadeChoirProcessor();
    void prepareToPlay (double fs, int block) override;
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    double getTailLengthSeconds() const override { return 8.0; }

    zf::MeterValue mIn, mOut, mWet;
    std::atomic<float> duckNow { 0 }, voiceLvl { 0 };

    // Pitch shifter de linea de retardo con dos cabezales que se cruzan (sin latencia)
    struct Shifter
    {
        std::vector<float> buf;
        int w = 0, size = 0;
        float phase = 0, ratio = 1, win = 1;
        void prepare (double fs, double windowMs = 45.0)
        {
            size = (int) (fs * 0.2);
            buf.assign ((size_t) size, 0.0f);
            win = (float) (fs * windowMs * 0.001);
            w = 0; phase = 0;
        }
        void setRatio (float r) { ratio = r; }
        inline float read (float d) const noexcept
        {
            float pos = (float) w - d;
            while (pos < 0) pos += (float) size;
            while (pos >= (float) size) pos -= (float) size;          // redondeo: nunca leer fuera
            const int i0 = juce::jlimit (0, size - 1, (int) pos); const int i1 = (i0 + 1) % size;
            const float f = pos - (float) i0;
            return buf[(size_t) i0] + (buf[(size_t) i1] - buf[(size_t) i0]) * f;
        }
        inline float process (float x, float baseDelay) noexcept
        {
            buf[(size_t) w] = x;
            // el cabezal avanza a "ratio" mientras la escritura avanza a 1
            phase += 1.0f - ratio;
            while (phase >= win) phase -= win;
            while (phase < 0) phase += win;
            const float p2 = std::fmod (phase + win * 0.5f, win);
            const float g1 = std::sin (juce::MathConstants<float>::pi * phase / win);
            const float g2 = std::sin (juce::MathConstants<float>::pi * p2 / win);
            const float y = read (baseDelay + phase) * g1 * g1 + read (baseDelay + p2) * g2 * g2;
            if (++w >= size) w = 0;
            return y;
        }
    };

private:
    static zf::Layout layout();
    double fs = 48000.0;
    static constexpr int maxDoubles = 6;
    Shifter dbl[maxDoubles], harm[2];
    float dblPan[maxDoubles] {}, dblCents[maxDoubles] {}, dblDelay[maxDoubles] {};
    float driftPh[maxDoubles] {};
    std::vector<float> chBuf[2]; int chW = 0; float chPh = 0;
    std::vector<float> dlBuf[2]; int dlW = 0;
    zf::Biquad hp[2], lp[2], dlTone[2];
    zf::Delay pre[2];
    juce::Reverb reverb;
    juce::AudioBuffer<float> wet;
    float duckEnv = 0, limEnv = 0, limRel = 0.999f;
    zf::DCBlock dc[2];
};
