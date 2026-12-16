#pragma once
#include "ZFEditor.h"
#include "Processor.h"

// Pantalla: curva de saturacion del estilo actual + onda de prueba deformada
class ShapeDisplay : public juce::Component
{
public:
    explicit ShapeDisplay (HustlersDistorsionProcessor& p) : proc (p) {}

    void paint (juce::Graphics& g) override
    {
        using namespace zfc;
        auto r = getLocalBounds().toFloat();
        g.setColour (panel); g.fillRoundedRectangle (r, 10.0f);
        g.setColour (line); g.drawRoundedRectangle (r.reduced (0.5f), 10.0f, 1.0f);

        const int style = proc.idx ("style");
        const float driveDb = proc.val ("drive") * 4.2f + (proc.on ("punish") ? 20.0f : 0.0f);
        const float dg = HustlersDistorsionProcessor::driveGain (driveDb);
        const float bias = proc.val ("bias") * 0.004f;
        const float off = HustlersDistorsionProcessor::shape (style, 0.0f, bias);

        auto tf = r.removeFromLeft (r.getHeight()).reduced (14);
        auto wave = r.reduced (14);
        auto info = wave.removeFromRight (150);

        // curva de transferencia
        g.setColour (bg); g.fillRoundedRectangle (tf, 6.0f);
        g.setColour (line);
        g.drawHorizontalLine ((int) tf.getCentreY(), tf.getX(), tf.getRight());
        g.drawVerticalLine ((int) tf.getCentreX(), tf.getY(), tf.getBottom());
        g.setColour (faint);
        g.drawLine (tf.getX(), tf.getBottom(), tf.getRight(), tf.getY(), 1.0f);
        // normaliza para que la curva use todo el cuadro
        float peak = 1e-6f;
        for (int i = 0; i <= 200; ++i)
        {
            const float x = -1.0f + 2.0f * i / 200.0f;
            peak = juce::jmax (peak, std::abs (HustlersDistorsionProcessor::shape (style, x * dg, bias) - off));
        }
        juce::Path tp;
        for (int i = 0; i <= 200; ++i)
        {
            const float x = -1.0f + 2.0f * i / 200.0f;
            const float y = (HustlersDistorsionProcessor::shape (style, x * dg, bias) - off) / peak;
            const float px = tf.getX() + tf.getWidth() * (x + 1) * 0.5f;
            const float py = tf.getCentreY() - tf.getHeight() * 0.5f * juce::jlimit (-1.0f, 1.0f, y);
            if (i == 0) tp.startNewSubPath (px, py); else tp.lineTo (px, py);
        }
        g.setColour (text); g.strokePath (tp, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved));

        // onda senoidal original (gris) y saturada (blanca)
        g.setColour (line);
        g.drawHorizontalLine ((int) wave.getCentreY(), wave.getX(), wave.getRight());
        juce::Path clean, dirty;
        const int N = (int) wave.getWidth();
        for (int i = 0; i <= N; ++i)
        {
            const float ph = 2.0f * juce::MathConstants<float>::pi * 2.0f * i / N;
            const float x = std::sin (ph) * 0.9f;
            const float y = (HustlersDistorsionProcessor::shape (style, x * dg, bias) - off) / peak * 0.9f;
            const float px = wave.getX() + (float) i;
            if (i == 0) { clean.startNewSubPath (px, wave.getCentreY() - x * wave.getHeight() * 0.45f); dirty.startNewSubPath (px, wave.getCentreY() - y * wave.getHeight() * 0.45f); }
            clean.lineTo (px, wave.getCentreY() - x * wave.getHeight() * 0.45f);
            dirty.lineTo (px, wave.getCentreY() - y * wave.getHeight() * 0.45f);
        }
        g.setColour (text.withAlpha (0.22f)); g.strokePath (clean, juce::PathStrokeType (1.2f));
        g.setColour (text); g.strokePath (dirty, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved));

        // datos
        info.reduce (10, 0);
        g.setColour (dim); g.setFont (font (9.5f, true, 0.3f));
        g.drawText ("STYLE", info.removeFromTop (16), juce::Justification::centredLeft);
        g.setColour (text); g.setFont (font (24.0f, true, 0.06f));
        g.drawText (HustlersDistorsionProcessor::styleNames[style], info.removeFromTop (30), juce::Justification::centredLeft);
        info.removeFromTop (8);
        g.setColour (dim); g.setFont (font (9.5f, true, 0.3f));
        g.drawText ("DRIVE", info.removeFromTop (16), juce::Justification::centredLeft);
        g.setColour (text); g.setFont (mono (16.0f));
        g.drawText ("+" + juce::String (driveDb, 1) + " dB", info.removeFromTop (22), juce::Justification::centredLeft);
        info.removeFromTop (8);
        g.setColour (dim); g.setFont (font (9.5f, true, 0.3f));
        g.drawText ("AUTO GAIN", info.removeFromTop (16), juce::Justification::centredLeft);
        g.setColour (proc.on ("auto") ? text : faint); g.setFont (mono (16.0f));
        g.drawText (juce::String (proc.autoComp.load(), 1) + " dB", info.removeFromTop (22), juce::Justification::centredLeft);
        if (proc.on ("punish"))
        {
            info.removeFromTop (8);
            auto badge = info.removeFromTop (20).withWidth (78);
            g.setColour (text); g.fillRoundedRectangle (badge, 4.0f);
            g.setColour (bg); g.setFont (font (10.0f, true, 0.25f));
            g.drawText ("PUNISH", badge, juce::Justification::centred);
        }
    }

private:
    HustlersDistorsionProcessor& proc;
};

class HustlersDistorsionEditor : public zf::EditorBase
{
public:
    explicit HustlersDistorsionEditor (HustlersDistorsionProcessor& p)
        : EditorBase (p, "HUSTLERSDISTORSION", "saturation",
            {
                { { "Saturacion", { "drive", "bias", "style", "punish" }, 2.4f, { "bias" } },
                  { "Salida", { "mix", "output", "auto", "os" }, 1.6f, { "output" } } },
                { { "Low Cut", { "lowCut", "thump" }, 1.0f },
                  { "Tono", { "tone" }, 0.8f, { "tone" } },
                  { "High Cut", { "highCut", "steep" }, 1.0f } }
            }, 960, 760, 0.30f),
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
    HustlersDistorsionProcessor& proc;
    ShapeDisplay display;
    zf::Meter mIn { "IN" }, mOut { "OUT" };
};
