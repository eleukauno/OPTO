#pragma once
#include "ZFEditor.h"
#include "Processor.h"

// Pantalla: una nebulosa animada. Las estrellas de fondo titilan con el color (wobble, ruido...),
// cada grano es un punto (izquierda/derecha = paneo, altura = pitch, brillo = vida del grano),
// y los eventos del glitch encienden un destello con su nombre.
class NebulaDisplay : public juce::Component
{
public:
    explicit NebulaDisplay (NebulaProcessor& p) : proc (p)
    {
        juce::Random r (99);
        for (auto& s : stars) s = { r.nextFloat(), r.nextFloat(), 0.4f + r.nextFloat() * 1.4f, r.nextFloat() * 6.28f };
    }

    void push()
    {
        t += 1.0f / 30.0f;
        flash = juce::jmax (proc.glitchFlash.exchange (0.0f), flash * 0.86f);
        const int ev = proc.glitchEvent.load();
        if (ev >= 0) lastEvent = ev;
        energy += (proc.colorEnergy.load() - energy) * 0.2f;
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        using namespace zfc;
        auto r = getLocalBounds().toFloat();
        // fondo: degradado violeta -> azul
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff1a0f4a), r.getX(), r.getY(),
                                                 juce::Colour (0xff071a4a), r.getRight(), r.getBottom(), false));
        g.fillRoundedRectangle (r, 10.0f);
        // nubes de la nebulosa
        auto cloud = [&] (float cx, float cy, float rad, juce::Colour col)
        {
            g.setGradientFill (juce::ColourGradient (col, cx, cy, col.withAlpha (0.0f), cx + rad, cy, true));
            g.fillEllipse (cx - rad, cy - rad * 0.6f, rad * 2, rad * 1.2f);
        };
        const float e = juce::jlimit (0.0f, 1.0f, energy / 3.0f);
        cloud (r.getX() + r.getWidth() * (0.30f + 0.03f * std::sin (t * 0.3f)), r.getCentreY(), r.getWidth() * 0.32f, juce::Colour (0xff8f6bff).withAlpha (0.22f + 0.2f * e));
        cloud (r.getX() + r.getWidth() * (0.68f + 0.03f * std::cos (t * 0.25f)), r.getCentreY() + 10, r.getWidth() * 0.30f, juce::Colour (0xff4f7dff).withAlpha (0.22f + 0.2f * e));
        cloud (r.getCentreX(), r.getCentreY(), r.getWidth() * 0.18f, juce::Colour (0xffd0b8ff).withAlpha (0.08f + 0.25f * flash));

        // estrellas (titilan mas con mas color)
        for (auto& s : stars)
        {
            const float tw = 0.5f + 0.5f * std::sin (t * (1.0f + 3.0f * e) + s.ph);
            g.setColour (juce::Colours::white.withAlpha (0.15f + 0.6f * tw));
            const float x = r.getX() + s.x * r.getWidth(), y = r.getY() + s.y * r.getHeight();
            g.fillEllipse (x - s.size * 0.5f, y - s.size * 0.5f, s.size, s.size);
        }

        // granos
        auto plot = r.reduced (24, 20);
        for (const auto& gv : proc.grainView)
        {
            if (gv.pos < 0) continue;
            const float x = plot.getCentreX() + gv.pan * plot.getWidth() * 0.42f;
            const float y = plot.getCentreY() - juce::jlimit (-24.0f, 24.0f, gv.pitch) / 24.0f * plot.getHeight() * 0.45f;
            const float a = std::sin (juce::MathConstants<float>::pi * gv.life);
            const float rad = 3.0f + 5.0f * a;
            g.setColour (juce::Colour (0xff7fb2ff).withAlpha (0.25f * a));
            g.fillEllipse (x - rad * 2.2f, y - rad * 2.2f, rad * 4.4f, rad * 4.4f);
            g.setColour (juce::Colours::white.withAlpha (0.35f + 0.65f * a));
            g.fillEllipse (x - rad * 0.5f, y - rad * 0.5f, rad, rad);
        }

        // destello del glitch
        if (flash > 0.02f && lastEvent >= 0)
        {
            const char* names[4] = { "STUTTER", "REVERSE", "GATE", "TAPE STOP" };
            g.setColour (juce::Colours::white.withAlpha (flash));
            g.setFont (font (28.0f, true, 0.35f));
            g.drawText (names[lastEvent], r, juce::Justification::centred);
        }

        // titulo y estado
        g.setColour (text.withAlpha (0.8f)); g.setFont (font (9.5f, true, 0.4f));
        auto top = r.reduced (16, 12).removeFromTop (14);
        g.drawText ("NEBULA", top, juce::Justification::centredLeft);
        juce::String st;
        if (proc.on ("glOn")) st << "GLITCH " << proc.apvts.getParameter ("glDiv")->getCurrentValueAsText() << "   ";
        if (proc.on ("grOn")) st << "GRAIN " << juce::String ((int) proc.val ("grSize")) << " ms   ";
        if (proc.on ("ecOn")) st << "ECHO   ";
        if (proc.on ("lpOn")) st << "LOOP   ";
        if (proc.on ("rsOn")) st << "RES   ";
        if (proc.on ("sqOn")) st << "MOTION   ";
        st << "CHAOS " << juce::String ((int) proc.val ("chaos")) << "%";
        g.drawText (st, top, juce::Justification::centredRight);

        g.setColour (line.withAlpha (0.8f));
        g.drawRoundedRectangle (r.reduced (0.5f), 10.0f, 1.0f);
    }

private:
    NebulaProcessor& proc;
    struct Star { float x, y, size, ph; };
    std::array<Star, 90> stars {};
    float t = 0, flash = 0, energy = 0;
    int lastEvent = -1;
};

class NebulaEditor : public zf::EditorBase
{
public:
    explicit NebulaEditor (NebulaProcessor& p)
        : EditorBase (p, "NEBULA", "glitch / grain / echo / loop / texture",
            {
                { { "Glitch", { "glProb", "glStut", "glRev", "glGate", "glStop", "glRepeat", "glMix", "glDiv", "glOn" }, 3.4f },
                  { "Grain", { "grSize", "grDens", "grPitch", "grRand", "grScat", "grRev", "grFb", "grSpread", "grMix", "grOn" }, 3.6f } },
                { { "Color", { "wobble", "bits", "downs", "dist", "magnetic", "noise", "crackle", "distType" }, 3.6f },
                  { "Filter", { "fCut", "fRes", "fLfoRate", "fLfoAmt", "fType" }, 2.0f },
                  { "Salida", { "space", "spSize", "chaos", "width", "mix", "output" }, 2.4f, { "output" } } }
            }, 1400, 900, 0.26f),
          proc (p), display (p)
    {
        setDisplay (&display);
        setFirstPageName ("GLITCH / GRAIN / COLOR");
        addPage ("ECHO / LOOP", {
            { { "Echo", { "ecDiv", "ecFb", "ecPitch", "ecPP", "ecTone", "ecWarp", "ecMix", "ecOn" }, 4.0f, { "ecPitch", "ecTone" }, "accent" } },
            { { "Loop / Beat Repeat", { "lpDiv", "lpProb", "lpRep", "lpPitch", "lpDecay", "lpFilt", "lpMix", "lpOn" }, 4.0f, { "lpPitch" } } } });
        addPage ("TEXTURE / MOTION", {
            { { "Resonator", { "rsKey", "rsChord", "rsOct", "rsDecay", "rsBright", "rsMix", "rsOn" }, 3.6f, {}, "accent" },
              { "Ring", { "rgFreq", "rgMix" }, 1.2f } },
            { { "Motion Sequencer", { "sqPat", "sqDiv", "sqTgt", "sqDepth", "sqSmooth", "sqOn" }, 4.0f } } });
        for (auto* m : { &mIn, &mOut }) content.addAndMakeVisible (m);
    }

    void tick() override
    {
        display.push();
        mIn.push (proc.mIn.take());
        mOut.push (proc.mOut.take());
        auto dimIf = [this] (std::initializer_list<const char*> ids, bool a)
        { for (auto* id : ids) if (auto* c = control (id)) c->setAlpha (a ? 1.0f : 0.45f); };
        dimIf ({ "glProb", "glStut", "glRev", "glGate", "glStop", "glRepeat", "glMix", "glDiv" }, proc.on ("glOn"));
        dimIf ({ "grSize", "grDens", "grPitch", "grRand", "grScat", "grRev", "grFb", "grSpread", "grMix" }, proc.on ("grOn"));
        dimIf ({ "fCut", "fRes", "fLfoRate", "fLfoAmt" }, proc.idx ("fType") > 0);
        dimIf ({ "ecDiv", "ecFb", "ecPitch", "ecPP", "ecTone", "ecWarp", "ecMix" }, proc.on ("ecOn"));
        dimIf ({ "lpDiv", "lpProb", "lpRep", "lpPitch", "lpDecay", "lpFilt", "lpMix" }, proc.on ("lpOn"));
        dimIf ({ "rsKey", "rsChord", "rsOct", "rsDecay", "rsBright", "rsMix" }, proc.on ("rsOn"));
        dimIf ({ "sqPat", "sqDiv", "sqTgt", "sqDepth", "sqSmooth" }, proc.on ("sqOn"));
    }

    void layoutContent() override
    {
        EditorBase::layoutContent();
        auto d = display.getBounds();
        auto m = d.removeFromRight (70);
        display.setBounds (d.withTrimmedRight (8));
        mIn.setBounds (m.removeFromLeft (35).reduced (2, 6));
        mOut.setBounds (m.reduced (2, 6));
    }

private:
    NebulaProcessor& proc;
    NebulaDisplay display;
    zf::Meter mIn { "IN" }, mOut { "OUT" };
};
