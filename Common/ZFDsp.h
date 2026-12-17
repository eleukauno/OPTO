#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include <cmath>
#include <vector>

// ============================================================
//  zerofive — utilidades DSP compartidas
// ============================================================
namespace zf
{
    constexpr double kPi = juce::MathConstants<double>::pi;

    inline float dbToGain (float db) noexcept { return std::pow (10.0f, db * 0.05f); }
    inline float gainToDb (float g, float floorDb = -120.0f) noexcept
    {
        return g > 1.0e-6f ? 20.0f * std::log10 (g) : floorDb;
    }

    inline float coefMs (double ms, double fs) noexcept
    {
        return (float) std::exp (-1.0 / (juce::jmax (0.001, ms) * 0.001 * fs));
    }

    // Biquad (formulas RBJ). Sin alocar memoria, apto para el hilo de audio.
    struct Biquad
    {
        double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
        double z1 = 0, z2 = 0;

        void reset() noexcept { z1 = z2 = 0; }
        void setPassthrough() noexcept { b0 = 1; b1 = b2 = a1 = a2 = 0; }

        inline float process (float x) noexcept
        {
            const double y = b0 * x + z1;
            z1 = b1 * x - a1 * y + z2;
            z2 = b2 * x - a2 * y;
            return (float) y;
        }

        // Respuesta en magnitud (para dibujar curvas de EQ)
        double magnitude (double f, double fs) const noexcept
        {
            const double w = 2 * kPi * f / fs;
            const std::complex<double> z1c = std::polar (1.0, -w), z2c = z1c * z1c;
            const auto num = b0 + b1 * z1c + b2 * z2c;
            const auto den = 1.0 + a1 * z1c + a2 * z2c;
            return std::abs (num / den);
        }

        void copyCoefs (const Biquad& o) noexcept { b0 = o.b0; b1 = o.b1; b2 = o.b2; a1 = o.a1; a2 = o.a2; }

        static double clampF (double f, double fs) { return juce::jlimit (5.0, fs * 0.49, f); }

        void setNotch (double fs, double f, double q)
        {
            f = clampF (f, fs);
            const double w = 2 * kPi * f / fs, c = std::cos (w), s = std::sin (w), al = s / (2 * q), a0 = 1 + al;
            b0 = 1 / a0; b1 = -2 * c / a0; b2 = b0; a1 = -2 * c / a0; a2 = (1 - al) / a0;
        }
        void setBandPass (double fs, double f, double q)   // ganancia 0 dB en el centro
        {
            f = clampF (f, fs);
            const double w = 2 * kPi * f / fs, c = std::cos (w), s = std::sin (w), al = s / (2 * q), a0 = 1 + al;
            b0 = al / a0; b1 = 0; b2 = -al / a0; a1 = -2 * c / a0; a2 = (1 - al) / a0;
        }

        void setHighPass (double fs, double f, double q = 0.7071)
        {
            f = clampF (f, fs);
            const double w = 2 * kPi * f / fs, c = std::cos (w), s = std::sin (w), al = s / (2 * q), a0 = 1 + al;
            b0 = (1 + c) / 2 / a0; b1 = -(1 + c) / a0; b2 = b0; a1 = -2 * c / a0; a2 = (1 - al) / a0;
        }

        void setLowPass (double fs, double f, double q = 0.7071)
        {
            f = clampF (f, fs);
            const double w = 2 * kPi * f / fs, c = std::cos (w), s = std::sin (w), al = s / (2 * q), a0 = 1 + al;
            b0 = (1 - c) / 2 / a0; b1 = (1 - c) / a0; b2 = b0; a1 = -2 * c / a0; a2 = (1 - al) / a0;
        }

        void setPeak (double fs, double f, double gainDb, double q)
        {
            f = clampF (f, fs);
            const double A = std::pow (10.0, gainDb / 40.0);
            const double w = 2 * kPi * f / fs, c = std::cos (w), s = std::sin (w), al = s / (2 * q);
            const double a0 = 1 + al / A;
            b0 = (1 + al * A) / a0; b1 = -2 * c / a0; b2 = (1 - al * A) / a0; a1 = -2 * c / a0; a2 = (1 - al / A) / a0;
        }

        void setLowShelf (double fs, double f, double gainDb, double q = 0.7071)
        {
            f = clampF (f, fs);
            const double A = std::pow (10.0, gainDb / 40.0);
            const double w = 2 * kPi * f / fs, c = std::cos (w), s = std::sin (w), al = s / (2 * q);
            const double sq = 2 * std::sqrt (A) * al;
            const double a0 = (A + 1) + (A - 1) * c + sq;
            b0 = A * ((A + 1) - (A - 1) * c + sq) / a0;
            b1 = 2 * A * ((A - 1) - (A + 1) * c) / a0;
            b2 = A * ((A + 1) - (A - 1) * c - sq) / a0;
            a1 = -2 * ((A - 1) + (A + 1) * c) / a0;
            a2 = ((A + 1) + (A - 1) * c - sq) / a0;
        }

        void setHighShelf (double fs, double f, double gainDb, double q = 0.7071)
        {
            f = clampF (f, fs);
            const double A = std::pow (10.0, gainDb / 40.0);
            const double w = 2 * kPi * f / fs, c = std::cos (w), s = std::sin (w), al = s / (2 * q);
            const double sq = 2 * std::sqrt (A) * al;
            const double a0 = (A + 1) - (A - 1) * c + sq;
            b0 = A * ((A + 1) + (A - 1) * c + sq) / a0;
            b1 = -2 * A * ((A - 1) + (A + 1) * c) / a0;
            b2 = A * ((A + 1) + (A - 1) * c - sq) / a0;
            a1 = 2 * ((A - 1) - (A + 1) * c) / a0;
            a2 = ((A + 1) - (A - 1) * c - sq) / a0;
        }
    };

    // Bloqueador de continua
    struct DCBlock
    {
        float x1 = 0, y1 = 0, r = 0.9995f;
        void prepare (double fs) { r = (float) std::exp (-2 * kPi * 8.0 / fs); x1 = y1 = 0; }
        inline float process (float x) noexcept { const float y = x - x1 + r * y1; x1 = x; y1 = y; return y; }
    };

    // Linea de retardo para lookahead (tamano fijo reservado en prepare)
    struct Delay
    {
        std::vector<float> buf;
        int w = 0, d = 0;
        void prepare (int maxSamples) { buf.assign ((size_t) juce::jmax (1, maxSamples + 1), 0.0f); w = 0; }
        void setDelay (int samples) { d = juce::jlimit (0, (int) buf.size() - 1, samples); }
        void reset() { std::fill (buf.begin(), buf.end(), 0.0f); }
        inline float process (float x) noexcept
        {
            const int n = (int) buf.size();
            buf[(size_t) w] = x;
            int r = w - d; if (r < 0) r += n;
            const float y = buf[(size_t) r];
            if (++w >= n) w = 0;
            return y;
        }
    };

    // Suavizado de un polo para parametros de ganancia
    struct Smooth
    {
        float v = 0, c = 0.999f;
        void prepare (double fs, double ms, float start) { c = coefMs (ms, fs); v = start; }
        inline float next (float target) noexcept { v = target + c * (v - target); return v; }
    };

    // Curva de compresion con rodilla suave (todo en dB). Devuelve reduccion (<= 0)
    inline float gainComputer (float inDb, float thr, float ratio, float knee) noexcept
    {
        const float slope = 1.0f / juce::jmax (1.0f, ratio) - 1.0f; // negativo
        const float over = inDb - thr;
        if (knee > 0.01f)
        {
            if (2.0f * over < -knee) return 0.0f;
            if (2.0f * std::abs (over) <= knee)
            {
                const float t = over + knee * 0.5f;
                return slope * t * t / (2.0f * knee);
            }
            return slope * over;
        }
        return over > 0 ? slope * over : 0.0f;
    }

    // Oversampling seleccionable (OFF / 2X / 4X / 8X). Todo el proceso corre a la frecuencia alta.
    struct OS
    {
        std::unique_ptr<juce::dsp::Oversampling<float>> os[4];
        int current = -1, maxBlock = 0;

        void prepare (int block, int maxIndex = 3)
        {
            maxBlock = juce::jmax (16, block);
            for (int i = 1; i <= maxIndex; ++i)
            {
                os[i] = std::make_unique<juce::dsp::Oversampling<float>> (2, (size_t) i,
                            juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, true);
                os[i]->initProcessing ((size_t) maxBlock);
            }
            current = -1;
        }

        static int factor (int index) { return 1 << juce::jlimit (0, 3, index); }

        // devuelve true si cambio el indice (hay que recalcular filtros y latencia)
        bool select (int index)
        {
            if (index == current) return false;
            current = index;
            if (index > 0 && os[index] != nullptr) os[index]->reset();
            return true;
        }

        int latency() const { return current > 0 && os[current] != nullptr ? juce::roundToInt (os[current]->getLatencyInSamples()) : 0; }

        // fn (float** canales, int numCanales, int numMuestras)
        template <typename Fn>
        void process (juce::AudioBuffer<float>& buf, int nch, int n, Fn&& fn)
        {
            juce::dsp::AudioBlock<float> block (buf.getArrayOfWritePointers(), (size_t) nch, (size_t) n);
            if (current > 0 && os[current] != nullptr)
            {
                auto up = os[current]->processSamplesUp (block);
                float* ch[2] = { up.getChannelPointer (0), up.getChannelPointer ((size_t) juce::jmin (1, nch - 1)) };
                fn (ch, nch, (int) up.getNumSamples());
                os[current]->processSamplesDown (block);
            }
            else
            {
                float* ch[2] = { buf.getWritePointer (0), buf.getWritePointer (juce::jmin (1, nch - 1)) };
                fn (ch, nch, n);
            }
        }
    };

    // Medidor atomico de nivel para la UI
    struct MeterValue
    {
        std::atomic<float> v { -100.0f };
        void pushMax (float db) { if (db > v.load()) v.store (db); }
        float take() { return v.exchange (-100.0f); }
    };
}
