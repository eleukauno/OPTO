#pragma once
#include "ZFEditor.h"
#include "Processor.h"

// Pantalla: historial del nivel de la voz, la linea de target y el fader del rider
class RiderDisplay : public juce::Component
{
public:
    explicit RiderDisplay (FastVocalControlProcessor& p) : proc (p) { lvl.fill (-100); ride.fill (0); }

    void push()
    {
        lvl[(size_t) w] = proc.levelNow.load();
        ride[(size_t) w] = proc.rideNow.load();
        act[(size_t) w] = proc.voiceActive.load();
        w = (w + 1) % N;
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        using namespace zfc;
        auto r = getLocalBounds().toFloat();
        g.setColour (panel);
        g.fillRoundedRectangle (r, 10.0f);
        g.setColour (line);
        g.drawRoundedRectangle (r.reduced (0.5f), 10.0f, 1.0f);

        auto fader = r.removeFromRight (120).reduced (14, 14);
        auto plot = r.reduced (14, 14);
        const float hi = proc.val ("rangeHi"), lo = proc.val ("rangeLo");
        const float tgt = proc.targetNow.load();

        // grilla de nivel (-60..0 dB)
        auto yOf = [&] (float db) { return plot.getY() + plot.getHeight() * (1.0f - juce::jlimit (0.0f, 1.0f, (db + 60.0f) / 60.0f)); };
        g.setFont (mono (10.0f));
        for (int db = 0; db >= -60; db -= 12)
        {
            const float y = yOf ((float) db);
            g.setColour (line);
            g.drawHorizontalLine ((int) y, plot.getX() + 26, plot.getRight());
            g.setColour (faint);
            g.drawText (juce::String (db), juce::Rectangle<float> (plot.getX(), y - 6, 24, 12), juce::Justification::centredLeft);
        }
        auto px = plot.withTrimmedLeft (26);

        // nivel de entrada (relleno gris), salida estimada (linea blanca)
        juce::Path in, out;
        for (int i = 0; i < N; ++i)
        {
            const int k = (w + i) % N;
            const float x = px.getX() + px.getWidth() * (float) i / (N - 1);
            const float yi = yOf (lvl[(size_t) k]);
            const float yo = yOf (lvl[(size_t) k] + ride[(size_t) k]);
            if (i == 0) { in.startNewSubPath (x, px.getBottom()); out.startNewSubPath (x, yo); }
            in.lineTo (x, yi);
            out.lineTo (x, yo);
        }
        in.lineTo (px.getRight(), px.getBottom()); in.closeSubPath();
        g.setColour (text.withAlpha (0.09f)); g.fillPath (in);
        g.setColour (text.withAlpha (0.25f));
        g.strokePath (in, juce::PathStrokeType (1.0f));
        g.setColour (text);
        g.strokePath (out, juce::PathStrokeType (1.6f, juce::PathStrokeType::curved));

        // target
        const float ty = yOf (tgt);
        g.setColour (text.withAlpha (0.7f));
        const float dashes[] = { 5, 4 };
        g.drawDashedLine (juce::Line<float> (px.getX(), ty, px.getRight(), ty), dashes, 2, 1.0f);
        g.setFont (font (9.5f, true, 0.2f));
        g.drawText ("TARGET " + juce::String (tgt, 1), juce::Rectangle<float> (px.getRight() - 120, ty - 15, 118, 12), juce::Justification::centredRight);

        // fader del rider
        auto scale = fader.withTrimmedBottom (34).withTrimmedTop (6);
        auto fy = [&] (float db) { return scale.getY() + scale.getHeight() * (1.0f - (db + 18.0f) / 36.0f); };
        g.setColour (bg);
        g.fillRoundedRectangle (scale.withSizeKeepingCentre (6, scale.getHeight()), 3.0f);
        // zona del range
        g.setColour (text.withAlpha (0.12f));
        g.fillRect (juce::Rectangle<float>::leftTopRightBottom (scale.getCentreX() - 14, fy (hi), scale.getCentreX() + 14, fy (lo)));
        g.setFont (mono (9.5f));
        for (int db : { 18, 12, 6, 0, -6, -12, -18 })
        {
            g.setColour (db == 0 ? text : faint);
            g.drawText ((db > 0 ? "+" : "") + juce::String (db), juce::Rectangle<float> (scale.getX() - 6, fy ((float) db) - 6, 22, 12), juce::Justification::centredLeft);
        }
        const float rd = proc.rideNow.load();
        auto cap = juce::Rectangle<float> (scale.getCentreX() - 18, fy (rd) - 7, 36, 14);
        g.setColour (text);
        g.fillRoundedRectangle (cap, 3.0f);
        g.setColour (bg);
        g.fillRect (cap.withSizeKeepingCentre (24, 1.5f));
        g.setColour (text);
        g.setFont (font (15.0f, true, 0.05f));
        g.drawText ((rd >= 0 ? "+" : "") + juce::String (rd, 1) + " dB", fader.removeFromBottom (22), juce::Justification::centred);
        g.setColour (proc.voiceActive.load() ? text : faint);
        g.setFont (font (9.0f, true, 0.25f));
        g.drawText (proc.voiceActive.load() ? "VOZ" : "PAUSA", fader.removeFromBottom (12), juce::Justification::centred);
    }

private:
    FastVocalControlProcessor& proc;
    static constexpr int N = 240;
    std::array<float, N> lvl {}, ride {};
    std::array<bool, N> act {};
    int w = 0;
};

class FastVocalControlEditor : public zf::EditorBase
{
public:
    explicit FastVocalControlEditor (FastVocalControlProcessor& p)
        : EditorBase (p, "FASTVOCALCONTROL", "vocal rider",
            {
                { { "Rider", { "target", "rangeLo", "rangeHi", "vocSens" }, 2.0f },
                  { "Musica", { "musSens", "breath" }, 1.0f },
                  { "Salida", { "output", "riderOn" }, 0.8f, { "output" } } },
                { { "Tiempo", { "attack", "release", "hold", "speed" }, 1.8f },
                  { "Detector", { "detHpf", "detLpf", "look", "detect" }, 1.8f } }
            }, 920, 760, 0.30f),
          proc (p), display (p)
    {
        setDisplay (&display);
        for (auto* m : { &mIn, &mOut, &mSc }) content.addAndMakeVisible (m);
    }

    void tick() override
    {
        display.push();
        mIn.push (proc.mIn.take());
        mOut.push (proc.mOut.take());
        mSc.push (proc.mSc.take());
        const bool custom = proc.idx ("speed") == 3;
        for (auto* id : { "attack", "release" }) if (auto* c = control (id)) c->setAlpha (custom ? 1.0f : 0.35f);
    }

    void layoutContent() override
    {
        EditorBase::layoutContent();
        // medidores a la derecha de la pantalla
        auto d = display.getBounds();
        auto m = d.removeFromRight (96);
        display.setBounds (d.withTrimmedRight (8));
        const int w = m.getWidth() / 3;
        mIn.setBounds (m.removeFromLeft (w).reduced (2, 6));
        mSc.setBounds (m.removeFromLeft (w).reduced (2, 6));
        mOut.setBounds (m.reduced (2, 6));
    }

private:
    FastVocalControlProcessor& proc;
    RiderDisplay display;
    zf::Meter mIn { "IN" }, mOut { "OUT" }, mSc { "SC" };
};
