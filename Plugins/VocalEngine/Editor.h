#pragma once
#include "Processor.h"
#include "HustleKit.h"
#include "Assistant.h"
#include <set>

// =====================================================================================
//  ZF- VOCAL ENGINE: interfaz rojo y negro estilo hardware analogico
// =====================================================================================
namespace veui
{
    const juce::Colour bg (0xff080706), panelA (0xff151312), panelB (0xff0b0a09), line (0xff2a2624), text (0xffffffff), warm (0xffe9e2d6),
                       dim (0xff8a817a), red (0xffb3121a), redHi (0xffe8323a), redDeep (0xff4a0608), silver (0xff9a9693);

    inline juce::Font serif (float h, bool b = true, float k = 0.0f) { return zfc::serif (h, b, k); }
    inline juce::Font cond (float h, bool b = false) { return juce::Font (juce::FontOptions (b ? zfc::faceSemi() : zfc::faceMedium()).withHeight (h * 1.18f)); }

    // textura de metal gastado (se genera una vez)
    inline const juce::Image& grain()
    {
        static juce::Image img = []
        {
            juce::Image im (juce::Image::ARGB, 512, 512, true);
            juce::Random r (5);
            juce::Graphics g (im);
            for (int i = 0; i < 26000; ++i)
            {
                const float v = r.nextFloat();
                g.setColour ((v > 0.5f ? juce::Colours::white : juce::Colours::black).withAlpha (0.018f + r.nextFloat() * 0.03f));
                g.fillRect ((float) r.nextInt (512), (float) r.nextInt (512), 1.0f, 1.0f);
            }
            for (int i = 0; i < 150; ++i)   // rayones finos
            {
                const float x = r.nextFloat() * 512, y = r.nextFloat() * 512, a = r.nextFloat() * 6.28f, l = 6 + r.nextFloat() * 50;
                g.setColour (juce::Colours::white.withAlpha (0.02f + r.nextFloat() * 0.04f));
                g.drawLine (x, y, x + std::cos (a) * l, y + std::sin (a) * l, 0.6f);
            }
            return im;
        }();
        return img;
    }

    inline void screw (juce::Graphics& g, float x, float y, float r = 5.0f)
    {
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff5a5654), x - r, y - r, juce::Colour (0xff161413), x + r, y + r, false));
        g.fillEllipse (x - r, y - r, r * 2, r * 2);
        g.setColour (juce::Colours::black.withAlpha (0.7f)); g.drawEllipse (x - r, y - r, r * 2, r * 2, 0.8f);
        g.setColour (juce::Colour (0xff0a0908)); g.drawLine (x - r * 0.6f, y + r * 0.35f, x + r * 0.6f, y - r * 0.35f, 1.4f);
    }

    inline void metalPanel (juce::Graphics& g, juce::Rectangle<float> r, float corner = 6.0f, bool screws = true)
    {
        juce::Path p; p.addRoundedRectangle (r, corner);
        g.setColour (juce::Colours::black.withAlpha (0.6f)); g.fillRoundedRectangle (r.translated (0, 3), corner);
        g.setGradientFill (juce::ColourGradient (panelA, r.getX(), r.getY(), panelB, r.getX(), r.getBottom(), false));
        g.fillPath (p);
        {
            juce::Graphics::ScopedSaveState ss (g);
            g.reduceClipRegion (p);
            g.setTiledImageFill (grain(), (int) r.getX(), (int) r.getY(), 1.0f);
            g.fillPath (p);
        }
        g.setColour (juce::Colours::white.withAlpha (0.07f)); g.drawRoundedRectangle (r.reduced (0.5f), corner, 1.0f);
        g.setColour (juce::Colours::black.withAlpha (0.8f)); g.drawRoundedRectangle (r.reduced (1.5f), corner, 1.0f);
        if (screws)
        {
            screw (g, r.getX() + 10, r.getY() + 10); screw (g, r.getRight() - 10, r.getY() + 10);
            screw (g, r.getX() + 10, r.getBottom() - 10); screw (g, r.getRight() - 10, r.getBottom() - 10);
        }
    }

    inline void engraved (juce::Graphics& g, float x0, float x1, float y)
    {
        g.setColour (juce::Colours::black.withAlpha (0.9f)); g.drawLine (x0, y, x1, y, 1.0f);
        g.setColour (juce::Colours::white.withAlpha (0.16f)); g.drawLine (x0, y + 1, x1, y + 1, 1.0f);
    }

    inline void led (juce::Graphics& g, juce::Rectangle<float> r, bool on)
    {
        if (on)
        {
            for (int i = 4; i >= 1; --i) { g.setColour (redHi.withAlpha (0.08f * (5 - i))); g.fillRoundedRectangle (r.expanded ((float) i * 2.2f), 3.0f + i); }
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xffff6a6a), r.getCentreX(), r.getY(), juce::Colour (0xffb0080c), r.getCentreX(), r.getBottom(), false));
        }
        else g.setGradientFill (juce::ColourGradient (juce::Colour (0xff3a0b0c), r.getCentreX(), r.getY(), juce::Colour (0xff160405), r.getCentreX(), r.getBottom(), false));
        g.fillRoundedRectangle (r, 2.0f);
        g.setColour (juce::Colours::black); g.drawRoundedRectangle (r.expanded (1.5f), 2.5f, 1.5f);
        g.setColour (juce::Colours::white.withAlpha (on ? 0.5f : 0.1f)); g.fillRoundedRectangle (r.reduced (r.getWidth() * 0.25f, r.getHeight() * 0.3f).translated (0, -r.getHeight() * 0.18f), 1.0f);
    }

    // perilla: big = tapa roja, normal = metal negro con aro plateado
    inline void knob (juce::Graphics& g, juce::Rectangle<float> b, float pos, bool big, bool bipolar, bool ticks = true)
    {
        const float a0 = juce::MathConstants<float>::pi * 1.25f, a1 = juce::MathConstants<float>::pi * 2.75f, ang = a0 + pos * (a1 - a0);
        const auto c = b.getCentre(); const float R = juce::jmin (b.getWidth(), b.getHeight()) * 0.5f;
        auto pt = [&] (float a, float r) { return juce::Point<float> (c.x + std::sin (a) * r, c.y - std::cos (a) * r); };
        if (ticks)
            for (int i = 0; i <= 10; ++i)
            {
                const float a = a0 + (a1 - a0) * i / 10.0f;
                g.setColour (text.withAlpha (i == 0 || i == 10 || (bipolar && i == 5) ? 0.85f : 0.5f));
                g.drawLine ({ pt (a, R - 1), pt (a, R - 6) }, i % 5 == 0 ? 1.5f : 1.0f);
            }
        const float kr = R - 9;
        for (int i = 7; i >= 1; --i) { g.setColour (juce::Colours::black.withAlpha (0.12f)); g.fillEllipse (c.x - kr - i, c.y - kr - i + 4, (kr + i) * 2, (kr + i) * 2); }
        // falda metalica
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xffbdb8b3), c.x - kr, c.y - kr, juce::Colour (0xff2a2726), c.x + kr, c.y + kr, false));
        g.fillEllipse (c.x - kr, c.y - kr, kr * 2, kr * 2);
        // estriado
        g.setColour (juce::Colours::black.withAlpha (0.35f));
        for (int i = 0; i < 48; ++i) { const float a = i * juce::MathConstants<float>::twoPi / 48.0f; g.drawLine ({ pt (a, kr * 0.86f), pt (a, kr) }, 0.8f); }
        const float cr = kr * 0.8f;
        if (big)
        {
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xffd8262c), c.x - cr * 0.4f, c.y - cr * 0.7f, juce::Colour (0xff3a0204), c.x + cr * 0.5f, c.y + cr, true));
            g.fillEllipse (c.x - cr, c.y - cr, cr * 2, cr * 2);
        }
        else
        {
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xff3b3837), c.x - cr * 0.4f, c.y - cr * 0.8f, juce::Colour (0xff050505), c.x + cr * 0.6f, c.y + cr, true));
            g.fillEllipse (c.x - cr, c.y - cr, cr * 2, cr * 2);
            // cepillado concentrico
            for (int i = 1; i < 6; ++i) { g.setColour (juce::Colours::white.withAlpha (0.025f)); const float rr = cr * i / 6.0f; g.drawEllipse (c.x - rr, c.y - rr, rr * 2, rr * 2, 0.7f); }
        }
        g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (big ? 0.28f : 0.16f), c.x, c.y - cr, juce::Colours::white.withAlpha (0.0f), c.x, c.y, false));
        g.fillEllipse (c.x - cr * 0.78f, c.y - cr * 0.96f, cr * 1.56f, cr * 0.95f);
        g.setColour (juce::Colours::black.withAlpha (0.8f)); g.drawEllipse (c.x - cr, c.y - cr, cr * 2, cr * 2, 1.0f);
        g.setColour (juce::Colours::white);
        g.drawLine ({ pt (ang, cr * 0.25f), pt (ang, cr * 0.95f) }, juce::jmax (2.0f, kr * 0.09f));
    }

    inline void hustleEmblem (juce::Graphics& g, juce::Rectangle<float> r)
    {
        auto star = [&] (float cx, float cy, float rad)
        {
            juce::Path p; p.addStar ({ cx, cy }, 5, rad * 0.42f, rad, 0.0f);
            g.setColour (juce::Colours::white); g.fillPath (p);
        };
        const float cx = r.getCentreX(), s = juce::jmin (r.getWidth() / 200.0f, r.getHeight() / 170.0f);
        const float top = r.getY() + 8 * s;
        star (cx, top + 16 * s, 17 * s);
        // H de bloque
        const float hx = cx - 50 * s, hy = top + 38 * s, hw = 100 * s, hh = 112 * s, sw = 30 * s;
        juce::Path h;
        h.addRectangle (hx, hy, sw, hh); h.addRectangle (hx + hw - sw, hy, sw, hh); h.addRectangle (hx, hy + hh * 0.38f, hw, hh * 0.24f);
        h.addRectangle (hx - 8 * s, hy, sw + 16 * s, 8 * s); h.addRectangle (hx + hw - sw - 8 * s, hy, sw + 16 * s, 8 * s);
        h.addRectangle (hx - 8 * s, hy + hh - 8 * s, sw + 16 * s, 8 * s); h.addRectangle (hx + hw - sw - 8 * s, hy + hh - 8 * s, sw + 16 * s, 8 * s);
        g.setColour (juce::Colours::white); g.fillPath (h);
        g.setColour (juce::Colours::black); g.strokePath (h, juce::PathStrokeType (2.0f * s));
        juce::Path inner; inner.addRectangle (hx + 6 * s, hy + 10 * s, sw - 12 * s, hh - 20 * s); inner.addRectangle (hx + hw - sw + 6 * s, hy + 10 * s, sw - 12 * s, hh - 20 * s);
        g.strokePath (inner, juce::PathStrokeType (1.6f * s));
        star (hx - 24 * s, hy + 18 * s, 12 * s); star (hx + hw + 24 * s, hy + 18 * s, 12 * s);
        // letras HUSTLE
        juce::GlyphArrangement ga;
        ga.addFittedText (serif (44 * s, true), "HUSTLE", cx - 96 * s, hy + hh * 0.36f, 192 * s, 46 * s, juce::Justification::centred, 1);
        juce::Path tp; ga.createPath (tp);
        g.setColour (juce::Colours::white); g.strokePath (tp, juce::PathStrokeType (9.0f * s, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (juce::Colours::black); g.strokePath (tp, juce::PathStrokeType (5.0f * s, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (juce::Colours::white); g.fillPath (tp);
    }

    class Look : public juce::LookAndFeel_V4
    {
    public:
        Look()
        {
            setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff0e0c0b));
            setColour (juce::PopupMenu::textColourId, warm);
            setColour (juce::PopupMenu::highlightedBackgroundColourId, red);
            setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
            setColour (juce::TextEditor::textColourId, text);
            setColour (juce::TextEditor::backgroundColourId, juce::Colours::transparentBlack);
            setColour (juce::TextEditor::outlineColourId, juce::Colours::transparentBlack);
            setColour (juce::TextEditor::focusedOutlineColourId, juce::Colours::transparentBlack);
            setColour (juce::TextEditor::highlightColourId, red.withAlpha (0.5f));
            setColour (juce::CaretComponent::caretColourId, text);
            setColour (juce::AlertWindow::backgroundColourId, juce::Colour (0xff0e0c0b));
            setColour (juce::AlertWindow::textColourId, text);
            setColour (juce::AlertWindow::outlineColourId, red);
            setColour (juce::TextButton::buttonColourId, juce::Colour (0xff1e1a19));
            setColour (juce::TextButton::textColourOffId, text);
            setColour (juce::TooltipWindow::backgroundColourId, juce::Colour (0xff0e0c0b));
            setColour (juce::TooltipWindow::textColourId, text);
        }
        juce::Font getPopupMenuFont() override { return serif (17.0f, false); }
        juce::Font getTextButtonFont (juce::TextButton&, int) override { return serif (16.0f, true); }
        void drawPopupMenuBackground (juce::Graphics& g, int w, int h) override
        {
            g.fillAll (juce::Colour (0xff0e0c0b));
            g.setColour (red.withAlpha (0.6f)); g.drawRect (0, 0, w, h);
        }
        void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float, float, juce::Slider& s) override
        {
            knob (g, juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h), pos, s.getProperties().getWithDefault ("big", false),
                  s.getProperties().getWithDefault ("bipolar", false), s.getProperties().getWithDefault ("ticks", true));
        }
    };
}

// ------------------------------------------------------------------ control de un parametro de modulo
class ModControl : public juce::Component, private juce::Timer
{
public:
    ModControl (VocalEngineProcessor& p, int slot, int k, int type) : proc (p), param (p.apvts.getParameter ("s" + juce::String (slot) + "_p" + juce::String (k + 1))), d (ve::def (type).p[k])
    {
        if (d.ctl == ve::kKnob || d.ctl == ve::kBig)
        {
            slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
            slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
            slider.setScrollWheelEnabled (false);
            slider.getProperties().set ("big", d.ctl == ve::kBig);
            slider.getProperties().set ("bipolar", d.kind == 0 && d.a < 0 && d.b > 0);
            slider.setMouseDragSensitivity (220);
            addAndMakeVisible (slider);
            att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (p.apvts, param->getParameterID(), slider);
            slider.setDoubleClickReturnValue (true, d.def);
            slider.onValueChange = [this] { repaint(); };
            slider.onDragStart = [this] { dragging = true; repaint(); };
            slider.onDragEnd = [this] { dragging = false; repaint(); };
        }
        startTimerHz (15);
    }
    bool labelLeft = false; float knobSize = 70;
    void resized() override
    {
        if (! slider.isVisible()) return;
        auto r = getLocalBounds().toFloat();
        if (labelLeft) r.removeFromLeft (30);
        const float ks = juce::jmin (knobSize, r.getWidth(), r.getHeight() - (labelLeft ? 4.0f : 34.0f));
        slider.setBounds (juce::Rectangle<float> (r.getCentreX() - ks * 0.5f, r.getY() + (labelLeft ? (r.getHeight() - ks) * 0.5f : 2.0f), ks, ks).toNearestInt());
    }
    void paint (juce::Graphics& g) override
    {
        using namespace veui;
        auto r = getLocalBounds().toFloat();
        const float n = param->getValue();
        const juce::String val = ve::valueText (d, n);
        if (d.ctl == ve::kKnob || d.ctl == ve::kBig)
        {
            const auto kb = slider.getBounds().toFloat();
            const bool showVal = dragging || isMouseOverOrDragging (true);
            if (labelLeft)
            {
                g.setColour (text); g.setFont (serif (16.0f, true));
                g.drawText (d.label, juce::Rectangle<float> (0, kb.getY(), 34, kb.getHeight()), juce::Justification::centredLeft);
                if (showVal) { g.setColour (warm); g.setFont (cond (13.0f)); g.drawText (val, kb.withY (kb.getBottom() - 4).withHeight (14).expanded (20, 0), juce::Justification::centred); }
                return;
            }
            // escala en los extremos
            g.setColour (warm.withAlpha (0.8f)); g.setFont (cond (12.0f));
            if (d.kind != 2)
            {
                auto fmt = [] (float v) { return std::abs (v) >= 1000 ? juce::String (v / 1000.0f, 0) + "k" : juce::String (v, std::abs (v - std::round (v)) > 0.01f ? 1 : 0); };
                juce::String lo = fmt (d.a), hi = fmt (d.b);
                if (d.a < 0 && d.b > 0) hi = "+" + hi;
                g.drawText (lo, juce::Rectangle<float> (kb.getX() - 18, kb.getBottom() - 12, 30, 14), juce::Justification::centredRight);
                g.drawText (hi, juce::Rectangle<float> (kb.getRight() - 12, kb.getBottom() - 12, 30, 14), juce::Justification::centredLeft);
            }
            const juce::String lab (d.label);
            g.setColour (showVal ? redHi : text); g.setFont (serif (d.ctl == ve::kBig ? 18.0f : (lab.length() > 8 ? 12.5f : (lab.length() > 6 ? 14.0f : 15.5f)), true));
            g.drawFittedText (showVal ? val : lab, juce::Rectangle<float> (-4, kb.getBottom() + 4, r.getWidth() + 8, 22).toNearestInt(), juce::Justification::centred, 1, 0.9f);
        }
        else if (d.ctl == ve::kBox)
        {
            auto b = r.withSizeKeepingCentre (r.getWidth(), 26.0f);
            g.setColour (juce::Colour (0xff050404)); g.fillRoundedRectangle (b, 4);
            g.setColour (isMouseOver() ? red : juce::Colour (0xff3a3533)); g.drawRoundedRectangle (b.reduced (0.5f), 4, 1.2f);
            g.setColour (text); g.setFont (cond (15.0f, true));
            g.drawText (val, b, juce::Justification::centred);
        }
        else if (d.ctl == ve::kSeg)
        {
            g.setColour (text); g.setFont (serif (15.5f, true));
            g.drawText (d.label, r.removeFromTop (22), juce::Justification::centred);
            auto b = r.withSizeKeepingCentre (r.getWidth(), 30.0f);
            const int cnt = (int) d.ch.size(), cur = (int) ve::toReal (d, n);
            g.setColour (juce::Colour (0xff050404)); g.fillRoundedRectangle (b, 4);
            const float w = b.getWidth() / cnt;
            for (int i = 0; i < cnt; ++i)
            {
                auto c = juce::Rectangle<float> (b.getX() + i * w, b.getY(), w, b.getHeight()).reduced (2);
                if (i == cur) { g.setGradientFill (juce::ColourGradient (juce::Colour (0xffc01a20), c.getX(), c.getY(), juce::Colour (0xff5e070a), c.getX(), c.getBottom(), false)); g.fillRoundedRectangle (c, 3); }
                g.setColour (i == cur ? juce::Colours::white : warm.withAlpha (0.85f));
                g.setFont (cnt > 4 ? cond (13.0f, true) : serif (cnt > 3 ? 13.0f : 15.0f, true));
                g.drawFittedText (d.ch[(size_t) i], c.toNearestInt(), juce::Justification::centred, 1);
            }
            g.setColour (juce::Colour (0xff3a3533)); g.drawRoundedRectangle (b.reduced (0.5f), 4, 1.0f);
        }
        else   // menu
        {
            g.setColour (text); g.setFont (serif (14.5f, true));
            g.drawText (d.label, r.removeFromTop (20), juce::Justification::centred);
            auto b = r.withSizeKeepingCentre (r.getWidth(), 28.0f);
            g.setColour (juce::Colour (0xff050404)); g.fillRoundedRectangle (b, 4);
            g.setColour (isMouseOver() ? red : juce::Colour (0xff3a3533)); g.drawRoundedRectangle (b.reduced (0.5f), 4, 1.2f);
            g.setColour (text); g.setFont (cond (15.0f, true));
            g.drawFittedText (val, b.reduced (6, 0).withTrimmedRight (12).toNearestInt(), juce::Justification::centred, 1);
            juce::Path a; const float ax = b.getRight() - 12, ay = b.getCentreY();
            a.addTriangle (ax - 4, ay - 2, ax + 4, ay - 2, ax, ay + 3); g.setColour (redHi); g.fillPath (a);
        }
    }
    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { repaint(); }
    void mouseDown (const juce::MouseEvent& e) override
    {
        if (d.ctl == ve::kBox) { dragStart = param->getValue(); param->beginChangeGesture(); return; }
        if (d.ctl == ve::kSeg)
        {
            const int cnt = (int) d.ch.size(); auto r = getLocalBounds().toFloat(); r.removeFromTop (22);
            const int i = juce::jlimit (0, cnt - 1, (int) ((e.position.x - r.getX()) / (r.getWidth() / cnt)));
            set (cnt > 1 ? (float) i / (float) (cnt - 1) : 0.0f);
        }
        if (d.ctl == ve::kMenu)
        {
            juce::PopupMenu m; const int cur = (int) ve::toReal (d, param->getValue());
            for (int i = 0; i < (int) d.ch.size(); ++i) m.addItem (i + 1, d.ch[(size_t) i], true, i == cur);
            m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this), [this] (int r) { if (r > 0) set (d.ch.size() > 1 ? (float) (r - 1) / (float) (d.ch.size() - 1) : 0.0f); });
        }
    }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (d.ctl != ve::kBox) return;
        param->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, dragStart - (float) e.getDistanceFromDragStartY() / 260.0f));
        repaint();
    }
    void mouseUp (const juce::MouseEvent&) override { if (d.ctl == ve::kBox) param->endChangeGesture(); }
    void mouseDoubleClick (const juce::MouseEvent&) override { if (d.ctl == ve::kBox) set (d.def); }
private:
    void set (float n) { param->beginChangeGesture(); param->setValueNotifyingHost (n); param->endChangeGesture(); repaint(); }
    void timerCallback() override { const float v = param->getValue(); if (v != lastV) { lastV = v; repaint(); } }
    VocalEngineProcessor& proc; juce::RangedAudioParameter* param; const ve::ParamDef& d;
    juce::Slider slider; std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
    float dragStart = 0, lastV = -1; bool dragging = false;
};

// perilla ligada a un parametro real (master y efectos de abajo)
class PKnob : public juce::Component
{
public:
    PKnob (VocalEngineProcessor& p, const juce::String& id, const juce::String& lab, bool big = false, bool bip = false) : param (p.apvts.getParameter (id)), label (lab)
    {
        slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag); slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        slider.setScrollWheelEnabled (true); slider.getProperties().set ("big", big); slider.getProperties().set ("bipolar", bip);
        slider.setMouseDragSensitivity (220);
        addAndMakeVisible (slider);
        att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (p.apvts, id, slider);
        slider.setDoubleClickReturnValue (true, param->convertFrom0to1 (param->getDefaultValue()));
        slider.onValueChange = [this] { repaint(); };
    }
    juce::String loText, hiText; float labelH = 15.0f; bool labelBelow = true;
    void resized() override
    {
        auto r = getLocalBounds().toFloat(); r.removeFromBottom (labelH + 6);
        const float s = juce::jmin (r.getWidth(), r.getHeight());
        slider.setBounds (r.withSizeKeepingCentre (s, s).toNearestInt());
    }
    void paint (juce::Graphics& g) override
    {
        using namespace veui;
        const auto kb = slider.getBounds().toFloat();
        const bool hv = slider.isMouseOverOrDragging();
        g.setColour (hv ? redHi : text); g.setFont (serif (labelH, true));
        g.drawFittedText (hv ? param->getCurrentValueAsText() : label, juce::Rectangle<float> (-10, kb.getBottom() + 3, (float) getWidth() + 20, labelH + 4).toNearestInt(), juce::Justification::centred, 1);
        g.setColour (warm.withAlpha (0.8f)); g.setFont (cond (12.0f));
        if (loText.isNotEmpty()) g.drawText (loText, juce::Rectangle<float> (kb.getX() - 22, kb.getBottom() - 12, 34, 14), juce::Justification::centredRight);
        if (hiText.isNotEmpty()) g.drawText (hiText, juce::Rectangle<float> (kb.getRight() - 12, kb.getBottom() - 12, 34, 14), juce::Justification::centredLeft);
    }
    juce::Slider slider;
private:
    juce::RangedAudioParameter* param; juce::String label;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
};

// LED que prende y apaga un bool
class LedToggle : public juce::Component, private juce::Timer
{
public:
    LedToggle (VocalEngineProcessor& p, const juce::String& id, juce::String lab = {}, float fontH = 19.0f) : param (p.apvts.getParameter (id)), label (std::move (lab)), fh (fontH) { startTimerHz (12); }
    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        const bool on = param->getValue() > 0.5f;
        auto l = label.isEmpty() ? r.withSizeKeepingCentre (14, 14) : juce::Rectangle<float> (r.getX() + 2, r.getCentreY() - 7, 14, 14);
        veui::led (g, l, on);
        if (label.isNotEmpty()) { g.setColour (veui::text); g.setFont (veui::serif (fh, true)); g.drawFittedText (label, r.withTrimmedLeft (24).toNearestInt(), juce::Justification::centredLeft, 1, 0.85f); }
    }
    void mouseUp (const juce::MouseEvent& e) override { if (getLocalBounds().contains (e.getPosition())) { param->beginChangeGesture(); param->setValueNotifyingHost (param->getValue() > 0.5f ? 0.0f : 1.0f); param->endChangeGesture(); repaint(); } }
private:
    void timerCallback() override { const bool v = param->getValue() > 0.5f; if (v != last) { last = v; repaint(); } }
    juce::RangedAudioParameter* param; juce::String label; float fh = 19.0f; bool last = false;
};

class VocalEngineEditor;

// ------------------------------------------------------------------ tarjeta de modulo
class ModuleCard : public juce::Component
{
public:
    static constexpr int W = 186, H = 632;
    ModuleCard (VocalEngineEditor& ed, VocalEngineProcessor& p, int pos, int slot, int type);
    int pos, slot, type;
    void paint (juce::Graphics& g) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent& e) override;
    void mouseDrag (const juce::MouseEvent& e) override;
    void mouseUp (const juce::MouseEvent& e) override;
    void mouseDoubleClick (const juce::MouseEvent& e) override;
    void showMenu();
    float meterVal = 0;
private:
    VocalEngineEditor& editor; VocalEngineProcessor& proc;
    std::vector<std::unique_ptr<ModControl>> ctrls;
    struct Row { int kind; int a, b; float h; };   // 0 big, 1 seg, 2 menu (b puede ser otro menu), 3 knob+box, 4 par de perillas, 5 una perilla
    std::vector<Row> rows;
    bool dragging = false; int dragStartX = 0; float downRackX = 0, downScroll = 0;
    juce::Rectangle<int> ledR, menuR;
};

class AddCard : public juce::Component
{
public:
    std::function<void()> onClick;
    void paint (juce::Graphics& g) override
    {
        using namespace veui;
        auto r = getLocalBounds().toFloat().reduced (2);
        g.setColour (juce::Colour (0xff0c0b0a)); g.fillRoundedRectangle (r, 6);
        juce::Path p; p.addRoundedRectangle (r.reduced (4), 6);
        juce::Path dash; const float d[] = { 6, 5 }; juce::PathStrokeType (1.2f).createDashedStroke (dash, p, d, 2);
        g.setColour ((isMouseOver() ? redHi : dim).withAlpha (0.8f)); g.fillPath (dash);
        const auto c = r.getCentre().translated (0, -30);
        g.setColour (isMouseOver() ? redHi : warm); g.drawEllipse (c.x - 30, c.y - 30, 60, 60, 1.5f);
        g.drawLine (c.x - 14, c.y, c.x + 14, c.y, 2.5f); g.drawLine (c.x, c.y - 14, c.x, c.y + 14, 2.5f);
        g.setFont (serif (19.0f, true)); g.drawFittedText ("AGREGAR\nMODULO", juce::Rectangle<float> (r.getX(), c.y + 44, r.getWidth(), 50).toNearestInt(), juce::Justification::centred, 2);
    }
    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { repaint(); }
    void mouseUp (const juce::MouseEvent& e) override { if (getLocalBounds().contains (e.getPosition()) && onClick) onClick(); }
};

class ArrowBtn : public juce::Component
{
public:
    bool right = false, enabled = true; std::function<void()> onClick;
    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat().reduced (1);
        g.setColour (juce::Colour (0xff070606)); g.fillRoundedRectangle (r, r.getHeight() * 0.5f);
        g.setColour (enabled ? (isMouseOver() ? veui::redHi : veui::red) : juce::Colour (0xff2e2a28)); g.drawRoundedRectangle (r.reduced (0.5f), r.getHeight() * 0.5f, 1.4f);
        juce::Path p; const auto c = r.getCentre(); const float s = r.getHeight() * 0.22f;
        if (right) { p.startNewSubPath (c.x - s * 0.6f, c.y - s); p.lineTo (c.x + s * 0.6f, c.y); p.lineTo (c.x - s * 0.6f, c.y + s); }
        else { p.startNewSubPath (c.x + s * 0.6f, c.y - s); p.lineTo (c.x - s * 0.6f, c.y); p.lineTo (c.x + s * 0.6f, c.y + s); }
        g.setColour (enabled ? juce::Colours::white : veui::dim.withAlpha (0.5f)); g.strokePath (p, juce::PathStrokeType (2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { repaint(); }
    void mouseUp (const juce::MouseEvent& e) override { if (enabled && getLocalBounds().contains (e.getPosition()) && onClick) onClick(); }
};

// ------------------------------------------------------------------ rack horizontal desplazable
class RackView : public juce::Component, private juce::Timer
{
public:
    explicit RackView (VocalEngineEditor& e) : editor (e)
    {
        addAndMakeVisible (strip); strip.setInterceptsMouseClicks (false, true);
        left.right = false; right.right = true;
        left.onClick = [this] { scrollBy (-1); }; right.onClick = [this] { scrollBy (1); };
        startTimerHz (60);
    }
    static constexpr int step = ModuleCard::W + 8;
    std::vector<std::unique_ptr<ModuleCard>> cards; AddCard add;
    float scroll = 0, target = 0;
    int dragFrom = -1, dragTo = -1; float dragX = 0;

    int contentW() const { return (int) (cards.size() + (cards.size() < ve::kSlots ? 1 : 0)) * step - 8; }
    float maxScroll() const { return (float) juce::jmax (0, contentW() - getWidth()); }
    void scrollBy (int cardsN) { target = juce::jlimit (0.0f, maxScroll(), std::round ((target + cardsN * step) / step) * step); }
    void ensureVisible (int i) { const float x = (float) (i * step); if (x < target) target = x; else if (x + ModuleCard::W > target + getWidth()) target = x + ModuleCard::W - getWidth(); target = juce::jlimit (0.0f, maxScroll(), target); }
    void layoutStrip()
    {
        strip.setBounds (-juce::roundToInt (scroll), 0, juce::jmax (getWidth(), contentW()), getHeight());
        for (size_t i = 0; i < cards.size(); ++i)
        {
            auto& c = cards[i];
            if ((int) i == dragFrom) continue;
            int slotPos = (int) i;
            if (dragFrom >= 0 && dragTo >= 0)
            {
                if (dragFrom < dragTo && (int) i > dragFrom && (int) i <= dragTo) slotPos -= 1;
                if (dragFrom > dragTo && (int) i < dragFrom && (int) i >= dragTo) slotPos += 1;
            }
            c->setBounds (slotPos * step, 0, ModuleCard::W, ModuleCard::H);
        }
        if (dragFrom >= 0 && juce::isPositiveAndBelow (dragFrom, (int) cards.size())) { cards[(size_t) dragFrom]->setBounds ((int) dragX, -6, ModuleCard::W, ModuleCard::H); cards[(size_t) dragFrom]->toFront (false); }
        add.setVisible (cards.size() < ve::kSlots);
        add.setBounds ((int) cards.size() * step, 0, ModuleCard::W, ModuleCard::H);
        const bool over = maxScroll() > 0.5f;
        left.setVisible (over); right.setVisible (over);
        left.enabled = target > 0.5f; right.enabled = target < maxScroll() - 0.5f;
        left.repaint(); right.repaint();
        if (onScroll) onScroll();
    }
    void resized() override { layoutStrip(); }
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w) override
    {
        const float d = std::abs (w.deltaX) > std::abs (w.deltaY) ? -w.deltaX : -w.deltaY;
        target = juce::jlimit (0.0f, maxScroll(), target + d * 420.0f);
    }
    // arrastre de tarjetas
    void beginDrag (int from) { dragFrom = from; dragTo = from; dragX = (float) (from * step); }
    void moveDrag (float stripX)
    {
        dragX = juce::jlimit (0.0f, (float) ((cards.size() - 1) * step), stripX);
        dragTo = juce::jlimit (0, (int) cards.size() - 1, juce::roundToInt (dragX / step));
        const float vx = dragX - scroll;
        if (vx < 40) target = juce::jmax (0.0f, target - 14.0f);
        if (vx + ModuleCard::W > getWidth() - 40) target = juce::jmin (maxScroll(), target + 14.0f);
        layoutStrip();
    }
    int endDrag() { const int to = dragTo; dragFrom = dragTo = -1; layoutStrip(); return to; }
    void paintOverChildren (juce::Graphics& g) override
    {
        if (dragFrom >= 0 && dragTo >= 0)
        {
            const float x = dragTo * step - scroll + (dragTo > dragFrom ? ModuleCard::W + 4 : -4);
            g.setColour (veui::redHi.withAlpha (0.9f)); g.fillRect (x - 1.5f, 10.0f, 3.0f, (float) getHeight() - 20);
        }
    }
    juce::Component strip;
    ArrowBtn left, right;
    std::function<void()> onScroll;
private:
    void timerCallback() override
    {
        target = juce::jlimit (0.0f, maxScroll(), target);
        if (std::abs (target - scroll) > 0.3f) { scroll += (target - scroll) * 0.22f; layoutStrip(); }
        else if (scroll != target) { scroll = target; layoutStrip(); }
    }
    VocalEngineEditor& editor;
};

// ------------------------------------------------------------------ navegador de presets
class Browser : public juce::Component
{
public:
    explicit Browser (VocalEngineEditor& e, VocalEngineProcessor& p);
    void paint (juce::Graphics& g) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent& e) override;
    void mouseMove (const juce::MouseEvent& e) override { hover = rowAt (e.position.y); repaint(); }
    void mouseExit (const juce::MouseEvent&) override { hover = -1; repaint(); }
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w) override { scroll = juce::jlimit (0.0f, juce::jmax (0.0f, contentH - listArea().getHeight()), scroll - w.deltaY * 200.0f); repaint(); }
    void rebuild();
    void revealCurrent();
    juce::TextEditor search;
    juce::StringArray favorites; void saveFav(); void loadFav(); juce::File favFile() const;
    std::set<juce::String> open;
private:
    struct Item { int kind; juce::String text, key; int preset; };   // kind 0 carpeta, 1 preset de fabrica, 2 preset de usuario
    std::vector<Item> items; float scroll = 0, contentH = 0; int hover = -1;
    static constexpr float rowH = 30.0f;
    juce::Rectangle<float> listArea() const { return { 14.0f, 112.0f, (float) getWidth() - 28.0f, (float) getHeight() - 112.0f - 190.0f }; }
    int rowAt (float y) const { const auto a = listArea(); if (y < a.getY() || y > a.getBottom()) return -1; const int i = (int) ((y - a.getY() + scroll) / rowH); return i < (int) items.size() ? i : -1; }
    VocalEngineEditor& editor; VocalEngineProcessor& proc;
};

// ------------------------------------------------------------------ paneles superpuestos (avanzado / analisis)
class AdvancedPanel : public juce::Component
{
public:
    AdvancedPanel (VocalEngineEditor& e, VocalEngineProcessor& p) : editor (e), proc (p) {}
    void show (int pos);
    void paint (juce::Graphics& g) override;
    void resized() override;
    int pos = -1, slot = -1, type = 0;
    std::vector<std::unique_ptr<ModControl>> ctrls; std::unique_ptr<PKnob> mixK, trimK; std::unique_ptr<LedToggle> onT;
    hk::Btn closeB, randB, resetB, dupB, delB;
private:
    VocalEngineEditor& editor; VocalEngineProcessor& proc;
};

class AnalysisPanel : public juce::Component, private juce::Timer
{
public:
    AnalysisPanel (VocalEngineEditor& e, VocalEngineProcessor& p);
    void paint (juce::Graphics& g) override;
    void resized() override;
    void visibilityChanged() override { if (isVisible()) startTimerHz (20); else { stopTimer(); if (listener.active) listener.stop(); } }
    void mouseUp (const juce::MouseEvent& e) override;
    void send (const juce::String& text);
    hk::Btn closeB, calB, listenB, createB, styleB, sendB, refB; std::unique_ptr<juce::FileChooser> refChooser; std::unique_ptr<LedToggle> autoT;
    juce::TextEditor input;
    veai::Listener listener;
    int style = 0;
    struct Msg { bool user; juce::String text; };
    std::vector<Msg> log;
private:
    void timerCallback() override;
    juce::Rectangle<float> logArea() const { return { 500.0f, 150.0f, (float) getWidth() - 530.0f, (float) getHeight() - 290.0f }; }
    std::vector<std::pair<juce::Rectangle<float>, juce::String>> chips;
    int tick = 0;
    VocalEngineEditor& editor; VocalEngineProcessor& proc;
};

// ------------------------------------------------------------------ editor
class VocalEngineEditor : public hk::ScaledEditor, private juce::Timer
{
public:
    explicit VocalEngineEditor (VocalEngineProcessor& p);
    ~VocalEngineEditor() override { stopTimer(); content.setLookAndFeel (nullptr); juce::PopupMenu::dismissAllActiveMenus(); }
    void paintContent (juce::Graphics& g) override;
    void paintOverContent (juce::Graphics& g) override;
    void layoutContent() override;
    void rebuildRack();
    void showAddMenu (int insertPos);
    void openAdvanced (int pos) { analysis.setVisible (false); advanced.show (pos); advanced.setVisible (true); advanced.toFront (false); }
    void openAnalysis() { advanced.setVisible (false); analysis.setVisible (true); analysis.toFront (false); }
    void presetChanged();
    void loadFactory (int i) { proc.loadPreset (i); presetChanged(); }
    void loadUser (const juce::String& name) { if (proc.loadUser (name)) { proc.currentGenre = "USUARIO"; proc.syncTypeRef(); presetChanged(); } }
    void stepPreset (int d);
    void savePresetDialog();
    void saveChainDialog();
    void showSettings();
    bool isFavorite (const juce::String& n) const { return browser.favorites.contains (n); }
    void toggleFavorite (const juce::String& n) { if (browser.favorites.contains (n)) browser.favorites.removeString (n); else browser.favorites.add (n); browser.saveFav(); browser.rebuild(); repaint(); }

    VocalEngineProcessor& proc;
    veui::Look look;
    RackView rack { *this };
    Browser browser { *this, proc };
    AdvancedPanel advanced { *this, proc };
    AnalysisPanel analysis { *this, proc };
private:
    void timerCallback() override;
    void drawHeader (juce::Graphics& g);
    void drawMaster (juce::Graphics& g);
    void drawBottom (juce::Graphics& g);
    std::array<int, ve::kSlots> lastTypes {}; bool typesInit = false;
    hk::Btn prevB, nextB, starB, undoB, redoB, abB, saveB, gearB, anaB, gmB, clipB;
    std::unique_ptr<PKnob> outK, inK, pAmt, form, dTime, dFb, dMix, rSize, rMix, bAmt, width, mixK, dTone, rPre, rDamp;
    std::unique_ptr<LedToggle> pOn, dOn, rOn, bOn, power;
    std::unique_ptr<hk::Btn> keyB, dTypeB, rTypeB;
    int undoTick = 0;
    float vuNeedle = -20, mL = -100, mR = -100;
};

// =====================================================================================
//  implementacion
// =====================================================================================
inline ModuleCard::ModuleCard (VocalEngineEditor& ed, VocalEngineProcessor& p, int po, int sl, int ty) : pos (po), slot (sl), type (ty), editor (ed), proc (p)
{
    const auto& d = ve::def (type);
    for (int k = 0; k < d.n; ++k) { ctrls.push_back (std::make_unique<ModControl> (p, slot, k, type)); addAndMakeVisible (*ctrls.back()); }
    // filas
    for (int k = 0; k < d.n; ++k)
    {
        const int c = d.p[k].ctl;
        if (c == ve::kBig) rows.push_back ({ 0, k, -1, 150 });
        else if (c == ve::kSeg) rows.push_back ({ 1, k, -1, 62 });
        else if (c == ve::kMenu) { if (k + 1 < d.n && d.p[k + 1].ctl == ve::kMenu && d.n > 4) { rows.push_back ({ 2, k, k + 1, 54 }); ++k; } else rows.push_back ({ 2, k, -1, 54 }); }
        else if (c == ve::kKnob)
        {
            if (k + 1 < d.n && d.p[k + 1].ctl == ve::kBox) { rows.push_back ({ 3, k, k + 1, 92 }); ++k; }
            else if (k + 1 < d.n && d.p[k + 1].ctl == ve::kKnob && ! (k + 2 < d.n && d.p[k + 2].ctl == ve::kBox)) { rows.push_back ({ 4, k, k + 1, 104 }); ++k; }
            else rows.push_back ({ 5, k, -1, 104 });
        }
        else rows.push_back ({ 1, k, -1, 50 });   // caja suelta
    }
}

inline void ModuleCard::resized()
{
    ledR = { W / 2 - 9, 22, 18, 16 };
    menuR = { W - 36, 14, 24, 20 };
    float total = 0; for (auto& r : rows) total += r.h;
    const float top = 108, avail = (float) H - top - 46;
    const float sc = total > avail ? avail / total : 1.0f;
    const float gap = total < avail ? juce::jmin (22.0f, (avail - total) / (float) juce::jmax (1, (int) rows.size())) : 0.0f;
    float y = top + gap * 0.5f;
    for (auto& r : rows)
    {
        const float h = r.h * sc;
        const juce::Rectangle<float> row (12, y, (float) W - 24, h);
        if (r.kind == 0) { ctrls[(size_t) r.a]->knobSize = 100 * sc; ctrls[(size_t) r.a]->setBounds (row.toNearestInt()); }
        else if (r.kind == 1) ctrls[(size_t) r.a]->setBounds (row.reduced (4, 4).toNearestInt());
        else if (r.kind == 2)
        {
            if (r.b < 0) ctrls[(size_t) r.a]->setBounds (row.reduced (10, 2).toNearestInt());
            else { ctrls[(size_t) r.a]->setBounds (row.withWidth (row.getWidth() * 0.5f).reduced (3, 2).toNearestInt()); ctrls[(size_t) r.b]->setBounds (row.withTrimmedLeft (row.getWidth() * 0.5f).reduced (3, 2).toNearestInt()); }
        }
        else if (r.kind == 3)
        {
            auto& k = *ctrls[(size_t) r.a]; k.labelLeft = juce::String (ve::def (type).p[r.a].label).length() <= 3; k.knobSize = (k.labelLeft ? 62.0f : 54.0f) * sc;
            k.setBounds (row.withWidth (row.getWidth() * 0.62f).toNearestInt());
            ctrls[(size_t) r.b]->setBounds (row.withTrimmedLeft (row.getWidth() * 0.62f).reduced (2, 0).toNearestInt());
        }
        else if (r.kind == 4)
        {
            ctrls[(size_t) r.a]->knobSize = 62 * sc; ctrls[(size_t) r.b]->knobSize = 62 * sc;
            ctrls[(size_t) r.a]->setBounds (row.withWidth (row.getWidth() * 0.5f).toNearestInt());
            ctrls[(size_t) r.b]->setBounds (row.withTrimmedLeft (row.getWidth() * 0.5f).toNearestInt());
        }
        else { ctrls[(size_t) r.a]->knobSize = 66 * sc; ctrls[(size_t) r.a]->setBounds (row.toNearestInt()); }
        y += h + gap;
    }
}

inline void ModuleCard::paint (juce::Graphics& g)
{
    using namespace veui;
    auto r = getLocalBounds().toFloat();
    metalPanel (g, r.reduced (1), 6.0f);
    const auto& d = ve::def (type);
    const bool on = proc.apvts.getRawParameterValue (proc.pid (slot, "on"))->load() > 0.5f;
    led (g, ledR.toFloat(), on);
    g.setColour (on ? text : dim); g.setFont (serif (d.title[0] != 0 && juce::String (d.title).length() > 10 ? 19.0f : 22.0f, true));
    g.drawFittedText (d.title, juce::Rectangle<int> (8, 52, W - 16, 32), juce::Justification::centred, 1);
    engraved (g, 18, (float) W - 18, 94);
    // menu (tres puntos)
    g.setColour (isMouseOver (true) ? redHi : dim);
    for (int i = 0; i < 3; ++i) g.fillEllipse ((float) menuR.getX() + 5 + i * 6, (float) menuR.getCentreY() - 1.5f, 3, 3);
    // reduccion de ganancia (dinamica)
    if (d.cat == 2 || type == ve::T_DE_ESSER || type == ve::T_VOCAL_LIMITER || type == ve::T_PEAK_CONTROLLER || type == ve::T_DYNAMIC_EQ)
    {
        auto m = juce::Rectangle<float> (22, (float) H - 36, (float) W - 44, 7);
        g.setColour (juce::Colour (0xff050404)); g.fillRoundedRectangle (m, 2);
        const float f = juce::jlimit (0.0f, 1.0f, std::abs (meterVal) / 18.0f);
        g.setColour (red); g.fillRoundedRectangle (m.withWidth (m.getWidth() * f), 2);
        g.setColour (dim); g.setFont (cond (11.0f)); g.drawText ("GR", m.translated (0, -13).withHeight (12), juce::Justification::centredLeft);
        g.drawText (juce::String (std::abs (meterVal), 1) + " dB", m.translated (0, -13).withHeight (12), juce::Justification::centredRight);
    }
    if (! on) { g.setColour (juce::Colours::black.withAlpha (0.42f)); g.fillRoundedRectangle (r.reduced (3).withTrimmedTop (100), 6); }
}

inline void ModuleCard::mouseDown (const juce::MouseEvent& e)
{
    const auto p = e.getPosition();
    if (ledR.expanded (8).contains (p))
    {
        auto* prm = proc.apvts.getParameter (proc.pid (slot, "on"));
        prm->beginChangeGesture(); prm->setValueNotifyingHost (prm->getValue() > 0.5f ? 0.0f : 1.0f); prm->endChangeGesture(); repaint();
        return;
    }
    if (menuR.expanded (6).contains (p) || e.mods.isPopupMenu()) { showMenu(); return; }
    dragStartX = p.x; dragging = false;
    downRackX = e.getEventRelativeTo (&editor.rack).position.x; downScroll = editor.rack.scroll;
}

inline void ModuleCard::mouseDrag (const juce::MouseEvent& e)
{
    if (e.mouseDownPosition.y > 100 || ledR.expanded (8).contains (e.mouseDownPosition.toInt())) return;
    auto& rv = editor.rack;
    if (! dragging && e.getDistanceFromDragStart() > 6) { dragging = true; rv.beginDrag (pos); }
    if (dragging) rv.moveDrag ((float) (pos * RackView::step) + (e.getEventRelativeTo (&rv).position.x - downRackX) + (rv.scroll - downScroll));
}

inline void ModuleCard::mouseUp (const juce::MouseEvent&)
{
    if (dragging)
    {
        dragging = false;
        const int to = editor.rack.endDrag();
        if (to >= 0 && to != pos) { proc.moveModule (pos, to); editor.rebuildRack(); }
    }
}

inline void ModuleCard::mouseDoubleClick (const juce::MouseEvent& e) { if (e.position.y < 100) editor.openAdvanced (pos); }

inline void ModuleCard::showMenu()
{
    juce::PopupMenu m, rep;
    for (int c = 0; c < 7; ++c)
    {
        juce::PopupMenu sub;
        for (int t = 1; t < ve::T_COUNT; ++t) if (ve::kMods[t].cat == c) sub.addItem (1000 + t, ve::kMods[t].name, true, t == type);
        rep.addSubMenu (ve::kCategories[c], sub);
    }
    const bool on = proc.apvts.getRawParameterValue (proc.pid (slot, "on"))->load() > 0.5f;
    m.addSectionHeader (ve::kMods[type].name);
    m.addItem (1, "Controles avanzados...");
    m.addItem (2, on ? "Bypass" : "Activar");
    m.addItem (3, "Duplicar", (int) proc.readChain().size() < ve::kSlots);
    m.addItem (4, "Randomizar este modulo");
    m.addItem (5, "Valores por defecto");
    m.addSubMenu ("Reemplazar por", rep);
    m.addItem (8, "Insertar modulo despues...", (int) proc.readChain().size() < ve::kSlots);
    m.addSeparator();
    m.addItem (6, "Mover a la izquierda", pos > 0);
    m.addItem (7, "Mover a la derecha", pos < (int) proc.readChain().size() - 1);
    m.addSeparator();
    m.addItem (9, "Quitar");
    juce::Component::SafePointer<VocalEngineEditor> ed (&editor);
    const int ps = pos;
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this), [ed, ps] (int r)
    {
        if (ed == nullptr || r == 0) return;
        auto& p = ed->proc;
        if (r == 1) { ed->openAdvanced (ps); return; }
        if (r == 2) { const int s = p.slotIndexOf (ps); if (s >= 0) { auto* prm = p.apvts.getParameter (p.pid (s, "on")); prm->beginChangeGesture(); prm->setValueNotifyingHost (prm->getValue() > 0.5f ? 0.0f : 1.0f); prm->endChangeGesture(); } }
        else if (r == 3) p.duplicateModule (ps);
        else if (r == 4) p.randomizeModule (ps);
        else if (r == 5) p.resetModule (ps);
        else if (r == 6) p.moveModule (ps, ps - 1);
        else if (r == 7) p.moveModule (ps, ps + 1);
        else if (r == 8) { ed->showAddMenu (ps + 1); return; }
        else if (r == 9) p.removeModule (ps);
        else if (r > 1000) p.replaceModule (ps, r - 1000);
        ed->rebuildRack();
    });
}

// ------------------------------------------------------------------ navegador
inline Browser::Browser (VocalEngineEditor& e, VocalEngineProcessor& p) : editor (e), proc (p)
{
    search.setFont (veui::serif (17.0f, false));
    search.setTextToShowWhenEmpty ("Buscar preset...", veui::dim);
    search.setIndents (34, 8);
    search.onTextChange = [this] { scroll = 0; rebuild(); };
    addAndMakeVisible (search);
    loadFav();
    open.insert (proc.currentGenre);
    rebuild();
}

inline juce::File Browser::favFile() const
{
    auto d = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("zerofive").getChildFile ("VOCAL ENGINE");
    d.createDirectory();
    return d.getChildFile ("favoritos.txt");
}
inline void Browser::loadFav() { favorites.clear(); favorites.addLines (favFile().loadFileAsString()); favorites.removeEmptyStrings(); }
inline void Browser::saveFav() { favFile().replaceWithText (favorites.joinIntoString ("\n")); }

inline void Browser::rebuild()
{
    items.clear();
    const auto& info = VocalEngineProcessor::presetInfo();
    const auto q = search.getText().trim().toLowerCase();
    if (q.isNotEmpty())
    {
        for (int i = 0; i < (int) info.size(); ++i)
        {
            const juce::String hay = (juce::String (info[(size_t) i].name) + " " + info[(size_t) i].genre + " " + info[(size_t) i].voice + " " + info[(size_t) i].chain).toLowerCase();
            if (hay.contains (q)) items.push_back ({ 1, info[(size_t) i].name, {}, i });
        }
        for (auto& u : proc.userPresets()) if (u.toLowerCase().contains (q)) items.push_back ({ 2, u, {}, -1 });
    }
    else
    {
        auto folder = [&] (const juce::String& name, const juce::String& key, std::function<void()> fill)
        {
            items.push_back ({ 0, name, key, -1 });
            if (open.count (key)) fill();
        };
        folder ("Favoritos", "#FAV", [&] { for (auto& f : favorites) { const int i = proc.findPreset (f); if (i >= 0) items.push_back ({ 1, f, {}, i }); else items.push_back ({ 2, f, {}, -1 }); } });
        folder ("Recientes", "#REC", [&] { for (auto& f : proc.recent) { const int i = proc.findPreset (f); if (i >= 0) items.push_back ({ 1, f, {}, i }); } });
        static const char* genres[] = { "RAP", "TRAP", "RNB", "POP", "REGGAETON", "HYPERPOP / JERK / RAGETRAP" };
        static const char* titles[] = { "Rap", "Trap", "RnB", "Pop", "Reggaeton", "Hyperpop / Jerk / Ragetrap" };
        for (int gi = 0; gi < 6; ++gi)
        {
            const juce::String gn (genres[gi]);
            const juce::String title (titles[gi]);
            folder (title, gn, [&] { for (int i = 0; i < (int) info.size(); ++i) if (gn == info[(size_t) i].genre) items.push_back ({ 1, info[(size_t) i].name, {}, i }); });
        }
        folder ("Usuario", "#USR", [&] { for (auto& u : proc.userPresets()) items.push_back ({ 2, u, {}, -1 }); });
    }
    contentH = (float) items.size() * rowH;
    scroll = juce::jlimit (0.0f, juce::jmax (0.0f, contentH - listArea().getHeight()), scroll);
    repaint();
}

inline void Browser::revealCurrent()
{
    open.insert (proc.currentGenre == "USUARIO" ? juce::String ("#USR") : proc.currentGenre);
    rebuild();
    for (size_t i = 0; i < items.size(); ++i)
        if (items[i].kind != 0 && items[i].text == proc.currentName)
        {
            const float y = (float) i * rowH, h = listArea().getHeight();
            if (y < scroll || y + rowH > scroll + h) scroll = juce::jlimit (0.0f, juce::jmax (0.0f, contentH - h), y - h * 0.35f);
            break;
        }
    repaint();
}

inline void Browser::resized() { search.setBounds (18, 66, getWidth() - 36, 38); }

inline void Browser::paint (juce::Graphics& g)
{
    using namespace veui;
    auto r = getLocalBounds().toFloat();
    metalPanel (g, r, 6.0f);
    g.setColour (text); g.setFont (serif (24.0f, true, 0.32f)); g.drawText ("PRESETS", juce::Rectangle<float> (22, 18, r.getWidth() - 40, 34), juce::Justification::centredLeft);
    // buscador
    auto sb = search.getBounds().toFloat();
    g.setColour (juce::Colour (0xff050404)); g.fillRoundedRectangle (sb, 5);
    g.setColour (search.hasKeyboardFocus (true) ? red : juce::Colour (0xff6a6360)); g.drawRoundedRectangle (sb.reduced (0.5f), 5, 1.2f);
    g.setColour (warm); g.drawEllipse (sb.getX() + 11, sb.getCentreY() - 8, 12, 12, 1.6f); g.drawLine (sb.getX() + 21, sb.getCentreY() + 2, sb.getX() + 26, sb.getCentreY() + 7, 1.8f);
    engraved (g, 16, r.getWidth() - 16, 104 + 4);
    // lista
    const auto la = listArea();
    {
        juce::Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (la.toNearestInt());
        for (int i = 0; i < (int) items.size(); ++i)
        {
            const auto& it = items[(size_t) i];
            const auto row = juce::Rectangle<float> (la.getX(), la.getY() + i * rowH - scroll, la.getWidth(), rowH);
            if (row.getBottom() < la.getY() || row.getY() > la.getBottom()) continue;
            if (it.kind == 0)
            {
                const bool o = open.count (it.key) > 0;
                juce::Path tri; const float tx = row.getX() + 8, ty = row.getCentreY();
                if (o) tri.addTriangle (tx - 5, ty - 3, tx + 5, ty - 3, tx, ty + 4); else tri.addTriangle (tx - 3, ty - 5, tx - 3, ty + 5, tx + 4, ty);
                g.setColour (text); g.fillPath (tri);
                auto fr = juce::Rectangle<float> (row.getX() + 24, ty - 7, 20, 14);
                g.setColour (it.key == "#FAV" ? redHi : warm);
                if (it.key == "#FAV") { juce::Path s; s.addStar (fr.getCentre(), 5, 3.5f, 8.0f); g.fillPath (s); }
                else { g.fillRoundedRectangle (fr.withTrimmedTop (3), 2); g.fillRoundedRectangle (fr.withWidth (9).withHeight (5), 1.5f); }
                g.setColour (i == hover ? redHi : text); g.setFont (serif (19.0f, true));
                g.drawText (it.text, row.withTrimmedLeft (52), juce::Justification::centredLeft);
                g.setColour (juce::Colours::white.withAlpha (0.08f)); g.drawLine (row.getX(), row.getBottom() - 0.5f, row.getRight(), row.getBottom() - 0.5f, 1.0f);
            }
            else
            {
                const bool sel = it.text == proc.currentName;
                const bool nested = search.getText().isEmpty();
                auto rr = row.reduced (2, 2).withTrimmedLeft (nested ? 18.0f : 0.0f);
                if (sel) { g.setGradientFill (juce::ColourGradient (juce::Colour (0xff6e0b10), rr.getX(), 0, juce::Colour (0xff3a0507), rr.getRight(), 0, false)); g.fillRoundedRectangle (rr, 3); g.setColour (red.withAlpha (0.7f)); g.drawRoundedRectangle (rr, 3, 1.0f); }
                else if (i == hover) { g.setColour (juce::Colours::white.withAlpha (0.05f)); g.fillRoundedRectangle (rr, 3); }
                g.setColour (sel ? juce::Colours::white : warm); g.setFont (serif (16.5f, sel));
                g.drawFittedText (it.text, rr.withTrimmedLeft (8).withTrimmedRight (26).toNearestInt(), juce::Justification::centredLeft, 1);
                const bool fav = favorites.contains (it.text);
                if (fav || sel || i == hover)
                {
                    juce::Path s; s.addStar ({ rr.getRight() - 13, rr.getCentreY() }, 5, 3.2f, 7.5f);
                    if (fav) { g.setColour (sel ? juce::Colours::white : redHi); g.fillPath (s); } else { g.setColour (warm.withAlpha (0.8f)); g.strokePath (s, juce::PathStrokeType (1.2f)); }
                }
            }
        }
    }
    if (contentH > la.getHeight())
    {
        const float th = la.getHeight() * la.getHeight() / contentH, ty = la.getY() + (la.getHeight() - th) * scroll / juce::jmax (1.0f, contentH - la.getHeight());
        g.setColour (red.withAlpha (0.6f)); g.fillRoundedRectangle (r.getWidth() - 9, ty, 3, th, 1.5f);
    }
    hustleEmblem (g, juce::Rectangle<float> (20, r.getHeight() - 186, r.getWidth() - 40, 172));
}

inline void Browser::mouseDown (const juce::MouseEvent& e)
{
    const int i = rowAt (e.position.y);
    if (i < 0) return;
    const auto it = items[(size_t) i];
    if (it.kind == 0) { if (open.count (it.key)) open.erase (it.key); else open.insert (it.key); rebuild(); return; }
    const auto la = listArea();
    if (e.position.x > la.getRight() - 28) { editor.toggleFavorite (it.text); return; }
    if (it.kind == 1) editor.loadFactory (it.preset);
    else editor.loadUser (it.text);
    if (e.mods.isPopupMenu() && it.kind == 2)
    {
        juce::PopupMenu m; m.addItem (1, "Borrar preset de usuario");
        const juce::String name = it.text;
        juce::Component::SafePointer<Browser> sp (this);
        m.showMenuAsync ({}, [sp, name] (int r) { if (sp != nullptr && r == 1) { sp->proc.deleteUser (name); sp->rebuild(); } });
    }
}

// ------------------------------------------------------------------ panel avanzado
inline void AdvancedPanel::show (int p)
{
    pos = p; slot = proc.slotIndexOf (p);
    ctrls.clear(); mixK.reset(); trimK.reset(); onT.reset();
    if (slot < 0) { setVisible (false); return; }
    type = (int) std::lround (proc.apvts.getRawParameterValue (proc.pid (slot, "type"))->load());
    const auto& d = ve::def (type);
    for (int k = 0; k < d.n; ++k) { ctrls.push_back (std::make_unique<ModControl> (proc, slot, k, type)); addAndMakeVisible (*ctrls.back()); }
    mixK = std::make_unique<PKnob> (proc, proc.pid (slot, "mix"), "MIX", true); addAndMakeVisible (*mixK);
    trimK = std::make_unique<PKnob> (proc, proc.pid (slot, "trim"), "OUTPUT", false, true); addAndMakeVisible (*trimK);
    onT = std::make_unique<LedToggle> (proc, proc.pid (slot, "on"), "ACTIVO"); addAndMakeVisible (*onT);
    auto btn = [this] (hk::Btn& b, const juce::String& t, std::function<void()> f)
    {
        b.draw = [t] (juce::Graphics& g, juce::Rectangle<float> r, bool h, bool) { g.setColour (juce::Colour (0xff050404)); g.fillRoundedRectangle (r, 4); g.setColour (h ? veui::redHi : juce::Colour (0xff4a4442)); g.drawRoundedRectangle (r.reduced (0.5f), 4, 1.2f); g.setColour (veui::text); g.setFont (veui::serif (15.0f, true)); g.drawText (t, r, juce::Justification::centred); };
        b.onClick = std::move (f); addAndMakeVisible (b);
    };
    juce::Component::SafePointer<VocalEngineEditor> ed (&editor);
    btn (closeB, "CERRAR", [this] { setVisible (false); });
    btn (randB, "RANDOMIZAR", [this, ed] { proc.randomizeModule (pos); if (ed) ed->rebuildRack(); show (pos); });
    btn (resetB, "POR DEFECTO", [this, ed] { proc.resetModule (pos); if (ed) ed->rebuildRack(); show (pos); });
    btn (dupB, "DUPLICAR", [this, ed] { proc.duplicateModule (pos); if (ed) ed->rebuildRack(); setVisible (false); });
    btn (delB, "QUITAR", [this, ed] { proc.removeModule (pos); if (ed) ed->rebuildRack(); setVisible (false); });
    resized(); repaint();
}

inline void AdvancedPanel::resized()
{
    auto r = getLocalBounds().reduced (30);
    const int n = (int) ctrls.size();
    const int cols = 4; const float cw = (r.getWidth() - 230.0f) / cols, rh = 170.0f;
    for (int k = 0; k < n; ++k)
    {
        const auto& d = ve::def (type).p[k];
        const float x = r.getX() + (k % cols) * cw, y = r.getY() + 110.0f + (k / cols) * rh;
        auto cell = juce::Rectangle<float> (x, y, cw, rh).reduced (12, 6);
        auto& c = *ctrls[(size_t) k];
        c.labelLeft = false; c.knobSize = 104;
        if (d.ctl == ve::kSeg || d.ctl == ve::kMenu || d.ctl == ve::kBox) c.setBounds (cell.withSizeKeepingCentre (cell.getWidth(), d.ctl == ve::kSeg ? 60.0f : 56.0f).toNearestInt());
        else c.setBounds (cell.toNearestInt());
    }
    auto side = juce::Rectangle<int> (r.getRight() - 200, r.getY() + 100, 200, 400);
    if (onT) onT->setBounds (side.removeFromTop (34).reduced (10, 2));
    if (mixK) mixK->setBounds (side.removeFromTop (150).reduced (30, 6));
    if (trimK) trimK->setBounds (side.removeFromTop (130).reduced (40, 6));
    auto bb = juce::Rectangle<int> (r.getX(), r.getBottom() - 40, r.getWidth(), 40);
    for (auto* b : { &randB, &resetB, &dupB, &delB }) { b->setBounds (bb.removeFromLeft (150).reduced (4, 0)); }
    closeB.setBounds (bb.removeFromRight (140).reduced (4, 0));
}

inline void AdvancedPanel::paint (juce::Graphics& g)
{
    using namespace veui;
    auto r = getLocalBounds().toFloat();
    g.setColour (juce::Colours::black.withAlpha (0.6f)); g.fillRect (r);
    metalPanel (g, r.reduced (8), 8.0f);
    g.setColour (red.withAlpha (0.6f)); g.drawRoundedRectangle (r.reduced (8.5f), 8, 1.2f);
    if (slot < 0) return;
    const auto& d = ve::def (type);
    g.setColour (text); g.setFont (serif (30.0f, true, 0.06f)); g.drawText (d.name, juce::Rectangle<float> (40, 30, r.getWidth() - 80, 40), juce::Justification::centredLeft);
    g.setColour (warm.withAlpha (0.85f)); g.setFont (serif (17.0f, false)); g.drawFittedText (d.desc, juce::Rectangle<int> (40, 72, (int) r.getWidth() - 300, 40), juce::Justification::topLeft, 2);
    g.setColour (dim); g.setFont (cond (14.0f)); g.drawText ("MODULO " + juce::String (pos + 1) + "  /  " + ve::kCategories[d.cat], juce::Rectangle<float> (r.getWidth() - 360, 34, 320, 30), juce::Justification::centredRight);
    engraved (g, 36, r.getWidth() - 36, 120);
    g.setColour (juce::Colours::white.withAlpha (0.06f)); g.drawLine (r.getWidth() - 245, 130, r.getWidth() - 245, r.getHeight() - 90, 1.0f);
}

// ------------------------------------------------------------------ panel de analisis
inline AnalysisPanel::AnalysisPanel (VocalEngineEditor& e, VocalEngineProcessor& p) : listener (p), editor (e), proc (p)
{
    auto btn = [this] (hk::Btn& b, std::function<juce::String()> label, std::function<bool()> accent)
    {
        b.draw = [label, accent] (juce::Graphics& g, juce::Rectangle<float> r, bool h, bool)
        {
            const bool a = accent ? accent() : false;
            g.setColour (a ? veui::redDeep : juce::Colour (0xff050404)); g.fillRoundedRectangle (r, 4);
            g.setColour (h || a ? veui::redHi : juce::Colour (0xff4a4442)); g.drawRoundedRectangle (r.reduced (0.5f), 4, 1.2f);
            g.setColour (veui::text); g.setFont (veui::serif (15.5f, true)); g.drawFittedText (label(), r.reduced (6, 0).toNearestInt(), juce::Justification::centred, 1);
        };
        addAndMakeVisible (b);
    };
    btn (closeB, [] { return juce::String ("CERRAR"); }, {});
    btn (calB, [] { return juce::String ("CALIBRAR ENTRADA"); }, {});
    btn (listenB, [this] { return listener.active ? juce::String ("DETENER  (") + juce::String (listener.listened(), 0) + " s)" : juce::String ("ESCUCHAR MI VOZ"); }, [this] { return listener.active; });
    btn (createB, [] { return juce::String ("CREAR PRESET PARA MI VOZ"); }, [this] { return listener.prof.valid && ! listener.active; });
    btn (styleB, [this] { return "ESTILO: " + veai::styles()[style]; }, {});
    btn (refB, [] { return veai::reference().on ? "REF: " + veai::reference().name.substring (0, 22) : juce::String ("CARGAR REFERENCIA (WAV / MP3)"); }, [] { return veai::reference().on; });
    btn (sendB, [] { return juce::String ("ENVIAR"); }, {});
    closeB.onClick = [this] { setVisible (false); };
    calB.onClick = [this] { proc.calibrateInput(); log.push_back ({ false, "Ajuste la ganancia de entrada para que la voz llegue a -18 LUFS." }); repaint(); };
    listenB.onClick = [this]
    {
        if (listener.active)
        {
            listener.stop();
            const auto& v = listener.prof;
            log.push_back ({ false, v.valid ? "Escuche " + juce::String (v.voicedSec, 1) + " s de voz. Elegi el estilo y toca CREAR PRESET PARA MI VOZ."
                                            : juce::String ("No llego suficiente voz. Revisa que la pista suene y que el VST este en ella, y canta unos segundos.") });
        }
        else { listener.start(); log.push_back ({ false, "Escuchando... canta o reproduci la voz (10 a 30 s es ideal). Toca DETENER al terminar." }); }
        repaint();
    };
    createB.onClick = [this]
    {
        if (listener.active) listener.stop();
        log.push_back ({ false, veai::buildPreset (proc, listener.prof, style) });
        editor.presetChanged();
        repaint();
    };
    refB.onClick = [this]
    {
        juce::PopupMenu m; m.addItem (1, "Cargar cancion de referencia..."); m.addItem (2, "Quitar referencia (curva estandar)", veai::reference().on);
        AnalysisPanel* self = this;
        juce::Component::SafePointer<AnalysisPanel> safe (self);
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&refB), [sp = safe] (int r)
        {
            if (sp == nullptr || r <= 0) return;
            if (r == 2) { veai::reference().on = false; sp->log.push_back ({ false, "Quite la referencia: vuelvo a la curva de voz estandar." }); sp->repaint(); return; }
            sp->refChooser = std::make_unique<juce::FileChooser> ("Cancion o acapella de referencia", juce::File(), "*.wav;*.mp3;*.aif;*.aiff;*.flac");
            sp->refChooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [sp] (const juce::FileChooser& fc)
            {
                if (sp == nullptr || ! fc.getResult().existsAsFile()) return;
                sp->log.push_back ({ false, veai::loadReference (fc.getResult()) }); sp->repaint();
            });
        });
    };
    styleB.onClick = [this]
    {
        juce::PopupMenu m;
        for (int i = 0; i < veai::styles().size(); ++i) m.addItem (i + 1, veai::styles()[i], true, i == style);
        juce::Component::SafePointer<AnalysisPanel> sp (this);
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&styleB), [sp] (int r) { if (sp != nullptr && r > 0) { sp->style = r - 1; sp->repaint(); } });
    };
    sendB.onClick = [this] { send (input.getText()); };
    input.setFont (veui::serif (17.0f, false));
    input.setTextToShowWhenEmpty ("Escribi un ajuste: mas brillo, menos reverb, saca las eses...", veui::dim);
    input.setIndents (10, 8);
    input.onReturnKey = [this] { send (input.getText()); };
    addAndMakeVisible (input);
    autoT = std::make_unique<LedToggle> (p, "autocal", "AUTO CALIBRACION", 15.0f); addAndMakeVisible (*autoT);
    log.push_back ({ false, "Hola. Puedo escuchar tu voz y armarte un preset a medida, o ajustar el preset actual. Escribime lo que queres cambiar." });
}

inline void AnalysisPanel::send (const juce::String& text)
{
    if (text.trim().isEmpty()) return;
    log.push_back ({ true, text.trim() });
    log.push_back ({ false, veai::applyCommand (proc, text) });
    while (log.size() > 40) log.erase (log.begin());
    input.clear();
    editor.rebuildRack();
    repaint();
}

inline void AnalysisPanel::timerCallback()
{
    listener.pull();
    if (++tick % 4 == 0) proc.analyse();
    repaint (0, 0, 490, getHeight());
    listenB.repaint(); createB.repaint();
}

inline void AnalysisPanel::resized()
{
    listenB.setBounds (36, 130, 210, 40); styleB.setBounds (254, 130, 200, 40);
    createB.setBounds (36, 178, 206, 40); refB.setBounds (248, 178, 206, 40);
    calB.setBounds (36, getHeight() - 74, 200, 36); autoT->setBounds (250, getHeight() - 72, 210, 32);
    const auto la = logArea();
    input.setBounds ((int) la.getX(), (int) la.getBottom() + 52, (int) la.getWidth() - 110, 36);
    sendB.setBounds ((int) la.getRight() - 100, (int) la.getBottom() + 52, 100, 36);
    closeB.setBounds (getWidth() - 150, 28, 116, 34);
}

inline void AnalysisPanel::mouseUp (const juce::MouseEvent& e)
{
    for (auto& [r, t] : chips) if (r.contains (e.position)) { send (t); return; }
}

inline void AnalysisPanel::paint (juce::Graphics& g)
{
    using namespace veui;
    auto r = getLocalBounds().toFloat();
    g.setColour (juce::Colours::black.withAlpha (0.6f)); g.fillRect (r);
    metalPanel (g, r.reduced (8), 8.0f);
    g.setColour (red.withAlpha (0.6f)); g.drawRoundedRectangle (r.reduced (8.5f), 8, 1.2f);
    g.setColour (text); g.setFont (serif (28.0f, true, 0.06f)); g.drawText ("ASISTENTE DE VOZ", juce::Rectangle<float> (36, 26, 500, 40), juce::Justification::centredLeft);
    g.setColour (warm.withAlpha (0.8f)); g.setFont (serif (15.0f, false));
    g.drawText ("1. Escucha tu voz   2. Elegi el estilo   3. Crea el preset   4. Pedi ajustes por chat", juce::Rectangle<float> (36, 66, 700, 22), juce::Justification::centredLeft);
    engraved (g, 30, r.getWidth() - 30, 100);
    g.setColour (juce::Colours::white.withAlpha (0.07f)); g.drawLine (480, 116, 480, r.getHeight() - 30, 1.0f);
    // nivel mientras escucha
    {
        auto lb = juce::Rectangle<float> (36, 228, 418, 6);
        g.setColour (juce::Colour (0xff2a0a0b)); g.fillRoundedRectangle (lb, 3);
        const float il = proc.inMeter.momentary.load();
        g.setColour (listener.active ? redHi : red); g.fillRoundedRectangle (lb.withWidth (lb.getWidth() * juce::jlimit (0.0f, 1.0f, (il + 60.0f) / 60.0f)), 3);
    }
    // perfil de la voz (o el analisis en vivo)
    const auto& v = listener.prof;
    const auto& a = proc.an;
    auto m = juce::Rectangle<float> (36, 246, 418, 26 * 9);
    auto row = [&] (const juce::String& name, const juce::String& val, bool warn)
    {
        auto rr = m.removeFromTop (26);
        g.setColour (warm); g.setFont (serif (15.5f, false)); g.drawText (name, rr, juce::Justification::centredLeft);
        g.setColour (warn ? redHi : text); g.setFont (cond (15.5f, true)); g.drawText (val, rr, juce::Justification::centredRight);
        g.setColour (juce::Colours::white.withAlpha (0.06f)); g.drawLine (rr.getX(), rr.getBottom(), rr.getRight(), rr.getBottom(), 1.0f);
    };
    auto db = [] (float x) { return x <= -99.0f ? juce::String ("--") : juce::String (x, 1); };
    if (v.valid)
    {
        g.setColour (text); g.setFont (serif (17.0f, true)); g.drawText ("TU VOZ (" + juce::String (v.voicedSec, 1) + " s analizados)", m.removeFromTop (26), juce::Justification::centredLeft);
        row ("Loudness / pico", db (v.lufs) + " LUFS / " + db (v.peak) + " dBFS", v.peak > -1.0f);
        row ("Nota media (rango)", v.f0med > 0 ? juce::String (juce::roundToInt (v.f0med)) + " Hz (" + juce::String (juce::roundToInt (v.f0lo)) + "-" + juce::String (juce::roundToInt (v.f0hi)) + ")" : juce::String ("--"), false);
        row ("Rango dinamico", juce::String (v.dr, 1) + " dB", v.dr > 12.0f);
        row ("Graves / barro", juce::String (v.bands[0] - veai::targetDb (0), 1) + " / " + juce::String (v.bands[4] - veai::targetDb (4), 1) + " dB", v.bands[4] - veai::targetDb (4) > 2.0f);
        row ("Presencia / aire", juce::String (v.bands[14] - veai::targetDb (14), 1) + " / " + juce::String (v.bands[19] - veai::targetDb (19), 1) + " dB", false);
        row ("Eses", juce::String (juce::roundToInt (v.sibFreq)) + " Hz, +" + juce::String (v.sibExcess, 1) + " dB", v.sibExcess > 8.0f);
        row ("Resonancias", v.res.empty() ? juce::String ("ninguna marcada") : juce::String (juce::roundToInt (v.res[0].first)) + " Hz" + (v.res.size() > 1 ? ", " + juce::String (juce::roundToInt (v.res[1].first)) + " Hz" : juce::String()), ! v.res.empty());
        row ("Piso de ruido", db (v.noise) + " dBFS", v.noise > -55.0f);
    }
    else
    {
        g.setColour (text); g.setFont (serif (17.0f, true)); g.drawText ("ENTRADA EN VIVO", m.removeFromTop (26), juce::Justification::centredLeft);
        row ("Loudness (short-term)", db (a.lufs) + " LUFS", a.lufs < -30 || a.lufs > -10);
        row ("Pico", db (a.peak) + " dBFS", a.peak > -1.0f);
        row ("Barro (200-500 Hz)", juce::String (a.mud, 1) + " dB", a.mud > -2.5f);
        row ("Aspereza (2-5 kHz)", juce::String (a.harsh, 1) + " dB", a.harsh > -9.0f);
        row ("Sibilancia (5-10 kHz)", juce::String (a.sib, 1) + " dB", a.sib > -13.0f);
        row ("Mono / estereo", a.corr > 0.98f ? juce::String ("Mono") : "Estereo (" + juce::String (a.corr, 2) + ")", a.corr < 0.3f);
        g.setColour (dim); g.setFont (serif (14.5f, false));
        g.drawFittedText ("Toca ESCUCHAR MI VOZ y canta unos segundos: el asistente mide tu voz y arma un preset limpio a medida.", m.removeFromTop (44).toNearestInt(), juce::Justification::topLeft, 2);
    }
    // chat
    g.setColour (text); g.setFont (serif (19.0f, true)); g.drawText ("AJUSTES POR CHAT", juce::Rectangle<float> (500, 116, 300, 26), juce::Justification::centredLeft);
    const auto la = logArea();
    g.setColour (juce::Colour (0xff050404)); g.fillRoundedRectangle (la, 5); g.setColour (juce::Colour (0xff2e2a28)); g.drawRoundedRectangle (la, 5, 1.0f);
    {
        juce::Graphics::ScopedSaveState ss (g); g.reduceClipRegion (la.reduced (2).toNearestInt());
        float y = la.getBottom() - 8;
        const float w = la.getWidth() - 28;
        for (int i = (int) log.size() - 1; i >= 0 && y > la.getY(); --i)
        {
            const auto& msg = log[(size_t) i];
            juce::AttributedString as; as.setJustification (juce::Justification::topLeft); as.setWordWrap (juce::AttributedString::byWord);
            as.append (msg.text, serif (15.0f, msg.user), msg.user ? juce::Colours::white : warm);
            juce::TextLayout tl; tl.createLayout (as, w - 20);
            const float h = tl.getHeight() + 14;
            y -= h + 6;
            auto bub = juce::Rectangle<float> (msg.user ? la.getX() + 60 : la.getX() + 10, y, w - 50, h);
            g.setColour (msg.user ? juce::Colour (0xff4a0a0e) : juce::Colour (0xff151211)); g.fillRoundedRectangle (bub, 6);
            g.setColour (msg.user ? red.withAlpha (0.6f) : juce::Colour (0xff2e2a28)); g.drawRoundedRectangle (bub, 6, 1.0f);
            tl.draw (g, bub.reduced (10, 7));
        }
    }
    // atajos
    chips.clear();
    const char* sugg[] = { "mas brillo", "menos reverb", "mas comprimida", "saca las eses", "menos barro", "mas seca", "menos saturacion", "mas cuerpo" };
    float x = la.getX(), yy = la.getBottom() + 10;
    g.setFont (cond (13.5f, true));
    for (auto* t : sugg)
    {
        const float tw = juce::GlyphArrangement::getStringWidth (cond (13.5f, true), t) + 18;
        if (x + tw > la.getRight()) break;
        auto cr = juce::Rectangle<float> (x, yy, tw, 26);
        g.setColour (juce::Colour (0xff0c0a0a)); g.fillRoundedRectangle (cr, 13); g.setColour (red.withAlpha (0.55f)); g.drawRoundedRectangle (cr, 13, 1.0f);
        g.setColour (warm); g.drawText (t, cr, juce::Justification::centred);
        chips.push_back ({ cr, t });
        x += tw + 6;
    }
    auto ib = input.getBounds().toFloat();
    g.setColour (juce::Colour (0xff050404)); g.fillRoundedRectangle (ib, 5);
    g.setColour (input.hasKeyboardFocus (true) ? red : juce::Colour (0xff4a4442)); g.drawRoundedRectangle (ib.reduced (0.5f), 5, 1.2f);
}

// ------------------------------------------------------------------ editor
inline VocalEngineEditor::VocalEngineEditor (VocalEngineProcessor& p) : hk::ScaledEditor (p), proc (p)
{
    content.setLookAndFeel (&look);
    content.addAndMakeVisible (browser);
    content.addAndMakeVisible (rack);
    content.addChildComponent (advanced);
    content.addChildComponent (analysis);
    content.addChildComponent (rack.left); content.addChildComponent (rack.right);
    rack.onScroll = [this] { repaint (330, 734, 950, 20); };
    rack.add.onClick = [this] { showAddMenu ((int) proc.readChain().size()); };
    rack.strip.addAndMakeVisible (rack.add);

    auto iconBtn = [this] (hk::Btn& b, std::function<void (juce::Graphics&, juce::Rectangle<float>, bool)> icon, std::function<void()> click, const juce::String& tip)
    {
        b.draw = [icon] (juce::Graphics& g, juce::Rectangle<float> r, bool h, bool) { icon (g, r, h); };
        b.onClick = std::move (click); b.setTooltip (tip);
        content.addAndMakeVisible (b);
    };
    iconBtn (prevB, [] (juce::Graphics& g, juce::Rectangle<float> r, bool h) { g.setColour (h ? veui::redHi : veui::text); hk::icon::chevron (g, r.reduced (10), false, 2.2f); }, [this] { stepPreset (-1); }, "Preset anterior");
    iconBtn (nextB, [] (juce::Graphics& g, juce::Rectangle<float> r, bool h) { g.setColour (h ? veui::redHi : veui::text); hk::icon::chevron (g, r.reduced (10), true, 2.2f); }, [this] { stepPreset (1); }, "Preset siguiente");
    iconBtn (starB, [this] (juce::Graphics& g, juce::Rectangle<float> r, bool h)
    {
        juce::Path s; s.addStar (r.getCentre(), 5, r.getWidth() * 0.17f, r.getWidth() * 0.38f);
        if (isFavorite (proc.currentName)) { g.setColour (veui::redHi); g.fillPath (s); } else { g.setColour (h ? veui::redHi : veui::text); g.strokePath (s, juce::PathStrokeType (1.6f)); }
    }, [this] { toggleFavorite (proc.currentName); }, "Favorito");
    auto box = [] (juce::Graphics& g, juce::Rectangle<float> r, bool h) { g.setColour (juce::Colour (0xff0c0b0a)); g.fillRoundedRectangle (r, 6); g.setColour (h ? veui::red : juce::Colour (0xff3a3533)); g.drawRoundedRectangle (r.reduced (0.5f), 6, 1.2f); };
    iconBtn (undoB, [box] (juce::Graphics& g, juce::Rectangle<float> r, bool h) { box (g, r, h); g.setColour (veui::text); hk::icon::undo (g, r.reduced (13), false, 2.0f); }, [this] { proc.undo.undo(); proc.syncTypeRef(); rebuildRack(); }, "Deshacer");
    iconBtn (redoB, [box] (juce::Graphics& g, juce::Rectangle<float> r, bool h) { box (g, r, h); g.setColour (veui::text); hk::icon::undo (g, r.reduced (13), true, 2.0f); }, [this] { proc.undo.redo(); proc.syncTypeRef(); rebuildRack(); }, "Rehacer");
    iconBtn (abB, [this, box] (juce::Graphics& g, juce::Rectangle<float> r, bool h)
    {
        box (g, r, h);
        g.setFont (veui::serif (21.0f, true));
        auto l = r.withWidth (r.getWidth() * 0.42f).withTrimmedLeft (8), m = r.withSizeKeepingCentre (14, r.getHeight()), rr = r.withTrimmedLeft (r.getWidth() * 0.58f).withTrimmedRight (8);
        g.setColour (proc.abSlot == 0 ? veui::redHi : veui::text); g.drawText ("A", l, juce::Justification::centred);
        g.setColour (veui::dim); g.drawText ("/", m, juce::Justification::centred);
        g.setColour (proc.abSlot == 1 ? veui::redHi : veui::text); g.drawText ("B", rr, juce::Justification::centred);
    }, [this] { proc.switchAB(); proc.syncTypeRef(); rebuildRack(); repaint(); }, "Comparar A / B");
    iconBtn (saveB, [box] (juce::Graphics& g, juce::Rectangle<float> r, bool h)
    {
        box (g, r, h);
        auto d = r.reduced (14, 11); juce::Path p;
        p.startNewSubPath (d.getX(), d.getY()); p.lineTo (d.getRight() - 7, d.getY()); p.lineTo (d.getRight(), d.getY() + 7); p.lineTo (d.getRight(), d.getBottom()); p.lineTo (d.getX(), d.getBottom()); p.closeSubPath();
        g.setColour (veui::text); g.strokePath (p, juce::PathStrokeType (1.8f));
    }, [this] { savePresetDialog(); }, "Guardar preset");
    iconBtn (gearB, [box] (juce::Graphics& g, juce::Rectangle<float> r, bool h) { box (g, r, h); g.setColour (veui::text); hk::icon::gear (g, r.reduced (13), 1.8f); }, [this] { showSettings(); }, "Ajustes");
    auto small = [] (const juce::String& t, std::function<bool()> lit)
    {
        return [t, lit] (juce::Graphics& g, juce::Rectangle<float> r, bool h)
        {
            const bool on = lit ? lit() : false;
            g.setColour (on ? veui::redDeep : juce::Colour (0xff050404)); g.fillRoundedRectangle (r, 4);
            g.setColour (on || h ? veui::redHi : juce::Colour (0xff4a4442)); g.drawRoundedRectangle (r.reduced (0.5f), 4, 1.1f);
            g.setColour (veui::text); g.setFont (veui::cond (14.0f, true)); g.drawText (t, r, juce::Justification::centred);
        };
    };
    iconBtn (anaB, small ("ASISTENTE DE VOZ", [this] { return analysis.isVisible(); }), [this] { if (analysis.isVisible()) analysis.setVisible (false); else openAnalysis(); }, "Escuchar la voz, crear un preset a medida y ajustar por chat");
    iconBtn (gmB, small ("GAIN MATCH", [this] { return proc.apvts.getRawParameterValue ("gm")->load() > 0.5f; }), [this]
    {
        auto* prm = proc.apvts.getParameter ("gm"); prm->beginChangeGesture(); prm->setValueNotifyingHost (prm->getValue() > 0.5f ? 0.0f : 1.0f); prm->endChangeGesture(); repaint();
    }, "Iguala el volumen de salida con el de entrada");

    outK = std::make_unique<PKnob> (p, "output", "OUTPUT", false, false); outK->labelH = 19; outK->loText = juce::String (juce::CharPointer_UTF8 ("-\xe2\x88\x9e")); outK->hiText = "+6";
    inK = std::make_unique<PKnob> (p, "input", "INPUT", false, true); inK->labelH = 14; inK->slider.getProperties().set ("ticks", false);
    pAmt = std::make_unique<PKnob> (p, "fx_pamt", "AMOUNT"); pAmt->loText = "0"; pAmt->hiText = "100";
    form = std::make_unique<PKnob> (p, "fx_form", "SHIFT", false, true); form->loText = "-12"; form->hiText = "+12";
    dTime = std::make_unique<PKnob> (p, "fx_dtime", "TIME"); dFb = std::make_unique<PKnob> (p, "fx_dfb", "FDBK"); dMix = std::make_unique<PKnob> (p, "fx_dmix", "MIX");
    rSize = std::make_unique<PKnob> (p, "fx_rsize", "SIZE"); rMix = std::make_unique<PKnob> (p, "fx_rmix", "MIX");
    dTone = std::make_unique<PKnob> (p, "fx_dtone", "TONE"); rPre = std::make_unique<PKnob> (p, "fx_rpre", "PRE"); rDamp = std::make_unique<PKnob> (p, "fx_rdamp", "DAMP");
    bAmt = std::make_unique<PKnob> (p, "fx_bamt", "AMOUNT");
    width = std::make_unique<PKnob> (p, "fx_width", "WIDTH", false, true); width->loText = "0"; width->hiText = "200";
    mixK = std::make_unique<PKnob> (p, "mix", "DRY  /  WET", true); mixK->loText = "DRY"; mixK->hiText = "WET";
    for (auto* k : { outK.get(), inK.get(), pAmt.get(), form.get(), dTime.get(), dFb.get(), dMix.get(), rSize.get(), rMix.get(), bAmt.get(), width.get(), mixK.get(), dTone.get(), rPre.get(), rDamp.get() }) { k->labelH = 14.0f; content.addAndMakeVisible (*k); }
    outK->labelH = 19.0f;
    pOn = std::make_unique<LedToggle> (p, "fx_pon", "PITCH", 17.0f); dOn = std::make_unique<LedToggle> (p, "fx_don", "DELAY", 17.0f);
    rOn = std::make_unique<LedToggle> (p, "fx_ron", "REVERB", 17.0f); bOn = std::make_unique<LedToggle> (p, "fx_bon", "DOUBLER", 17.0f);
    power = std::make_unique<LedToggle> (p, "power", "POWER");
    for (auto* t : { pOn.get(), dOn.get(), rOn.get(), bOn.get(), power.get() }) content.addAndMakeVisible (*t);
    keyB = std::make_unique<hk::Btn>();
    keyB->draw = [this] (juce::Graphics& g, juce::Rectangle<float> r, bool h, bool)
    {
        const auto* k = dynamic_cast<juce::AudioParameterChoice*> (proc.apvts.getParameter ("fx_key"));
        const auto* s = dynamic_cast<juce::AudioParameterChoice*> (proc.apvts.getParameter ("fx_scale"));
        g.setColour (juce::Colour (0xff050404)); g.fillRoundedRectangle (r, 4); g.setColour (h ? veui::redHi : juce::Colour (0xff4a4442)); g.drawRoundedRectangle (r.reduced (0.5f), 4, 1.0f);
        g.setColour (veui::text); g.setFont (veui::cond (13.5f, true));
        g.drawFittedText (k->getCurrentChoiceName() + " " + s->getCurrentChoiceName().toUpperCase(), r.reduced (4, 0).toNearestInt(), juce::Justification::centred, 1);
    };
    keyB->onClick = [this]
    {
        juce::PopupMenu m, km, sm;
        const auto* k = dynamic_cast<juce::AudioParameterChoice*> (proc.apvts.getParameter ("fx_key"));
        const auto* s = dynamic_cast<juce::AudioParameterChoice*> (proc.apvts.getParameter ("fx_scale"));
        for (int i = 0; i < k->choices.size(); ++i) km.addItem (100 + i, k->choices[i], true, i == k->getIndex());
        for (int i = 0; i < s->choices.size(); ++i) sm.addItem (200 + i, s->choices[i], true, i == s->getIndex());
        m.addSubMenu ("Tonalidad", km); m.addSubMenu ("Escala", sm);
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (keyB.get()), [this] (int r)
        {
            if (r >= 200) proc.setParam ("fx_scale", (float) (r - 200)); else if (r >= 100) proc.setParam ("fx_key", (float) (r - 100));
            if (keyB) keyB->repaint();
        });
    };
    keyB->setTooltip ("Tonalidad y escala de la afinacion");
    content.addAndMakeVisible (*keyB);
    auto typeBtn = [this] (std::unique_ptr<hk::Btn>& b, const juce::String& id, const juce::String& tip)
    {
        b = std::make_unique<hk::Btn>();
        auto* raw = b.get();
        b->draw = [this, id] (juce::Graphics& g, juce::Rectangle<float> r, bool h, bool)
        {
            const auto* c = dynamic_cast<juce::AudioParameterChoice*> (proc.apvts.getParameter (id));
            g.setColour (juce::Colour (0xff050404)); g.fillRoundedRectangle (r, 4); g.setColour (h ? veui::redHi : juce::Colour (0xff4a4442)); g.drawRoundedRectangle (r.reduced (0.5f), 4, 1.0f);
            g.setColour (veui::text); g.setFont (veui::cond (13.0f, true));
            g.drawFittedText (c->getCurrentChoiceName().toUpperCase(), r.reduced (4, 0).toNearestInt(), juce::Justification::centred, 1);
        };
        b->onClick = [this, id, raw]
        {
            const auto* c = dynamic_cast<juce::AudioParameterChoice*> (proc.apvts.getParameter (id));
            juce::PopupMenu m;
            for (int i = 0; i < c->choices.size(); ++i) m.addItem (i + 1, c->choices[i], true, i == c->getIndex());
            juce::Component::SafePointer<hk::Btn> sp (raw);
            m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (raw), [this, id, sp] (int r) { if (r > 0) proc.setParam (id, (float) (r - 1)); if (sp) sp->repaint(); });
        };
        b->setTooltip (tip);
        content.addAndMakeVisible (*b);
    };
    typeBtn (dTypeB, "fx_dtype", "Tipo de delay");
    typeBtn (rTypeB, "fx_rtype", "Tipo de reverb");

    rebuildRack();
    finishSetup();
    startTimerHz (30);
}

inline void VocalEngineEditor::layoutContent()
{
    browser.setBounds (18, 98, 296, 786);
    rack.setBounds (322, 98, 962, 632);
    advanced.setBounds (322, 98, 962, 632);
    analysis.setBounds (322, 98, 962, 632);
    rack.left.setBounds (322, 735, 44, 18); rack.right.setBounds (1240, 735, 44, 18);
    prevB.setBounds (546, 22, 40, 44); nextB.setBounds (928, 22, 40, 44); starB.setBounds (968, 22, 40, 44);
    undoB.setBounds (1146, 18, 52, 52); redoB.setBounds (1202, 18, 52, 52);
    abB.setBounds (1276, 18, 96, 52); saveB.setBounds (1388, 18, 52, 52); gearB.setBounds (1456, 18, 52, 52);
    // master
    inK->setBounds (1312, 630, 74, 86);
    anaB.setBounds (1400, 634, 166, 28); gmB.setBounds (1400, 668, 166, 28);
    outK->setBounds (1356, 724, 166, 128);
    power->setBounds (1316, 852, 130, 28);
    // efectos de abajo
    const int y = 756;
    auto grp = [&] (int x, int w) { return juce::Rectangle<int> (x, y, w, 128); };
    { auto g = grp (322, 130); pOn->setBounds (g.getX() + 14, y + 12, 100, 26); pAmt->setBounds (g.getX() + 8, y + 42, 64, 82); keyB->setBounds (g.getX() + 72, y + 64, 52, 26); }
    { auto g = grp (452, 90); form->setBounds (g.getX() + 10, y + 42, 70, 82); }
    { auto g = grp (542, 230); dOn->setBounds (g.getX() + 12, y + 12, 96, 26); dTypeB->setBounds (g.getX() + 130, y + 13, 86, 24);
      PKnob* ks[] = { dTime.get(), dFb.get(), dTone.get(), dMix.get() }; for (int i = 0; i < 4; ++i) ks[i]->setBounds (g.getX() + 6 + 55 * i, y + 42, 54, 82); }
    { auto g = grp (772, 230); rOn->setBounds (g.getX() + 12, y + 12, 100, 26); rTypeB->setBounds (g.getX() + 130, y + 13, 86, 24);
      PKnob* ks[] = { rSize.get(), rPre.get(), rDamp.get(), rMix.get() }; for (int i = 0; i < 4; ++i) ks[i]->setBounds (g.getX() + 6 + 55 * i, y + 42, 54, 82); }
    { auto g = grp (1002, 90); bOn->setBounds (g.getX() + 4, y + 12, 86, 26); bAmt->setBounds (g.getX() + 12, y + 42, 66, 82); }
    { auto g = grp (1092, 80); width->setBounds (g.getX() + 8, y + 42, 64, 82); }
    { auto g = grp (1172, 112); mixK->setBounds (g.getX() + 12, y + 30, 88, 94); }
}

inline void VocalEngineEditor::rebuildRack()
{
    proc.syncTypeRef();
    rack.cards.clear();
    int pos = 0;
    for (int s = 0; s < ve::kSlots; ++s)
    {
        const int t = (int) std::lround (proc.apvts.getRawParameterValue (proc.pid (s, "type"))->load());
        lastTypes[(size_t) s] = t;
        if (t <= 0) continue;
        rack.cards.push_back (std::make_unique<ModuleCard> (*this, proc, pos++, s, t));
        rack.strip.addAndMakeVisible (*rack.cards.back());
    }
    typesInit = true;
    rack.layoutStrip();
    if (advanced.isVisible()) { if (advanced.pos < (int) rack.cards.size()) advanced.show (advanced.pos); else advanced.setVisible (false); }
    repaint();
}

inline void VocalEngineEditor::showAddMenu (int insertPos)
{
    if ((int) proc.readChain().size() >= ve::kSlots) return;
    juce::PopupMenu m;
    for (int c = 0; c < 7; ++c)
    {
        juce::PopupMenu sub;
        for (int t = 1; t < ve::T_COUNT; ++t) if (ve::kMods[t].cat == c) sub.addItem (t, ve::kMods[t].name);
        m.addSubMenu (ve::kCategories[c], sub);
    }
    juce::Component::SafePointer<VocalEngineEditor> sp (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&rack.add), [sp, insertPos] (int t)
    {
        if (sp == nullptr || t <= 0) return;
        sp->proc.insertModule (insertPos, t);
        sp->rebuildRack();
        sp->rack.ensureVisible (insertPos);
    });
}

inline void VocalEngineEditor::presetChanged()
{
    rebuildRack();
    rack.target = 0;
    browser.revealCurrent();
    advanced.setVisible (false);
    repaint();
}

inline void VocalEngineEditor::stepPreset (int d)
{
    const int n = (int) proc.factory.size();
    int i = proc.findPreset (proc.currentName);
    i = i < 0 ? 0 : (i + d + n) % n;
    loadFactory (i);
}

inline void VocalEngineEditor::savePresetDialog()
{
    auto* w = new juce::AlertWindow ("Guardar preset", "Guarda la cadena completa (rack, efectos y master).", juce::MessageBoxIconType::NoIcon);
    w->setLookAndFeel (&look);
    w->addTextEditor ("name", proc.currentName, "Nombre:");
    w->addButton ("GUARDAR", 1, juce::KeyPress (juce::KeyPress::returnKey)); w->addButton ("CANCELAR", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    juce::Component::SafePointer<VocalEngineEditor> sp (this);
    w->enterModalState (true, juce::ModalCallbackFunction::create ([sp, w] (int r)
    {
        if (sp != nullptr && r == 1) { const auto name = w->getTextEditorContents ("name"); if (sp->proc.saveUser (name)) { sp->proc.currentGenre = "USUARIO"; sp->browser.rebuild(); sp->repaint(); } }
    }), true);
}

inline void VocalEngineEditor::saveChainDialog()
{
    auto* w = new juce::AlertWindow ("Guardar cadena", "Guarda solo los modulos del rack, para usarlos en cualquier preset.", juce::MessageBoxIconType::NoIcon);
    w->setLookAndFeel (&look);
    w->addTextEditor ("name", "Mi cadena", "Nombre:");
    w->addButton ("GUARDAR", 1, juce::KeyPress (juce::KeyPress::returnKey)); w->addButton ("CANCELAR", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    juce::Component::SafePointer<VocalEngineEditor> sp (this);
    w->enterModalState (true, juce::ModalCallbackFunction::create ([sp, w] (int r) { if (sp != nullptr && r == 1) sp->proc.saveChain (w->getTextEditorContents ("name")); }), true);
}

inline void VocalEngineEditor::showSettings()
{
    juce::PopupMenu m, os, ce, load, scale, del;
    const int osI = (int) std::lround (proc.apvts.getRawParameterValue ("os")->load());
    os.addItem (10, "Off", true, osI == 0); os.addItem (11, "2x (recomendado)", true, osI == 1); os.addItem (12, "4x (maxima calidad)", true, osI == 2);
    const float cv = proc.apvts.getRawParameterValue ("ceiling")->load();
    const float ceils[] = { -0.1f, -0.3f, -0.5f, -1.0f, -1.5f, -2.0f, -3.0f };
    for (int i = 0; i < 7; ++i) ce.addItem (20 + i, juce::String (ceils[i], 1) + " dBTP", true, std::abs (cv - ceils[i]) < 0.05f);
    const auto chains = proc.chainNames();
    for (int i = 0; i < chains.size(); ++i) load.addItem (100 + i, chains[i]);
    if (chains.isEmpty()) load.addItem (99, "(no hay cadenas guardadas)", false);
    const auto users = proc.userPresets();
    for (int i = 0; i < users.size(); ++i) del.addItem (300 + i, users[i]);
    if (users.isEmpty()) del.addItem (98, "(no hay presets de usuario)", false);
    const float sc = proc.uiScale.load();
    const float scales[] = { 0.7f, 0.8f, 1.0f, 1.2f };
    for (int i = 0; i < 4; ++i) scale.addItem (40 + i, juce::String (juce::roundToInt (scales[i] * 100)) + "%", true, std::abs (sc - scales[i]) < 0.02f);
    m.addSectionHeader ("ZF- VOCAL ENGINE");
    m.addSubMenu ("Oversampling (modulos no lineales)", os);
    m.addSubMenu ("Techo de seguridad (anti clip)", ce);
    m.addItem (30, "Auto calibracion de entrada", true, proc.apvts.getRawParameterValue ("autocal")->load() > 0.5f);
    m.addItem (31, "Gain match", true, proc.apvts.getRawParameterValue ("gm")->load() > 0.5f);
    m.addItem (37, "Guardia de ruido (corta el hiss de la interfaz)", true, proc.apvts.getRawParameterValue ("nguard")->load() > 0.5f);
    m.addItem (32, "Asistente de voz...");
    m.addSeparator();
    m.addItem (33, "Guardar cadena del rack...");
    m.addSubMenu ("Cargar cadena", load);
    m.addItem (34, "Guardar preset...");
    m.addSubMenu ("Borrar preset de usuario", del);
    m.addItem (35, "Copiar este lado al otro (A/B)");
    m.addItem (36, "Vaciar el rack");
    m.addSeparator();
    m.addSubMenu ("Tamano de la ventana", scale);
    juce::Component::SafePointer<VocalEngineEditor> sp (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&gearB), [sp, chains, users] (int r)
    {
        if (sp == nullptr || r == 0) return;
        auto& p = sp->proc;
        auto toggle = [&p] (const char* id) { auto* prm = p.apvts.getParameter (id); prm->beginChangeGesture(); prm->setValueNotifyingHost (prm->getValue() > 0.5f ? 0.0f : 1.0f); prm->endChangeGesture(); };
        const float ceils[] = { -0.1f, -0.3f, -0.5f, -1.0f, -1.5f, -2.0f, -3.0f };
        const float scales[] = { 0.7f, 0.8f, 1.0f, 1.2f };
        if (r >= 10 && r <= 12) p.setParam ("os", (float) (r - 10));
        else if (r >= 20 && r <= 26) p.setParam ("ceiling", ceils[r - 20]);
        else if (r == 30) toggle ("autocal");
        else if (r == 31) toggle ("gm");
        else if (r == 37) toggle ("nguard");
        else if (r == 32) sp->openAnalysis();
        else if (r == 33) sp->saveChainDialog();
        else if (r == 34) sp->savePresetDialog();
        else if (r == 35) p.copyToOther();
        else if (r == 36) { p.undo.beginNewTransaction(); p.writeChain ({}); sp->rebuildRack(); }
        else if (r >= 40 && r <= 43) sp->setSize (juce::roundToInt (W * scales[r - 40]), juce::roundToInt (H * scales[r - 40]));
        else if (r >= 100 && r < 100 + chains.size()) { p.loadChain (chains[r - 100]); sp->rebuildRack(); }
        else if (r >= 300 && r < 300 + users.size()) { p.deleteUser (users[r - 300]); sp->browser.rebuild(); }
        sp->repaint();
    });
}

inline void VocalEngineEditor::timerCallback()
{
    // si cambio la cadena (automatizacion, undo, A/B, estado del host) se reconstruye el rack
    bool changed = ! typesInit;
    for (int s = 0; s < ve::kSlots && ! changed; ++s) if ((int) std::lround (proc.apvts.getRawParameterValue (proc.pid (s, "type"))->load()) != lastTypes[(size_t) s]) changed = true;
    if (changed && rack.dragFrom < 0) rebuildRack();
    for (auto& c : rack.cards)
    {
        const float m = proc.moduleMeter (c->pos);
        if (std::abs (m - c->meterVal) > 0.05f) { c->meterVal = m; c->repaint (0, ModuleCard::H - 56, ModuleCard::W, 50); }
    }
    // medidores
    const float target = juce::jlimit (-22.0f, 3.5f, proc.vu.load() + 14.0f);
    vuNeedle += (target - vuNeedle) * 0.25f;
    mL = proc.outPeakL.load(); mR = proc.outPeakR.load();
    repaint (1296, 98, 290, 530);
    repaint (546, 12, 470, 64);
    if (++undoTick >= 20) { undoTick = 0; if (! juce::ModifierKeys::currentModifiers.isAnyMouseButtonDown()) proc.undo.beginNewTransaction(); }
    if (proc.inClip.exchange (false) || proc.outHit.exchange (false)) {}
}

inline void VocalEngineEditor::paintContent (juce::Graphics& g)
{
    using namespace veui;
    g.fillAll (bg);
    g.setTiledImageFill (grain(), 0, 0, 1.0f); g.fillRect (0, 0, W, H);
    drawHeader (g);
    drawMaster (g);
    drawBottom (g);
    // indicador de posicion del rack
    const float cw = (float) rack.contentW(), vw = (float) rack.getWidth();
    auto track = juce::Rectangle<float> (376, 742, 854, 4);
    g.setColour (juce::Colour (0xff1a1716)); g.fillRoundedRectangle (track, 2);
    if (cw > vw)
    {
        const float tw = track.getWidth() * vw / cw, tx = track.getX() + (track.getWidth() - tw) * (rack.scroll / juce::jmax (1.0f, cw - vw));
        g.setColour (red); g.fillRoundedRectangle (tx, track.getY(), tw, 4, 2);
    }
    else { g.setColour (red.withAlpha (0.5f)); g.fillRoundedRectangle (track, 2); }
}

inline void VocalEngineEditor::paintOverContent (juce::Graphics& g)
{
    // la barra de posicion se actualiza durante el desplazamiento
    const float cw = (float) rack.contentW(), vw = (float) rack.getWidth();
    if (cw > vw)
    {
        auto track = juce::Rectangle<float> (376, 742, 854, 4);
        g.setColour (juce::Colour (0xff1a1716)); g.fillRoundedRectangle (track, 2);
        const float tw = track.getWidth() * vw / cw, tx = track.getX() + (track.getWidth() - tw) * (rack.scroll / juce::jmax (1.0f, cw - vw));
        g.setColour (veui::red); g.fillRoundedRectangle (tx, track.getY(), tw, 4, 2);
    }
}

inline void VocalEngineEditor::drawHeader (juce::Graphics& g)
{
    using namespace veui;
    // monograma ZF
    {
        juce::GlyphArrangement ga; ga.addLineOfText (serif (62.0f, true), "ZF", 36, 70);
        juce::Path p; ga.createPath (p);
        p.applyTransform (juce::AffineTransform::shear (-0.28f, 0.0f).translated (22, 0));
        g.setColour (text); g.fillPath (p);
        g.setColour (bg); g.drawLine (40, 48, 118, 48, 2.0f);
        g.setColour (text); g.drawLine (42, 51, 116, 51, 1.0f);
    }
    g.setColour (text.withAlpha (0.7f)); g.fillRect (136, 14, 2, 64);
    g.setColour (text); g.setFont (serif (38.0f, true)); g.drawText ("ZF- VOCAL ENGINE", juce::Rectangle<float> (160, 12, 380, 44), juce::Justification::centredLeft);
    g.setColour (warm); g.setFont (serif (15.5f, false, 0.32f)); g.drawText ("VOCAL PROCESSOR SUITE", juce::Rectangle<float> (164, 54, 380, 22), juce::Justification::centredLeft);
    { auto vb = juce::Rectangle<float> (466, 22, 44, 26); g.setColour (red); g.fillRoundedRectangle (vb, 4); g.setColour (text); g.setFont (serif (17.0f, true)); g.drawText ("V3", vb, juce::Justification::centred); }
    // visor del preset
    auto pb = juce::Rectangle<float> (536, 14, 480, 62);
    g.setColour (juce::Colour (0xff0b0a09)); g.fillRoundedRectangle (pb, 6);
    g.setColour (juce::Colour (0xff3a3533)); g.drawRoundedRectangle (pb.reduced (0.5f), 6, 1.2f);
    g.setColour (warm); g.setFont (serif (14.0f, true, 0.12f)); g.drawText (proc.currentGenre.toUpperCase(), pb.withHeight (28).translated (0, 5), juce::Justification::centred);
    g.setColour (text); g.setFont (serif (23.0f, false)); g.drawFittedText (proc.currentName, pb.withTrimmedTop (24).reduced (64, 0).toNearestInt(), juce::Justification::centred, 1);
}

inline void VocalEngineEditor::drawMaster (juce::Graphics& g)
{
    using namespace veui;
    auto r = juce::Rectangle<float> (1296, 98, 286, 786);
    metalPanel (g, r, 6.0f);
    // VU rojo y negro
    auto vb = juce::Rectangle<float> (1314, 118, 250, 150);
    g.setColour (juce::Colour (0xff050404)); g.fillRoundedRectangle (vb.expanded (4), 8);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff5a0c0f), vb.getCentreX(), vb.getBottom() + 20, juce::Colour (0xff0d0303), vb.getCentreX(), vb.getY() - 40, true));
    g.fillRoundedRectangle (vb, 6);
    const juce::Point<float> pivot (vb.getCentreX(), vb.getBottom() + 52);
    const float R = 166;
    auto dbAng = [] (float db)
    {
        static const float d[] = { -20, -10, -7, -5, -3, -2, -1, 0, 1, 2, 3 }, pos[] = { 0, 0.22f, 0.33f, 0.44f, 0.58f, 0.66f, 0.74f, 0.82f, 0.88f, 0.94f, 1.0f };
        db = juce::jlimit (-22.0f, 3.5f, db);
        float n = db <= -20 ? (db + 20) * 0.011f : 1.0f;
        for (int i = 0; i < 10; ++i) if (db >= d[i] && db <= d[i + 1]) { n = pos[i] + (pos[i + 1] - pos[i]) * (db - d[i]) / (d[i + 1] - d[i]); break; }
        if (db > 3) n = 1.0f + (db - 3) * 0.02f;
        return -0.74f + n * 1.48f;
    };
    auto pt = [&] (float a, float rr) { return juce::Point<float> (pivot.x + std::sin (a) * rr, pivot.y - std::cos (a) * rr); };
    {
        juce::Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (vb.toNearestInt());
        juce::Path arc; arc.addCentredArc (pivot.x, pivot.y, R - 14, R - 14, 0, dbAng (-20), dbAng (0), true);
        g.setColour (juce::Colours::white.withAlpha (0.85f)); g.strokePath (arc, juce::PathStrokeType (1.6f));
        juce::Path ra; ra.addCentredArc (pivot.x, pivot.y, R - 12, R - 12, 0, dbAng (0), dbAng (3), true);
        g.setColour (redHi); g.strokePath (ra, juce::PathStrokeType (6.0f));
        const float marks[] = { -20, -10, -7, -5, -3, -2, -1, 0, 1, 2, 3 };
        g.setFont (cond (12.5f, true));
        for (float m : marks)
        {
            const float a = dbAng (m);
            g.setColour (m > 0 ? redHi : juce::Colours::white);
            g.drawLine ({ pt (a, R - 14), pt (a, R - 24) }, 1.4f);
            const juce::String t = m > 0 ? "+" + juce::String ((int) m) : juce::String ((int) m);
            const auto tp = pt (a, R - 34);
            g.drawText (t, juce::Rectangle<float> (tp.x - 14, tp.y - 8, 28, 16), juce::Justification::centred);
        }
        g.setColour (juce::Colours::white); g.setFont (serif (20.0f, true)); g.drawText ("VU", juce::Rectangle<float> (vb.getCentreX() - 30, vb.getBottom() - 52, 60, 22), juce::Justification::centred);
        g.setColour (juce::Colours::white.withAlpha (0.55f)); g.setFont (serif (14.0f, true)); g.drawText ("ZF", juce::Rectangle<float> (vb.getCentreX() - 30, vb.getBottom() - 32, 60, 18), juce::Justification::centred);
        // aguja
        const float a = dbAng (vuNeedle);
        g.setColour (juce::Colours::black.withAlpha (0.5f)); g.drawLine ({ pt (a, 30).translated (3, 3), pt (a, R - 10).translated (3, 3) }, 2.0f);
        g.setColour (juce::Colour (0xffff3a40)); g.drawLine ({ pt (a, 30), pt (a, R - 10) }, 2.0f);
        g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.14f), vb.getX(), vb.getY(), juce::Colours::white.withAlpha (0.0f), vb.getX(), vb.getCentreY(), false));
        g.fillRoundedRectangle (vb.withHeight (vb.getHeight() * 0.45f), 6);
    }
    g.setColour (juce::Colour (0xff3a3533)); g.drawRoundedRectangle (vb, 6, 1.5f);
    // medidores L / R
    auto mb = juce::Rectangle<float> (1314, 290, 250, 320);
    g.setColour (juce::Colour (0xff0a0908)); g.fillRoundedRectangle (mb, 5); g.setColour (juce::Colour (0xff2a2624)); g.drawRoundedRectangle (mb, 5, 1.0f);
    g.setColour (text); g.setFont (serif (20.0f, true));
    g.drawText ("L", juce::Rectangle<float> (1386, 296, 30, 22), juce::Justification::centred); g.drawText ("R", juce::Rectangle<float> (1462, 296, 30, 22), juce::Justification::centred);
    const float top = 340, bot = 598;
    const float scaleDb[] = { 6, 3, 0, -3, -6, -9, -12, -18, -24, -36 };
    auto dbY = [&] (float db) { const float n = juce::jlimit (0.0f, 1.0f, (db + 36.0f) / 42.0f); return bot - (bot - top) * std::pow (n, 1.6f); };
    g.setFont (cond (14.0f, true));
    for (float d : scaleDb)
    {
        const float y = dbY (d);
        const juce::String t = d > 0 ? "+" + juce::String ((int) d) : juce::String ((int) d);
        g.setColour (warm); g.drawText (t, juce::Rectangle<float> (1322, y - 8, 40, 16), juce::Justification::centredRight); g.drawText (t, juce::Rectangle<float> (1516, y - 8, 40, 16), juce::Justification::centredLeft);
    }
    // indicadores de pico (arriba): se prenden si el limitador de seguridad actua
    const bool hit = proc.limGr.load() > 0.05f;
    led (g, juce::Rectangle<float> (1392, 322, 18, 8), hit); led (g, juce::Rectangle<float> (1468, 322, 18, 8), hit);
    auto bar = [&] (float x, float lvl)
    {
        const int segs = 34;
        for (int i = 0; i < segs; ++i)
        {
            const float y0 = bot - (bot - top) * (i + 1) / segs, y1 = bot - (bot - top) * i / segs;
            const float segDb = -36.0f + 42.0f * std::pow ((i + 0.5f) / segs, 1.0f / 1.6f);
            const bool lit = lvl >= segDb;
            auto sr = juce::Rectangle<float> (x, y0 + 1, 22, y1 - y0 - 2);
            g.setColour (lit ? (segDb > 0 ? juce::Colour (0xffff4a50) : juce::Colour (0xffd8202a)) : juce::Colour (0xff2a0a0b));
            g.fillRect (sr);
            if (lit) { g.setColour (juce::Colour (0x30ff4040)); g.fillRect (sr.expanded (2, 0)); }
        }
    };
    bar (1390, mL); bar (1466, mR);
    g.setColour (dim); g.setFont (cond (13.0f));
    g.drawText ("SAFE " + juce::String (proc.apvts.getRawParameterValue ("ceiling")->load(), 1) + " dBTP", juce::Rectangle<float> (1316, 612, 120, 16), juce::Justification::centredLeft);
    g.drawText ("LIM " + juce::String (-proc.limGr.load(), 1) + " dB", juce::Rectangle<float> (1450, 612, 112, 16), juce::Justification::centredRight);
    // nivel de entrada
    const float il = proc.inPeak.load();
    auto ib = juce::Rectangle<float> (1400, 716, 166, 4);
    g.setColour (juce::Colour (0xff2a0a0b)); g.fillRect (ib);
    g.setColour (red); g.fillRect (ib.withWidth (ib.getWidth() * juce::jlimit (0.0f, 1.0f, (il + 48.0f) / 48.0f)));
    g.setColour (dim); g.drawText ("IN " + (il < -99 ? juce::String ("--") : juce::String (il, 1)) + " dB", juce::Rectangle<float> (1400, 700, 166, 14), juce::Justification::centredRight);
}

inline void VocalEngineEditor::drawBottom (juce::Graphics& g)
{
    using namespace veui;
    auto r = juce::Rectangle<float> (322, 756, 962, 128);
    metalPanel (g, r, 6.0f);
    const int xs[] = { 452, 542, 772, 1002, 1092, 1172 };
    for (int x : xs) { g.setColour (juce::Colours::black.withAlpha (0.7f)); g.fillRect ((float) x, r.getY() + 16, 1.0f, r.getHeight() - 32); g.setColour (juce::Colours::white.withAlpha (0.08f)); g.fillRect ((float) x + 1, r.getY() + 16, 1.0f, r.getHeight() - 32); }
    g.setColour (text); g.setFont (serif (19.0f, true));
    g.setFont (serif (17.0f, true));
    g.drawText ("FORMANT", juce::Rectangle<float> (452, 768, 90, 24), juce::Justification::centred);
    g.drawText ("WIDTH", juce::Rectangle<float> (1092, 768, 80, 24), juce::Justification::centred);
    g.drawText ("MIX", juce::Rectangle<float> (1172, 762, 112, 24), juce::Justification::centred);
}
