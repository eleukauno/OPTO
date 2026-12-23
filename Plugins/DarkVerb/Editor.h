#pragma once
#include "ZFEditor.h"
#include "Processor.h"

// pantalla: algoritmo grande + curva de caida (graves / agudos) + actividad de la cola
class DarkVerbDisplay : public juce::Component
{
public:
    explicit DarkVerbDisplay (DarkVerbProcessor& p) : proc (p) {}
    void paint (juce::Graphics& g) override
    {
        using namespace zfc;
        auto r = getLocalBounds().toFloat();
        g.setColour (panel); g.fillRoundedRectangle (r, 10);
        g.setColour (line); g.drawRoundedRectangle (r.reduced (0.5f), 10, 1);
        auto in = r.reduced (18, 12);
        auto left = in.removeFromLeft (in.getWidth() * 0.28f);
        const int type = proc.idx ("type");
        g.setColour (text); g.setFont (font (left.getHeight() * 0.34f, true, 0.04f));
        g.drawFittedText (DarkVerbProcessor::typeNames()[type], left.removeFromTop (left.getHeight() * 0.6f).toNearestInt(), juce::Justification::centredLeft, 1);
        g.setColour (dim); g.setFont (font (13.0f, true, 0.08f));
        juce::String info = juce::String (proc.val ("decay"), 1) + " s   " + juce::String ((int) proc.val ("predelay")) + " ms PRE";
        if (proc.on ("freeze")) info = "FREEZE";
        g.drawFittedText (info, left.toNearestInt(), juce::Justification::centredLeft, 2);
        // curva de caida
        auto gr = in.reduced (10, 4);
        g.setColour (line); for (int k = 1; k < 4; ++k) g.drawHorizontalLine ((int) (gr.getY() + gr.getHeight() * k / 4), gr.getX(), gr.getRight());
        const float decay = juce::jmax (0.1f, proc.val ("decay")), bass = proc.val ("bass");
        const float span = juce::jlimit (1.0f, 30.0f, decay * 1.4f), pre = proc.val ("predelay") * 0.001f;
        const float dark = proc.val ("dark") * 0.01f;
        auto curve = [&] (float rt, juce::Colour c)
        {
            juce::Path p; bool first = true;
            for (int i = 0; i <= 200; ++i)
            {
                const float t = span * i / 200.0f;
                float db = t < pre ? -60.0f : -60.0f * (t - pre) / rt;
                if (proc.on ("freeze")) db = t < pre ? -60.0f : -3.0f;
                const float y = gr.getY() + gr.getHeight() * juce::jlimit (0.0f, 1.0f, -db / 60.0f);
                const float x = gr.getX() + gr.getWidth() * i / 200.0f;
                if (first) { p.startNewSubPath (x, y); first = false; } else p.lineTo (x, y);
            }
            g.setColour (c); g.strokePath (p, juce::PathStrokeType (2.0f));
        };
        curve (decay * bass, dim);
        curve (decay * (1.0f - 0.6f * dark), accent);
        const float lv = juce::jlimit (0.0f, 1.0f, proc.wetLevel.load() * 1.5f);
        g.setColour (accent.withAlpha (0.25f + 0.6f * lv));
        g.fillRect (juce::Rectangle<float> (gr.getRight() + 4, gr.getBottom() - gr.getHeight() * lv, 5, gr.getHeight() * lv));
    }
private:
    DarkVerbProcessor& proc;
};

class DarkVerbEditor : public zf::EditorBase
{
public:
    explicit DarkVerbEditor (DarkVerbProcessor& p)
        : EditorBase (p, "DARKVERB", "character reverb",
            {
                { { "Space", { "type", "predelay", "size", "decay", "freeze" }, 4.4f, {}, "accent" },
                  { "Shape", { "diffuse", "early", "bloom", "gate" }, 3.4f, {}, "black" } },
                { { "Color", { "dark", "lowcut", "bass", "mod", "modRate" }, 4.4f },
                  { "Character", { "shimmer", "shPitch", "lofi", "drive" }, 3.4f, {}, "black" } },
                { { "Dynamics", { "duck", "width" }, 2.0f },
                  { "Output", { "mix", "output" }, 2.0f, { "output" }, "accent" } }
            }, 1300, 940, 0.24f),
          display (p)
    {
        setDisplay (&display);
    }
    void tick() override { display.repaint(); }
private:
    DarkVerbDisplay display;
};
