#pragma once
#include "ZFEditor.h"
#include "Processor.h"

// pantalla: nota grande, acorde, tonalidad y las 12 barras del cromagrama
class KeysDisplay : public juce::Component
{
public:
    explicit KeysDisplay (DustKeysProcessor& p) : proc (p) {}
    void mouseUp (const juce::MouseEvent& e) override { if (resetArea.contains (e.position)) proc.resetKey.store (true); }
    void paint (juce::Graphics& g) override
    {
        using namespace zfc;
        auto r = getLocalBounds().toFloat();
        g.setColour (panel); g.fillRoundedRectangle (r, 10);
        g.setColour (line); g.drawRoundedRectangle (r.reduced (0.5f), 10, 1);
        auto top = r.removeFromTop (r.getHeight() * 0.58f).reduced (20, 14);
        const int nt = proc.note.load(), cr = proc.chordRoot.load(), ct = proc.chordType.load(), kr = proc.keyRoot.load();
        auto col = [&] (juce::Rectangle<float> a, const juce::String& big, const juce::String& title, float conf)
        {
            g.setColour (dim); g.setFont (font (14.0f, true, 0.3f));
            g.drawText (title, a.removeFromTop (20), juce::Justification::centred);
            g.setColour (text); g.setFont (font (juce::jmin (84.0f, a.getHeight() * 0.8f), true));
            g.drawText (big, a.removeFromTop (a.getHeight() - 16), juce::Justification::centred);
            auto bar = a.withSizeKeepingCentre (a.getWidth() * 0.6f, 5.0f);
            g.setColour (line); g.fillRoundedRectangle (bar, 2.5f);
            g.setColour (accent); g.fillRoundedRectangle (bar.withWidth (bar.getWidth() * conf), 2.5f);
        };
        const float w = top.getWidth() / 3.0f;
        col (top.removeFromLeft (w), nt >= 0 ? DustKeysProcessor::noteNames[nt] : "--", "NOTE", nt >= 0 ? 1.0f : 0.0f);
        col (top.removeFromLeft (w), cr >= 0 ? juce::String (DustKeysProcessor::noteNames[cr]) + DustKeysProcessor::chordNames[juce::jmax (0, ct)] : "--", "CHORD", proc.confidence.load());
        auto keyCol = top;
        col (keyCol, kr >= 0 ? juce::String (DustKeysProcessor::noteNames[kr]) + (proc.keyMinor.load() ? " min" : " maj") : "--", "KEY", proc.keyConf.load());
        resetArea = top.withHeight (20.0f).withWidth (60.0f).withX (top.getRight() - 64);
        g.setColour (dim); g.setFont (font (11.0f, true, 0.2f));
        g.drawText ("RESET", resetArea, juce::Justification::centred);
        g.drawRoundedRectangle (resetArea, 4, 1);
        // cromagrama
        auto bars = r.reduced (30, 16);
        const float bw = bars.getWidth() / 12.0f;
        for (int i = 0; i < 12; ++i)
        {
            auto b = juce::Rectangle<float> (bars.getX() + i * bw + 4, bars.getY(), bw - 8, bars.getHeight() - 22);
            g.setColour (bg); g.fillRoundedRectangle (b, 4);
            const float v = juce::jlimit (0.0f, 1.0f, proc.chroma[i].load());
            const float k = juce::jlimit (0.0f, 1.0f, proc.keyChroma[i].load());
            g.setColour (dim.withAlpha (0.5f)); g.fillRoundedRectangle (b.withTop (b.getBottom() - b.getHeight() * k), 4);
            g.setColour (i == nt ? accent : text.withAlpha (0.8f));
            g.fillRoundedRectangle (b.withTop (b.getBottom() - b.getHeight() * v).reduced (b.getWidth() * 0.2f, 0), 3);
            g.setColour (text); g.setFont (font (14.0f, true));
            g.drawText (DustKeysProcessor::noteNames[i], juce::Rectangle<float> (b.getX(), b.getBottom() + 2, b.getWidth(), 18), juce::Justification::centred);
        }
    }
private:
    DustKeysProcessor& proc;
    juce::Rectangle<float> resetArea;
};

class DustKeysEditor : public zf::EditorBase
{
public:
    explicit DustKeysEditor (DustKeysProcessor& p)
        : EditorBase (p, "DUSTKEYS", "note, chord & key detector",
            { { { "Detection", { "range", "react", "memory", "gateDb" }, 1.0f, {}, "accent" } } },
            1080, 700, 0.70f),
          display (p)
    {
        setDisplay (&display);
    }
    void tick() override { display.repaint(); }
private:
    KeysDisplay display;
};
