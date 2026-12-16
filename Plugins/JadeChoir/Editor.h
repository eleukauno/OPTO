#pragma once
#include "ZFEditor.h"
#include "Processor.h"

// Pantalla: un "escenario" visto desde arriba. La voz seca al centro, los dobles a los costados
// segun el ancho, las armonias arriba/abajo segun los semitonos, y el halo = reverb / delay.
class StageDisplay : public juce::Component
{
public:
    explicit StageDisplay (JadeChoirProcessor& p) : proc (p) {}

    void push()
    {
        t += 1.0f / 30.0f;
        lvl = juce::jmax (proc.voiceLvl.load() * 4.0f, lvl * 0.9f);
        dk = juce::jmax (proc.duckNow.load(), dk * 0.9f);
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        using namespace zfc;
        auto r = getLocalBounds().toFloat();
        g.setColour (panel); g.fillRoundedRectangle (r, 10.0f);
        g.setColour (line); g.drawRoundedRectangle (r.reduced (0.5f), 10.0f, 1.0f);

        auto info = r.removeFromRight (170).reduced (14);
        auto st = r.reduced (20, 16);
        const auto c = st.getCentre();
        const float halfW = st.getWidth() * 0.45f, halfH = st.getHeight() * 0.42f;

        // halo de reverb y anillos de delay
        if (proc.on ("revOn"))
        {
            const float rr = halfW * (0.35f + 0.6f * proc.val ("revSize") * 0.01f);
            const float a = 0.05f + 0.25f * proc.val ("revMix") * 0.01f;
            g.setGradientFill (juce::ColourGradient (accent.withAlpha (a), c.x, c.y, accent.withAlpha (0.0f), c.x + rr, c.y, true));
            g.fillEllipse (c.x - rr, c.y - rr * 0.55f, rr * 2, rr * 1.1f);
        }
        if (proc.on ("dlyOn"))
        {
            const float period = proc.val ("dlyTime") * 0.001f;
            for (int k = 1; k <= 4; ++k)
            {
                const float ph = std::fmod (t / juce::jmax (0.05f, period) + k * 0.25f, 1.0f);
                const float rr = halfW * (0.2f + 0.8f * ph);
                g.setColour (accent.withAlpha ((1.0f - ph) * 0.35f * proc.val ("dlyMix") * 0.02f));
                g.drawEllipse (c.x - rr, c.y - rr * 0.55f, rr * 2, rr * 1.1f, 1.2f);
            }
        }
        // grilla
        g.setColour (line);
        g.drawHorizontalLine ((int) c.y, st.getX(), st.getRight());
        g.drawVerticalLine ((int) c.x, st.getY(), st.getBottom());
        g.setColour (faint); g.setFont (font (8.5f, true, 0.3f));
        g.drawText ("L", st.withWidth (14), juce::Justification::centredLeft);
        g.drawText ("R", st.withTrimmedLeft (st.getWidth() - 14), juce::Justification::centredRight);
        g.drawText ("AGUDO", st.withHeight (12), juce::Justification::centredTop);
        g.drawText ("GRAVE", st.withTrimmedTop (st.getHeight() - 12), juce::Justification::centredBottom);

        auto dot = [&] (float x, float y, float rad, juce::Colour col, bool filled)
        {
            g.setColour (col.withAlpha (0.18f));
            g.fillEllipse (x - rad * 1.8f, y - rad * 1.8f, rad * 3.6f, rad * 3.6f);
            g.setColour (col);
            if (filled) g.fillEllipse (x - rad, y - rad, rad * 2, rad * 2);
            else g.drawEllipse (x - rad, y - rad, rad * 2, rad * 2, 1.6f);
        };

        // dobles
        const float pulse = 1.0f + 0.25f * juce::jlimit (0.0f, 1.0f, lvl);
        if (proc.on ("dblOn"))
        {
            const int voices = juce::jlimit (1, 6, (int) std::round (proc.val ("dblVoices")));
            const float w = proc.val ("dblWidth") * 0.01f * juce::jmin (1.0f, proc.val ("width") * 0.01f);
            const float det = proc.val ("dblDetune") / 50.0f;
            for (int i = 0; i < voices; ++i)
            {
                const float side = (i % 2 == 0 ? -1.0f : 1.0f) * (0.45f + 0.55f * (float) (i / 2 + 1) / 3.0f);
                const float wob = std::sin (t * (0.7f + 0.2f * i) + i) * det * 6.0f;
                dot (c.x + side * w * halfW, c.y + wob, 6.0f * pulse, accent.withAlpha (0.4f + 0.6f * proc.val ("dblLvl") * 0.01f), false);
            }
        }
        // armonias
        if (proc.on ("harmOn"))
        {
            const float hw = proc.val ("harmWidth") * 0.01f;
            const float a = proc.val ("harmA"), b = proc.val ("harmB");
            dot (c.x - hw * halfW * 0.5f, c.y - a / 24.0f * halfH, 7.0f * pulse, text, true);
            dot (c.x + hw * halfW * 0.5f, c.y - b / 24.0f * halfH, 7.0f * pulse, text, true);
            g.setFont (mono (9.5f)); g.setColour (dim);
            g.drawText ((a > 0 ? "+" : "") + juce::String ((int) a), juce::Rectangle<float> (c.x - hw * halfW * 0.5f - 20, c.y - a / 24.0f * halfH - 22, 40, 12), juce::Justification::centred);
            g.drawText ((b > 0 ? "+" : "") + juce::String ((int) b), juce::Rectangle<float> (c.x + hw * halfW * 0.5f - 20, c.y - b / 24.0f * halfH - 22, 40, 12), juce::Justification::centred);
        }
        // voz seca
        dot (c.x, c.y, 9.0f, accent, true);

        // panel de datos
        auto row = [&] (const juce::String& k, const juce::String& v, bool active)
        {
            auto rr = info.removeFromTop (19);
            g.setColour (active ? dim : faint); g.setFont (font (9.0f, true, 0.25f));
            g.drawText (k, rr, juce::Justification::centredLeft);
            g.setColour (active ? text : faint); g.setFont (mono (11.0f));
            g.drawText (active ? v : juce::String ("OFF"), rr, juce::Justification::centredRight);
        };
        g.setColour (accent); g.setFont (font (10.0f, true, 0.35f));
        g.drawText ("CADENA", info.removeFromTop (18), juce::Justification::centredLeft);
        row ("DOBLES", juce::String ((int) proc.val ("dblVoices")) + " voces", proc.on ("dblOn"));
        row ("ARMONIAS", juce::String ((int) proc.val ("harmA")) + " / " + juce::String ((int) proc.val ("harmB")), proc.on ("harmOn"));
        row ("CHORUS", juce::String (proc.val ("chRate"), 2) + " Hz", proc.on ("chOn"));
        row ("FILTRO", juce::String ((int) proc.val ("hpf")) + " Hz", proc.on ("fltOn"));
        row ("DELAY", juce::String ((int) proc.val ("dlyTime")) + " ms", proc.on ("dlyOn"));
        row ("REVERB", juce::String ((int) proc.val ("revSize")) + " %", proc.on ("revOn"));
        info.removeFromTop (6);
        g.setColour (dim); g.setFont (font (9.0f, true, 0.25f));
        g.drawText ("DUCK", info.removeFromTop (14), juce::Justification::centredLeft);
        auto b = info.removeFromTop (8);
        g.setColour (bg); g.fillRoundedRectangle (b, 3.0f);
        g.setColour (accent); g.fillRoundedRectangle (b.withWidth (b.getWidth() * juce::jlimit (0.0f, 1.0f, dk)), 3.0f);
    }

private:
    JadeChoirProcessor& proc;
    float t = 0, lvl = 0, dk = 0;
};

class JadeChoirEditor : public zf::EditorBase
{
public:
    explicit JadeChoirEditor (JadeChoirProcessor& p)
        : EditorBase (p, "JADECHOIR", "choir fx",
            {
                { { "Dobles", { "dblVoices", "dblDetune", "dblSpread", "dblWidth", "dblLvl", "dblOn" }, 2.6f },
                  { "Armonias", { "harmA", "harmB", "harmLvl", "harmWidth", "harmOn" }, 2.2f, { "harmA", "harmB" } },
                  { "Chorus", { "chRate", "chDepth", "chMix", "chOn" }, 1.6f } },
                { { "Filtro", { "hpf", "lpf", "drive", "fltOn" }, 1.6f },
                  { "Delay", { "dlyTime", "dlyFb", "dlyTone", "dlyMix", "dlyPing", "dlyOn" }, 2.2f },
                  { "Reverb", { "revSize", "revDamp", "revPre", "revMix", "revOn" }, 2.0f },
                  { "Salida", { "duck", "width", "dry", "wet", "output" }, 2.2f, { "output" } } }
            }, 1320, 860, 0.27f),
          proc (p), display (p)
    {
        setDisplay (&display);
        for (auto* m : { &mIn, &mWet, &mOut }) content.addAndMakeVisible (m);
    }

    void tick() override
    {
        display.push();
        mIn.push (proc.mIn.take());
        mWet.push (proc.mWet.take());
        mOut.push (proc.mOut.take());
        auto dimIf = [this] (std::initializer_list<const char*> ids, bool a)
        { for (auto* id : ids) if (auto* c = control (id)) c->setAlpha (a ? 1.0f : 0.45f); };
        dimIf ({ "dblVoices", "dblDetune", "dblSpread", "dblWidth", "dblLvl" }, proc.on ("dblOn"));
        dimIf ({ "harmA", "harmB", "harmLvl", "harmWidth" }, proc.on ("harmOn"));
        dimIf ({ "chRate", "chDepth", "chMix" }, proc.on ("chOn"));
        dimIf ({ "hpf", "lpf", "drive" }, proc.on ("fltOn"));
        dimIf ({ "dlyTime", "dlyFb", "dlyTone", "dlyMix", "dlyPing" }, proc.on ("dlyOn"));
        dimIf ({ "revSize", "revDamp", "revPre", "revMix" }, proc.on ("revOn"));
    }

    void layoutContent() override
    {
        EditorBase::layoutContent();
        auto d = display.getBounds();
        auto m = d.removeFromRight (100);
        display.setBounds (d.withTrimmedRight (8));
        const int w = m.getWidth() / 3;
        mIn.setBounds (m.removeFromLeft (w).reduced (2, 6));
        mWet.setBounds (m.removeFromLeft (w).reduced (2, 6));
        mOut.setBounds (m.reduced (2, 6));
    }

private:
    JadeChoirProcessor& proc;
    StageDisplay display;
    zf::Meter mIn { "IN" }, mWet { "FX" }, mOut { "OUT" };
};
