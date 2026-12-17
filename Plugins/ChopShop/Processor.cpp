#include "Processor.h"
#include "Editor.h"

using namespace zf;

Layout ChopShopProcessor::layout()
{
    Layout l;
    l.add (pChoice ("bars",   "Loop",     { "1 BEAT", "2 BEATS", "1 BAR", "2 BARS" }, 2));
    l.add (pChoice ("slices", "Slices",   { "4", "8", "16", "32" }, 2));
    l.add (pChoice ("detect", "Cut Mode", { "EQUAL", "TRANSIENTS", "MANUAL" }, 0));
    l.add (pChoice ("order",  "Order",    { "IN ORDER", "REVERSED", "SHUFFLE", "PING-PONG", "SKIP 2" }, 2));
    l.add (pFloat ("revP",    "Reverse",  { 0.0f, 100.0f, 1.0f }, 20.0f, "%", 0));
    l.add (pFloat ("halfP",   "Half Speed", { 0.0f, 100.0f, 1.0f }, 10.0f, "%", 0));
    l.add (pFloat ("repP",    "Repeat",   { 0.0f, 100.0f, 1.0f }, 25.0f, "%", 0));
    l.add (pFloat ("stutP",   "Stutter",  { 0.0f, 100.0f, 1.0f }, 10.0f, "%", 0));
    l.add (pFloat ("muteP",   "Gaps",     { 0.0f, 100.0f, 1.0f }, 0.0f, "%", 0));
    l.add (pFloat ("seed",    "Pattern",  { 0.0f, 99.0f, 1.0f }, 7.0f, "", 0));
    l.add (pBool  ("newEach", "New Every Cycle", false));
    l.add (pFloat ("fade",    "Fade",     { 0.5f, 20.0f, 0.1f }, 3.0f, "ms"));
    l.add (pFloat ("mix",     "Mix",      { 0.0f, 100.0f, 1.0f }, 100.0f, "%", 0));
    l.add (pFloat ("output",  "Output",   { -24.0f, 12.0f, 0.1f }, 0.0f, "dB"));
    // v2 (ZFIVECHOPPER)
    l.add (pFloat ("input",   "Input",    { -24.0f, 24.0f, 0.1f }, 0.0f, "dB"));
    l.add (pBool  ("hpf",     "HPF",      false));
    l.add (pBool  ("lpf",     "LPF",      false));
    l.add (pFloat ("drive",   "Drive",    { 0.0f, 100.0f, 1.0f }, 0.0f, "%", 0));
    l.add (pBool  ("tape",    "Tape",     false));
    l.add (pFloat ("cThr",    "Thresh",   { -40.0f, 0.0f, 0.1f }, 0.0f, "dB"));
    l.add (pFloat ("cRatio",  "Ratio",    { 1.0f, 10.0f, 0.1f }, 2.0f, ":1", 1));
    l.add (pFloat ("eqHigh",  "High",     { -12.0f, 12.0f, 0.1f }, 0.0f, "dB"));
    l.add (pFloat ("eqMid",   "Mid",      { -12.0f, 12.0f, 0.1f }, 0.0f, "dB"));
    l.add (pFloat ("eqLow",   "Low",      { -12.0f, 12.0f, 0.1f }, 0.0f, "dB"));
    l.add (pBool  ("power",   "Power",    true));
    l.add (pChoice ("theme",  "Theme",    { "AZUL", "ROJO", "MARRON", "NARANJA", "ROSA", "VIOLETA" }, 0));
    return l;
}

ChopShopProcessor::ChopShopProcessor()
    : ProcessorBase (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                      .withOutput ("Output", juce::AudioChannelSet::stereo(), true), layout(), "ChopShop")
{
    for (auto& w : wave) w.store (0.0f);
    #include "presets.inc"
    buildPattern (16);
    for (int i = 0; i < maxSlices; ++i) manual[i] = pattern[i];
}

void ChopShopProcessor::saveManual()
{
    juce::String s;
    for (int i = 0; i < maxSlices; ++i)
        s << manual[i].src << "," << (int) manual[i].rev << "," << (int) manual[i].half << "," << manual[i].stut << "," << (int) manual[i].mute << ";";
    apvts.state.setProperty ("manualPattern", s, nullptr);
}

void ChopShopProcessor::loadManual()
{
    const auto s = apvts.state.getProperty ("manualPattern", "").toString();
    if (s.isEmpty()) return;
    auto steps = juce::StringArray::fromTokens (s, ";", "");
    for (int i = 0; i < juce::jmin (maxSlices, steps.size()); ++i)
    {
        auto f = juce::StringArray::fromTokens (steps[i], ",", "");
        if (f.size() < 5) continue;
        manual[i] = { f[0].getIntValue(), f[1].getIntValue() != 0, f[2].getIntValue() != 0, juce::jmax (1, f[3].getIntValue()), f[4].getIntValue() != 0 };
    }
}

void ChopShopProcessor::prepareToPlay (double sampleRate, int)
{
    fs = sampleRate;
    const int maxL = (int) (fs * 12);
    for (int c = 0; c < 2; ++c)
    {
        cur[c].assign ((size_t) maxL, 0.0f); prev[c].assign ((size_t) maxL, 0.0f);
        hp[c].reset(); lp[c].reset(); eqL[c].reset(); eqM[c].reset(); eqH[c].reset(); tapeLp[c] = 0;
    }
    curLen = prevLen = wIdx = 0; lastCycle = -999; env = envSlow = hold = compEnv = 0;
    curOn.clear(); prevOn.clear();
    for (auto& v : lastEq) v = -99;
}

void ChopShopProcessor::buildPattern (int nSl)
{
    const int seed = (int) val ("seed") + (on ("newEach") ? rnd.nextInt (100000) : 0);
    juce::Random r ((juce::int64) seed * 7919 + 13);
    const int order = idx ("order");
    std::vector<int> ord ((size_t) nSl);
    for (int i = 0; i < nSl; ++i) ord[(size_t) i] = i;
    if (order == 1) std::reverse (ord.begin(), ord.end());
    if (order == 2) for (int i = nSl - 1; i > 0; --i) std::swap (ord[(size_t) i], ord[(size_t) r.nextInt (i + 1)]);
    if (order == 3) for (int i = 0; i < nSl; ++i) ord[(size_t) i] = (i ^ 1) < nSl ? (i ^ 1) : i;
    if (order == 4) for (int i = 0; i < nSl; ++i) ord[(size_t) i] = (i * 2) % nSl + ((i * 2) / nSl) % 2;
    const float rv = val ("revP") * 0.01f, hf = val ("halfP") * 0.01f, rp = val ("repP") * 0.01f, st = val ("stutP") * 0.01f, mu = val ("muteP") * 0.01f;
    for (int i = 0; i < nSl; ++i)
    {
        Step s;
        s.src = ord[(size_t) i];
        if (i > 0 && r.nextFloat() < rp) s.src = pattern[i - 1].src;
        s.rev = r.nextFloat() < rv;
        s.half = r.nextFloat() < hf;
        s.stut = r.nextFloat() < st ? (r.nextBool() ? 2 : 4) : 1;
        s.mute = i > 0 && r.nextFloat() < mu;
        pattern[i] = s;
    }
    patternStamp.fetch_add (1);
}

void ChopShopProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals nd;
    const int nch = juce::jmin (2, buffer.getNumChannels()), n = buffer.getNumSamples();
    if (n == 0 || nch == 0) return;
    host.update (getPlayHead(), n, fs);
    bpmNow = host.bpm;
    const double spb = host.samplesPerBeat (fs);
    const double cycBeats = idx ("bars") == 0 ? 1.0 : idx ("bars") == 1 ? 2.0 : idx ("bars") == 2 ? 4.0 : 8.0;
    const int L = juce::jlimit (256, (int) cur[0].size() - 2, (int) std::round (cycBeats * spb));
    const int nSl = 4 << idx ("slices");
    numSlicesNow.store (nSl);
    const int cutMode = idx ("detect");
    const bool power = on ("power");
    const float fadeS = val ("fade") * 0.001f * (float) fs;
    const float mix = val ("mix") * 0.01f, outG = dbToGain (val ("output")), inG = dbToGain (val ("input"));
    const float aK = coefMs (0.5, fs), rK = coefMs (30.0, fs), sK = coefMs (120.0, fs);
    // patron: se rehace si cambian los controles
    if (regenerate.exchange (false)) { auto* p = apvts.getParameter ("seed"); p->setValueNotifyingHost (p->convertTo0to1 ((float) rnd.nextInt (100))); }
    if (seedUsed != (int) val ("seed") || slicesUsed != nSl || orderUsed != idx ("order")) { buildPattern (nSl); seedUsed = (int) val ("seed"); slicesUsed = nSl; orderUsed = idx ("order"); }
    // filtros y color de entrada
    const bool hpOn = on ("hpf"), lpOn = on ("lpf"), tape = on ("tape");
    const float drive = val ("drive") * 0.01f;
    for (int c = 0; c < 2; ++c) { hp[c].set (fs, 150.0, 0.7f); lp[c].set (fs, 5500.0, 0.7f); }
    const float eqv[3] = { val ("eqLow"), val ("eqMid"), val ("eqHigh") };
    if (eqv[0] != lastEq[0] || eqv[1] != lastEq[1] || eqv[2] != lastEq[2])
    {
        for (int c = 0; c < 2; ++c) { eqL[c].setLowShelf (fs, 120.0, eqv[0], 0.7); eqM[c].setPeak (fs, 1200.0, eqv[1], 0.8); eqH[c].setHighShelf (fs, 7000.0, eqv[2], 0.7); }
        for (int k = 0; k < 3; ++k) lastEq[k] = eqv[k];
    }
    const float cThr = val ("cThr"), cRatio = val ("cRatio");
    const float cAtk = coefMs (8.0, fs), cRel = coefMs (140.0, fs);
    const float makeup = dbToGain (-cThr * (1.0f - 1.0f / cRatio) * 0.35f);
    const float xfStep = 1.0f / (0.003f * (float) fs);

    // posicion de escritura segun el tempo del host
    const double beat0 = juce::jmax (0.0, host.ppq);
    float grMax = 0, outPk = 0;
    for (int s = 0; s < n; ++s)
    {
        const double beat = beat0 + s / spb;
        const long long cycle = (long long) std::floor (beat / cycBeats);
        const double inCyc = beat - (double) cycle * cycBeats;
        const int pos = juce::jlimit (0, L - 1, (int) (inCyc / cycBeats * L));
        if (cycle != lastCycle)
        {
            // el compas que termino pasa a ser el "anterior" (si se grabo casi completo)
            if (lastCycle != -999 && wIdx > L * 3 / 4)
            {
                for (int c = 0; c < 2; ++c) std::copy (cur[c].begin(), cur[c].begin() + L, prev[c].begin());
                prevLen = L; prevOn = curOn;
                // forma de onda para la interfaz
                for (int k = 0; k < wavePts; ++k)
                {
                    const int a = k * L / wavePts, b = (k + 1) * L / wavePts;
                    float m = 0; for (int i = a; i < b; ++i) m = juce::jmax (m, std::abs (prev[0][(size_t) i]) , std::abs (prev[1][(size_t) i]));
                    wave[k].store (m);
                }
            }
            if (on ("newEach") && lastCycle != -999) buildPattern (nSl);
            lastCycle = cycle; curOn.clear(); wIdx = 0;
        }
        // ---- entrada: ganancia, filtros, drive / cinta
        float in[2];
        for (int c = 0; c < 2; ++c)
        {
            float x = buffer.getSample (juce::jmin (c, nch - 1), s) * inG;
            if (hpOn) x = hp[c].hp (x);
            if (lpOn) x = lp[c].lp (x);
            if (drive > 0.001f) { const float d = 1.0f + drive * 6.0f; x = std::tanh (x * d) / std::pow (d, 0.85f); }   // el drive ensucia sin subir el volumen
            if (tape) { x = std::tanh (x * 1.4f + 0.06f * x * x) / 1.4f; tapeLp[c] += (x - tapeLp[c]) * 0.45f; x = tapeLp[c]; }
            in[c] = x;
            cur[c][(size_t) pos] = x;
        }
        // relleno si el host salto muestras
        if (pos > wIdx + 1) for (int c = 0; c < 2; ++c) for (int i = wIdx; i < pos; ++i) cur[c][(size_t) i] = cur[c][(size_t) pos];
        wIdx = juce::jmax (wIdx, pos + 1);
        // golpes (modo TRANSIENTS)
        const float xm = juce::jmax (std::abs (in[0]), std::abs (in[1]));
        env = xm > env ? xm + aK * (env - xm) : xm + rK * (env - xm);
        envSlow = xm + sK * (envSlow - xm);
        if (hold > 0) hold -= 1;
        if (hold <= 0 && env > 0.02f && env > envSlow * 1.7f) { curOn.push_back (pos); hold = (float) (0.08 * fs); }

        // ---- chop sin retraso
        const double stepLen = (double) L / nSl;
        const int step = juce::jlimit (0, nSl - 1, (int) (pos / stepLen));
        curSlice.store (step);
        const Step st = cutMode == 2 ? manual[step] : pattern[step];
        const int src = juce::jlimit (0, nSl - 1, st.src);
        double t = pos - step * stepLen;
        if (st.stut > 1) t = std::fmod (t, stepLen / st.stut);
        if (st.half) t *= 0.5;
        auto bounds = [&] (const std::vector<int>& ons, int len, int& a, int& b)
        {
            if (cutMode == 1 && (int) ons.size() >= 2) { const int k = src % (int) ons.size(); a = ons[(size_t) k]; b = k + 1 < (int) ons.size() ? ons[(size_t) k + 1] : len; }
            else { a = (int) (src * stepLen); b = (int) ((src + 1) * stepLen); }
        };
        int a, b; bounds (curOn, L, a, b);
        double sliceLen = juce::jmax (1, b - a);
        double rp = st.rev ? (double) b - 1 - t : (double) a + t;
        // 1) del compas actual si esa parte ya sono; 2) si no, del compas anterior; 3) si no hay, la entrada tal cual
        int which = 0;   // 0 = actual, 1 = anterior, 2 = directo
        if (rp > (double) (wIdx - 1))
        {
            if (prevLen == L) { which = 1; bounds (prevOn, L, a, b); sliceLen = juce::jmax (1, b - a); rp = st.rev ? (double) b - 1 - t : (double) a + t; }
            else which = 2;
        }
        float g = st.mute ? 0.0f : 1.0f;
        if (t >= sliceLen) g = 0.0f;
        const double seg = juce::jmin (sliceLen, (st.stut > 1 ? stepLen / st.stut : stepLen) * (st.half ? 0.5 : 1.0));
        g *= (float) juce::jmin (1.0, t / fadeS) * (float) juce::jmax (0.0, juce::jmin (1.0, (seg - t) / fadeS));
        if (which == 2) g = 1.0f;
        // anti-click: si cambia de donde sale el audio, se cruza en 3 ms
        if (which != lastWhich || step != lastStep) { if (which != lastWhich) xf = 1.0f; lastWhich = which; lastStep = step; }
        float out[2];
        for (int c = 0; c < 2; ++c)
        {
            float ch;
            if (which == 2) ch = in[c];
            else
            {
                const auto& buf = which == 0 ? cur[c] : prev[c];
                const double q = juce::jlimit (0.0, (double) L - 2, rp);
                const int i0 = (int) q; const float fr = (float) (q - i0);
                ch = (buf[(size_t) i0] * (1 - fr) + buf[(size_t) i0 + 1] * fr) * g;
            }
            if (xf > 0.0f) ch = ch * (1.0f - xf) + lastCh[c] * xf;
            lastCh[c] = ch;
            float y = in[c] + (ch - in[c]) * mix;
            y = eqH[c].process (eqM[c].process (eqL[c].process (y)));
            out[c] = y;
        }
        xf = juce::jmax (0.0f, xf - xfStep);
        // compresor
        const float lvl = gainToDb (juce::jmax (std::abs (out[0]), std::abs (out[1])) + 1e-9f);
        const float over = juce::jmax (0.0f, lvl - cThr);
        const float gr = over * (1.0f - 1.0f / cRatio);
        compEnv = gr > compEnv ? gr + cAtk * (compEnv - gr) : gr + cRel * (compEnv - gr);
        const float cg = dbToGain (-compEnv) * makeup;
        grMax = juce::jmax (grMax, compEnv);
        for (int c = 0; c < nch; ++c)
        {
            float y = power ? out[c] * cg * outG : buffer.getSample (c, s);
            // limitador de seguridad: nunca pasa de -0.3 dBFS
            if (power) { const float a = std::abs (y); if (a > 0.85f) y = std::copysign (0.85f + 0.116f * std::tanh ((a - 0.85f) / 0.116f), y); }
            buffer.setSample (c, s, y);
            outPk = juce::jmax (outPk, std::abs (y));
            rmsAcc += y * y; ++rmsN;
        }
    }
    juce::ignoreUnused (outPk);
    vuDb.store (gainToDb (std::sqrt (rmsAcc / juce::jmax (1, rmsN)) + 1e-9f)); rmsAcc = 0; rmsN = 0; grDb.store (grMax);
}

juce::AudioProcessorEditor* ChopShopProcessor::createEditor()
{
    zfc::setTheme (zfc::steelTheme);
    zfc::bg = juce::Colour (0xff0b0c10); zfc::panel = juce::Colour (0xff0e0f13);
    return new ChopShopEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ChopShopProcessor(); }
