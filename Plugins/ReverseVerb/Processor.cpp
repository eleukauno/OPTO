#include "Processor.h"
#include "Editor.h"

using namespace zf;

const float ReverseVerbProcessor::loopBars[4] = { 1.0f, 2.0f, 4.0f, 8.0f };
const float ReverseVerbProcessor::gridBeats[4] = { 1.0f, 0.5f, 0.25f, 4.0f };

Layout ReverseVerbProcessor::layout()
{
    Layout l;
    l.add (pChoice ("mode",    "Mode",       { "REVERSE", "GATE", "TAIL", "INFINITE" }, 0));
    l.add (pFloat ("revTime",  "Reverse Time", rangeSkew (0.1f, 6.0f, 1.2f), 1.6f, "s", 2));
    l.add (pFloat ("decay",    "Decay",      rangeSkew (0.3f, 20.0f, 3.0f), 4.0f, "s", 2));
    l.add (pFloat ("damp",     "Damp",       { 0.0f, 100.0f, 1.0f }, 35.0f, "%", 0));
    l.add (pFloat ("lpf",      "High Cut",   rangeSkew (1500.0f, 20000.0f, 7000.0f), 8500.0f, "Hz", 0));
    l.add (pFloat ("hpf",      "Low Cut",    rangeSkew (20.0f, 1500.0f, 250.0f), 180.0f, "Hz", 0));
    l.add (pFloat ("predelay", "Pre-Delay",  { 0.0f, 250.0f, 0.1f }, 20.0f, "ms"));
    l.add (pFloat ("curve",    "Suck",       { 0.0f, 100.0f, 1.0f }, 60.0f, "%", 0));
    l.add (pFloat ("mix",      "Mix",        { 0.0f, 100.0f, 1.0f }, 50.0f, "%", 0));
    l.add (pFloat ("output",   "Output",     { -24.0f, 12.0f, 0.1f }, 0.0f, "dB"));
    l.add (pBool  ("align",    "Align",      true));
    l.add (pBool  ("power",    "Power",      true));
    l.add (pBool  ("selOn",    "Use Selection", true));
    l.add (pChoice ("loopLen", "Screen",     { "1 BAR", "2 BARS", "4 BARS", "8 BARS" }, 1));
    l.add (pChoice ("grid",    "Grid",       { "1/4", "1/8", "1/16", "1 BAR" }, 0));
    l.add (pFloat ("selStart", "Sel Start",  { 0.0f, 1.0f, 0.0001f }, 0.375f, "", 3));
    l.add (pFloat ("selEnd",   "Sel End",    { 0.0f, 1.0f, 0.0001f }, 0.625f, "", 3));
    return l;
}

ReverseVerbProcessor::ReverseVerbProcessor()
    : ProcessorBase (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                      .withOutput ("Output", juce::AudioChannelSet::stereo(), true), layout(), "ReverseVerb")
{
    for (auto& v : wave) v.store (0); for (auto& v : wetWave) v.store (0);
    keepOnPreset.add ("selStart"); keepOnPreset.add ("selEnd"); keepOnPreset.add ("loopLen"); keepOnPreset.add ("grid");
    #include "presets.inc"
}

void ReverseVerbProcessor::prepareToPlay (double sampleRate, int)
{
    fs = sampleRate;
    const float base[N] = { 1031, 1327, 1523, 1789, 1951, 2251, 2477, 2803 };
    for (int i = 0; i < N; ++i) { line[i].assign ((size_t) (base[i] * 2.2f * fs / 48000.0f + 64), 0.0f); w[i] = 0; lp[i] = 0; modPh[i] = i * 0.13f; }
    maxL = (int) (fs * 6.5);
    for (int c = 0; c < 2; ++c)
    {
        pre[c].assign ((size_t) (fs * 0.26), 0.0f);
        rec[c].assign ((size_t) maxL, 0.0f); play[c].assign ((size_t) maxL, 0.0f);
        dryBuf[c].assign ((size_t) (maxL * 2 + 8), 0.0f);
        hpIn[c].reset(); lpOut[c].reset();
    }
    preW = 0; pos = 0; dryW = 0; lastLatency = -1; selEnv = 0; frozen = false;
}

void ReverseVerbProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals nd;
    const int nch = juce::jmin (2, buffer.getNumChannels()), n = buffer.getNumSamples();
    if (n == 0 || nch == 0) return;
    host.update (getPlayHead(), n, fs);
    const double spb = host.samplesPerBeat (fs);
    const int mode = idx ("mode");
    const bool power = on ("power");

    // ---- tramo del reverse y latencia
    const int newL = juce::jlimit (256, maxL - 1, (int) (val ("revTime") * fs));
    if (newL != L) { L = newL; pos = 0; }
    const bool align = on ("align") && (mode == 0 || mode == 1);
    const int lat = align ? 2 * L : 0;
    if (lat != lastLatency) { setLatencySamples (lat); lastLatency = lat; }

    // ---- reverb
    const float base[N] = { 1031, 1327, 1523, 1789, 1951, 2251, 2477, 2803 };
    const float decay = val ("decay");
    const float size = 0.6f + juce::jlimit (0.0f, 1.0f, decay / 8.0f) * 1.5f;
    for (int i = 0; i < N; ++i) len[i] = juce::jmin ((float) line[i].size() - 40.0f, base[i] * size * (float) fs / 48000.0f);
    float g[N];
    for (int i = 0; i < N; ++i) g[i] = frozen ? 1.0f : std::pow (10.0f, -3.0f * len[i] / ((float) fs * decay));
    const float damp = val ("damp") * 0.01f;
    const float lpCoef = std::exp (-juce::MathConstants<float>::twoPi * (16000.0f * std::pow (0.12f, damp)) / (float) fs);
    for (int c = 0; c < 2; ++c) { hpIn[c].set (fs, val ("hpf"), 0.7f); lpOut[c].set (fs, val ("lpf"), 0.7f); }
    const int preS = juce::jlimit (0, (int) pre[0].size() - 2, (int) (val ("predelay") * 0.001f * fs));
    const int pl = (int) pre[0].size();

    // ---- seleccion en la linea de tiempo (sincronizada al host)
    const double cycBeats = loopBars[idx ("loopLen")] * 4.0;
    cycleSeconds.store ((float) (cycBeats * 60.0 / host.bpm));
    const bool selOn = on ("selOn");
    const float s0 = juce::jmin (val ("selStart"), val ("selEnd")), s1 = juce::jmax (val ("selStart"), val ("selEnd"));
    const float curve = 1.0f + val ("curve") * 0.05f;
    const float mix = val ("mix") * 0.01f, outG = dbToGain (val ("output"));
    const int dlen = (int) dryBuf[0].size();
    const float selK = coefMs (5.0, fs);

    for (int s = 0; s < n; ++s)
    {
        const double beat = juce::jmax (0.0, host.ppq) + s / spb;
        const float u = (float) (std::fmod (beat, cycBeats) / cycBeats);
        const bool inSel = ! selOn || (u >= s0 && u < s1);
        selEnv = (inSel ? 1.0f : 0.0f) + selK * (selEnv - (inSel ? 1.0f : 0.0f));
        // INFINITE: congela la cola al terminar la seleccion
        if (mode == 3) frozen = selOn ? ! inSel && selEnv < 0.01f : false; else frozen = false;

        const float xl = buffer.getSample (0, s), xr = buffer.getSample (juce::jmin (1, nch - 1), s);
        // pantalla: picos del audio que entra
        {
            const int k = juce::jlimit (0, wavePts - 1, (int) (u * wavePts));
            const float pk = juce::jmax (std::abs (xl), std::abs (xr));
            if (k != waveLastK) { wave[k].store (pk); waveLastK = k; } else wave[k].store (juce::jmax (wave[k].load(), pk));
        }
        // entrada a la reverb: solo la parte seleccionada
        pre[0][(size_t) preW] = xl * selEnv; pre[1][(size_t) preW] = xr * selEnv;
        int rp = preW - preS; if (rp < 0) rp += pl;
        float il = hpIn[0].hp (pre[0][(size_t) rp]), ir = hpIn[1].hp (pre[1][(size_t) rp]);
        if (frozen) il = ir = 0;
        preW = (preW + 1) % pl;
        float o[N];
        for (int i = 0; i < N; ++i)
        {
            modPh[i] += (0.07f + 0.031f * i) / (float) fs; if (modPh[i] >= 1) modPh[i] -= 1;
            const float d = len[i] + std::sin (modPh[i] * juce::MathConstants<float>::twoPi) * 8.0f;
            const int Ln = (int) line[i].size();
            float r = (float) w[i] - d; while (r < 0) r += (float) Ln; if (r >= (float) Ln) r -= (float) Ln;
            const int i0 = (int) r; const float fr = r - (float) i0;
            o[i] = line[i][(size_t) i0] * (1 - fr) + line[i][(size_t) ((i0 + 1) % Ln)] * fr;
        }
        float sum = 0; for (float v : o) sum += v; sum *= 2.0f / N;
        for (int i = 0; i < N; ++i)
        {
            float v = (o[i] - sum) * g[i];
            if (! frozen) { lp[i] = v + lpCoef * (lp[i] - v); v = lp[i]; }
            v += (i & 1 ? ir : il) * 0.35f;
            line[i][(size_t) w[i]] = v;
            w[i] = (w[i] + 1) % (int) line[i].size();
        }
        float wl = lpOut[0].lp ((o[0] - o[2] + o[4] - o[6]) * 0.5f), wr = lpOut[1].lp ((o[1] - o[3] + o[5] - o[7]) * 0.5f);

        // ---- modo
        float outWL = wl, outWR = wr;
        if (mode == 0 || mode == 1)
        {
            const float t = (float) pos / (float) L;
            const float env = mode == 0 ? std::pow (t, curve) : (t > 0.15f ? 1.0f : t / 0.15f);   // GATE: plano y cortado
            const float edge = juce::jmin (1.0f, (1.0f - t) * (mode == 1 ? 400.0f : 60.0f));
            rec[0][(size_t) pos] = wl; rec[1][(size_t) pos] = wr;
            outWL = play[0][(size_t) (L - 1 - pos)] * env * edge * 1.4f;
            outWR = play[1][(size_t) (L - 1 - pos)] * env * edge * 1.4f;
            if (++pos >= L) { pos = 0; for (int c = 0; c < 2; ++c) std::copy (rec[c].begin(), rec[c].begin() + L, play[c].begin()); }
        }
        // seco (atrasado si ALIGN)
        dryBuf[0][(size_t) dryW] = xl; dryBuf[1][(size_t) dryW] = xr;
        int rd = dryW - lat; if (rd < 0) rd += dlen;
        const float dl = dryBuf[0][(size_t) rd], dr = dryBuf[1][(size_t) rd];
        dryW = (dryW + 1) % dlen;
        {
            const int k = juce::jlimit (0, wavePts - 1, (int) (u * wavePts));
            wetWave[k].store (juce::jmax (std::abs (outWL), std::abs (outWR)) * mix);
        }
        float yl = dl * (1.0f - mix * 0.5f) + outWL * mix;
        float yr = dr * (1.0f - mix * 0.5f) + outWR * mix;
        if (! power) { yl = dl; yr = dr; }
        buffer.setSample (0, s, (nch > 1 ? yl : (yl + yr) * 0.5f) * (power ? outG : 1.0f));
        if (nch > 1) buffer.setSample (1, s, yr * (power ? outG : 1.0f));
        if (s == n - 1) playPos.store (u);
    }
}

juce::AudioProcessorEditor* ReverseVerbProcessor::createEditor()
{
    zfc::setTheme (zfc::spaceTheme);
    zfc::bg = juce::Colour (0xff060607); zfc::panel = juce::Colour (0xff0d0d10);
    zfc::accent = juce::Colour (0xffb45cff);
    return new ReverseVerbEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ReverseVerbProcessor(); }
