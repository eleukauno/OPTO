#include "Processor.h"
#include "Editor.h"

using namespace zf;

const juce::StringArray VoxModProcessor::destNames { "OFF", "CHORUS DEPTH", "CHORUS RATE", "FLANGER DEPTH", "FLANGER FEEDBACK", "PHASER DEPTH",
    "PHASER RATE", "ENSEMBLE DETUNE", "STEREO WIDTH", "VOX SIZE", "MICRO PITCH", "TREMOLO DEPTH", "VIBRATO DEPTH", "FORMANT",
    "HARMONIZER MIX", "RING FREQ", "DOUBLER", "DRIVE", "TONE", "DRY / WET", "VOLUME (GATE)" };
const juce::StringArray VoxModProcessor::srcIds   { "m1", "m2", "m3", "m4", "m5", "m6", "m7" };
const juce::StringArray VoxModProcessor::srcNames { "LFO 1", "LFO 2", "ENV", "FOLLOW", "STEP", "VELOCITY", "MODWHEEL" };
const juce::StringArray VoxModProcessor::toolIds   { "db", "hz", "vi", "tr", "rm", "fo", "ro" };
const juce::StringArray VoxModProcessor::toolNames { "DOUBLER", "HARMONIZER", "VIBRATO", "TREMOLO", "RING MOD", "FORMANT", "ROTARY" };

Layout VoxModProcessor::layout()
{
    Layout l;
    auto pct = [&l] (const char* id, const char* nm, float def) { l.add (pFloat (id, nm, { 0.0f, 100.0f, 1.0f }, def, "%", 0)); };
    // CHORUS
    l.add (pBool ("chOn", "Chorus On", true));
    l.add (pFloat ("chRate", "Chorus Rate", rangeSkew (0.05f, 8.0f, 1.0f), 0.8f, "Hz", 2));
    pct ("chDepth", "Chorus Depth", 45); l.add (pFloat ("chVoices", "Chorus Voices", { 1.0f, 6.0f, 1.0f }, 3.0f, "", 0)); pct ("chMix", "Chorus Mix", 50);
    // FLANGER
    l.add (pBool ("flOn", "Flanger On", false));
    l.add (pFloat ("flRate", "Flanger Rate", rangeSkew (0.02f, 5.0f, 0.5f), 0.25f, "Hz", 2));
    pct ("flDepth", "Flanger Depth", 60); l.add (pFloat ("flFb", "Flanger Feedback", { -95.0f, 95.0f, 1.0f }, 50.0f, "%", 0)); pct ("flMix", "Flanger Mix", 50);
    // PHASER
    l.add (pBool ("phOn", "Phaser On", false));
    l.add (pFloat ("phRate", "Phaser Rate", rangeSkew (0.02f, 8.0f, 0.6f), 0.35f, "Hz", 2));
    pct ("phDepth", "Phaser Depth", 70); l.add (pChoice ("phStages", "Phaser Stages", { "4", "8", "12", "16", "24" }, 1)); pct ("phMix", "Phaser Mix", 50);
    l.add (pFloat ("phFb", "Phaser Feedback", { -90.0f, 90.0f, 1.0f }, 45.0f, "%", 0));
    // ENSEMBLE
    l.add (pBool ("enOn", "Ensemble On", false));
    pct ("enWidth", "Ensemble Width", 80); pct ("enDetune", "Ensemble Detune", 40);
    l.add (pFloat ("enVoices", "Ensemble Voices", { 2.0f, 8.0f, 1.0f }, 4.0f, "", 0)); pct ("enMix", "Ensemble Mix", 50);
    // VOCAL TOOLS
    l.add (pBool ("dbOn", "Doubler On", false)); pct ("dbAmt", "Doubler Amount", 60);
    l.add (pFloat ("dbTime", "Doubler Time", { 5.0f, 40.0f, 0.1f }, 18.0f, "ms", 1)); l.add (pFloat ("dbDetune", "Doubler Detune", { 0.0f, 40.0f, 0.1f }, 9.0f, "ct", 1));
    l.add (pBool ("hzOn", "Harmonizer On", false));
    l.add (pFloat ("hzInt1", "Harmony 1", { -12.0f, 12.0f, 1.0f }, 4.0f, "st", 0)); l.add (pFloat ("hzInt2", "Harmony 2", { -12.0f, 12.0f, 1.0f }, 7.0f, "st", 0)); pct ("hzMix", "Harmony Mix", 40);
    l.add (pBool ("viOn", "Vibrato On", false));
    l.add (pFloat ("viRate", "Vibrato Rate", rangeSkew (0.5f, 12.0f, 5.0f), 5.5f, "Hz", 2)); pct ("viDepth", "Vibrato Depth", 30);
    l.add (pBool ("trOn", "Tremolo On", false));
    l.add (pFloat ("trRate", "Tremolo Rate", rangeSkew (0.2f, 20.0f, 4.0f), 4.0f, "Hz", 2)); pct ("trDepth", "Tremolo Depth", 60); pct ("trStereo", "Tremolo Stereo", 0);
    l.add (pBool ("rmOn", "Ring Mod On", false));
    l.add (pFloat ("rmFreq", "Ring Freq", rangeSkew (5.0f, 2000.0f, 150.0f), 120.0f, "Hz", 1)); pct ("rmMix", "Ring Mix", 40);
    l.add (pBool ("foOn", "Formant On", false));
    l.add (pFloat ("foShift", "Formant Shift", { -10.0f, 10.0f, 0.1f }, 3.0f, "st", 1)); pct ("foMix", "Formant Mix", 100);
    l.add (pBool ("roOn", "Rotary On", false));
    l.add (pFloat ("roSpeed", "Rotary Speed", rangeSkew (0.3f, 8.0f, 2.0f), 0.8f, "Hz", 2)); pct ("roDepth", "Rotary Depth", 60); pct ("roMix", "Rotary Mix", 70);
    // CENTRO
    l.add (pBool ("vdOn", "Vox Dimension On", true)); pct ("vdSize", "Vox Size", 50); pct ("vdSpread", "Vox Spread", 60);
    l.add (pFloat ("width", "Stereo Width", { 0.0f, 200.0f, 1.0f }, 120.0f, "%", 0));
    l.add (pBool ("mpOn", "Micro Pitch On", false));
    l.add (pFloat ("mpL", "Micro Pitch L", { -50.0f, 50.0f, 0.1f }, -8.0f, "ct", 1)); l.add (pFloat ("mpR", "Micro Pitch R", { -50.0f, 50.0f, 0.1f }, 8.0f, "ct", 1));
    // MATRIZ
    l.add (pBool ("mmOn", "Mod Matrix On", true));
    const float defRate[7] = { 0.5f, 2.0f, 0.25f, 0.08f, 0.0f, 0.05f, 0.05f };
    const int defDst[7] = { vm::dChDepth, vm::dNone, vm::dNone, vm::dNone, vm::dNone, vm::dNone, vm::dNone };
    for (int i = 0; i < 7; ++i)
    {
        const auto p = srcIds[i]; const auto n = srcNames[i];
        l.add (pFloat (p + "Rate", n + " Rate", rangeSkew (0.01f, 20.0f, 1.0f), juce::jmax (0.01f, defRate[i]), i == 2 || i == 3 ? "s" : "Hz", 2));
        pct ((p + "Shape").toRawUTF8(), (n + " Shape").toRawUTF8(), 0);
        l.add (pFloat (p + "Amt", n + " Amount", { -100.0f, 100.0f, 1.0f }, i == 0 ? 30.0f : 0.0f, "%", 0));
        l.add (pChoice (p + "Dst", n + " Destination", destNames, defDst[i]));
    }
    // SECUENCIADOR
    l.add (pBool ("sqOn", "Motion Seq On", true));
    l.add (pChoice ("sqDiv", "Seq Rate", { "1/4", "1/8", "1/8T", "1/16", "1/16T", "1/32" }, 1));
    l.add (pBool ("sqSync", "Seq Sync", true));
    pct ("sqGlide", "Seq Glide", 20);
    const float defSt[16] = { .3f, .7f, .45f, .45f, .65f, .25f, .45f, .55f, .75f, .5f, .35f, .2f, .5f, .6f, .4f, .3f };
    for (int i = 0; i < 16; ++i) l.add (pFloat ("st" + juce::String (i), "Step " + juce::String (i + 1), { 0.0f, 1.0f, 0.001f }, defSt[i], "", 2));
    // SALIDA
    l.add (pFloat ("tone", "Tone", { -100.0f, 100.0f, 1.0f }, 0.0f, "", 0));
    pct ("drive", "Drive", 0);
    l.add (pFloat ("color", "Color", { -100.0f, 100.0f, 1.0f }, 0.0f, "", 0));
    pct ("mix", "Dry/Wet", 100);
    l.add (pFloat ("output", "Output", { -24.0f, 12.0f, 0.1f }, 0.0f, "dB"));
    return l;
}

VoxModProcessor::VoxModProcessor()
    : ProcessorBase (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                      .withOutput ("Output", juce::AudioChannelSet::stereo(), true), layout(), "VoxMod")
{
    for (auto& v : srcView) v.store (0.0f);
    for (auto& v : lfoPhaseView) v.store (0.0f);
    buildPresets();
}

void VoxModProcessor::prepareToPlay (double sr, int)
{
    fs = sr;
    for (int c = 0; c < 2; ++c)
    {
        chDL[c].prep ((int) (0.06 * fs)); flDL[c].prep ((int) (0.02 * fs)); enDL[c].prep ((int) (0.06 * fs));
        vdDL[c].prep ((int) (0.05 * fs)); dbDL[c].prep ((int) (0.06 * fs)); viDL[c].prep ((int) (0.04 * fs)); roDL[c].prep ((int) (0.02 * fs));
        hzSh[c][0].prep(); hzSh[c][1].prep(); dbSh[c].prep(); mpSh[c].prep();
        flFbState[c] = phFbState[c] = 0; for (auto& z : apZ[c]) z = 0;
        toneLp[c] = colLp[c] = colHp[c] = roLp[c] = 0; dc[c].prepare (fs);
    }
    foBuf.assign ((size_t) (0.25 * fs), 0.0f); foW = 0; foPeriod = (int) (0.005 * fs); foNextGrain = 0; foAnalyse = 0;
    foOut.assign (16384, 0.0f); foOutR = 0; for (auto& g : foGr) g.on = false;
    foIn.prep ((int) (0.1 * fs));
    chPh = flPh = phPh = enPh = enPh2 = vdPh = viPh = trPh = rmPh = roPhH = roPhD = 0; roSpeedNow = 1;
    lfoPh[0] = lfoPh[1] = 0; lfoRnd[0] = lfoRnd[1] = 0; envVal = envStage = follow = stepVal = 0; lastLvl = 0; clock = 0;
    for (auto& m : modSm) m = 0;
    setLatencySamples (on ("foOn") ? (int) (0.042 * fs) : 0);
}

namespace
{
    inline float lfoShape (float ph01, float shape, float rndv) noexcept
    {
        // 0 seno, 25 triangulo, 50 sierra, 75 cuadrada, 100 aleatorio (con morph entre vecinos)
        const float s = juce::jlimit (0.0f, 1.0f, shape) * 4.0f; const int a = juce::jmin (3, (int) s); const float f = s - (float) a;
        auto one = [ph01, rndv] (int k)
        {
            switch (k)
            {
                case 0: return std::sin (juce::MathConstants<float>::twoPi * ph01);
                case 1: return 1.0f - 4.0f * std::abs (ph01 - 0.5f);
                case 2: return 2.0f * ph01 - 1.0f;
                case 3: return ph01 < 0.5f ? 1.0f : -1.0f;
                default: return rndv;
            }
        };
        return one (a) * (1.0f - f) + one (a + 1) * f;
    }
}

void VoxModProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd;
    const int n = buffer.getNumSamples();
    const int nch = juce::jmin (2, buffer.getNumChannels());
    if (nch == 0 || n == 0) return;
    for (int c = getTotalNumInputChannels(); c < buffer.getNumChannels(); ++c) buffer.clear (c, 0, n);
    const float twoPi = juce::MathConstants<float>::twoPi;

    for (const auto m : midi)
    {
        const auto msg = m.getMessage();
        if (msg.isNoteOn()) { vel = msg.getFloatVelocity(); envStage = 1; }
        else if (msg.isController() && msg.getControllerNumber() == 1) modWheel = msg.getControllerValue() / 127.0f;
    }

    double bpm = 120.0; bool playing = false; double ppq = 0;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            if (auto b = pos->getBpm()) bpm = juce::jlimit (40.0, 300.0, *b);
            playing = pos->getIsPlaying();
            if (auto p = pos->getPpqPosition()) ppq = *p;
        }
    const bool foOn = on ("foOn");
    const int wantLat = foOn ? (int) (0.042 * fs) : 0;
    if (wantLat != getLatencySamples()) setLatencySamples (wantLat);

    // ---------- parametros base
    const bool chOn = on ("chOn"), flOn = on ("flOn"), phOn = on ("phOn"), enOn = on ("enOn");
    const bool dbOn = on ("dbOn"), hzOn = on ("hzOn"), viOn = on ("viOn"), trOn = on ("trOn"), rmOn = on ("rmOn"), roOn = on ("roOn");
    const bool vdOn = on ("vdOn"), mpOn = on ("mpOn"), mmOn = on ("mmOn"), sqOn = on ("sqOn");
    const int voices = (int) val ("chVoices"), enVoices = (int) val ("enVoices");
    static const int stageTab[5] = { 4, 8, 12, 16, 24 };
    const int stages = stageTab[juce::jlimit (0, 4, idx ("phStages"))];
    static const double sqBeats[6] = { 1.0, 0.5, 1.0 / 3.0, 0.25, 1.0 / 6.0, 0.125 };
    const double stepLen = 60.0 / bpm * sqBeats[juce::jlimit (0, 5, idx ("sqDiv"))] * fs;
    if (on ("sqSync") && playing) clock = ppq * 60.0 / bpm * fs;
    float steps[16]; for (int i = 0; i < 16; ++i) steps[i] = val ("st" + juce::String (i));
    const float sqGlide = coefMs (1.0 + val ("sqGlide") * 0.01 * stepLen / fs * 1000.0 * 0.9, fs);

    float srcRate[7], srcShape[7], srcAmt[7]; int srcDst[7];
    for (int i = 0; i < 7; ++i)
    {
        srcRate[i] = val (srcIds[i] + "Rate"); srcShape[i] = val (srcIds[i] + "Shape") * 0.01f;
        srcAmt[i] = mmOn ? val (srcIds[i] + "Amt") * 0.01f : 0.0f; srcDst[i] = idx (srcIds[i] + "Dst");
    }

    float pin = 0; for (int c = 0; c < nch; ++c) pin = juce::jmax (pin, buffer.getMagnitude (c, 0, n));
    mInL.pushMax (gainToDb (pin));
    float* ch[2] = { buffer.getWritePointer (0), buffer.getWritePointer (nch > 1 ? 1 : 0) };
    float outPkL = 0, outPkR = 0;

    const int sub = 32;
    for (int s0 = 0; s0 < n; s0 += sub)
    {
        const int sn = juce::jmin (sub, n - s0);
        // ---------- fuentes de modulacion (cada 32 muestras)
        float src[7];
        for (int k = 0; k < 2; ++k)
        {
            lfoPrevPh[k] = lfoPh[k];
            lfoPh[k] += srcRate[k] * (float) sn / (float) fs; if (lfoPh[k] >= 1.0f) { lfoPh[k] -= std::floor (lfoPh[k]); lfoRnd[k] = rnd.nextFloat() * 2 - 1; }
            src[k] = lfoShape (lfoPh[k], srcShape[k], lfoRnd[k]);
        }
        {   // ENV: ataque/caida disparado por MIDI o por un golpe de la voz
            float lvl = 0; for (int c = 0; c < nch; ++c) lvl = juce::jmax (lvl, buffer.getMagnitude (c, s0, sn));
            if (lvl > 0.05f && lvl > lastLvl * 2.5f + 0.02f) envStage = 1;
            lastLvl = lastLvl * 0.97f + lvl * 0.03f;
            const float t = juce::jmax (0.002f, srcRate[2]);
            const float atk = t * (0.05f + 0.9f * srcShape[2]), dec = t;
            if (envStage > 0.5f) { envVal += (float) sn / (float) fs / juce::jmax (0.001f, atk); if (envVal >= 1.0f) { envVal = 1.0f; envStage = 0; } }
            else envVal *= std::exp (-(float) sn / (float) fs / dec * 3.0f);
            src[2] = envVal;
            const float fc = std::exp (-(float) sn / (float) fs / juce::jmax (0.005f, srcRate[3]));
            const float tgt = juce::jlimit (0.0f, 1.0f, lvl * (2.0f + 18.0f * srcShape[3]));
            follow = tgt > follow ? tgt + 0.3f * (follow - tgt) : tgt + fc * (follow - tgt);
            src[3] = follow;
        }
        const int stp = (int) std::floor (clock / stepLen) & 15;
        if (sqOn) { stepVal = steps[stp] + std::pow (sqGlide, (float) sn) * (stepVal - steps[stp]); }
        src[4] = stepVal; src[5] = vel; src[6] = modWheel;
        float mod[vm::dCount] {};
        for (int i = 0; i < 7; ++i) if (srcDst[i] > 0 && (i != 4 || sqOn)) mod[srcDst[i]] += src[i] * srcAmt[i];
        for (int d = 0; d < vm::dCount; ++d) { modSm[d] += 0.4f * (mod[d] - modSm[d]); mod[d] = modSm[d]; }
        for (int i = 0; i < 7; ++i) srcView[(size_t) i].store (src[i]);
        stepNow.store (stp);

        // ---------- parametros efectivos
        const float chDepth = juce::jlimit (0.0f, 1.0f, val ("chDepth") * 0.01f + mod[vm::dChDepth]);
        const float chRate = val ("chRate") * std::pow (2.0f, mod[vm::dChRate] * 2.0f);
        const float chMix = val ("chMix") * 0.01f;
        const float flDepth = juce::jlimit (0.0f, 1.0f, val ("flDepth") * 0.01f + mod[vm::dFlDepth]);
        const float flFb = juce::jlimit (-0.95f, 0.95f, val ("flFb") * 0.01f + mod[vm::dFlFb]);
        const float flRate = val ("flRate"), flMix = val ("flMix") * 0.01f;
        const float phDepth = juce::jlimit (0.0f, 1.0f, val ("phDepth") * 0.01f + mod[vm::dPhDepth]);
        const float phRate = val ("phRate") * std::pow (2.0f, mod[vm::dPhRate] * 2.0f), phMix = val ("phMix") * 0.01f, phFb = val ("phFb") * 0.01f;
        const float enW = val ("enWidth") * 0.01f, enDet = juce::jlimit (0.0f, 1.0f, val ("enDetune") * 0.01f + mod[vm::dEnDetune]), enMix = val ("enMix") * 0.01f;
        const float dbAmt = juce::jlimit (0.0f, 1.0f, val ("dbAmt") * 0.01f + mod[vm::dDoubler]);
        const float dbTime = val ("dbTime") * 0.001f * (float) fs, dbRatio = std::pow (2.0f, val ("dbDetune") / 1200.0f);
        const float hzR1 = std::pow (2.0f, val ("hzInt1") / 12.0f), hzR2 = std::pow (2.0f, val ("hzInt2") / 12.0f);
        const float hzMix = juce::jlimit (0.0f, 1.0f, val ("hzMix") * 0.01f + mod[vm::dHarm]);
        const float viRate = val ("viRate"), viCents = juce::jlimit (0.0f, 1.5f, val ("viDepth") * 0.01f + mod[vm::dVib]) * 100.0f;
        const float viAmp = (std::pow (2.0f, viCents / 1200.0f) - 1.0f) * (float) fs / (twoPi * viRate);
        const float trRate = val ("trRate"), trDepth = juce::jlimit (0.0f, 1.0f, val ("trDepth") * 0.01f + mod[vm::dTrem]), trSt = val ("trStereo") * 0.01f;
        const float rmFreq = val ("rmFreq") * std::pow (2.0f, mod[vm::dRing] * 3.0f), rmMix = val ("rmMix") * 0.01f;
        const float foF = std::pow (2.0f, juce::jlimit (-10.0f, 10.0f, val ("foShift") + mod[vm::dFormant] * 12.0f) / 12.0f), foMix = val ("foMix") * 0.01f;
        const float roTarget = val ("roSpeed"), roDepth = val ("roDepth") * 0.01f, roMix = val ("roMix") * 0.01f;
        const float vdSize = juce::jlimit (0.0f, 1.0f, val ("vdSize") * 0.01f + mod[vm::dVoxSize]), vdSpread = val ("vdSpread") * 0.01f;
        const float width = juce::jlimit (0.0f, 2.5f, val ("width") * 0.01f + mod[vm::dWidth]);
        const float mpScale = juce::jlimit (0.0f, 3.0f, 1.0f + mod[vm::dMicro]);
        const float mpRl = std::pow (2.0f, val ("mpL") * mpScale / 1200.0f), mpRr = std::pow (2.0f, val ("mpR") * mpScale / 1200.0f);
        const float tone = juce::jlimit (-1.0f, 1.0f, val ("tone") * 0.01f + mod[vm::dTone]);
        const float drive = juce::jlimit (0.0f, 1.0f, val ("drive") * 0.01f + mod[vm::dDrive]);
        const float color = val ("color") * 0.01f;
        const float mix = juce::jlimit (0.0f, 1.0f, val ("mix") * 0.01f + mod[vm::dMix]);
        const float outG = juce::Decibels::decibelsToGain (val ("output")) * juce::jlimit (0.0f, 1.0f, 1.0f + mod[vm::dGain]);
        const float toneC = std::exp (-twoPi * 900.0f / (float) fs);
        const float tLo = tone < 0 ? 1.0f - tone * 0.6f : 1.0f - tone * 0.5f, tHi = tone > 0 ? 1.0f + tone * 1.2f : 1.0f + tone * 0.85f;
        const float colLpC = std::exp (-twoPi * (14000.0f - 9000.0f * juce::jmax (0.0f, -color)) / (float) fs);
        const float colHpC = std::exp (-twoPi * 3500.0f / (float) fs);
        const float drvG = 1.0f + drive * 9.0f, drvMake = 1.0f / (0.6f + 0.4f * std::sqrt (drvG));
        const float roC = std::exp (-twoPi * 800.0f / (float) fs);

        for (int s = s0; s < s0 + sn; ++s)
        {
            const float inL = ch[0][s], inR = ch[1][s];
            float x[2] = { inL, inR };

            // ===== FORMANT (TD-PSOLA: granos re-muestreados a la distancia del periodo detectado)
            float dryAl[2] = { inL, inR };
            if (foOn)
            {
                foIn.push (0.5f * (inL + inR));
                const int D = (int) (0.034 * fs);
                const int fn = (int) foBuf.size();
                foBuf[(size_t) foW] = 0.5f * (inL + inR);
                if (++foAnalyse >= 256)
                {   // deteccion de periodo (autocorrelacion normalizada, diezmada x4)
                    foAnalyse = 0;
                    const int W = 256, minL = juce::jmax (4, (int) (fs / 4.0 / 600.0)), maxL = (int) (fs / 4.0 / 70.0);
                    auto at = [&] (int back) { int i = foW - D + (int) (0.006 * fs) - back * 4; while (i < 0) i += fn; return foBuf[(size_t) (i % fn)]; };
                    float e0 = 0; for (int i = 0; i < W; ++i) e0 += at (i) * at (i);
                    int best = 0; float bestR = 0;
                    if (e0 > 1e-6f)
                        for (int lag = minL; lag <= maxL; ++lag)
                        {
                            float num = 0, e1 = 0;
                            for (int i = 0; i < W; i += 2) { const float a = at (i), b = at (i + lag); num += a * b; e1 += b * b; }
                            const float r = num / std::sqrt (e0 * 0.5f * e1 + 1e-9f);
                            if (r > bestR) { bestR = r; best = lag; }
                        }
                    foPeriod = (best > 0 && bestR > 0.45f) ? best * 4 : (int) (0.005 * fs);
                }
                foNextGrain -= 1.0f;
                if (foNextGrain <= 0)
                {
                    const int P = juce::jlimit (32, (int) (0.015 * fs), foPeriod);
                    foNextGrain += (float) P;
                    const int on = (int) foOut.size();
                    const float centre = (float) (foW - D);
                    for (int k = 0; k < 2 * P; ++k)
                    {
                        const float wv = 0.5f - 0.5f * std::cos (juce::MathConstants<float>::pi * (float) k / (float) P);
                        float r = centre + ((float) k - (float) P) * foF; while (r < 0) r += (float) fn;
                        const int i0 = ((int) r) % fn; const float f = r - std::floor (r);
                        const float v = foBuf[(size_t) i0] + f * (foBuf[(size_t) ((i0 + 1) % fn)] - foBuf[(size_t) i0]);
                        foOut[(size_t) ((foOutR + 1 + k) % on)] += v * wv;
                    }
                }
                const float fv = foOut[(size_t) foOutR]; foOut[(size_t) foOutR] = 0; foOutR = (foOutR + 1) % (int) foOut.size();
                foW = (foW + 1) % fn;
                // la seca se alinea a la latencia del formant (no queda ningun eco)
                const float mono = foIn.read ((float) (D + (int) (0.008 * fs)));
                const float y = mono * (1.0f - foMix) + fv * foMix;
                x[0] = x[1] = y;
                dryAl[0] = dryAl[1] = mono;
            }

            // ===== VIBRATO (retardo modulado: solo pitch)
            if (viOn)
            {
                viPh += twoPi * viRate / (float) fs; if (viPh > twoPi) viPh -= twoPi;
                const float d = 2.0f + viAmp * (1.0f + std::sin (viPh));
                for (int c = 0; c < 2; ++c) { viDL[c].push (x[c]); x[c] = viDL[c].read (juce::jmin (d, (float) viDL[c].n - 4.0f)); }
            }
            // ===== HARMONIZER
            if (hzOn && hzMix > 0.001f)
            {
                const float m = 0.5f * (x[0] + x[1]);
                const float h1 = hzSh[0][0].run (m, hzR1, 0.04f * (float) fs), h2 = hzSh[1][0].run (m, hzR2, 0.047f * (float) fs);
                x[0] += (h1 * 0.85f + h2 * 0.45f) * hzMix; x[1] += (h2 * 0.85f + h1 * 0.45f) * hzMix;
            }
            // ===== DOUBLER (dos tomas: corrida y desafinada, abiertas L/R)
            if (dbOn && dbAmt > 0.001f)
            {
                float d[2];
                for (int c = 0; c < 2; ++c) { dbDL[c].push (x[c]); d[c] = dbDL[c].read (dbTime * (c ? 1.27f : 1.0f)); }
                const float l = dbSh[0].run (d[0], dbRatio, 0.031f * (float) fs), r = dbSh[1].run (d[1], 1.0f / dbRatio, 0.029f * (float) fs);
                x[0] += l * dbAmt * 0.9f; x[1] += r * dbAmt * 0.9f;
            }
            // ===== MICRO PITCH
            if (mpOn)
            {
                const float l = mpSh[0].run (x[0], mpRl, 0.03f * (float) fs), r = mpSh[1].run (x[1], mpRr, 0.033f * (float) fs);
                x[0] = x[0] * 0.6f + l * 0.6f; x[1] = x[1] * 0.6f + r * 0.6f;
            }
            // ===== RING MOD
            if (rmOn && rmMix > 0.001f)
            {
                rmPh += twoPi * rmFreq / (float) fs; if (rmPh > twoPi) rmPh -= twoPi;
                const float m = std::sin (rmPh);
                for (auto& v : x) v += (v * m * 1.3f - v) * rmMix;
            }
            // ===== CHORUS
            if (chOn && chMix > 0.001f)
            {
                chPh += twoPi * chRate / (float) fs; if (chPh > twoPi) chPh -= twoPi;
                for (int c = 0; c < 2; ++c) chDL[c].push (x[c]);
                float acc[2] = { 0, 0 };
                for (int v = 0; v < voices; ++v)
                {
                    const float off = twoPi * (float) v / (float) juce::jmax (1, voices) + (v & 1 ? 0.7f : 0.0f);
                    const float d = (0.007f + 0.0025f * v + chDepth * 0.006f * (1.0f + std::sin (chPh * (1.0f + 0.07f * v) + off))) * (float) fs;
                    const int side = voices == 1 ? 2 : (v & 1);
                    if (side == 2) { acc[0] += chDL[0].read (d); acc[1] += chDL[1].read (d); }
                    else acc[side] += chDL[side].read (d) * 1.4f;
                }
                const float g = 1.0f / std::sqrt ((float) juce::jmax (1, voices));
                for (int c = 0; c < 2; ++c) x[c] = x[c] * (1.0f - 0.45f * chMix) + acc[c] * g * chMix;
            }
            // ===== FLANGER
            if (flOn && flMix > 0.001f)
            {
                flPh += flRate / (float) fs; if (flPh >= 1.0f) flPh -= 1.0f;
                for (int c = 0; c < 2; ++c)
                {
                    float ph = flPh + (c ? 0.25f : 0.0f); if (ph >= 1.0f) ph -= 1.0f;
                    const float tri = 1.0f - 4.0f * std::abs (ph - 0.5f);
                    const float d = (0.0003f + flDepth * 0.0055f * (0.5f + 0.5f * tri)) * (float) fs;
                    flDL[c].push (x[c] + std::tanh (flFbState[c] * flFb));
                    const float y = flDL[c].read (d);
                    flFbState[c] = y;
                    x[c] = x[c] * (1.0f - 0.5f * flMix) + y * flMix * 0.75f;
                }
            }
            // ===== PHASER
            if (phOn && phMix > 0.001f)
            {
                phPh += phRate / (float) fs; if (phPh >= 1.0f) phPh -= 1.0f;
                for (int c = 0; c < 2; ++c)
                {
                    const float l = 0.5f + 0.5f * std::sin (twoPi * (phPh + (c ? 0.18f : 0.0f)));
                    const float f = 180.0f * std::pow (2.0f, l * phDepth * 5.2f);
                    const float t = std::tan (juce::MathConstants<float>::pi * juce::jmin (f, (float) fs * 0.45f) / (float) fs);
                    const float a = (t - 1.0f) / (t + 1.0f);
                    float y = x[c] + phFbState[c] * phFb;
                    for (int k = 0; k < stages; ++k) { const float o = a * y + apZ[c][k]; apZ[c][k] = y - a * o; y = o; }
                    phFbState[c] = std::tanh (y);
                    x[c] = x[c] * (1.0f - 0.5f * phMix) + y * phMix * 0.7f + x[c] * 0.3f * phMix;
                }
            }
            // ===== ENSEMBLE (dos LFO: lento + rapido, como un ensemble de cuerdas)
            if (enOn && enMix > 0.001f)
            {
                enPh += twoPi * 0.63f / (float) fs; enPh2 += twoPi * 5.7f / (float) fs;
                if (enPh > twoPi) enPh -= twoPi; if (enPh2 > twoPi) enPh2 -= twoPi;
                for (int c = 0; c < 2; ++c) enDL[c].push (x[c]);
                float acc[2] = { 0, 0 };
                for (int v = 0; v < enVoices; ++v)
                {
                    const float off = twoPi * (float) v / (float) enVoices;
                    const float d = (0.009f + 0.0015f * v + enDet * (0.0045f * std::sin (enPh + off) + 0.0006f * std::sin (enPh2 + off * 1.7f) + 0.0046f)) * (float) fs;
                    const float pan = enVoices > 1 ? ((float) v / (float) (enVoices - 1) * 2.0f - 1.0f) * enW : 0.0f;
                    const float m = 0.5f * (enDL[0].read (d) + enDL[1].read (d));
                    acc[0] += m * (1.0f - pan) * 0.7f; acc[1] += m * (1.0f + pan) * 0.7f;
                }
                const float g = 1.0f / std::sqrt ((float) enVoices);
                for (int c = 0; c < 2; ++c) x[c] = x[c] * (1.0f - 0.5f * enMix) + acc[c] * g * enMix;
            }
            // ===== ROTARY (bocina + tambor, doppler, AM y paneo)
            if (roOn && roMix > 0.001f)
            {
                roSpeedNow += (roTarget - roSpeedNow) * 0.00004f;
                roPhH += twoPi * roSpeedNow / (float) fs; roPhD += twoPi * roSpeedNow * 0.83f / (float) fs;
                if (roPhH > twoPi) roPhH -= twoPi; if (roPhD > twoPi) roPhD -= twoPi;
                const float m = 0.5f * (x[0] + x[1]);
                roLp[0] = m + roC * (roLp[0] - m);
                const float lo = roLp[0], hi = m - lo;
                roDL[0].push (hi); roDL[1].push (lo);
                const float sh = std::sin (roPhH), sd = std::sin (roPhD);
                const float h = roDL[0].read ((0.001f + 0.0006f * roDepth * (1.0f + sh)) * (float) fs) * (1.0f - 0.35f * roDepth * (0.5f + 0.5f * std::cos (roPhH)));
                const float d = roDL[1].read ((0.001f + 0.0004f * roDepth * (1.0f + sd)) * (float) fs) * (1.0f - 0.2f * roDepth * (0.5f + 0.5f * std::cos (roPhD)));
                const float l = h * (0.5f + 0.5f * sh * roDepth) + d * (0.5f + 0.4f * sd * roDepth);
                const float r = h * (0.5f - 0.5f * sh * roDepth) + d * (0.5f - 0.4f * sd * roDepth);
                x[0] += (l * 1.4f - x[0]) * roMix; x[1] += (r * 1.4f - x[1]) * roMix;
            }
            // ===== VOX DIMENSION (dos retardos cortos en contrafase, cruzados)
            if (vdOn)
            {
                vdPh += twoPi * (0.18f + 0.3f * vdSize) / (float) fs; if (vdPh > twoPi) vdPh -= twoPi;
                for (int c = 0; c < 2; ++c) vdDL[c].push (x[c]);
                const float base = (0.004f + 0.012f * vdSize) * (float) fs, dep = (0.0008f + 0.0018f * vdSize) * (float) fs;
                const float a = vdDL[0].read (base + dep * std::sin (vdPh)), b = vdDL[1].read (base * 1.13f + dep * std::sin (vdPh + juce::MathConstants<float>::pi));
                x[0] += (a * (1.0f - vdSpread * 0.5f) - b * vdSpread * 0.6f) * 0.5f;
                x[1] += (b * (1.0f - vdSpread * 0.5f) - a * vdSpread * 0.6f) * 0.5f;
            }
            // ===== TREMOLO
            if (trOn)
            {
                trPh += twoPi * trRate / (float) fs; if (trPh > twoPi) trPh -= twoPi;
                const float gl = 1.0f - trDepth * (0.5f + 0.5f * std::sin (trPh));
                const float gr = 1.0f - trDepth * (0.5f + 0.5f * std::sin (trPh + juce::MathConstants<float>::pi * trSt));
                x[0] *= gl; x[1] *= gr;
            }
            // ===== TONE / DRIVE / COLOR
            for (int c = 0; c < 2; ++c)
            {
                toneLp[c] = x[c] + toneC * (toneLp[c] - x[c]);
                float v = toneLp[c] * tLo + (x[c] - toneLp[c]) * tHi;
                if (drive > 0.001f) v = std::tanh (v * drvG) * drvMake;
                if (color < -0.001f)
                {
                    colLp[c] = v + colLpC * (colLp[c] - v);
                    v = colLp[c] + (-color) * 0.25f * dc[c].process (colLp[c] * colLp[c]);
                }
                else if (color > 0.001f)
                {
                    colHp[c] = v + colHpC * (colHp[c] - v);
                    const float hi = v - colHp[c];
                    v += std::tanh (hi * 4.0f) * color * 0.35f;
                }
                x[c] = v;
            }
            // ===== STEREO WIDTH
            {
                const float m = 0.5f * (x[0] + x[1]), sd = 0.5f * (x[0] - x[1]) * width;
                x[0] = m + sd; x[1] = m - sd;
            }
            // ===== DRY / WET + limitador suave
            for (int c = 0; c < 2; ++c)
            {
                float y = (dryAl[c] * (1.0f - mix) + x[c] * mix) * outG;
                if (! std::isfinite (y)) y = 0;
                const float a = std::abs (y);
                if (a > 0.9f) y = (y < 0 ? -1.0f : 1.0f) * (0.9f + 0.1f * std::tanh ((a - 0.9f) / 0.1f));
                x[c] = y;
            }
            ch[0][s] = x[0]; if (nch > 1) ch[1][s] = x[1];
            outPkL = juce::jmax (outPkL, std::abs (x[0])); outPkR = juce::jmax (outPkR, std::abs (x[1]));
            if ((s & 3) == 0) { const int w = scopeW.load(); scope[(size_t) w] = 0.5f * (x[0] + x[1]); scopeW.store ((w + 1) % scopeN); }
            clock += 1.0;
        }
    }
    lfoPhaseView[0].store (chPh / twoPi); lfoPhaseView[1].store (flPh); lfoPhaseView[2].store (phPh); lfoPhaseView[3].store (enPh / twoPi);
    mOutL.pushMax (gainToDb (outPkL)); mOutR.pushMax (gainToDb (outPkR));
}

juce::AudioProcessorEditor* VoxModProcessor::createEditor() { return new VoxModEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new VoxModProcessor(); }

#include "Presets.h"
