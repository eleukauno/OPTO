#pragma once
#include "ZFEditor.h"
#include "Processor.h"

// Pantalla: curva de EQ + reduccion del compresor y del gate
class EqCurve : public juce::Component
{
public:
    explicit EqCurve (CleanVocalEqProcessor& p) : proc (p) {}

    void push()
    {
        gc = juce::jmax (proc.grComp.load(), gc * 0.85f);
        gg = juce::jmax (proc.grGate.load(), gg * 0.85f);
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        using namespace zfc;
        auto r = getLocalBounds().toFloat();
        g.setColour (panel); g.fillRoundedRectangle (r, 10.0f);
        g.setColour (line); g.drawRoundedRectangle (r.reduced (0.5f), 10.0f, 1.0f);

        auto grArea = r.removeFromRight (90).reduced (12, 14);
        auto plot = r.reduced (16, 14);
        plot.removeFromLeft (22);
        auto xOf = [&] (double f) { return plot.getX() + plot.getWidth() * (float) (std::log (f / 20.0) / std::log (1000.0)); };
        auto yOf = [&] (double db) { return plot.getCentreY() - plot.getHeight() * 0.5f * (float) (db / 18.0); };

        g.setFont (mono (9.5f));
        for (double f : { 30.0, 50.0, 100.0, 200.0, 500.0, 1000.0, 2000.0, 5000.0, 10000.0, 20000.0 })
        {
            const float x = xOf (f);
            g.setColour (line);
            g.drawVerticalLine ((int) x, plot.getY(), plot.getBottom());
            g.setColour (faint);
            g.drawText (f >= 1000 ? juce::String (f / 1000.0, 0) + "k" : juce::String ((int) f),
                        juce::Rectangle<float> (x - 15, plot.getBottom() - 12, 30, 12), juce::Justification::centred);
        }
        for (int db : { -12, -6, 0, 6, 12 })
        {
            const float y = yOf (db);
            g.setColour (db == 0 ? lineHi : line);
            g.drawHorizontalLine ((int) y, plot.getX(), plot.getRight());
            g.setColour (faint);
            g.drawText ((db > 0 ? "+" : "") + juce::String (db), juce::Rectangle<float> (plot.getX() - 24, y - 6, 22, 12), juce::Justification::centredRight);
        }

        // curva
        const double fs = 48000.0;
        zf::Biquad f[6], hp2, lp2;
        CleanVocalEqProcessor::configure (proc, fs, f, &hp2, &lp2);
        juce::Path curve, fill;
        const int N = (int) plot.getWidth();
        for (int i = 0; i <= N; ++i)
        {
            const double fr = 20.0 * std::pow (1000.0, (double) i / N);
            double mag = hp2.magnitude (fr, fs) * lp2.magnitude (fr, fs);
            for (auto& b : f) mag *= b.magnitude (fr, fs);
            const float y = juce::jlimit (plot.getY(), plot.getBottom(), yOf (20.0 * std::log10 (juce::jmax (1e-6, mag))));
            const float x = plot.getX() + (float) i;
            if (i == 0) { curve.startNewSubPath (x, y); fill.startNewSubPath (x, yOf (0)); }
            curve.lineTo (x, y); fill.lineTo (x, y);
        }
        fill.lineTo (plot.getRight(), yOf (0)); fill.closeSubPath();
        g.setColour (text.withAlpha (0.08f)); g.fillPath (fill);
        g.setColour (text); g.strokePath (curve, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved));

        // puntos de las bandas
        struct Pt { const char* f; const char* g; const char* lab; };
        for (auto pt : { Pt { "lfFreq", "lfGain", "LF" }, Pt { "lmfFreq", "lmfGain", "LMF" },
                         Pt { "hmfFreq", "hmfGain", "HMF" }, Pt { "hfFreq", "hfGain", "HF" } })
        {
            const float x = xOf (proc.val (pt.f)), y = yOf (proc.val (pt.g));
            g.setColour (bg); g.fillEllipse (x - 5, y - 5, 10, 10);
            g.setColour (text); g.drawEllipse (x - 5, y - 5, 10, 10, 1.4f);
            g.setFont (font (8.5f, true, 0.15f));
            g.drawText (pt.lab, juce::Rectangle<float> (x - 16, y - 19, 32, 11), juce::Justification::centred);
        }

        // reduccion de dinamica
        auto col = [&] (juce::Rectangle<float> a, float v, const char* name, bool active)
        {
            auto lab = a.removeFromBottom (14);
            g.setColour (active ? dim : faint);
            g.setFont (font (9.0f, true, 0.2f));
            g.drawText (name, lab, juce::Justification::centred);
            auto bar = a.withSizeKeepingCentre (10, a.getHeight());
            g.setColour (bg); g.fillRoundedRectangle (bar, 2.0f);
            g.setColour (line); g.drawRoundedRectangle (bar, 2.0f, 1.0f);
            g.setColour (text);
            g.fillRect (bar.reduced (2).withHeight ((bar.getHeight() - 4) * juce::jlimit (0.0f, 1.0f, v / 20.0f)));
        };
        auto top = grArea.removeFromTop (14);
        g.setColour (faint); g.setFont (font (8.5f, true, 0.2f));
        g.drawText ("GR", top, juce::Justification::centred);
        col (grArea.removeFromLeft (grArea.getWidth() / 2), gc, "COMP", proc.on ("cOn"));
        col (grArea, gg, "GATE", proc.on ("gOn"));
    }

private:
    CleanVocalEqProcessor& proc;
    float gc = 0, gg = 0;
};

class CleanVocalEqEditor : public zf::EditorBase
{
public:
    explicit CleanVocalEqEditor (CleanVocalEqProcessor& p)
        : EditorBase (p, "CLEANVOCALEQ", "channel eq",
            {
                { { "Filtros", { "hpf", "lpf" }, 0.9f },
                  { "LF", { "lfGain", "lfFreq", "lfBell" }, 1.0f, { "lfGain" } },
                  { "LMF", { "lmfGain", "lmfFreq", "lmfQ" }, 1.35f, { "lmfGain" } },
                  { "HMF", { "hmfGain", "hmfFreq", "hmfQ" }, 1.35f, { "hmfGain" } },
                  { "HF", { "hfGain", "hfFreq", "hfBell" }, 1.0f, { "hfGain" } },
                  { "EQ", { "eqType", "eqOn" }, 0.8f } },
                { { "Compresor", { "cRatio", "cThr", "cRel", "cFast", "cOn" }, 1.6f },
                  { "Gate / Expansor", { "gRange", "gThr", "gRel", "gMode", "gFast", "gOn" }, 1.7f },
                  { "Canal", { "inTrim", "drive", "output", "route", "phase" }, 1.6f, { "inTrim", "output" } } }
            }, 1180, 800, 0.30f),
          proc (p), display (p)
    {
        setDisplay (&display);
        for (auto* m : { &mIn, &mOut }) content.addAndMakeVisible (m);
    }

    void tick() override
    {
        display.push();
        mIn.push (proc.mIn.take());
        mOut.push (proc.mOut.take());
        auto dimIf = [this] (std::initializer_list<const char*> ids, bool active)
        { for (auto* id : ids) if (auto* c = control (id)) c->setAlpha (active ? 1.0f : 0.45f); };
        dimIf ({ "cRatio", "cThr", "cRel", "cFast" }, proc.on ("cOn"));
        dimIf ({ "gRange", "gThr", "gRel", "gMode", "gFast" }, proc.on ("gOn"));
        dimIf ({ "lfGain", "lfFreq", "lfBell", "lmfGain", "lmfFreq", "lmfQ", "hmfGain", "hmfFreq", "hmfQ", "hfGain", "hfFreq", "hfBell", "eqType" }, proc.on ("eqOn"));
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
    CleanVocalEqProcessor& proc;
    EqCurve display;
    zf::Meter mIn { "IN" }, mOut { "OUT" };
};
