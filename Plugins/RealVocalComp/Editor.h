#pragma once
#include "ZFEditor.h"
#include "Processor.h"

// Pantalla: barras horizontales de reduccion para cada etapa
class StagesDisplay : public juce::Component
{
public:
    explicit StagesDisplay (RealVocalCompProcessor& p) : proc (p) {}

    void push()
    {
        const float now[4] = { proc.grGate.load(), proc.grEss.load(), proc.grComp.load(), proc.grLim.load() };
        for (int i = 0; i < 4; ++i)
        {
            v[i] = juce::jmax (0.0f, now[i], v[i] * 0.82f);
            if (v[i] > hold[i] || --holdT[i] <= 0) { hold[i] = v[i]; holdT[i] = 50; }
        }
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        using namespace zfc;
        auto r = getLocalBounds().toFloat();
        g.setColour (panel); g.fillRoundedRectangle (r, 10.0f);
        g.setColour (line); g.drawRoundedRectangle (r.reduced (0.5f), 10.0f, 1.0f);
        r.reduce (18, 14);

        const char* names[4] = { "GATE", "DE-ESS", "COMP", "LIMIT" };
        const float range = 30.0f;
        auto scaleRow = r.removeFromTop (16);
        const float lx = r.getX() + 70, rx = r.getRight() - 64;
        g.setFont (mono (9.5f));
        for (int db = 0; db <= 30; db += 6)
        {
            const float x = lx + (rx - lx) * db / range;
            g.setColour (faint);
            g.drawText (juce::String (-db), juce::Rectangle<float> (x - 14, scaleRow.getY(), 28, 12), juce::Justification::centred);
            g.setColour (line);
            g.drawVerticalLine ((int) x, r.getY(), r.getBottom());
        }
        const float rowH = r.getHeight() / 4;
        for (int i = 0; i < 4; ++i)
        {
            auto row = r.removeFromTop (rowH).reduced (0, rowH * 0.22f);
            g.setColour (dim);
            g.setFont (font (10.0f, true, 0.25f));
            g.drawText (names[i], row.withWidth (64), juce::Justification::centredLeft);
            auto bar = juce::Rectangle<float>::leftTopRightBottom (lx, row.getY(), rx, row.getBottom());
            g.setColour (bg); g.fillRoundedRectangle (bar, 3.0f);
            const float w = (rx - lx) * juce::jlimit (0.0f, 1.0f, v[i] / range);
            g.setColour (text); g.fillRoundedRectangle (bar.withWidth (juce::jmax (0.0f, w)), 3.0f);
            const float hx = lx + (rx - lx) * juce::jlimit (0.0f, 1.0f, hold[i] / range);
            g.fillRect (hx - 0.75f, bar.getY() - 3, 1.5f, bar.getHeight() + 6);
            g.setFont (mono (12.0f));
            g.setColour (text);
            g.drawText (v[i] < 0.05f ? juce::String ("0.0") : "-" + juce::String (v[i], 1), juce::Rectangle<float> (rx + 6, row.getY(), 58, row.getHeight()), juce::Justification::centredRight);
        }
    }

private:
    RealVocalCompProcessor& proc;
    float v[4] {}, hold[4] {};
    int holdT[4] {};
};

class RealVocalCompEditor : public zf::EditorBase
{
public:
    explicit RealVocalCompEditor (RealVocalCompProcessor& p)
        : EditorBase (p, "REALVOCALCOMP", "vocal compressor",
            {
                { { "Core", { "gate", "comp", "gain" }, 2.0f, { "gain" } },
                  { "Caracter", { "mode", "warmth", "mix" }, 1.6f } },
                { { "Voz", { "deess", "essFreq", "hpf" }, 1.6f },
                  { "Salida", { "ceiling", "autoGain", "limOn" }, 1.0f } }
            }, 860, 720, 0.28f),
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
    RealVocalCompProcessor& proc;
    StagesDisplay display;
    zf::Meter mIn { "IN" }, mOut { "OUT" };
};
