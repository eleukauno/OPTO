#pragma once
#include "ZFEditor.h"
#include "Processor.h"

// Plato giratorio. En modo MANUAL se arrastra con el mouse: una vuelta = 1.8 s de vinilo (33 rpm).
class Platter : public juce::Component
{
public:
    explicit Platter (TurntablistProcessor& p) : proc (p) {}

    void paint (juce::Graphics& g) override
    {
        using namespace zfc;
        auto r = getLocalBounds().toFloat().reduced (6);
        const float d = juce::jmin (r.getWidth(), r.getHeight());
        auto disc = r.withSizeKeepingCentre (d, d);
        const auto c = disc.getCentre();
        const float R = d * 0.5f;
        const float ang = (float) (proc.platterPos.load() / 1.8 * juce::MathConstants<double>::twoPi);

        // base del plato
        g.setColour (juce::Colour (0xff141010)); g.fillEllipse (disc);
        // puntos estroboscopicos del borde
        for (int i = 0; i < 90; ++i)
        {
            const float a = ang * 0.0f + juce::MathConstants<float>::twoPi * i / 90.0f;
            g.setColour (faint.withAlpha (0.6f));
            g.fillEllipse (c.x + std::sin (a) * (R - 4) - 1, c.y - std::cos (a) * (R - 4) - 1, 2, 2);
        }
        // vinilo con surcos
        const float vr = R - 10;
        g.setColour (juce::Colour (0xff070505)); g.fillEllipse (c.x - vr, c.y - vr, vr * 2, vr * 2);
        for (float rr = vr * 0.36f; rr < vr - 2; rr += 2.2f)
        {
            g.setColour (juce::Colour (0xff1c1414).withAlpha (0.6f));
            g.drawEllipse (c.x - rr, c.y - rr, rr * 2, rr * 2, 0.6f);
        }
        // brillo que gira con el disco
        juce::Path shine;
        shine.addPieSegment (c.x - vr, c.y - vr, vr * 2, vr * 2, ang + 0.3f, ang + 0.75f, 0.36f);
        g.setColour (juce::Colours::white.withAlpha (0.05f)); g.fillPath (shine);
        shine.clear();
        shine.addPieSegment (c.x - vr, c.y - vr, vr * 2, vr * 2, ang + 3.4f, ang + 3.85f, 0.36f);
        g.fillPath (shine);
        // etiqueta bordo
        const float lr = vr * 0.33f;
        g.setColour (accent); g.fillEllipse (c.x - lr, c.y - lr, lr * 2, lr * 2);
        g.setColour (onText.withAlpha (0.9f));
        g.saveState();
        g.addTransform (juce::AffineTransform::rotation (ang, c.x, c.y));
        g.setFont (font (lr * 0.32f, true, 0.2f));
        g.drawText ("zerofive", juce::Rectangle<float> (c.x - lr, c.y - lr * 0.55f, lr * 2, lr * 0.4f), juce::Justification::centred);
        g.setFont (font (lr * 0.18f, false, 0.3f));
        g.drawText ("33 1/3", juce::Rectangle<float> (c.x - lr, c.y + lr * 0.2f, lr * 2, lr * 0.3f), juce::Justification::centred);
        g.setColour (juce::Colour (0xffd8d0c0)); g.fillEllipse (c.x - 3, c.y - 3, 6, 6);
        // marca de cue (cinta blanca sobre el disco)
        g.setColour (juce::Colours::white.withAlpha (0.85f));
        g.drawLine (c.x + std::sin (ang) * lr * 1.05f, c.y - std::cos (ang) * lr * 1.05f,
                    c.x + std::sin (ang) * vr * 0.95f, c.y - std::cos (ang) * vr * 0.95f, 3.0f);
        g.restoreState();
        // brazo
        const juce::Point<float> pivot (disc.getRight() - R * 0.05f, disc.getY() + R * 0.12f);
        const juce::Point<float> tip (c.x + vr * 0.55f, c.y - vr * 0.25f);
        g.setColour (juce::Colour (0xffb9b0a2)); g.drawLine ({ pivot, tip }, 3.0f);
        g.setColour (juce::Colour (0xff3a3030)); g.fillEllipse (pivot.x - 9, pivot.y - 9, 18, 18);
        g.setColour (juce::Colour (0xffd8d0c0)); g.fillRoundedRectangle (tip.x - 6, tip.y - 4, 14, 9, 2);
        if (proc.idx ("pattern") == 15)
        {
            g.setColour (text.withAlpha (0.7f)); g.setFont (font (9.0f, true, 0.3f));
            g.drawText ("ARRASTRA EL DISCO", disc.withTrimmedTop (d * 0.86f), juce::Justification::centredTop);
        }
    }

    void mouseDown (const juce::MouseEvent& e) override { lastAng = angleOf (e.position); }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (proc.idx ("pattern") != 15) return;
        const float a = angleOf (e.position);
        float da = a - lastAng;
        if (da > juce::MathConstants<float>::pi) da -= juce::MathConstants<float>::twoPi;
        if (da < -juce::MathConstants<float>::pi) da += juce::MathConstants<float>::twoPi;
        lastAng = a;
        proc.manualPos = proc.manualPos.load() + da / juce::MathConstants<float>::twoPi * 1.8;
    }
    void mouseUp (const juce::MouseEvent&) override {}

private:
    TurntablistProcessor& proc;
    float lastAng = 0;
    float angleOf (juce::Point<float> p) const
    {
        const auto c = getLocalBounds().toFloat().getCentre();
        return std::atan2 (p.x - c.x, c.y - p.y);
    }
};

// Pantalla: plato + tecnica + vinilo capturado con la puaa + crossfader
class DeckDisplay : public juce::Component
{
public:
    explicit DeckDisplay (TurntablistProcessor& p) : proc (p), platter (p)
    {
        addAndMakeVisible (platter);
        xf.setSliderStyle (juce::Slider::LinearHorizontal);
        xf.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        xf.setTooltip ("Crossfader (en MANUAL lo manejas vos; en las tecnicas limita la apertura)");
        addAndMakeVisible (xf);
        xfAtt = std::make_unique<zf::SA> (p.apvts, "xfader", xf);
        xf.setLookAndFeel (&faderLook);
    }
    ~DeckDisplay() override { xf.setLookAndFeel (nullptr); }

    void push() { repaint(); platter.repaint(); }

    void resized() override
    {
        auto r = getLocalBounds().reduced (12);
        platter.setBounds (r.removeFromLeft (r.getHeight()));
        r.removeFromLeft (18);
        auto bottom = r.removeFromBottom (44);
        xfArea = bottom.toFloat();
        xf.setBounds (bottom.reduced (60, 6));
        area = r;
    }

    void paint (juce::Graphics& g) override
    {
        using namespace zfc;
        auto rr = getLocalBounds().toFloat();
        g.setColour (panel); g.fillRoundedRectangle (rr, 10.0f);
        g.setColour (line); g.drawRoundedRectangle (rr.reduced (0.5f), 10.0f, 1.0f);

        auto r = area.toFloat();
        auto top = r.removeFromTop (36);
        g.setColour (dim); g.setFont (font (9.0f, true, 0.35f));
        g.drawText ("TECHNIQUE", top.removeFromTop (12), juce::Justification::centredLeft);
        g.setColour (text); g.setFont (font (24.0f, true, 0.12f));
        g.drawText (TurntablistProcessor::patterns[proc.patternNow.load()], top, juce::Justification::centredLeft);
        g.setColour (proc.activeNow.load() ? accent : faint);
        g.setFont (font (10.0f, true, 0.3f));
        g.drawText (proc.activeNow.load() ? "SCRATCHING" : "WAITING", top, juce::Justification::centredRight);
        r.removeFromTop (8);

        // vinilo capturado
        auto wv = r.removeFromTop (r.getHeight() * 0.62f);
        g.setColour (juce::Colour (0xff0c0707)); g.fillRoundedRectangle (wv, 5.0f);
        g.setColour (line); g.drawRoundedRectangle (wv, 5.0f, 1.0f);
        const int N = (int) proc.wave.size();
        for (int i = 0; i < N; ++i)
        {
            const float x = wv.getX() + wv.getWidth() * i / N;
            const float h = juce::jlimit (0.0f, 1.0f, proc.wave[(size_t) i] * 1.6f) * wv.getHeight() * 0.45f;
            g.setColour (text.withAlpha (0.45f));
            g.fillRect (x, wv.getCentreY() - h, juce::jmax (1.0f, wv.getWidth() / N - 0.5f), h * 2);
        }
        const double vs = TurntablistProcessor::vinylSeconds;
        const float cueX = wv.getX() + wv.getWidth() * (float) ((vs - proc.val ("cue") * 0.001) / vs);
        g.setColour (accent); g.fillRect (cueX - 1, wv.getY(), 2.0f, wv.getHeight());
        g.setFont (font (8.5f, true, 0.3f));
        g.drawText ("CUE", juce::Rectangle<float> (cueX - 30, wv.getY() + 2, 26, 10), juce::Justification::centredRight);
        const float headX = cueX + wv.getWidth() * (float) (proc.platterPos.load() / vs);
        g.setColour (text); g.fillRect (headX - 1.0f, wv.getY(), 2.0f, wv.getHeight());

        // velocidad del plato y fader
        r.removeFromTop (8);
        auto spd = r.removeFromTop (18);
        g.setColour (dim); g.setFont (font (9.0f, true, 0.3f));
        g.drawText ("PLATTER", spd.removeFromLeft (70), juce::Justification::centredLeft);
        auto bar = spd.reduced (0, 5);
        g.setColour (bg); g.fillRoundedRectangle (bar, 3.0f);
        const float v = juce::jlimit (-3.0f, 3.0f, proc.speedNow.load()) / 3.0f;
        g.setColour (accent);
        const float cx = bar.getCentreX();
        g.fillRect (juce::jmin (cx, cx + v * bar.getWidth() * 0.5f), bar.getY(), std::abs (v) * bar.getWidth() * 0.5f, bar.getHeight());
        g.setColour (text); g.fillRect (cx - 0.5f, bar.getY() - 2, 1.0f, bar.getHeight() + 4);

        // crossfader
        g.setColour (dim); g.setFont (font (9.0f, true, 0.3f));
        g.drawText ("X-FADE", xfArea.withWidth (56), juce::Justification::centredLeft);
        const float fo = proc.faderNow.load();
        g.setColour (fo > 0.5f ? accent : faint);
        g.fillEllipse (xfArea.getRight() - 16, xfArea.getCentreY() - 5, 10, 10);
    }

private:
    struct FaderLook : public juce::LookAndFeel_V4
    {
        void drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float, float,
                               juce::Slider::SliderStyle, juce::Slider&) override
        {
            using namespace zfc;
            auto track = juce::Rectangle<float> ((float) x, y + h * 0.5f - 3, (float) w, 6);
            g.setColour (bg); g.fillRoundedRectangle (track, 3);
            g.setColour (line); g.drawRoundedRectangle (track, 3, 1);
            auto cap = juce::Rectangle<float> (pos - 14, (float) y + 2, 28, (float) h - 4);
            g.setColour (juce::Colour (0xff2a2020)); g.fillRoundedRectangle (cap, 4);
            g.setColour (text); g.fillRect (cap.getCentreX() - 1, cap.getY() + 3, 2.0f, cap.getHeight() - 6);
            g.setColour (lineHi); g.drawRoundedRectangle (cap, 4, 1);
        }
    } faderLook;

    TurntablistProcessor& proc;
    Platter platter;
    juce::Slider xf;
    std::unique_ptr<zf::SA> xfAtt;
    juce::Rectangle<int> area;
    juce::Rectangle<float> xfArea;
};

class TurntablistEditor : public zf::EditorBase
{
public:
    explicit TurntablistEditor (TurntablistProcessor& p)
        : EditorBase (p, "TURNTABLIST", "scratch machine",
            {
                { { "Tecnica", { "pattern" }, 2.6f, {}, "grid" },
                  { "Ritmo", { "stroke", "rate", "on" }, 1.6f },
                  { "Vinilo", { "cue", "capture", "capNow" }, 1.6f } },
                { { "Manos", { "human", "inertia", "cutIn", "hamster" }, 2.0f },
                  { "Cuando", { "when", "duck" }, 1.6f },
                  { "Sonido", { "needle", "noise", "crackle", "drive", "tone" }, 2.6f, { "tone" } },
                  { "Salida", { "scratch", "dry", "output" }, 1.6f, { "output" } } }
            }, 1340, 900, 0.36f),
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
    TurntablistProcessor& proc;
    DeckDisplay display;
    zf::Meter mIn { "IN" }, mOut { "OUT" };
};
