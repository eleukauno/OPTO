#pragma once
#include <juce_audio_utils/juce_audio_utils.h>

// ============================================================
//  zerofive — estetica blanco y negro, moderna
// ============================================================
namespace zfc
{
    const juce::Colour bg      { 0xff0a0a0a };
    const juce::Colour bg2     { 0xff111111 };
    const juce::Colour panel   { 0xff141414 };
    const juce::Colour panelHi { 0xff1c1c1c };
    const juce::Colour line    { 0xff262626 };
    const juce::Colour lineHi  { 0xff3a3a3a };
    const juce::Colour text    { 0xfff4f4f4 };
    const juce::Colour dim     { 0xff7a7a7a };
    const juce::Colour faint   { 0xff4a4a4a };

    inline juce::Font font (float h, bool bold = false, float kerning = 0.0f)
    {
        return juce::Font (juce::FontOptions (h, bold ? juce::Font::bold : juce::Font::plain)).withExtraKerningFactor (kerning);
    }
    inline juce::Font mono (float h)
    {
        return juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), h, juce::Font::plain));
    }
}

class ZFLook : public juce::LookAndFeel_V4
{
public:
    ZFLook()
    {
        using namespace zfc;
        setColour (juce::ComboBox::backgroundColourId, bg);
        setColour (juce::ComboBox::textColourId, text);
        setColour (juce::ComboBox::outlineColourId, line);
        setColour (juce::ComboBox::arrowColourId, dim);
        setColour (juce::PopupMenu::backgroundColourId, panel);
        setColour (juce::PopupMenu::textColourId, text);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, text);
        setColour (juce::PopupMenu::highlightedTextColourId, bg);
        setColour (juce::PopupMenu::headerTextColourId, dim);
        setColour (juce::TextButton::buttonColourId, bg);
        setColour (juce::TextButton::buttonOnColourId, text);
        setColour (juce::TextButton::textColourOffId, text);
        setColour (juce::TextButton::textColourOnId, bg);
        setColour (juce::Slider::textBoxTextColourId, text);
        setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
        setColour (juce::Slider::textBoxHighlightColourId, text.withAlpha (0.25f));
        setColour (juce::Label::textColourId, dim);
        setColour (juce::TextEditor::backgroundColourId, bg);
        setColour (juce::TextEditor::textColourId, text);
        setColour (juce::TextEditor::outlineColourId, line);
        setColour (juce::TextEditor::focusedOutlineColourId, text);
        setColour (juce::AlertWindow::backgroundColourId, panel);
        setColour (juce::AlertWindow::textColourId, text);
        setColour (juce::AlertWindow::outlineColourId, line);
        setColour (juce::TooltipWindow::backgroundColourId, text);
        setColour (juce::TooltipWindow::textColourId, bg);
        setColour (juce::TooltipWindow::outlineColourId, text);
    }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                           float startA, float endA, juce::Slider& s) override
    {
        using namespace zfc;
        auto b = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (4.0f);
        const float r = juce::jmin (b.getWidth(), b.getHeight()) * 0.5f;
        const auto c = b.getCentre();
        const float ang = startA + pos * (endA - startA);
        const float ringR = r - 2.0f;
        const float stroke = juce::jlimit (1.6f, 3.0f, r * 0.06f);

        // pista
        juce::Path track;
        track.addCentredArc (c.x, c.y, ringR, ringR, 0, startA, endA, true);
        g.setColour (line);
        g.strokePath (track, juce::PathStrokeType (stroke, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // marcas de escala
        for (int i = 0; i <= 10; ++i)
        {
            const float a = startA + (endA - startA) * (float) i / 10.0f;
            const float r1 = ringR + stroke + 2.0f, r2 = r1 + (i % 5 == 0 ? 3.0f : 1.6f);
            g.setColour (i % 5 == 0 ? faint.brighter (0.2f) : faint);
            g.drawLine (c.x + std::sin (a) * r1, c.y - std::cos (a) * r1,
                        c.x + std::sin (a) * r2, c.y - std::cos (a) * r2, 1.0f);
        }

        // arco de valor (bipolar arranca del centro)
        const bool bipolar = s.getProperties().getWithDefault ("bipolar", false);
        const float from = bipolar ? (startA + endA) * 0.5f : startA;
        juce::Path arc;
        arc.addCentredArc (c.x, c.y, ringR, ringR, 0, juce::jmin (from, ang), juce::jmax (from, ang), true);
        g.setColour (s.isEnabled() ? text : dim);
        g.strokePath (arc, juce::PathStrokeType (stroke, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // cuerpo
        const float kr = ringR - stroke * 2.6f - 2.0f;
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff222222), c.x, c.y - kr,
                                                 juce::Colour (0xff0d0d0d), c.x, c.y + kr, false));
        g.fillEllipse (c.x - kr, c.y - kr, kr * 2, kr * 2);
        g.setColour (juce::Colour (0xff2e2e2e));
        g.drawEllipse (c.x - kr + 0.5f, c.y - kr + 0.5f, kr * 2 - 1, kr * 2 - 1, 1.0f);

        // indicador
        const float pi1 = kr * 0.30f, pi2 = kr * 0.86f;
        g.setColour (s.isEnabled() ? text : dim);
        g.drawLine (c.x + std::sin (ang) * pi1, c.y - std::cos (ang) * pi1,
                    c.x + std::sin (ang) * pi2, c.y - std::cos (ang) * pi2, juce::jmax (1.6f, kr * 0.07f));

        if (s.isMouseOverOrDragging())
        {
            g.setColour (text.withAlpha (0.06f));
            g.fillEllipse (c.x - kr, c.y - kr, kr * 2, kr * 2);
        }
    }

    void drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down) override
    {
        using namespace zfc;
        auto r = b.getLocalBounds().toFloat().reduced (0.5f);
        const float rad = juce::jmin (r.getHeight() * 0.5f, 6.0f);
        const bool onState = b.getToggleState();
        g.setColour (onState ? text : (over ? panelHi : bg));
        if (down) g.setColour (onState ? text.darker (0.2f) : panel);
        g.fillRoundedRectangle (r, rad);
        g.setColour (onState ? text : (over ? lineHi : line));
        g.drawRoundedRectangle (r, rad, 1.0f);
    }

    void drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool) override
    {
        using namespace zfc;
        g.setFont (zfc::font (juce::jmin (11.5f, b.getHeight() * 0.48f), true, 0.08f));
        g.setColour (b.getToggleState() ? bg : (b.isEnabled() ? text : dim));
        g.drawFittedText (b.getButtonText(), b.getLocalBounds().reduced (4, 0), juce::Justification::centred, 1);
    }

    void drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& cb) override
    {
        using namespace zfc;
        auto r = juce::Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f);
        g.setColour (cb.isMouseOver (true) ? panelHi : bg);
        g.fillRoundedRectangle (r, 6.0f);
        g.setColour (cb.isMouseOver (true) ? lineHi : line);
        g.drawRoundedRectangle (r, 6.0f, 1.0f);
        const float ax = (float) w - 16.0f, ay = (float) h * 0.5f;
        juce::Path p;
        p.startNewSubPath (ax - 4, ay - 2); p.lineTo (ax, ay + 2); p.lineTo (ax + 4, ay - 2);
        g.setColour (dim);
        g.strokePath (p, juce::PathStrokeType (1.4f));
    }

    void positionComboBoxText (juce::ComboBox& cb, juce::Label& l) override
    {
        l.setBounds (10, 0, cb.getWidth() - 30, cb.getHeight());
        l.setFont (getComboBoxFont (cb));
    }

    juce::Font getComboBoxFont (juce::ComboBox&) override { return zfc::font (13.0f, true, 0.04f); }
    juce::Font getPopupMenuFont() override { return zfc::font (13.5f); }
    juce::Font getLabelFont (juce::Label& l) override { return l.getFont(); }

    void drawPopupMenuBackground (juce::Graphics& g, int w, int h) override
    {
        g.fillAll (zfc::panel);
        g.setColour (zfc::line);
        g.drawRect (0, 0, w, h, 1);
    }

    void drawTooltip (juce::Graphics& g, const juce::String& t, int w, int h) override
    {
        g.fillAll (zfc::text);
        g.setColour (zfc::bg);
        g.setFont (zfc::font (12.5f));
        g.drawFittedText (t, 8, 0, w - 16, h, juce::Justification::centredLeft, 3);
    }

    juce::Label* createSliderTextBox (juce::Slider& s) override
    {
        auto* l = LookAndFeel_V4::createSliderTextBox (s);
        l->setFont (zfc::mono (12.0f));
        l->setColour (juce::Label::textColourId, zfc::text);
        l->setColour (juce::Label::outlineWhenEditingColourId, zfc::text);
        l->setColour (juce::Label::outlineColourId, juce::Colours::transparentBlack);
        l->setColour (juce::Label::backgroundColourId, juce::Colours::transparentBlack);
        return l;
    }
};
