#include "Processor.h"
#include "Editor.h"

using namespace zf;

const char* DustKeysProcessor::noteNames[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
const char* DustKeysProcessor::chordNames[8] = { "", "m", "7", "m7", "maj7", "dim", "sus4", "5" };

Layout DustKeysProcessor::layout()
{
    Layout l;
    l.add (pChoice ("range", "Range", { "BASS", "FULL", "MIDS/HIGHS" }, 1));
    l.add (pFloat ("react",  "Reaction", { 0.0f, 100.0f, 1.0f }, 50.0f, "%", 0));
    l.add (pFloat ("memory", "Key Memory", { 0.0f, 100.0f, 1.0f }, 70.0f, "%", 0));
    l.add (pFloat ("gateDb", "Silence Gate", { -80.0f, -20.0f, 0.1f }, -55.0f, "dB"));
    return l;
}

DustKeysProcessor::DustKeysProcessor()
    : ProcessorBase (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                      .withOutput ("Output", juce::AudioChannelSet::stereo(), true), layout(), "DustKeys")
{
    for (auto& c : chroma) c.store (0);
    for (auto& c : keyChroma) c.store (0);
    factory = {
        { "Deteccion", "Sample Completo",        { } },
        { "Deteccion", "Solo Bajo (Raiz)",        { { "range", 0 } } },
        { "Deteccion", "Melodia / Voz",          { { "range", 2 }, { "react", 70 } } },
        { "Deteccion", "Rapida (Acordes Cambian)", { { "react", 85 }, { "memory", 50 } } },
        { "Deteccion", "Lenta Y Estable",        { { "react", 20 }, { "memory", 90 } } },
        { "Deteccion", "Sample Sucio / Ruidoso", { { "gateDb", -40 }, { "react", 40 } } },
    };
}

void DustKeysProcessor::prepareToPlay (double sampleRate, int)
{
    fs = sampleRate;
    ring.assign (size, 0.0f); work.assign (size * 2, 0.0f); window.resize (size);
    for (int i = 0; i < size; ++i) window[(size_t) i] = 0.5f - 0.5f * std::cos (juce::MathConstants<float>::twoPi * i / (size - 1));
    ringW = 0; hop = 0;
    for (auto& v : smooth) v = 0;
    for (auto& v : longTerm) v = 0;
}

void DustKeysProcessor::analyse()
{
    for (int i = 0; i < size; ++i) work[(size_t) i] = ring[(size_t) ((ringW + i) % size)] * window[(size_t) i];
    std::fill (work.begin() + size, work.end(), 0.0f);
    float rms = 0; for (int i = 0; i < size; ++i) rms += ring[(size_t) i] * ring[(size_t) i];
    rms = std::sqrt (rms / size);
    fft.performFrequencyOnlyForwardTransform (work.data());
    const int range = idx ("range");
    const float lo = range == 0 ? 30.0f : range == 1 ? 50.0f : 220.0f;
    const float hi = range == 0 ? 260.0f : range == 1 ? 4000.0f : 5000.0f;
    float ch[12] {};
    float bassBin = 0; int bassNote = -1;
    for (int b = 1; b < size / 2; ++b)
    {
        const float f = (float) (b * fs / size);
        if (f < lo || f > hi) continue;
        const float mag = work[(size_t) b];
        // pico local solamente (menos ruido)
        if (mag < work[(size_t) b - 1] || mag < work[(size_t) b + 1]) continue;
        const float midi = 69.0f + 12.0f * std::log2 (f / 440.0f);
        const int pc = ((int) std::lround (midi) % 12 + 12) % 12;
        const float w = mag * mag / (1.0f + f / 1000.0f);
        ch[pc] += w;
        if (f < 400.0f && mag > bassBin) { bassBin = mag; bassNote = pc; }
    }
    float mx = 1e-12f; for (float v : ch) mx = juce::jmax (mx, v);
    const bool silent = gainToDb (rms) < val ("gateDb");
    const float react = 0.05f + val ("react") * 0.0085f;
    const float mem = 0.995f + val ("memory") * 0.0000499f;
    if (resetKey.exchange (false)) for (auto& v : longTerm) v = 0;
    for (int i = 0; i < 12; ++i)
    {
        const float v = silent ? 0.0f : ch[i] / mx;
        smooth[i] += (v - smooth[i]) * react;
        if (! silent) longTerm[i] = longTerm[i] * mem + v * (1.0f - mem) * 20.0f;
        chroma[i].store (smooth[i]);
    }
    if (silent) { note.store (-1); chordRoot.store (-1); confidence.store (0); }
    else
    {
        int best = 0; for (int i = 1; i < 12; ++i) if (smooth[i] > smooth[best]) best = i;
        note.store (range == 0 && bassNote >= 0 ? bassNote : best);
        // acordes: plantillas
        static const int tmpl[8][4] = { { 0, 4, 7, -1 }, { 0, 3, 7, -1 }, { 0, 4, 7, 10 }, { 0, 3, 7, 10 }, { 0, 4, 7, 11 }, { 0, 3, 6, -1 }, { 0, 5, 7, -1 }, { 0, 7, -1, -1 } };
        float bestScore = -1e9f; int br = -1, bt = -1;
        float total = 0; for (float v : smooth) total += v;
        for (int r = 0; r < 12; ++r)
            for (int t = 0; t < 8; ++t)
            {
                float in = 0; int cnt = 0;
                for (int k = 0; k < 4; ++k) if (tmpl[t][k] >= 0) { in += smooth[(r + tmpl[t][k]) % 12]; ++cnt; }
                float score = in / cnt - (total - in) / (12 - cnt) * 0.9f;
                if (t >= 2 && t <= 4) score -= 0.04f;   // preferir triadas si es dudoso
                if (t == 7) score -= 0.12f;
                if (bassNote == r) score += 0.08f;
                if (score > bestScore) { bestScore = score; br = r; bt = t; }
            }
        chordRoot.store (br); chordType.store (bt); confidence.store (juce::jlimit (0.0f, 1.0f, bestScore * 1.6f));
    }
    // tonalidad: perfiles de Krumhansl
    static const float maj[12] = { 6.35f, 2.23f, 3.48f, 2.33f, 4.38f, 4.09f, 2.52f, 5.19f, 2.39f, 3.66f, 2.29f, 2.88f };
    static const float mnr[12] = { 6.33f, 2.68f, 3.52f, 5.38f, 2.60f, 3.53f, 2.54f, 4.75f, 3.98f, 2.69f, 3.34f, 3.17f };
    float lt = 0; for (float v : longTerm) lt += v;
    if (lt > 1e-6f)
    {
        float best = -1e9f, second = -1e9f; int kr = 0, km = 0;
        for (int r = 0; r < 12; ++r)
            for (int m = 0; m < 2; ++m)
            {
                float sx = 0, sy = 0, sxy = 0, sxx = 0, syy = 0;
                for (int i = 0; i < 12; ++i)
                {
                    const float x = longTerm[(r + i) % 12], y = m ? mnr[i] : maj[i];
                    sx += x; sy += y; sxy += x * y; sxx += x * x; syy += y * y;
                }
                const float cor = (12 * sxy - sx * sy) / std::sqrt (juce::jmax (1e-9f, (12 * sxx - sx * sx) * (12 * syy - sy * sy)));
                if (cor > best) { second = best; best = cor; kr = r; km = m; }
                else if (cor > second) second = cor;
            }
        keyRoot.store (kr); keyMinor.store (km); keyConf.store (juce::jlimit (0.0f, 1.0f, (best - second) * 8.0f + best * 0.3f));
        for (int i = 0; i < 12; ++i) keyChroma[i].store (longTerm[i] / juce::jmax (1e-6f, lt) * 4.0f);
    }
}

void DustKeysProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    const int nch = juce::jmin (2, buffer.getNumChannels()), n = buffer.getNumSamples();
    if (n == 0 || nch == 0) return;
    const int hopSize = size / 4;
    for (int s = 0; s < n; ++s)
    {
        float m = 0; for (int c = 0; c < nch; ++c) m += buffer.getSample (c, s);
        ring[(size_t) ringW] = m / nch;
        ringW = (ringW + 1) % size;
        if (++hop >= hopSize) { hop = 0; analyse(); }
    }
}

juce::AudioProcessorEditor* DustKeysProcessor::createEditor()
{
    zfc::setTheme (zfc::rackTheme);
    zfc::tagTitles = true;
    zfc::grime = true;
    return new DustKeysEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new DustKeysProcessor(); }
