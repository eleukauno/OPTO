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

class SouthsideCompEditor : public zf::EditorBase
{
public:
    explicit SouthsideCompEditor (SouthsideCompProcessor& p)
        : EditorBase (p, "SOUTHSIDECOMP", "compressor",
            {
                { { "Style", { "style" }, 1.3f, {}, "grid" },
                  { "Compression", { "thr", "ratio", "knee", "range" }, 2.4f, {}, "accent" },
                  { "Timing", { "attack", "release", "hold", "look", "autoRel" }, 2.6f, {}, "black" } },
                { { "Sidechain", { "scHpf", "scLpf", "link", "chMode", "extSc", "scListen" }, 2.6f, {}, "black" },
                  { "Output", { "gain", "mix", "sat", "output", "autoGain", "os" }, 2.8f, { "gain", "output" } } }
            }, 1180, 860, 0.30f),
          proc (p), display (p)
    {
        setDisplay (&display);
        for (auto* m : { &vuGr, &vuOut }) content.addAndMakeVisible (m);
    }

    void tick() override
    {
        display.pull();
        proc.mIn.take();
        vuOut.push (proc.mOut.take() + 8.0f);   // referencia de VU: -8 dBFS pico ~ 0 VU
        vuGr.push (proc.grNow.load());
        if (auto* c = control ("release")) c->setAlpha (proc.on ("autoRel") ? 0.6f : 1.0f);
    }

    void layoutContent() override
    {
        EditorBase::layoutContent();
        auto d = display.getBounds();
        auto m = d.removeFromRight (d.getHeight() * 2 + 40);
        display.setBounds (d.withTrimmedRight (12));
        const int w = m.getWidth() / 2;
        vuGr.setBounds (m.removeFromLeft (w).reduced (4, 0));
        vuOut.setBounds (m.reduced (4, 0));
    }

private:
    SouthsideCompProcessor& proc;
    CompDisplay display;
    zf::VUMeter vuGr { "GAIN REDUCTION", true }, vuOut { "OUTPUT VU" };
};
