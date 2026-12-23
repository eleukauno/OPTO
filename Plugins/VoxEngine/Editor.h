#pragma once
#include "Processor.h"
#include "Brain.h"
#include "HustleKit.h"
#include "ZFLook.h"

// =====================================================================================
//  ZF - VOX ENGINE - interfaz (lienzo 1600 x 984): negro y carbon, acero cepillado, luz marfil
// =====================================================================================
namespace vxe
{
    inline const juce::Colour bg { 0xff050505 }, ivory { 0xfff3ebdc }, text { 0xffe9e5dd }, dim { 0xff8e8a84 }, line { 0xff2c2c2c };
    using R = juce::Rectangle<float>;

    inline void glow (juce::Graphics& g, R r, float corner, float a = 1.0f)
    {
        for (int i = 3; i >= 1; --i) { g.setColour (ivory.withAlpha (0.05f * a * (4 - i))); g.drawRoundedRectangle (r.expanded ((float) i * 2.0f), corner + i * 2.0f, 2.0f); }
        g.setColour (ivory.withAlpha (0.9f * a)); g.drawRoundedRectangle (r, corner, 1.5f);
    }
    inline void panel (juce::Graphics& g, R r, float corner = 10.0f, bool lit = false)
    {
        g.setColour (juce::Colours::black); g.fillRoundedRectangle (r.expanded (2), corner + 2);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff171717), r.getX(), r.getY(), juce::Colour (0xff080808), r.getX(), r.getBottom(), false));
        g.fillRoundedRectangle (r, corner);
        // acero cepillado sutil
        juce::Random rr ((juce::int64) (r.getX() * 13 + r.getY()));
        for (int i = 0; i < (int) (r.getHeight() / 2); ++i) { g.setColour (juce::Colours::white.withAlpha (0.006f + rr.nextFloat() * 0.01f)); g.drawHorizontalLine ((int) (r.getY() + i * 2), r.getX() + corner, r.getRight() - corner); }
        g.setColour (juce::Colour (0xff3a3a3a)); g.drawRoundedRectangle (r.reduced (0.5f), corner, 1.2f);
        g.setColour (juce::Colours::white.withAlpha (0.07f)); g.drawLine (r.getX() + corner, r.getY() + 1.5f, r.getRight() - corner, r.getY() + 1.5f, 1.0f);
        if (lit) glow (g, r.reduced (0.5f), corner, 0.35f);
    }
    inline void button (juce::Graphics& g, R r, const juce::String& t, bool on, bool hover, float fh = 15.0f)
    {
        g.setGradientFill (juce::ColourGradient (juce::Colour (on ? 0xff2a2a2a : 0xff121212), r.getX(), r.getY(), juce::Colour (0xff060606), r.getX(), r.getBottom(), false));
        g.fillRoundedRectangle (r, 6);
        if (on) glow (g, r, 6, 1.0f); else { g.setColour (juce::Colour (hover ? 0xff5a5a5a : 0xff3a3a3a)); g.drawRoundedRectangle (r, 6, 1.2f); }
        g.setColour (on || hover ? juce::Colours::white : text); g.setFont (zfc::serif (fh, false, 0.04f)); g.drawText (t, r, juce::Justification::centred);
    }
    inline void power (juce::Graphics& g, R r, bool on)
    {
        const auto c = r.getCentre(); const float rad = r.getHeight() * 0.36f;
        juce::Path p; p.addCentredArc (c.x, c.y, rad, rad, 0, 0.6f, juce::MathConstants<float>::twoPi - 0.6f, true);
        if (on) { g.setColour (ivory.withAlpha (0.25f)); g.strokePath (p, juce::PathStrokeType (6.0f)); }
        g.setColour (on ? ivory : dim.darker (0.5f)); g.strokePath (p, juce::PathStrokeType (2.4f));
        g.drawLine (c.x, c.y - rad - 3, c.x, c.y - rad * 0.15f, 2.4f);
    }

    class Look : public juce::LookAndFeel_V4
    {
    public:
        Look()
        {
            setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff0c0c0c)); setColour (juce::PopupMenu::textColourId, text);
            setColour (juce::PopupMenu::highlightedBackgroundColourId, juce::Colour (0xff333333)); setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
            setColour (juce::TextEditor::backgroundColourId, juce::Colours::transparentBlack); setColour (juce::TextEditor::textColourId, text);
            setColour (juce::TextEditor::outlineColourId, juce::Colours::transparentBlack); setColour (juce::TextEditor::focusedOutlineColourId, juce::Colours::transparentBlack);
            setColour (juce::CaretComponent::caretColourId, ivory); setColour (juce::TextEditor::highlightColourId, juce::Colour (0xff444444));
            setColour (juce::TooltipWindow::backgroundColourId, juce::Colour (0xff111111)); setColour (juce::TooltipWindow::textColourId, text);
        }
        juce::Font getPopupMenuFont() override { return zfc::serif (17.0f, false); }
        void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& s) override
        {
            auto b = R ((float) x, (float) y, (float) w, (float) h);
            const float Rr = juce::jmin (b.getWidth(), b.getHeight()) * 0.5f - 3.0f;
            const auto c = b.getCentre();
            const float ang = a0 + pos * (a1 - a0);
            const bool big = s.getProperties().getWithDefault ("big", false);
            auto pt = [c] (float a, float r) { return juce::Point<float> (c.x + r * std::sin (a), c.y - r * std::cos (a)); };
            // marcas
            const int nt = big ? 13 : 0;
            for (int i = 0; i < nt; ++i)
            {
                const float a = a0 + (a1 - a0) * (float) i / (float) (nt - 1);
                const bool lit = a <= ang + 0.001f;
                g.setColour (lit ? ivory.withAlpha (0.85f) : juce::Colour (0xff555555));
                g.drawLine ({ pt (a, Rr * 0.92f), pt (a, Rr * (i % 3 == 0 ? 1.04f : 1.0f)) }, i % 3 == 0 ? 2.0f : 1.3f);
            }
            // arco luminoso
            if (big)
            {
                const bool bip = s.getProperties().getWithDefault ("bipolar", false);
                const float from = bip ? (a0 + a1) * 0.5f : a0;
                juce::Path arc; arc.addCentredArc (c.x, c.y, Rr * 0.82f, Rr * 0.82f, 0, juce::jmin (from, ang), juce::jmax (from, ang), true);
                g.setColour (ivory.withAlpha (0.12f)); g.strokePath (arc, juce::PathStrokeType (11.0f));
                g.setColour (ivory.withAlpha (0.25f)); g.strokePath (arc, juce::PathStrokeType (6.0f));
                g.setColour (juce::Colours::white); g.strokePath (arc, juce::PathStrokeType (2.6f));
            }
            // cuerpo de metal
            const float kr = big ? Rr * 0.68f : Rr * 0.9f;
            g.setColour (juce::Colours::black.withAlpha (0.8f)); g.fillEllipse (c.x - kr - 3, c.y - kr, kr * 2 + 6, kr * 2 + 6);
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xff4a4a4a), c.x, c.y - kr, juce::Colour (0xff0a0a0a), c.x, c.y + kr, false));
            g.fillEllipse (c.x - kr, c.y - kr, kr * 2, kr * 2);
            const float ir = kr * 0.86f;
            juce::ColourGradient cg (juce::Colour (0xffd8d6d2), c.x - ir * 0.5f, c.y - ir * 0.7f, juce::Colour (0xff1c1c1c), c.x + ir * 0.6f, c.y + ir * 0.8f, true);
            cg.addColour (0.45, juce::Colour (0xff6a6a6a));
            g.setGradientFill (cg); g.fillEllipse (c.x - ir, c.y - ir, ir * 2, ir * 2);
            // brillo radial (metal girado)
            for (int i = 0; i < 24; ++i)
            {
                const float a = i * juce::MathConstants<float>::twoPi / 24.0f;
                g.setColour (juce::Colours::white.withAlpha (i % 2 == 0 ? 0.05f : 0.02f));
                juce::Path wedge; wedge.addPieSegment (c.x - ir, c.y - ir, ir * 2, ir * 2, a, a + 0.13f, 0.0f); g.fillPath (wedge);
            }
            g.setColour (juce::Colours::black.withAlpha (0.7f)); g.drawEllipse (c.x - ir, c.y - ir, ir * 2, ir * 2, 1.0f);
            g.setColour (juce::Colours::white); g.drawLine ({ pt (ang, ir * 0.35f), pt (ang, ir * 0.95f) }, big ? 3.0f : 2.0f);
            // marca del asistente: punto marfil donde lo dejo la IA
            const float ai = s.getProperties().getWithDefault ("ai", -1.0f);
            if (ai >= 0.0f)
            {
                const float aa = a0 + ai * (a1 - a0);
                const auto p = pt (aa, big ? Rr * 1.12f : kr + 5.0f);
                g.setColour (ivory.withAlpha (0.3f)); g.fillEllipse (p.x - 5, p.y - 5, 10, 10);
                g.setColour (ivory); g.fillEllipse (p.x - 2.5f, p.y - 2.5f, 5, 5);
            }
        }
        void drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float, float, juce::Slider::SliderStyle, juce::Slider&) override
        {
            auto b = R ((float) x, (float) y, (float) w, (float) h);
            auto tr = R (b.getX() + 6, b.getCentreY() - 4, b.getWidth() - 12, 8);
            g.setColour (juce::Colour (0xff050505)); g.fillRoundedRectangle (tr, 4); g.setColour (juce::Colour (0xff3c3c3c)); g.drawRoundedRectangle (tr, 4, 1.0f);
            g.setColour (ivory.withAlpha (0.7f)); g.fillRoundedRectangle (tr.withRight (pos).reduced (1.5f), 3);
            g.setColour (ivory.withAlpha (0.3f)); g.fillEllipse (pos - 13, b.getCentreY() - 13, 26, 26);
            g.setGradientFill (juce::ColourGradient (juce::Colours::white, pos, b.getCentreY() - 9, juce::Colour (0xff8a8a8a), pos, b.getCentreY() + 9, false));
            g.fillEllipse (pos - 9, b.getCentreY() - 9, 18, 18);
        }
    };

    struct Knob : public juce::Component
    {
        juce::Slider slider { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::NoTextBox };
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
        juce::RangedAudioParameter* param = nullptr; juce::String label, id; bool big = false;
        Knob() { slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true); addAndMakeVisible (slider); slider.onValueChange = [this] { repaint(); }; slider.addMouseListener (this, false); }
        void bind (juce::AudioProcessorValueTreeState& st, const juce::String& pid, const juce::String& lab, bool isBig = false, bool bip = false)
        {
            att.reset(); id = pid; param = st.getParameter (pid); label = lab; big = isBig;
            slider.getProperties().set ("big", isBig); slider.getProperties().set ("bipolar", bip);
            att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (st, pid, slider);
            slider.setDoubleClickReturnValue (true, param->convertFrom0to1 (param->getDefaultValue()));
            slider.setTooltip (param->getName (40));
            resized(); repaint();
        }
        void mouseEnter (const juce::MouseEvent&) override { repaint(); }
        void mouseExit (const juce::MouseEvent&) override { repaint(); }
        void resized() override
        {
            auto r = getLocalBounds();
            r.removeFromBottom (big ? 30 : 22);
            const int sz = juce::jmin (r.getWidth(), r.getHeight());
            slider.setBounds (r.withSizeKeepingCentre (sz, sz));
        }
        void paint (juce::Graphics& g) override
        {
            if (param == nullptr) return;
            auto t = getLocalBounds().toFloat().removeFromBottom (big ? 30.0f : 22.0f);
            const bool hot = slider.isMouseOverOrDragging();
            if (big) { g.setColour (juce::Colours::white); g.setFont (zfc::serif (21.0f, false)); g.drawText (param->getCurrentValueAsText(), t, juce::Justification::centred); }
            else { g.setColour (hot ? juce::Colours::white : text); g.setFont (zfc::serif (14.5f, false, 0.04f)); g.drawText (hot ? param->getCurrentValueAsText() : label, t, juce::Justification::centred); }
        }
    };
}

class VoxEngineEditor : public hk::ScaledEditor, private juce::Timer
{
public:
    using R = juce::Rectangle<float>;
    explicit VoxEngineEditor (VoxEngineProcessor& p) : hk::ScaledEditor (p, 1600, 984), proc (p), wave (p), eqView (p)
    {
        setLookAndFeel (&look);
        auto& st = proc.apvts;
        auto k = [this, &st] (vxe::Knob& kn, const char* id, const char* lab, bool big = false, bool bip = false)
        { kn.bind (st, id, lab, big, bip); kn.slider.setLookAndFeel (&look); content.addAndMakeVisible (kn); knobs.add (&kn); };
        // modulos
        k (bigK[0], "cThr", "", true);   k (cK[0], "cMakeup", "MAKEUP"); k (cK[1], "cRatio", "RATIO"); k (cK[2], "cAtk", "ATTACK"); k (cK[3], "cRel", "RELEASE");
        k (bigK[1], "eTilt", "", true, true); k (eK[0], "eLow", "LOW"); k (eK[1], "eMid", "MID"); k (eK[2], "eHigh", "HIGH");
        k (bigK[2], "nAmt", "", true);   k (nK[0], "nPres", "PRESENCE"); k (nK[1], "nClar", "CLARITY"); k (nK[2], "nAir", "AIR"); k (nK[3], "nDet", "DETAIL");
        k (bigK[3], "mMix", "", true);   k (mK[0], "mWidth", "WIDTH"); k (mK[1], "mDepth", "DEPTH"); k (mK[2], "mOctMix", "OCTAVE");
        k (bigK[4], "sAmt", "", true);   for (auto& kk : sK) { kk.slider.setLookAndFeel (&look); content.addAndMakeVisible (kk); knobs.add (&kk); }
        k (bigK[5], "gDrive", "", true); k (gK[0], "gSat", "SAT"); k (gK[1], "gLimit", "LIMIT");
        k (inK, "inGain", "", true, true); k (outK, "outGain", "", true, true);
        inK.big = outK.big = false; inK.label = outK.label = {};
        mix = std::make_unique<juce::Slider> (juce::Slider::LinearHorizontal, juce::Slider::NoTextBox);
        mix->setLookAndFeel (&look); content.addAndMakeVisible (*mix);
        mixAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (st, "gMix", *mix);
        bindSpace();
        // power de cada modulo
        const char* pw[6] = { "cOn", "eOn", "nOn", "mOn", "sOn", "gOn" };
        for (int m = 0; m < 6; ++m)
        {
            const juce::String id = pw[m];
            powerB[m].onClick = [this, id] { toggle (id); };
            powerB[m].draw = [this, id] (juce::Graphics& g, R r, bool, bool)
            {
                const bool o = proc.on (id);
                vxe::power (g, r.removeFromLeft (r.getHeight()), o);
                g.setColour (o ? vxe::ivory : vxe::dim); g.setFont (zfc::serif (15.0f, false)); g.drawText (o ? "ON" : "OFF", r.withTrimmedLeft (6), juce::Justification::centredLeft);
            };
            content.addAndMakeVisible (powerB[m]);
            advB[m].onClick = [this, m] { openAdv (adv == m ? -1 : m); };
            advB[m].draw = [this, m] (juce::Graphics& g, R r, bool h, bool)
            {
                g.setColour (adv == m ? vxe::ivory : (h ? juce::Colours::white : vxe::dim));
                for (int i = 0; i < 3; ++i) g.fillEllipse (r.getCentreX() - 9 + i * 7.0f, r.getCentreY() - 2, 4, 4);
            };
            advB[m].setTooltip ("Ajustes avanzados");
            content.addAndMakeVisible (advB[m]);
        }
        // multiply y space: botones de modo
        const char* mm[3] = { "CHORUS", "DOUBLE", "PITCH" };
        for (int i = 0; i < 3; ++i)
        {
            modeB[i].onClick = [this, i] { proc.setParam ("mMode", (float) i); repaintAll(); };
            modeB[i].draw = [this, i, mm] (juce::Graphics& g, R r, bool h, bool) { vxe::button (g, r.reduced (1), mm[i], proc.idx ("mMode") == i, h, 13.5f); };
            content.addAndMakeVisible (modeB[i]);
        }
        for (int i = 0; i < 2; ++i)
        {
            spaceB[i].onClick = [this, i]
            {
                const auto pos = spaceB[i].getMouseXYRelative();
                const char* id = i == 0 ? "rOn" : "dOn";
                if (pos.x > spaceB[i].getWidth() - 22) toggle (id);             // la luz: on / off
                else { spacePage = i; if (! proc.on (id)) proc.setParam (id, 1.0f); bindSpace(); repaintAll(); }
            };
            spaceB[i].draw = [this, i] (juce::Graphics& g, R r, bool h, bool)
            {
                vxe::button (g, r.reduced (1), i == 0 ? "REVERB" : "DELAY", spacePage == i, h, 13.5f);
                const bool o = proc.on (i == 0 ? "rOn" : "dOn");
                const auto c = juce::Point<float> (r.getRight() - 12, r.getCentreY());
                g.setColour (o ? vxe::ivory : juce::Colour (0xff444444)); g.fillEllipse (c.x - 3.5f, c.y - 3.5f, 7, 7);
                if (o) { g.setColour (vxe::ivory.withAlpha (0.3f)); g.fillEllipse (c.x - 7, c.y - 7, 14, 14); }
            };
            spaceB[i].setTooltip ("Clic: editar. Clic en la luz: encender / apagar");
            content.addAndMakeVisible (spaceB[i]);
        }
        // asistente
        prompt.setLookAndFeel (&look); prompt.setFont (zfc::serif (22.0f, false)); prompt.setTextToShowWhenEmpty ("What vocal sound are you looking for?", vxe::dim);
        prompt.setText (proc.lastPrompt, false); prompt.setIndents (54, 12); prompt.onReturnKey = [this] { generate(); };
        prompt.setJustification (juce::Justification::centredLeft);
        content.addAndMakeVisible (prompt);
        genB.onClick = [this] { generate(); };
        genB.draw = [this] (juce::Graphics& g, R r, bool h, bool)
        {
            g.setGradientFill (juce::ColourGradient (juce::Colour (h ? 0xff3a3a3a : 0xff262626), r.getX(), r.getY(), juce::Colour (0xff0a0a0a), r.getX(), r.getBottom(), false));
            g.fillRoundedRectangle (r.reduced (2), 9);
            vxe::glow (g, r.reduced (2), 9, busy ? 0.5f + 0.5f * std::sin ((float) juce::Time::getMillisecondCounter() * 0.01f) : 1.0f);
            sparkle (g, juce::Point<float> (r.getX() + 46, r.getCentreY()), 13);
            g.setColour (juce::Colours::white); g.setFont (zfc::serif (24.0f, false, 0.04f));
            g.drawText (busy ? "ANALYZING..." : "GENERATE", r.withTrimmedLeft (78), juce::Justification::centredLeft);
        };
        content.addAndMakeVisible (genB);
        const char* in[3] = { "SUBTLE", "BALANCED", "AGGRESSIVE" };
        for (int i = 0; i < 3; ++i)
        {
            intB[i].onClick = [this, i] { proc.setParam ("intensity", (float) i); repaintAll(); };
            intB[i].draw = [this, i, in] (juce::Graphics& g, R r, bool h, bool) { vxe::button (g, r.reduced (1), in[i], proc.idx ("intensity") == i, h, 15.0f); };
            content.addAndMakeVisible (intB[i]);
        }
        refB.onClick = [this] { addReference(); };
        refB.draw = [this] (juce::Graphics& g, R r, bool h, bool)
        {
            vxe::button (g, r.reduced (1), "", ref.ref, h);
            g.setColour (h || ref.ref ? juce::Colours::white : vxe::text);
            auto ic = R (r.getX() + 14, r.getCentreY() - 8, 16, 16);
            g.drawRoundedRectangle (ic.removeFromLeft (10).translated (0, 3).withHeight (8), 4, 1.6f); g.drawRoundedRectangle (R (r.getX() + 22, r.getCentreY() - 5, 10, 8), 4, 1.6f);
            g.setFont (zfc::serif (15.0f, false)); g.drawFittedText (ref.ref ? refName.toUpperCase() : "ADD AUDIO", r.withTrimmedLeft (40).withTrimmedRight (8).toNearestInt(), juce::Justification::centredLeft, 1);
        };
        refB.setTooltip ("Cargar una cancion o voz de referencia: el asistente lleva el balance tonal hacia ella");
        content.addAndMakeVisible (refB);
        // presets
        auto ib = [this] (hk::Btn& b, std::function<void()> f, std::function<void (juce::Graphics&, R, bool)> d, const juce::String& tip)
        { b.onClick = std::move (f); b.draw = [d] (juce::Graphics& g, R r, bool h, bool) { d (g, r, h); }; b.setTooltip (tip); content.addAndMakeVisible (b); };
        ib (prevB, [this] { step (-1); }, [] (juce::Graphics& g, R r, bool h) { vxe::button (g, r.reduced (1), "", false, h); tri (g, r, false, h); }, "Preset anterior");
        ib (nameB, [this] { presetMenu(); }, [this] (juce::Graphics& g, R r, bool h)
        {
            vxe::button (g, r.reduced (1), "", false, h);
            g.setColour (juce::Colours::white); g.setFont (zfc::serif (21.0f, false));
            g.drawText (proc.currentName + (modified ? " *" : ""), r, juce::Justification::centred);
            juce::Path p; const float x = r.getRight() - 30, y = r.getCentreY(); p.addTriangle (x - 8, y - 4, x + 8, y - 4, x, y + 5); g.setColour (vxe::text); g.fillPath (p);
        }, "Elegir preset");
        ib (saveB, [this] { savePreset (proc.currentName); }, [] (juce::Graphics& g, R r, bool h) { vxe::button (g, r.reduced (1), "", false, h); g.setColour (h ? juce::Colours::white : vxe::text); hk::icon::save (g, r.reduced (19, 12)); }, "Guardar preset");
        ib (delB, [this] { deletePreset(); }, [] (juce::Graphics& g, R r, bool h) { vxe::button (g, r.reduced (1), "", false, h); g.setColour (h ? juce::Colours::white : vxe::text); trash (g, r.reduced (19, 11)); }, "Borrar preset de usuario");
        ib (aB, [this] { if (proc.abSlot != 0) { proc.switchAB(); afterLoad(); } }, [this] (juce::Graphics& g, R r, bool h) { vxe::button (g, r.reduced (1), "A", proc.abSlot == 0, h, 19.0f); }, "Comparar A / B");
        ib (bB, [this] { if (proc.abSlot != 1) { proc.switchAB(); afterLoad(); } }, [this] (juce::Graphics& g, R r, bool h) { vxe::button (g, r.reduced (1), "B", proc.abSlot == 1, h, 19.0f); }, "Comparar A / B");
        ib (undoB, [this] { proc.undo.undo(); afterLoad (false); }, [] (juce::Graphics& g, R r, bool h) { vxe::button (g, r.reduced (1), "", false, h); arrow (g, r, false, h); }, "Deshacer");
        ib (redoB, [this] { proc.undo.redo(); afterLoad (false); }, [] (juce::Graphics& g, R r, bool h) { vxe::button (g, r.reduced (1), "", false, h); arrow (g, r, true, h); }, "Rehacer");
        ib (undoT, [this] { proc.undo.undo(); afterLoad (false); }, [] (juce::Graphics& g, R r, bool h) { vxe::button (g, r.reduced (1), "", false, h); arrow (g, r, false, h); }, "Deshacer");
        ib (redoT, [this] { proc.undo.redo(); afterLoad (false); }, [] (juce::Graphics& g, R r, bool h) { vxe::button (g, r.reduced (1), "", false, h); arrow (g, r, true, h); }, "Rehacer");
        ib (gearB, [this] { settingsMenu(); }, [] (juce::Graphics& g, R r, bool h) { g.setColour (h ? juce::Colours::white : vxe::text); hk::icon::gear (g, r.reduced (8)); }, "Presets: renombrar, duplicar, exportar, importar");
        ib (reportB, [this] { showReport = ! showReport; reportTime = juce::Time::getMillisecondCounter(); repaintAll(); }, [this] (juce::Graphics& g, R r, bool h)
        { if (proc.lastReport.isEmpty()) return; vxe::button (g, r.reduced (1), showReport ? "HIDE AI REPORT" : "AI REPORT", showReport, h, 13.0f); }, "Ver que hizo el asistente");
        // avanzados (una fila de perillas sobre la fila de modulos)
        for (auto& kk : advK) { kk.slider.setLookAndFeel (&look); content.addChildComponent (kk); knobs.add (&kk); }
        for (int i = 0; i < 4; ++i) { advChoice[i].onClick = [this, i] { advChoiceClick (i); }; content.addChildComponent (advChoice[i]); }
        content.addAndMakeVisible (wave); content.addAndMakeVisible (eqView);
        tooltip = std::make_unique<juce::TooltipWindow> (this, 600);
        snapshot();
        finishSetup();
        startTimerHz (30);
    }
    ~VoxEngineEditor() override
    {
        for (auto* kk : knobs) kk->slider.setLookAndFeel (nullptr);
        mix->setLookAndFeel (nullptr); prompt.setLookAndFeel (nullptr);
        setLookAndFeel (nullptr);
    }

    static void tri (juce::Graphics& g, R r, bool right, bool h)
    { juce::Path p; const auto c = r.getCentre(); if (right) p.addTriangle (c.x - 6, c.y - 8, c.x - 6, c.y + 8, c.x + 7, c.y); else p.addTriangle (c.x + 6, c.y - 8, c.x + 6, c.y + 8, c.x - 7, c.y); g.setColour (h ? juce::Colours::white : vxe::text); g.fillPath (p); }
    static void arrow (juce::Graphics& g, R r, bool redo, bool h)
    {
        const auto c = r.getCentre(); juce::Path p;
        p.addCentredArc (c.x, c.y + 2, 9, 8, 0, redo ? -2.2f : 2.2f, redo ? 1.2f : -1.2f, true);
        g.setColour (h ? juce::Colours::white : vxe::text); g.strokePath (p, juce::PathStrokeType (2.0f));
        const float ax = redo ? c.x + 8 : c.x - 8; juce::Path hd; hd.addTriangle (ax - 4, c.y - 7, ax + 4, c.y - 7, ax, c.y - 1); g.fillPath (hd);
    }
    static void trash (juce::Graphics& g, R r)
    {
        g.drawLine (r.getX(), r.getY() + 3, r.getRight(), r.getY() + 3, 1.8f);
        g.drawRoundedRectangle (R (r.getX() + 3, r.getY() + 6, r.getWidth() - 6, r.getHeight() - 6), 2, 1.8f);
        g.drawLine (r.getCentreX() - 3, r.getY(), r.getCentreX() + 3, r.getY(), 1.8f);
        for (int i = -1; i <= 1; ++i) g.drawLine (r.getCentreX() + i * 4.0f, r.getY() + 9, r.getCentreX() + i * 4.0f, r.getBottom() - 3, 1.4f);
    }
    static void sparkle (juce::Graphics& g, juce::Point<float> c, float s)
    {
        auto star = [&g] (juce::Point<float> p, float r)
        {
            juce::Path st; st.startNewSubPath (p.x, p.y - r); st.quadraticTo (p.x, p.y, p.x + r, p.y); st.quadraticTo (p.x, p.y, p.x, p.y + r); st.quadraticTo (p.x, p.y, p.x - r, p.y); st.quadraticTo (p.x, p.y, p.x, p.y - r); st.closeSubPath();
            g.setColour (vxe::ivory.withAlpha (0.25f)); g.fillEllipse (p.x - r * 0.8f, p.y - r * 0.8f, r * 1.6f, r * 1.6f);
            g.setColour (juce::Colours::white); g.fillPath (st);
        };
        star (c, s); star (c + juce::Point<float> (s * 0.9f, -s * 0.8f), s * 0.45f);
    }

    // ------------------------------------------------------------------ dibujo
    static R modRect (int m) { const float xs[6] = { 12, 287, 559, 817, 1078, 1342 }, ws[6] = { 264, 261, 247, 251, 255, 246 }; return R (xs[m], 302, ws[m], 438); }
    void paintContent (juce::Graphics& g) override
    {
        using namespace vxe;
        g.fillAll (bg);
        // cabecera
        g.setColour (juce::Colours::white);
        { juce::Graphics::ScopedSaveState ss (g); g.addTransform (juce::AffineTransform::shear (-0.22f, 0).translated (10, 0)); g.setFont (zfc::serif (62.0f, true)); g.drawText ("ZF", R (50, 8, 140, 76), juce::Justification::centredLeft); }
        sparkle (g, { 158, 22 }, 9);
        auto flare = [&g] (float x0, float x1, float y)
        {
            g.setGradientFill (juce::ColourGradient (juce::Colours::transparentWhite, x0, y, juce::Colours::transparentWhite, x1, y, false));
            juce::ColourGradient cg (juce::Colours::transparentWhite, x0, y, juce::Colours::transparentWhite, x1, y, false); cg.addColour (0.5, juce::Colours::white.withAlpha (0.8f));
            g.setGradientFill (cg); g.fillRect (x0, y - 0.8f, x1 - x0, 1.6f);
            g.setColour (juce::Colours::white.withAlpha (0.4f)); g.fillEllipse ((x0 + x1) * 0.5f - 6, y - 6, 12, 12); g.setColour (juce::Colours::white); g.fillEllipse ((x0 + x1) * 0.5f - 2.5f, y - 2.5f, 5, 5);
        };
        flare (330, 620, 38); flare (980, 1270, 38);
        g.setColour (juce::Colours::white); g.setFont (zfc::serif (58.0f, false, 0.02f)); g.drawText ("VOX ENGINE", R (540, 0, 520, 64), juce::Justification::centred);
        g.setFont (zfc::serif (15.0f, false, 0.55f)); g.drawText ("VOCAL PROCESSOR", R (560, 56, 480, 24), juce::Justification::centred);
        g.setColour (dim); g.setFont (zfc::serif (14.0f, false)); g.drawText ("v1.0.0", R (1500, 6, 80, 18), juce::Justification::centredRight);
        // asistente
        panel (g, R (28, 92, 1544, 130), 14);
        auto wf = R (58, 118, 80, 66);
        for (int i = 0; i < 26; ++i) { const float hh = (0.25f + 0.75f * std::pow (std::sin (i * 0.37f + 0.4f), 2.0f)) * std::exp (-std::pow ((i - 13) / 7.0f, 2.0f)) * wf.getHeight(); g.setColour (juce::Colours::white.withAlpha (0.9f)); g.fillRect (wf.getX() + i * 3.0f, wf.getCentreY() - hh * 0.5f, 1.6f, hh); }
        g.setColour (juce::Colour (0xff444444)); g.drawLine (160, 112, 160, 186, 1.2f);
        g.setColour (juce::Colours::white); g.setFont (zfc::serif (30.0f, false, 0.02f)); g.drawText ("AI VOCAL ASSISTANT", R (180, 112, 340, 40), juce::Justification::centredLeft);
        g.setColour (text); g.setFont (zfc::serif (12.0f, false, 0.3f)); g.drawText ("INTELLIGENT VOCAL PROCESSING", R (180, 152, 350, 22), juce::Justification::centredLeft);
        auto pr = R (538, 110, 746, 50);
        g.setColour (juce::Colour (0xff070707)); g.fillRoundedRectangle (pr, 9); g.setColour (juce::Colour (0xff4a4a4a)); g.drawRoundedRectangle (pr, 9, 1.4f);
        sparkle (g, { 570, 135 }, 11);
        g.setColour (text); g.setFont (zfc::serif (15.0f, false, 0.06f));
        g.drawText ("INTENSITY:", R (536, 180, 100, 30), juce::Justification::centredLeft);
        g.setColour (juce::Colour (0xff3a3a3a)); g.drawLine (1107, 182, 1107, 208, 1.2f);
        g.setColour (text); g.drawText ("USE REFERENCE:", R (1150, 180, 150, 30), juce::Justification::centredRight);
        // barra de presets
        g.setColour (juce::Colour (0xff3a3a3a)); g.drawLine (1094, 250, 1094, 280, 1.2f);
        // modulos
        const char* names[6] = { "COMPRESS", "EQ", "ENHANCE", "MULTIPLY", "SPACE", "GAIN" };
        const char* pw[6] = { "cOn", "eOn", "nOn", "mOn", "sOn", "gOn" };
        for (int m = 0; m < 6; ++m)
        {
            auto r = modRect (m);
            panel (g, r, 12, proc.on (pw[m]));
            g.setColour (proc.on (pw[m]) ? juce::Colours::white : dim); g.setFont (zfc::serif (26.0f, false, 0.03f)); g.drawText (names[m], R (r.getX(), r.getY() + 50, r.getWidth(), 34), juce::Justification::centred);
            if (aiTouched (m)) { g.setColour (ivory.withAlpha (0.85f)); g.setFont (zfc::serif (11.0f, true, 0.2f)); g.drawText ("AI", R (r.getX() + 16, r.getY() + 16, 30, 18), juce::Justification::centredLeft); }
        }
        // medidor de reduccion en COMPRESS
        {
            const float gr = juce::jlimit (0.0f, 24.0f, grDisp);
            auto bar = R (modRect (0).getRight() - 22, 410, 6, 100);
            g.setColour (juce::Colour (0xff0a0a0a)); g.fillRoundedRectangle (bar, 3);
            g.setColour (ivory.withAlpha (0.85f)); g.fillRoundedRectangle (bar.withHeight (bar.getHeight() * gr / 24.0f), 3);
            g.setColour (dim); g.setFont (zfc::serif (11.0f, false)); g.drawText ("GR", bar.translated (-6, 104).withWidth (18).withHeight (14), juce::Justification::centred);
        }
        // ENHANCE: actividad del de-esser y del ruido
        {
            auto r = modRect (2);
            g.setColour (dim); g.setFont (zfc::serif (11.5f, false));
            g.drawText ("DE-ESS " + juce::String (dessDisp, 1) + " dB", R (r.getX() + 14, r.getBottom() - 22, r.getWidth() - 28, 16), juce::Justification::centredLeft);
        }
        // GAIN: reduccion del limitador
        {
            auto r = modRect (5);
            g.setColour (dim); g.setFont (zfc::serif (11.5f, false));
            g.drawText ("LIMIT " + juce::String (limDisp, 1) + " dB", R (r.getX() + 14, r.getBottom() - 22, r.getWidth() - 28, 16), juce::Justification::centredLeft);
            g.setColour (text); g.setFont (zfc::serif (14.5f, false, 0.04f)); g.drawText ("DRY / WET", R (r.getX(), 688, r.getWidth(), 22), juce::Justification::centred);
        }
        // abajo
        panel (g, R (12, 757, 245, 192), 12); panel (g, R (268, 757, 1062, 192), 12); panel (g, R (1340, 757, 248, 192), 12);
        g.setColour (juce::Colours::white); g.setFont (zfc::serif (26.0f, false)); g.drawText ("IN", R (70, 770, 70, 30), juce::Justification::centred); g.drawText ("OUT", R (1460, 770, 80, 30), juce::Justification::centred);
        ledMeter (g, R (218, 778, 22, 152), inDisp, false); ledMeter (g, R (1358, 778, 22, 152), outDisp, true);
        g.setColour (text); g.setFont (zfc::serif (13.0f, false));
        g.drawText (juce::String (proc.val ("inGain"), 1) + " dB", R (40, 915, 120, 20), juce::Justification::centred);
        g.drawText (juce::String (proc.val ("outGain"), 1) + " dB", R (1440, 915, 120, 20), juce::Justification::centred);
    }
    void ledMeter (juce::Graphics& g, R r, float db, bool labelsLeft)
    {
        const float marks[7] = { 0, -6, -12, -18, -24, -30, -36 };
        g.setFont (zfc::serif (13.0f, false));
        for (int i = 0; i < 7; ++i)
        {
            const float y = r.getY() + i * r.getHeight() / 6.0f;
            g.setColour (vxe::text); g.drawText (juce::String ((int) marks[i]), labelsLeft ? R (r.getRight() + 4, y - 7, 34, 14) : R (r.getX() - 40, y - 7, 34, 14), labelsLeft ? juce::Justification::centredLeft : juce::Justification::centredRight);
        }
        const int nL = 24;
        for (int i = 0; i < nL; ++i)
        {
            const float v = -36.0f + 36.0f * (float) (nL - 1 - i) / (float) (nL - 1);
            auto cell = R (r.getX(), r.getY() + i * r.getHeight() / nL + 1, r.getWidth(), r.getHeight() / nL - 2.5f);
            const bool lit = db >= v;
            g.setColour (lit ? vxe::ivory : juce::Colour (0xff2a2a2a)); g.fillRect (cell);
            if (lit) { g.setColour (vxe::ivory.withAlpha (0.2f)); g.fillRect (cell.expanded (2, 1)); }
        }
    }
    void paintOverContent (juce::Graphics& g) override
    {
        if (adv >= 0)
        {
            auto r = advRect();
            g.setColour (juce::Colours::black.withAlpha (0.92f)); g.fillRoundedRectangle (r, 12);
            vxe::glow (g, r, 12, 0.8f);
            const char* names[6] = { "COMPRESS", "EQ", "ENHANCE", "MULTIPLY", "SPACE", "GAIN" };
            g.setColour (juce::Colours::white); g.setFont (zfc::serif (24.0f, false, 0.03f));
            g.drawText (juce::String (names[adv]) + "  /  ADVANCED", R (r.getX() + 24, r.getY() + 14, 420, 30), juce::Justification::centredLeft);
            g.setColour (vxe::dim); g.setFont (zfc::serif (14.0f, false));
            g.drawText ("clic en los tres puntos para cerrar", R (r.getRight() - 330, r.getY() + 14, 300, 30), juce::Justification::centredRight);
        }
        if (showReport && proc.lastReport.isNotEmpty())
        {
            auto r = R (300, 772, 1000, 162);
            g.setColour (juce::Colours::black.withAlpha (0.86f)); g.fillRoundedRectangle (r, 10);
            g.setColour (vxe::ivory.withAlpha (0.6f)); g.drawRoundedRectangle (r, 10, 1.2f);
            g.setColour (vxe::text); g.setFont (zfc::serif (15.5f, false));
            g.drawFittedText (proc.lastReport, r.reduced (18, 12).toNearestInt(), juce::Justification::topLeft, 9);
        }
    }

    // ------------------------------------------------------------------ layout
    void layoutContent() override
    {
        for (int m = 0; m < 6; ++m)
        {
            auto r = modRect (m);
            powerB[m].setBounds (R (r.getCentreX() - 36, r.getY() + 12, 80, 30).toNearestInt());
            advB[m].setBounds (R (r.getRight() - 44, r.getY() + 12, 34, 30).toNearestInt());
            bigK[m].setBounds (R (r.getCentreX() - 70, r.getY() + 88, 140, 162).toNearestInt());
        }
        auto row = [] (vxe::Knob* ks, int n, R r, float y, float h = 68)
        { const float w = r.getWidth() / (float) n; for (int i = 0; i < n; ++i) ks[i].setBounds (R (r.getX() + w * i + (w - 76) * 0.5f, y, 76, h).toNearestInt()); };
        // COMPRESS 2x2
        { auto r = modRect (0).reduced (20, 0); cK[0].setBounds (R (r.getX() + 12, 558, 76, 68).toNearestInt()); cK[1].setBounds (R (r.getRight() - 88, 558, 76, 68).toNearestInt());
          cK[2].setBounds (R (r.getX() + 12, 642, 76, 68).toNearestInt()); cK[3].setBounds (R (r.getRight() - 88, 642, 76, 68).toNearestInt()); }
        row (eK, 3, modRect (1).reduced (12, 0), 558);
        eqView.setBounds (R (modRect (1).getX() + 16, 636, modRect (1).getWidth() - 32, 86).toNearestInt());
        { auto r = modRect (2).reduced (20, 0); nK[0].setBounds (R (r.getX() + 6, 558, 84, 68).toNearestInt()); nK[1].setBounds (R (r.getRight() - 90, 558, 84, 68).toNearestInt());
          nK[2].setBounds (R (r.getX() + 6, 642, 84, 68).toNearestInt()); nK[3].setBounds (R (r.getRight() - 90, 642, 84, 68).toNearestInt()); }
        { auto r = modRect (3); for (int i = 0; i < 3; ++i) modeB[i].setBounds (R (r.getX() + 12 + i * (r.getWidth() - 24) / 3.0f, 566, (r.getWidth() - 24) / 3.0f, 36).toNearestInt()); }
        row (mK, 3, modRect (3).reduced (10, 0), 628, 76);
        { auto r = modRect (4); for (int i = 0; i < 2; ++i) spaceB[i].setBounds (R (r.getX() + 28 + i * (r.getWidth() - 56) / 2.0f, 566, (r.getWidth() - 56) / 2.0f, 36).toNearestInt()); }
        row (sK, 3, modRect (4).reduced (10, 0), 628, 76);
        { auto r = modRect (5); gK[0].setBounds (R (r.getX() + 30, 558, 80, 68).toNearestInt()); gK[1].setBounds (R (r.getRight() - 110, 558, 80, 68).toNearestInt());
          mix->setBounds (R (r.getX() + 26, 644, r.getWidth() - 52, 40).toNearestInt()); }
        inK.setBounds (40, 800, 130, 110); outK.setBounds (1430, 800, 130, 110);
        wave.setBounds (282, 770, 1034, 166);
        reportB.setBounds (1150, 776, 160, 30);
        // asistente
        prompt.setBounds (540, 112, 742, 46);
        genB.setBounds (1311, 106, 238, 60);
        const float ix[3] = { 643, 765, 906 }, iw[3] = { 106, 126, 141 };
        for (int i = 0; i < 3; ++i) intB[i].setBounds (R (ix[i], 178, iw[i], 34).toNearestInt());
        refB.setBounds (1311, 178, 144, 34);
        // presets
        prevB.setBounds (118, 243, 64, 44); nameB.setBounds (188, 243, 660, 44); saveB.setBounds (909, 243, 66, 44); delB.setBounds (975, 243, 66, 44);
        aB.setBounds (1153, 246, 72, 40); bB.setBounds (1225, 246, 72, 40); undoB.setBounds (1375, 243, 60, 44); redoB.setBounds (1435, 243, 60, 44);
        undoT.setBounds (1362, 22, 54, 42); redoT.setBounds (1416, 22, 54, 42); gearB.setBounds (1502, 26, 44, 44);
        // avanzados
        for (auto& kk : advK) kk.setVisible (false);
        for (auto& b : advChoice) b.setVisible (false);
        if (adv >= 0)
        {
            const auto ids = advParams (adv);
            auto r = advRect();
            int n = (int) ids.size(); float x = r.getX() + 40;
            for (int i = 0; i < n; ++i) { advK[i].setVisible (true); advK[i].setBounds (R (x + i * 120.0f, r.getY() + 64, 100, 92).toNearestInt()); }
            const auto ch = advChoices (adv);
            for (int i = 0; i < (int) ch.size(); ++i) { advChoice[i].setVisible (true); advChoice[i].setBounds (R (x + n * 120.0f + 20 + i * 170.0f, r.getY() + 88, 160, 40).toNearestInt()); }
            for (int m = 0; m < 6; ++m) advB[m].toFront (false);
        }
    }

private:
    // ------------------------------------------------------------------ visor de onda y EQ
    struct Wave : public juce::Component
    {
        VoxEngineProcessor& p; std::array<float, VoxEngineProcessor::scopeN> buf {};
        explicit Wave (VoxEngineProcessor& pp) : p (pp) { setInterceptsMouseClicks (false, false); }
        void push() { const int w = p.scopeW.load(); for (int i = 0; i < VoxEngineProcessor::scopeN; ++i) buf[(size_t) i] = p.scope[(size_t) ((w + i) % VoxEngineProcessor::scopeN)]; repaint(); }
        void paint (juce::Graphics& g) override
        {
            auto a = getLocalBounds().toFloat().reduced (10, 14);
            const int bars = 340; const float bw = a.getWidth() / bars;
            float pk = 0.05f; for (auto v : buf) pk = juce::jmax (pk, std::abs (v));
            const float norm = 0.95f / juce::jmax (0.2f, pk);
            for (int b = 0; b < bars; ++b)
            {
                float m = 0; const int i0 = b * VoxEngineProcessor::scopeN / bars, i1 = (b + 1) * VoxEngineProcessor::scopeN / bars;
                for (int i = i0; i < i1; ++i) m = juce::jmax (m, std::abs (buf[(size_t) i]));
                const float fade = std::pow (std::sin (juce::MathConstants<float>::pi * (b + 0.5f) / bars), 0.6f);
                const float hh = juce::jlimit (0.008f, 1.0f, m * norm) * a.getHeight() * 0.5f * fade;
                const float x = a.getX() + b * bw;
                g.setColour (vxe::ivory.withAlpha (0.12f * fade)); g.fillRect (x - 1, a.getCentreY() - hh - 2, bw + 2, hh * 2 + 4);
                g.setColour (juce::Colours::white.withAlpha (0.35f + 0.65f * fade)); g.fillRect (x, a.getCentreY() - hh, juce::jmax (1.0f, bw * 0.55f), hh * 2);
            }
            g.setColour (vxe::ivory.withAlpha (0.35f)); g.drawHorizontalLine ((int) a.getCentreY(), a.getX(), a.getRight());
        }
    };
    struct EqView : public juce::Component
    {
        VoxEngineProcessor& p; juce::dsp::FFT fft { VoxEngineProcessor::fftOrder }; std::array<float, VoxEngineProcessor::fftN * 2> f {}; std::array<float, 64> spec {};
        explicit EqView (VoxEngineProcessor& pp) : p (pp) { setInterceptsMouseClicks (false, false); }
        float xOf (float hz, float w) const { return w * std::log (hz / 20.0f) / std::log (1000.0f); }
        void push()
        {
            const int N = VoxEngineProcessor::fftN, w = p.fftW.load();
            for (int i = 0; i < N; ++i) f[(size_t) i] = p.fftFifo[(size_t) ((w + i) % N)] * (0.5f - 0.5f * std::cos (6.2831853f * i / N));
            std::fill (f.begin() + N, f.end(), 0.0f);
            fft.performFrequencyOnlyForwardTransform (f.data());
            for (int b = 0; b < 64; ++b)
            {
                const float lo = 20.0f * std::pow (1000.0f, b / 64.0f), hi = 20.0f * std::pow (1000.0f, (b + 1) / 64.0f);
                float m = 0; for (int k = juce::jmax (1, (int) (lo * N / p.sampleRate())); k <= juce::jmin (N / 2 - 1, (int) (hi * N / p.sampleRate())); ++k) m = juce::jmax (m, f[(size_t) k]);
                const float db = juce::Decibels::gainToDecibels (m / (N * 0.25f), -90.0f);
                spec[(size_t) b] = juce::jmax (db, spec[(size_t) b] - 1.5f);
            }
            repaint();
        }
        float curveDb (float hz) const
        {
            auto peak = [] (float f0, float fc, float gDb, float q) { const float x = std::log2 (f0 / fc) * q * 1.6f; return gDb * std::exp (-x * x); };
            auto shelf = [] (float f0, float fc, float gDb, bool high) { const float x = std::log2 (f0 / fc) * 2.2f; const float s = 1.0f / (1.0f + std::exp (high ? -x : x)); return gDb * s; };
            float d = shelf (hz, p.val ("eLowF"), p.val ("eLow"), false) + peak (hz, p.val ("eMidF"), p.val ("eMid"), p.val ("eMidQ")) + shelf (hz, p.val ("eHighF"), p.val ("eHigh"), true);
            d += shelf (hz, 1000.0f, p.val ("eTilt"), true) - shelf (hz, 1000.0f, p.val ("eTilt"), false);
            const float hp = p.val ("eHpf"); if (hz < hp) d -= 12.0f * std::log2 (hp / hz);
            return d;
        }
        void paint (juce::Graphics& g) override
        {
            auto r = getLocalBounds().toFloat();
            g.setColour (juce::Colour (0xff050505)); g.fillRoundedRectangle (r, 5); g.setColour (juce::Colour (0xff333333)); g.drawRoundedRectangle (r, 5, 1.0f);
            g.setColour (juce::Colour (0xff1c1c1c));
            for (int i = 1; i < 8; ++i) g.drawVerticalLine ((int) (r.getX() + r.getWidth() * i / 8.0f), r.getY() + 2, r.getBottom() - 2);
            for (int i = 1; i < 4; ++i) g.drawHorizontalLine ((int) (r.getY() + r.getHeight() * i / 4.0f), r.getX() + 2, r.getRight() - 2);
            // analizador
            juce::Path sp; sp.startNewSubPath (r.getX(), r.getBottom());
            for (int b = 0; b < 64; ++b) sp.lineTo (r.getX() + r.getWidth() * (b + 0.5f) / 64.0f, r.getBottom() - juce::jlimit (0.0f, 1.0f, (spec[(size_t) b] + 80.0f) / 80.0f) * r.getHeight());
            sp.lineTo (r.getRight(), r.getBottom()); sp.closeSubPath();
            g.setColour (juce::Colours::white.withAlpha (0.08f)); g.fillPath (sp);
            // curva
            juce::Path c; const bool on = p.on ("eOn");
            for (int i = 0; i <= 120; ++i)
            {
                const float hz = 20.0f * std::pow (1000.0f, i / 120.0f);
                const float y = r.getCentreY() - juce::jlimit (-1.0f, 1.0f, curveDb (hz) / 15.0f) * r.getHeight() * 0.45f;
                const float x = r.getX() + r.getWidth() * i / 120.0f;
                if (i == 0) c.startNewSubPath (x, y); else c.lineTo (x, y);
            }
            g.setColour (vxe::ivory.withAlpha (on ? 0.25f : 0.1f)); g.strokePath (c, juce::PathStrokeType (5.0f));
            g.setColour (on ? juce::Colours::white : vxe::dim); g.strokePath (c, juce::PathStrokeType (1.8f));
            for (auto hz : { p.val ("eLowF"), p.val ("eMidF"), p.val ("eHighF") })
            {
                const float x = r.getX() + xOf (hz, r.getWidth()), y = r.getCentreY() - juce::jlimit (-1.0f, 1.0f, curveDb (hz) / 15.0f) * r.getHeight() * 0.45f;
                g.setColour (juce::Colour (0xff080808)); g.fillEllipse (x - 5, y - 5, 10, 10); g.setColour (juce::Colours::white); g.drawEllipse (x - 5, y - 5, 10, 10, 1.6f);
            }
        }
    };

    // ------------------------------------------------------------------ avanzados
    R advRect() const { return R (12, 302, 1576, 190); }
    std::vector<std::pair<juce::String, juce::String>> advParams (int m) const
    {
        switch (m)
        {
            case 0: return { { "cKnee", "KNEE" }, { "cMix", "PARALLEL MIX" }, { "cThr", "THRESHOLD" } };
            case 1: return { { "eLowF", "LOW FREQ" }, { "eMidF", "MID FREQ" }, { "eMidQ", "MID Q" }, { "eHighF", "HIGH FREQ" }, { "eHpf", "LOW CUT" }, { "eAuto", "AUTO BALANCE" } };
            case 2: return { { "nDess", "DE-ESSER" }, { "nDessF", "DE-ESS FREQ" }, { "nNoise", "NOISE REDUCT." } };
            case 3: return { { "mOctMix", "OCTAVE MIX" } };
            case 4: return { { "rPre", "PRE-DELAY" }, { "rSize", "REV SIZE" }, { "dTone", "DELAY TONE" } };
            default: return { { "inGain", "INPUT" }, { "outGain", "OUTPUT" } };
        }
    }
    struct Choice { juce::String id, label; };
    std::vector<Choice> advChoices (int m) const
    {
        switch (m)
        {
            case 0: return { { "cAuto", "AUTO GAIN" } };
            case 1: return { { "eMode", "MODE" } };
            case 3: return { { "mOct", "OCTAVE LAYER" } };
            case 4: return { { "rAlgo", "REVERB TYPE" }, { "dMode", "DELAY TYPE" }, { "dTime", "DELAY TIME" } };
            default: return {};
        }
    }
    void openAdv (int m)
    {
        adv = m;
        if (m >= 0)
        {
            const auto ids = advParams (m);
            for (int i = 0; i < (int) ids.size(); ++i)
                advK[i].bind (proc.apvts, ids[(size_t) i].first, ids[(size_t) i].second, false, ids[(size_t) i].first == "inGain" || ids[(size_t) i].first == "outGain");
            const auto ch = advChoices (m);
            for (int i = 0; i < (int) ch.size(); ++i)
            {
                const auto c = ch[(size_t) i];
                advChoice[i].draw = [this, c] (juce::Graphics& g, R r, bool h, bool)
                {
                    auto* prm = proc.apvts.getParameter (c.id);
                    g.setColour (vxe::dim); g.setFont (zfc::serif (12.5f, false, 0.1f)); g.drawText (c.label, r.withY (r.getY() - 24).withHeight (20), juce::Justification::centred);
                    vxe::button (g, r, prm->getCurrentValueAsText().toUpperCase(), true, h, 15.0f);
                };
            }
        }
        layoutContent(); repaintAll();
    }
    void advChoiceClick (int i)
    {
        const auto ch = advChoices (adv); if (i >= (int) ch.size()) return;
        const auto id = ch[(size_t) i].id;
        if (auto* c = dynamic_cast<juce::AudioParameterChoice*> (proc.apvts.getParameter (id))) proc.setParam (id, (float) ((c->getIndex() + 1) % c->choices.size()));
        else toggle (id);
        repaintAll();
    }
    void bindSpace()
    {
        if (spacePage == 0) { sK[0].bind (proc.apvts, "rSize", "SIZE"); sK[1].bind (proc.apvts, "rDecay", "DECAY"); sK[2].bind (proc.apvts, "rMix", "MIX"); }
        else { sK[0].bind (proc.apvts, "dTime", "TIME"); sK[1].bind (proc.apvts, "dFb", "FEEDBACK"); sK[2].bind (proc.apvts, "dMix", "MIX"); }
        markAi();
    }

    // ------------------------------------------------------------------ asistente
    void generate()
    {
        if (busy) return;
        busy = true; genB.repaint();
        const juce::String text = prompt.getText();
        const int intensity = proc.idx ("intensity");
        auto cap = std::make_shared<std::vector<float>> (proc.capture);
        const int wpos = proc.capW.load(), filled = proc.capFilled.load(); const double fs = proc.sampleRate();
        const auto refCopy = ref;
        juce::Component::SafePointer<VoxEngineEditor> safe (this);
        // el analisis y la generacion corren en otro hilo; nunca en el de audio
        juce::Thread::launch ([safe, text, intensity, cap, wpos, filled, fs, refCopy]
        {
            auto an = vxb::analyse (*cap, wpos, filled, fs);
            if (refCopy.ref) { an.ref = true; an.refLow = refCopy.refLow; an.refMud = refCopy.refMud; an.refPres = refCopy.refPres; an.refSib = refCopy.refSib; an.refAir = refCopy.refAir; }
            auto res = std::make_shared<vxb::Result> (vxb::generate (text, intensity, &an));
            juce::MessageManager::callAsync ([safe, res, text] { if (safe != nullptr) safe->applyResult (*res, text); });
        });
    }
    void applyResult (const vxb::Result& r, const juce::String& text)
    {
        proc.undo.beginNewTransaction ("AI generate");
        for (auto& kv : r.p)
            if (auto* prm = proc.apvts.getParameter (kv.first))
            {
                prm->beginChangeGesture(); prm->setValueNotifyingHost (prm->convertTo0to1 (kv.second)); prm->endChangeGesture();
            }
        proc.aiValues.clear();
        for (auto& kv : r.p) proc.aiValues[kv.first] = kv.second;
        proc.lastPrompt = text;
        proc.lastReport = r.report.joinIntoString ("\n");
        proc.currentName = "AI: " + (text.isEmpty() ? r.style : text.substring (0, 40));
        busy = false; showReport = true; reportTime = juce::Time::getMillisecondCounter();
        snapshot(); markAi(); repaintAll();
    }
    void addReference()
    {
        if (ref.ref) { ref = {}; refName.clear(); repaintAll(); return; }   // segundo clic: quita la referencia
        chooser = std::make_unique<juce::FileChooser> ("Audio de referencia", juce::File(), "*.wav;*.mp3;*.aif;*.aiff;*.flac");
        juce::Component::SafePointer<VoxEngineEditor> safe (this);
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [safe] (const juce::FileChooser& fc)
        {
            const auto f = fc.getResult(); if (safe == nullptr || ! f.existsAsFile()) return;
            juce::Thread::launch ([safe, f]
            {
                juce::AudioFormatManager fm; fm.registerBasicFormats();
                std::unique_ptr<juce::AudioFormatReader> rd (fm.createReaderFor (f));
                if (rd == nullptr) return;
                const int n = (int) std::min<long long> ((long long) rd->lengthInSamples, (long long) (rd->sampleRate * 300.0));
                juce::AudioBuffer<float> b ((int) rd->numChannels, n); rd->read (&b, 0, n, 0, true, true);
                std::vector<float> mono ((size_t) n);
                for (int i = 0; i < n; ++i) { float m = 0; for (int c = 0; c < b.getNumChannels(); ++c) m += b.getSample (c, i); mono[(size_t) i] = m / (float) b.getNumChannels(); }
                auto a = vxb::analyse (mono, n, n, rd->sampleRate);
                juce::MessageManager::callAsync ([safe, a, f]
                {
                    if (safe == nullptr || ! a.valid) return;
                    safe->ref.ref = true; safe->ref.refLow = a.low; safe->ref.refMud = a.mud; safe->ref.refPres = a.pres; safe->ref.refSib = a.sib; safe->ref.refAir = a.air;
                    safe->refName = f.getFileNameWithoutExtension(); safe->repaintAll();
                });
            });
        });
    }
    bool aiTouched (int m) const
    {
        static const std::vector<std::vector<const char*>> ids = { { "cThr", "cRatio", "cAtk", "cRel", "cMakeup" }, { "eTilt", "eLow", "eMid", "eHigh" }, { "nAmt", "nPres", "nClar", "nAir", "nDet", "nDess" },
                                                                   { "mMix", "mWidth", "mDepth", "mOctMix" }, { "sAmt", "rSize", "rDecay", "rMix", "dMix" }, { "gDrive", "gSat", "gLimit" } };
        if (proc.aiValues.empty()) return false;
        for (auto* id : ids[(size_t) m]) { auto it = proc.aiValues.find (id); if (it == proc.aiValues.end() || std::abs (it->second - proc.val (id)) > 0.01f * (1.0f + std::abs (it->second))) return false; }
        return true;
    }
    void markAi()
    {
        for (auto* kk : knobs)
        {
            if (kk->param == nullptr) continue;
            auto it = proc.aiValues.find (kk->id);
            kk->slider.getProperties().set ("ai", it == proc.aiValues.end() ? -1.0f : kk->param->convertTo0to1 (it->second));
            kk->slider.repaint();
        }
    }

    // ------------------------------------------------------------------ presets
    void snapshot() { snap.clear(); for (auto* prm : proc.getParameters()) if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (prm)) snap[rp->getParameterID()] = rp->getValue(); modified = false; }
    bool isModified() const
    {
        for (auto* prm : proc.getParameters()) if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (prm))
            { auto it = snap.find (rp->getParameterID()); if (it != snap.end() && std::abs (it->second - rp->getValue()) > 1e-4f) return true; }
        return false;
    }
    void afterLoad (bool resnap = true) { if (resnap) { proc.aiValues.clear(); snapshot(); } bindSpace(); if (adv >= 0) openAdv (adv); markAi(); repaintAll(); }
    void applyPreset (int i) { proc.setCurrentProgram (i); afterLoad(); }
    void step (int d) { const int nP = (int) proc.factory.size(); int c = proc.getCurrentProgram(); c = ((c + d) % nP + nP) % nP; applyPreset (c); }
    void presetMenu()
    {
        juce::PopupMenu m; std::map<juce::String, juce::PopupMenu> cats;
        for (int i = 0; i < (int) proc.factory.size(); ++i) cats[proc.factory[(size_t) i].category].addItem (1 + i, proc.factory[(size_t) i].name, true, proc.currentName == proc.factory[(size_t) i].name);
        m.addSectionHeader ("FACTORY (" + juce::String ((int) proc.factory.size()) + ")");
        for (auto& c : VoxEngineProcessor::categories) m.addSubMenu (c, cats[c]);
        auto users = proc.userPresets();
        if (! users.isEmpty()) { juce::PopupMenu um; for (int i = 0; i < users.size(); ++i) um.addItem (1000 + i, users[i], true, users[i] == proc.currentName); m.addSubMenu ("USER", um); }
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&nameB), [this, users] (int r)
        {
            if (r <= 0) return;
            if (r < 1000) applyPreset (r - 1);
            else if (proc.loadUser (users[r - 1000])) afterLoad();
        });
    }
    void askName (const juce::String& title, const juce::String& def, std::function<void (juce::String)> done)
    {
        auto* w = new juce::AlertWindow (title, "Nombre:", juce::MessageBoxIconType::NoIcon);
        w->addTextEditor ("name", def);
        w->addButton ("OK", 1, juce::KeyPress (juce::KeyPress::returnKey)); w->addButton ("Cancelar", 0);
        w->enterModalState (true, juce::ModalCallbackFunction::create ([w, done] (int r) { if (r == 1 && w->getTextEditorContents ("name").trim().isNotEmpty()) done (w->getTextEditorContents ("name").trim()); }), true);
    }
    void savePreset (const juce::String& def)
    {
        askName ("Guardar preset", def.startsWith ("AI: ") ? def.substring (4) : def, [this] (juce::String nm) { if (proc.saveUser (nm)) { proc.currentName = nm; snapshot(); repaintAll(); } });
    }
    void deletePreset()
    {
        const auto nm = proc.currentName;
        if (! proc.userPresets().contains (nm)) { juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::InfoIcon, "Borrar preset", "Solo se pueden borrar presets de usuario."); return; }
        juce::Component::SafePointer<VoxEngineEditor> safe (this);
        juce::AlertWindow::showOkCancelBox (juce::MessageBoxIconType::WarningIcon, "Borrar preset", "Borrar \"" + nm + "\"? No se puede deshacer.", "Borrar", "Cancelar", nullptr,
            juce::ModalCallbackFunction::create ([safe, nm] (int r) { if (r == 1 && safe != nullptr) { safe->proc.deleteUser (nm); safe->proc.currentName = "Default"; safe->repaintAll(); } }));
    }
    void settingsMenu()
    {
        juce::PopupMenu m;
        const bool isUser = proc.userPresets().contains (proc.currentName);
        m.addItem (1, "Guardar como...");
        m.addItem (2, "Renombrar preset...", isUser);
        m.addItem (3, "Duplicar preset...");
        m.addItem (4, "Exportar preset...");
        m.addItem (5, "Importar preset...");
        m.addItem (6, "Abrir carpeta de presets");
        m.addSeparator();
        m.addItem (7, "Init (valores por defecto)");
        m.addSeparator();
        m.addSectionHeader ("El asistente funciona sin internet: motor local por reglas");
        m.addSectionHeader ("Escucha hasta 12 s de la voz que pasa por el plugin");
        m.showMenuAsync (juce::PopupMenu::Options().withParentComponent (this), [this] (int r)
        {
            const auto cur = proc.currentName;
            if (r == 1) savePreset (cur);
            else if (r == 2) askName ("Renombrar preset", cur, [this, cur] (juce::String nm) { auto f = proc.userDir().getChildFile (cur + ".zfp"); if (f.moveFileTo (proc.userDir().getChildFile (juce::File::createLegalFileName (nm) + ".zfp"))) { proc.currentName = nm; repaintAll(); } });
            else if (r == 3) askName ("Duplicar preset", cur + " copia", [this] (juce::String nm) { if (proc.saveUser (nm)) { proc.currentName = nm; snapshot(); repaintAll(); } });
            else if (r == 4)
            {
                chooser = std::make_unique<juce::FileChooser> ("Exportar preset", juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile (juce::File::createLegalFileName (cur) + ".zfp"), "*.zfp");
                juce::Component::SafePointer<VoxEngineEditor> safe (this);
                chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting, [safe] (const juce::FileChooser& fc)
                { if (safe == nullptr || fc.getResult() == juce::File()) return; if (auto xml = safe->proc.apvts.copyState().createXml()) xml->writeTo (fc.getResult().withFileExtension ("zfp")); });
            }
            else if (r == 5)
            {
                chooser = std::make_unique<juce::FileChooser> ("Importar preset", juce::File(), "*.zfp");
                juce::Component::SafePointer<VoxEngineEditor> safe (this);
                chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [safe] (const juce::FileChooser& fc)
                {
                    if (safe == nullptr || ! fc.getResult().existsAsFile()) return;
                    const auto dest = safe->proc.userDir().getChildFile (fc.getResult().getFileName());
                    fc.getResult().copyFileTo (dest);
                    if (safe->proc.loadUser (dest.getFileNameWithoutExtension())) safe->afterLoad();
                });
            }
            else if (r == 6) proc.userDir().revealToUser();
            else if (r == 7)
            {
                proc.undo.beginNewTransaction ("Init");
                for (auto* prm : proc.getParameters()) if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (prm)) rp->setValueNotifyingHost (rp->getDefaultValue());
                proc.currentName = "Default"; afterLoad();
            }
        });
    }

    void toggle (const juce::String& id) { proc.setParam (id, proc.on (id) ? 0.0f : 1.0f); repaintAll(); }
    void repaintAll() { content.repaint(); for (auto* c : content.getChildren()) c->repaint(); }

    void timerCallback() override
    {
        wave.push(); eqView.push();
        grDisp = juce::jmax (proc.grNow.load(), grDisp * 0.85f);
        dessDisp = juce::jmax (proc.dessNow.load(), dessDisp * 0.9f);
        limDisp = juce::jmin (proc.limNow.load(), limDisp * 0.9f);
        const float iv = proc.mIn.take(), ov = proc.mOut.take();
        inDisp = juce::jmax (iv, inDisp - 1.2f); outDisp = juce::jmax (ov, outDisp - 1.2f);
        content.repaint (juce::Rectangle<int> (12, 400, 270, 140)); content.repaint (juce::Rectangle<int> (12, 757, 250, 192)); content.repaint (juce::Rectangle<int> (1340, 757, 250, 192));
        content.repaint (modRect (2).withTop (710).toNearestInt()); content.repaint (modRect (5).withTop (710).toNearestInt());
        if (busy) genB.repaint();
        if (++tick % 10 == 0)
        {
            const bool mm = isModified();
            if (mm != modified) { modified = mm; nameB.repaint(); }
            if (proc.currentName != lastName) { lastName = proc.currentName; afterLoad (! lastName.startsWith ("AI: ")); }
            for (int m = 0; m < 6; ++m) content.repaint (modRect (m).withHeight (50).toNearestInt());
        }
        if (showReport && juce::Time::getMillisecondCounter() - reportTime > 15000) { showReport = false; repaintAll(); }
    }

    VoxEngineProcessor& proc;
    vxe::Look look;
    vxe::Knob bigK[6], cK[4], eK[3], nK[4], mK[3], sK[3], gK[2], inK, outK, advK[6];
    juce::Array<vxe::Knob*> knobs;
    std::unique_ptr<juce::Slider> mix; std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> mixAtt;
    hk::Btn powerB[6], advB[6], modeB[3], spaceB[2], genB, intB[3], refB, prevB, nameB, saveB, delB, aB, bB, undoB, redoB, undoT, redoT, gearB, reportB, advChoice[4];
    juce::TextEditor prompt;
    Wave wave; EqView eqView;
    std::unique_ptr<juce::TooltipWindow> tooltip; std::unique_ptr<juce::FileChooser> chooser;
    vxb::Analysis ref; juce::String refName;
    std::map<juce::String, float> snap; bool modified = false;
    int adv = -1, spacePage = 0, tick = 0; bool busy = false, showReport = false; juce::uint32 reportTime = 0;
    float grDisp = 0, dessDisp = 0, limDisp = 0, inDisp = -60, outDisp = -60; juce::String lastName;
};
