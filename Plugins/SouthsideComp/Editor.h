#pragma once
#include "ZFEditor.h"
#include "Processor.h"

// Pantalla: historial (entrada, salida y reduccion) + curva de transferencia
class CompDisplay : public juce::Component
{
public:
    explicit CompDisplay (SouthsideCompProcessor& p) : proc (p)
    {
        for (auto& f : hist) f = { -100, -100, 0 };
    }

    void pull()
    {
        int s1, n1, s2, n2;
        const int ready = proc.fifo.getNumReady();
        proc.fifo.prepareToRead (ready, s1, n1, s2, n2);
        auto take = [this] (int start, int cnt)
        {
            for (int i = 0; i < cnt; ++i) { hist[(size_t) w] = proc.frames[(size_t) (start + i)]; w = (w + 1) % N; }
        };
        take (s1, n1); take (s2, n2);
        proc.fifo.finishedRead (n1 + n2);
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        using namespace zfc;
        auto r = getLocalBounds().toFloat();
        g.setColour (panel); g.fillRoundedRectangle (r, 10.0f);
        g.setColour (line); g.drawRoundedRectangle (r.reduced (0.5f), 10.0f, 1.0f);

        auto tf = r.removeFromRight (r.getHeight()).reduced (14);
        auto plot = r.reduced (14);
        plot.removeFromLeft (24);

        // ---- historial
        const float minDb = -60.0f;
        auto yOf = [&] (float db) { return plot.getY() + plot.getHeight() * (1.0f - juce::jlimit (0.0f, 1.0f, (db - minDb) / -minDb)); };
        g.setFont (mono (9.5f));
        for (int db = 0; db >= -60; db -= 12)
        {
            g.setColour (line); g.drawHorizontalLine ((int) yOf ((float) db), plot.getX(), plot.getRight());
            g.setColour (faint); g.drawText (juce::String (db), juce::Rectangle<float> (plot.getX() - 26, yOf ((float) db) - 6, 22, 12), juce::Justification::centredRight);
        }
        const float thr = proc.val ("thr");
        juce::Path inP, outP, grP;
        for (int i = 0; i < N; ++i)
        {
            const auto& f = hist[(size_t) ((w + i) % N)];
            const float x = plot.getX() + plot.getWidth() * (float) i / (N - 1);
            if (i == 0) { inP.startNewSubPath (x, plot.getBottom()); outP.startNewSubPath (x, yOf (f.out)); grP.startNewSubPath (x, plot.getY()); }
            inP.lineTo (x, yOf (f.in));
            outP.lineTo (x, yOf (f.out));
            grP.lineTo (x, plot.getY() + plot.getHeight() * juce::jlimit (0.0f, 1.0f, f.gr / -minDb));
        }
        inP.lineTo (plot.getRight(), plot.getBottom()); inP.closeSubPath();
        g.setColour (text.withAlpha (0.10f)); g.fillPath (inP);
        g.setColour (text.withAlpha (0.75f)); g.strokePath (outP, juce::PathStrokeType (1.0f));
        g.setColour (text); g.strokePath (grP, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved));
        const float dashes[] = { 4, 4 };
        g.setColour (text.withAlpha (0.5f));
        g.drawDashedLine (juce::Line<float> (plot.getX(), yOf (thr), plot.getRight(), yOf (thr)), dashes, 2, 1.0f);
        g.setFont (font (9.0f, true, 0.25f));
        g.drawText (SouthsideCompProcessor::styleNames[proc.idx ("style")], plot.withHeight (14).translated (6, 4), juce::Justification::centredLeft);
        g.drawText ("GR " + juce::String (proc.grNow.load(), 1) + " dB", plot.withHeight (14).translated (-6, 4), juce::Justification::centredRight);

        // ---- curva de transferencia
        g.setColour (bg); g.fillRoundedRectangle (tf, 6.0f);
        g.setColour (line); g.drawRoundedRectangle (tf, 6.0f, 1.0f);
        for (int db = -12; db > -60; db -= 12)
        {
            const float t = (db - minDb) / -minDb;
            g.setColour (line);
            g.drawHorizontalLine ((int) (tf.getBottom() - tf.getHeight() * t), tf.getX(), tf.getRight());
            g.drawVerticalLine ((int) (tf.getX() + tf.getWidth() * t), tf.getY(), tf.getBottom());
        }
        g.setColour (faint);
        g.drawLine (tf.getX(), tf.getBottom(), tf.getRight(), tf.getY(), 1.0f);
        const float ratio = proc.val ("ratio") >= 99.0f ? 1000.0f : proc.val ("ratio");
        const float knee = proc.val ("knee"), range = proc.val ("range");
        juce::Path tp;
        for (int i = 0; i <= 100; ++i)
        {
            const float in = minDb + -minDb * i / 100.0f;
            const float out = in + juce::jmax (-range, zf::gainComputer (in, thr, ratio, knee));
            const float x = tf.getX() + tf.getWidth() * i / 100.0f;
            const float y = tf.getBottom() - tf.getHeight() * juce::jlimit (0.0f, 1.0f, (out - minDb) / -minDb);
            if (i == 0) tp.startNewSubPath (x, y); else tp.lineTo (x, y);
        }
        g.setColour (text); g.strokePath (tp, juce::PathStrokeType (2.0f));
        g.setColour (dim); g.setFont (font (8.5f, true, 0.2f));
        g.drawText ("IN", tf.reduced (4).removeFromBottom (12), juce::Justification::centredRight);
        g.drawText ("OUT", tf.reduced (4).removeFromTop (12), juce::Justification::centredLeft);
    }

private:
    SouthsideCompProcessor& proc;
    static constexpr int N = 360;
    std::array<SouthsideCompProcessor::Frame, N> hist {};
    int w = 0;
};

// Placa central vintage: lampara piloto, nombre, estilo y curva chica de transferencia
class VintagePlate : public juce::Component
{
public:
    explicit VintagePlate (SouthsideCompProcessor& p) : proc (p) {}
    void paint (juce::Graphics& g) override
    {
        using namespace zfc;
        auto r = getLocalBounds().toFloat().reduced (4);
        // placa atornillada
        g.setColour (juce::Colours::black.withAlpha (0.5f)); g.fillRoundedRectangle (r.translated (0, 3), 6);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff221f1b), r.getX(), r.getY(), juce::Colour (0xff100e0c), r.getX(), r.getBottom(), false));
        g.fillRoundedRectangle (r, 6);
        g.setColour (engrave.withAlpha (0.35f)); g.drawRoundedRectangle (r.reduced (6), 4, 1.0f);
        g.setColour (engrave.withAlpha (0.18f)); g.drawRoundedRectangle (r.reduced (10), 3, 0.6f);
        // lampara piloto
        const float lr = juce::jmin (r.getWidth(), r.getHeight()) * 0.07f;
        const auto lc = juce::Point<float> (r.getCentreX(), r.getY() + r.getHeight() * 0.2f);
        const float gr = proc.grNow.load();
        const float glow = 0.75f + 0.25f * juce::jlimit (0.0f, 1.0f, gr / 12.0f);
        g.setColour (led.withAlpha (0.18f * glow)); g.fillEllipse (lc.x - lr * 2.6f, lc.y - lr * 2.6f, lr * 5.2f, lr * 5.2f);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff9a8a6a), lc.x - lr * 1.4f, lc.y - lr * 1.4f, juce::Colour (0xff2a241c), lc.x + lr * 1.4f, lc.y + lr * 1.4f, false));
        g.fillEllipse (lc.x - lr * 1.45f, lc.y - lr * 1.45f, lr * 2.9f, lr * 2.9f);
        g.setGradientFill (juce::ColourGradient (led.brighter (0.6f).withAlpha (glow), lc.x - lr * 0.3f, lc.y - lr * 0.4f, led.darker (0.6f), lc.x + lr, lc.y + lr, true));
        g.fillEllipse (lc.x - lr, lc.y - lr, lr * 2, lr * 2);
        g.setColour (juce::Colours::white.withAlpha (0.6f)); g.fillEllipse (lc.x - lr * 0.5f, lc.y - lr * 0.6f, lr * 0.5f, lr * 0.4f);
        // nombre
        g.setColour (engrave);
        g.setFont (serif (r.getHeight() * 0.13f, true, 0.12f));
        g.drawText ("SOUTHSIDE", r.withY (r.getY() + r.getHeight() * 0.33f).withHeight (r.getHeight() * 0.15f), juce::Justification::centred);
        g.setFont (serif (r.getHeight() * 0.055f, false, 0.22f));
        g.setColour (engrave.withAlpha (0.8f));
        g.drawText ("PROGRAM LEVEL COMPRESSOR", r.withY (r.getY() + r.getHeight() * 0.48f).withHeight (r.getHeight() * 0.08f), juce::Justification::centred);
        // ventanita con estilo y reduccion
        auto win = juce::Rectangle<float> (r.getCentreX() - r.getWidth() * 0.3f, r.getY() + r.getHeight() * 0.62f, r.getWidth() * 0.6f, r.getHeight() * 0.22f);
        g.setColour (juce::Colours::black); g.fillRoundedRectangle (win, 3);
        g.setColour (engrave.withAlpha (0.3f)); g.drawRoundedRectangle (win, 3, 1);
        g.setColour (led);
        g.setFont (mono (win.getHeight() * 0.36f));
        g.drawText (SouthsideCompProcessor::styleNames[proc.idx ("style")], win.withTrimmedBottom (win.getHeight() * 0.5f).translated (0, 3), juce::Justification::centred);
        g.drawText ("GR " + juce::String (gr, 1) + " dB", win.withTrimmedTop (win.getHeight() * 0.5f).translated (0, -3), juce::Justification::centred);
        g.setColour (engrave.withAlpha (0.55f)); g.setFont (serif (r.getHeight() * 0.05f, false, 0.3f));
        g.drawText ("ZEROFIVE  -  MODEL ZF-5", r.withY (r.getBottom() - r.getHeight() * 0.13f).withHeight (r.getHeight() * 0.08f), juce::Justification::centred);
        for (auto p : { r.getTopLeft() + juce::Point<float> (12, 12), r.getTopRight() + juce::Point<float> (-12, 12), r.getBottomLeft() + juce::Point<float> (12, -12), r.getBottomRight() + juce::Point<float> (-12, -12) })
        {
            g.setColour (juce::Colour (0xff6b655a)); g.fillEllipse (p.x - 4, p.y - 4, 8, 8);
            g.setColour (juce::Colours::black); g.drawLine (p.x - 3, p.y, p.x + 3, p.y, 1.2f);
        }
    }
private:
    SouthsideCompProcessor& proc;
};

class SouthsideCompEditor : public zf::EditorBase
{
public:
    explicit SouthsideCompEditor (SouthsideCompProcessor& p)
        : EditorBase (p, "SOUTHSIDECOMP", "program level compressor",
            {
                { { "Style", { "style" }, 1.3f, {}, "grid" },
                  { "Compression", { "thr", "ratio", "knee", "range" }, 2.4f, {}, "bakelite" },
                  { "Time Constant", { "attack", "release", "hold", "look", "autoRel" }, 2.6f, {}, "bakelite" } },
                { { "Sidechain", { "scHpf", "scLpf", "link", "chMode", "extSc", "scListen" }, 2.6f, {}, "bakelite" },
                  { "Output", { "gain", "mix", "sat", "output", "autoGain", "os" }, 2.8f, { "gain", "output" }, "bakelite" } }
            }, 1300, 900, 0.34f),
          proc (p), plate (p)
    {
        rackEars = 46;
        resized();
        setDisplay (&plate);
        for (auto* m : { &vuGr, &vuOut }) content.addAndMakeVisible (m);
    }

    void tick() override
    {
        proc.mIn.take();
        int s1, n1, s2, n2;   // vaciar el historial (la placa no lo usa)
        const int ready = proc.fifo.getNumReady();
        proc.fifo.prepareToRead (ready, s1, n1, s2, n2); proc.fifo.finishedRead (n1 + n2);
        vuOut.push (proc.mOut.take() + 8.0f);   // referencia de VU: -8 dBFS pico ~ 0 VU
        vuGr.push (proc.grNow.load());
        plate.repaint();
        if (auto* c = control ("release")) c->setAlpha (proc.on ("autoRel") ? 0.6f : 1.0f);
    }

    void layoutContent() override
    {
        EditorBase::layoutContent();
        auto d = plate.getBounds();
        const int vuW = (int) (d.getWidth() * 0.36f);
        vuGr.setBounds (d.removeFromLeft (vuW).reduced (6, 0));
        vuOut.setBounds (d.removeFromRight (vuW).reduced (6, 0));
        plate.setBounds (d.reduced (8, 0));
    }

private:
    SouthsideCompProcessor& proc;
    VintagePlate plate;
    zf::VUMeter vuGr { "GAIN REDUCTION", true }, vuOut { "OUTPUT LEVEL" };
};
