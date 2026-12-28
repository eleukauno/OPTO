#pragma once
#include "Processor.h"
#include "HustleKit.h"
#include "ZFLook.h"

// =====================================================================================
//  SOUL THEORY — interfaz (lienzo 1680 x 1040): carmesi profundo, negro, oro antiguo
// =====================================================================================
namespace stu
{
    using R = juce::Rectangle<float>;
    // ------------------------------------------------------------------ skins
    //  0 Graphite: monocromo grafito con plata   1 Ivory: monocromo negro con marfil   2 Crimson: el original rojo y oro
    inline int skin = 0;
    inline juce::Colour bg, crimson, red, deep, gold, goldHi, cream, dim, panelA, panelB, line, onTop, onBot, onText;
    // convierte un color del diseno original al skin actual (keep = cuanto color conserva)
    inline juce::Colour T (juce::uint32 argb, float keep = 0.0f)
    {
        const juce::Colour c (argb);
        if (skin == 2) return c;
        const float r = c.getFloatRed(), g = c.getFloatGreen(), b = c.getFloatBlue();
        const float mx = juce::jmax (r, g, b), mean = (r + g + b) / 3.0f;
        const float v = mx * 0.62f + mean * 0.38f;
        const juce::Colour grey = skin == 0 ? juce::Colour::fromFloatRGBA (v * 0.97f, v * 0.99f, juce::jmin (1.0f, v * 1.05f), c.getFloatAlpha())
                                            : juce::Colour::fromFloatRGBA (juce::jmin (1.0f, v * 1.04f), v, v * 0.92f, c.getFloatAlpha());
        return keep > 0 ? grey.interpolatedWith (c, keep) : grey;
    }
    inline void applySkin (int s)
    {
        skin = juce::jlimit (0, 2, s);
        if (skin == 2)
        {
            bg = juce::Colour (0xff0a0404); crimson = juce::Colour (0xffc0161c); red = juce::Colour (0xffff3b3b); deep = juce::Colour (0xff3a0507);
            gold = juce::Colour (0xffc9a45c); goldHi = juce::Colour (0xffe9cd8f); cream = juce::Colour (0xffeadcc4); dim = juce::Colour (0xff9c8670);
            panelA = juce::Colour (0xff1c0a0a); panelB = juce::Colour (0xff0d0505); line = juce::Colour (0xff4a2a1c);
            onTop = juce::Colour (0xffd0222a); onBot = juce::Colour (0xff5a080b); onText = juce::Colours::white;
        }
        else if (skin == 0)
        {
            bg = juce::Colour (0xff08090a); crimson = juce::Colour (0xff8d939b); red = juce::Colour (0xffe9edf2); deep = juce::Colour (0xff2a2d31);
            gold = juce::Colour (0xff9aa1aa); goldHi = juce::Colour (0xffdfe4ea); cream = juce::Colour (0xffd9dde2); dim = juce::Colour (0xff80868e);
            panelA = juce::Colour (0xff17191c); panelB = juce::Colour (0xff0b0c0e); line = juce::Colour (0xff34383d);
            onTop = juce::Colour (0xffeef1f4); onBot = juce::Colour (0xff9da3aa); onText = juce::Colour (0xff0c0d0f);
        }
        else
        {
            bg = juce::Colour (0xff0a0908); crimson = juce::Colour (0xffa3977f); red = juce::Colour (0xfff1e8d6); deep = juce::Colour (0xff2e2a24);
            gold = juce::Colour (0xffb4a685); goldHi = juce::Colour (0xffeee2c6); cream = juce::Colour (0xffe8dfcd); dim = juce::Colour (0xff8d8576);
            panelA = juce::Colour (0xff1a1816); panelB = juce::Colour (0xff0d0c0b); line = juce::Colour (0xff3a352e);
            onTop = juce::Colour (0xfff3ead8); onBot = juce::Colour (0xffb3a68b); onText = juce::Colour (0xff12100d);
        }
    }

    inline juce::Font serif (float h, bool bold = false, float k = 0.0f) { return zfc::serif (h, bold, k); }

    inline void ornament (juce::Graphics& g, R r, float a = 1.0f)
    {
        // marco fino con esquinas ornamentales
        g.setColour (gold.withAlpha (0.35f * a)); g.drawRoundedRectangle (r, 6.0f, 1.0f);
        g.setColour (gold.withAlpha (0.18f * a)); g.drawRoundedRectangle (r.reduced (3.5f), 4.0f, 0.8f);
        const float s = 10.0f;
        for (int i = 0; i < 4; ++i)
        {
            const float x = (i % 2 == 0) ? r.getX() + 4 : r.getRight() - 4, y = (i < 2) ? r.getY() + 4 : r.getBottom() - 4;
            const float dx = (i % 2 == 0) ? 1.0f : -1.0f, dy = (i < 2) ? 1.0f : -1.0f;
            juce::Path p; p.startNewSubPath (x, y + dy * s); p.quadraticTo (x, y, x + dx * s, y);
            g.setColour (goldHi.withAlpha (0.55f * a)); g.strokePath (p, juce::PathStrokeType (1.2f));
            g.fillEllipse (x + dx * 2.5f - 1.3f, y + dy * 2.5f - 1.3f, 2.6f, 2.6f);
        }
    }

    inline void panel (juce::Graphics& g, R r, bool lit = false)
    {
        g.setColour (juce::Colours::black.withAlpha (0.7f)); g.fillRoundedRectangle (r.translated (0, 3).expanded (2), 8.0f);
        g.setGradientFill (juce::ColourGradient (panelA, r.getX(), r.getY(), panelB, r.getX(), r.getBottom(), false));
        g.fillRoundedRectangle (r, 7.0f);
        // textura de cuero / grano sutil
        juce::Random rr ((juce::int64) (r.getX() * 7 + r.getY() * 3));
        for (int i = 0; i < (int) (r.getWidth() * r.getHeight() / 900); ++i)
        {
            g.setColour (T (0xff8a1010).withAlpha (0.025f + rr.nextFloat() * 0.03f));
            g.fillEllipse (r.getX() + rr.nextFloat() * r.getWidth(), r.getY() + rr.nextFloat() * r.getHeight(), 2.0f + rr.nextFloat() * 6, 1.0f + rr.nextFloat() * 3);
        }
        if (lit) { g.setGradientFill (juce::ColourGradient (crimson.withAlpha (0.16f), r.getCentreX(), r.getY(), juce::Colours::transparentBlack, r.getCentreX(), r.getY() + 60, false)); g.fillRoundedRectangle (r, 7.0f); }
        ornament (g, r);
    }

    inline void title (juce::Graphics& g, R r, const juce::String& t, float size = 17.0f)
    {
        g.setColour (cream); g.setFont (serif (size, false, 0.22f));
        g.drawText (t.toUpperCase(), r, juce::Justification::centred);
    }

    inline void redButton (juce::Graphics& g, R r, bool on, bool hover, bool down)
    {
        if (on)
        {
            for (int i = 3; i >= 1; --i) { g.setColour (red.withAlpha (0.06f * (4 - i))); g.fillRoundedRectangle (r.expanded ((float) i * 2.5f), 6.0f + i); }
            g.setGradientFill (juce::ColourGradient (onTop, r.getX(), r.getY(), onBot, r.getX(), r.getBottom(), false));
        }
        else g.setGradientFill (juce::ColourGradient (T (hover ? 0xff2c1010 : 0xff1e0b0b), r.getX(), r.getY(), T (0xff0c0404), r.getX(), r.getBottom(), false));
        g.fillRoundedRectangle (r, 5.0f);
        g.setColour (on ? red.withAlpha (0.9f) : gold.withAlpha (hover ? 0.55f : 0.3f)); g.drawRoundedRectangle (r.reduced (0.5f), 5.0f, on ? 1.4f : 1.0f);
        if (down) { g.setColour (juce::Colours::black.withAlpha (0.25f)); g.fillRoundedRectangle (r, 5.0f); }
    }

    // ------------------------------------------------------------------ look
    class Look : public juce::LookAndFeel_V4
    {
    public:
        Look() { refresh(); }
        void refresh()
        {
            setColour (juce::PopupMenu::backgroundColourId, T (0xff140606));
            setColour (juce::PopupMenu::textColourId, cream);
            setColour (juce::PopupMenu::highlightedBackgroundColourId, crimson.withAlpha (0.8f));
            setColour (juce::PopupMenu::highlightedTextColourId, onText);
            setColour (juce::PopupMenu::headerTextColourId, gold);
            setColour (juce::ComboBox::textColourId, cream);
            setColour (juce::TooltipWindow::backgroundColourId, T (0xff1a0808));
            setColour (juce::TooltipWindow::textColourId, cream);
            setColour (juce::TooltipWindow::outlineColourId, gold.withAlpha (0.5f));
            setColour (juce::TextEditor::backgroundColourId, T (0xff140606));
            setColour (juce::TextEditor::textColourId, cream);
            setColour (juce::TextEditor::outlineColourId, gold.withAlpha (0.4f));
            setColour (juce::TextEditor::focusedOutlineColourId, red);
            setColour (juce::AlertWindow::backgroundColourId, T (0xff140606));
            setColour (juce::AlertWindow::textColourId, cream);
            setColour (juce::TextButton::buttonColourId, T (0xff2a0c0c));
            setColour (juce::TextButton::textColourOffId, cream);
        }
        juce::Font getPopupMenuFont() override { return serif (16.0f); }
        juce::Font getComboBoxFont (juce::ComboBox&) override { return serif (15.5f); }
        void drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& b) override
        {
            R r (0, 0, (float) w, (float) h);
            g.setGradientFill (juce::ColourGradient (T (0xff1e0909), 0, 0, T (0xff0d0404), 0, (float) h, false));
            g.fillRoundedRectangle (r.reduced (0.5f), 4.0f);
            g.setColour (b.isMouseOver() ? gold.withAlpha (0.7f) : gold.withAlpha (0.38f)); g.drawRoundedRectangle (r.reduced (0.5f), 4.0f, 1.0f);
            juce::Path p; const float cx = w - 13.0f, cy = h * 0.5f;
            p.addTriangle (cx - 4.5f, cy - 2.5f, cx + 4.5f, cy - 2.5f, cx, cy + 3.0f);
            g.setColour (cream); g.fillPath (p);
        }
        void positionComboBoxText (juce::ComboBox& b, juce::Label& l) override { l.setBounds (8, 0, b.getWidth() - 26, b.getHeight()); l.setFont (getComboBoxFont (b)); }
        void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& s) override
        {
            const float d = (float) juce::jmin (w, h) - 6.0f; const float cx = x + w * 0.5f, cy = y + h * 0.5f, rad = d * 0.5f;
            const float ang = a0 + pos * (a1 - a0);
            // aro de valor
            juce::Path track; track.addCentredArc (cx, cy, rad + 2.5f, rad + 2.5f, 0, a0, a1, true);
            g.setColour (T (0xff250808)); g.strokePath (track, juce::PathStrokeType (3.0f));
            juce::Path val; val.addCentredArc (cx, cy, rad + 2.5f, rad + 2.5f, 0, a0, ang, true);
            g.setColour (red.withAlpha (0.25f)); g.strokePath (val, juce::PathStrokeType (7.0f));
            g.setColour (red); g.strokePath (val, juce::PathStrokeType (2.6f));
            // cuerpo metalico
            g.setColour (juce::Colours::black.withAlpha (0.6f)); g.fillEllipse (cx - rad, cy - rad + 2.5f, rad * 2, rad * 2);
            g.setGradientFill (juce::ColourGradient (T (0xff5a5050), cx - rad * 0.6f, cy - rad * 0.8f, T (0xff0c0909), cx + rad * 0.5f, cy + rad, true));
            g.fillEllipse (cx - rad, cy - rad, rad * 2, rad * 2);
            // moleteado
            for (int i = 0; i < 36; ++i)
            {
                const float t = juce::MathConstants<float>::twoPi * i / 36.0f;
                g.setColour (juce::Colours::white.withAlpha (i % 2 ? 0.05f : 0.12f));
                g.drawLine (cx + std::sin (t) * rad * 0.86f, cy - std::cos (t) * rad * 0.86f, cx + std::sin (t) * rad * 0.99f, cy - std::cos (t) * rad * 0.99f, 1.0f);
            }
            const float ir = rad * 0.72f;
            g.setGradientFill (juce::ColourGradient (T (0xff2c2424), cx, cy - ir, T (0xff070505), cx, cy + ir, false));
            g.fillEllipse (cx - ir, cy - ir, ir * 2, ir * 2);
            g.setColour (gold.withAlpha (0.35f)); g.drawEllipse (cx - ir, cy - ir, ir * 2, ir * 2, 0.8f);
            // indicador
            const float ix = cx + std::sin (ang) * ir * 0.8f, iy = cy - std::cos (ang) * ir * 0.8f;
            g.setColour (red.withAlpha (0.35f)); g.drawLine (cx + std::sin (ang) * ir * 0.2f, cy - std::cos (ang) * ir * 0.2f, ix, iy, 5.0f);
            g.setColour (T (0xffff6a6a)); g.drawLine (cx + std::sin (ang) * ir * 0.25f, cy - std::cos (ang) * ir * 0.25f, ix, iy, 2.0f);
            juce::ignoreUnused (s);
        }
        void drawTickBox (juce::Graphics& g, juce::Component&, float x, float y, float w, float h, bool ticked, bool, bool, bool) override
        {
            R r (x, y, w, h);
            g.setColour (T (0xff120505)); g.fillRoundedRectangle (r, 3.0f);
            g.setColour (ticked ? red : gold.withAlpha (0.4f)); g.drawRoundedRectangle (r.reduced (0.5f), 3.0f, 1.2f);
            if (ticked)
            {
                g.setColour (crimson); g.fillRoundedRectangle (r.reduced (2.0f), 2.0f);
                juce::Path p; p.startNewSubPath (r.getX() + w * 0.25f, r.getCentreY()); p.lineTo (r.getX() + w * 0.43f, r.getBottom() - h * 0.27f); p.lineTo (r.getRight() - w * 0.22f, r.getY() + h * 0.27f);
                g.setColour (onText); g.strokePath (p, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            }
        }
        void drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool hover, bool down) override
        {
            const float bs = 18.0f;
            drawTickBox (g, b, 2, (b.getHeight() - bs) * 0.5f, bs, bs, b.getToggleState(), true, hover, down);
            g.setColour (b.getToggleState() ? cream : cream.withAlpha (0.75f)); g.setFont (serif (16.0f));
            g.drawText (b.getButtonText(), juce::Rectangle<int> (30, 0, b.getWidth() - 30, b.getHeight()), juce::Justification::centredLeft);
        }
        void drawPopupMenuBackground (juce::Graphics& g, int w, int h) override
        {
            g.fillAll (T (0xff120505));
            g.setColour (gold.withAlpha (0.45f)); g.drawRect (0, 0, w, h, 1);
        }
    };

    // ------------------------------------------------------------------ perilla con etiqueta
    struct Knob : public juce::Component
    {
        enum Style { stacked, row, small };
        juce::Slider s { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::NoTextBox };
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
        juce::RangedAudioParameter* p; juce::String label; Style style;
        Knob (juce::AudioProcessorValueTreeState& st, const juce::String& id, juce::String lab, Style sty = stacked) : p (st.getParameter (id)), label (std::move (lab)), style (sty)
        {
            jassert (p != nullptr);
            s.setRotaryParameters (juce::MathConstants<float>::pi * 1.22f, juce::MathConstants<float>::pi * 2.78f, true);
            s.setDoubleClickReturnValue (true, p->convertFrom0to1 (p->getDefaultValue()));
            s.onValueChange = [this] { repaint(); };
            s.setTooltip (p->getName (64));
            addAndMakeVisible (s);
            att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (st, id, s);
        }
        void resized() override
        {
            auto r = getLocalBounds();
            if (style == row) { r.removeFromLeft ((int) (r.getWidth() * 0.5f)); r.removeFromRight (46); s.setBounds (r.withSizeKeepingCentre (juce::jmin (r.getWidth(), r.getHeight()), juce::jmin (r.getWidth(), r.getHeight()))); }
            else { r.removeFromBottom (style == small ? 30 : 36); const int d = juce::jmin (r.getWidth(), r.getHeight()); s.setBounds (r.withSizeKeepingCentre (d, d)); }
        }
        void paint (juce::Graphics& g) override
        {
            auto r = getLocalBounds().toFloat();
            const juce::String v = p->getCurrentValueAsText();
            if (style == row)
            {
                g.setColour (cream); g.setFont (serif (15.5f, false, 0.12f)); g.drawText (label.toUpperCase(), r.removeFromLeft (r.getWidth() * 0.5f), juce::Justification::centredLeft);
                g.setColour (cream.withAlpha (0.85f)); g.setFont (serif (14.0f)); g.drawText (v, r.removeFromRight (46), juce::Justification::centredRight);
                return;
            }
            auto b = r.removeFromBottom (style == small ? 30.0f : 36.0f);
            g.setColour (cream); g.setFont (serif (style == small ? 13.0f : 15.5f));
            g.drawText (label, b.removeFromTop (b.getHeight() * 0.55f), juce::Justification::centred);
            g.setColour (dim); g.setFont (serif (style == small ? 12.0f : 13.0f)); g.drawText (v, b, juce::Justification::centred);
        }
    };

    struct Combo : public juce::ComboBox
    {
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> att;
        Combo (juce::AudioProcessorValueTreeState& st, const juce::String& id)
        {
            if (auto* c = dynamic_cast<juce::AudioParameterChoice*> (st.getParameter (id))) addItemList (c->choices, 1);
            att = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (st, id, *this);
        }
    };

    struct Check : public juce::ToggleButton
    {
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> att;
        Check (juce::AudioProcessorValueTreeState& st, const juce::String& id, const juce::String& text) : juce::ToggleButton (text) { att = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (st, id, *this); }
    };

    // boton ligado a un bool (mute / solo / lock) dibujado a mano
    struct ParamBtn : public hk::Btn, private juce::AudioProcessorValueTreeState::Listener, private juce::AsyncUpdater
    {
        juce::AudioProcessorValueTreeState& st; juce::String id; juce::String text; int kind = 0;   // 0 texto, 1 candado, 2 power
        ParamBtn (juce::AudioProcessorValueTreeState& s, juce::String pid, juce::String t, int k = 0) : st (s), id (std::move (pid)), text (std::move (t)), kind (k)
        {
            st.addParameterListener (id, this);
            onClick = [this] { auto* p = st.getParameter (id); p->beginChangeGesture(); p->setValueNotifyingHost (isOn() ? 0.0f : 1.0f); p->endChangeGesture(); };
            draw = [this] (juce::Graphics& g, R r, bool h, bool d)
            {
                const bool o = isOn();
                if (kind == 1)
                {
                    g.setColour (o ? red : (h ? cream : dim)); hk::icon::lock (g, r.reduced (2), o, 1.6f); return;
                }
                if (kind == 2)
                {
                    g.setColour (o ? red : dim.withAlpha (0.7f)); if (o) { g.setColour (red.withAlpha (0.25f)); g.fillEllipse (r.reduced (1)); g.setColour (red); }
                    hk::icon::power (g, r.reduced (r.getWidth() * 0.2f), 1.8f); return;
                }
                redButton (g, r, o, h, d);
                g.setColour (o ? onText : cream.withAlpha (0.8f)); g.setFont (serif (13.5f, true)); g.drawText (text, r, juce::Justification::centred);
            };
        }
        ~ParamBtn() override { st.removeParameterListener (id, this); cancelPendingUpdate(); }
        bool isOn() const { return st.getParameter (id)->getValue() > 0.5f; }
        void parameterChanged (const juce::String&, float) override { triggerAsyncUpdate(); }
        void handleAsyncUpdate() override { repaint(); }
    };

    inline std::function<void (juce::Graphics&, R, bool, bool)> textBtn (juce::String t, float fs = 16.0f, std::function<bool()> active = {})
    {
        return [t, fs, active] (juce::Graphics& g, R r, bool h, bool d)
        {
            const bool on = active && active();
            redButton (g, r, on, h, d);
            g.setColour (on ? onText : cream); g.setFont (serif (fs, false, 0.14f)); g.drawText (t, r, juce::Justification::centred);
        };
    }

    // ------------------------------------------------------------------ piano roll con acordes y secciones
    class Roll : public hk::PianoRoll
    {
    public:
        const st::Composition* comp = nullptr; bool flats = true; bool showSections = false;
        void paint (juce::Graphics& g) override
        {
            hk::PianoRoll::paint (g);
            if (comp == nullptr) return;
            auto ga = gridArea();
            g.saveState(); g.reduceClipRegion (ga.toNearestInt());
            g.setFont (serif (13.0f, true));
            for (auto& c : comp->chords)
            {
                const float x = xOf (c.start), x2 = xOf (c.start + c.len);
                if (x2 < ga.getX() || x > ga.getRight()) continue;
                const auto nm = c.name (flats);
                R box (x + 2, ga.getY() + 2, juce::jmin (x2 - x - 4, 12.0f + nm.length() * 7.5f), 17);
                g.setColour (T (0xcc120404)); g.fillRoundedRectangle (box, 3);
                g.setColour (goldHi.withAlpha (0.95f)); g.drawText (nm, box.reduced (4, 0), juce::Justification::centredLeft, true);
            }
            if (showSections)
                for (auto& s : comp->sections)
                {
                    const float x = xOf (s.start);
                    g.setColour (gold.withAlpha (0.65f)); g.drawVerticalLine ((int) x, ga.getY(), ga.getBottom());
                    g.setFont (serif (13.0f, false, 0.2f)); g.setColour (gold);
                    g.drawText (s.name, juce::Rectangle<float> (x + 4, ga.getY() + 22, 140, 16), juce::Justification::centredLeft);
                }
            g.restoreState();
        }
    };

    // ------------------------------------------------------------------ tarjetas de la progresion
    class Cards : public juce::Component
    {
    public:
        std::function<void (int)> onSelect, onMenu;
        const st::Composition* comp = nullptr; bool flats = true;
        int selected = 0, page = 0, perPage = 4; int playing = -1;
        int numPages() const { return comp == nullptr ? 1 : juce::jmax (1, ((int) comp->chords.size() + perPage - 1) / perPage); }
        void paint (juce::Graphics& g) override
        {
            if (comp == nullptr) return;
            auto r = getLocalBounds().toFloat();
            const float aw = 34.0f;
            // flechas
            g.setColour (page > 0 ? cream : dim.withAlpha (0.3f)); hk::icon::chevron (g, r.withWidth (aw).reduced (6, 14), false, 2.2f);
            g.setColour (page < numPages() - 1 ? cream : dim.withAlpha (0.3f)); hk::icon::chevron (g, r.withTrimmedLeft (r.getWidth() - aw).reduced (6, 14), true, 2.2f);
            auto area = r.reduced (aw + 8, 0);
            const float gap = 10.0f, w = (area.getWidth() - gap * (perPage - 1)) / perPage;
            for (int k = 0; k < perPage; ++k)
            {
                const int i = page * perPage + k;
                R c (area.getX() + k * (w + gap), area.getY(), w, area.getHeight());
                if (i >= (int) comp->chords.size()) { g.setColour (T (0xff120505)); g.fillRoundedRectangle (c, 5); g.setColour (gold.withAlpha (0.12f)); g.drawRoundedRectangle (c, 5, 1); continue; }
                const auto& ch = comp->chords[(size_t) i];
                const bool sel = i == selected, pl = i == playing;
                redButton (g, c, sel, false, false);
                if (pl && ! sel) { g.setColour (goldHi.withAlpha (0.6f)); g.drawRoundedRectangle (c.reduced (1), 5, 1.6f); }
                g.setColour (sel ? onText : cream);
                g.setFont (serif (25.0f)); g.drawText (ch.roman, c.withTrimmedBottom (c.getHeight() * 0.42f), juce::Justification::centredBottom);
                g.setFont (serif (17.0f)); g.drawText (ch.name (flats), c.withTrimmedTop (c.getHeight() * 0.56f).withTrimmedBottom (6), juce::Justification::centred);
                g.setColour (dim); g.setFont (serif (11.0f)); g.drawText (juce::String (i + 1), c.reduced (7, 4), juce::Justification::topLeft);
                if (ch.locked) { g.setColour (red); hk::icon::lock (g, R (c.getRight() - 22, c.getY() + 5, 16, 16), true, 1.5f); }
                g.setColour (cream.withAlpha (0.45f)); hk::icon::chevron (g, R (c.getRight() - 20, c.getBottom() - 22, 14, 16), true, 1.4f);
            }
        }
        int hit (juce::Point<float> p) const
        {
            auto r = getLocalBounds().toFloat(); const float aw = 34.0f;
            if (p.x < aw) return -2; if (p.x > r.getRight() - aw) return -3;
            auto area = r.reduced (aw + 8, 0); const float gap = 10.0f, w = (area.getWidth() - gap * (perPage - 1)) / perPage;
            const int k = (int) ((p.x - area.getX()) / (w + gap)); const int i = page * perPage + k;
            return comp != nullptr && i < (int) comp->chords.size() && k >= 0 && k < perPage ? i : -1;
        }
        void mouseUp (const juce::MouseEvent& e) override
        {
            const int h = hit (e.position);
            if (h == -2) { page = juce::jmax (0, page - 1); repaint(); return; }
            if (h == -3) { page = juce::jmin (numPages() - 1, page + 1); repaint(); return; }
            if (h < 0) return;
            selected = h; repaint();
            if (e.mods.isPopupMenu() || e.position.y > getHeight() - 26 && e.position.x > 0) { if (onMenu) onMenu (h); }
            else if (onSelect) onSelect (h);
        }
    };

    // ------------------------------------------------------------------ perillas para elegir y cambiar cada acorde
    class ChordEdit : public juce::Component
    {
    public:
        juce::Slider sel, root, type;
        std::function<void (int)> onSelect;
        std::function<void (int, int, bool)> onChange;   // fundamental, tipo, deshacer
        ChordEdit()
        {
            for (auto* k : { &sel, &root, &type })
            {
                k->setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag); k->setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
                k->setRotaryParameters (juce::MathConstants<float>::pi * 1.22f, juce::MathConstants<float>::pi * 2.78f, true);
                k->setMouseDragSensitivity (140);
                addAndMakeVisible (k);
            }
            sel.setRange (1, 4, 1); root.setRange (0, 11, 1); type.setRange (0, (double) st::chordTypes().size() - 1, 1);
            sel.setTooltip ("Select chord (also click a card)"); root.setTooltip ("Root of the selected chord"); type.setTooltip ("Chord type of the selected chord");
            sel.onValueChange = [this] { if (! syncing && onSelect) onSelect ((int) sel.getValue() - 1); repaint(); };
            for (auto* k : { &root, &type })
            {
                k->onDragStart = [this] { dragging = true; firstStep = true; };
                k->onDragEnd = [this] { dragging = false; };
                k->onValueChange = [this] { if (syncing) return; custom = false; const bool u = ! dragging || firstStep; firstStep = false; if (onChange) onChange ((int) root.getValue(), (int) type.getValue(), u); repaint(); };
            }
        }
        void sync (int index, int count, const st::Chord* c, bool fl)
        {
            syncing = true; flats = fl;
            sel.setRange (1, juce::jmax (2, count), 1); sel.setValue (index + 1, juce::dontSendNotification);
            if (c != nullptr)
            {
                root.setValue (c->root, juce::dontSendNotification);
                const int t = st::chordTypeOf (*c); custom = t < 0; customName = c->name (fl);
                if (t >= 0) type.setValue (t, juce::dontSendNotification);
            }
            syncing = false; repaint();
        }
        void resized() override
        {
            const int w = getWidth() / 3;
            for (int i = 0; i < 3; ++i) { auto* k = i == 0 ? &sel : i == 1 ? &root : &type; k->setBounds (i * w + (w - 46) / 2, 0, 46, 46); }
        }
        void paint (juce::Graphics& g) override
        {
            const int w = getWidth() / 3;
            const char* lab[3] = { "CHORD", "ROOT", "TYPE" };
            const auto t = (int) type.getValue();
            juce::String val[3] = { juce::String ((int) sel.getValue()), hk::noteName ((int) root.getValue(), flats),
                                    custom ? customName : hk::noteName ((int) root.getValue(), flats) + st::chordTypes()[(size_t) juce::jlimit (0, (int) st::chordTypes().size() - 1, t)].label };
            for (int i = 0; i < 3; ++i)
            {
                g.setColour (cream); g.setFont (serif (12.5f, false, 0.2f)); g.drawText (lab[i], i * w, 47, w, 15, juce::Justification::centred);
                g.setColour (goldHi); g.setFont (serif (14.0f)); g.drawFittedText (val[i], i * w, 62, w, 18, juce::Justification::centred, 1, 0.7f);
            }
        }
    private:
        bool syncing = false, dragging = false, firstStep = false, custom = false, flats = true; juce::String customName;
    };

    // ------------------------------------------------------------------ teclado inferior
    class Keys : public juce::MidiKeyboardComponent
    {
    public:
        Keys (SoulTheoryProcessor& p) : juce::MidiKeyboardComponent (p.keyboard, juce::MidiKeyboardComponent::horizontalKeyboard), proc (p)
        {
            setAvailableRange (24, 108); setScrollButtonsVisible (false); setOctaveForMiddleC (4);
            setColour (juce::MidiKeyboardComponent::whiteNoteColourId, T (0xffe9dcc6));
            setColour (juce::MidiKeyboardComponent::blackNoteColourId, T (0xff111010));
            setColour (juce::MidiKeyboardComponent::keySeparatorLineColourId, T (0xff3a2a24));
            setColour (juce::MidiKeyboardComponent::keyDownOverlayColourId, red.withAlpha (0.75f));
            setColour (juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId, gold.withAlpha (0.25f));
            setColour (juce::MidiKeyboardComponent::shadowColourId, juce::Colours::black.withAlpha (0.5f));
        }
        SoulTheoryProcessor& proc;
        void resized() override { setKeyWidth (getWidth() / 50.0f); juce::MidiKeyboardComponent::resized(); }
        void drawWhiteNote (int n, juce::Graphics& g, juce::Rectangle<float> a, bool down, bool over, juce::Colour lc, juce::Colour tc) override
        {
            g.setGradientFill (juce::ColourGradient (T (0xfff1e6d2), a.getX(), a.getY(), T (0xffc9b79c), a.getX(), a.getBottom(), false));
            g.fillRect (a);
            if (down || proc.noteSounding (n)) { g.setGradientFill (juce::ColourGradient (red.withAlpha (0.25f), a.getX(), a.getY(), red.withAlpha (0.85f), a.getX(), a.getBottom(), false)); g.fillRect (a); }
            else if (over) { g.setColour (gold.withAlpha (0.18f)); g.fillRect (a); }
            g.setColour (lc); g.drawLine (a.getRight(), a.getY(), a.getRight(), a.getBottom(), 1.0f);
            if (n % 12 == 0) { g.setColour (tc.withAlpha (0.6f)); g.setFont (serif (11.0f)); g.drawText ("C" + juce::String (n / 12 - 1), a.withTrimmedTop (a.getHeight() - 18), juce::Justification::centred); }
        }
        void drawBlackNote (int n, juce::Graphics& g, juce::Rectangle<float> a, bool down, bool over, juce::Colour) override
        {
            g.setGradientFill (juce::ColourGradient (T (0xff2a2626), a.getX(), a.getY(), T (0xff050404), a.getX(), a.getBottom(), false));
            g.fillRect (a);
            g.setColour (juce::Colours::white.withAlpha (0.12f)); g.fillRect (a.reduced (a.getWidth() * 0.2f, 0).withTrimmedBottom (a.getHeight() * 0.15f).withWidth (2.0f));
            if (down || proc.noteSounding (n)) { g.setColour (red.withAlpha (0.9f)); g.fillRect (a.reduced (1, 0)); }
            else if (over) { g.setColour (gold.withAlpha (0.25f)); g.fillRect (a); }
        }
    };

    // rueda de pitch / mod
    struct Wheel : public juce::Component
    {
        std::atomic<float>* target = nullptr; bool spring = false; juce::String label; float v = 0;
        void paint (juce::Graphics& g) override
        {
            auto r = getLocalBounds().toFloat(); auto w = r.withTrimmedBottom (22).reduced (6, 4);
            g.setColour (T (0xff070303)); g.fillRoundedRectangle (w, 4);
            g.setColour (gold.withAlpha (0.35f)); g.drawRoundedRectangle (w, 4, 1);
            auto in = w.reduced (5);
            g.setGradientFill (juce::ColourGradient (T (0xff3a0808), in.getX(), in.getY(), T (0xff120303), in.getRight(), in.getY(), false)); g.fillRoundedRectangle (in, 3);
            const float pos = spring ? 0.5f - v * 0.5f : 1.0f - v;
            for (int i = 0; i < 9; ++i) { const float y = in.getY() + in.getHeight() * (i + 0.5f) / 9.0f; g.setColour (juce::Colours::black.withAlpha (0.35f)); g.drawHorizontalLine ((int) y, in.getX(), in.getRight()); }
            const float y = in.getY() + pos * in.getHeight();
            g.setColour (red.withAlpha (0.4f)); g.fillRect (in.getX(), y - 6, in.getWidth(), 12.0f);
            g.setColour (red); g.fillRect (in.getX(), y - 2, in.getWidth(), 4.0f);
            g.setColour (cream); g.setFont (serif (12.5f, false, 0.15f)); g.drawText (label, r.removeFromBottom (20), juce::Justification::centred);
        }
        void set (float y)
        {
            auto in = getLocalBounds().toFloat().withTrimmedBottom (22).reduced (11, 9);
            const float p = juce::jlimit (0.0f, 1.0f, (y - in.getY()) / in.getHeight());
            v = spring ? (0.5f - p) * 2.0f : 1.0f - p; if (target) *target = v; repaint();
        }
        void mouseDown (const juce::MouseEvent& e) override { set (e.position.y); }
        void mouseDrag (const juce::MouseEvent& e) override { set (e.position.y); }
        void mouseUp (const juce::MouseEvent&) override { if (spring) { v = 0; if (target) *target = 0; repaint(); } }
    };
}

// =====================================================================================
class SoulTheoryEditor : public hk::ScaledEditor, private juce::Timer, private juce::AudioProcessorValueTreeState::Listener
{
public:
    explicit SoulTheoryEditor (SoulTheoryProcessor& p) : hk::ScaledEditor (p, 1680, 1040), proc (p)
    {
        using namespace stu;
        applySkin (proc.idx ("skin")); look.refresh();
        setLookAndFeel (&look);
        content.setLookAndFeel (&look);
        auto& st = proc.apvts;

        // ---------------- encabezado
        presetBtn.draw = [this] (juce::Graphics& g, R r, bool h, bool)
        {
            g.setGradientFill (juce::ColourGradient (stu::T (0xff1e0909), 0, r.getY(), stu::T (0xff0b0404), 0, r.getBottom(), false)); g.fillRoundedRectangle (r, 4);
            g.setColour (gold.withAlpha (h ? 0.7f : 0.4f)); g.drawRoundedRectangle (r.reduced (0.5f), 4, 1);
            g.setColour (cream); g.setFont (serif (16.0f)); g.drawText (proc.currentName, r.reduced (10, 0).withTrimmedRight (16), juce::Justification::centredLeft);
            juce::Path t; const float cx = r.getRight() - 13, cy = r.getCentreY(); t.addTriangle (cx - 4.5f, cy - 2.5f, cx + 4.5f, cy - 2.5f, cx, cy + 3); g.fillPath (t);
        };
        presetBtn.onClick = [this] { presetMenu(); };
        content.addAndMakeVisible (presetBtn);
        for (int k = 0; k < 2; ++k)
        {
            auto& b = k == 0 ? prevBtn : nextBtn;
            b.draw = [k] (juce::Graphics& g, R r, bool h, bool) { g.setColour (h ? juce::Colours::white : cream); hk::icon::chevron (g, r, k == 1, 2.0f); };
            b.onClick = [this, k] { step (k == 0 ? -1 : 1); };
            content.addAndMakeVisible (b);
        }
        favBtn.draw = [this] (juce::Graphics& g, R r, bool h, bool) { const bool f = isFav(); g.setColour (f ? red : (h ? juce::Colours::white : cream)); hk::icon::heart (g, r.reduced (3), f, 1.8f); };
        favBtn.onClick = [this] { toggleFav(); };
        saveBtn.draw = [] (juce::Graphics& g, R r, bool h, bool) { g.setColour (h ? juce::Colours::white : cream); hk::icon::save (g, r.reduced (2), 1.7f); };
        saveBtn.onClick = [this] { savePreset(); };
        gearBtn.draw = [] (juce::Graphics& g, R r, bool h, bool) { g.setColour (h ? juce::Colours::white : cream); hk::icon::gear (g, r.reduced (2), 1.7f); };
        gearBtn.onClick = [this] { gearMenu(); };
        for (auto* b : { &favBtn, &saveBtn, &gearBtn }) content.addAndMakeVisible (*b);

        // ---------------- pestanas
        const char* tabNames[7] = { "CHORDS", "MELODY", "HARMONY", "STRUM", "ARPEGGIO", "BASS", "ARRANGEMENT" };
        for (int i = 0; i < 7; ++i)
        {
            auto* b = tabs.add (new hk::Btn());
            const juce::String nm (tabNames[i]);
            b->draw = [this, i, nm] (juce::Graphics& g, R r, bool h, bool d)
            {
                const bool on = tab == i;
                if (on) redButton (g, r.reduced (2, 3), true, h, d);
                else if (h) { g.setColour (crimson.withAlpha (0.12f)); g.fillRoundedRectangle (r.reduced (2, 3), 5); }
                g.setColour (on ? onText : cream.withAlpha (0.9f)); g.setFont (serif (19.0f, false, 0.12f)); g.drawText (nm, r, juce::Justification::centred);
            };
            b->onClick = [this, i] { setTab (i); };
            content.addAndMakeVisible (b);
        }

        // ---------------- panel izquierdo
        keyBox = std::make_unique<Combo> (st, "key"); scaleBox = std::make_unique<Combo> (st, "scale");
        barsBox = std::make_unique<Combo> (st, "bars"); timeBox = std::make_unique<Combo> (st, "timesig");
        emotionBox = std::make_unique<Combo> (st, "emotion"); rateBox = std::make_unique<Combo> (st, "rate");
        for (auto* c : { keyBox.get(), scaleBox.get(), barsBox.get(), timeBox.get(), emotionBox.get(), rateBox.get() }) content.addAndMakeVisible (*c);
        keyBox->setTooltip ("Key"); scaleBox->setTooltip ("Scale / mode"); barsBox->setTooltip ("Length (Song = intro, theme A, theme B, transition, A', outro)");
        timeBox->setTooltip ("Time signature"); emotionBox->setTooltip ("Emotional character"); rateBox->setTooltip ("Harmonic rhythm");
        relBtn.draw = [] (juce::Graphics& g, R r, bool h, bool) { g.setColour (h ? juce::Colours::white : cream);
            juce::Path p; p.startNewSubPath (r.getX() + 3, r.getY() + 7); p.lineTo (r.getRight() - 3, r.getY() + 7); p.startNewSubPath (r.getRight() - 3, r.getBottom() - 7); p.lineTo (r.getX() + 3, r.getBottom() - 7);
            g.strokePath (p, juce::PathStrokeType (1.6f)); juce::Path a; a.addTriangle (r.getRight() - 3, r.getY() + 7, r.getRight() - 8, r.getY() + 3, r.getRight() - 8, r.getY() + 11); a.addTriangle (r.getX() + 3, r.getBottom() - 7, r.getX() + 8, r.getBottom() - 3, r.getX() + 8, r.getBottom() - 11); g.fillPath (a); };
        relBtn.setTooltip ("Switch to the relative major / minor");
        relBtn.onClick = [this] { relative(); };
        content.addAndMakeVisible (relBtn);
        for (int i = 0; i < (int) st::genres().size(); ++i)
        {
            auto* b = genreBtns.add (new hk::Btn());
            const juce::String nm (st::genres()[(size_t) i].name);
            b->draw = [this, i, nm] (juce::Graphics& g, R r, bool h, bool)
            {
                const bool on = proc.idx ("genre") == i;
                if (on) { g.setGradientFill (juce::ColourGradient (onTop, r.getX(), 0, onBot, r.getRight(), 0, false)); g.fillRoundedRectangle (r, 3); g.setColour (red.withAlpha (0.6f)); g.drawRoundedRectangle (r.reduced (0.5f), 3, 1); }
                else if (h) { g.setColour (crimson.withAlpha (0.12f)); g.fillRoundedRectangle (r, 3); }
                auto dot = R (r.getX() + 8, r.getCentreY() - 5, 10, 10);
                g.setColour (gold.withAlpha (0.5f)); g.drawEllipse (dot, 1.0f);
                if (on) { g.setColour (onText); g.fillEllipse (dot.reduced (2.5f)); }
                g.setColour (on ? onText : cream.withAlpha (0.85f)); g.setFont (serif (15.0f)); g.drawText (nm, r.withTrimmedLeft (26), juce::Justification::centredLeft);
            };
            b->onClick = [this, i] { proc.setParam ("genre", (float) i); };
            content.addAndMakeVisible (b);
        }
        complexK = std::make_unique<Knob> (st, "complexity", "Complexity", Knob::row);
        swingK = std::make_unique<Knob> (st, "swing", "Swing", Knob::row);
        humanK = std::make_unique<Knob> (st, "humanize", "Humanize", Knob::row);
        for (auto* k : { complexK.get(), swingK.get(), humanK.get() }) content.addAndMakeVisible (*k);

        // ---------------- progresion + piano roll
        shuffleBtn.draw = [] (juce::Graphics& g, R r, bool h, bool d) { redButton (g, r, false, h, d); g.setColour (cream);
            juce::Path p; auto b = r.reduced (r.getWidth() * 0.26f, r.getHeight() * 0.3f);
            p.startNewSubPath (b.getX(), b.getY()); p.cubicTo (b.getCentreX(), b.getY(), b.getCentreX(), b.getBottom(), b.getRight(), b.getBottom());
            p.startNewSubPath (b.getX(), b.getBottom()); p.cubicTo (b.getCentreX(), b.getBottom(), b.getCentreX(), b.getY(), b.getRight(), b.getY());
            g.strokePath (p, juce::PathStrokeType (1.6f)); };
        shuffleBtn.setTooltip ("New chord progression (respects chord locks)");
        shuffleBtn.onClick = [this] { proc.regenerateLayer (0, false); };
        diceBtn.draw = [] (juce::Graphics& g, R r, bool h, bool d) { redButton (g, r, false, h, d); g.setColour (cream); hk::icon::dice (g, r.reduced (r.getWidth() * 0.25f), 1.5f); };
        diceBtn.setTooltip ("Chord variation (same style, small changes)");
        diceBtn.onClick = [this] { proc.regenerateLayer (0, true); };
        content.addAndMakeVisible (shuffleBtn); content.addAndMakeVisible (diceBtn);

        cards.comp = &proc.comp;
        cards.onSelect = [this] (int i) { selectChord (i); };
        chordEdit.onSelect = [this] (int i) { selectChord (i); };
        chordEdit.onChange = [this] (int root, int type, bool undoable) { const int i = cards.selected; proc.setChordType (i, root, type, undoable); proc.auditionReq = i; };
        content.addAndMakeVisible (chordEdit);
        soloBtn.draw = [this] (juce::Graphics& g, R r, bool h, bool d) { const bool on = proc.soloTab.load(); redButton (g, r, on, h, d); g.setColour (on ? onText : cream); g.setFont (serif (14.5f, false, 0.12f)); g.drawText ("SOLO TAB", r, juce::Justification::centred); };
        soloBtn.setTooltip ("Listen only to the layer of this tab (Harmony, Chords, Bass, Melody...). Also filters the MIDI out.");
        soloBtn.onClick = [this] { proc.soloTab = ! proc.soloTab.load(); updateMask(); };
        content.addAndMakeVisible (soloBtn);
        soundBtn = std::make_unique<ParamBtn> (st, "sound", "INT. SOUND");
        soundBtn->setTooltip ("Internal sound ON/OFF. OFF = SOUL THEORY only sends MIDI to your own VSTs.");
        powerBtn = std::make_unique<ParamBtn> (st, "power", "", 2);
        powerBtn->setTooltip ("Power: OFF cuts every note, the preview and the internal sound");
        content.addAndMakeVisible (*soundBtn); content.addAndMakeVisible (*powerBtn);
        lockBtn = std::make_unique<ParamBtn> (st, "scalelock", "SCALE LOCK");
        lockBtn->setTooltip ("Everything in the selected key: diatonic chords, bass on the root of each chord, melodies and arps without notes outside the scale. Change a chord and the rest follows it at once.");
        content.addAndMakeVisible (*lockBtn);
        cards.onMenu = [this] (int i) { chordMenu (i); };
        content.addAndMakeVisible (cards);

        const char* toolTips[3] = { "Select / move / resize (Shift: copy)", "Draw notes", "Erase" };
        for (int i = 0; i < 3; ++i)
        {
            auto* b = tools.add (new hk::Btn());
            b->draw = [this, i] (juce::Graphics& g, R r, bool h, bool d)
            {
                const bool on = (int) roll.tool == (i == 0 ? (int) hk::PianoRoll::select : i == 1 ? (int) hk::PianoRoll::draw : (int) hk::PianoRoll::erase);
                redButton (g, r, on, h, d); g.setColour (on ? onText : cream);
                auto c = r.reduced (r.getWidth() * 0.3f);
                if (i == 0) { juce::Path p; p.startNewSubPath (c.getX(), c.getY()); p.lineTo (c.getX(), c.getBottom()); p.lineTo (c.getX() + c.getWidth() * 0.32f, c.getBottom() - c.getHeight() * 0.3f); p.lineTo (c.getRight(), c.getBottom() - c.getHeight() * 0.3f); p.closeSubPath(); g.fillPath (p); }
                if (i == 1) { juce::Path p; p.startNewSubPath (c.getX(), c.getBottom()); p.lineTo (c.getX() + 2, c.getBottom() - 6); p.lineTo (c.getRight() - 3, c.getY()); p.lineTo (c.getRight(), c.getY() + 3); p.lineTo (c.getX() + 6, c.getBottom() - 2); p.closeSubPath(); g.strokePath (p, juce::PathStrokeType (1.5f)); }
                if (i == 2) { juce::Path p; p.addRoundedRectangle (c.getX(), c.getY() + c.getHeight() * 0.3f, c.getWidth(), c.getHeight() * 0.45f, 2); p.applyTransform (juce::AffineTransform::rotation (-0.6f, c.getCentreX(), c.getCentreY())); g.strokePath (p, juce::PathStrokeType (1.5f)); }
            };
            b->setTooltip (toolTips[i]);
            b->onClick = [this, i] { roll.tool = i == 0 ? hk::PianoRoll::select : i == 1 ? hk::PianoRoll::draw : hk::PianoRoll::erase; for (auto* t : tools) t->repaint(); };
            content.addAndMakeVisible (b);
        }
        gridBox.addItemList ({ "1/4", "1/8", "1/16", "1/32", "1/8T", "1/16T" }, 1);
        gridBox.setSelectedId (2, juce::dontSendNotification);
        gridBox.onChange = [this] { static const double gv[] = { 1.0, 0.5, 0.25, 0.125, 1.0 / 3.0, 1.0 / 6.0 }; roll.grid = gv[juce::jlimit (0, 5, gridBox.getSelectedId() - 1)]; roll.repaint(); };
        content.addAndMakeVisible (gridBox);
        for (int i = 0; i < 5; ++i)
        {
            auto* b = rollBtns.add (new hk::Btn());
            b->draw = [this, i] (juce::Graphics& g, R r, bool h, bool d)
            {
                const bool on = (i == 0 && proc.previewPlaying.load());
                redButton (g, r, on, h, d); g.setColour (on ? onText : cream);
                auto c = r.reduced (r.getWidth() * 0.3f);
                if (i == 0) { if (on) hk::icon::stop (g, c); else hk::icon::play (g, c); }
                if (i == 1) hk::icon::undo (g, c.expanded (2), false, 1.6f);
                if (i == 2) hk::icon::undo (g, c.expanded (2), true, 1.6f);
                if (i == 3) { g.drawRect (c, 1.5f); g.drawLine (c.getX() + 3, c.getCentreY(), c.getRight() - 3, c.getCentreY(), 1.2f); }
                if (i == 4) { for (int k = 0; k < 3; ++k) for (int j = 0; j < 3; ++j) g.fillRect (c.getX() + j * c.getWidth() / 3 + 1, c.getY() + k * c.getHeight() / 3 + 1, c.getWidth() / 3 - 2, c.getHeight() / 3 - 2); }
            };
            static const char* tt[5] = { "Play / stop preview (follows the DAW when it plays)", "Undo", "Redo", "Fit view", "Show velocity lane" };
            b->setTooltip (tt[i]);
            b->onClick = [this, i]
            {
                if (i == 0) { proc.previewPlaying = ! proc.previewPlaying.load(); }
                if (i == 1) { if (proc.undo()) rebuildView(); }
                if (i == 2) { if (proc.redo()) rebuildView(); }
                if (i == 3) roll.fitToNotes (juce::jmin (32.0, proc.comp.length));
                if (i == 4) { roll.showVel = ! roll.showVel; roll.repaint(); }
                for (auto* x : rollBtns) x->repaint();
            };
            content.addAndMakeVisible (b);
        }
        applyRollColours();
        roll.comp = &proc.comp; roll.notes = &view; roll.keyW = 52; roll.velH = 52;
        roll.noteColour = [] (const hk::Note& n) { return partColour (n.part); };
        roll.beforeEdit = [this] { proc.pushUndo(); };
        roll.afterEdit = [this] { mergeView(); };
        roll.onUndo = [this] { if (proc.undo()) rebuildView(); };
        roll.onRedo = [this] { if (proc.redo()) rebuildView(); };
        content.addAndMakeVisible (roll);

        // ---------------- panel derecho (AI GENERATE)
        const char* genIds[6] = { "chords", "melody", "counter", "bass", "strum", "arp" };
        const char* genTxt[6] = { "Chords", "Melody", "Counter & 2nd", "Bass", "Strum", "Arpeggio" };
        for (int i = 0; i < 6; ++i)
        {
            auto* c = genChecks.add (new Check (st, juce::String ("gen_") + genIds[i], genTxt[i]));
            content.addAndMakeVisible (c);
            auto* l = genLocks.add (new ParamBtn (st, juce::String ("lock_") + genIds[i], "", 1));
            l->setTooltip (juce::String ("Lock ") + genTxt[i] + " (it will not change when you generate)");
            content.addAndMakeVisible (l);
        }
        generateBtn.draw = [] (juce::Graphics& g, R r, bool h, bool d) { redButton (g, r, true, h, d); g.setColour (onText); g.setFont (serif (21.0f, false, 0.2f)); g.drawText ("GENERATE", r, juce::Justification::centred); };
        generateBtn.onClick = [this] { proc.generate (true); };
        variationBtn.draw = textBtn ("VARIATION", 16.0f);
        variationBtn.setTooltip ("Keeps the ideas and creates a variation of melody and details");
        variationBtn.onClick = [this] { proc.regenerateLayer (1, true); };
        exportBtn.draw = [] (juce::Graphics& g, R r, bool h, bool d) { redButton (g, r, false, h, d); g.setColour (cream); hk::icon::download (g, R (r.getX() + 22, r.getCentreY() - 9, 18, 18), 1.8f); g.setFont (serif (17.0f, false, 0.14f)); g.drawText ("EXPORT MIDI", r.withTrimmedLeft (34), juce::Justification::centred); };
        exportBtn.onClick = [this] { exportMenu(); };
        dragBtn.draw = [this] (juce::Graphics& g, R r, bool h, bool d) { redButton (g, r, false, h, d); g.setColour (cream); hk::icon::grip (g, R (r.getX() + 16, r.getCentreY() - 8, 10, 16)); g.setFont (serif (15.0f, false, 0.1f)); g.drawText ("DRAG " + dragName().toUpperCase(), r.withTrimmedLeft (24), juce::Justification::centred); };
        dragBtn.makeFile = [this] { return proc.exportLayer (dragPart(), false); };
        dragBtn.onClick = [this] { proc.exportLayer (dragPart(), true); };
        dragBtn.setTooltip ("Drag the MIDI of this tab into FL Studio / Ableton (click: save and open folder)");
        dragAllBtn.draw = [] (juce::Graphics& g, R r, bool h, bool d) { redButton (g, r, false, h, d); g.setColour (cream); hk::icon::grip (g, R (r.getX() + 16, r.getCentreY() - 8, 10, 16)); g.setFont (serif (15.0f, false, 0.1f)); g.drawText ("DRAG FULL ARRANGEMENT", r.withTrimmedLeft (24), juce::Justification::centred); };
        dragAllBtn.makeFile = [this] { return proc.exportLayer (-1, false); };
        dragAllBtn.onClick = [this] { proc.exportLayer (-1, true); };
        for (auto* b : std::initializer_list<juce::Component*> { &generateBtn, &variationBtn, &exportBtn, &dragBtn, &dragAllBtn }) content.addAndMakeVisible (*b);

        buildPages();

        // ---------------- teclado
        keys = std::make_unique<Keys> (proc);
        content.addAndMakeVisible (*keys);
        pitchW.target = &proc.uiBend; pitchW.spring = true; pitchW.label = "PITCH";
        modW.target = &proc.uiMod; modW.label = "MOD";
        content.addAndMakeVisible (pitchW); content.addAndMakeVisible (modW);

        tooltip.setLookAndFeel (&look);
        for (auto* id : watched()) st.addParameterListener (id, this);
        for (int v = 1; v <= 10; ++v) for (auto suf : { "oct", "vel", "len", "off", "hum", "role", "mute", "solo" }) st.addParameterListener ("v" + juce::String (v) + "_" + suf, this);
        setTab (0);
        rebuildView();
        roll.fitToNotes (juce::jmin (32.0, proc.comp.length));
        finishSetup();
        startTimerHz (30);
    }

    ~SoulTheoryEditor() override
    {
        stopTimer();
        proc.previewPlaying = false; proc.soloTab = false; proc.listenMask = 0x7f;   // al cerrar la ventana no queda nada sonando
        for (auto* id : watched()) proc.apvts.removeParameterListener (id, this);
        for (int v = 1; v <= 10; ++v) for (auto suf : { "oct", "vel", "len", "off", "hum", "role", "mute", "solo" }) proc.apvts.removeParameterListener ("v" + juce::String (v) + "_" + suf, this);
        tooltip.setLookAndFeel (nullptr);
        content.setLookAndFeel (nullptr);
        setLookAndFeel (nullptr);
    }

    // ------------------------------------------------------------------ dibujo
    void paintContent (juce::Graphics& g) override
    {
        using namespace stu;
        g.fillAll (bg);
        // fondo: cuero rojo oscuro con vineta
        g.setGradientFill (juce::ColourGradient (stu::T (0xff240707), 840, 300, stu::T (0xff050202), 0, 1040, true)); g.fillRect (0, 0, 1680, 1040);
        juce::Random rr (77);
        for (int i = 0; i < 2600; ++i) { g.setColour (stu::T (0xff7a0d0d).withAlpha (0.03f + rr.nextFloat() * 0.04f)); g.fillEllipse (rr.nextFloat() * 1680, rr.nextFloat() * 1040, 3 + rr.nextFloat() * 14, 2 + rr.nextFloat() * 6); }
        ornament (g, R (8, 8, 1664, 1024), 0.8f);

        // encabezado
        R head (16, 14, 1648, 88);
        g.setColour (juce::Colours::black.withAlpha (0.35f)); g.fillRoundedRectangle (head, 6);
        ornament (g, head, 0.7f);
        // marca Hustle Studios
        {
            juce::Path m; const float x = 44, y = 38;
            m.startNewSubPath (x, y); m.lineTo (x, y + 30); m.startNewSubPath (x + 14, y - 4); m.lineTo (x + 14, y + 34); m.startNewSubPath (x - 4, y + 14); m.lineTo (x + 18, y + 12);
            m.startNewSubPath (x + 7, y + 4); m.lineTo (x + 7, y + 26);
            g.setColour (cream); g.strokePath (m, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.setFont (serif (15.5f, false, 0.42f)); g.drawText ("HUSTLE STUDIOS", R (76, 40, 220, 24), juce::Justification::centredLeft);
        }
        // titulo
        {
            g.setColour (crimson.withAlpha (0.25f)); g.setFont (serif (64.0f, false, 0.06f)); g.drawText ("SOUL THEORY", R (540, 10, 600, 70).translated (0, 2), juce::Justification::centred);
            g.setGradientFill (juce::ColourGradient (goldHi, 840, 18, stu::T (0xffa4783c), 840, 76, false));
            g.drawText ("SOUL THEORY", R (540, 10, 600, 70), juce::Justification::centred);
            juce::Path sw; sw.startNewSubPath (560, 66); sw.cubicTo (600, 82, 640, 60, 700, 70); sw.startNewSubPath (1120, 66); sw.cubicTo (1080, 82, 1040, 60, 980, 70);
            g.setColour (gold.withAlpha (0.7f)); g.strokePath (sw, juce::PathStrokeType (1.4f));
            g.setColour (cream); g.setFont (serif (14.5f, false, 0.5f)); g.drawText ("JAZZ  &  SOUL  HARMONIC  ENGINE", R (540, 72, 600, 22), juce::Justification::centred);
            g.setColour (dim); g.setFont (serif (13.0f, false, 0.3f)); g.drawText ("PRESET", R (1272, 20, 120, 16), juce::Justification::centredLeft);
        }
        // barra de pestanas
        R tb (262, 108, 1156, 54);
        g.setColour (juce::Colours::black.withAlpha (0.4f)); g.fillRoundedRectangle (tb, 6); ornament (g, tb, 0.6f);

        // panel izquierdo
        panel (g, R (18, 176, 240, 706));
        g.setColour (cream); g.setFont (serif (16.0f, false, 0.25f));
        g.drawText ("KEY", R (34, 186, 200, 20), juce::Justification::centredLeft);
        g.drawText ("SCALE", R (34, 246, 200, 20), juce::Justification::centredLeft);
        g.setFont (serif (13.5f, false, 0.2f)); g.setColour (dim);
        g.drawText ("LENGTH", R (34, 306, 100, 18), juce::Justification::centredLeft); g.drawText ("TIME", R (156, 306, 80, 18), juce::Justification::centredLeft);
        g.setColour (gold.withAlpha (0.4f)); g.drawLine (60, 362, 216, 362, 1.0f); g.fillEllipse (134, 359, 6, 6);
        g.setColour (cream); g.setFont (serif (16.0f, false, 0.25f)); g.drawText ("GENRE / MOOD", R (34, 368, 200, 20), juce::Justification::centredLeft);
        g.setFont (serif (13.5f, false, 0.2f)); g.setColour (dim);
        g.drawText ("EMOTION", R (34, 690, 100, 16), juce::Justification::centredLeft); g.drawText ("HARMONIC RHYTHM", R (34, 734, 200, 16), juce::Justification::centredLeft);

        // centro
        panel (g, R (270, 176, 1128, 488), true);
        title (g, R (270, 182, 1128, 26), "Chord Progression", 18.0f);
        g.setColour (cream.withAlpha (0.8f)); g.setFont (serif (14.0f)); g.drawText (proc.keyName() + "   |   " + juce::String (st::genres()[(size_t) proc.idx ("genre")].name), R (300, 184, 400, 22), juce::Justification::centredLeft);
        g.setColour (juce::Colours::black.withAlpha (0.4f)); g.fillRoundedRectangle (R (286, 292, 1096, 364), 5);
        g.setColour (dim); g.setFont (serif (13.0f)); g.drawText (viewLabel(), R (720, 296, 420, 26), juce::Justification::centredRight);

        // derecha
        panel (g, R (1408, 176, 256, 488));
        g.setColour (cream); hk::icon::star (g, R (1428, 190, 22, 22), true, 1.4f);
        g.setFont (serif (19.0f, false, 0.2f)); g.drawText ("AI GENERATE", R (1458, 188, 180, 26), juce::Justification::centredLeft);
        g.setColour (gold.withAlpha (0.4f)); g.drawLine (1460, 222, 1620, 222, 1.0f);

        // paginas inferiores
        paintPage (g);

        // teclado
        g.setColour (juce::Colours::black.withAlpha (0.6f)); g.fillRoundedRectangle (R (16, 892, 1648, 140), 6); ornament (g, R (16, 892, 1648, 140), 0.6f);
    }

    void layoutContent() override
    {
        presetBtn.setBounds (1272, 40, 210, 30); prevBtn.setBounds (1240, 40, 28, 30); nextBtn.setBounds (1488, 40, 28, 30);
        favBtn.setBounds (1532, 38, 34, 34); saveBtn.setBounds (1576, 38, 34, 34); gearBtn.setBounds (1620, 38, 34, 34);
        for (int i = 0; i < tabs.size(); ++i) tabs[i]->setBounds (270 + i * 163, 112, 160, 46);
        keyBox->setBounds (34, 208, 170, 30); relBtn.setBounds (210, 208, 30, 30); scaleBox->setBounds (34, 268, 206, 30);
        lockBtn->setBounds (138, 244, 102, 22);
        barsBox->setBounds (34, 326, 116, 28); timeBox->setBounds (156, 326, 84, 28);
        for (int i = 0; i < genreBtns.size(); ++i) genreBtns[i]->setBounds (28, 392 + i * 19, 222, 19);
        emotionBox->setBounds (34, 706, 206, 26); rateBox->setBounds (34, 750, 206, 26);
        complexK->setBounds (34, 782, 210, 32); swingK->setBounds (34, 814, 210, 32); humanK->setBounds (34, 846, 210, 32);
        shuffleBtn.setBounds (1290, 180, 44, 30); diceBtn.setBounds (1340, 180, 44, 30);
        cards.setBounds (290, 214, 846, 70);
        chordEdit.setBounds (1146, 208, 232, 82);
        soloBtn.setBounds (744, 297, 116, 26);
        soundBtn->setBounds (1100, 40, 96, 30); powerBtn->setBounds (1200, 38, 34, 34);
        for (int i = 0; i < tools.size(); ++i) tools[i]->setBounds (294 + i * 40, 297, 36, 26);
        gridBox.setBounds (424, 297, 90, 26);
        for (int i = 0; i < rollBtns.size(); ++i) rollBtns[i]->setBounds (530 + i * 40, 297, 36, 26);
        roll.setBounds (290, 328, 1088, 324);
        for (int i = 0; i < 6; ++i) { genChecks[i]->setBounds (1428, 232 + i * 34, 180, 30); genLocks[i]->setBounds (1614, 236 + i * 34, 24, 22); }
        generateBtn.setBounds (1428, 446, 216, 48); variationBtn.setBounds (1428, 502, 216, 34);
        exportBtn.setBounds (1428, 544, 216, 34); dragBtn.setBounds (1428, 584, 216, 32); dragAllBtn.setBounds (1428, 622, 216, 32);
        pitchW.setBounds (28, 900, 52, 124); modW.setBounds (86, 900, 52, 124);
        keys->setBounds (150, 902, 1504, 122);
        layoutPages();
    }

private:
    SoulTheoryProcessor& proc;
    stu::Look look;
    juce::TooltipWindow tooltip { this, 600 };
    int tab = 0;
    hk::Notes view;
    int lastSerial = -1;
    std::set<int> dirty; int dirtyCountdown = 0;

    hk::Btn presetBtn, prevBtn, nextBtn, favBtn, saveBtn, gearBtn, relBtn, shuffleBtn, diceBtn, generateBtn, variationBtn, exportBtn;
    hk::DragSource dragBtn, dragAllBtn;
    juce::OwnedArray<hk::Btn> tabs, genreBtns, tools, rollBtns;
    std::unique_ptr<stu::Combo> keyBox, scaleBox, barsBox, timeBox, emotionBox, rateBox;
    std::unique_ptr<stu::Knob> complexK, swingK, humanK;
    stu::Cards cards; stu::Roll roll; juce::ComboBox gridBox;
    stu::ChordEdit chordEdit; hk::Btn soloBtn; std::unique_ptr<stu::ParamBtn> soundBtn, powerBtn, lockBtn;
    std::atomic<bool> skinDirty { false };
    juce::OwnedArray<stu::Check> genChecks; juce::OwnedArray<stu::ParamBtn> genLocks;
    std::unique_ptr<stu::Keys> keys; stu::Wheel pitchW, modW;

    // -------- paginas
    struct Page { juce::OwnedArray<juce::Component> items; std::vector<std::pair<juce::Rectangle<int>, juce::String>> panels; std::function<void (juce::Graphics&)> extra; };
    std::array<Page, 7> pages;

    void applyRollColours()
    {
        using namespace stu;
        hk::RollColours rc; rc.bg = T (0xff110404); rc.rowDark = T (0xff140505); rc.rowLight = T (0xff1b0707); rc.note = red; rc.noteEdge = T (0xffffc0b0);
        rc.keyW = T (0xffe6d8bf); rc.keyB = T (0xff141010); rc.text = cream; rc.velBg = T (0xff0e0303); rc.playhead = goldHi; rc.bar = gold.withAlpha (0.45f); rc.beat = T (0x30ffffff);
        roll.col = rc;
    }
    void selectChord (int i)
    {
        if (! juce::isPositiveAndBelow (i, (int) proc.comp.chords.size())) return;
        cards.selected = i; cards.page = i / cards.perPage; cards.repaint();
        proc.auditionReq = i;
        const auto& c = proc.comp.chords[(size_t) i];
        roll.viewStart = juce::jmin (juce::jmax (0.0, c.start), juce::jmax (0.0, proc.comp.length - roll.viewBeats)); roll.repaint();
        chordEdit.sync (i, (int) proc.comp.chords.size(), &c, proc.flats());
    }
    void updateMask()
    {
        int m = 0x7f;
        if (proc.soloTab.load())
            switch (tab) { case 0: case 2: m = 1; break; case 1: m = 2 | 4 | 8; break; case 3: m = 32; break; case 4: m = 64; break; case 5: m = 16; break; default: m = 0x7f; }
        proc.listenMask = m;
        soloBtn.repaint();
    }

    static juce::Colour partColour (int part)
    {
        if (stu::skin != 2)
        {
            float v = 0.7f;
            if (st::isVoice (part)) v = 0.5f + 0.3f * (part - st::pVoice0) / 9.0f;
            else switch (part) { case st::pMelody: v = 1.0f; break; case st::pSecond: v = 0.74f; break; case st::pCounter: v = 0.56f; break;
                                 case st::pBass: v = 0.92f; break; case st::pStrum: v = 0.8f; break; case st::pArp: v = 0.86f; break; default: break; }
            const auto g = (juce::uint8) juce::jlimit (0, 255, (int) (v * 245));
            return stu::skin == 0 ? juce::Colour (g, g, (juce::uint8) juce::jmin (255, g + 8)) : juce::Colour ((juce::uint8) juce::jmin (255, g + 6), g, (juce::uint8) juce::jmax (0, g - 14));
        }
        if (st::isVoice (part)) { const float t = (part - st::pVoice0) / 9.0f; return (stu::skin == 2 ? stu::red : stu::T (0xffff6060, 0.0f)).interpolatedWith (stu::T (0xffe9b06a, 0.0f), t * 0.85f); }
        switch (part)
        {
            case st::pMelody: return stu::T (0xffeacb7a);
            case st::pSecond: return stu::T (0xffd9853a);
            case st::pCounter: return stu::T (0xffe56f93);
            case st::pBass: return stu::T (0xffff7a3c);
            case st::pStrum: return stu::T (0xfff2a5a0);
            case st::pArp: return stu::T (0xffb98cff);
            default: return stu::red;
        }
    }

    static std::vector<const char*> watched()
    {
        return { "key", "scale", "genre", "emotion", "bars", "rate", "timesig", "complexity", "harmonic", "random", "extensions", "tensions",
                 "swing", "humanize", "velocity", "voicing", "voicelead", "numvoices", "register", "chordrhythm",
                 "mel_complexity", "mel_density", "mel_movement", "mel_rhythm", "mel_intensity", "mel_register", "mel_phrase",
                 "tech_approach", "tech_enclosure", "tech_blue", "tech_bebop", "tech_runs", "tech_callresp",
                 "strum_mode", "strum_pattern", "strum_rate", "strum_speed", "strum_mute", "strum_ghost",
                 "arp_pattern", "arp_rate", "arp_octaves", "arp_gate", "arp_vel", "arp_complexity",
                 "bass_style", "bass_octave", "bass_approach", "bass_sync", "bass_density", "range_lo", "range_hi", "skin", "scalelock" };
    }

    void parameterChanged (const juce::String& id, float) override
    {
        if (id == "skin") { skinDirty = true; return; }
        int group = 0;
        if (id.startsWith ("v") && id.contains ("_") && id.substring (1, 2).containsOnly ("0123456789")) group = 1;
        else if (id == "range_lo" || id == "range_hi" || id == "voicing" || id == "voicelead" || id == "numvoices" || id == "register" || id == "chordrhythm") group = 1;
        else if (id.startsWith ("mel_") || id.startsWith ("tech_")) group = 2;
        else if (id.startsWith ("bass_")) group = 3;
        else if (id.startsWith ("strum_")) group = 4;
        else if (id.startsWith ("arp_")) group = 5;
        else if (id == "swing" || id == "humanize" || id == "velocity") group = 6;
        const juce::ScopedLock sl (dirtyLock);
        dirty.insert (group); dirtyCountdown = 7;   // ~230 ms despues del ultimo cambio
    }
    juce::CriticalSection dirtyLock;

    void timerCallback() override
    {
        {
            const juce::ScopedLock sl (dirtyLock);
            if (! dirty.empty() && --dirtyCountdown <= 0)
            {
                auto d = dirty; dirty.clear();
                if (d.count (0)) proc.refresh (0);
                else
                {
                    if (d.count (1)) proc.refresh (1);
                    if (d.count (6)) proc.refresh (6);
                    else for (int k : { 2, 3, 4, 5 }) if (d.count (k)) proc.refresh (k);
                }
            }
        }
        if (skinDirty.exchange (false))
        {
            stu::applySkin (proc.idx ("skin")); look.refresh(); applyRollColours();
            content.repaint(); for (auto* c : content.getChildren()) c->repaint();
        }
        if (proc.compSerial.load() != lastSerial) { lastSerial = proc.compSerial.load(); rebuildView(); }
        const double pb = proc.playBeat.load();
        roll.playBeat = pb;
        if (pb >= 0)
        {
            int ci = -1; for (int i = 0; i < (int) proc.comp.chords.size(); ++i) if (pb >= proc.comp.chords[(size_t) i].start) ci = i;
            if (ci != cards.playing) { cards.playing = ci; if (ci >= 0) cards.page = ci / cards.perPage; cards.repaint(); }
            if (pb < roll.viewStart || pb > roll.viewStart + roll.viewBeats) { roll.viewStart = juce::jmax (0.0, std::floor (pb / proc.barBeats()) * proc.barBeats()); }
        }
        else if (cards.playing != -1) { cards.playing = -1; cards.repaint(); }
        roll.repaint();
        keys->repaint();
        rollBtns[0]->repaint();
    }

    // ------------------------------------------------------------------ vista del piano roll por pestana
    std::vector<int> tabParts() const
    {
        switch (tab)
        {
            case 0: case 2: { std::vector<int> v; for (int i = 0; i < 10; ++i) v.push_back (st::pVoice0 + i); return v; }
            case 1: return { st::pMelody, st::pSecond, st::pCounter };
            case 3: return { st::pStrum };
            case 4: return { st::pArp };
            case 5: return { st::pBass };
            default: { std::vector<int> v { st::pMelody, st::pSecond, st::pCounter, st::pBass, st::pStrum, st::pArp }; for (int i = 0; i < 10; ++i) v.push_back (st::pVoice0 + i); return v; }
        }
    }
    int defaultPart() const
    {
        switch (tab) { case 1: return st::pMelody; case 3: return st::pStrum; case 4: return st::pArp; case 5: return st::pBass; case 6: return st::pMelody;
                       default: return st::pVoice0 + juce::jlimit (0, 9, (int) proc.val ("numvoices") - 1); }
    }
    bool inTab (int part) const { for (int p : tabParts()) if (p == part) return true; return false; }

    void rebuildView()
    {
        view.clear();
        for (auto& n : proc.comp.notes) if (inTab (n.part)) view.push_back (n);
        roll.maxBeats = juce::jmax (8.0, proc.comp.length);
        roll.beatsPerBar = proc.barBeats();
        roll.flats = proc.flats(); cards.flats = proc.flats();
        roll.showSections = proc.comp.sections.size() > 1;
        if (roll.viewStart > proc.comp.length) roll.viewStart = 0;
        cards.selected = juce::jmin (cards.selected, (int) proc.comp.chords.size() - 1);
        cards.page = juce::jmin (cards.page, cards.numPages() - 1);
        if (cards.selected < 0) cards.selected = 0;
        chordEdit.sync (cards.selected, (int) proc.comp.chords.size(), proc.comp.chords.empty() ? nullptr : &proc.comp.chords[(size_t) cards.selected], proc.flats());
        roll.repaint(); cards.repaint();
        for (auto* b : genreBtns) b->repaint();
        content.repaint (270, 176, 1128, 140);
    }

    void mergeView()
    {
        const int dp = defaultPart();
        for (auto& n : view) if (! inTab (n.part)) n.part = dp;
        hk::Notes merged;
        for (auto& n : proc.comp.notes) if (! inTab (n.part)) merged.push_back (n);
        for (auto& n : view) { auto c = n; c.sel = false; merged.push_back (c); }
        std::sort (merged.begin(), merged.end(), [] (const hk::Note& a, const hk::Note& b) { return a.start < b.start; });
        proc.comp.notes = merged;
        lastSerial = proc.compSerial.load() + 1;   // no reconstruir la vista (mantiene la seleccion)
        proc.notesEdited();
    }

    juce::String viewLabel() const
    {
        static const char* t[7] = { "chord voices", "main melody  |  secondary  |  countermelody", "harmony voices 1-10", "strum", "arpeggio", "bass", "complete arrangement" };
        return juce::String ("editing: ") + t[tab];
    }
    int dragPart() const { switch (tab) { case 1: return st::pMelody; case 3: return st::pStrum; case 4: return st::pArp; case 5: return st::pBass; case 6: return -1; default: return 0; } }
    juce::String dragName() const { switch (tab) { case 1: return "Melody"; case 3: return "Strum"; case 4: return "Arpeggio"; case 5: return "Bass"; case 6: return "All"; default: return "Chords"; } }

    void setTab (int t)
    {
        tab = t;
        updateMask();
        for (int i = 0; i < 7; ++i) for (auto* c : pages[(size_t) i].items) c->setVisible (i == t);
        for (auto* b : tabs) b->repaint();
        rebuildView();
        dragBtn.repaint();
        content.repaint();
    }

    // ------------------------------------------------------------------ menus
    void presetMenu()
    {
        juce::PopupMenu m; juce::String cat; juce::PopupMenu sub;
        auto favs = loadFavs();
        if (! favs.isEmpty())
        {
            juce::PopupMenu fm;
            for (int i = 0; i < (int) proc.presetList.size(); ++i) if (favs.contains (proc.presetList[(size_t) i].name)) fm.addItem (1 + i, proc.presetList[(size_t) i].name);
            m.addSubMenu ("Favorites", fm);
        }
        for (int i = 0; i < (int) proc.presetList.size(); ++i)
        {
            const auto& p = proc.presetList[(size_t) i];
            if (p.cat != cat) { if (cat.isNotEmpty()) m.addSubMenu (cat, sub); sub = juce::PopupMenu(); cat = p.cat; }
            sub.addItem (1 + i, p.name, true, proc.currentName == p.name);
        }
        if (cat.isNotEmpty()) m.addSubMenu (cat, sub);
        auto users = proc.userPresets();
        if (! users.isEmpty()) { juce::PopupMenu um; for (int i = 0; i < users.size(); ++i) um.addItem (5000 + i, users[i]); m.addSubMenu ("User", um); }
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&presetBtn), [this, users] (int r)
        {
            if (r >= 5000) { proc.loadUser (users[r - 5000]); proc.generate (false); }
            else if (r > 0) proc.loadPreset (r - 1);
            presetBtn.repaint(); favBtn.repaint();
        });
    }
    void step (int d)
    {
        int cur = 0; for (int i = 0; i < (int) proc.presetList.size(); ++i) if (proc.presetList[(size_t) i].name == proc.currentName) cur = i;
        const int n = (int) proc.presetList.size();
        proc.loadPreset (((cur + d) % n + n) % n); presetBtn.repaint(); favBtn.repaint();
    }
    juce::File favFile() const { return proc.userDir().getParentDirectory().getChildFile ("favorites.txt"); }
    juce::StringArray loadFavs() const { juce::StringArray a; a.addLines (favFile().loadFileAsString()); a.removeEmptyStrings(); return a; }
    bool isFav() const { return loadFavs().contains (proc.currentName); }
    void toggleFav() { auto a = loadFavs(); if (a.contains (proc.currentName)) a.removeString (proc.currentName); else a.add (proc.currentName); favFile().replaceWithText (a.joinIntoString ("\n")); favBtn.repaint(); }
    void savePreset()
    {
        auto* w = new juce::AlertWindow ("Save preset", "Name:", juce::MessageBoxIconType::NoIcon);
        w->addTextEditor ("n", proc.currentName); w->addButton ("Save", 1); w->addButton ("Cancel", 0);
        w->setLookAndFeel (&look);
        w->enterModalState (true, juce::ModalCallbackFunction::create ([this, w] (int r) { if (r == 1) proc.saveUser (w->getTextEditorContents ("n")); presetBtn.repaint(); }), true);
    }
    void gearMenu()
    {
        juce::PopupMenu m;
        juce::PopupMenu mo; const char* outs[] = { "Off", "All Layers", "Chords", "Melody", "Bass", "Strum", "Arpeggio" };
        for (int i = 0; i < 7; ++i) mo.addItem (100 + i, outs[i], true, proc.idx ("midiout") == i);
        m.addSubMenu ("MIDI Out (to the DAW)", mo);
        m.addItem (200, "Keyboard: Play Thru", true, proc.idx ("kbmode") == 0);
        m.addItem (201, "Keyboard: Chord Trigger (white keys from C3 play the progression)", true, proc.idx ("kbmode") == 1);
        juce::PopupMenu mc; mc.addItem (110, "All layers on channel 1", true, proc.idx ("midichan") == 0); mc.addItem (111, "One channel per layer (1-7)", true, proc.idx ("midichan") == 1);
        m.addSubMenu ("MIDI Channel", mc);
        m.addItem (120, "Internal sound", true, proc.on ("sound"));
        juce::PopupMenu sk; const char* skins[3] = { "Graphite (monochrome)", "Ivory (monochrome)", "Crimson" };
        for (int i = 0; i < 3; ++i) sk.addItem (130 + i, skins[i], true, proc.idx ("skin") == i);
        m.addSubMenu ("Skin", sk);
        m.addSeparator();
        m.addItem (300, "Open MIDI export folder");
        m.addItem (301, "Open user presets folder");
        m.addSeparator();
        m.addItem (400, "Interface 75%"); m.addItem (401, "Interface 100%"); m.addItem (402, "Interface 125%");
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&gearBtn), [this] (int r)
        {
            if (r >= 100 && r < 107) proc.setParam ("midiout", (float) (r - 100));
            if (r == 110 || r == 111) proc.setParam ("midichan", (float) (r - 110));
            if (r == 120) proc.setParam ("sound", proc.on ("sound") ? 0.0f : 1.0f);
            if (r >= 130 && r < 133) proc.setParam ("skin", (float) (r - 130));
            if (r == 200 || r == 201) proc.setParam ("kbmode", (float) (r - 200));
            if (r == 300) hk::midiFolder ("SOUL THEORY").revealToUser();
            if (r == 301) proc.userDir().revealToUser();
            if (r >= 400 && r <= 402) { const float s = r == 400 ? 0.75f : r == 401 ? 1.0f : 1.25f; setSize (juce::roundToInt (cw * s), juce::roundToInt (chh * s)); }
        });
    }
    void relative()
    {
        const int k = proc.idx ("key"), s = proc.idx ("scale");
        if (st::minorScale (s)) { proc.setParam ("key", (float) ((k + 3) % 12)); proc.setParam ("scale", 0.0f); }
        else { proc.setParam ("key", (float) ((k + 9) % 12)); proc.setParam ("scale", 1.0f); }
    }
    void chordMenu (int i)
    {
        if (! juce::isPositiveAndBelow (i, (int) proc.comp.chords.size())) return;
        const auto& c = proc.comp.chords[(size_t) i];
        const auto& nx = proc.comp.chords[(size_t) ((i + 1) % proc.comp.chords.size())];
        auto alts = st::chordAlternatives (c, nx, proc.settings());
        juce::PopupMenu m;
        m.addSectionHeader (c.roman + "   " + c.name (proc.flats()));
        m.addItem (1, c.locked ? "Unlock chord" : "Lock chord");
        m.addItem (2, "Play chord");
        m.addSeparator();
        juce::PopupMenu q, su;
        for (int k = 0; k < (int) alts.size(); ++k) (alts[(size_t) k].label.startsWith ("Quality") || alts[(size_t) k].label.startsWith ("Extensions") ? q : su).addItem (100 + k, alts[(size_t) k].label);
        m.addSubMenu ("Change quality / extensions", q);
        m.addSubMenu ("Substitutions", su);
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&cards), [this, i, alts] (int r)
        {
            if (r == 1) { proc.pushUndo(); proc.comp.chords[(size_t) i].locked = ! proc.comp.chords[(size_t) i].locked; cards.repaint(); }
            if (r == 2) proc.auditionReq = i;
            if (r >= 100) { proc.setChord (i, alts[(size_t) (r - 100)].c); proc.auditionReq = i; }
        });
    }
    void exportMenu()
    {
        juce::PopupMenu m;
        m.addItem (1, "Chords (all voices)"); m.addItem (2, "Main Melody"); m.addItem (3, "Secondary Melody"); m.addItem (4, "Countermelody");
        m.addItem (5, "Bass"); m.addItem (6, "Strumming"); m.addItem (7, "Arpeggio");
        juce::PopupMenu v; for (int k = 0; k < 10; ++k) v.addItem (20 + k, "Harmony Voice " + juce::String (k + 1));
        m.addSubMenu ("Individual Harmony Voices", v);
        m.addSeparator(); m.addItem (9, "Complete Arrangement (multi-track)");
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&exportBtn), [this] (int r)
        {
            static const int parts[] = { 0, 0, st::pMelody, st::pSecond, st::pCounter, st::pBass, st::pStrum, st::pArp };
            if (r >= 1 && r <= 7) proc.exportLayer (parts[r], true);
            if (r == 9) proc.exportLayer (-1, true);
            if (r >= 20 && r < 30) proc.exportVoice (r - 20, true);
        });
    }

    // ------------------------------------------------------------------ paginas inferiores
    template <typename T, typename... A> T* add (int page, A&&... a) { auto* c = new T (std::forward<A> (a)...); pages[(size_t) page].items.add (c); content.addAndMakeVisible (c); return c; }
    stu::Knob* knob (int page, const char* id, const char* lab, stu::Knob::Style s = stu::Knob::stacked) { return add<stu::Knob> (page, proc.apvts, id, lab, s); }
    stu::Combo* combo (int page, const char* id) { return add<stu::Combo> (page, proc.apvts, id); }
    hk::Btn* action (int page, const char* text, std::function<void()> f, const char* tip = nullptr)
    {
        auto* b = add<hk::Btn> (page); b->draw = stu::textBtn (text, 15.0f); b->onClick = std::move (f); if (tip) b->setTooltip (tip); return b;
    }

    // posiciones (se guardan al crear y se aplican en layoutPages)
    std::vector<std::pair<juce::Component*, juce::Rectangle<int>>> placed;
    void place (juce::Component* c, int x, int y, int w, int h) { placed.push_back ({ c, { x, y, w, h } }); }
    void layoutPages() { for (auto& [c, r] : placed) c->setBounds (r); }

    void instTiles (int page, const char* paramId, int x, int y)
    {
        // mosaicos de instrumentos (Piano, Rhodes, Electric EP, Guitar, Strings, Pad, Organ)
        for (int k = 0; k < 7; ++k)
        {
            auto* b = add<hk::Btn> (page);
            const juce::String pid (paramId);
            b->draw = [this, k, pid] (juce::Graphics& g, stu::R r, bool h, bool d)
            {
                using namespace stu;
                const bool on = proc.idx (pid) == k;
                redButton (g, r.withTrimmedBottom (26), on, h, d);
                auto ic = r.withTrimmedBottom (48).reduced (10, 8);
                g.setColour (on ? onText : cream.withAlpha (0.8f));
                drawInstIcon (g, ic, k);
                g.setColour (on ? onText : cream); g.setFont (serif (13.5f)); g.drawText (st::instNames()[k], r.withTrimmedBottom (26).removeFromBottom (22), juce::Justification::centred);
                auto pw = R (r.getCentreX() - 9, r.getBottom() - 21, 18, 18);
                g.setColour (on ? red : dim.withAlpha (0.6f)); hk::icon::power (g, pw, 1.6f);
            };
            b->setTooltip (juce::String ("Use ") + st::instNames()[k]);
            b->onClick = [this, k, pid] { proc.setParam (pid, (float) k); for (auto* c : pages[(size_t) tab].items) c->repaint(); };
            place (b, x + k * 74, y, 70, 124);
        }
    }

    static void drawInstIcon (juce::Graphics& g, stu::R r, int k)
    {
        juce::Path p; const float x = r.getX(), y = r.getY(), w = r.getWidth(), h = r.getHeight();
        switch (k)
        {
            case 0: // piano de cola
                p.startNewSubPath (x + w * 0.1f, y + h * 0.7f); p.lineTo (x + w * 0.1f, y + h * 0.35f); p.quadraticTo (x + w * 0.4f, y + h * 0.05f, x + w * 0.9f, y + h * 0.3f); p.lineTo (x + w * 0.9f, y + h * 0.7f); p.closeSubPath();
                g.strokePath (p, juce::PathStrokeType (1.5f));
                for (int i = 0; i < 7; ++i) g.fillRect (x + w * (0.12f + i * 0.11f), y + h * 0.6f, w * 0.06f, h * 0.1f);
                g.drawLine (x + w * 0.2f, y + h * 0.7f, x + w * 0.2f, y + h * 0.95f, 1.5f); g.drawLine (x + w * 0.8f, y + h * 0.7f, x + w * 0.8f, y + h * 0.95f, 1.5f); break;
            case 1: case 2: // teclado electrico
                g.drawRoundedRectangle (x + w * 0.05f, y + h * 0.3f, w * 0.9f, h * 0.3f, 2, 1.5f);
                for (int i = 0; i < 10; ++i) g.drawVerticalLine ((int) (x + w * (0.1f + i * 0.085f)), y + h * 0.42f, y + h * 0.6f);
                if (k == 1) { g.drawLine (x + w * 0.2f, y + h * 0.6f, x + w * 0.15f, y + h * 0.95f, 1.5f); g.drawLine (x + w * 0.8f, y + h * 0.6f, x + w * 0.85f, y + h * 0.95f, 1.5f); }
                else { g.drawLine (x + w * 0.5f, y + h * 0.6f, x + w * 0.3f, y + h * 0.95f, 1.5f); g.drawLine (x + w * 0.5f, y + h * 0.6f, x + w * 0.7f, y + h * 0.95f, 1.5f); }
                break;
            case 3: // guitarra
                p.addEllipse (x + w * 0.18f, y + h * 0.5f, w * 0.38f, h * 0.42f); p.addEllipse (x + w * 0.3f, y + h * 0.36f, w * 0.26f, h * 0.28f);
                g.strokePath (p, juce::PathStrokeType (1.5f));
                g.drawLine (x + w * 0.45f, y + h * 0.6f, x + w * 0.88f, y + h * 0.08f, 2.0f); break;
            case 4: // violin
                p.addEllipse (x + w * 0.32f, y + h * 0.45f, w * 0.36f, h * 0.45f); p.addEllipse (x + w * 0.36f, y + h * 0.22f, w * 0.28f, h * 0.3f);
                g.strokePath (p, juce::PathStrokeType (1.5f));
                g.drawLine (x + w * 0.5f, y + h * 0.25f, x + w * 0.5f, y + h * 0.02f, 2.0f); g.drawLine (x + w * 0.1f, y + h * 0.9f, x + w * 0.92f, y + h * 0.3f, 1.0f); break;
            case 5: // pad (nube)
                for (int i = 0; i < 5; ++i) g.drawEllipse (x + w * (0.15f + i * 0.13f), y + h * (0.35f + (i % 2) * 0.1f), w * 0.28f, h * 0.3f, 1.2f);
                break;
            case 6: default: // organo
                for (int i = 0; i < 9; ++i) { const float hh = h * (0.3f + 0.6f * std::abs (std::sin (i * 0.7f))); g.drawRoundedRectangle (x + w * (0.08f + i * 0.095f), y + h - hh, w * 0.06f, hh, 1.5f, 1.3f); }
                break;
        }
    }

    void buildPages()
    {
        using stu::Knob;
        auto& st = proc.apvts;
        const int Y = 672;   // tope de la zona inferior

        // ===== CHORDS
        {
            pages[0].panels = { { { 270, Y, 560, 208 }, "Instrument Layer" }, { { 840, Y, 500, 208 }, "Harmony Engine" }, { { 1350, Y, 314, 208 }, "Texture" } };
            instTiles (0, "inst_chords", 286, Y + 40);
            const char* kn[6][2] = { { "harmonic", "Harmonic" }, { "numvoices", "Voices" }, { "register", "Register" }, { "random", "Random" }, { "range_lo", "Range Low" }, { "range_hi", "Range High" } };
            const char* cb[4] = { "voicing", "extensions", "tensions", "voicelead" };
            for (int i = 0; i < 6; ++i) place (knob (0, kn[i][0], kn[i][1]), 850 + i * 80, Y + 36, 80, 108);
            for (int i = 0; i < 4; ++i) place (combo (0, cb[i]), 862 + i * 120, Y + 152, 112, 26);
            auto* cr = combo (0, "chordrhythm"); cr->setTooltip ("Chord rhythm (how the chords are played)"); place (cr, 862, Y + 182, 456, 20);
            const char* tx[4][2] = { { "sat", "Saturation" }, { "tape", "Tape" }, { "vinyl", "Vinyl" }, { "room", "Room" } };
            for (int i = 0; i < 4; ++i) place (knob (0, tx[i][0], tx[i][1]), 1362 + i * 74, Y + 48, 70, 104);
            place (knob (0, "master", "Master", Knob::small), 1580, Y + 150, 70, 54);
            auto* rv = action (0, "RE-VOICE", [this] { proc.refresh (1); }, "Rebuild the voicings with the current settings");
            place (rv, 1372, Y + 164, 190, 30);
        }
        // ===== MELODY
        {
            pages[1].panels = { { { 270, Y, 700, 208 }, "Melody Engine" }, { { 980, Y, 330, 208 }, "Techniques" }, { { 1320, Y, 344, 208 }, "Instruments" } };
            const char* kn[5][2] = { { "mel_complexity", "Complexity" }, { "mel_density", "Density" }, { "mel_movement", "Movement" }, { "mel_rhythm", "Rhythm Var." }, { "mel_intensity", "Intensity" } };
            for (int i = 0; i < 5; ++i) place (knob (1, kn[i][0], kn[i][1]), 284 + i * 104, Y + 36, 96, 112);
            place (combo (1, "mel_register"), 812, Y + 50, 140, 28); place (combo (1, "mel_phrase"), 812, Y + 100, 140, 28);
            place (action (1, "NEW MELODY", [this] { proc.regenerateLayer (1, false); }), 290, Y + 160, 160, 34);
            place (action (1, "VARIATION", [this] { proc.regenerateLayer (1, true); }, "Same motifs, new ornaments and endings"), 460, Y + 160, 140, 34);
            place (action (1, "NEW COUNTER + 2ND", [this] { proc.regenerateLayer (2, false); }), 610, Y + 160, 200, 34);
            place (add<stu::ParamBtn> (1, st, "lock_melody", "LOCK MELODY"), 820, Y + 160, 132, 34);
            const char* te[6][2] = { { "tech_approach", "Chromatic approach" }, { "tech_enclosure", "Enclosures" }, { "tech_blue", "Blue notes" }, { "tech_bebop", "Bebop passing" }, { "tech_runs", "Runs" }, { "tech_callresp", "Call & response" } };
            for (int i = 0; i < 6; ++i) place (add<stu::Check> (1, st, te[i][0], te[i][1]), 998 + (i / 3) * 154, Y + 46 + (i % 3) * 46, 150, 30);
            place (combo (1, "inst_melody"), 1446, Y + 46, 200, 28); place (combo (1, "inst_second"), 1446, Y + 86, 200, 28); place (combo (1, "inst_counter"), 1446, Y + 126, 200, 28);
            pages[1].extra = [Y] (juce::Graphics& g)
            {
                g.setColour (stu::cream); g.setFont (stu::serif (14.5f));
                g.drawText ("Main", 1338, Y + 46, 100, 28, juce::Justification::centredLeft); g.drawText ("Secondary", 1338, Y + 86, 100, 28, juce::Justification::centredLeft); g.drawText ("Counter", 1338, Y + 126, 100, 28, juce::Justification::centredLeft);
                g.setColour (stu::dim); g.drawText ("Register", 812, Y + 32, 140, 18, juce::Justification::centredLeft); g.drawText ("Phrase", 812, Y + 82, 140, 18, juce::Justification::centredLeft);
                g.setFont (stu::serif (12.5f)); g.drawText ("Gold: main  |  amber: secondary (low)  |  rose: countermelody", 1338, Y + 164, 320, 30, juce::Justification::centredLeft);
            };
        }
        // ===== HARMONY (10 voces)
        {
            pages[2].panels = { { { 270, Y, 1394, 208 }, "" } };
            for (int v = 0; v < 10; ++v)
            {
                const int x = 282 + v * 137;
                const juce::String p = "v" + juce::String (v + 1) + "_";
                place (add<stu::Combo> (2, st, p + "role"), x + 4, Y + 30, 124, 24);
                place (add<stu::Knob> (2, st, p + "oct", "Oct", Knob::small), x, Y + 58, 44, 70);
                place (add<stu::Knob> (2, st, p + "vel", "Vel", Knob::small), x + 44, Y + 58, 44, 70);
                place (add<stu::Knob> (2, st, p + "len", "Len", Knob::small), x + 88, Y + 58, 44, 70);
                place (add<stu::Knob> (2, st, p + "off", "Time", Knob::small), x + 10, Y + 128, 50, 70);
                place (add<stu::Knob> (2, st, p + "hum", "Hum", Knob::small), x + 66, Y + 128, 50, 70);
            }
            // mute / solo compactos en la cabecera de cada voz
            for (int v = 0; v < 10; ++v)
            {
                const int x = 282 + v * 137; const juce::String p = "v" + juce::String (v + 1) + "_";
                auto* mu = add<stu::ParamBtn> (2, st, p + "mute", "M"); place (mu, x + 92, Y + 6, 18, 20);
                auto* so = add<stu::ParamBtn> (2, st, p + "solo", "S"); place (so, x + 112, Y + 6, 18, 20);
            }
            pages[2].extra = [this, Y] (juce::Graphics& g)
            {
                const int nv = (int) proc.val ("numvoices");
                for (int v = 0; v < 10; ++v)
                {
                    const int x = 282 + v * 137;
                    g.setColour (v < nv ? partColour (st::pVoice0 + v) : stu::dim.withAlpha (0.4f)); g.setFont (stu::serif (14.5f, false, 0.15f));
                    g.drawText ("VOICE " + juce::String (v + 1), x + 4, Y + 6, 86, 20, juce::Justification::centredLeft);
                    if (v < 9) { g.setColour (stu::gold.withAlpha (0.18f)); g.drawVerticalLine (x + 133, (float) Y + 10, (float) Y + 198); }
                    if (v >= nv) { g.setColour (juce::Colours::black.withAlpha (0.45f)); g.fillRect (x, Y + 28, 134, 172); }
                }
            };
        }
        // ===== STRUM
        {
            pages[3].panels = { { { 270, Y, 760, 208 }, "Strum Engine" }, { { 1040, Y, 330, 208 }, "Pattern" }, { { 1380, Y, 284, 208 }, "Instrument" } };
            place (combo (3, "strum_pattern"), 290, Y + 44, 220, 28); place (combo (3, "strum_mode"), 290, Y + 92, 104, 28); place (combo (3, "strum_rate"), 406, Y + 92, 104, 28);
            const char* kn[5][2] = { { "strum_speed", "Separation" }, { "strum_mute", "Muted" }, { "strum_ghost", "Ghosts" }, { "swing", "Swing" }, { "humanize", "Humanize" } };
            for (int i = 0; i < 5; ++i) place (knob (3, kn[i][0], kn[i][1]), 526 + i * 98, Y + 36, 92, 112);
            place (action (3, "NEW STRUM", [this] { proc.regenerateLayer (4, false); }), 290, Y + 150, 220, 34);
            place (add<stu::ParamBtn> (3, st, "lock_strum", "LOCK"), 526, Y + 158, 90, 30);
            place (combo (3, "inst_strum"), 1398, Y + 50, 248, 28);
            place (knob (3, "vol_strum", "Volume"), 1460, Y + 90, 110, 108);
            pages[3].extra = [this, Y] (juce::Graphics& g)
            {
                const int pat = proc.idx ("strum_pattern") - 1;
                const auto& gg = st::genres()[(size_t) proc.idx ("genre")];
                const juce::String s (st::strumPatternString (pat < 0 ? gg.strumPat : pat));
                g.setColour (stu::dim); g.setFont (stu::serif (13.0f)); g.drawText (st::strumPatternNames()[pat < 0 ? gg.strumPat : pat], 1058, Y + 32, 300, 18, juce::Justification::centredLeft);
                for (int i = 0; i < 16; ++i)
                {
                    auto r = juce::Rectangle<float> (1058.0f + i * 19.0f, (float) Y + 62, 16, 90);
                    g.setColour (i % 4 == 0 ? stu::T (0xff2a0b0b) : stu::T (0xff180606)); g.fillRoundedRectangle (r, 2);
                    const juce::juce_wchar c = s[i];
                    juce::Colour col = c == 'D' ? stu::red : c == 'U' ? stu::goldHi : c == 'x' ? stu::dim : c == 'g' ? stu::dim.withAlpha (0.5f) : (c == 'F' || c == 'B') ? stu::T (0xfff2a5a0) : juce::Colours::transparentBlack;
                    g.setColour (col);
                    if (c == 'D') { juce::Path a; a.addArrow ({ r.getCentreX(), r.getY() + 12, r.getCentreX(), r.getBottom() - 12 }, 2.5f, 9, 8); g.fillPath (a); }
                    else if (c == 'U') { juce::Path a; a.addArrow ({ r.getCentreX(), r.getBottom() - 12, r.getCentreX(), r.getY() + 30 }, 2.5f, 9, 8); g.fillPath (a); }
                    else if (c != '.') { g.setFont (stu::serif (14.0f, true)); g.drawText (juce::String::charToString (c), r, juce::Justification::centred); }
                }
                g.setColour (stu::dim); g.setFont (stu::serif (12.0f)); g.drawText ("D down  U up  x muted  g ghost  F finger  B broken", 1058, Y + 160, 310, 18, juce::Justification::centredLeft);
            };
        }
        // ===== ARPEGGIO
        {
            pages[4].panels = { { { 270, Y, 1000, 208 }, "Advanced Arpeggiator" }, { { 1280, Y, 384, 208 }, "Instrument" } };
            place (combo (4, "arp_pattern"), 290, Y + 44, 220, 28); place (combo (4, "arp_rate"), 290, Y + 92, 220, 28);
            const char* kn[6][2] = { { "arp_octaves", "Octaves" }, { "arp_gate", "Gate" }, { "arp_vel", "Velocity" }, { "arp_complexity", "Complexity" }, { "swing", "Swing" }, { "humanize", "Humanize" } };
            for (int i = 0; i < 6; ++i) place (knob (4, kn[i][0], kn[i][1]), 530 + i * 120, Y + 36, 110, 120);
            place (action (4, "NEW ARPEGGIO", [this] { proc.regenerateLayer (5, false); }), 290, Y + 150, 220, 34);
            place (add<stu::ParamBtn> (4, st, "lock_arp", "LOCK"), 530, Y + 160, 90, 30);
            place (combo (4, "inst_arp"), 1300, Y + 50, 344, 28);
            place (knob (4, "vol_arp", "Volume"), 1420, Y + 90, 110, 108);
        }
        // ===== BASS
        {
            pages[5].panels = { { { 270, Y, 1000, 208 }, "Bass Generator" }, { { 1280, Y, 384, 208 }, "Instrument" } };
            place (combo (5, "bass_style"), 290, Y + 44, 220, 28); place (combo (5, "bass_octave"), 290, Y + 92, 220, 28);
            const char* kn[5][2] = { { "bass_approach", "Chromatic" }, { "bass_sync", "Syncopation" }, { "bass_density", "Density" }, { "velocity", "Velocity" }, { "swing", "Swing" } };
            for (int i = 0; i < 5; ++i) place (knob (5, kn[i][0], kn[i][1]), 540 + i * 140, Y + 36, 120, 120);
            place (action (5, "NEW BASSLINE", [this] { proc.regenerateLayer (3, false); }), 290, Y + 150, 220, 34);
            place (add<stu::ParamBtn> (5, st, "lock_bass", "LOCK"), 540, Y + 160, 90, 30);
            place (combo (5, "inst_bass"), 1300, Y + 50, 344, 28);
            place (knob (5, "vol_bass", "Volume"), 1420, Y + 90, 110, 108);
        }
        // ===== ARRANGEMENT
        {
            pages[6].panels = { { { 270, Y, 1000, 208 }, "Layer Mixer" }, { { 1280, Y, 384, 208 }, "Output" } };
            const char* ids[7] = { "chords", "melody", "second", "counter", "bass", "strum", "arp" };
            for (int i = 0; i < 7; ++i)
            {
                const int x = 290 + i * 138;
                place (add<stu::Combo> (6, st, juce::String ("inst_") + ids[i]), x, Y + 56, 128, 24);
                place (add<stu::Knob> (6, st, juce::String ("vol_") + ids[i], "Volume", Knob::small), x + 34, Y + 84, 60, 78);
                place (add<stu::ParamBtn> (6, st, juce::String ("mute_") + ids[i], "M"), x + 18, Y + 168, 28, 24);
                place (add<stu::ParamBtn> (6, st, juce::String ("solo_") + ids[i], "S"), x + 50, Y + 168, 28, 24);
                auto* d = add<hk::DragSource> (6);
                static const int parts[7] = { 0, st::pMelody, st::pSecond, st::pCounter, st::pBass, st::pStrum, st::pArp };
                const int part = parts[i];
                d->draw = [] (juce::Graphics& g, stu::R r, bool h, bool) { g.setColour (h ? stu::goldHi : stu::cream.withAlpha (0.7f)); hk::icon::grip (g, r.reduced (5, 3)); };
                d->makeFile = [this, part] { return proc.exportLayer (part, false); };
                d->onClick = [this, part] { proc.exportLayer (part, true); };
                d->setTooltip ("Drag this layer as MIDI");
                place (d, x + 84, Y + 168, 22, 24);
            }
            place (combo (6, "midiout"), 1400, Y + 40, 244, 26); place (combo (6, "kbmode"), 1400, Y + 76, 244, 26);
            place (knob (6, "bpm", "Preview BPM", Knob::small), 1300, Y + 118, 90, 80);
            place (knob (6, "master", "Master", Knob::small), 1400, Y + 118, 90, 80);
            place (knob (6, "velocity", "Velocity", Knob::small), 1500, Y + 118, 90, 80);
            pages[6].extra = [this, Y] (juce::Graphics& g)
            {
                for (int i = 0; i < 7; ++i)
                {
                    const int x = 290 + i * 138;
                    static const int parts[7] = { st::pVoice0 + 4, st::pMelody, st::pSecond, st::pCounter, st::pBass, st::pStrum, st::pArp };
                    g.setColour (partColour (parts[i])); g.fillRoundedRectangle ((float) x, (float) Y + 34, 10, 14, 2);
                    g.setColour (stu::cream); g.setFont (stu::serif (14.5f, false, 0.12f)); g.drawText (st::layerNames()[i].toUpperCase(), x + 16, Y + 32, 112, 18, juce::Justification::centredLeft);
                }
                g.setColour (stu::dim); g.setFont (stu::serif (13.0f));
                g.drawText ("MIDI out", 1298, Y + 40, 100, 26, juce::Justification::centredLeft); g.drawText ("Keyboard", 1298, Y + 76, 100, 26, juce::Justification::centredLeft);
                if (proc.comp.sections.size() > 1)
                {
                    juce::String s; for (auto& x : proc.comp.sections) s << x.name << "  ";
                    g.setColour (stu::gold); g.drawText ("SONG: " + s, 290, Y + 196 - 22, 970, 18, juce::Justification::centredRight);
                }
            };
        }
    }

    void paintPage (juce::Graphics& g)
    {
        for (auto& [r, t] : pages[(size_t) tab].panels)
        {
            stu::panel (g, r.toFloat());
            if (t.isNotEmpty()) stu::title (g, juce::Rectangle<float> ((float) r.getX(), (float) r.getY() + 6, (float) r.getWidth(), 22), t, 16.0f);
        }
        if (pages[(size_t) tab].extra) pages[(size_t) tab].extra (g);
    }
};
