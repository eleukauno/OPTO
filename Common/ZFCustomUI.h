#pragma once
#include "ZFEditor.h"

// ============================================================
//  zerofive — piezas para interfaces a medida (ZFIVECHOPPER,
//  REVERSEVERB, FILTERSWEEP, CLEANVOCALEQ): perillas, botoneras
//  ligadas a parametros, titulos y texturas.
// ============================================================
namespace zfu
{
    // texto en cursiva (inclina la tipografia)
    inline void italicText (juce::Graphics& g, const juce::String& t, juce::Rectangle<float> r, juce::Justification j, float shear = 0.2f)
    {
        juce::GlyphArrangement ga;
        ga.addFittedText (g.getCurrentFont(), t, r.getX(), r.getY(), r.getWidth(), r.getHeight(), j, 1);
        juce::Path p; ga.createPath (p);
        const float cy = r.getCentreY();
        p.applyTransform (juce::AffineTransform::shear (-shear, 0.0f).translated (shear * cy, 0.0f));
        g.fillPath (p);
    }

    enum class KnobStyle { knurled, glow, modern };

    class Look : public juce::LookAndFeel_V4
    {
    public:
        juce::Colour accent { 0xff3d8bff }, text { 0xffe9e9ee }, dim { 0xff8a8d96 }, bg { 0xff0b0c0f };
        KnobStyle style = KnobStyle::knurled;
        bool serifLabels = false;

        Look()
        {
            setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
            setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
            setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff111216));
            setColour (juce::PopupMenu::textColourId, juce::Colour (0xffe9e9ee));
            setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff0e0f13));
            setColour (juce::ComboBox::outlineColourId, juce::Colour (0xff2a2c33));
        }
        void refresh()
        {
            setColour (juce::Slider::textBoxTextColourId, text);
            setColour (juce::Label::textColourId, text);
            setColour (juce::PopupMenu::highlightedBackgroundColourId, accent.withAlpha (0.6f));
            setColour (juce::ComboBox::textColourId, text);
            setColour (juce::ComboBox::arrowColourId, text);
        }
        juce::Font font (float h, bool bold = true) const { return serifLabels ? zfc::serif (h, bold) : zfc::font (h, bold); }
        juce::Font getLabelFont (juce::Label&) override { return font (15.0f, false); }
        juce::Font getComboBoxFont (juce::ComboBox&) override { return font (16.0f, false); }
        juce::Font getPopupMenuFont() override { return font (16.0f, false); }

        void drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox&) override
        {
            auto r = juce::Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f);
            g.setColour (juce::Colour (0xff0d0e12)); g.fillRoundedRectangle (r, 5);
            g.setColour (juce::Colour (0xff2c2e36)); g.drawRoundedRectangle (r, 5, 1.0f);
            juce::Path a; const float cx = (float) w - 18, cy = h * 0.5f;
            a.startNewSubPath (cx - 6, cy - 3); a.lineTo (cx, cy + 3); a.lineTo (cx + 6, cy - 3);
            g.setColour (text); g.strokePath (a, juce::PathStrokeType (1.8f));
        }
        void positionComboBoxText (juce::ComboBox& b, juce::Label& l) override { l.setBounds (12, 1, b.getWidth() - 40, b.getHeight() - 2); l.setFont (getComboBoxFont (b)); }

        void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& s) override
        {
            auto b = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h);
            const float R = juce::jmin (b.getWidth(), b.getHeight()) * 0.5f - 2.0f;
            const auto c = b.getCentre();
            const float ang = a0 + pos * (a1 - a0);
            const bool bip = s.getProperties().getWithDefault ("bipolar", false);
            const float from = bip ? (a0 + a1) * 0.5f : a0;
            auto pt = [&] (float a, float r) { return juce::Point<float> (c.x + std::sin (a) * r, c.y - std::cos (a) * r); };

            if (style == KnobStyle::knurled)
            {
                // escala de ticks + arco de valor + perilla moleteada
                for (int i = 0; i <= 10; ++i)
                {
                    const float a = a0 + (a1 - a0) * i / 10.0f;
                    g.setColour (dim.withAlpha (0.7f));
                    g.drawLine ({ pt (a, R - 5), pt (a, R) }, 1.2f);
                }
                const float ar = R - 9;
                juce::Path val; val.addCentredArc (c.x, c.y, ar, ar, 0, juce::jmin (from, ang), juce::jmax (from, ang), true);
                g.setColour (accent.withAlpha (0.25f)); g.strokePath (val, juce::PathStrokeType (6.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
                g.setColour (accent); g.strokePath (val, juce::PathStrokeType (2.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
                const float kr = ar - 6;
                for (int i = 6; i >= 1; --i) { g.setColour (juce::Colours::black.withAlpha (0.12f)); g.fillEllipse (c.x - kr - i * 0.7f, c.y - kr - i * 0.7f + 4, (kr + i * 0.7f) * 2, (kr + i * 0.7f) * 2); }
                g.setGradientFill (juce::ColourGradient (juce::Colour (0xff3a3c42), c.x, c.y - kr, juce::Colour (0xff0a0b0d), c.x, c.y + kr, false));
                g.fillEllipse (c.x - kr, c.y - kr, kr * 2, kr * 2);
                for (int i = 0; i < 48; ++i)
                {
                    const float a = juce::MathConstants<float>::twoPi * i / 48.0f;
                    g.setColour (juce::Colours::white.withAlpha (0.04f + 0.08f * (0.5f + 0.5f * std::cos (a + 2.3f))));
                    g.drawLine ({ pt (a, kr * 0.84f), pt (a, kr) }, 1.0f);
                }
                const float cr = kr * 0.78f;
                g.setGradientFill (juce::ColourGradient (juce::Colour (0xff2d2f35), c.x - cr * 0.4f, c.y - cr * 0.7f, juce::Colour (0xff08090b), c.x + cr * 0.5f, c.y + cr * 0.8f, true));
                g.fillEllipse (c.x - cr, c.y - cr, cr * 2, cr * 2);
                for (float rr = cr * 0.15f; rr < cr; rr += 1.6f) { g.setColour (juce::Colours::white.withAlpha (0.02f)); g.drawEllipse (c.x - rr, c.y - rr, rr * 2, rr * 2, 0.5f); }
                g.setColour (juce::Colours::black); g.drawEllipse (c.x - kr, c.y - kr, kr * 2, kr * 2, 1.0f);
                g.setColour (juce::Colours::white.withAlpha (0.92f));
                g.drawLine ({ pt (ang, kr * 0.25f), pt (ang, kr * 0.9f) }, juce::jmax (2.0f, kr * 0.07f));
            }
            else if (style == KnobStyle::glow)
            {
                // perilla negra con aro de luz (REVERSEVERB)
                const float ar = R - 4;
                juce::Path track; track.addCentredArc (c.x, c.y, ar, ar, 0, a0, a1, true);
                g.setColour (juce::Colour (0xff1c1c22)); g.strokePath (track, juce::PathStrokeType (3.0f));
                juce::Path val; val.addCentredArc (c.x, c.y, ar, ar, 0, juce::jmin (from, ang), juce::jmax (from, ang), true);
                for (int k = 3; k >= 1; --k) { g.setColour (accent.withAlpha (0.12f)); g.strokePath (val, juce::PathStrokeType (3.0f + k * 4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); }
                g.setColour (accent); g.strokePath (val, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
                const float kr = ar - 7;
                for (int i = 8; i >= 1; --i) { g.setColour (juce::Colours::black.withAlpha (0.12f)); g.fillEllipse (c.x - kr - i * 0.7f, c.y - kr - i * 0.7f + 5, (kr + i * 0.7f) * 2, (kr + i * 0.7f) * 2); }
                g.setGradientFill (juce::ColourGradient (juce::Colour (0xff2b2b31), c.x - kr * 0.5f, c.y - kr, juce::Colour (0xff070709), c.x + kr * 0.4f, c.y + kr, false));
                g.fillEllipse (c.x - kr, c.y - kr, kr * 2, kr * 2);
                g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.16f), c.x, c.y - kr, juce::Colours::white.withAlpha (0.0f), c.x, c.y, false));
                g.fillEllipse (c.x - kr * 0.8f, c.y - kr * 0.95f, kr * 1.6f, kr);
                g.setColour (juce::Colour (0xff3a3a42)); g.drawEllipse (c.x - kr, c.y - kr, kr * 2, kr * 2, 1.0f);
                g.setColour (juce::Colours::white.withAlpha (0.95f));
                g.drawLine ({ pt (ang, kr * 0.5f), pt (ang, kr * 0.85f) }, juce::jmax (2.0f, kr * 0.08f));
            }
            else
            {
                // moderno: aro de valor grueso con brillo y perilla oscura (FILTERSWEEP)
                const float ar = R - 5;
                for (int i = 0; i <= 20; ++i)
                {
                    const float a = a0 + (a1 - a0) * i / 20.0f;
                    g.setColour ((a <= ang ? accent : dim).withAlpha (i % 5 == 0 ? 0.8f : 0.35f));
                    g.drawLine ({ pt (a, R - 1), pt (a, R + 2) }, 1.0f);
                }
                juce::Path val; val.addCentredArc (c.x, c.y, ar - 2, ar - 2, 0, juce::jmin (from, ang), juce::jmax (from, ang), true);
                for (int k = 3; k >= 1; --k) { g.setColour (accent.withAlpha (0.1f)); g.strokePath (val, juce::PathStrokeType (4.0f + k * 5.0f)); }
                g.setColour (accent); g.strokePath (val, juce::PathStrokeType (juce::jmax (3.0f, R * 0.07f)));
                const float kr = ar - juce::jmax (8.0f, R * 0.12f);
                for (int i = 8; i >= 1; --i) { g.setColour (juce::Colours::black.withAlpha (0.13f)); g.fillEllipse (c.x - kr - i * 0.7f, c.y - kr - i * 0.7f + 5, (kr + i * 0.7f) * 2, (kr + i * 0.7f) * 2); }
                g.setGradientFill (juce::ColourGradient (juce::Colour (0xff2c2a28), c.x, c.y - kr, juce::Colour (0xff0b0a0a), c.x, c.y + kr, false));
                g.fillEllipse (c.x - kr, c.y - kr, kr * 2, kr * 2);
                g.setColour (juce::Colour (0xff3b3835)); g.drawEllipse (c.x - kr, c.y - kr, kr * 2, kr * 2, 1.2f);
                g.setColour (juce::Colours::white.withAlpha (0.95f));
                g.drawLine ({ pt (ang, kr * 0.2f), pt (ang, kr * 0.85f) }, juce::jmax (2.2f, kr * 0.05f));
            }
        }
    };

    // perilla ligada a un parametro: nombre arriba, valor abajo
    struct CKnob : public juce::Component
    {
        juce::Slider slider { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::NoTextBox };
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
        juce::String name; Look* look; float nameH = 15.0f, valueH = 15.0f, maxKnob = 0.0f; bool showName = true, showValue = true, italic = false;
        juce::RangedAudioParameter* param;
        CKnob (juce::AudioProcessorValueTreeState& st, const juce::String& id, Look& lf, juce::String displayName = {}, bool bipolar = false)
            : look (&lf), param (st.getParameter (id))
        {
            name = displayName.isNotEmpty() ? displayName : param->getName (32).toUpperCase();
            slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.22f, juce::MathConstants<float>::pi * 2.78f, true);
            slider.getProperties().set ("bipolar", bipolar);
            slider.setDoubleClickReturnValue (true, param->convertFrom0to1 (param->getDefaultValue()));
            slider.setLookAndFeel (&lf);
            slider.onValueChange = [this] { repaint(); };
            addAndMakeVisible (slider);
            att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (st, id, slider);
        }
        ~CKnob() override { slider.setLookAndFeel (nullptr); }
        void resized() override
        {
            auto r = getLocalBounds();
            if (showName) r.removeFromTop ((int) nameH + 6);
            if (showValue) r.removeFromBottom ((int) valueH + 6);
            if (maxKnob > 0) r = r.withSizeKeepingCentre (juce::jmin (r.getWidth(), (int) maxKnob), juce::jmin (r.getHeight(), (int) maxKnob));
            slider.setBounds (r);
        }
        void paint (juce::Graphics& g) override
        {
            auto r = getLocalBounds().toFloat();
            g.setColour (look->text);
            g.setFont (look->font (nameH, ! look->serifLabels));
            if (showName)
            {
                auto t = r.removeFromTop (nameH + 4);
                if (italic) italicText (g, name, t, juce::Justification::centred, 0.18f); else g.drawText (name, t, juce::Justification::centred);
            }
            if (showValue)
            {
                g.setColour (look->text.withAlpha (0.9f));
                g.setFont (look->font (valueH, false));
                auto t = r.removeFromBottom (valueH + 4);
                const auto v = param->getCurrentValueAsText();
                if (italic) italicText (g, v, t, juce::Justification::centred, 0.18f); else g.drawText (v, t, juce::Justification::centred);
            }
        }
    };

    // botonera ligada a un parametro de opciones (o a un bool con 2 opciones)
    struct CButtons : public juce::Component, private juce::AudioProcessorValueTreeState::Listener, private juce::AsyncUpdater
    {
        juce::AudioProcessorValueTreeState& st; juce::String pid; juce::StringArray labels; Look* look;
        bool vertical = false, toggleMode = false; float radius = 5.0f, fontH = 14.0f; std::vector<int> map;
        CButtons (juce::AudioProcessorValueTreeState& s, juce::String id, Look& lf, juce::StringArray lab = {})
            : st (s), pid (std::move (id)), look (&lf)
        {
            auto* p = st.getParameter (pid);
            labels = lab.isEmpty() ? (dynamic_cast<juce::AudioParameterChoice*> (p) ? dynamic_cast<juce::AudioParameterChoice*> (p)->choices : juce::StringArray { "OFF", "ON" }) : lab;
            if (auto* b = dynamic_cast<juce::AudioParameterBool*> (p)) { toggleMode = labels.size() == 1; juce::ignoreUnused (b); }
            st.addParameterListener (pid, this);
        }
        ~CButtons() override { st.removeParameterListener (pid, this); cancelPendingUpdate(); }
        void parameterChanged (const juce::String&, float) override { triggerAsyncUpdate(); }
        void handleAsyncUpdate() override { repaint(); }
        int current() const { auto* p = st.getParameter (pid); return juce::roundToInt (p->convertFrom0to1 (p->getValue())); }
        int valueOf (int i) const { return i < (int) map.size() ? map[(size_t) i] : i; }
        juce::Rectangle<float> cell (int i) const
        {
            auto r = getLocalBounds().toFloat();
            const int n = labels.size();
            return vertical ? juce::Rectangle<float> (r.getX(), r.getY() + r.getHeight() * i / n, r.getWidth(), r.getHeight() / n)
                            : juce::Rectangle<float> (r.getX() + r.getWidth() * i / n, r.getY(), r.getWidth() / n, r.getHeight());
        }
        void mouseUp (const juce::MouseEvent& e) override
        {
            auto* p = st.getParameter (pid);
            for (int i = 0; i < labels.size(); ++i)
                if (cell (i).contains (e.position))
                {
                    const int v = toggleMode ? (current() ? 0 : 1) : valueOf (i);
                    p->beginChangeGesture(); p->setValueNotifyingHost (p->convertTo0to1 ((float) v)); p->endChangeGesture();
                }
        }
        void paint (juce::Graphics& g) override
        {
            const int cur = current();
            for (int i = 0; i < labels.size(); ++i)
            {
                auto c = cell (i).reduced (vertical ? 0.0f : 3.0f, vertical ? 3.0f : 0.0f);
                const bool on = toggleMode ? cur != 0 : valueOf (i) == cur;
                g.setColour (juce::Colour (0xff0b0c10)); g.fillRoundedRectangle (c, radius);
                if (on)
                {
                    g.setGradientFill (juce::ColourGradient (look->accent.withAlpha (0.55f), c.getX(), c.getY(), look->accent.withAlpha (0.25f), c.getX(), c.getBottom(), false));
                    g.fillRoundedRectangle (c, radius);
                    g.setColour (look->accent.withAlpha (0.25f)); g.drawRoundedRectangle (c.expanded (1.5f), radius + 1, 3.0f);
                }
                g.setColour (on ? look->accent.brighter (0.4f) : juce::Colour (0xff2a2c34)); g.drawRoundedRectangle (c, radius, 1.2f);
                g.setColour (on ? juce::Colours::white : look->text.withAlpha (0.8f));
                g.setFont (look->font (fontH, ! look->serifLabels));
                g.drawFittedText (labels[i], c.reduced (4, 0).toNearestInt(), juce::Justification::centred, 1);
            }
        }
    };

    // textura de metal rayado, teñida con el color del tema
    inline juce::Image metalTexture (int w, int h, juce::Colour tint, float amount = 1.0f, int seed = 3)
    {
        juce::Image img (juce::Image::ARGB, w, h, true);
        juce::Graphics t (img);
        juce::Random r (seed);
        for (int i = 0; i < 60; ++i)   // manchas
        {
            const float x = r.nextFloat() * w, y = r.nextFloat() * h, s = 40 + r.nextFloat() * 220;
            t.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.025f * r.nextFloat() * amount), x, y, juce::Colours::transparentWhite, x + s, y, true));
            t.fillEllipse (x - s, y - s, s * 2, s * 2);
        }
        for (int i = 0; i < 900; ++i)  // rayas
        {
            const float x = r.nextFloat() * w, y = r.nextFloat() * h, l = 6 + r.nextFloat() * 70, a = (r.nextFloat() - 0.5f) * 0.8f;
            t.setColour ((r.nextFloat() < 0.25f ? tint : juce::Colours::white).withAlpha ((0.03f + 0.07f * r.nextFloat()) * amount));
            t.drawLine (x, y, x + std::cos (a) * l, y + std::sin (a) * l, 0.6f);
        }
        // manchas de color en los bordes (como pintura gastada)
        for (int i = 0; i < 26; ++i)
        {
            const bool left = r.nextBool();
            const float x = left ? r.nextFloat() * w * 0.12f : w - r.nextFloat() * w * 0.12f, y = r.nextFloat() * h, s = 30 + r.nextFloat() * 90;
            t.setGradientFill (juce::ColourGradient (tint.withAlpha (0.12f * amount), x, y, tint.withAlpha (0.0f), x + s, y, true));
            t.fillEllipse (x - s, y - s, s * 2, s * 2);
        }
        for (int i = 0; i < 6000; ++i) { t.setColour (juce::Colours::white.withAlpha (0.04f * r.nextFloat() * amount)); t.fillRect (r.nextFloat() * w, r.nextFloat() * h, 1.0f, 1.0f); }
        return img;
    }

    // zona clickeable simple (el dibujo lo hace el panel)
    struct ClickArea : public juce::Component
    {
        std::function<void()> onClick;
        void mouseUp (const juce::MouseEvent& e) override { if (getLocalBounds().contains (e.getPosition()) && onClick) onClick(); }
    };

    // tornillo
    inline void screw (juce::Graphics& g, juce::Point<float> p, float r = 6.0f)
    {
        g.setColour (juce::Colours::black.withAlpha (0.5f)); g.fillEllipse (p.x - r, p.y - r + 1.5f, r * 2, r * 2);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff8d9098), p.x - r * 0.6f, p.y - r * 0.7f, juce::Colour (0xff25272c), p.x + r * 0.7f, p.y + r, true));
        g.fillEllipse (p.x - r, p.y - r, r * 2, r * 2);
        g.setColour (juce::Colour (0xff15161a));
        g.drawLine (p.x - r * 0.6f, p.y - r * 0.2f, p.x + r * 0.6f, p.y + r * 0.2f, 1.4f);
        g.drawLine (p.x - r * 0.2f, p.y + r * 0.6f, p.x + r * 0.2f, p.y - r * 0.6f, 1.4f);
    }

    // icono de encendido
    inline void powerIcon (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c, bool on)
    {
        if (on) for (int k = 3; k >= 1; --k) { g.setColour (c.withAlpha (0.12f)); juce::Path p; p.addCentredArc (r.getCentreX(), r.getCentreY(), r.getWidth() * 0.4f, r.getWidth() * 0.4f, 0, 0.6f, juce::MathConstants<float>::twoPi - 0.6f, true); g.strokePath (p, juce::PathStrokeType (2.5f + k * 3.0f)); }
        g.setColour (on ? c : c.withAlpha (0.35f));
        juce::Path p; p.addCentredArc (r.getCentreX(), r.getCentreY(), r.getWidth() * 0.4f, r.getWidth() * 0.4f, 0, 0.6f, juce::MathConstants<float>::twoPi - 0.6f, true);
        g.strokePath (p, juce::PathStrokeType (2.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.drawLine (r.getCentreX(), r.getY() + r.getHeight() * 0.05f, r.getCentreX(), r.getCentreY(), 2.6f);
    }

    // boton de encendido ligado a un bool
    struct PowerButton : public juce::Component, private juce::AudioProcessorValueTreeState::Listener, private juce::AsyncUpdater
    {
        juce::AudioProcessorValueTreeState& st; juce::String pid; Look* look;
        PowerButton (juce::AudioProcessorValueTreeState& s, juce::String id, Look& lf) : st (s), pid (std::move (id)), look (&lf) { st.addParameterListener (pid, this); setTooltip ("Encender / apagar el efecto"); }
        ~PowerButton() override { st.removeParameterListener (pid, this); cancelPendingUpdate(); }
        void parameterChanged (const juce::String&, float) override { triggerAsyncUpdate(); }
        void handleAsyncUpdate() override { repaint(); }
        bool isOn() const { return st.getParameter (pid)->getValue() > 0.5f; }
        void mouseUp (const juce::MouseEvent&) override { auto* p = st.getParameter (pid); p->beginChangeGesture(); p->setValueNotifyingHost (isOn() ? 0.0f : 1.0f); p->endChangeGesture(); }
        void paint (juce::Graphics& g) override { powerIcon (g, getLocalBounds().toFloat().reduced (4), look->accent, isOn()); }
        void setTooltip (const juce::String&) {}
    };
}
