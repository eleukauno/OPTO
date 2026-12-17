#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>

// ============================================================
//  zerofive — analizador de espectro compartido
//  El audio escribe en un anillo (sin bloqueos); la interfaz lee
//  las ultimas 4096 muestras, hace la FFT y suaviza.
// ============================================================
namespace zf
{
    struct SpectrumTap
    {
        static constexpr int size = 4096;
        float ring[size] {};
        std::atomic<int> w { 0 };
        inline void push (float x) noexcept
        {
            int i = w.load (std::memory_order_relaxed);
            ring[i] = x;
            w.store ((i + 1) & (size - 1), std::memory_order_release);
        }
        void pushBlock (const juce::AudioBuffer<float>& b, int nch, int n)
        {
            for (int s = 0; s < n; ++s)
            {
                float m = 0; for (int c = 0; c < nch; ++c) m += b.getSample (c, s);
                push (m / (float) juce::jmax (1, nch));
            }
        }
    };

    // Lo usa la interfaz: calcula y suaviza el espectro en dB, y lo dibuja
    class SpectrumView
    {
    public:
        static constexpr int order = 12, size = 1 << order, bins = 160;
        float db[bins];
        SpectrumView() { for (auto& d : db) d = -100.0f; win.resize (size); for (int i = 0; i < size; ++i) win[(size_t) i] = 0.5f - 0.5f * std::cos (juce::MathConstants<float>::twoPi * i / (size - 1)); }

        void update (const SpectrumTap& t, double fs, float fall = 0.82f)
        {
            const int w = t.w.load (std::memory_order_acquire);
            for (int i = 0; i < size; ++i) data[(size_t) i] = t.ring[(w + i) & (SpectrumTap::size - 1)] * win[(size_t) i];
            std::fill (data.begin() + size, data.end(), 0.0f);
            fft.performFrequencyOnlyForwardTransform (data.data());
            for (int b = 0; b < bins; ++b)
            {
                const double f0 = 20.0 * std::pow (1000.0, (double) b / bins), f1 = 20.0 * std::pow (1000.0, (double) (b + 1) / bins);
                const int i0 = juce::jlimit (1, size / 2 - 1, (int) (f0 * size / fs)), i1 = juce::jlimit (i0, size / 2 - 1, (int) (f1 * size / fs));
                float m = 0; for (int i = i0; i <= i1; ++i) m = juce::jmax (m, data[(size_t) i]);
                const float v = juce::Decibels::gainToDecibels (m / (size * 0.25f), -100.0f) + 4.5f * (float) std::log2 (juce::jmax (1.0, f0 / 1000.0) ) * 0.0f;
                // pendiente de +3 dB/oct para que se vea como un analizador de mezcla
                const float tilt = 3.0f * (float) std::log2 (f0 / 1000.0);
                const float target = v + tilt;
                db[b] = target > db[b] ? target : db[b] * fall + target * (1.0f - fall);
            }
        }

        // dibuja el espectro relleno dentro de r; minDb..maxDb verticales
        void draw (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour fillTop, juce::Colour line, float minDb = -90.0f, float maxDb = 0.0f) const
        {
            juce::Path p;
            p.startNewSubPath (r.getX(), r.getBottom());
            for (int b = 0; b < bins; ++b)
            {
                const float x = r.getX() + r.getWidth() * (b + 0.5f) / bins;
                const float y = juce::jmap (juce::jlimit (minDb, maxDb, db[b]), minDb, maxDb, r.getBottom(), r.getY());
                p.lineTo (x, y);
            }
            p.lineTo (r.getRight(), r.getBottom());
            p.closeSubPath();
            g.setGradientFill (juce::ColourGradient (fillTop, r.getX(), r.getY(), fillTop.withAlpha (0.0f), r.getX(), r.getBottom(), false));
            g.fillPath (p);
            g.setColour (line);
            g.strokePath (p, juce::PathStrokeType (1.0f));
        }

    private:
        juce::dsp::FFT fft { order };
        std::vector<float> data = std::vector<float> (size * 2, 0.0f), win;
    };

    // posicion x de una frecuencia en escala logaritmica 20 Hz - 20 kHz
    inline float freqToX (double f, juce::Rectangle<float> r) { return r.getX() + r.getWidth() * (float) (std::log (juce::jlimit (20.0, 20000.0, f) / 20.0) / std::log (1000.0)); }
    inline double xToFreq (float x, juce::Rectangle<float> r) { return 20.0 * std::pow (1000.0, juce::jlimit (0.0, 1.0, (double) ((x - r.getX()) / r.getWidth()))); }
}
