#include "Processor.h"
#include "Editor.h"

using namespace zf;

const juce::StringArray VoxEngineProcessor::categories { "TRAP", "DARK TRAP", "DRILL", "R&B", "BOOM BAP", "MELODIC RAP", "REGGAETON", "AFROBEAT", "POP", "AD-LIBS", "BACKGROUND VOCALS", "CLEAN VOCALS" };

Layout VoxEngineProcessor::layout()
{
    Layout l;
    auto pct = [&l] (const char* id, const char* nm, float def) { l.add (pFloat (id, nm, { 0.0f, 100.0f, 0.1f }, def, "%", 0)); };
    auto db  = [&l] (const char* id, const char* nm, float lo, float hi, float def) { l.add (pFloat (id, nm, { lo, hi, 0.1f }, def, "dB", 1)); };
    l.add (pChoice ("intensity", "Intensity", { "SUBTLE", "BALANCED", "AGGRESSIVE" }, 1));
    db ("inGain", "Input", -24, 24, 0);
    db ("outGain", "Output", -24, 12, 0);
    // 01 COMPRESS
    l.add (pBool ("cOn", "Compress On", true));
    db ("cThr", "Threshold", -48, 0, -18);
    l.add (pFloat ("cRatio", "Ratio", rangeSkew (1.0f, 20.0f, 4.0f), 3.0f, ":1", 1));
    l.add (pFloat ("cAtk", "Attack", rangeSkew (0.1f, 100.0f, 8.0f), 6.0f, "ms", 1));
    l.add (pFloat ("cRel", "Release", rangeSkew (10.0f, 1000.0f, 120.0f), 90.0f, "ms", 0));
    db ("cKnee", "Knee", 0, 18, 6);
    db ("cMakeup", "Makeup", -6, 24, 0);
    l.add (pBool ("cAuto", "Auto Gain", true));
    pct ("cMix", "Compress Mix", 100);
    // 02 EQ
    l.add (pBool ("eOn", "EQ On", true));
    db ("eTilt", "Tone", -6, 6, 0);
    db ("eLow", "Low", -12, 12, 0);   l.add (pFloat ("eLowF", "Low Freq", rangeSkew (40.0f, 600.0f, 150.0f), 120.0f, "Hz", 0));
    db ("eMid", "Mid", -12, 12, 0);   l.add (pFloat ("eMidF", "Mid Freq", rangeSkew (200.0f, 8000.0f, 1200.0f), 1000.0f, "Hz", 0));
    l.add (pFloat ("eMidQ", "Mid Q", rangeSkew (0.3f, 8.0f, 1.0f), 1.0f, "", 2));
    db ("eHigh", "High", -12, 12, 0); l.add (pFloat ("eHighF", "High Freq", rangeSkew (2000.0f, 16000.0f, 7000.0f), 8000.0f, "Hz", 0));
    l.add (pFloat ("eHpf", "Low Cut", rangeSkew (20.0f, 400.0f, 90.0f), 80.0f, "Hz", 0));
    l.add (pChoice ("eMode", "EQ Mode", { "VOCAL", "AD-LIB" }, 0));
    pct ("eAuto", "Auto Balance", 0);
    // 03 ENHANCE
    l.add (pBool ("nOn", "Enhance On", true));
    pct ("nAmt", "Enhance", 50);
    pct ("nPres", "Presence", 40); pct ("nClar", "Clarity", 40); pct ("nAir", "Air", 35); pct ("nDet", "Detail", 25);
    pct ("nDess", "De-Esser", 40);
    l.add (pFloat ("nDessF", "De-Ess Freq", rangeSkew (3000.0f, 10000.0f, 6000.0f), 6500.0f, "Hz", 0));
    pct ("nNoise", "Noise Reduction", 0);
    // 04 MULTIPLY
    l.add (pBool ("mOn", "Multiply On", true));
    l.add (pChoice ("mMode", "Multiply Mode", { "CHORUS", "DOUBLE", "PITCH" }, 1));
    pct ("mMix", "Multiply Mix", 25);
    l.add (pFloat ("mWidth", "Width", { 0.0f, 200.0f, 1.0f }, 120.0f, "%", 0));
    pct ("mDepth", "Depth", 40);
    l.add (pChoice ("mOct", "Octave Layer", { "OFF", "-1 OCT", "+1 OCT", "BOTH" }, 0));
    pct ("mOctMix", "Octave Mix", 0);
    // 05 SPACE
    l.add (pBool ("sOn", "Space On", true));
    pct ("sAmt", "Space", 25);
    l.add (pBool ("rOn", "Reverb On", true));
    l.add (pChoice ("rAlgo", "Reverb Type", { "PLATE", "HALL", "ROOM" }, 0));
    pct ("rSize", "Size", 45);
    l.add (pFloat ("rDecay", "Decay", rangeSkew (0.2f, 8.0f, 1.6f), 1.4f, "s", 2));
    l.add (pFloat ("rPre", "Pre-Delay", { 0.0f, 200.0f, 1.0f }, 25.0f, "ms", 0));
    pct ("rMix", "Reverb Mix", 60);
    l.add (pBool ("dOn", "Delay On", false));
    l.add (pChoice ("dMode", "Delay Type", { "TAPE", "MODERN", "PING-PONG" }, 1));
    l.add (pChoice ("dTime", "Delay Time", { "1/2", "1/4D", "1/4", "1/8D", "1/8", "1/8T", "1/16" }, 3));
    pct ("dFb", "Feedback", 30);
    pct ("dMix", "Delay Mix", 50);
    pct ("dTone", "Delay Tone", 55);
    // 06 GAIN
    l.add (pBool ("gOn", "Gain On", true));
    db ("gDrive", "Drive", 0, 18, 0);
    pct ("gSat", "Saturation", 20);
    pct ("gLimit", "Limit", 30);
    pct ("gMix", "Dry/Wet", 100);
    return l;
}

VoxEngineProcessor::VoxEngineProcessor()
    : ProcessorBase (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                      .withOutput ("Output", juce::AudioChannelSet::stereo(), true), layout(), "VoxEngine")
{
    buildPresets();
}

void VoxEngineProcessor::prepareToPlay (double sr, int)
{
    fs = sr;
    capture.assign ((size_t) (fs * capSeconds), 0.0f); capW = 0; capFilled = 0;
    cEnv.v = 0; cGrSm = 0;
    for (int c = 0; c < 2; ++c)
    {
        for (auto* b : { &dessDet[c], &clarDet[c], &presF[c], &airF[c], &clarF[c], &eqHp[c], &eqLo[c], &eqMid[c], &eqHi[c], &tiltLo[c], &tiltHi[c], &adlibHp[c], &adlibMid[c], &abLo[c], &abHi[c] }) b->reset();
        dessSplit[c] = {}; exHp[c] = {};
        chDL[c].prepare ((int) (fs * 0.05)); dbDL[c].prepare ((int) (fs * 0.06));
        dbSh[c].prepare (fs); octSh[c][0].prepare (fs); octSh[c][1].prepare (fs);
        dly[c].prepare ((int) (fs * 2.1)); dlyLp[c] = {}; dlyHp[c] = {};
        dryDL[c].prepare ((int) (fs * 0.01));
        dc[c].prepare (fs);
    }
    fdn.prepare (fs);
    lim.prepare (fs, 1.5);
    setLatencySamples (lim.latency());
    gateGain = 1; abLoDb = abHiDb = 0; dessEnv.v = clarEnv.v = gateEnv.v = abEnvL.v = abEnvM.v = abEnvH.v = 0; chPh = dlyModPh = 0;
}

void VoxEngineProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals nd;
    const int n = buffer.getNumSamples(), nch = juce::jmin (2, buffer.getNumChannels());
    if (nch == 0 || n == 0) return;
    for (int c = getTotalNumInputChannels(); c < buffer.getNumChannels(); ++c) buffer.clear (c, 0, n);
    float* ch[2] = { buffer.getWritePointer (0), buffer.getWritePointer (nch > 1 ? 1 : 0) };
    const bool mono = nch == 1 || getTotalNumInputChannels() == 1;

    double bpm = 120.0;
    if (auto* ph = getPlayHead()) if (auto pos = ph->getPosition()) if (auto b = pos->getBpm()) bpm = juce::jlimit (40.0, 300.0, *b);

    const float inG = dbToGain (val ("inGain")), outG = dbToGain (val ("outGain"));
    // COMPRESS
    const bool cOn = on ("cOn");
    const float cThr = val ("cThr"), cRatio = val ("cRatio"), cKnee = val ("cKnee"), cMix = val ("cMix") * 0.01f;
    cEnv.set (fs, val ("cAtk"), val ("cRel"));
    const float cMake = val ("cMakeup") + (on ("cAuto") ? juce::jmax (0.0f, -cThr - 6.0f) * (1.0f - 1.0f / cRatio) * 0.55f : 0.0f);
    const float cMakeG = dbToGain (cMake);
    // ENHANCE
    const bool nOn = on ("nOn");
    const float nAmt = val ("nAmt") * 0.02f;   // 50 % = 1.0
    const float pres = val ("nPres") * 0.01f * nAmt, clar = val ("nClar") * 0.01f * nAmt, air = val ("nAir") * 0.01f * nAmt, det = val ("nDet") * 0.01f * nAmt;
    const float dess = val ("nDess") * 0.01f, noise = val ("nNoise") * 0.01f;
    // EQ
    const bool eOn = on ("eOn"); const bool adlib = idx ("eMode") == 1;
    const float eAuto = val ("eAuto") * 0.01f;
    // MULTIPLY
    const bool mOn = on ("mOn"); const int mMode = idx ("mMode"); const float mMix = val ("mMix") * 0.01f, mWidth = val ("mWidth") * 0.01f, mDepth = val ("mDepth") * 0.01f;
    const int mOct = idx ("mOct"); const float mOctMix = val ("mOctMix") * 0.01f;
    // SPACE
    const bool sOn = on ("sOn"); const float sAmt = val ("sAmt") * 0.01f;
    const bool rOn = on ("rOn"), dOn = on ("dOn");
    const float rMix = val ("rMix") * 0.01f * sAmt * 1.6f, dMix = val ("dMix") * 0.01f * sAmt * 1.6f;
    const int rAlgo = idx ("rAlgo"); const float rSize = val ("rSize") * 0.01f;
    static const float algoScale[3] = { 0.75f, 1.45f, 0.5f }, algoDamp[3] = { 11000.0f, 6500.0f, 7500.0f }, algoDiff[3] = { 1.3f, 1.0f, 0.8f };
    fdn.set (algoScale[rAlgo] * (0.5f + rSize), val ("rDecay"), algoDamp[rAlgo], 180.0f, algoDiff[rAlgo], rAlgo == 0 ? 0.4f : 0.8f);
    const float rPre = val ("rPre") * 0.001f * (float) fs;
    static const double beats[7] = { 2.0, 1.5, 1.0, 0.75, 0.5, 1.0 / 3.0, 0.25 };
    const float dTimeS = (float) (60.0 / bpm * beats[juce::jlimit (0, 6, idx ("dTime"))] * fs);
    const int dMode = idx ("dMode"); const float dFb = val ("dFb") * 0.01f * 0.92f;
    const float dTone = val ("dTone") * 0.01f;
    for (int c = 0; c < 2; ++c) { dlyLp[c].setLP (fs, 1500.0 + 14000.0 * dTone * (dMode == 0 ? 0.45 : 1.0)); dlyHp[c].setLP (fs, 120.0 + 300.0 * (1.0f - dTone)); }
    // GAIN
    const bool gOn = on ("gOn"); const float gDrive = dbToGain (val ("gDrive")), gSat = val ("gSat") * 0.01f, gLimit = val ("gLimit") * 0.01f, gMix = val ("gMix") * 0.01f;
    const float limPre = dbToGain (gLimit * 10.0f);
    const float ceiling = dbToGain (-1.0f);
    lim.setRelease (fs, 60.0);

    // filtros por bloque
    for (int c = 0; c < 2; ++c)
    {
        dessDet[c].setHighPass (fs, val ("nDessF"), 0.9);
        clarDet[c].setBandPass (fs, 320.0, 1.2);
        presF[c].setPeak (fs, 3800.0, pres * 7.0, 0.8);
        airF[c].setHighShelf (fs, 11000.0, air * 8.0, 0.7);
        eqHp[c].setHighPass (fs, adlib ? juce::jmax (val ("eHpf"), 220.0f) : val ("eHpf"), 0.7071);
        eqLo[c].setLowShelf (fs, val ("eLowF"), val ("eLow"), 0.7071);
        eqMid[c].setPeak (fs, val ("eMidF"), val ("eMid"), val ("eMidQ"));
        eqHi[c].setHighShelf (fs, val ("eHighF"), val ("eHigh"), 0.7071);
        tiltLo[c].setLowShelf (fs, 700.0, -val ("eTilt"), 0.6);
        tiltHi[c].setHighShelf (fs, 1400.0, val ("eTilt"), 0.6);
        adlibMid[c].setPeak (fs, 1800.0, adlib ? 3.0 : 0.0, 0.9);
        abLo[c].setLowShelf (fs, 250.0, abLoDb, 0.7071);
        abHi[c].setHighShelf (fs, 4000.0, abHiDb, 0.7071);
        dessSplit[c].setLP (fs, val ("nDessF") * 0.8);
        exHp[c].setLP (fs, 3000.0);
    }
    dessEnv.set (fs, 0.5, 60.0); clarEnv.set (fs, 5.0, 120.0); gateEnv.set (fs, 2.0, 120.0);
    abEnvL.set (fs, 300.0, 1500.0); abEnvM.set (fs, 300.0, 1500.0); abEnvH.set (fs, 300.0, 1500.0);
    const float gateThr = dbToGain (-70.0f + noise * 32.0f), gateFloor = 1.0f - noise * 0.9f;
    const float gateA = ve::coef (1.0, fs), gateR = ve::coef (80.0 + 120.0 * (1.0 - noise), fs);

    float inPk = 0, outPk = 0, grMax = 0, dessMax = 0, limMin = 1;
    const int capN = (int) capture.size();

    for (int s = 0; s < n; ++s)
    {
        float x[2] = { ch[0][s] * inG, (mono ? ch[0][s] : ch[1][s]) * inG };
        inPk = juce::jmax (inPk, std::abs (x[0]), std::abs (x[1]));
        { int w = capW.load (std::memory_order_relaxed); capture[(size_t) w] = 0.5f * (x[0] + x[1]); if (++w >= capN) w = 0; capW.store (w, std::memory_order_relaxed); if (capFilled.load() < capN) capFilled.store (capFilled.load() + 1); }
        float dry[2] = { x[0], x[1] };

        // ===== 01 COMPRESS
        if (cOn)
        {
            const float lvl = juce::jmax (std::abs (x[0]), std::abs (x[1]));
            const float env = cEnv.process (lvl);
            const float gr = ve::grDb (ve::lin2db (env + 1e-9f), cThr, cRatio, cKnee);
            cGrSm = gr;
            const float g = dbToGain (-gr) * cMakeG;
            for (auto& v : x) v = v * (1.0f - cMix) * cMakeG + v * g * cMix;
            grMax = juce::jmax (grMax, gr);
        }
        // ===== 03 ENHANCE (limpieza antes del EQ)
        if (nOn)
        {
            // reduccion de ruido: expansor hacia abajo
            if (noise > 0.001f)
            {
                const float lvl = juce::jmax (std::abs (x[0]), std::abs (x[1]));
                gateEnv.v = lvl > gateEnv.v ? lvl + gateA * (gateEnv.v - lvl) : lvl + gateR * (gateEnv.v - lvl);
                const float tgt = gateEnv.v > gateThr ? 1.0f : gateFloor + (1.0f - gateFloor) * std::pow (gateEnv.v / gateThr, 2.0f);
                gateGain = tgt + (tgt > gateGain ? 0.9f : 0.995f) * (gateGain - tgt);
                for (auto& v : x) v *= gateGain;
            }
            // de-esser: baja solo la banda alta cuando hay eses
            if (dess > 0.001f)
            {
                const float det = juce::jmax (std::abs (dessDet[0].process (x[0])), std::abs (dessDet[1].process (x[1])));
                const float e = dessEnv.process (det);
                const float full = juce::jmax (1e-5f, juce::jmax (std::abs (x[0]), std::abs (x[1])));
                const float ratio = e / (full + 1e-4f);
                const float red = juce::jlimit (0.0f, 12.0f * dess, (ve::lin2db (e) + 34.0f - 14.0f * dess) * 0.6f * dess + (ratio > 0.5f ? 3.0f * dess : 0.0f));
                const float g = dbToGain (-red);
                for (int c = 0; c < 2; ++c) { const float lo = dessSplit[c].lp (x[c]); x[c] = lo + (x[c] - lo) * g; }
                dessMax = juce::jmax (dessMax, red);
            }
            // claridad: corte dinamico del barro (~320 Hz)
            if (clar > 0.001f)
            {
                const float e = clarEnv.process (juce::jmax (std::abs (clarDet[0].process (x[0])), std::abs (clarDet[1].process (x[1]))));
                const float cut = juce::jlimit (0.0f, 9.0f, clar * (2.0f + juce::jmax (0.0f, ve::lin2db (e) + 30.0f) * 0.35f));
                for (int c = 0; c < 2; ++c) { clarF[c].setPeak (fs, 320.0, -cut, 1.1); }
                for (int c = 0; c < 2; ++c) x[c] = clarF[c].process (x[c]);
            }
            for (int c = 0; c < 2; ++c)
            {
                if (pres > 0.001f) x[c] = presF[c].process (x[c]);
                if (air > 0.001f) x[c] = airF[c].process (x[c]);
                if (det > 0.001f) { const float hi = exHp[c].hp (x[c]); x[c] += ve::clampTanh (hi * 4.0f) * det * 0.25f; }
            }
        }
        // ===== 02 EQ
        if (eOn)
        {
            for (int c = 0; c < 2; ++c)
            {
                float v = eqHp[c].process (x[c]);
                v = eqLo[c].process (v); v = eqMid[c].process (v); v = eqHi[c].process (v);
                v = tiltHi[c].process (tiltLo[c].process (v));
                if (adlib) v = adlibMid[c].process (v);
                if (eAuto > 0.001f) v = abHi[c].process (abLo[c].process (v));
                x[c] = v;
            }
        }
        // ===== 04 MULTIPLY
        if (mOn && (mMix > 0.001f || (mOct > 0 && mOctMix > 0.001f)))
        {
            const float m = 0.5f * (x[0] + x[1]);
            float wl = 0, wr = 0;
            for (int c = 0; c < 2; ++c) { chDL[c].push (x[c]); dbDL[c].push (x[c]); }
            chPh += ve::kTwoPi * (0.35f + 1.2f * mDepth) / (float) fs; if (chPh > ve::kTwoPi) chPh -= ve::kTwoPi;
            if (mMode == 0)   // CHORUS
            {
                const float d0 = (0.008f + 0.006f * mDepth * (1.0f + std::sin (chPh))) * (float) fs;
                const float d1 = (0.009f + 0.006f * mDepth * (1.0f + std::sin (chPh + 2.1f))) * (float) fs;
                wl = chDL[0].tap (d0); wr = chDL[1].tap (d1);
            }
            else if (mMode == 1)   // DOUBLE: tomas corridas y desafinadas
            {
                const float cents = 4.0f + 16.0f * mDepth;
                wl = dbSh[0].process (dbDL[0].tap ((0.012f + 0.02f * mDepth) * (float) fs), std::pow (2.0f, cents / 1200.0f), 64.0f);
                wr = dbSh[1].process (dbDL[1].tap ((0.017f + 0.024f * mDepth) * (float) fs), std::pow (2.0f, -cents / 1200.0f), 64.0f);
            }
            else   // PITCH: micro pitch abierto
            {
                const float cents = 6.0f + 30.0f * mDepth;
                wl = dbSh[0].process (x[0], std::pow (2.0f, cents / 1200.0f), 32.0f);
                wr = dbSh[1].process (x[1], std::pow (2.0f, -cents / 1200.0f), 32.0f);
            }
            // capa de octava
            float oct = 0;
            if (mOct > 0 && mOctMix > 0.001f)
            {
                if (mOct == 1 || mOct == 3) oct += octSh[0][0].process (m, 0.5f, 48.0f);
                if (mOct == 2 || mOct == 3) oct += octSh[0][1].process (m, 2.0f, 48.0f) * 0.7f;
                oct *= mOctMix;
            }
            // ancho: el efecto se abre en estereo
            const float mid = 0.5f * (wl + wr), side = 0.5f * (wl - wr) * mWidth;
            wl = mid + side; wr = mid - side;
            x[0] += (wl * 0.9f) * mMix + oct;
            x[1] += (wr * 0.9f) * mMix + oct;
            // width general de la voz
            const float M = 0.5f * (x[0] + x[1]), S = 0.5f * (x[0] - x[1]) * juce::jlimit (0.0f, 2.0f, 0.6f + 0.4f * mWidth);
            x[0] = M + S; x[1] = M - S;
        }
        // ===== 05 SPACE
        if (sOn && sAmt > 0.001f)
        {
            float rl = 0, rr = 0, ol = 0, orr = 0;
            const float m = 0.5f * (x[0] + x[1]);
            if (rOn && rMix > 0.001f) fdn.process (m, rPre, rl, rr);
            if (dOn && dMix > 0.001f)
            {
                dlyModPh += ve::kTwoPi * 0.5f / (float) fs; if (dlyModPh > ve::kTwoPi) dlyModPh -= ve::kTwoPi;
                const float wob = dMode == 0 ? 0.0025f * (float) fs * std::sin (dlyModPh) : 0.0f;
                const float a = dly[0].tap (dTimeS + wob), b = dly[1].tap (dTimeS * (dMode == 2 ? 1.0f : 1.0f) + wob);
                float fa = dlyLp[0].lp (a); fa -= dlyHp[0].lp (fa);
                float fb = dlyLp[1].lp (b); fb -= dlyHp[1].lp (fb);
                if (dMode == 0) { fa = ve::clampTanh (fa * 1.3f) / 1.15f; fb = ve::clampTanh (fb * 1.3f) / 1.15f; }
                if (dMode == 2) { dly[0].push (m + fb * dFb); dly[1].push (fa * dFb); }   // ping-pong
                else { dly[0].push (m + fa * dFb); dly[1].push (m + fb * dFb); }
                ol = fa; orr = dMode == 2 ? fb : fb;
            }
            x[0] += rl * rMix + ol * dMix;
            x[1] += rr * rMix + orr * dMix;
        }
        // ===== 06 GAIN
        if (gOn)
        {
            for (auto& v : x)
            {
                float d = v * gDrive;
                if (gSat > 0.001f) { const float t = ve::shape (ve::satTape, d * (1.0f + gSat * 2.0f)) / (1.0f + gSat * 0.8f); d = d + (t - d) * juce::jmin (1.0f, gSat * 1.4f); }
                v = d;
            }
            // clip suave antes del limitador
            for (auto& v : x) { const float a = std::abs (v); if (a > 0.95f) v = (v < 0 ? -1.0f : 1.0f) * (0.95f + 0.4f * ve::clampTanh ((a - 0.95f) / 0.4f)); }
            float l = x[0] * limPre, r = x[1] * limPre;
            const float g = lim.process (l, r, juce::jmax (std::abs (l), std::abs (r)), ceiling);
            limMin = juce::jmin (limMin, g);
            x[0] = l; x[1] = r;
        }
        else { float l = x[0], r = x[1]; lim.process (l, r, 0.0f, 10.0f); x[0] = l; x[1] = r; }   // mantiene la latencia constante
        // seca alineada con la latencia del limitador
        for (int c = 0; c < 2; ++c) { dryDL[c].push (dry[c]); dry[c] = dryDL[c].tapInt (lim.latency() + 1); }
        for (int c = 0; c < 2; ++c)
        {
            float y = (dry[c] * (1.0f - gMix) + x[c] * gMix) * outG;
            if (! std::isfinite (y)) y = 0;
            const float a = std::abs (y);
            if (a > 0.97f) y = (y < 0 ? -1.0f : 1.0f) * (0.97f + 0.03f * ve::clampTanh ((a - 0.97f) / 0.03f));   // proteccion final
            x[c] = y;
        }
        ch[0][s] = x[0]; if (nch > 1) ch[1][s] = x[1];
        outPk = juce::jmax (outPk, std::abs (x[0]), std::abs (x[1]));
        const float mo = 0.5f * (x[0] + x[1]);
        if ((s & 1) == 0) { const int w = scopeW.load(); scope[(size_t) w] = mo; scopeW.store ((w + 1) % scopeN); }
        { const int w = fftW.load(); fftFifo[(size_t) w] = mo; fftW.store ((w + 1) % fftN); }
    }
    // ---- auto balance tonal: lleva graves y agudos hacia una curva de voz pareja (lento)
    if (eOn && eAuto > 0.001f)
    {
        float lo = 0, mi = 0, hi = 0;
        {
            // estimacion barata: energia en 3 bandas sobre el bloque de salida
            ve::OnePole a, b; a.setLP (fs, 250.0); b.setLP (fs, 4000.0);
            for (int s = 0; s < n; ++s) { const float v = 0.5f * (ch[0][s] + ch[1][s]); const float l1 = a.lp (v); const float l2 = b.lp (v); lo += l1 * l1; mi += (l2 - l1) * (l2 - l1); hi += (v - l2) * (v - l2); }
        }
        if (mi > 1e-9f)
        {
            const float rLo = 10.0f * std::log10 ((lo + 1e-12f) / mi), rHi = 10.0f * std::log10 ((hi + 1e-12f) / mi);
            // objetivo: graves -2 dB y agudos -9 dB respecto de los medios
            const float tLo = juce::jlimit (-6.0f, 4.0f, (-2.0f - rLo) * 0.5f) * eAuto, tHi = juce::jlimit (-5.0f, 6.0f, (-9.0f - rHi) * 0.5f) * eAuto;
            abLoDb += (tLo - abLoDb) * 0.02f; abHiDb += (tHi - abHiDb) * 0.02f;
        }
    }
    grNow.store (cOn ? grMax : 0.0f); dessNow.store (dessMax); gateNow.store (1.0f - gateGain); limNow.store (ve::lin2db (limMin));
    mIn.pushMax (gainToDb (inPk)); mOut.pushMax (gainToDb (outPk));
}

juce::AudioProcessorEditor* VoxEngineProcessor::createEditor() { return new VoxEngineEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new VoxEngineProcessor(); }

#include "Presets.h"
