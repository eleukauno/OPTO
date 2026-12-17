#pragma once
#include "ZFEditor.h"
#include "Processor.h"

// Fader vertical de hardware: ranura, escala en dB a los costados y tapa con linea blanca
struct GraphicFader : public juce::Component, private juce::AudioProcessorValueTreeState::Listener, private juce::AsyncUpdater
{
    juce::AudioProcessorValueTreeState& st; juce::String pid; juce::String label;
    juce::RangedAudioParameter* p;
    float dragStart = 0, startVal = 0;

    GraphicFader (juce::AudioProcessorValueTreeState& s, juce::String id, juce::String lab)
        : st (s), pid (std::move (id)), label (std::move (lab)), p (s.getParameter (pid))
    {
        st.addParameterListener (pid, this);
        setRepaintsOnMouseActivity (true);
    }
    ~GraphicFader() override { st.removeParameterListener (pid, this); cancelPendingUpdate(); }
    void parameterChanged (const juce::String&, float) override { triggerAsyncUpdate(); }
    void handleAsyncUpdate() override { repaint(); }

    juce::Rectangle<float> track() const { auto r = getLocalBounds().toFloat(); return r.withTrimmedTop (26).withTrimmedBottom (30).reduced (0, 16); }
    float yOfNorm (float n) const { auto t = track(); return t.getBottom() - n * t.getHeight(); }

    void mouseDown (const juce::MouseEvent& e) override
    {
        p->beginChangeGesture();
        dragStart = e.position.y; startVal = p->getValue();
        // clic fuera de la tapa: salta a esa posicion
        if (std::abs (e.position.y - yOfNorm (startVal)) > 14)
        {
            startVal = juce::jlimit (0.0f, 1.0f, (track().getBottom() - e.position.y) / track().getHeight());
            p->setValueNotifyingHost (startVal);
        }
    }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        const float fine = e.mods.isShiftDown() ? 0.2f : 1.0f;
        p->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, startVal - (e.position.y - dragStart) / track().getHeight() * fine));
    }
    void mouseUp (const juce::MouseEvent&) override { p->endChangeGesture(); }
    void mouseDoubleClick (const juce::MouseEvent&) override { p->beginChangeGesture(); p->setValueNotifyingHost (p->getDefaultValue()); p->endChangeGesture(); }
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w) override
    {
        p->beginChangeGesture(); p->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, p->getValue() + w.deltaY * 0.05f)); p->endChangeGesture();
    }

    void paint (juce::Graphics& g) override
    {
        using namespace zfc;
        auto r = getLocalBounds().toFloat();
        auto t = track();
        const float cx = r.getCentreX();
        const float v = p->convertFrom0to1 (p->getValue());
        // valor arriba
        g.setColour (std::abs (v) > 0.05f ? engrave : engrave.withAlpha (0.55f));
        g.setFont (mono (13.0f));
        g.drawText ((v > 0.05f ? "+" : "") + juce::String (v, 1), r.withHeight (22), juce::Justification::centred);
        // escala
        g.setFont (font (10.5f, true));
        for (int db = -12; db <= 12; db += 3)
        {
            const float y = yOfNorm (p->convertTo0to1 ((float) db));
            const float w = db % 6 == 0 ? 11.0f : 6.0f;
            g.setColour (engrave.withAlpha (db == 0 ? 0.95f : 0.5f));
            g.drawLine (cx - 18 - w, y, cx - 18, y, db == 0 ? 1.6f : 1.0f);
            g.drawLine (cx + 18, y, cx + 18 + w, y, db == 0 ? 1.6f : 1.0f);
        }
        // ranura
        auto slot = juce::Rectangle<float> (cx - 3.5f, t.getY() - 6, 7, t.getHeight() + 12);
        g.setColour (juce::Colours::black.withAlpha (0.85f)); g.fillRoundedRectangle (slot, 3.5f);
        g.setColour (juce::Colours::white.withAlpha (0.12f)); g.drawLine (slot.getX(), slot.getBottom() + 1, slot.getRight(), slot.getBottom() + 1, 1.0f);
        // tapa
        const float y = yOfNorm (p->getValue());
        auto cap = juce::Rectangle<float> (cx - 17, y - 13, 34, 26);
        for (int i = 4; i >= 1; --i) { g.setColour (juce::Colours::black.withAlpha (0.1f)); g.fillRoundedRectangle (cap.translated (1.5f, 2.0f + i).expanded (i * 0.5f), 4); }
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff2c2e33), cap.getX(), cap.getY(), juce::Colour (0xff0a0b0d), cap.getX(), cap.getBottom(), false));
        g.fillRoundedRectangle (cap, 4);
        for (int k = 0; k < 4; ++k)   // estrias
        {
            const float yy = cap.getY() + 4 + k * 2.2f;
            g.setColour (juce::Colours::white.withAlpha (0.10f)); g.drawHorizontalLine ((int) yy, cap.getX() + 3, cap.getRight() - 3);
            g.setColour (juce::Colours::white.withAlpha (0.10f)); g.drawHorizontalLine ((int) (cap.getBottom() - 5 - k * 2.2f), cap.getX() + 3, cap.getRight() - 3);
        }
        g.setColour (juce::Colours::white); g.fillRect (cap.getX() + 2, y - 1.2f, cap.getWidth() - 4, 2.4f);
        g.setColour (juce::Colours::black.withAlpha (0.8f)); g.drawRoundedRectangle (cap, 4, 1.0f);
        if (isMouseOverOrDragging()) { g.setColour (juce::Colours::white.withAlpha (0.25f)); g.drawRoundedRectangle (cap.expanded (2), 5, 1.2f); }
        // frecuencia abajo
        g.setColour (engrave); g.setFont (font (15.0f, true, 0.04f));
        g.drawText (label, r.withTrimmedTop (r.getHeight() - 26), juce::Justification::centred);
    }
};

// Panel superior: VU de entrada, 10 faders, VU de salida
class GraphicPanel : public juce::Component
{
public:
    explicit GraphicPanel (HustleGraphicProcessor& p) : proc (p)
    {
        const char* labs[10] = { "31", "63", "125", "250", "500", "1K", "2K", "4K", "8K", "16K" };
        for (int i = 0; i < HustleGraphicProcessor::numBands; ++i)
            addAndMakeVisible (faders.add (new GraphicFader (p.apvts, HustleGraphicProcessor::bandId (i), labs[i])));
        addAndMakeVisible (vuIn); addAndMakeVisible (vuOut);
    }
    void tick()
    {
        vuIn.push (proc.mIn.take() + 8.0f);
        vuOut.push (proc.mOut.take() + 8.0f);
        const bool in = proc.on ("eqIn");
        for (auto* f : faders) f->setAlpha (in ? 1.0f : 0.45f);
        repaint (curveArea);
    }
    void resized() override
    {
        auto r = getLocalBounds().reduced (6);
        const int vuW = juce::roundToInt (r.getWidth() * 0.17f);
        vuIn.setBounds (r.removeFromLeft (vuW).withSizeKeepingCentre (vuW, juce::jmin (r.getHeight(), (int) (vuW * 0.78f))));
        vuOut.setBounds (r.removeFromRight (vuW).withSizeKeepingCentre (vuW, juce::jmin (r.getHeight(), (int) (vuW * 0.78f))));
        r.reduce (18, 0);
        bank = r;
        auto fr = r.withTrimmedTop (4);
        curveArea = fr.removeFromTop (54).reduced (20, 0);
        const int w = fr.getWidth() / faders.size();
        for (int i = 0; i < faders.size(); ++i) faders[i]->setBounds (fr.getX() + i * w, fr.getY(), w, fr.getHeight());
    }
    void paint (juce::Graphics& g) override
    {
        using namespace zfc;
        // placa del banco de faders (rebajada)
        auto b = bank.toFloat();
        g.setColour (juce::Colours::black.withAlpha (0.25f)); g.fillRoundedRectangle (b, 8);
        g.setColour (juce::Colours::black.withAlpha (0.5f)); g.drawLine (b.getX() + 8, b.getY() + 0.5f, b.getRight() - 8, b.getY() + 0.5f, 1.0f);
        g.setColour (juce::Colours::white.withAlpha (0.12f)); g.drawLine (b.getX() + 8, b.getBottom() - 0.5f, b.getRight() - 8, b.getBottom() - 0.5f, 1.0f);
        // curva resultante (pantalla chica)
        auto c = curveArea.toFloat();
        g.setColour (juce::Colour (0xff060d1f)); g.fillRoundedRectangle (c, 5);
        g.setColour (engrave.withAlpha (0.25f)); g.drawRoundedRectangle (c, 5, 1);
        auto pl = c.reduced (8, 6);
        g.setColour (engrave.withAlpha (0.15f)); g.drawHorizontalLine ((int) pl.getCentreY(), pl.getX(), pl.getRight());
        const double fs = 48000.0;
        zf::Biquad bq[12];
        for (int i = 0; i < 10; ++i)
        {
            const float gd = proc.val (HustleGraphicProcessor::bandId (i));
            if (i == 0 && proc.on ("loShelf")) bq[i].setLowShelf (fs, 45.0, gd, 0.7);
            else if (i == 9 && proc.on ("hiShelf")) bq[i].setHighShelf (fs, 11000.0, gd, 0.7);
            else bq[i].setPeak (fs, HustleGraphicProcessor::freqs[i], gd, HustleGraphicProcessor::bandQ (gd));
        }
        const float h = proc.val ("hpf"), l = proc.val ("lpf");
        if (h > 10.5f) bq[10].setHighPass (fs, h, 0.7071); else bq[10].setPassthrough();
        if (l < 21500.0f) bq[11].setLowPass (fs, l, 0.7071); else bq[11].setPassthrough();
        juce::Path path;
        const int N = (int) pl.getWidth();
        for (int i = 0; i <= N; ++i)
        {
            const double f = 20.0 * std::pow (1000.0, (double) i / N);
            double m = 1; for (auto& q : bq) m *= q.magnitude (f, fs);
            const float y = juce::jlimit (pl.getY(), pl.getBottom(), pl.getCentreY() - (float) (20 * std::log10 (m)) / 15.0f * pl.getHeight() * 0.5f);
            if (i == 0) path.startNewSubPath (pl.getX(), y); else path.lineTo (pl.getX() + i, y);
        }
        g.setColour (juce::Colour (0xff8fb4ff).withAlpha (proc.on ("eqIn") ? 1.0f : 0.35f));
        g.strokePath (path, juce::PathStrokeType (1.8f));
    }
private:
    HustleGraphicProcessor& proc;
    juce::OwnedArray<GraphicFader> faders;
    zf::VUMeter vuIn { "INPUT" }, vuOut { "OUTPUT" };
    juce::Rectangle<int> bank, curveArea;
};

class HustleGraphicEditor : public zf::EditorBase
{
public:
    explicit HustleGraphicEditor (HustleGraphicProcessor& p)
        : EditorBase (p, "HUSTLEQUALIZER", "10 band graphic equalizer",
            {
                { { "Input", { "input", "pol" }, 1.2f, { "input" }, "white" },
                  { "Filters", { "hpf", "lpf" }, 1.8f, {}, "black" },
                  { "Shelves", { "loShelf", "hiShelf", "eqIn" }, 1.5f, {} },
                  { "Analog", { "color", "analog", "os" }, 1.9f, {}, "white" },
                  { "Output", { "output" }, 1.0f, { "output" }, "white" } }
            }, 1340, 860, 0.66f),
          proc (p), panel (p)
    {
        setDisplay (&panel);
    }
    void tick() override { panel.tick(); }
private:
    HustleGraphicProcessor& proc;
    GraphicPanel panel;
};
