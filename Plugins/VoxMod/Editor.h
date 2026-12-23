#pragma once
#include "Processor.h"
#include "HustleKit.h"
#include "ZFLook.h"

// =====================================================================================
//  ZF - VOXMOD - interfaz (lienzo 1672 x 941, negro + tipografia blanca + bordo)
// =====================================================================================
namespace vxui
{
    inline const juce::Colour bg { 0xff050505 }, text { 0xfff2f0ee }, dim { 0xff8d8a88 }, line { 0xff2b2b2b },
                              b1 { 0xff720019 }, b2 { 0xff970025 }, b3 { 0xffb51236 }, b4 { 0xffd21e49 };

    inline void panel (juce::Graphics& g, juce::Rectangle<float> r, bool lit = false, float corner = 9.0f)
    {
        g.setColour (juce::Colours::black); g.fillRoundedRectangle (r.expanded (2), corner + 2);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff161616), r.getX(), r.getY(), juce::Colour (0xff080808), r.getX(), r.getBottom(), false));
        g.fillRoundedRectangle (r, corner);
        g.setColour (juce::Colour (0xff3a3a3a)); g.drawRoundedRectangle (r.reduced (0.5f), corner, 1.3f);
        g.setColour (juce::Colours::black.withAlpha (0.8f)); g.drawRoundedRectangle (r.reduced (3.0f), corner - 2, 1.0f);
        if (lit)
        {
            for (int i = 0; i < 4; ++i) { g.setColour (b4.withAlpha (0.09f - i * 0.02f)); g.drawRoundedRectangle (r.expanded ((float) i * 2.0f), corner + i * 2.0f, 2.0f); }
            g.setColour (b4); g.drawRoundedRectangle (r.reduced (0.5f), corner, 1.8f);
        }
        // tornillos
        for (auto p : { r.getTopLeft() + juce::Point<float> (12, 12), r.getTopRight() + juce::Point<float> (-12, 12) })
        {
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xff8a8a8a), p.x - 4, p.y - 4, juce::Colour (0xff1a1a1a), p.x + 4, p.y + 4, false));
            g.fillEllipse (p.x - 5, p.y - 5, 10, 10);
            g.setColour (juce::Colours::black); g.drawLine (p.x - 3, p.y + 2, p.x + 3, p.y - 2, 1.2f);
        }
    }
    inline void screen (juce::Graphics& g, juce::Rectangle<float> r)
    {
        g.setColour (juce::Colour (0xff020202)); g.fillRoundedRectangle (r, 6);
        g.setColour (juce::Colour (0xff262626)); g.drawRoundedRectangle (r.reduced (0.5f), 6, 1.2f);
    }
    inline void led (juce::Graphics& g, juce::Rectangle<float> r, bool on)
    {
        g.setColour (juce::Colour (0xff1c1c1c)); g.fillRoundedRectangle (r, 3);
        g.setColour (juce::Colour (0xff4a4a4a)); g.drawRoundedRectangle (r, 3, 1.0f);
        auto in = r.reduced (r.getWidth() * 0.24f);
        if (on)
        {
            g.setColour (b4.withAlpha (0.35f)); g.fillRoundedRectangle (r.expanded (3), 5);
            g.setColour (b4); g.fillRoundedRectangle (in, 2);
            g.setColour (juce::Colours::white.withAlpha (0.5f)); g.fillRoundedRectangle (in.reduced (in.getWidth() * 0.3f), 1);
        }
        else { g.setColour (juce::Colour (0xff5a5a5a)); g.fillRoundedRectangle (in, 2); }
    }
    inline void title (juce::Graphics& g, const juce::String& s, juce::Rectangle<float> r, float h = 27.0f, juce::Justification j = juce::Justification::centred)
    {
        g.setColour (text); g.setFont (zfc::serif (h, false, 0.02f)); g.drawText (s, r, j);
    }
    inline void italic (juce::Graphics& g, const juce::String& s, juce::Rectangle<float> r, juce::Font f, juce::Justification j)
    {
        juce::Graphics::ScopedSaveState ss (g);
        g.addTransform (juce::AffineTransform::shear (-0.2f, 0.0f).translated (r.getCentreY() * 0.2f, 0.0f));
        g.setFont (f); g.drawText (s, r, j);
    }
    inline void glowPath (juce::Graphics& g, const juce::Path& p, float w = 2.0f)
    {
        g.setColour (b4.withAlpha (0.12f)); g.strokePath (p, juce::PathStrokeType (w * 5));
        g.setColour (b4.withAlpha (0.25f)); g.strokePath (p, juce::PathStrokeType (w * 2.5f));
        g.setColour (b4); g.strokePath (p, juce::PathStrokeType (w));
        g.setColour (juce::Colour (0xffff8aa5).withAlpha (0.6f)); g.strokePath (p, juce::PathStrokeType (w * 0.4f));
    }

    // perillas cromadas con arco bordo
    class Look : public juce::LookAndFeel_V4
    {
    public:
        Look()
        {
            setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff0c0c0c));
            setColour (juce::PopupMenu::textColourId, text);
            setColour (juce::PopupMenu::highlightedBackgroundColourId, b2);
            setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
            setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff0a0a0a));
            setColour (juce::ComboBox::textColourId, text);
            setColour (juce::ComboBox::outlineColourId, juce::Colour (0xff3a3a3a));
            setColour (juce::ComboBox::arrowColourId, b4);
            setColour (juce::TooltipWindow::backgroundColourId, juce::Colour (0xff111111));
            setColour (juce::TooltipWindow::textColourId, text);
        }
        juce::Font getComboBoxFont (juce::ComboBox&) override { return zfc::serif (16.0f, false); }
        juce::Font getPopupMenuFont() override { return zfc::serif (17.0f, false); }
        void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& s) override
        {
            auto b = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h);
            const float R = juce::jmin (b.getWidth(), b.getHeight()) * 0.5f - 3.0f;
            const auto c = b.getCentre();
            const float ang = a0 + pos * (a1 - a0);
            const bool big = s.getProperties().getWithDefault ("big", false);
            auto pt = [c] (float a, float r) { return juce::Point<float> (c.x + r * std::sin (a), c.y - r * std::cos (a)); };
            // marcas
            g.setColour (juce::Colour (0xff9a9a9a));
            const int nt = big ? 11 : 9;
            for (int i = 0; i < nt; ++i)
            {
                const float a = a0 + (a1 - a0) * (float) i / (float) (nt - 1);
                g.drawLine ({ pt (a, R * 0.9f), pt (a, R * 1.0f) }, 1.4f);
            }
            // arco bordo
            const bool bip = s.getProperties().getWithDefault ("bipolar", false);
            const float from = bip ? (a0 + a1) * 0.5f : a0;
            juce::Path arc; arc.addCentredArc (c.x, c.y, R * 0.8f, R * 0.8f, 0, juce::jmin (from, ang), juce::jmax (from, ang), true);
            juce::Path track; track.addCentredArc (c.x, c.y, R * 0.8f, R * 0.8f, 0, a0, a1, true);
            g.setColour (juce::Colour (0xff1e1e1e)); g.strokePath (track, juce::PathStrokeType (big ? 4.0f : 2.5f));
            g.setColour (b4.withAlpha (0.25f)); g.strokePath (arc, juce::PathStrokeType (big ? 9.0f : 6.0f));
            g.setColour (b4); g.strokePath (arc, juce::PathStrokeType (big ? 3.5f : 2.4f));
            // cuerpo cromado
            const float kr = R * 0.66f;
            g.setColour (juce::Colours::black.withAlpha (0.7f)); g.fillEllipse (c.x - kr - 3, c.y - kr - 1, kr * 2 + 6, kr * 2 + 6);
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xff3a3a3a), c.x, c.y - kr, juce::Colour (0xff0d0d0d), c.x, c.y + kr, false));
            g.fillEllipse (c.x - kr, c.y - kr, kr * 2, kr * 2);
            const float ir = kr * 0.82f;
            juce::ColourGradient cg (juce::Colour (0xfff2f2f2), c.x - ir * 0.4f, c.y - ir * 0.6f, juce::Colour (0xff3c3c3c), c.x + ir * 0.5f, c.y + ir * 0.8f, true);
            cg.addColour (0.5, juce::Colour (0xff9c9c9c));
            g.setGradientFill (cg); g.fillEllipse (c.x - ir, c.y - ir, ir * 2, ir * 2);
            // reflejos concentricos
            g.setColour (juce::Colours::white.withAlpha (0.08f));
            for (int i = 1; i < 6; ++i) g.drawEllipse (c.x - ir * i / 6.0f, c.y - ir * i / 6.0f, ir * i / 3.0f, ir * i / 3.0f, 0.8f);
            g.setColour (juce::Colours::black.withAlpha (0.6f)); g.drawEllipse (c.x - ir, c.y - ir, ir * 2, ir * 2, 1.0f);
            g.setColour (juce::Colour (0xff101010)); g.drawLine ({ pt (ang, ir * 0.25f), pt (ang, ir * 0.95f) }, big ? 3.2f : 2.4f);
        }
    };

    // perilla con su nombre debajo (muestra el valor mientras se toca)
    struct VKnob : public juce::Component
    {
        juce::Slider slider { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::NoTextBox };
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
        juce::RangedAudioParameter* param = nullptr; juce::String label; float labelH = 18.0f; bool labelTop = false;
        juce::AudioProcessorValueTreeState* st = nullptr;
        VKnob() { slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.22f, juce::MathConstants<float>::pi * 2.78f, true);
                  slider.onValueChange = [this] { repaint(); }; slider.addMouseListener (this, false); addAndMakeVisible (slider); }
        void bind (juce::AudioProcessorValueTreeState& s, const juce::String& id, const juce::String& lab, bool bip = false)
        {
            att.reset(); st = &s; param = s.getParameter (id); label = lab;
            slider.getProperties().set ("bipolar", bip);
            att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (s, id, slider);
            slider.setDoubleClickReturnValue (true, param->convertFrom0to1 (param->getDefaultValue()));
            slider.setTooltip (param->getName (40));
            repaint();
        }
        void mouseEnter (const juce::MouseEvent&) override { repaint(); }
        void mouseExit (const juce::MouseEvent&) override { repaint(); }
        void resized() override
        {
            auto r = getLocalBounds();
            if (label.isNotEmpty()) { if (labelTop) r.removeFromTop ((int) labelH + 4); else r.removeFromBottom ((int) labelH + 4); }
            slider.setBounds (r.withSizeKeepingCentre (juce::jmin (r.getWidth(), r.getHeight()), juce::jmin (r.getWidth(), r.getHeight())));
        }
        void paint (juce::Graphics& g) override
        {
            if (label.isEmpty() || param == nullptr) return;
            auto r = getLocalBounds().toFloat();
            auto t = labelTop ? r.removeFromTop (labelH + 4) : r.removeFromBottom (labelH + 4);
            const bool hot = slider.isMouseOverOrDragging();
            g.setColour (hot ? b4.brighter (0.4f) : text);
            g.setFont (zfc::serif (labelH, false, 0.02f));
            g.drawText (hot ? param->getCurrentValueAsText() : label, t, juce::Justification::centred);
        }
    };
}

class VoxModEditor : public hk::ScaledEditor, private juce::Timer
{
public:
    using R = juce::Rectangle<float>;
    explicit VoxModEditor (VoxModProcessor& p) : hk::ScaledEditor (p, 1672, 941), proc (p), scopeView (p), seqView (p), modView (p)
    {
        setLookAndFeel (&look);
        auto& st = proc.apvts;
        auto knob = [this, &st] (vxui::VKnob& k, const char* id, const char* lab, bool bip = false, bool big = false)
        {
            k.bind (st, id, lab, bip); k.slider.setLookAndFeel (&look);
            k.slider.getProperties().set ("big", big);
            content.addAndMakeVisible (k);
        };
        // modulos de arriba
        const char* mods[4] = { "ch", "fl", "ph", "en" };
        const char* labs[4][4] = { { "RATE", "DEPTH", "VOICES", "MIX" }, { "RATE", "DEPTH", "FEEDBACK", "MIX" }, { "RATE", "DEPTH", "STAGES", "MIX" }, { "WIDTH", "DETUNE", "VOICES", "MIX" } };
        const char* ids[4][4] = { { "chRate", "chDepth", "chVoices", "chMix" }, { "flRate", "flDepth", "flFb", "flMix" }, { "phRate", "phDepth", "phStages", "phMix" }, { "enWidth", "enDetune", "enVoices", "enMix" } };
        for (int m = 0; m < 4; ++m)
        {
            for (int k = 0; k < 4; ++k) knob (modK[m][k], ids[m][k], labs[m][k], m == 1 && k == 2);
            const juce::String onId = juce::String (mods[m]) + "On";
            modLed[m].onClick = [this, onId] { proc.setParam (onId, proc.on (onId) ? 0.0f : 1.0f); repaintAll(); };
            modLed[m].setTooltip ("Encender / apagar");
            content.addAndMakeVisible (modLed[m]);
        }
        // centro
        knob (vdSize, "vdSize", "SIZE"); knob (vdSpread, "vdSpread", "SPREAD");
        knob (widthK, "width", "", false, true);
        knob (mpL, "mpL", "L", true); knob (mpR, "mpR", "R", true);
        for (auto* b : { &vdLed, &mpLed, &mmLed, &sqLed }) content.addAndMakeVisible (*b);
        vdLed.onClick = [this] { toggle ("vdOn"); }; mpLed.onClick = [this] { toggle ("mpOn"); };
        mmLed.onClick = [this] { toggle ("mmOn"); }; sqLed.onClick = [this] { toggle ("sqOn"); };
        // abajo
        knob (toneK, "tone", "TONE", true); knob (driveK, "drive", "DRIVE"); knob (colorK, "color", "COLOR", true);
        knob (mixK, "mix", "DRY / WET", false, true); knob (outK, "output", "OUTPUT", true);
        for (auto* k : { &toneK, &driveK, &colorK, &mixK, &outK }) k->labelTop = true;
        widthK.label = {};
        // herramientas vocales
        for (int t = 0; t < 7; ++t)
        {
            toolBtn[t].onClick = [this, t] { selectTool (t); };
            toolBtn[t].setTooltip ("Clic en la luz: on/off. Clic en el nombre: editar " + VoxModProcessor::toolNames[t]);
            content.addAndMakeVisible (toolBtn[t]);
        }
        for (int i = 0; i < 4; ++i) { toolK[i].slider.setLookAndFeel (&look); content.addChildComponent (toolK[i]); }
        closeTool.onClick = [this] { editTool = -1; layoutContent(); repaintAll(); };
        content.addChildComponent (closeTool);
        // matriz
        for (int s = 0; s < 7; ++s)
        {
            srcBtn[s].onClick = [this, s] { selSrc = s; bindSource(); repaintAll(); };
            content.addAndMakeVisible (srcBtn[s]);
        }
        for (auto* k : { &mmRate, &mmShape, &mmAmt }) { k->slider.setLookAndFeel (&look); content.addAndMakeVisible (*k); }
        dest.setLookAndFeel (&look);
        content.addAndMakeVisible (dest);
        bindSource();
        // secuenciador
        divPrev.onClick = [this] { stepChoice ("sqDiv", -1); }; divNext.onClick = [this] { stepChoice ("sqDiv", 1); };
        syncBtn.onClick = [this] { toggle ("sqSync"); };
        for (auto* b : { &divPrev, &divNext, &syncBtn }) content.addAndMakeVisible (*b);
        // preset / iconos
        prevB.onClick = [this] { step (-1); }; nextB.onClick = [this] { step (1); };
        presetB.onClick = [this] { presetMenu(); };
        saveB.onClick = [this] { savePreset(); }; favB.onClick = [this] { toggleFav(); }; gearB.onClick = [this] { settingsMenu(); };
        saveB.setTooltip ("Guardar preset"); favB.setTooltip ("Favorito"); gearB.setTooltip ("Opciones");
        for (auto* b : { &prevB, &nextB, &presetB, &saveB, &favB, &gearB }) content.addAndMakeVisible (*b);
        content.addAndMakeVisible (scopeView); content.addAndMakeVisible (seqView); content.addAndMakeVisible (modView);
        setupDraws();
        tooltip = std::make_unique<juce::TooltipWindow> (this, 600);
        finishSetup();
        startTimerHz (30);
    }
    ~VoxModEditor() override
    {
        for (auto* k : allKnobs()) k->slider.setLookAndFeel (nullptr);
        dest.setLookAndFeel (nullptr);
        setLookAndFeel (nullptr);
    }

    // ------------------------------------------------------------------ dibujo
    void paintContent (juce::Graphics& g) override
    {
        using namespace vxui;
        g.fillAll (bg);
        // fondo con textura sutil
        juce::Random rr (3);
        for (int i = 0; i < 900; ++i) { g.setColour (juce::Colours::white.withAlpha (0.012f)); g.fillRect (rr.nextFloat() * 1672, rr.nextFloat() * 941, 1.0f, 1.0f); }
        // header
        auto hdr = R (8, 6, 1656, 92);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff121212), 0, 6, juce::Colour (0xff050505), 0, 98, false)); g.fillRoundedRectangle (hdr, 8);
        g.setColour (line); g.drawRoundedRectangle (hdr, 8, 1.2f);
        g.setColour (text);
        italic (g, "ZF", R (70, 10, 120, 80), zfc::serif (72.0f, true), juce::Justification::centredLeft);
        italic (g, "AUDIO LABS", R (200, 28, 200, 40), zfc::serif (25.0f, false, 0.06f), juce::Justification::centredLeft);
        g.setColour (juce::Colour (0xff4a4a4a)); g.drawLine (400, 18, 400, 86, 1.2f);
        g.setColour (text);
        italic (g, juce::String (juce::CharPointer_UTF8 ("ZF \xe2\x80\x93 VOXMOD")), R (520, 0, 640, 70), zfc::serif (64.0f, true, 0.02f), juce::Justification::centred);
        g.setFont (zfc::serif (17.0f, false, 0.42f)); g.drawText ("VOCAL MODULATION & CREATIVE FX PROCESSOR", R (480, 64, 720, 26), juce::Justification::centred);
        // caja de preset
        auto pb = R (1185, 28, 278, 44);
        g.setColour (juce::Colour (0xff070707)); g.fillRoundedRectangle (pb, 6); g.setColour (juce::Colour (0xff3c3c3c)); g.drawRoundedRectangle (pb, 6, 1.2f);
        for (auto r : { R (1483, 28, 44, 44), R (1545, 28, 44, 44), R (1605, 28, 44, 44) }) { g.setColour (juce::Colour (0xff070707)); g.fillRoundedRectangle (r, 6); g.setColour (juce::Colour (0xff3c3c3c)); g.drawRoundedRectangle (r, 6, 1.2f); }

        // modulos
        const char* names[4] = { "CHORUS", "FLANGER", "PHASER", "ENSEMBLE" };
        const char* onIds[4] = { "chOn", "flOn", "phOn", "enOn" };
        for (int m = 0; m < 4; ++m)
        {
            auto r = modRect (m); const bool lit = proc.on (onIds[m]);
            panel (g, r, lit);
            title (g, names[m], R (r.getX(), r.getY() + 12, r.getWidth(), 34));
            auto scr = R (r.getX() + 22, r.getY() + 52, r.getWidth() - 44, 88);
            screen (g, scr);
            drawModCurve (g, m, scr.reduced (8, 10), lit);
        }
        // herramientas
        panel (g, toolsRect());
        title (g, "VOCAL TOOLS", R (40, 420, 280, 36), 27.0f, juce::Justification::centredLeft);
        // centro
        panel (g, R (363, 437, 859, 155), false, 8);
        auto badge = R (745, 392, 180, 60);
        g.setColour (juce::Colour (0xff111111));
        juce::Path bd; bd.startNewSubPath (badge.getX() + 20, badge.getY()); bd.lineTo (badge.getRight() - 20, badge.getY()); bd.lineTo (badge.getRight(), badge.getCentreY());
        bd.lineTo (badge.getRight() - 20, badge.getBottom()); bd.lineTo (badge.getX() + 20, badge.getBottom()); bd.lineTo (badge.getX(), badge.getCentreY()); bd.closeSubPath();
        g.fillPath (bd); g.setColour (juce::Colour (0xff8a8a8a)); g.strokePath (bd, juce::PathStrokeType (2.0f));
        g.setColour (text); italic (g, "ZF", badge, zfc::serif (44.0f, true), juce::Justification::centred);
        for (int side = 0; side < 2; ++side)
        {
            const float x0 = side == 0 ? 520.0f : 935.0f;
            g.setGradientFill (juce::ColourGradient (b4.withAlpha (0.0f), x0, 420, b4, x0 + 105, 420, false));
            if (side == 1) g.setGradientFill (juce::ColourGradient (b4, x0 + 30, 420, b4.withAlpha (0.0f), x0 + 215, 420, false));
            g.fillRect (x0, 418.0f, 215.0f, 3.0f);
        }
        auto low = R (363, 604, 859, 148);
        panel (g, low, false, 8);
        g.setColour (juce::Colour (0xff333333)); g.drawLine (683, 630, 683, 735, 1.2f); g.drawLine (930, 630, 930, 735, 1.2f);
        title (g, "VOX DIMENSION", R (440, 610, 220, 30), 22.0f, juce::Justification::centredLeft);
        title (g, "MICRO PITCH", R (1015, 610, 180, 30), 22.0f, juce::Justification::centredLeft);
        // pestana STEREO WIDTH
        auto tab = R (700, 584, 216, 34);
        g.setColour (juce::Colour (0xff0d0d0d)); g.fillRoundedRectangle (tab, 6); g.setColour (juce::Colour (0xff3a3a3a)); g.drawRoundedRectangle (tab, 6, 1.2f);
        title (g, "STEREO WIDTH", tab, 21.0f);
        g.setColour (text); g.setFont (zfc::serif (20.0f, false)); g.drawText (juce::String ((int) proc.val ("width")) + " %", R (745, 722, 120, 28), juce::Justification::centred);
        // matriz
        panel (g, R (1252, 412, 406, 340), proc.on ("mmOn"));
        title (g, "MODULATION MATRIX", R (1308, 422, 330, 34), 25.0f, juce::Justification::centredLeft);
        // abajo
        auto bot = R (14, 772, 1644, 150);
        panel (g, bot);
        title (g, "MOTION SEQUENCER", R (76, 780, 300, 34), 25.0f, juce::Justification::centredLeft);
        g.setColour (juce::Colour (0xff333333));
        for (float x : { 683.0f, 1198.0f, 1436.0f }) g.drawLine (x, 795, x, 905, 1.2f);
        auto dv = R (528, 824, 118, 36);
        g.setColour (juce::Colour (0xff070707)); g.fillRoundedRectangle (dv, 5); g.setColour (juce::Colour (0xff3a3a3a)); g.drawRoundedRectangle (dv, 5, 1.2f);
        g.setColour (text); g.setFont (zfc::serif (20.0f, false));
        g.drawText (proc.apvts.getParameter ("sqDiv")->getCurrentValueAsText(), dv, juce::Justification::centred);
    }

    void drawModCurve (juce::Graphics& g, int m, R r, bool lit)
    {
        const float ph = proc.lfoPhaseView[(size_t) m].load() * juce::MathConstants<float>::twoPi;
        const char* depthId[4] = { "chDepth", "flDepth", "phDepth", "enDetune" };
        const float depth = 0.3f + 0.7f * proc.val (depthId[m]) * 0.01f;
        int lines = m == 0 ? juce::jlimit (1, 6, (int) proc.val ("chVoices")) : (m == 3 ? juce::jlimit (2, 8, (int) proc.val ("enVoices")) : (m == 2 ? 2 : 1));
        for (int l = 0; l < lines; ++l)
        {
            juce::Path p;
            for (int i = 0; i <= 80; ++i)
            {
                const float t = (float) i / 80.0f;
                float y;
                if (m == 1) y = std::sin (t * 12.0f + ph * 2.0f) * (0.4f + 0.6f * std::sin (t * 3.14159f));
                else if (m == 2) y = std::sin (t * 6.2832f * 1.5f + ph + l * 3.14159f) * std::sin (t * 3.14159f);
                else y = std::sin (t * 6.2832f * (2.0f + 0.25f * l) + ph + l * 1.1f) * std::sin (t * 3.14159f) * (1.0f - 0.12f * l);
                const juce::Point<float> pt (r.getX() + t * r.getWidth(), r.getCentreY() - y * depth * r.getHeight() * 0.42f);
                if (i == 0) p.startNewSubPath (pt); else p.lineTo (pt);
            }
            if (lit) vxui::glowPath (g, p, l == 0 ? 2.0f : 1.3f);
            else { g.setColour (vxui::b2.withAlpha (0.55f)); g.strokePath (p, juce::PathStrokeType (1.4f)); }
        }
    }

    // ------------------------------------------------------------------ layout
    static R modRect (int m) { const float xs[4] = { 25, 442, 850, 1260 }; return R (xs[m], 122, m == 0 || m == 3 ? 388.0f : 381.0f, 258); }
    static R toolsRect() { return R (18, 412, 315, 340); }
    void layoutContent() override
    {
        for (int m = 0; m < 4; ++m)
        {
            auto r = modRect (m);
            modLed[m].setBounds (R (r.getX() + 30, r.getY() + 17, 28, 26).toNearestInt());
            const float step = (r.getWidth() - 40) / 4.0f;
            for (int k = 0; k < 4; ++k) modK[m][k].setBounds (R (r.getX() + 20 + step * k, r.getY() + 148, step, 104).toNearestInt());
        }
        for (int t = 0; t < 7; ++t) toolBtn[t].setBounds (40, 462 + t * 40, 274, 35);
        vdLed.setBounds (409, 613, 28, 26); mpLed.setBounds (981, 613, 28, 26);
        vdSize.setBounds (418, 642, 90, 104); vdSpread.setBounds (547, 642, 90, 104);
        widthK.setBounds (750, 620, 112, 104);
        mpL.setBounds (975, 642, 90, 104); mpR.setBounds (1097, 642, 90, 104);
        scopeView.setBounds (378, 448, 829, 134);
        // herramienta en edicion: tapa la parte de abajo del visor
        const bool editing = editTool >= 0;
        closeTool.setVisible (editing);
        for (auto& k : toolK) k.setVisible (false);
        if (editing)
        {
            const auto ids = toolParams (editTool);
            const float x0 = 640.0f, w = 120.0f;
            for (int i = 0; i < (int) ids.size(); ++i) { toolK[i].setVisible (true); toolK[i].setBounds (R (x0 + i * w, 470, w - 10, 108).toNearestInt()); }
            closeTool.setBounds (1170, 452, 30, 30);
        }
        // matriz
        mmLed.setBounds (1265, 425, 28, 26);
        for (int s = 0; s < 7; ++s) srcBtn[s].setBounds (1268, 468 + s * 39, 100, 33);
        modView.setBounds (1380, 468, 262, 104);
        dest.setBounds (1380, 578, 262, 28);
        mmRate.setBounds (1378, 615, 84, 116); mmShape.setBounds (1468, 615, 84, 116); mmAmt.setBounds (1558, 615, 84, 116);
        // abajo
        sqLed.setBounds (32, 784, 28, 26);
        seqView.setBounds (38, 822, 474, 86);
        divPrev.setBounds (530, 826, 32, 32); divNext.setBounds (612, 826, 32, 32);
        syncBtn.setBounds (528, 873, 118, 35);
        toneK.setBounds (722, 780, 110, 120); driveK.setBounds (877, 780, 110, 120); colorK.setBounds (1033, 780, 110, 120);
        mixK.setBounds (1255, 778, 130, 136); outK.setBounds (1487, 780, 120, 124);
        // header
        prevB.setBounds (1188, 32, 34, 36); nextB.setBounds (1426, 32, 34, 36); presetB.setBounds (1224, 30, 200, 40);
        saveB.setBounds (1483, 28, 44, 44); favB.setBounds (1545, 28, 44, 44); gearB.setBounds (1605, 28, 44, 44);
    }

private:
    // ------------------------------------------------------------------ visores
    struct ScopeView : public juce::Component
    {
        VoxModProcessor& p; std::array<float, VoxModProcessor::scopeN> buf {}; float lvL = 0, lvR = 0;
        explicit ScopeView (VoxModProcessor& pp) : p (pp) { setInterceptsMouseClicks (false, false); }
        void push()
        {
            const int w = p.scopeW.load();
            for (int i = 0; i < VoxModProcessor::scopeN; ++i) buf[(size_t) i] = p.scope[(size_t) ((w + i) % VoxModProcessor::scopeN)];
            lvL = juce::jmax (lvL * 0.85f, juce::Decibels::decibelsToGain (p.mOutL.take()));
            lvR = juce::jmax (lvR * 0.85f, juce::Decibels::decibelsToGain (p.mOutR.take()));
            repaint();
        }
        void paint (juce::Graphics& g) override
        {
            auto r = getLocalBounds().toFloat();
            vxui::screen (g, r);
            // vumetros de LED a los costados
            auto ledCol = [&] (R col, float lv)
            {
                const int nL = 12; const float hh = col.getHeight() / nL;
                const int lit = (int) std::round (juce::jlimit (0.0f, 1.0f, (juce::Decibels::gainToDecibels (lv, -60.0f) + 60.0f) / 60.0f) * nL);
                for (int i = 0; i < nL; ++i)
                {
                    auto cell = R (col.getX(), col.getBottom() - (i + 1) * hh + 1.5f, col.getWidth(), hh - 3.0f);
                    g.setColour (i < lit ? vxui::b4 : vxui::b1.withAlpha (0.35f)); g.fillRect (cell);
                }
            };
            ledCol (R (r.getX() + 18, r.getY() + 16, 9, r.getHeight() - 32), lvL);
            ledCol (R (r.getRight() - 27, r.getY() + 16, 9, r.getHeight() - 32), lvR);
            // forma de onda espejada
            auto a = r.reduced (60, 14);
            const int bars = 260; const float bw = a.getWidth() / bars;
            float pk = 0.02f; for (auto v : buf) pk = juce::jmax (pk, std::abs (v));
            const float norm = 1.0f / juce::jmax (0.25f, pk);
            for (int b = 0; b < bars; ++b)
            {
                float m = 0; const int i0 = b * VoxModProcessor::scopeN / bars, i1 = (b + 1) * VoxModProcessor::scopeN / bars;
                for (int i = i0; i < i1; ++i) m = juce::jmax (m, std::abs (buf[(size_t) i]));
                const float hgt = juce::jlimit (0.01f, 1.0f, m * norm) * a.getHeight() * 0.5f;
                const float fade = std::sin (juce::MathConstants<float>::pi * (b + 0.5f) / bars);
                const float x = a.getX() + b * bw;
                g.setColour (vxui::b4.withAlpha (0.18f * fade)); g.fillRect (x - 1, a.getCentreY() - hgt - 3, bw + 2, hgt * 2 + 6);
                g.setColour (vxui::b4.withAlpha (0.35f + 0.65f * fade)); g.fillRect (x, a.getCentreY() - hgt, juce::jmax (1.0f, bw * 0.6f), hgt * 2);
            }
            g.setColour (vxui::b3.withAlpha (0.5f)); g.drawHorizontalLine ((int) a.getCentreY(), a.getX(), a.getRight());
        }
    };
    struct SeqView : public juce::Component
    {
        VoxModProcessor& p; int dragIdx = -1;
        explicit SeqView (VoxModProcessor& pp) : p (pp) {}
        void paint (juce::Graphics& g) override
        {
            auto r = getLocalBounds().toFloat();
            vxui::screen (g, r);
            auto a = r.reduced (12, 8); const float bw = a.getWidth() / 16.0f;
            const int now = p.stepNow.load(); const bool on = p.on ("sqOn");
            for (int i = 0; i < 16; ++i)
            {
                const float v = p.val ("st" + juce::String (i));
                auto bar = R (a.getX() + i * bw + 2, a.getBottom() - v * a.getHeight(), bw - 4, v * a.getHeight());
                g.setGradientFill (juce::ColourGradient (vxui::b4, bar.getX(), bar.getY(), vxui::b1, bar.getX(), a.getBottom(), false));
                if (! on) g.setColour (vxui::b1.withAlpha (0.5f));
                g.fillRect (bar);
                if (on && i == now) { g.setColour (juce::Colours::white.withAlpha (0.35f)); g.fillRect (bar); g.setColour (vxui::b4.withAlpha (0.4f)); g.drawRect (bar.expanded (2), 1.5f); }
                g.setColour (juce::Colours::black.withAlpha (0.5f)); g.drawRect (bar, 1.0f);
            }
        }
        void setFrom (const juce::MouseEvent& e)
        {
            auto a = getLocalBounds().toFloat().reduced (12, 8);
            const int i = juce::jlimit (0, 15, (int) ((e.position.x - a.getX()) / (a.getWidth() / 16.0f)));
            const float v = juce::jlimit (0.0f, 1.0f, (a.getBottom() - e.position.y) / a.getHeight());
            if (auto* prm = p.apvts.getParameter ("st" + juce::String (i)))
            {
                if (i != dragIdx) { if (dragIdx >= 0) if (auto* o = p.apvts.getParameter ("st" + juce::String (dragIdx))) o->endChangeGesture(); prm->beginChangeGesture(); dragIdx = i; }
                prm->setValueNotifyingHost (prm->convertTo0to1 (v));
            }
            repaint();
        }
        void mouseDown (const juce::MouseEvent& e) override { setFrom (e); }
        void mouseDrag (const juce::MouseEvent& e) override { setFrom (e); }
        void mouseUp (const juce::MouseEvent&) override { if (dragIdx >= 0) if (auto* o = p.apvts.getParameter ("st" + juce::String (dragIdx))) o->endChangeGesture(); dragIdx = -1; }
    };
    struct ModView : public juce::Component
    {
        VoxModProcessor& p; int src = 0; std::array<float, 120> hist {}; int hw = 0;
        explicit ModView (VoxModProcessor& pp) : p (pp) { setInterceptsMouseClicks (false, false); }
        void push() { hist[(size_t) hw] = p.srcView[(size_t) src].load(); hw = (hw + 1) % (int) hist.size(); repaint(); }
        void paint (juce::Graphics& g) override
        {
            auto r = getLocalBounds().toFloat(); vxui::screen (g, r);
            auto a = r.reduced (10, 12);
            const bool bip = src < 2;
            juce::Path pth;
            for (int i = 0; i < (int) hist.size(); ++i)
            {
                const float v = hist[(size_t) ((hw + i) % (int) hist.size())];
                const float y = bip ? a.getCentreY() - v * a.getHeight() * 0.48f : a.getBottom() - v * a.getHeight();
                const juce::Point<float> pt (a.getX() + a.getWidth() * i / (float) (hist.size() - 1), y);
                if (i == 0) pth.startNewSubPath (pt); else pth.lineTo (pt);
            }
            vxui::glowPath (g, pth, 2.0f);
        }
    };

    // ------------------------------------------------------------------ helpers
    std::vector<std::pair<juce::String, juce::String>> toolParams (int t) const
    {
        switch (t)
        {
            case 0: return { { "dbAmt", "AMOUNT" }, { "dbTime", "TIME" }, { "dbDetune", "DETUNE" } };
            case 1: return { { "hzInt1", "VOICE 1" }, { "hzInt2", "VOICE 2" }, { "hzMix", "MIX" } };
            case 2: return { { "viRate", "RATE" }, { "viDepth", "DEPTH" } };
            case 3: return { { "trRate", "RATE" }, { "trDepth", "DEPTH" }, { "trStereo", "STEREO" } };
            case 4: return { { "rmFreq", "FREQ" }, { "rmMix", "MIX" } };
            case 5: return { { "foShift", "SHIFT" }, { "foMix", "MIX" } };
            default: return { { "roSpeed", "SPEED" }, { "roDepth", "DEPTH" }, { "roMix", "MIX" } };
        }
    }
    void selectTool (int t)
    {
        const auto onId = VoxModProcessor::toolIds[t] + "On";
        const auto pos = toolBtn[t].getMouseXYRelative();
        if (pos.x < 46) { toggle (onId); return; }     // la luz: encender / apagar
        if (! proc.on (onId)) proc.setParam (onId, 1.0f);
        editTool = t;
        const auto ids = toolParams (t);
        for (int i = 0; i < (int) ids.size(); ++i)
            toolK[i].bind (proc.apvts, ids[(size_t) i].first, ids[(size_t) i].second, ids[(size_t) i].first.startsWith ("hzInt") || ids[(size_t) i].first == "foShift");
        layoutContent(); repaintAll();
    }
    void bindSource()
    {
        const auto id = VoxModProcessor::srcIds[selSrc];
        const bool timeSrc = selSrc == 2 || selSrc == 3;
        mmRate.bind (proc.apvts, id + "Rate", selSrc >= 4 ? "-" : (timeSrc ? "TIME" : "RATE"));
        mmShape.bind (proc.apvts, id + "Shape", selSrc == 2 ? "ATTACK" : (selSrc == 3 ? "SENS" : (selSrc >= 4 ? "-" : "SHAPE")));
        mmAmt.bind (proc.apvts, id + "Amt", "AMOUNT", true);
        mmRate.setEnabled (selSrc < 4); mmShape.setEnabled (selSrc < 4);
        mmRate.setAlpha (selSrc < 4 ? 1.0f : 0.35f); mmShape.setAlpha (selSrc < 4 ? 1.0f : 0.35f);
        destAtt.reset(); dest.clear (juce::dontSendNotification);
        dest.addItemList (VoxModProcessor::destNames, 1);
        destAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, id + "Dst", dest);
        dest.setTooltip ("Destino de " + VoxModProcessor::srcNames[selSrc]);
        modView.src = selSrc;
    }
    void toggle (const juce::String& id) { proc.setParam (id, proc.on (id) ? 0.0f : 1.0f); repaintAll(); }
    void stepChoice (const juce::String& id, int d)
    {
        auto* c = dynamic_cast<juce::AudioParameterChoice*> (proc.apvts.getParameter (id));
        if (c == nullptr) return;
        const int nI = c->choices.size(); proc.setParam (id, (float) ((proc.idx (id) + d + nI) % nI)); repaintAll();
    }
    void repaintAll() { content.repaint(); for (auto* c : content.getChildren()) c->repaint(); }
    std::vector<vxui::VKnob*> allKnobs()
    {
        std::vector<vxui::VKnob*> v { &vdSize, &vdSpread, &widthK, &mpL, &mpR, &toneK, &driveK, &colorK, &mixK, &outK, &mmRate, &mmShape, &mmAmt };
        for (auto& row : modK) for (auto& k : row) v.push_back (&k);
        for (auto& k : toolK) v.push_back (&k);
        return v;
    }

    void setupDraws()
    {
        using namespace vxui;
        auto ledDraw = [this] (hk::Btn& b, juce::String id) { b.draw = [this, id] (juce::Graphics& g, R r, bool, bool) { led (g, r.reduced (2), proc.on (id)); }; };
        const char* onIds[4] = { "chOn", "flOn", "phOn", "enOn" };
        for (int m = 0; m < 4; ++m) ledDraw (modLed[m], onIds[m]);
        ledDraw (vdLed, "vdOn"); ledDraw (mpLed, "mpOn"); ledDraw (mmLed, "mmOn"); ledDraw (sqLed, "sqOn");
        for (int t = 0; t < 7; ++t)
            toolBtn[t].draw = [this, t] (juce::Graphics& g, R r, bool h, bool)
            {
                const bool o = proc.on (VoxModProcessor::toolIds[t] + "On"), sel = editTool == t;
                g.setColour (juce::Colour (h ? 0xff141414 : 0xff0a0a0a)); g.fillRoundedRectangle (r.reduced (1), 4);
                g.setColour (sel ? b4 : (o ? b2 : juce::Colour (0xff3a3a3a))); g.drawRoundedRectangle (r.reduced (1), 4, sel ? 2.0f : 1.2f);
                led (g, R (r.getX() + 10, r.getCentreY() - 11, 22, 22), o);
                g.setColour (text); g.setFont (zfc::serif (20.0f, false, 0.02f));
                g.drawText (VoxModProcessor::toolNames[t], r.withTrimmedLeft (58), juce::Justification::centredLeft);
            };
        for (int s = 0; s < 7; ++s)
            srcBtn[s].draw = [this, s] (juce::Graphics& g, R r, bool h, bool)
            {
                const bool sel = selSrc == s; const bool used = proc.idx (VoxModProcessor::srcIds[s] + "Dst") > 0 && std::abs (proc.val (VoxModProcessor::srcIds[s] + "Amt")) > 0.5f;
                g.setColour (juce::Colour (sel ? 0xff1a0a0e : (h ? 0xff141414 : 0xff0a0a0a))); g.fillRoundedRectangle (r.reduced (1), 4);
                g.setColour (sel ? b4 : juce::Colour (0xff3a3a3a)); g.drawRoundedRectangle (r.reduced (1), 4, sel ? 2.0f : 1.2f);
                g.setColour (used ? b4.brighter (0.3f) : text); g.setFont (zfc::serif (16.5f, false));
                g.drawText (VoxModProcessor::srcNames[s], r, juce::Justification::centred);
            };
        auto chevron = [] (hk::Btn& b, bool right)
        {
            b.draw = [right] (juce::Graphics& g, R r, bool h, bool)
            {
                juce::Path p; const auto c = r.getCentre();
                if (right) { p.addTriangle (c.x - 5, c.y - 8, c.x - 5, c.y + 8, c.x + 7, c.y); } else { p.addTriangle (c.x + 5, c.y - 8, c.x + 5, c.y + 8, c.x - 7, c.y); }
                g.setColour (h ? b4 : text); g.fillPath (p);
            };
        };
        chevron (divPrev, false); chevron (divNext, true); chevron (prevB, false); chevron (nextB, true);
        syncBtn.draw = [this] (juce::Graphics& g, R r, bool h, bool)
        {
            g.setColour (juce::Colour (h ? 0xff141414 : 0xff0a0a0a)); g.fillRoundedRectangle (r.reduced (1), 5);
            g.setColour (juce::Colour (0xff3a3a3a)); g.drawRoundedRectangle (r.reduced (1), 5, 1.2f);
            led (g, R (r.getX() + 12, r.getCentreY() - 9, 18, 18), proc.on ("sqSync"));
            g.setColour (text); g.setFont (zfc::serif (19.0f, false)); g.drawText ("SYNC", r.withTrimmedLeft (34), juce::Justification::centred);
        };
        presetB.draw = [this] (juce::Graphics& g, R r, bool h, bool)
        {
            g.setColour (h ? juce::Colours::white : text); g.setFont (zfc::serif (19.0f, false));
            g.drawFittedText (proc.currentName.isEmpty() ? juce::String ("Init") : proc.currentName, r.toNearestInt(), juce::Justification::centred, 1);
        };
        saveB.draw = [] (juce::Graphics& g, R r, bool h, bool) { g.setColour (h ? b4 : text); hk::icon::save (g, r.reduced (11)); };
        favB.draw = [this] (juce::Graphics& g, R r, bool h, bool) { g.setColour (isFav() ? b4 : (h ? b4.brighter (0.2f) : text)); hk::icon::star (g, r.reduced (11), isFav()); };
        gearB.draw = [] (juce::Graphics& g, R r, bool h, bool) { g.setColour (h ? b4 : text); hk::icon::gear (g, r.reduced (11)); };
        closeTool.draw = [this] (juce::Graphics& g, R r, bool h, bool)
        {
            g.setColour (h ? b4 : text); g.drawLine (r.getX() + 8, r.getY() + 8, r.getRight() - 8, r.getBottom() - 8, 2.0f); g.drawLine (r.getRight() - 8, r.getY() + 8, r.getX() + 8, r.getBottom() - 8, 2.0f);
            juce::ignoreUnused (this);
        };
    }

    void paintOverContent (juce::Graphics& g) override
    {
        if (editTool < 0) return;
        using namespace vxui;
        auto r = R (380, 450, 825, 130);
        g.setColour (juce::Colours::black.withAlpha (0.88f)); g.fillRoundedRectangle (r, 6);
        g.setColour (b3); g.drawRoundedRectangle (r, 6, 1.5f);
        title (g, VoxModProcessor::toolNames[editTool], R (400, 462, 230, 40), 30.0f, juce::Justification::centredLeft);
        g.setColour (dim); g.setFont (zfc::serif (15.0f, false));
        const char* hint[7] = { "dos tomas extra abiertas L/R", "dos voces de armonia (semitonos)", "pitch que ondula", "volumen que late / auto pan",
                                "modulacion en anillo (robot)", "mueve formantes sin cambiar la nota", "parlante rotativo (doppler)" };
        g.drawFittedText (hint[editTool], R (400, 505, 230, 60).toNearestInt(), juce::Justification::topLeft, 3);
    }

    void timerCallback() override
    {
        scopeView.push(); modView.push(); seqView.repaint();
        for (int m = 0; m < 4; ++m) content.repaint (modRect (m).toNearestInt());
        for (auto& b : srcBtn) b.repaint();
        if (proc.currentName != lastName) { lastName = proc.currentName; repaintAll(); }
    }

    // ------------------------------------------------------------------ presets
    juce::File favFile() const { return proc.userDir().getChildFile ("favorites.txt"); }
    juce::StringArray favs() const { juce::StringArray s; s.addLines (favFile().loadFileAsString()); s.removeEmptyStrings(); return s; }
    bool isFav() const { return favs().contains (proc.currentName); }
    void toggleFav() { auto f = favs(); if (f.contains (proc.currentName)) f.removeString (proc.currentName); else f.add (proc.currentName); favFile().replaceWithText (f.joinIntoString ("\n")); favB.repaint(); }
    void applyPreset (int i) { proc.setCurrentProgram (i); editTool = -1; layoutContent(); bindSource(); repaintAll(); }
    void step (int d) { const int nP = (int) proc.factory.size(); int c = proc.getCurrentProgram(); c = ((c + d) % nP + nP) % nP; applyPreset (c); }
    void presetMenu()
    {
        juce::PopupMenu m; std::map<juce::String, juce::PopupMenu> cats; juce::StringArray order;
        for (int i = 0; i < (int) proc.factory.size(); ++i)
        {
            const auto& c = proc.factory[(size_t) i].category; if (! order.contains (c)) order.add (c);
            cats[c].addItem (1 + i, proc.factory[(size_t) i].name, true, proc.currentName == proc.factory[(size_t) i].name);
        }
        m.addSectionHeader ("FACTORY (" + juce::String ((int) proc.factory.size()) + ")");
        for (auto& c : order) m.addSubMenu (c, cats[c]);
        auto users = proc.userPresets();
        if (! users.isEmpty()) { juce::PopupMenu um; for (int i = 0; i < users.size(); ++i) um.addItem (1000 + i, users[i]); m.addSubMenu ("User", um); }
        auto f = favs();
        if (! f.isEmpty()) { juce::PopupMenu fm; for (int i = 0; i < f.size(); ++i) fm.addItem (2000 + i, f[i]); m.addSubMenu ("Favoritos", fm); }
        m.addSeparator(); m.addItem (3000, "Guardar preset...");
        m.showMenuAsync (juce::PopupMenu::Options().withParentComponent (this), [this, users, f] (int r)
        {
            if (r <= 0) return;
            if (r < 1000) applyPreset (r - 1);
            else if (r < 2000) { proc.loadUser (users[r - 1000]); bindSource(); repaintAll(); }
            else if (r < 3000)
            {
                for (int i = 0; i < (int) proc.factory.size(); ++i) if (proc.factory[(size_t) i].name == f[r - 2000]) { applyPreset (i); return; }
                proc.loadUser (f[r - 2000]); repaintAll();
            }
            else savePreset();
        });
    }
    void savePreset()
    {
        auto* w = new juce::AlertWindow ("Guardar preset", "Nombre del preset:", juce::MessageBoxIconType::NoIcon);
        w->addTextEditor ("name", proc.currentName);
        w->addButton ("Guardar", 1, juce::KeyPress (juce::KeyPress::returnKey)); w->addButton ("Cancelar", 0);
        w->enterModalState (true, juce::ModalCallbackFunction::create ([this, w] (int r) { if (r == 1) { proc.saveUser (w->getTextEditorContents ("name")); repaintAll(); } }), true);
    }
    void settingsMenu()
    {
        juce::PopupMenu m;
        m.addItem (1, "Init (todo apagado menos chorus)");
        m.addItem (2, "Abrir carpeta de presets de usuario");
        m.addSeparator();
        m.addSectionHeader ("FORMANT agrega ~42 ms de latencia (el DAW la compensa)");
        m.addSectionHeader ("MIDI: velocity y modwheel (CC1) son fuentes de la matriz");
        m.showMenuAsync (juce::PopupMenu::Options().withParentComponent (this), [this] (int r)
        {
            if (r == 1)
            {
                for (auto* prm : proc.getParameters()) if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (prm)) rp->setValueNotifyingHost (rp->getDefaultValue());
                proc.currentName = "Init"; bindSource(); repaintAll();
            }
            else if (r == 2) { auto d = proc.userDir(); d.createDirectory(); d.revealToUser(); }
        });
    }

    VoxModProcessor& proc;
    vxui::Look look;
    vxui::VKnob modK[4][4], vdSize, vdSpread, widthK, mpL, mpR, toneK, driveK, colorK, mixK, outK, mmRate, mmShape, mmAmt, toolK[4];
    hk::Btn modLed[4], vdLed, mpLed, mmLed, sqLed, toolBtn[7], srcBtn[7], closeTool, divPrev, divNext, syncBtn, prevB, nextB, presetB, saveB, favB, gearB;
    juce::ComboBox dest; std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> destAtt;
    ScopeView scopeView; SeqView seqView; ModView modView;
    std::unique_ptr<juce::TooltipWindow> tooltip;
    int editTool = -1, selSrc = 0; juce::String lastName;
};
