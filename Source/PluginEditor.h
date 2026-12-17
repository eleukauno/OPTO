#pragma once
#include "PluginProcessor.h"

// =====================================================================================
//  OPTO v2 - interfaz de hardware (diseno de Lucas, imagen 5): panel blanco gastado,
//  VU grande al centro, PEAK REDUCTION y GAIN a los costados, MODE, controles finos
//  y OVERSAMPLING. Tiene un modo de color invertido (panel negro) y ventana escalable.
// =====================================================================================
namespace optoui
{
    struct Skin
    {
        juce::Colour panel, panel2, ink, inkDim, knobA, knobB, knobPtr, slot, ledOn, vuFace, vuFace2, vuInk;
        bool lightPanel = false;     // panel claro (textura y brillos distintos)
    };
    inline const Skin light { juce::Colour (0xffe9e5dc), juce::Colour (0xffcfc9bc), juce::Colour (0xff141414), juce::Colour (0xff5d5a55),
                              juce::Colour (0xff3a3a3c), juce::Colour (0xff0b0b0c), juce::Colour (0xfff2f0ea), juce::Colour (0xffd8d3c8),
                              juce::Colour (0xffd8342c), juce::Colour (0xfff5ecd2), juce::Colour (0xffd9c9a0), juce::Colour (0xff1d1a16), true };
    inline const Skin dark  { juce::Colour (0xff141414), juce::Colour (0xff070707), juce::Colour (0xffeeeae2), juce::Colour (0xff9c978d),
                              juce::Colour (0xfff2efe8), juce::Colour (0xffa9a59d), juce::Colour (0xff111111), juce::Colour (0xff222222),
                              juce::Colour (0xffd8342c), juce::Colour (0xff1c1b19), juce::Colour (0xff0b0b0a), juce::Colour (0xffeeeae2) };
    // colores nuevos: azul, bordo, naranja y jade (perillas negras y VU crema)
    inline const Skin blue  { juce::Colour (0xff23477f), juce::Colour (0xff13294d), juce::Colour (0xfff1ede4), juce::Colour (0xffa8b7cf),
                              juce::Colour (0xff3a3a3c), juce::Colour (0xff0b0b0c), juce::Colour (0xfff2f0ea), juce::Colour (0xff1a3460),
                              juce::Colour (0xffff5a3c), juce::Colour (0xfff5ecd2), juce::Colour (0xffd9c9a0), juce::Colour (0xff1d1a16) };
    inline const Skin bordo { juce::Colour (0xff651a25), juce::Colour (0xff3c0c14), juce::Colour (0xfff2e8dc), juce::Colour (0xffc7a3a3),
                              juce::Colour (0xff3a3a3c), juce::Colour (0xff0b0b0c), juce::Colour (0xfff2f0ea), juce::Colour (0xff4a121b),
                              juce::Colour (0xffffb347), juce::Colour (0xfff5ecd2), juce::Colour (0xffd9c9a0), juce::Colour (0xff1d1a16) };
    inline const Skin orange{ juce::Colour (0xffe0742a), juce::Colour (0xffae5216), juce::Colour (0xff1b120a), juce::Colour (0xff4f2f16),
                              juce::Colour (0xff3a3a3c), juce::Colour (0xff0b0b0c), juce::Colour (0xfff2f0ea), juce::Colour (0xffc4611f),
                              juce::Colour (0xffb3121c), juce::Colour (0xfff5ecd2), juce::Colour (0xffd9c9a0), juce::Colour (0xff1d1a16), true };
    inline const Skin jade  { juce::Colour (0xff1f6e5a), juce::Colour (0xff10463a), juce::Colour (0xfff1ede4), juce::Colour (0xffa3c9bc),
                              juce::Colour (0xff3a3a3c), juce::Colour (0xff0b0b0c), juce::Colour (0xfff2f0ea), juce::Colour (0xff175545),
                              juce::Colour (0xffff5a3c), juce::Colour (0xfff5ecd2), juce::Colour (0xffd9c9a0), juce::Colour (0xff1d1a16) };
    inline const Skin* skins[6] = { &light, &dark, &blue, &bordo, &orange, &jade };
    inline const Skin* cur = &light;

    inline juce::Font font (float h, bool bold = true, float kern = 0.0f)
    {
        return juce::Font (juce::FontOptions (h, bold ? juce::Font::bold : juce::Font::plain)).withExtraKerningFactor (kern);
    }
}

class OptoLook : public juce::LookAndFeel_V4
{
public:
    OptoLook() { refresh(); }
    void refresh()
    {
        using namespace optoui;
        setColour (juce::ComboBox::backgroundColourId, cur->panel2);
        setColour (juce::ComboBox::textColourId, cur->ink);
        setColour (juce::ComboBox::outlineColourId, cur->ink.withAlpha (0.5f));
        setColour (juce::ComboBox::arrowColourId, cur->ink);
        setColour (juce::PopupMenu::backgroundColourId, cur->panel);
        setColour (juce::PopupMenu::textColourId, cur->ink);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, cur->ink);
        setColour (juce::PopupMenu::highlightedTextColourId, cur->panel);
        setColour (juce::PopupMenu::headerTextColourId, cur->inkDim);
        setColour (juce::Slider::textBoxTextColourId, cur->ink);
        setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
        setColour (juce::Label::textColourId, cur->ink);
        setColour (juce::TextEditor::highlightColourId, cur->ink.withAlpha (0.3f));
    }
    juce::Font getComboBoxFont (juce::ComboBox&) override { return optoui::font (15.0f, true); }
    juce::Font getPopupMenuFont() override { return optoui::font (15.0f, false); }
    juce::Font getLabelFont (juce::Label&) override { return optoui::font (14.0f, true, 0.06f); }

    void drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox&) override
    {
        using namespace optoui;
        auto r = juce::Rectangle<float> (0, 0, (float) w, (float) h).reduced (1);
        g.setColour (cur->panel2.withAlpha (0.6f)); g.fillRoundedRectangle (r, 4);
        g.setColour (cur->ink.withAlpha (0.55f)); g.drawRoundedRectangle (r, 4, 1.2f);
        juce::Path a; const float cx = (float) w - 16, cy = h * 0.5f;
        a.addTriangle (cx - 5, cy - 2, cx + 5, cy - 2, cx, cy + 4);
        g.setColour (cur->ink); g.fillPath (a);
    }

    // perilla negra moleteada con indicador blanco (o blanca con indicador negro en el modo invertido)
    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& s) override
    {
        using namespace optoui;
        auto b = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h);
        const float rOuter = juce::jmin (b.getWidth(), b.getHeight()) * 0.5f - 2.0f;
        const bool big = rOuter > 50.0f;
        const float r = big ? rOuter - 20.0f : rOuter;    // en las grandes los numeros van por fuera de la escala
        const auto c = b.getCentre();
        const float ang = a0 + pos * (a1 - a0);
        // escala impresa
        const int ticks = big ? 11 : 11;
        for (int i = 0; i < ticks; ++i)
        {
            const float a = a0 + (a1 - a0) * i / (ticks - 1);
            const float r1 = r - (i % 5 == 0 ? (big ? 11.0f : 7.0f) : (big ? 7.0f : 4.5f));
            g.setColour (cur->ink.withAlpha (i % 5 == 0 ? 0.9f : 0.6f));
            g.drawLine (c.x + std::sin (a) * r1, c.y - std::cos (a) * r1, c.x + std::sin (a) * r, c.y - std::cos (a) * r, i % 5 == 0 ? 2.0f : 1.2f);
        }
        if (big)
        {
            g.setFont (font (13.0f, true));
            for (int i = 0; i <= 10; i += 2)
            {
                const float a = a0 + (a1 - a0) * i / 10.0f;
                const float rr = r + 12.0f;
                g.setColour (cur->ink.withAlpha (0.85f));
                g.drawText (juce::String (i), juce::Rectangle<float> (c.x + std::sin (a) * rr - 12, c.y - std::cos (a) * rr - 8, 24, 16), juce::Justification::centred);
            }
        }
        const float kr = r - (big ? 13.0f : 9.0f);
        // sombra
        for (int i = 8; i >= 1; --i)
        {
            g.setColour (juce::Colours::black.withAlpha (cur->lightPanel ? 0.045f : 0.09f));
            g.fillEllipse (c.x - kr - i * 0.6f + 3, c.y - kr - i * 0.6f + 6, (kr + i * 0.6f) * 2, (kr + i * 0.6f) * 2);
        }
        // falda moleteada
        g.setGradientFill (juce::ColourGradient (cur->knobA, c.x, c.y - kr, cur->knobB, c.x, c.y + kr, false));
        g.fillEllipse (c.x - kr, c.y - kr, kr * 2, kr * 2);
        const int teeth = big ? 72 : 44;
        for (int i = 0; i < teeth; ++i)
        {
            const float a = juce::MathConstants<float>::twoPi * i / teeth + ang;
            const float light01 = 0.5f + 0.5f * std::cos (a + 2.4f);
            g.setColour ((cur->knobA.getBrightness() < 0.5f ? juce::Colours::white : juce::Colours::black).withAlpha (0.05f + 0.2f * light01));
            g.drawLine (c.x + std::sin (a) * kr * 0.82f, c.y - std::cos (a) * kr * 0.82f, c.x + std::sin (a) * kr * 0.99f, c.y - std::cos (a) * kr * 0.99f, 1.0f);
        }
        // tapa
        const float cr = kr * 0.78f;
        g.setGradientFill (juce::ColourGradient (cur->knobA.brighter (0.25f), c.x - cr * 0.4f, c.y - cr * 0.6f, cur->knobB, c.x + cr * 0.5f, c.y + cr * 0.8f, true));
        g.fillEllipse (c.x - cr, c.y - cr, cr * 2, cr * 2);
        g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.3f), c.x - cr * 0.3f, c.y - cr * 0.7f,
                                                 juce::Colours::white.withAlpha (0.0f), c.x - cr * 0.3f, c.y, false));
        g.fillEllipse (c.x - cr * 0.75f, c.y - cr * 0.92f, cr * 1.3f, cr * 0.85f);
        g.setColour (juce::Colours::black.withAlpha (0.5f)); g.drawEllipse (c.x - kr, c.y - kr, kr * 2, kr * 2, 1.0f);
        // indicador
        const float p1 = cr * 0.15f, p2 = kr * 0.92f;
        g.setColour (cur->knobPtr.withAlpha (s.isEnabled() ? 1.0f : 0.4f));
        g.drawLine (c.x + std::sin (ang) * p1, c.y - std::cos (ang) * p1, c.x + std::sin (ang) * p2, c.y - std::cos (ang) * p2, big ? 4.0f : 2.6f);
    }
};

// Perilla con nombre arriba y valor abajo
struct OptoKnob : public juce::Component
{
    juce::Slider slider { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow };
    juce::String name; bool big;
    OptoKnob (juce::String n, bool isBig) : name (std::move (n)), big (isBig)
    {
        slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.2f, juce::MathConstants<float>::pi * 2.8f, true);
        slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 120, big ? 26 : 22);
        slider.setColour (juce::Slider::textBoxTextColourId, optoui::cur->ink);
        addAndMakeVisible (slider);
    }
    void resized() override { slider.setBounds (getLocalBounds().withTrimmedTop (big ? 30 : 24)); }
    void paint (juce::Graphics& g) override
    {
        g.setColour (optoui::cur->ink);
        g.setFont (optoui::font (big ? 20.0f : 15.0f, true, 0.08f));
        g.drawText (name, getLocalBounds().removeFromTop (big ? 28 : 22), juce::Justification::centred);
    }
};

// Selector tipo "pastillas" con LED (MODE, OVERSAMPLING, COMP/LIMIT, piel)
struct OptoSelector : public juce::Component, private juce::AsyncUpdater
{
    juce::StringArray items; std::function<int()> get; std::function<void (int)> set;
    juce::String title; float fontH = 14.0f;
    OptoSelector (juce::String t, juce::StringArray i) : items (std::move (i)), title (std::move (t)) {}
    void handleAsyncUpdate() override { repaint(); }
    void poke() { triggerAsyncUpdate(); }
    juce::Rectangle<float> cell (int i) const
    {
        auto r = getLocalBounds().toFloat();
        if (title.isNotEmpty()) r.removeFromTop (26);
        const float w = r.getWidth() / items.size();
        return { r.getX() + i * w, r.getY(), w, r.getHeight() };
    }
    void mouseUp (const juce::MouseEvent& e) override
    {
        for (int i = 0; i < items.size(); ++i) if (cell (i).contains (e.position) && set) { set (i); repaint(); }
    }
    void paint (juce::Graphics& g) override
    {
        using namespace optoui;
        if (title.isNotEmpty())
        {
            g.setColour (cur->ink); g.setFont (font (15.0f, true, 0.12f));
            g.drawText (title, getLocalBounds().removeFromTop (24), juce::Justification::centred);
        }
        const int sel = get ? get() : 0;
        for (int i = 0; i < items.size(); ++i)
        {
            auto c = cell (i).reduced (4, 2);
            const bool on = i == sel;
            g.setColour (juce::Colours::black.withAlpha (0.25f)); g.fillRoundedRectangle (c.translated (0, 2), 5);
            g.setGradientFill (juce::ColourGradient (on ? cur->ink : cur->panel.brighter (0.05f), c.getX(), c.getY(),
                                                     on ? cur->ink.interpolatedWith (cur->panel, 0.15f) : cur->panel2, c.getX(), c.getBottom(), false));
            g.fillRoundedRectangle (c, 5);
            g.setColour (cur->ink.withAlpha (0.6f)); g.drawRoundedRectangle (c, 5, 1.2f);
            // LED
            const float lr = 4.0f; const auto lc = juce::Point<float> (c.getX() + 14, c.getCentreY());
            if (on) { g.setColour (cur->ledOn.withAlpha (0.35f)); g.fillEllipse (lc.x - lr * 2, lc.y - lr * 2, lr * 4, lr * 4); }
            g.setColour (on ? cur->ledOn : cur->inkDim.withAlpha (0.5f)); g.fillEllipse (lc.x - lr, lc.y - lr, lr * 2, lr * 2);
            g.setColour (on ? cur->panel : cur->ink); g.setFont (font (fontH, true, 0.04f));
            g.drawText (items[i], c.withTrimmedLeft (18), juce::Justification::centred);
        }
    }
};

// VU grande de reduccion de ganancia (tambien muestra la salida con el boton GR / OUT)
class OptoVU : public juce::Component
{
public:
    bool showOut = false;
    void setValues (float gr, float outLin)
    {
        const float target = showOut ? juce::jlimit (-20.0f, 3.0f, juce::Decibels::gainToDecibels (outLin, -60.0f) + 8.0f) : -juce::jlimit (0.0f, 20.0f, gr);
        needle += (target - needle) * 0.25f;
        grNow = gr;
        repaint();
    }
    void mouseUp (const juce::MouseEvent&) override { showOut = ! showOut; repaint(); }
    void paint (juce::Graphics& g) override
    {
        using namespace optoui;
        auto r = getLocalBounds().toFloat().reduced (2);
        // marco
        g.setColour (juce::Colours::black.withAlpha (0.35f)); g.fillRoundedRectangle (r.translated (0, 4), 10);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff2c2c2e), r.getX(), r.getY(), juce::Colour (0xff0d0d0e), r.getX(), r.getBottom(), false));
        g.fillRoundedRectangle (r, 10);
        auto face = r.reduced (12);
        g.setGradientFill (juce::ColourGradient (cur->vuFace, face.getCentreX(), face.getY() + face.getHeight() * 0.3f,
                                                 cur->vuFace2, face.getCentreX(), face.getBottom() + face.getHeight() * 0.5f, true));
        g.fillRoundedRectangle (face, 5);
        const float W = face.getWidth(), H = face.getHeight();
        const auto pivot = juce::Point<float> (face.getCentreX(), face.getBottom() + H * 0.42f);
        const float rad = H * 1.12f;
        const float A = 0.72f;
        auto mapDb = [&] (float db)   // escala de tension, como un VU real
        {
            const float lin = std::pow (10.0f, juce::jlimit (-20.0f, 3.0f, db) / 20.0f);
            return juce::jmap ((lin - 0.1f) / (1.4125f - 0.1f), -A, A);
        };
        auto at = [&] (float a, float rr) { return juce::Point<float> (pivot.x + std::sin (a) * rr, pivot.y - std::cos (a) * rr); };
        // arco y zona roja
        juce::Path arc, red;
        for (int i = 0; i <= 60; ++i) { auto p = at (-A + 2 * A * i / 60.0f, rad * 0.8f); if (i == 0) arc.startNewSubPath (p); else arc.lineTo (p); }
        for (int i = 0; i <= 12; ++i) { auto p = at (mapDb (0.0f + 3.0f * i / 12.0f), rad * 0.8f); if (i == 0) red.startNewSubPath (p); else red.lineTo (p); }
        g.setColour (cur->vuInk); g.strokePath (arc, juce::PathStrokeType (1.6f));
        g.setColour (cur->ledOn); g.strokePath (red, juce::PathStrokeType (5.0f));
        const float marks[] = { -20, -10, -7, -5, -3, -2, -1, 0, 1, 2, 3 };
        g.setFont (font (juce::jlimit (11.0f, 20.0f, H * 0.075f), true));
        for (float m : marks)
        {
            const float a = mapDb (m);
            g.setColour (m > 0 ? cur->ledOn : cur->vuInk);
            g.drawLine ({ at (a, rad * 0.8f), at (a, rad * (std::abs (m) <= 3 || m == -5 || m == -10 || m == -20 ? 0.89f : 0.86f)) }, 1.8f);
            if (m == -20 || m == -10 || m == -7 || m == -5 || m == -3 || m == -2 || m == -1 || m == 0 || m == 1 || m == 2 || m == 3)
            {
                auto p = at (a, rad * 0.97f);
                g.drawText (m > 0 ? "+" + juce::String ((int) m) : juce::String ((int) std::abs (m)), juce::Rectangle<float> (p.x - 16, p.y - 10, 32, 20), juce::Justification::centred);
            }
        }
        g.setColour (cur->vuInk);
        g.setFont (font (juce::jlimit (16.0f, 30.0f, H * 0.11f), true));
        g.drawText ("VU", juce::Rectangle<float> (face.getX(), face.getY() + H * 0.56f, W, H * 0.14f), juce::Justification::centred);
        g.setFont (font (juce::jlimit (10.0f, 15.0f, H * 0.055f), true, 0.25f));
        g.drawText (showOut ? "OUTPUT" : "GAIN REDUCTION", juce::Rectangle<float> (face.getX(), face.getY() + H * 0.71f, W, H * 0.08f), juce::Justification::centred);
        g.setColour (cur->vuInk.withAlpha (0.6f));
        g.drawText ("GR " + juce::String (grNow, 1) + " dB   |   tocar: GR / OUT", juce::Rectangle<float> (face.getX(), face.getBottom() - H * 0.12f, W, H * 0.08f), juce::Justification::centred);
        // aguja
        g.saveState();
        g.reduceClipRegion (face.toNearestInt());
        const float na = mapDb (needle);
        g.setColour (juce::Colours::black.withAlpha (0.2f));
        g.drawLine ({ pivot.translated (3, 2), at (na, rad * 0.93f).translated (3, 2) }, 2.4f);
        g.setColour (cur->vuFace.getBrightness() > 0.5f ? juce::Colour (0xff141414) : juce::Colour (0xffe9e5dc));
        g.drawLine ({ pivot, at (na, rad * 0.93f) }, 2.4f);
        g.restoreState();
        // vidrio
        g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.18f), face.getX(), face.getY(), juce::Colours::white.withAlpha (0.0f), face.getX(), face.getY() + H * 0.45f, false));
        g.fillRoundedRectangle (face.withHeight (H * 0.45f), 5);
    }
private:
    float needle = 0.0f, grNow = 0.0f;
};

class OptoEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit OptoEditor (OptoProcessor&);
    ~OptoEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void timerCallback() override;

    static constexpr int baseW = 1040, baseH = 680;

private:
    struct Content : public juce::Component
    {
        OptoEditor* owner = nullptr;
        void paint (juce::Graphics& g) override { owner->paintPanel (g); }
    };
    void paintPanel (juce::Graphics&);
    void layout();
    void refreshPresetBox();
    void applySkin();
    void buildTexture();

    OptoProcessor& proc;
    OptoLook look;
    Content content;
    juce::Image texture;

    juce::ComboBox presetBox;
    juce::TextButton prevBtn { "<" }, nextBtn { ">" };

    OptoKnob peak { "PEAK REDUCTION", true }, gain { "GAIN", true };
    OptoKnob attack { "ATTACK", false }, release { "RELEASE", false }, smooth { "SMOOTH", false }, presence { "PRESENCE", false }, mix { "MIX", false };
    OptoKnob tube { "TUBE", false }, hpf { "SC HPF", false }, speed { "SPEED", false };
    OptoSelector mode { "MODE", { "PURE", "CLASSIC", "FAST" } };
    OptoSelector osSel { "OVERSAMPLING", { "OFF", "2x", "4x" } };
    OptoSelector limitSel { "", { "COMP", "LIMIT" } };
    OptoSelector skinSel { "", { "CLARO", "INVERT", "AZUL", "BORDO", "NARANJA", "JADE" } };
    OptoVU vu;

    using SA = juce::AudioProcessorValueTreeState::SliderAttachment;
    juce::OwnedArray<SA> attachments;

    int lastPresetStamp = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (OptoEditor)
};
