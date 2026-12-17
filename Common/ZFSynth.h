#pragma once
#include "ZFBase.h"

// ============================================================
//  zerofive — ayudas compartidas: tempo del host, ruido, SVF,
//  y una base simple de sintetizador polifonico (para los instrumentos)
// ============================================================
namespace zf
{
    // tempo y posicion del host (si no hay host: 90 bpm, corriendo desde 0)
    struct HostTime
    {
        double bpm = 90.0, ppq = 0.0; bool playing = false; bool hasPpq = false;
        double freePpq = 0.0;   // reloj propio cuando el host no da posicion
        void update (juce::AudioPlayHead* ph, int n, double fs)
        {
            hasPpq = false; playing = false;
            if (ph != nullptr)
                if (auto pos = ph->getPosition())
                {
                    if (auto b = pos->getBpm()) bpm = juce::jlimit (40.0, 300.0, *b);
                    if (auto p = pos->getPpqPosition()) { ppq = *p; hasPpq = true; }
                    playing = pos->getIsPlaying();
                }
            // con el DAW parado la posicion no avanza: se sigue con un reloj propio
            // (si no, el efecto repetiria el mismo pedacito de audio y sonaria roto / saturado)
            if (! hasPpq || ! playing) { ppq = freePpq; }
            freePpq = ppq + n / fs * bpm / 60.0;
        }
        double samplesPerBeat (double fs) const { return 60.0 / bpm * fs; }
    };

    struct Noise
    {
        juce::uint32 s = 22222;
        inline float next() noexcept { s = s * 1664525u + 1013904223u; return (float) ((int) (s >> 9) - 4194304) / 4194304.0f; }
    };

    // filtro de estado variable (TPT): LP / BP / HP con resonancia estable
    struct SVF
    {
        float ic1 = 0, ic2 = 0, g = 0, k = 1, a1 = 0, a2 = 0, a3 = 0;
        void set (double fs, double f, float q)
        {
            g = (float) std::tan (juce::MathConstants<double>::pi * juce::jlimit (10.0, fs * 0.45, f) / fs);
            k = 1.0f / juce::jmax (0.3f, q);
            a1 = 1.0f / (1.0f + g * (g + k)); a2 = g * a1; a3 = g * a2;
        }
        void reset() { ic1 = ic2 = 0; }
        // devuelve lp, bp, hp
        inline void process (float x, float& lp, float& bp, float& hp) noexcept
        {
            const float v3 = x - ic2, v1 = a1 * ic1 + a2 * v3, v2 = ic2 + a2 * ic1 + a3 * v3;
            ic1 = 2 * v1 - ic1; ic2 = 2 * v2 - ic2;
            lp = v2; bp = v1; hp = x - k * v1 - v2;
        }
        inline float lp (float x) noexcept { float l, b, h; process (x, l, b, h); return l; }
        inline float hp (float x) noexcept { float l, b, h; process (x, l, b, h); return h; }
        inline float bp (float x) noexcept { float l, b, h; process (x, l, b, h); return b; }
    };

    inline float midiHz (float note) { return 440.0f * std::pow (2.0f, (note - 69.0f) / 12.0f); }

    // Saw con poco aliasing (PolyBLEP)
    inline float polyBlep (float t, float dt)
    {
        if (t < dt) { t /= dt; return t + t - t * t - 1.0f; }
        if (t > 1.0f - dt) { t = (t - 1.0f) / dt; return t * t + t + t + 1.0f; }
        return 0.0f;
    }
    inline float sawBlep (float& ph, float dt)
    {
        float y = 2.0f * ph - 1.0f - polyBlep (ph, dt);
        ph += dt; if (ph >= 1.0f) ph -= 1.0f;
        return y;
    }

    // Base de instrumento: maneja notas MIDI, robo de voces y el bucle de render por muestra.
    // El instrumento define struct V (con note, vel, on, age y adsr) y renderVoice().
    class SynthBase : public ProcessorBase
    {
    public:
        using ProcessorBase::ProcessorBase;
        bool acceptsMidi() const override { return true; }
        double getTailLengthSeconds() const override { return 2.0; }
    };
}
