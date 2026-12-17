#pragma once
#include "ZFEditor.h"
#include "Processor.h"

// Pantalla: espectro dividido en 3 bandas (el brillo = cuanto satura cada una),
// la campana del FOCUS y la curva del modelo
class SatDisplay : public juce::Component
{
public:
    explicit SatDisplay (SatuniqueProcessor& p) : proc (p) {}

    juce::Rectangle<float> plotArea() const { auto r = getLocalBounds().toFloat(); r.removeFromRight (r.getHeight()); return r.reduced (16, 14); }
    float xOfF (double f) const { auto p = plotArea(); return p.getX() + p.getWidth() * (float) (std::log (f / 20.0) / std::log (1000.0)); }
    double fOfX (float x) const { auto p = plotArea(); return 20.0 * std::pow (1000.0, juce::jlimit (0.0, 1.0, (double) ((x - p.getX()) / p.getWidth()))); }

    // se puede arrastrar: los cortes LOW/MID y MID/HIGH, y la campana del FOCUS (x = frecuencia, y = drive)
    void mouseDown (const juce::MouseEvent& e) override
    {
        drag = 0;
        if (std::abs (e.position.x - xOfF (proc.val ("xLow"))) < 10) drag = 1;
        else if (std::abs (e.position.x - xOfF (proc.val ("xHigh"))) < 10) drag = 2;
        else if (plotArea().contains (e.position)) drag = 3;
        for (auto* id : { "xLow", "xHigh", "fFreq", "fDrive" }) proc.apvts.getParameter (id)->beginChangeGesture();
        mouseDrag (e);
    }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        const double f = fOfX (e.position.x);
        if (drag == 1) proc.setParam ("xLow", (float) f);
        if (drag == 2) proc.setParam ("xHigh", (float) f);
        if (drag == 3)
        {
            auto p = plotArea();
            proc.setParam ("fFreq", (float) f);
            proc.setParam ("fDrive", juce::jlimit (0.0f, 24.0f, (p.getBottom() - e.position.y) / (p.getHeight() * 0.85f) * 24.0f));
        }
        repaint();
    }
    void mouseUp (const juce::MouseEvent&) override { for (auto* id : { "xLow", "xHigh", "fFreq", "fDrive" }) proc.apvts.getParameter (id)->endChangeGesture(); drag = 0; }
    void mouseMove (const juce::MouseEvent& e) override
    {
        const bool edge = std::abs (e.position.x - xOfF (proc.val ("xLow"))) < 10 || std::abs (e.position.x - xOfF (proc.val ("xHigh"))) < 10;
        setMouseCursor (edge ? juce::MouseCursor::LeftRightResizeCursor : juce::MouseCursor::CrosshairCursor);
    }

    void push()
    {
        specIn.update (proc.tapIn, proc.sampleRate());
        specOut.update (proc.tapOut, proc.sampleRate());
        for (int k = 0; k < 3; ++k) heat[k] = juce::jmax (proc.bandLvl[k].load(), heat[k] * 0.88f);
        fheat = juce::jmax (proc.focusLvl.load(), fheat * 0.88f);
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        using namespace zfc;
        auto r = getLocalBounds().toFloat();
        g.setColour (panel); g.fillRoundedRectangle (r, 10.0f);
        g.setColour (line); g.drawRoundedRectangle (r.reduced (0.5f), 10.0f, 1.0f);

        auto tf = r.removeFromRight (r.getHeight()).reduced (14);
        auto plot = r.reduced (16, 14);
        auto xOf = [&] (double f) { return plot.getX() + plot.getWidth() * (float) (std::log (f / 20.0) / std::log (1000.0)); };

        // bandas
        const float xl = xOf (proc.val ("xLow")), xh = xOf (juce::jmax (proc.val ("xHigh"), proc.val ("xLow") * 1.5f));
        const juce::Rectangle<float> cols[3] = {
            juce::Rectangle<float>::leftTopRightBottom (plot.getX(), plot.getY(), xl, plot.getBottom()),
            juce::Rectangle<float>::leftTopRightBottom (xl, plot.getY(), xh, plot.getBottom()),
            juce::Rectangle<float>::leftTopRightBottom (xh, plot.getY(), plot.getRight(), plot.getBottom()) };
        const char* names[3] = { "LOW", "MID", "HIGH" };
        const char* drv[3] = { "lowDrive", "midDrive", "highDrive" };
        for (int k = 0; k < 3; ++k)
        {
            const float h = juce::jlimit (0.0f, 1.0f, heat[k] / 3.0f);
            g.setGradientFill (juce::ColourGradient (accent.withAlpha (0.05f + 0.55f * h), cols[k].getCentreX(), cols[k].getBottom(),
                                                     accent.withAlpha (0.0f), cols[k].getCentreX(), cols[k].getY(), false));
            g.fillRect (cols[k].reduced (1, 0));
            g.setColour (text); g.setFont (font (10.0f, true, 0.3f));
            g.drawText (names[k], cols[k].withHeight (18).translated (0, 6), juce::Justification::centred);
            const float d = proc.val ("drive") + proc.val (drv[k]);
            g.setColour (dim); g.setFont (mono (11.0f));
            g.drawText ("+" + juce::String (juce::jmax (0.0f, d), 1) + " dB", cols[k].withHeight (16).translated (0, 24), juce::Justification::centred);
        }
        // espectro real: entrada (gris) y salida (color) -> se ve lo que agrega la saturacion
        specIn.draw (g, plot, text.withAlpha (0.10f), text.withAlpha (0.35f), -90.0f, 0.0f);
        specOut.draw (g, plot, accent.withAlpha (0.30f), accent.withAlpha (0.95f), -90.0f, 0.0f);
        g.setColour (lineHi);
        g.drawVerticalLine ((int) xl, plot.getY(), plot.getBottom());
        g.drawVerticalLine ((int) xh, plot.getY(), plot.getBottom());
        for (float x : { xl, xh })
        {
            g.setColour (text); g.fillRoundedRectangle (x - 4, plot.getCentreY() - 14, 8, 28, 3);
        }
        g.setColour (dim); g.setFont (font (9.5f, true, 0.2f));
        g.drawText ("IN", plot.reduced (8).removeFromBottom (14).removeFromRight (80), juce::Justification::centredLeft);
        g.setColour (accent);
        g.drawText ("OUT", plot.reduced (8).removeFromBottom (14).removeFromRight (50), juce::Justification::centredLeft);

        // campana del focus
        if (proc.val ("fDrive") > 0.05f)
        {
            const float fx = xOf (proc.val ("fFreq"));
            const float wpx = plot.getWidth() * 0.09f * proc.val ("fWidth");
            const float amp = juce::jlimit (0.15f, 1.0f, proc.val ("fDrive") / 24.0f + juce::jlimit (0.0f, 0.4f, fheat / 6.0f));
            juce::Path bell;
            for (int i = 0; i <= 120; ++i)
            {
                const float x = fx - 2.5f * wpx + 5.0f * wpx * i / 120.0f;
                const float t = (x - fx) / wpx;
                const float y = plot.getBottom() - plot.getHeight() * 0.85f * amp * std::exp (-t * t);
                if (i == 0) bell.startNewSubPath (x, y); else bell.lineTo (x, y);
            }
            g.setColour (text.withAlpha (0.9f)); g.strokePath (bell, juce::PathStrokeType (2.0f));
            g.setFont (font (9.0f, true, 0.25f));
            g.drawText ("FOCUS", juce::Rectangle<float> (fx - 30, plot.getBottom() - plot.getHeight() * 0.85f * amp - 16, 60, 12), juce::Justification::centred);
        }
        g.setFont (mono (9.5f)); g.setColour (faint);
        for (double f : { 100.0, 1000.0, 10000.0 })
            g.drawText (f >= 1000 ? juce::String (f / 1000.0, 0) + "k" : juce::String ((int) f),
                        juce::Rectangle<float> (xOf (f) - 15, plot.getBottom() - 12, 30, 12), juce::Justification::centred);

        // curva del modelo
        g.setColour (bg); g.fillRoundedRectangle (tf, 6.0f);
        g.setColour (line);
        g.drawHorizontalLine ((int) tf.getCentreY(), tf.getX(), tf.getRight());
        g.drawVerticalLine ((int) tf.getCentreX(), tf.getY(), tf.getBottom());
        const int model = proc.idx ("model");
        const float chr = proc.val ("char") * 0.01f;
        const float dg = zf::dbToGain (proc.val ("drive"));
        float pk = 1e-6f;
        for (int i = 0; i <= 100; ++i) pk = juce::jmax (pk, std::abs (SatuniqueProcessor::shape (model, (-1.0f + i / 50.0f) * dg, chr)));
        juce::Path tp;
        for (int i = 0; i <= 100; ++i)
        {
            const float x = -1.0f + i / 50.0f;
            const float y = SatuniqueProcessor::shape (model, x * dg, chr) / pk;
            const float px = tf.getX() + tf.getWidth() * (x + 1) * 0.5f, py = tf.getCentreY() - tf.getHeight() * 0.45f * y;
            if (i == 0) tp.startNewSubPath (px, py); else tp.lineTo (px, py);
        }
        g.setColour (accent); g.strokePath (tp, juce::PathStrokeType (2.2f));
        g.setColour (text); g.setFont (font (10.0f, true, 0.3f));
        g.drawText (SatuniqueProcessor::models[model], tf.reduced (6).removeFromTop (14), juce::Justification::centredLeft);
    }

private:
    SatuniqueProcessor& proc;
    float heat[3] {}, fheat = 0;
    zf::SpectrumView specIn, specOut;
    int drag = 0;
};

class SatuniqueEditor : public zf::EditorBase
{
public:
    explicit SatuniqueEditor (SatuniqueProcessor& p)
        : EditorBase (p, "SATUNIQUE", "saturator",
            {
                { { "Saturacion", { "drive", "char", "model" }, 1.5f, { "char" } },
                  { "Bandas", { "xLow", "xHigh", "lowDrive", "midDrive", "highDrive" }, 2.4f, { "lowDrive", "midDrive", "highDrive" } },
                  { "Focus", { "fFreq", "fWidth", "fDrive" }, 1.5f } },
                { { "Nivel por banda", { "lowLvl", "midLvl", "highLvl" }, 1.5f, { "lowLvl", "midLvl", "highLvl" } },
                  { "Tono", { "lows", "highs" }, 1.0f, { "lows", "highs" } },
                  { "Salida", { "mix", "output", "autoGain", "os" }, 1.9f, { "output" } } }
            }, 1120, 900, 0.40f),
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
    SatuniqueProcessor& proc;
    SatDisplay display;
    zf::Meter mIn { "IN" }, mOut { "OUT" };
};
