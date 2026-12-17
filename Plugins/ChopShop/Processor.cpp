#include "Processor.h"
#include "Editor.h"

using namespace zf;

Layout ChopShopProcessor::layout()
{
    Layout l;
    l.add (pChoice ("bars",   "Loop",     { "1 BEAT", "2 BEATS", "1 BAR", "2 BARS" }, 2));
    l.add (pChoice ("slices", "Slices",   { "4", "8", "16", "32" }, 1));
    l.add (pChoice ("detect", "Cut Mode", { "EQUAL", "TRANSIENTS" }, 0));
    l.add (pChoice ("order",  "Order",    { "IN ORDER", "REVERSED ORDER", "SHUFFLE", "PING-PONG", "SKIP 2" }, 2));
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
    return l;
}

ChopShopProcessor::ChopShopProcessor()
    : ProcessorBase (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                      .withOutput ("Output", juce::AudioChannelSet::stereo(), true), layout(), "ChopShop")
{
    factory = {
        { "Chops", "Chop Clasico",              { } },
        { "Chops", "Mezcla Total",              { { "order", 2 }, { "revP", 0 }, { "halfP", 0 }, { "repP", 0 }, { "stutP", 0 } } },
        { "Chops", "Al Reves Completo",         { { "order", 1 }, { "revP", 100 }, { "repP", 0 }, { "halfP", 0 }, { "stutP", 0 } } },
        { "Chops", "Repite Slices",             { { "order", 0 }, { "repP", 60 }, { "revP", 0 } } },
        { "Chops", "Media Velocidad Soul",      { { "order", 0 }, { "halfP", 50 }, { "revP", 0 }, { "repP", 20 } } },
        { "Chops", "Stutter Trap",              { { "slices", 2 }, { "order", 0 }, { "stutP", 45 }, { "revP", 0 }, { "repP", 15 } } },
        { "Chops", "Ping Pong",                 { { "order", 3 }, { "revP", 30 } } },
        { "Chops", "Saltando De A 2",           { { "order", 4 }, { "repP", 30 } } },
        { "Chops", "Con Huecos",                { { "muteP", 25 }, { "order", 0 }, { "revP", 10 } } },
        { "Chops", "Nuevo Patron Cada Vez",     { { "newEach", 1 } } },
        { "Golpes", "Corta En Los Golpes",      { { "detect", 1 }, { "order", 2 } } },
        { "Golpes", "Golpes Al Reves",          { { "detect", 1 }, { "revP", 60 }, { "order", 0 } } },
        { "Golpes", "Golpes Repetidos",         { { "detect", 1 }, { "repP", 70 }, { "order", 0 }, { "revP", 0 } } },
        { "Largo", "2 Compases Mezclados",      { { "bars", 3 }, { "slices", 2 }, { "order", 2 } } },
        { "Largo", "2 Compases Lento",          { { "bars", 3 }, { "halfP", 40 }, { "order", 0 }, { "revP", 15 } } },
        { "Corto", "1 Tiempo Glitch",           { { "bars", 0 }, { "slices", 1 }, { "stutP", 40 }, { "repP", 40 } } },
        { "Corto", "2 Tiempos Mezcla",          { { "bars", 1 }, { "slices", 1 }, { "order", 2 } } },
        { "Lo-Fi", "Sample Vintage Chopeado",   { { "slices", 0 }, { "order", 2 }, { "halfP", 25 }, { "fade", 8 } } },
        { "Lo-Fi", "Chops Suaves",              { { "fade", 15 }, { "order", 0 }, { "repP", 35 }, { "revP", 0 } } },
        { "Paralelo", "Chops Debajo (50%)",     { { "mix", 50 }, { "order", 2 } } },
    };
    buildPattern (8);
}

void ChopShopProcessor::prepareToPlay (double sampleRate, int)
{
    fs = sampleRate;
    const int maxL = (int) (fs * 12);
    for (int c = 0; c < 2; ++c) { rec[c].assign ((size_t) maxL, 0.0f); loop[c].assign ((size_t) maxL, 0.0f); }
    recLen = loopLen = 0; lastCycle = -999; seedUsed = -1; env = envSlow = hold = 0;
    onsets.clear(); recOnsets.clear();
}

void ChopShopProcessor::buildPattern (int nSl)
{
    juce::Random r ((juce::int64) val ("seed") * 7919 + (on ("newEach") ? rnd.nextInt (100000) : 0));
    const int order = idx ("order");
    std::vector<int> ord ((size_t) nSl);
    for (int i = 0; i < nSl; ++i) ord[(size_t) i] = i;
    if (order == 1) std::reverse (ord.begin(), ord.end());
    if (order == 2) for (int i = nSl - 1; i > 0; --i) std::swap (ord[(size_t) i], ord[(size_t) r.nextInt (i + 1)]);
    if (order == 3) for (int i = 0; i < nSl; ++i) ord[(size_t) i] = (i ^ 1) < nSl ? (i ^ 1) : i;   // intercambia de a pares
    if (order == 4) for (int i = 0; i < nSl; ++i) ord[(size_t) i] = (i * 2) % nSl + ((i * 2) / nSl) % 2;
    const float rv = val ("revP") * 0.01f, hf = val ("halfP") * 0.01f, rp = val ("repP") * 0.01f, st = val ("stutP") * 0.01f, mu = val ("muteP") * 0.01f;
    for (int i = 0; i < nSl; ++i)
    {
        Step s;
        s.src = ord[(size_t) i];
        if (i > 0 && r.nextFloat() < rp) s.src = pattern[i - 1].src;   // repetir el slice anterior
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
    const double spb = host.samplesPerBeat (fs);
    const double cycBeats = idx ("bars") == 0 ? 1.0 : idx ("bars") == 1 ? 2.0 : idx ("bars") == 2 ? 4.0 : 8.0;
    const int nSl = 4 << idx ("slices");
    numSlicesNow.store (nSl);
    const bool trMode = idx ("detect") == 1;
    const float fadeS = val ("fade") * 0.001f * (float) fs;
    const float mix = val ("mix") * 0.01f, outG = dbToGain (val ("output"));
    const int maxL = (int) rec[0].size();
    const float aK = coefMs (0.5, fs), rK = coefMs (30.0, fs), sK = coefMs (120.0, fs);

    float pin = 0;
    for (int c = 0; c < nch; ++c) pin = juce::jmax (pin, buffer.getMagnitude (c, 0, n));
    mIn.pushMax (gainToDb (pin));

    for (int s = 0; s < n; ++s)
    {
        const double beat = juce::jmax (0.0, host.ppq + s / spb);
        const long long cycle = (long long) std::floor (beat / cycBeats);
        const double inCyc = beat - cycle * cycBeats;
        if (cycle != lastCycle)
        {
            // el compas grabado pasa a ser el loop que se chopea
            if (lastCycle != -999 && recLen > 64)
            {
                for (int c = 0; c < 2; ++c) std::copy (rec[c].begin(), rec[c].begin() + recLen, loop[c].begin());
                loopLen = recLen;
                onsets = recOnsets;
                if (seedUsed < 0 || on ("newEach") || seedUsed != (int) val ("seed")) { buildPattern (nSl); seedUsed = (int) val ("seed"); }
            }
            lastCycle = cycle; recLen = 0; recOnsets.clear();
        }
        // grabar
        float x = 0;
        if (recLen < maxL)
            for (int c = 0; c < 2; ++c) { const float v = buffer.getSample (juce::jmin (c, nch - 1), s); rec[c][(size_t) recLen] = v; x = juce::jmax (x, std::abs (v)); }
        env = x > env ? x + aK * (env - x) : x + rK * (env - x);
        envSlow = x + sK * (envSlow - x);
        if (hold > 0) hold -= 1;
        if (hold <= 0 && env > 0.02f && env > envSlow * 1.7f) { recOnsets.push_back (recLen); hold = (float) (0.08 * fs); }
        if (recLen < maxL) ++recLen;

        // reproducir el loop anterior reordenado
        float outL = buffer.getSample (0, s), outR = buffer.getSample (juce::jmin (1, nch - 1), s);
        if (loopLen > 64)
        {
            const double posInLoop = inCyc / cycBeats;             // 0..1
            const int step = juce::jlimit (0, nSl - 1, (int) (posInLoop * nSl));
            curSlice.store (step);
            const auto& st = pattern[step];
            // limites del slice fuente
            int a, b;
            if (trMode && (int) onsets.size() >= 2)
            {
                const int k = st.src % (int) onsets.size();
                a = onsets[(size_t) k]; b = k + 1 < (int) onsets.size() ? onsets[(size_t) k + 1] : loopLen;
            }
            else { a = (int) ((double) st.src / nSl * loopLen); b = (int) ((double) (st.src + 1) / nSl * loopLen); }
            const double stepLen = (double) loopLen / nSl;
            double t = (posInLoop * nSl - step) * stepLen;           // muestras dentro del paso
            if (st.stut > 1) t = std::fmod (t, stepLen / st.stut);
            if (st.half) t *= 0.5;
            const double sliceLen = juce::jmax (1, b - a);
            float g = st.mute ? 0.0f : 1.0f;
            if (t >= sliceLen) g = 0.0f;
            double rp = st.rev ? (double) b - 1 - t : (double) a + t;
            rp = juce::jlimit (0.0, (double) loopLen - 2, rp);
            // fades en los bordes
            const double segEnd = juce::jmin (sliceLen, st.stut > 1 ? stepLen / st.stut / (st.half ? 0.5 : 1.0) : stepLen / (st.half ? 0.5 : 1.0));
            g *= (float) juce::jmin (1.0, t / fadeS) * (float) juce::jmin (1.0, (juce::jmin (segEnd, sliceLen) - t) / fadeS);
            g = juce::jmax (0.0f, g);
            const int i0 = (int) rp; const float fr = (float) (rp - i0);
            const float l = (loop[0][(size_t) i0] * (1 - fr) + loop[0][(size_t) i0 + 1] * fr) * g;
            const float r = (loop[1][(size_t) i0] * (1 - fr) + loop[1][(size_t) i0 + 1] * fr) * g;
            outL = outL + (l - outL) * mix; outR = outR + (r - outR) * mix;
        }
        buffer.setSample (0, s, (nch > 1 ? outL : (outL + outR) * 0.5f) * outG);
        if (nch > 1) buffer.setSample (1, s, outR * outG);
    }
    float pout = 0;
    for (int c = 0; c < nch; ++c) pout = juce::jmax (pout, buffer.getMagnitude (c, 0, n));
    mOut.pushMax (gainToDb (pout));
}

juce::AudioProcessorEditor* ChopShopProcessor::createEditor()
{
    zfc::setTheme (zfc::redTheme);
    zfc::tagTitles = true;
    zfc::grime = true;
    return new ChopShopEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ChopShopProcessor(); }
