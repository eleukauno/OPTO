#pragma once
#include <juce_audio_utils/juce_audio_utils.h>

// ============================================================
//  zerofive — estetica blanco y negro, moderna
// ============================================================
namespace zfc
{
    // Paleta activa. Cada plugin es un binario aparte, asi que cada uno fija la suya
    // con setTheme() antes de crear su interfaz.
    inline juce::Colour bg      { 0xff0a0a0a };
    inline juce::Colour bg2     { 0xff111111 };
    inline juce::Colour panel   { 0xff141414 };
    inline juce::Colour panelHi { 0xff1c1c1c };
    inline juce::Colour line    { 0xff262626 };
    inline juce::Colour lineHi  { 0xff3a3a3a };
    inline juce::Colour text    { 0xfff4f4f4 };
    inline juce::Colour dim     { 0xff7a7a7a };
    inline juce::Colour faint   { 0xff4a4a4a };
    inline juce::Colour accent  { 0xfff4f4f4 };   // arco de las perillas, curvas
    inline juce::Colour onFill  { 0xfff4f4f4 };   // botones encendidos
    inline juce::Colour onText  { 0xff0a0a0a };
    inline juce::Colour knobTop { 0xff222222 };   // cuerpo de la perilla
    inline juce::Colour knobBot { 0xff0d0d0d };
    inline juce::Colour knobPtr { 0xfff4f4f4 };   // indicador
    inline bool tagTitles = false;                  // titulos de seccion sobre etiqueta de color (accent)
    inline bool grime = false;                      // textura sucia: polvo, rayas y vineta

    struct Theme
    {
        juce::uint32 bg, bg2, panel, panelHi, line, lineHi, text, dim, faint, accent, onFill, onText, knobTop, knobBot, knobPtr;
    };

    inline void setTheme (const Theme& t)
    {
        bg = juce::Colour (t.bg); bg2 = juce::Colour (t.bg2); panel = juce::Colour (t.panel); panelHi = juce::Colour (t.panelHi);
        line = juce::Colour (t.line); lineHi = juce::Colour (t.lineHi); text = juce::Colour (t.text); dim = juce::Colour (t.dim);
        faint = juce::Colour (t.faint); accent = juce::Colour (t.accent); onFill = juce::Colour (t.onFill); onText = juce::Colour (t.onText);
        knobTop = juce::Colour (t.knobTop); knobBot = juce::Colour (t.knobBot); knobPtr = juce::Colour (t.knobPtr);
    }

    // Azul profundo con perillas blancas y negras
    inline const Theme blueTheme { 0xff10265e, 0xff16317a, 0xff0d2052, 0xff15306f, 0xff2a4a92, 0xff4466b0,
                                   0xfff3f5fb, 0xff9fb2dc, 0xff5f78b4, 0xfff3f5fb, 0xfff3f5fb, 0xff10265e,
                                   0xfff7f7f7, 0xffcfcfcf, 0xff111111 };
    // Bordo y negro sucio vintage
    inline const Theme bordoTheme { 0xff0b0707, 0xff160c0c, 0xff1a0f0f, 0xff241414, 0xff3a1c1e, 0xff5a2a2d,
                                    0xffe8dccb, 0xffa08a7a, 0xff6a5048, 0xffa3203a, 0xff8e1b2a, 0xffefe3d2,
                                    0xff2a1c1a, 0xff090505, 0xffe8dccb };
    // Rack de los 90: negro azulado, paneles gris acero, etiquetas naranja
    inline const Theme rackTheme { 0xff0a0d12, 0xff121821, 0xff1b222c, 0xff252e3a, 0xff334051, 0xff4a5a70,
                                   0xffeef1f4, 0xff98a4b3, 0xff5d6b7d, 0xffe8572a, 0xffe8572a, 0xfff6f1ea,
                                   0xff2a2f37, 0xff07080a, 0xfff6f1ea };
    // Violeta espacial con azul
    inline const Theme spaceTheme { 0xff07051a, 0xff0e0a2e, 0xff0d0a26, 0xff16113a, 0xff2a2160, 0xff3f3388,
                                    0xffeeeaff, 0xff9a90d6, 0xff5a4fa0, 0xff8f6bff, 0xff6f8dff, 0xff07051a,
                                    0xff241c52, 0xff0a0720, 0xff7fb2ff };
    // Jade con negro
    inline const Theme jadeTheme { 0xff050b09, 0xff08120f, 0xff0a1613, 0xff10211c, 0xff173a30, 0xff22574a,
                                   0xffe4f5ee, 0xff7fae9c, 0xff3f6b5c, 0xff2fd39a, 0xff2fd39a, 0xff04100c,
                                   0xff1b2a25, 0xff050a08, 0xff2fd39a };
    // Rojo y negro vintage
    inline const Theme redTheme  { 0xff0c0707, 0xff160b0a, 0xff140b0a, 0xff1f100e, 0xff3a1d19, 0xff5a2a24,
                                   0xfff1e4d0, 0xffa88b74, 0xff6a4a3e, 0xffd3322a, 0xffd3322a, 0xfff1e4d0,
                                   0xff2a1a17, 0xff0b0605, 0xfff1e4d0 };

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
    ZFLook() { refresh(); }

    void refresh()
    {
        using namespace zfc;
        setColour (juce::ComboBox::backgroundColourId, bg);
        setColour (juce::ComboBox::textColourId, text);
        setColour (juce::ComboBox::outlineColourId, line);
        setColour (juce::ComboBox::arrowColourId, dim);
        setColour (juce::PopupMenu::backgroundColourId, panel);
        setColour (juce::PopupMenu::textColourId, text);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, onFill);
        setColour (juce::PopupMenu::highlightedTextColourId, onText);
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
        g.setColour (s.isEnabled() ? accent : dim);
        g.strokePath (arc, juce::PathStrokeType (stroke, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // cuerpo (estilo de la perilla: tema, "white" o "black")
        const juce::String style = s.getProperties().getWithDefault ("knob", "").toString();
        juce::Colour top = knobTop, bot = knobBot, ptr = knobPtr;
        if (style == "white") { top = juce::Colour (0xfffafafa); bot = juce::Colour (0xffc9c9c9); ptr = juce::Colour (0xff111111); }
        if (style == "black") { top = juce::Colour (0xff2a2a2a); bot = juce::Colour (0xff050505); ptr = juce::Colour (0xfff7f7f7); }
        const float kr = ringR - stroke * 2.6f - 2.0f;
        // sombra
        g.setColour (juce::Colours::black.withAlpha (0.35f));
        g.fillEllipse (c.x - kr + 1.5f, c.y - kr + 3.0f, kr * 2, kr * 2);
        g.setGradientFill (juce::ColourGradient (top, c.x, c.y - kr, bot, c.x, c.y + kr, false));
        g.fillEllipse (c.x - kr, c.y - kr, kr * 2, kr * 2);
        g.setColour (top.brighter (0.15f).withAlpha (0.6f));
        g.drawEllipse (c.x - kr + 0.5f, c.y - kr + 0.5f, kr * 2 - 1, kr * 2 - 1, 1.0f);

        // indicador
        const float pi1 = kr * 0.30f, pi2 = kr * 0.86f;
        g.setColour (s.isEnabled() ? ptr : dim);
        g.drawLine (c.x + std::sin (ang) * pi1, c.y - std::cos (ang) * pi1,
                    c.x + std::sin (ang) * pi2, c.y - std::cos (ang) * pi2, juce::jmax (1.6f, kr * 0.07f));

        if (s.isMouseOverOrDragging())
        {
            g.setColour (ptr.withAlpha (0.08f));
            g.fillEllipse (c.x - kr, c.y - kr, kr * 2, kr * 2);
        }
    }

    void drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down) override
    {
        using namespace zfc;
        auto r = b.getLocalBounds().toFloat().reduced (0.5f);
        const float rad = juce::jmin (r.getHeight() * 0.5f, 6.0f);
        const bool onState = b.getToggleState();
        g.setColour (onState ? onFill : (over ? panelHi : bg));
        if (down) g.setColour (onState ? onFill.darker (0.2f) : panel);
        g.fillRoundedRectangle (r, rad);
        g.setColour (onState ? onFill : (over ? lineHi : line));
        g.drawRoundedRectangle (r, rad, 1.0f);
    }

    void drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool) override
    {
        using namespace zfc;
        g.setFont (zfc::font (juce::jmin (11.5f, b.getHeight() * 0.48f), true, 0.08f));
        g.setColour (b.getToggleState() ? onText : (b.isEnabled() ? text : dim));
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
