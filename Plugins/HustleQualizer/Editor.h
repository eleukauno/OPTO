#pragma once
#include "ZFEditor.h"
#include "Processor.h"

// Pantalla: curva del EQ con el "aura" del color que se esta sumando
class HQCurve : public juce::Component
{
public:
    explicit HQCurve (HustleQualizerProcessor& p) : proc (p) {}

    void paint (juce::Graphics& g) override
    {
        using namespace zfc;
        auto r = getLocalBounds().toFloat();
        g.setColour (panel); g.fillRoundedRectangle (r, 10.0f);
        g.setColour (line); g.drawRoundedRectangle (r.reduced (0.5f), 10.0f, 1.0f);

        auto info = r.removeFromRight (150).reduced (14);
        auto plot = r.reduced (16, 14);
        plot.removeFromLeft (22);
        auto xOf = [&] (double f) { return plot.getX() + plot.getWidth() * (float) (std::log (f / 20.0) / std::log (1000.0)); };
        auto yOf = [&] (double db) { return plot.getCentreY() - plot.getHeight() * 0.5f * (float) (db / 15.0); };

        g.setFont (mono (9.5f));
        for (double f : { 30.0, 100.0, 300.0, 1000.0, 3000.0, 10000.0 })
        {
            g.setColour (line); g.drawVerticalLine ((int) xOf (f), plot.getY(), plot.getBottom());
            g.setColour (faint);
            g.drawText (f >= 1000 ? juce::String (f / 1000.0, 0) + "k" : juce::String ((int) f),
                        juce::Rectangle<float> (xOf (f) - 15, plot.getBottom() - 12, 30, 12), juce::Justification::centred);
        }
        for (int db : { -12, -6, 0, 6, 12 })
        {
            g.setColour (db == 0 ? lineHi : line); g.drawHorizontalLine ((int) yOf (db), plot.getX(), plot.getRight());
            g.setColour (faint);
            g.drawText ((db > 0 ? "+" : "") + juce::String (db), juce::Rectangle<float> (plot.getX() - 24, yOf (db) - 6, 22, 12), juce::Justification::centredRight);
        }

        zf::Biquad f[6];
        const double fs = 48000.0;
        HustleQualizerProcessor::configure (proc, fs, f);
        juce::Path curve, fill;
        const int N = (int) plot.getWidth();
        for (int i = 0; i <= N; ++i)
        {
            const double fr = 20.0 * std::pow (1000.0, (double) i / N);
            double mag = 1.0;
            for (auto& b : f) mag *= b.magnitude (fr, fs);
            const float y = juce::jlimit (plot.getY(), plot.getBottom(), yOf (20.0 * std::log10 (juce::jmax (1e-6, mag))));
            const float x = plot.getX() + (float) i;
            if (i == 0) { curve.startNewSubPath (x, y); fill.startNewSubPath (x, yOf (0)); }
            curve.lineTo (x, y); fill.lineTo (x, y);
        }
        fill.lineTo (plot.getRight(), yOf (0)); fill.closeSubPath();
        // aura de color: mas drive / iron / boost = trazo mas grueso y brillante
        const float colour = juce::jlimit (0.0f, 1.0f, proc.colorNow.load() / 24.0f);
        g.setColour (text.withAlpha (0.10f + 0.12f * colour)); g.fillPath (fill);
        g.setColour (text.withAlpha (0.15f * colour));
        g.strokePath (curve, juce::PathStrokeType (2.0f + 10.0f * colour, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (text);
        g.strokePath (curve, juce::PathStrokeType (2.2f, juce::PathStrokeType::curved));

        // datos
        g.setColour (dim); g.setFont (font (9.5f, true, 0.3f));
        g.drawText ("OP-AMP", info.removeFromTop (16), juce::Justification::centredLeft);
        g.setColour (text); g.setFont (font (20.0f, true, 0.05f));
        g.drawText (proc.apvts.getParameter ("opamp")->getCurrentValueAsText(), info.removeFromTop (26), juce::Justification::centredLeft);
        info.removeFromTop (8);
        auto bar = [&] (const char* name, float v)
        {
            g.setColour (dim); g.setFont (font (9.0f, true, 0.25f));
            g.drawText (name, info.removeFromTop (14), juce::Justification::centredLeft);
            auto b = info.removeFromTop (8);
            g.setColour (bg); g.fillRoundedRectangle (b, 3.0f);
            g.setColour (text); g.fillRoundedRectangle (b.withWidth (b.getWidth() * juce::jlimit (0.0f, 1.0f, v)), 3.0f);
            info.removeFromTop (8);
        };
        bar ("DRIVE", proc.val ("drive") / 24.0f);
        bar ("BOOST COLOR", proc.val ("boostSat") / 100.0f);
        bar ("IRON", proc.val ("iron") / 100.0f);
    }

private:
    HustleQualizerProcessor& proc;
};

class HustleQualizerEditor : public zf::EditorBase
{
public:
    explicit HustleQualizerEditor (HustleQualizerProcessor& p)
        : EditorBase (p, "HUSTLEQUALIZER", "color eq",
            {
                { { "LF", { "lfGain", "lfFreq", "lfPeak" }, 1.0f, { "lfGain" }, "white" },
                  { "LMF", { "lmfGain", "lmfFreq" }, 1.0f, { "lmfGain" }, "white" },
                  { "HMF", { "hmfGain", "hmfFreq" }, 1.0f, { "hmfGain" }, "white" },
                  { "HF", { "hfGain", "hfFreq", "hfPeak" }, 1.0f, { "hfGain" }, "white" } },
                { { "Color", { "drive", "boostSat", "iron", "opamp" }, 2.0f, {}, "black" },
                  { "EQ", { "filter", "stepped", "eqIn" }, 0.8f },
                  { "Salida", { "mix", "output", "autoGain", "os" }, 1.5f, { "output" }, "black" } }
            }, 1080, 800, 0.28f),
          proc (p), display (p)
    {
        setDisplay (&display);
        for (auto* m : { &mIn, &mOut }) content.addAndMakeVisible (m);
    }

    void tick() override
    {
        display.repaint();
        mIn.push (proc.mIn.take());
        mOut.push (proc.mOut.take());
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
    HustleQualizerProcessor& proc;
    HQCurve display;
    zf::Meter mIn { "IN" }, mOut { "OUT" };
};
