#pragma once
#include "ZFEditor.h"
#include "Processor.h"

// pantalla: los slices del patron (de donde sale cada uno y que le pasa)
class ChopDisplay : public juce::Component
{
public:
    explicit ChopDisplay (ChopShopProcessor& p) : proc (p) {}
    void paint (juce::Graphics& g) override
    {
        using namespace zfc;
        auto r = getLocalBounds().toFloat();
        g.setColour (panel); g.fillRoundedRectangle (r, 10);
        g.setColour (line); g.drawRoundedRectangle (r.reduced (0.5f), 10, 1);
        auto a = r.reduced (16, 18);
        const int n = proc.numSlicesNow.load(), cur = proc.curSlice.load();
        const float w = a.getWidth() / n;
        for (int i = 0; i < n; ++i)
        {
            const auto& st = proc.pattern[i];
            auto c = juce::Rectangle<float> (a.getX() + i * w + 2, a.getY(), w - 4, a.getHeight());
            g.setColour (i == cur ? accent : (st.mute ? bg : panelHi));
            g.fillRoundedRectangle (c, 4);
            g.setColour (i == cur ? onText : text);
            g.setFont (mono (juce::jmin (22.0f, w * 0.5f)));
            if (! st.mute) g.drawText (juce::String (st.src + 1), c.withHeight (c.getHeight() * 0.5f), juce::Justification::centred);
            g.setFont (font (juce::jmin (12.0f, w * 0.28f), true));
            juce::String tag = st.mute ? "-" : juce::String (st.rev ? "R" : "") + (st.half ? "1/2" : "") + (st.stut > 1 ? "x" + juce::String (st.stut) : "");
            g.drawText (tag, c.withTrimmedTop (c.getHeight() * 0.55f), juce::Justification::centred);
        }
    }
private:
    ChopShopProcessor& proc;
};

class ChopShopEditor : public zf::EditorBase
{
public:
    explicit ChopShopEditor (ChopShopProcessor& p)
        : EditorBase (p, "CHOPSHOP", "auto chopper & rearranger",
            {
                { { "Loop", { "bars", "slices", "detect" }, 2.6f },
                  { "Order", { "order", "seed", "newEach" }, 2.6f, {}, "accent" } },
                { { "Chop FX", { "revP", "halfP", "repP", "stutP", "muteP" }, 4.0f, {}, "accent" },
                  { "Output", { "fade", "mix", "output" }, 2.2f, { "output" }, "black" } }
            }, 1280, 760, 0.22f),
          display (p)
    {
        setDisplay (&display);
    }
    void tick() override { display.repaint(); }
private:
    ChopDisplay display;
};
