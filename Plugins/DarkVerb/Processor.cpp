#include "Processor.h"
#include "Editor.h"

using namespace zf;

Layout DarkVerbProcessor::layout()
{
    Layout l;
    l.add (pFloat ("predelay","Pre-Delay", { 0.0f, 250.0f, 0.1f }, 20.0f, "ms"));
    l.add (pFloat ("size",    "Size",      { 0.0f, 100.0f, 1.0f }, 70.0f, "%", 0));
    l.add (pFloat ("decay",   "Decay",     rangeSkew (0.3f, 30.0f, 4.0f), 5.0f, "s", 1));
    l.add (pFloat ("dark",    "Darkness",  { 0.0f, 100.0f, 1.0f }, 65.0f, "%", 0));
    l.add (pFloat ("lowcut",  "Low Cut",   rangeSkew (20.0f, 800.0f, 150.0f), 120.0f, "Hz", 0));
    l.add (pFloat ("mod",     "Modulation",{ 0.0f, 100.0f, 1.0f }, 35.0f, "%", 0));
    l.add (pFloat ("drive",   "Drive",     { 0.0f, 24.0f, 0.1f }, 0.0f, "dB"));
    l.add (pFloat ("duck",    "Ducking",   { 0.0f, 100.0f, 1.0f }, 0.0f, "%", 0));
    l.add (pFloat ("width",   "Width",     { 0.0f, 150.0f, 1.0f }, 100.0f, "%", 0));
    l.add (pBool  ("freeze",  "Freeze",    false));
    l.add (pFloat ("mix",     "Mix",       { 0.0f, 100.0f, 1.0f }, 30.0f, "%", 0));
    l.add (pFloat ("output",  "Output",    { -24.0f, 12.0f, 0.1f }, 0.0f, "dB"));
    return l;
}

DarkVerbProcessor::DarkVerbProcessor()
    : ProcessorBase (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                      .withOutput ("Output", juce::AudioChannelSet::stereo(), true), layout(), "DarkVerb")
{
    factory = {
        { "Voces", "Voz En Una Cueva",       { { "size", 85 }, { "decay", 6 }, { "dark", 70 }, { "mix", 25 }, { "duck", 40 } } },
        { "Voces", "Sala Oscura Corta",      { { "size", 40 }, { "decay", 1.4f }, { "dark", 60 }, { "mix", 20 } } },
        { "Voces", "Voz Fantasma",           { { "predelay", 80 }, { "size", 95 }, { "decay", 10 }, { "dark", 80 }, { "mix", 35 }, { "duck", 60 } } },
        { "Voces", "Rap Con Sombra",         { { "predelay", 40 }, { "size", 60 }, { "decay", 2.5f }, { "dark", 70 }, { "lowcut", 250 }, { "mix", 18 }, { "duck", 70 } } },
        { "Voces", "Adlibs Al Fondo",        { { "size", 90 }, { "decay", 7 }, { "dark", 75 }, { "lowcut", 300 }, { "mix", 50 } } },
        { "Instrumentos", "Piano Nocturno",  { { "size", 80 }, { "decay", 5 }, { "dark", 55 }, { "mix", 35 } } },
        { "Instrumentos", "Guitarra Sombria",{ { "size", 70 }, { "decay", 4 }, { "dark", 65 }, { "mod", 60 }, { "mix", 30 } } },
        { "Instrumentos", "Sample Hundido",  { { "size", 100 }, { "decay", 12 }, { "dark", 85 }, { "mix", 45 } } },
        { "Instrumentos", "Pad Infinito",    { { "size", 100 }, { "decay", 25 }, { "dark", 60 }, { "mod", 70 }, { "mix", 55 } } },
        { "Bateria", "Snare Oscuro",         { { "size", 55 }, { "decay", 1.8f }, { "dark", 70 }, { "lowcut", 200 }, { "mix", 22 } } },
        { "Bateria", "Drums En Sotano",      { { "size", 35 }, { "decay", 0.9f }, { "dark", 75 }, { "drive", 6 }, { "mix", 25 } } },
        { "Bateria", "Room Destruido",       { { "size", 45 }, { "decay", 1.2f }, { "dark", 50 }, { "drive", 18 }, { "mix", 30 } } },
        { "Texturas", "Cola Saturada",       { { "size", 85 }, { "decay", 8 }, { "dark", 70 }, { "drive", 14 }, { "mix", 40 } } },
        { "Texturas", "Freeze Drone",        { { "size", 100 }, { "decay", 30 }, { "dark", 70 }, { "freeze", 1 }, { "mix", 60 } } },
        { "Texturas", "Abismo",              { { "predelay", 150 }, { "size", 100 }, { "decay", 20 }, { "dark", 95 }, { "mix", 60 } } },
        { "Texturas", "Solo Cola (100%)",    { { "size", 90 }, { "decay", 9 }, { "dark", 70 }, { "mix", 100 } } },
        { "Texturas", "Mono Oscuro",         { { "size", 70 }, { "decay", 4 }, { "dark", 75 }, { "width", 0 }, { "mix", 35 } } },
        { "Texturas", "Ancho Oscuro",        { { "size", 80 }, { "decay", 5 }, { "dark", 60 }, { "width", 150 }, { "mix", 35 } } },
        { "Mezcla", "Bus Oscuro Sutil",      { { "size", 50 }, { "decay", 1.6f }, { "dark", 55 }, { "mix", 12 } } },
        { "Mezcla", "Lofi Hall",             { { "size", 75 }, { "decay", 3.5f }, { "dark", 85 }, { "lowcut", 300 }, { "drive", 8 }, { "mix", 30 } } },
    };
}

void DarkVerbProcessor::prepareToPlay (double sampleRate, int)
{
    fs = sampleRate;
    const float base[N] = { 1031, 1327, 1523, 1789, 1951, 2251, 2477, 2803 };   // primos aprox., en muestras a 48 kHz
    for (int i = 0; i < N; ++i)
    {
        line[i].assign ((size_t) (base[i] * 2.4f * fs / 48000.0f + 64), 0.0f);
        w[i] = 0; lpState[i] = hpState[i] = 0; modPh[i] = i * 0.13f;
    }
    for (int c = 0; c < 2; ++c) { pre[c].assign ((size_t) (fs * 0.26), 0.0f); outLp[c].reset(); inHp[c].reset(); }
    preW = 0; duckEnv = 0;
}

void DarkVerbProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals nd;
    const int nch = juce::jmin (2, buffer.getNumChannels()), n = buffer.getNumSamples();
    if (n == 0 || nch == 0) return;
    const float base[N] = { 1031, 1327, 1523, 1789, 1951, 2251, 2477, 2803 };
    const float size = 0.35f + val ("size") * 0.01f * 2.0f;
    for (int i = 0; i < N; ++i) len[i] = juce::jmin ((float) line[i].size() - 40.0f, base[i] * size * (float) fs / 48000.0f);
    const bool freeze = on ("freeze");
    const float decay = val ("decay");
    float g[N];
    for (int i = 0; i < N; ++i) g[i] = freeze ? 1.0f : std::pow (10.0f, -3.0f * len[i] / ((float) fs * decay));
    const float dark = val ("dark") * 0.01f;
    const float lpCoef = std::exp (-juce::MathConstants<float>::twoPi * (12000.0f * std::pow (0.06f, dark)) / (float) fs);
    const float hpCoef = std::exp (-juce::MathConstants<float>::twoPi * val ("lowcut") / (float) fs);
    const float modAmt = val ("mod") * 0.01f * 12.0f * (float) fs / 48000.0f;
    const float drive = dbToGain (val ("drive"));
    const float duck = val ("duck") * 0.01f, width = val ("width") * 0.01f;
    const float mix = val ("mix") * 0.01f, outG = dbToGain (val ("output"));
    const int preS = juce::jlimit (0, (int) pre[0].size() - 2, (int) (val ("predelay") * 0.001f * fs));
    for (int c = 0; c < 2; ++c) { outLp[c].set (fs, 14000.0 * std::pow (0.12, dark), 0.6f); inHp[c].set (fs, val ("lowcut"), 0.7f); }
    const float duckAtk = coefMs (10.0, fs), duckRel = coefMs (250.0, fs);
    const int pl = (int) pre[0].size();

    float pin = 0;
    for (int c = 0; c < nch; ++c) pin = juce::jmax (pin, buffer.getMagnitude (c, 0, n));
    mIn.pushMax (gainToDb (pin));

    for (int s = 0; s < n; ++s)
    {
        const float xl = buffer.getSample (0, s), xr = buffer.getSample (juce::jmin (1, nch - 1), s);
        const float lvl = juce::jmax (std::abs (xl), std::abs (xr));
        duckEnv = lvl > duckEnv ? lvl + duckAtk * (duckEnv - lvl) : lvl + duckRel * (duckEnv - lvl);
        // entrada al tanque: pre-delay, corte de graves, drive
        pre[0][(size_t) preW] = xl; pre[1][(size_t) preW] = xr;
        int rp = preW - preS; if (rp < 0) rp += pl;
        float il = inHp[0].hp (pre[0][(size_t) rp]), ir = inHp[1].hp (pre[1][(size_t) rp]);
        if (drive > 1.01f) { il = std::tanh (il * drive) / std::sqrt (drive); ir = std::tanh (ir * drive) / std::sqrt (drive); }
        if (freeze) { il = ir = 0; }
        preW = (preW + 1) % pl;
        // leer las 8 lineas (con modulacion lenta)
        float o[N];
        for (int i = 0; i < N; ++i)
        {
            modPh[i] += (0.07f + 0.031f * i) / (float) fs; if (modPh[i] >= 1.0f) modPh[i] -= 1.0f;
            const float d = len[i] + std::sin (modPh[i] * juce::MathConstants<float>::twoPi) * modAmt;
            const int L = (int) line[i].size();
            float r = (float) w[i] - d; while (r < 0) r += (float) L; if (r >= (float) L) r -= (float) L;
            const int i0 = (int) r; const float fr = r - (float) i0;
            o[i] = line[i][(size_t) i0] * (1 - fr) + line[i][(size_t) ((i0 + 1) % L)] * fr;
        }
        // matriz de Householder
        float sum = 0; for (int i = 0; i < N; ++i) sum += o[i];
        sum *= 2.0f / N;
        for (int i = 0; i < N; ++i)
        {
            float v = (o[i] - sum) * g[i];
            if (! freeze)
            {
                lpState[i] = v + lpCoef * (lpState[i] - v);   // amortiguamiento (oscuridad)
                v = lpState[i];
                hpState[i] = v + hpCoef * (hpState[i] - v);
                v -= hpState[i] * 0.5f;
            }
            v += (i & 1 ? ir : il) * 0.35f;
            line[i][(size_t) w[i]] = v;
            w[i] = (w[i] + 1) % (int) line[i].size();
        }
        float wl = (o[0] - o[2] + o[4] - o[6]) * 0.5f, wr = (o[1] - o[3] + o[5] - o[7]) * 0.5f;
        const float mid = (wl + wr) * 0.5f, side = (wl - wr) * 0.5f * width;
        wl = outLp[0].lp (mid + side); wr = outLp[1].lp (mid - side);
        const float dg = 1.0f - duck * juce::jlimit (0.0f, 0.9f, duckEnv * 4.0f);
        if (nch > 1)
        {
            buffer.setSample (0, s, (xl * (1 - mix) + wl * mix * dg * 1.3f) * outG);
            buffer.setSample (1, s, (xr * (1 - mix) + wr * mix * dg * 1.3f) * outG);
        }
        else buffer.setSample (0, s, (xl * (1 - mix) + (wl + wr) * 0.5f * mix * dg * 1.3f) * outG);
    }
    duckNow.store (duck * juce::jlimit (0.0f, 0.9f, duckEnv * 4.0f));
    float pout = 0;
    for (int c = 0; c < nch; ++c) pout = juce::jmax (pout, buffer.getMagnitude (c, 0, n));
    mOut.pushMax (gainToDb (pout));
}

juce::AudioProcessorEditor* DarkVerbProcessor::createEditor()
{
    zfc::setTheme (zfc::steelTheme);
    zfc::grime = true;
    return new DarkVerbEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new DarkVerbProcessor(); }
