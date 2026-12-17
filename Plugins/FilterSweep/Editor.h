#pragma once
#include "ZFEditor.h"
#include "Processor.h"

// barra de progreso del barrido y frecuencia actual
class SweepDisplay : public juce::Component
{
public:
    explicit SweepDisplay (FilterSweepProcessor& p) : proc (p) {}
    void paint (juce::Graphics& g) override
    {
        using namespace zfc;
        auto r = getLocalBounds().toFloat();
        g.setColour (panel); g.fillRoundedRectangle (r, 10);
        g.setColour (line); g.drawRoundedRectangle (r.reduced (0.5f), 10, 1);
        auto b = r.reduced (20, 0).withSizeKeepingCentre (r.getWidth() - 40, 16).translated (0, 16);
        g.setColour (bg); g.fillRoundedRectangle (b, 8);
        g.setColour (accent); g.fillRoundedRectangle (b.withWidth (b.getWidth() * proc.progress.load()), 8);
        const int bars = FilterSweepProcessor::barsOpt[proc.idx ("bars")];
        g.setColour (dim);
        for (int i = 1; i < bars; ++i) g.drawVerticalLine ((int) (b.getX() + b.getWidth() * i / bars), b.getY(), b.getBottom());
        g.setColour (text); g.setFont (mono (26.0f));
        const float f = proc.cutoffNow.load();
        g.drawText (f >= 1000 ? juce::String (f / 1000.0f, 2) + " kHz" : juce::String ((int) f) + " Hz", r.withHeight (r.getHeight() * 0.5f).translated (0, 4), juce::Justification::centred);
    }
private:
    FilterSweepProcessor& proc;
};

class FilterSweepEditor : public zf::EditorBase
{
public:
    explicit FilterSweepEditor (FilterSweepProcessor& p)
        : EditorBase (p, "FILTERSWEEP", "synced intro & transition filter",
            {
                { { "Sync", { "bars", "dir", "hold" }, 2.6f },
                  { "Filter", { "type", "slope", "reso" }, 2.2f, {}, "accent" } },
                { { "Sweep", { "from", "to", "curve" }, 2.4f, { "curve" }, "accent" },
                  { "Underwater", { "water", "keepLow", "drive" }, 2.2f },
                  { "Manual", { "manual", "pos" }, 1.2f, {}, "black" },
                  { "Output", { "mix", "output" }, 1.4f, { "output" }, "black" } }
            }, 1240, 720, 0.18f),
          display (p)
    {
        setDisplay (&display);
    }
    void tick() override { display.repaint(); }
private:
    SweepDisplay display;
};
