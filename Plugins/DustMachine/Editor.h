#pragma once
#include "ZFEditor.h"
#include "Processor.h"

// Pantalla estilo sampler de los 90: display con osciloscopio escalonado, lectura de los motores,
// estado del buffer de resampleo y del motion, y los botones RANDOMIZE / EXPORT WAV.
class DustScreen : public juce::Component
{
public:
    explicit DustScreen (DustMachineProcessor& p) : proc (p)
    {
        for (auto* b : { &randomB, &exportB }) { addAndMakeVisible (*b); }
        randomB.setButtonText ("RANDOMIZE");
        exportB.setButtonText ("EXPORT WAV");
        randomB.setTooltip ("Genera un ajuste aleatorio musical (intensidad en la pestana MOTION)");
        exportB.setTooltip ("Guarda el buffer de resampleo como WAV en Documentos/zerofive/DustMachine");
        randomB.onClick = [this] { if (onRandom) onRandom(); };
        exportB.onClick = [this] { exportWav(); };
    }

    std::function<void()> onRandom;
    juce::String status;
    int statusTicks = 0;

    void push()
    {
        flash = juce::jmax (proc.pfFlash.exchange (0.0f), flash * 0.85f);
        if (proc.pfEvent.load() >= 0) lastEv = proc.pfEvent.load();
        if (statusTicks > 0 && --statusTicks == 0) status.clear();
        repaint();
    }

    void resized() override
    {
        auto r = getLocalBounds().reduced (12);
        auto btn = r.removeFromRight (140);
        randomB.setBounds (btn.removeFromTop (34));
        btn.removeFromTop (8);
        exportB.setBounds (btn.removeFromTop (34));
    }

    void paint (juce::Graphics& g) override
    {
        using namespace zfc;
        auto r = getLocalBounds().toFloat();
        g.setColour (panel); g.fillRoundedRectangle (r, 8.0f);
        g.setColour (line); g.drawRoundedRectangle (r.reduced (0.5f), 8.0f, 1.0f);
        // tornillos de rack
        for (auto pt : { r.getTopLeft() + juce::Point<float> (10, 10), r.getTopRight() + juce::Point<float> (-10, 10),
                         r.getBottomLeft() + juce::Point<float> (10, -10), r.getBottomRight() + juce::Point<float> (-10, -10) })
        {
            g.setColour (lineHi); g.fillEllipse (pt.x - 4, pt.y - 4, 8, 8);
            g.setColour (bg); g.drawLine (pt.x - 2.5f, pt.y, pt.x + 2.5f, pt.y, 1.2f);
        }

        auto area = r.reduced (24, 14);
        area.removeFromRight (150);
        auto lcd = area.removeFromLeft (area.getWidth() * 0.62f);
        auto info = area.reduced (14, 0);

        // ---- display LCD (azul oscuro con texto claro)
        g.setColour (juce::Colour (0xff0b1520)); g.fillRoundedRectangle (lcd, 5.0f);
        g.setColour (juce::Colour (0xff2b3a4c)); g.drawRoundedRectangle (lcd, 5.0f, 1.5f);
        auto sc = lcd.reduced (12, 10);
        auto top = sc.removeFromTop (16);
        g.setFont (mono (11.0f)); g.setColour (juce::Colour (0xffbcd3e8));
        const bool expm = proc.idx ("mode") == 1;
        g.drawText (expm ? "MODE 02  EXPERIMENTAL" : "MODE 01  DEGRADATION", top, juce::Justification::centredLeft);
        g.setColour (accent);
        g.drawText (proc.currentName.toUpperCase(), top, juce::Justification::centredRight);

        // osciloscopio con escalones
        const int N = (int) proc.scope.size(), w0 = proc.scopeW.load();
        juce::Path p;
        for (int i = 0; i < N; ++i)
        {
            const float v = proc.scope[(size_t) ((w0 + i) % N)];
            const float px = sc.getX() + sc.getWidth() * (float) i / (N - 1);
            const float py = sc.getCentreY() - juce::jlimit (-1.0f, 1.0f, v) * sc.getHeight() * 0.42f;
            if (i == 0) p.startNewSubPath (px, py); else { p.lineTo (px, p.getCurrentPosition().y); p.lineTo (px, py); }
        }
        g.setColour (juce::Colour (0xff1d3045)); g.drawHorizontalLine ((int) sc.getCentreY(), sc.getX(), sc.getRight());
        g.setColour (juce::Colour (0xff9fd0ff)); g.strokePath (p, juce::PathStrokeType (1.3f));

        if (flash > 0.03f && lastEv >= 0)
        {
            g.setColour (accent.withAlpha (flash));
            g.setFont (font (22.0f, true, 0.3f));
            g.drawText (DustMachineProcessor::pfModes[lastEv], sc, juce::Justification::centred);
        }

        // ---- lectura de motores y estados
        auto line1 = [&] (const juce::String& k, const juce::String& v, bool on)
        {
            auto rr = info.removeFromTop (18);
            g.setColour (on ? dim : faint); g.setFont (font (9.0f, true, 0.25f));
            g.drawText (k, rr, juce::Justification::centredLeft);
            g.setColour (on ? text : faint); g.setFont (mono (11.0f));
            g.drawText (on ? v : juce::String ("OFF"), rr, juce::Justification::centredRight);
        };
        auto eng = [&] (const char* e)
        {
            const juce::String P (e);
            return juce::String (proc.val (P + "Bits"), 1) + "b " + juce::String (proc.val (P + "Rate") / 1000.0f, 1) + "k "
                 + DustMachineProcessor::dacNames[proc.idx (P + "Dac")];
        };
        line1 ("ENGINE A", eng ("a"), proc.on ("aOn"));
        line1 ("ENGINE B", eng ("b"), proc.on ("bOn"));
        line1 ("ROUTING", proc.apvts.getParameter ("route")->getCurrentValueAsText() + "  x" + juce::String ((int) proc.val ("gens")), true);
        line1 ("NOISE", proc.on ("noiseKill") ? juce::String ("MUTE") : juce::String ((int) proc.val ("noiseMaster")) + " %", true);
        line1 ("PERFORM", DustMachineProcessor::pfModes[proc.idx ("pfMode")] + " " + DustMachineProcessor::divisions[proc.idx ("pfDiv")], proc.on ("pfOn") && expm);
        info.removeFromTop (6);
        // buffer de resampleo
        g.setColour (dim); g.setFont (font (9.0f, true, 0.25f));
        auto bl = info.removeFromTop (14);
        g.drawText ("RESAMPLE BUFFER", bl, juce::Justification::centredLeft);
        g.setColour (proc.resRecording.load() ? accent : text); g.setFont (mono (10.0f));
        g.drawText (proc.resRecording.load() ? "REC" : (proc.resHasCapture.load() ? "READY" : "EMPTY"), bl, juce::Justification::centredRight);
        auto bar = info.removeFromTop (8);
        g.setColour (bg); g.fillRoundedRectangle (bar, 3.0f);
        g.setColour (accent);
        g.fillRoundedRectangle (bar.withWidth (bar.getWidth() * (proc.resRecording.load() ? proc.resFill.load() : (proc.resHasCapture.load() ? 1.0f : 0.0f))), 3.0f);
        info.removeFromTop (8);
        // motion
        g.setColour (dim); g.setFont (font (9.0f, true, 0.25f));
        auto ml = info.removeFromTop (14);
        g.drawText ("MOTION", ml, juce::Justification::centredLeft);
        g.setColour (proc.on ("mtRec") ? accent : text); g.setFont (mono (10.0f));
        g.drawText (proc.on ("mtRec") ? "REC" : (proc.on ("mtPlay") && proc.motionHas.load() ? "PLAY" : "-"), ml, juce::Justification::centredRight);
        auto mb = info.removeFromTop (8);
        g.setColour (bg); g.fillRoundedRectangle (mb, 3.0f);
        g.setColour (text); g.fillRect (mb.getX() + mb.getWidth() * proc.motionPos.load() - 1, mb.getY(), 2.0f, mb.getHeight());
        if (status.isNotEmpty())
        {
            info.removeFromTop (6);
            g.setColour (accent); g.setFont (font (9.5f, true, 0.1f));
            g.drawFittedText (status, info.removeFromTop (28).toNearestInt(), juce::Justification::centredLeft, 2);
        }
    }

private:
    DustMachineProcessor& proc;
    juce::TextButton randomB, exportB;
    float flash = 0; int lastEv = -1;

    void exportWav()
    {
        const int len = proc.resLen.load();
        if (len <= 0 || proc.resRecording.load()) { status = "Primero graba algo con RESAMPLE"; statusTicks = 90; return; }
        auto dir = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("zerofive").getChildFile ("DustMachine");
        dir.createDirectory();
        auto file = dir.getNonexistentChildFile ("DustMachine " + juce::Time::getCurrentTime().formatted ("%Y-%m-%d %H-%M-%S"), ".wav");
        juce::AudioBuffer<float> copy (2, len);
        for (int c = 0; c < 2; ++c) copy.copyFrom (c, 0, proc.resBuf, c, 0, len);
        juce::WavAudioFormat wav;
        std::unique_ptr<juce::FileOutputStream> out (file.createOutputStream());
        if (out != nullptr)
            if (std::unique_ptr<juce::AudioFormatWriter> w { wav.createWriterFor (out.get(), proc.getSampleRate() > 0 ? proc.getSampleRate() : 48000.0, 2, 24, {}, 0) })
            {
                out.release();
                w->writeFromAudioSampleBuffer (copy, 0, len);
                status = "Guardado: " + file.getFileName();
                statusTicks = 150;
                return;
            }
        status = "No se pudo guardar el WAV"; statusTicks = 90;
    }
};

class DustMachineEditor : public zf::EditorBase
{
public:
    explicit DustMachineEditor (DustMachineProcessor& p)
        : EditorBase (p, "DUSTMACHINE", "dual sampler degradation system",
            {
                { { "Engine A", { "aBits", "aRate", "aAlias", "aJit", "aQuant", "aNoise", "aDac", "aOn" }, 3.0f },
                  { "Engine B", { "bBits", "bRate", "bAlias", "bJit", "bQuant", "bNoise", "bDac", "bOn" }, 3.0f } },
                { { "Dual Engine", { "aMix", "bMix", "balance", "gens", "dIn", "dOut", "route" }, 3.0f, { "balance", "dOut" } },
                  { "Analog Dust", { "drive", "sat", "wow", "flutter", "hiss", "crackle", "tapeComp", "lowF", "highF", "stDeg" }, 3.6f, { "lowF", "highF" } },
                  { "Noise", { "noiseMaster", "noiseKill" }, 0.8f, {}, "accent" } }
            }, 1500, 980, 0.22f),
          proc (p), screen (p)
    {
        setFirstPageName ("DEGRADATION");
        addPage ("EXPERIMENTAL", {
            { { "Performance FX", { "pfProb", "pfRepLen", "pfGate", "pfPitch", "pfRand", "pfFb", "pfMix", "pfMode", "pfOn" }, 3.4f },
              { "Sample Manipulation", { "grSize", "grDens", "grPos", "grPitch", "grRand", "grRev", "grSpeed", "grMix", "grOn" }, 3.4f } },
            { { "Division", { "pfDiv" }, 1.4f },
              { "Resampling Engine", { "rsMix", "rsBars", "rsRec", "rsPlay", "rsRev", "rsLayer" }, 2.6f },
              { "Mode", { "mode" }, 1.2f } } });
        addPage ("SPACE / MASTER", {
            { { "Space & Movement", { "dlTime", "dlFb", "dlTone", "dlMix", "rvDecay", "rvDiff", "rvMix", "chRate", "chDepth", "chMix", "rsnFreq", "rsnFb", "rsnMix", "width" }, 5.0f } },
            { { "Pre / Post Filter", { "preCut", "preRes", "postCut", "postRes", "preType", "postType" }, 2.4f },
              { "Transient / Stereo", { "trAttack", "trSustain", "mono", "chOff", "lrBal" }, 2.2f, { "trAttack", "trSustain", "lrBal" } },
              { "Master", { "inGain", "outGain", "mix", "drift", "os", "limiter", "bypass" }, 2.6f, { "inGain", "outGain" } } } });
        addPage ("MOTION / MORPH", {
            { { "Motion Recording", { "mtBars", "mtRec", "mtPlay" }, 2.0f },
              { "Preset Morph", { "mpAmt", "mpA", "mpB" }, 3.0f } },
            { { "Intelligent Randomizer", { "rndInt" }, 2.0f },
              { "Mode", { "mode" }, 1.0f } } });

        setDisplay (&screen);
        for (auto* m : { &mIn, &mOut }) content.addAndMakeVisible (m);
        screen.onRandom = [this] { randomize(); };
        lastMorph = { -1.0f, -1, -1 };
    }

    void tick() override
    {
        screen.push();
        mIn.push (proc.mIn.take());
        mOut.push (proc.mOut.take());
        auto dimIf = [this] (std::initializer_list<const char*> ids, bool a)
        { for (auto* id : ids) if (auto* c = control (id)) c->setAlpha (a ? 1.0f : 0.45f); };
        const bool expm = proc.idx ("mode") == 1;
        dimIf ({ "aBits", "aRate", "aAlias", "aJit", "aQuant", "aNoise", "aDac" }, proc.on ("aOn"));
        dimIf ({ "bBits", "bRate", "bAlias", "bJit", "bQuant", "bNoise", "bDac" }, proc.on ("bOn"));
        dimIf ({ "pfProb", "pfRepLen", "pfGate", "pfPitch", "pfRand", "pfFb", "pfMix", "pfMode", "pfDiv" }, proc.on ("pfOn") && expm);
        dimIf ({ "grSize", "grDens", "grPos", "grPitch", "grRand", "grRev", "grSpeed", "grMix" }, proc.on ("grOn") && expm);
        applyMorph();
    }

    void layoutContent() override
    {
        EditorBase::layoutContent();
        auto d = screen.getBounds();
        auto m = d.removeFromRight (70);
        screen.setBounds (d.withTrimmedRight (8));
        mIn.setBounds (m.removeFromLeft (35).reduced (2, 6));
        mOut.setBounds (m.reduced (2, 6));
    }

private:
    DustMachineProcessor& proc;
    DustScreen screen;
    zf::Meter mIn { "IN" }, mOut { "OUT" };
    struct MorphState { float amt; int a, b; } lastMorph;
    juce::Random rnd;

    // ---- PRESET MORPH: interpola todos los parametros entre dos presets de fabrica
    std::map<juce::String, float> presetValues (int i)
    {
        std::map<juce::String, float> v;
        for (auto* pp : proc.getParameters())
            if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (pp))
                v[rp->getParameterID()] = rp->convertFrom0to1 (rp->getDefaultValue());
        if (juce::isPositiveAndBelow (i, (int) proc.factory.size()))
            for (auto& [id, val] : proc.factory[(size_t) i].values) v[id] = val;
        return v;
    }

    void applyMorph()
    {
        const MorphState now { proc.val ("mpAmt"), proc.idx ("mpA"), proc.idx ("mpB") };
        if (std::abs (now.amt - lastMorph.amt) < 0.01f && now.a == lastMorph.a && now.b == lastMorph.b) return;
        const bool first = lastMorph.amt < 0;
        lastMorph = now;
        if (first) return;   // al abrir no pisa el ajuste actual
        const auto A = presetValues (now.a), B = presetValues (now.b);
        const float t = now.amt * 0.01f;
        static const juce::StringArray skip { "mpA", "mpB", "mpAmt", "rndInt", "bypass", "mtRec", "mtPlay", "rsRec", "rsPlay", "noiseMaster", "noiseKill" };
        for (auto* pp : proc.getParameters())
            if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (pp))
            {
                const auto id = rp->getParameterID();
                if (skip.contains (id)) continue;
                const float a = A.at (id), b = B.at (id);
                const bool discrete = dynamic_cast<juce::AudioParameterChoice*> (rp) != nullptr || dynamic_cast<juce::AudioParameterBool*> (rp) != nullptr;
                const float v = discrete ? (t < 0.5f ? a : b) : a + (b - a) * t;
                rp->setValueNotifyingHost (rp->convertTo0to1 (v));
            }
        proc.currentName = "Morph " + juce::String ((int) now.amt) + "%";
    }

    // ---- INTELLIGENT RANDOMIZER: rangos musicales segun la intensidad
    void randomize()
    {
        const int level = proc.idx ("rndInt");   // 0 sutil, 1 medio, 2 extremo
        auto set = [this] (const char* id, float lo, float hi) { proc.setParam (id, lo + (hi - lo) * rnd.nextFloat()); };
        auto pick = [this] (const char* id, int n) { proc.setParam (id, (float) rnd.nextInt (n)); };
        auto coin = [this] (const char* id, float pOn) { proc.setParam (id, rnd.nextFloat() < pOn ? 1.0f : 0.0f); };
        struct R { float bitsLo, bitsHi, rateLo, rateHi, satHi, noiseHi, wowHi, pfProb; };
        static const R ranges[] = { { 12, 16, 22000, 40000, 35, 25, 20, 20 },
                                    { 8, 14, 11000, 32000, 60, 50, 45, 45 },
                                    { 1, 12, 500, 22000, 100, 100, 100, 90 } };
        const R& r = ranges[level];
        set ("aBits", r.bitsLo, r.bitsHi); set ("aRate", r.rateLo, r.rateHi); pick ("aDac", 6);
        set ("aAlias", 10, level == 2 ? 100 : 70); set ("aQuant", 0, level * 40.0f); set ("aJit", 0, level * 30.0f);
        coin ("bOn", level == 0 ? 0.2f : 0.5f);
        set ("bBits", r.bitsLo, r.bitsHi); set ("bRate", r.rateLo, r.rateHi); pick ("bDac", 6); pick ("route", 3);
        proc.setParam ("gens", (float) (1 + rnd.nextInt (level + 1)));
        set ("sat", 0, r.satHi); set ("drive", 0, 4.0f + level * 6.0f);
        set ("wow", 0, r.wowHi); set ("flutter", 0, r.wowHi * 0.8f);
        set ("hiss", 0, r.noiseHi * 0.6f); set ("crackle", 0, r.noiseHi);
        set ("tapeComp", 0, 30.0f + level * 30.0f);
        set ("highF", level == 2 ? -12.0f : -6.0f, 1.0f); set ("lowF", -2, 4);
        proc.setParam ("postType", rnd.nextFloat() < 0.6f ? 1.0f : 0.0f);
        set ("postCut", level == 2 ? 800.0f : 3000.0f, 14000.0f);
        if (proc.idx ("mode") == 1)
        {
            coin ("pfOn", 0.4f + level * 0.25f); pick ("pfMode", 8); pick ("pfDiv", 8);
            set ("pfProb", 10, r.pfProb); set ("pfPitch", level == 2 ? -24.0f : -7.0f, level == 2 ? 12.0f : 0.0f);
            coin ("grOn", 0.2f + level * 0.25f); set ("grRand", 0, 30.0f + level * 35.0f); set ("grMix", 20, 40.0f + level * 25.0f);
        }
        set ("rvMix", 0, 15.0f + level * 15.0f); set ("dlMix", 0, level * 15.0f);
        proc.setParam ("limiter", 1.0f);
        proc.currentName = juce::String ("Random ") + (level == 0 ? "Subtle" : (level == 1 ? "Medium" : "Extreme"));
    }
};
