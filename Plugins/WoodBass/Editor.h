#pragma once
#include "Processor.h"
#include "HustleKit.h"
#include "ZFLook.h"
#include "WoodBassData.h"

// =====================================================================================
//  ZF - WOODBASS - interfaz (lienzo 1672 x 941): negro onix, grafito, plata y madera de nogal
// =====================================================================================
namespace wbui
{
    inline const juce::Colour bg { 0xff060606 }, text { 0xffe9e6e1 }, dim { 0xff9a958e }, silver { 0xffc9c6c0 }, walnut { 0xff5a3420 }, line { 0xff2e2e2e };

    inline juce::Font sans (float h, bool bold = false, float k = 0.06f) { return zfc::font (h * 1.08f, bold, k); }
    inline void panel (juce::Graphics& g, juce::Rectangle<float> r, float corner = 8.0f)
    {
        g.setColour (juce::Colours::black); g.fillRoundedRectangle (r.expanded (2), corner + 2);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff161616), r.getX(), r.getY(), juce::Colour (0xff0a0a0a), r.getX(), r.getBottom(), false));
        g.fillRoundedRectangle (r, corner);
        g.setColour (juce::Colour (0xff343434)); g.drawRoundedRectangle (r.reduced (0.5f), corner, 1.2f);
        g.setColour (juce::Colours::white.withAlpha (0.04f)); g.drawHorizontalLine ((int) r.getY() + 2, r.getX() + corner, r.getRight() - corner);
    }
    inline void box (juce::Graphics& g, juce::Rectangle<float> r, bool on = false, float corner = 5.0f)
    {
        if (on)
        {
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xff4a4a4a), r.getX(), r.getY(), juce::Colour (0xff1a1a1a), r.getX(), r.getBottom(), false));
            g.fillRoundedRectangle (r, corner);
            g.setColour (silver.withAlpha (0.9f)); g.drawRoundedRectangle (r.reduced (0.6f), corner, 1.4f);
            g.setColour (juce::Colours::white.withAlpha (0.10f)); g.fillRoundedRectangle (r.reduced (2).removeFromTop (r.getHeight() * 0.45f), corner);
        }
        else
        {
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xff141414), r.getX(), r.getY(), juce::Colour (0xff070707), r.getX(), r.getBottom(), false));
            g.fillRoundedRectangle (r, corner);
            g.setColour (juce::Colour (0xff3a3a3a)); g.drawRoundedRectangle (r.reduced (0.6f), corner, 1.1f);
        }
    }
    inline void label (juce::Graphics& g, const juce::String& s, juce::Rectangle<float> r, float h = 17.0f, juce::Justification j = juce::Justification::centred, juce::Colour c = text)
    {
        g.setColour (c); g.setFont (sans (h, false, 0.1f)); g.drawText (s, r, j);
    }
    inline void power (juce::Graphics& g, juce::Rectangle<float> r, bool on)
    {
        const auto c = r.getCentre(); const float rad = r.getWidth() * 0.36f;
        juce::Path p; p.addCentredArc (c.x, c.y, rad, rad, 0, 0.6f, juce::MathConstants<float>::twoPi - 0.6f, true);
        g.setColour (on ? text : dim.darker (0.4f)); g.strokePath (p, juce::PathStrokeType (1.8f));
        g.drawLine (c.x, c.y - rad - 2, c.x, c.y - rad * 0.2f, 1.8f);
    }

    class Look : public juce::LookAndFeel_V4
    {
    public:
        Look()
        {
            setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff0d0d0d));
            setColour (juce::PopupMenu::textColourId, text);
            setColour (juce::PopupMenu::highlightedBackgroundColourId, juce::Colour (0xff3a3a3a));
            setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
            setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff0c0c0c));
            setColour (juce::ComboBox::textColourId, text);
            setColour (juce::ComboBox::outlineColourId, juce::Colour (0xff3a3a3a));
            setColour (juce::ComboBox::arrowColourId, text);
            setColour (juce::TooltipWindow::backgroundColourId, juce::Colour (0xff111111));
            setColour (juce::TooltipWindow::textColourId, text);
        }
        juce::Font getComboBoxFont (juce::ComboBox&) override { return sans (18.0f); }
        juce::Font getPopupMenuFont() override { return sans (17.0f); }
        void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider&) override
        {
            auto b = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h);
            const float R = juce::jmin (b.getWidth(), b.getHeight()) * 0.5f - 2.0f;
            const auto c = b.getCentre();
            const float ang = a0 + pos * (a1 - a0);
            auto pt = [c] (float a, float r) { return juce::Point<float> (c.x + r * std::sin (a), c.y - r * std::cos (a)); };
            // marcas finas
            g.setColour (juce::Colour (0xff6c6a66));
            for (int i = 0; i < 11; ++i) { const float a = a0 + (a1 - a0) * i / 10.0f; g.drawLine ({ pt (a, R * 0.92f), pt (a, R) }, 1.0f); }
            // anillo plateado
            const float rr = R * 0.84f;
            g.setColour (juce::Colours::black.withAlpha (0.8f)); g.fillEllipse (c.x - rr - 2, c.y - rr + 2, rr * 2 + 4, rr * 2 + 4);
            juce::ColourGradient ring (juce::Colour (0xffe6e4e0), c.x - rr, c.y - rr, juce::Colour (0xff2a2a2a), c.x + rr, c.y + rr, false);
            ring.addColour (0.55, juce::Colour (0xff7c7a76));
            g.setGradientFill (ring); g.fillEllipse (c.x - rr, c.y - rr, rr * 2, rr * 2);
            // cuerpo negro moleteado
            const float kr = rr * 0.8f;
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xff2e2e2e), c.x, c.y - kr, juce::Colour (0xff060606), c.x, c.y + kr, false));
            g.fillEllipse (c.x - kr, c.y - kr, kr * 2, kr * 2);
            g.setColour (juce::Colours::white.withAlpha (0.06f));
            for (int i = 0; i < 36; ++i) { const float a = i * juce::MathConstants<float>::twoPi / 36.0f; g.drawLine ({ pt (a, kr * 0.86f), pt (a, kr) }, 1.0f); }
            g.setColour (juce::Colours::white.withAlpha (0.12f)); g.drawEllipse (c.x - kr * 0.7f, c.y - kr * 0.7f, kr * 1.4f, kr * 1.4f, 1.0f);
            g.setColour (juce::Colours::white); g.drawLine ({ pt (ang, kr * 0.15f), pt (ang, kr * 0.92f) }, juce::jmax (2.0f, R * 0.07f));
        }
        void drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float, float, juce::Slider::SliderStyle st, juce::Slider&) override
        {
            auto b = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h);
            if (st == juce::Slider::LinearVertical)
            {
                auto tr = juce::Rectangle<float> (b.getCentreX() - 4, b.getY() + 6, 8, b.getHeight() - 12);
                g.setColour (juce::Colour (0xff050505)); g.fillRoundedRectangle (tr, 3); g.setColour (juce::Colour (0xff3a3a3a)); g.drawRoundedRectangle (tr, 3, 1.0f);
                g.setColour (dim.withAlpha (0.6f));
                for (int i = 0; i <= 8; ++i) { const float yy = tr.getY() + tr.getHeight() * i / 8.0f; g.drawLine (tr.getX() - 14, yy, tr.getX() - 6, yy, 1.0f); g.drawLine (tr.getRight() + 6, yy, tr.getRight() + 14, yy, 1.0f); }
                auto cap = juce::Rectangle<float> (b.getCentreX() - 13, pos - 16, 26, 32);
                g.setColour (juce::Colours::black.withAlpha (0.6f)); g.fillRoundedRectangle (cap.translated (0, 2), 3);
                g.setGradientFill (juce::ColourGradient (juce::Colour (0xfff0eeea), cap.getX(), cap.getY(), juce::Colour (0xff6e6c68), cap.getX(), cap.getBottom(), false));
                g.fillRoundedRectangle (cap, 3);
                g.setColour (juce::Colour (0xff222222)); g.drawLine (cap.getX() + 3, cap.getCentreY(), cap.getRight() - 3, cap.getCentreY(), 1.6f);
            }
            else
            {
                auto tr = juce::Rectangle<float> (b.getX() + 6, b.getCentreY() - 4, b.getWidth() - 12, 8);
                g.setColour (juce::Colour (0xff050505)); g.fillRoundedRectangle (tr, 4); g.setColour (juce::Colour (0xff3a3a3a)); g.drawRoundedRectangle (tr, 4, 1.0f);
                auto cap = juce::Rectangle<float> (pos - 9, b.getCentreY() - 15, 18, 30);
                g.setGradientFill (juce::ColourGradient (juce::Colour (0xfff0eeea), cap.getX(), cap.getY(), juce::Colour (0xff6e6c68), cap.getX(), cap.getBottom(), false));
                g.fillRoundedRectangle (cap, 3);
                g.setColour (juce::Colour (0xff222222)); g.drawLine (cap.getCentreX(), cap.getY() + 4, cap.getCentreX(), cap.getBottom() - 4, 1.6f);
            }
        }
    };

    struct Attached : public juce::Component
    {
        juce::Slider slider;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
        juce::RangedAudioParameter* param = nullptr;
        Attached (juce::AudioProcessorValueTreeState& st, const juce::String& id, juce::Slider::SliderStyle style)
            : slider (style, juce::Slider::NoTextBox), param (st.getParameter (id))
        {
            slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.22f, juce::MathConstants<float>::pi * 2.78f, true);
            addAndMakeVisible (slider);
            att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (st, id, slider);
            slider.setDoubleClickReturnValue (true, param->convertFrom0to1 (param->getDefaultValue()));
            slider.setTooltip (param->getName (40));
        }
        void resized() override { slider.setBounds (getLocalBounds()); }
    };
}

class WoodBassEditor : public hk::ScaledEditor, private juce::Timer
{
public:
    using R = juce::Rectangle<float>;
    explicit WoodBassEditor (WoodBassProcessor& p) : hk::ScaledEditor (p, 1672, 941), proc (p), keys (p), wheels (p)
    {
        setLookAndFeel (&look);
        imgBass = juce::ImageCache::getFromMemory (WoodBassData::wb_bass_jpg, WoodBassData::wb_bass_jpgSize);
        imgScroll = juce::ImageCache::getFromMemory (WoodBassData::wb_scroll_jpg, WoodBassData::wb_scroll_jpgSize);
        imgMic = juce::ImageCache::getFromMemory (WoodBassData::wb_mic_jpg, WoodBassData::wb_mic_jpgSize);
        imgHeader = juce::ImageCache::getFromMemory (WoodBassData::wb_header_jpg, WoodBassData::wb_header_jpgSize);
        auto& st = proc.apvts;
        auto rot = [this, &st] (const char* id) { auto* a = new wbui::Attached (st, id, juce::Slider::RotaryHorizontalVerticalDrag); a->slider.setLookAndFeel (&look); content.addAndMakeVisible (a); ctrls.add (a); return a; };
        for (auto* id : { "body", "wood", "string", "attack", "finger", "round", "release", "human" }) charK.add (rot (id));
        for (auto* id : { "eqLow", "eqMid", "eqHigh", "tapeDrive", "tapeMix", "compThr", "compRatio", "revSize", "revMix", "volume" }) fxK.add (rot (id));
        for (auto* id : { "micClose", "micRoom", "micPickup" })
        { auto* a = new wbui::Attached (st, id, juce::Slider::LinearVertical); a->slider.setLookAndFeel (&look); content.addAndMakeVisible (a); ctrls.add (a); micS.add (a); }
        micPos = new wbui::Attached (st, "micPos", juce::Slider::LinearHorizontal); micPos->slider.setLookAndFeel (&look); content.addAndMakeVisible (micPos); ctrls.add (micPos);
        room.addItemList (WoodBassProcessor::roomNames, 1); room.setLookAndFeel (&look); content.addAndMakeVisible (room);
        roomAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (st, "room", room);

        // botones
        auto btn = [this] (hk::Btn& b, std::function<void()> click, std::function<void (juce::Graphics&, R, bool)> draw, const juce::String& tip = {})
        {
            b.onClick = std::move (click);
            b.draw = [draw] (juce::Graphics& g, R r, bool h, bool) { draw (g, r, h); };
            if (tip.isNotEmpty()) b.setTooltip (tip);
            content.addAndMakeVisible (b);
        };
        btn (instPrev, [this] { stepChoice ("inst", -1); }, [] (juce::Graphics& g, R r, bool h) { chevron (g, r, false, h); });
        btn (instNext, [this] { stepChoice ("inst", 1); }, [] (juce::Graphics& g, R r, bool h) { chevron (g, r, true, h); });
        btn (instName, [this] { instMenu(); }, [this] (juce::Graphics& g, R r, bool h)
        {
            const auto& d = WoodBassProcessor::instruments()[(size_t) proc.idx ("inst")];
            wbui::label (g, juce::String (d.name).toUpperCase(), r.withTrimmedBottom (8), 24.0f, juce::Justification::centred, h ? juce::Colours::white : wbui::text);
            const juce::String tag = proc.userZoneCount() > 0 ? "TUS GRABACIONES (" + juce::String (proc.userZoneCount()) + ")" : (d.cls == wb::REAL ? "GRABACION REAL" : (d.cls == wb::VOICED ? "GRABACION REAL + VOICING" : "PROVISIONAL - FALTAN GRABACIONES"));
            wbui::label (g, tag, r.removeFromBottom (16), 11.5f, juce::Justification::centred, d.cls == wb::PROVISIONAL && proc.userZoneCount() == 0 ? juce::Colour (0xffd9a441) : wbui::dim);
        }, "Clic: elegir entre los 50 bajos");
        for (int a = 0; a < 9; ++a)
            btn (artB[a], [this, a] { proc.setParam ("art", (float) a); repaintAll(); }, [this, a] (juce::Graphics& g, R r, bool h)
            {
                const bool on = proc.idx ("art") == a; wbui::box (g, r.reduced (2), on);
                wbui::label (g, WoodBassProcessor::artNames[a], r, 14.5f, juce::Justification::centred, on ? juce::Colours::white : (h ? juce::Colours::white : wbui::text));
            }, "Articulacion (keyswitch " + juce::MidiMessage::getMidiNoteName (96 + a, true, true, 4) + ")");
        const char* styles[3] = { "NATURAL", "VINTAGE", "DUSTY" };
        for (int s = 0; s < 3; ++s)
            btn (styleB[s], [this, s] { proc.setParam ("style", (float) s); repaintAll(); }, [this, s, styles] (juce::Graphics& g, R r, bool h)
            {
                const bool on = proc.idx ("style") == s; wbui::box (g, r.reduced (2), on);
                wbui::label (g, styles[s], r, 18.0f, juce::Justification::centred, on || h ? juce::Colours::white : wbui::text);
            });
        auto pw = [this, btn] (hk::Btn& b, const char* id) { btn (b, [this, id] { proc.setParam (id, proc.on (id) ? 0.0f : 1.0f); repaintAll(); }, [this, id] (juce::Graphics& g, R r, bool) { wbui::power (g, r, proc.on (id)); }); };
        pw (fxPow, "fxOn"); pw (eqPow, "eqOn"); pw (tapePow, "tapeOn"); pw (compPow, "compOn"); pw (revPow, "revOn");
        // preset
        btn (listB, [this] { presetMenu(); }, [] (juce::Graphics& g, R r, bool h) { g.setColour (h ? juce::Colours::white : wbui::text); for (int i = 0; i < 3; ++i) { g.fillEllipse (r.getX() + 8, r.getY() + 9 + i * 8.0f, 3, 3); g.fillRect (r.getX() + 15, r.getY() + 9.5f + i * 8.0f, r.getWidth() - 22, 2.0f); } });
        btn (prevB, [this] { step (-1); }, [] (juce::Graphics& g, R r, bool h) { chevron (g, r, false, h); });
        btn (nextB, [this] { step (1); }, [] (juce::Graphics& g, R r, bool h) { chevron (g, r, true, h); });
        btn (nameB, [this] { presetMenu(); }, [this] (juce::Graphics& g, R r, bool h) { wbui::label (g, proc.currentName, r, 21.0f, juce::Justification::centred, h ? juce::Colours::white : wbui::text); });
        btn (dropB, [this] { presetMenu(); }, [] (juce::Graphics& g, R r, bool h) { g.setColour (h ? juce::Colours::white : wbui::text); juce::Path p; const auto c = r.getCentre(); p.startNewSubPath (c.x - 9, c.y - 4); p.lineTo (c.x, c.y + 5); p.lineTo (c.x + 9, c.y - 4); g.strokePath (p, juce::PathStrokeType (2.4f)); });
        // iconos de la cabecera (dibujados en la imagen): areas clickeables
        auto hot = [this, btn] (hk::Btn& b, std::function<void()> f, const juce::String& tip) { btn (b, std::move (f), [] (juce::Graphics& g, R r, bool h) { if (h) { g.setColour (juce::Colours::white.withAlpha (0.08f)); g.fillRoundedRectangle (r, 5); } }, tip); };
        hot (undoB, [this] { proc.undo.undo(); repaintAll(); }, "Deshacer");
        hot (redoB, [this] { proc.undo.redo(); repaintAll(); }, "Rehacer");
        hot (abB, [this] { proc.switchAB(); repaintAll(); }, "Comparar A / B");
        hot (saveB, [this] { savePreset(); }, "Guardar preset");
        hot (favB, [this] { toggleFav(); }, "Favorito");
        hot (gearB, [this] { settingsMenu(); }, "Opciones: tus grabaciones, legato, glide, bend");
        content.addAndMakeVisible (keys); content.addAndMakeVisible (wheels);
        tooltip = std::make_unique<juce::TooltipWindow> (this, 600);
        finishSetup();
        startTimerHz (30);
    }
    ~WoodBassEditor() override
    {
        for (auto* c : ctrls) c->slider.setLookAndFeel (nullptr);
        room.setLookAndFeel (nullptr);
        setLookAndFeel (nullptr);
    }

    static void chevron (juce::Graphics& g, R r, bool right, bool h)
    {
        const auto c = r.getCentre(); juce::Path p;
        if (right) p.addTriangle (c.x - 6, c.y - 9, c.x - 6, c.y + 9, c.x + 7, c.y); else p.addTriangle (c.x + 6, c.y - 9, c.x + 6, c.y + 9, c.x - 7, c.y);
        g.setColour (h ? juce::Colours::white : wbui::text); g.fillPath (p);
    }

    void paintContent (juce::Graphics& g) override
    {
        using namespace wbui;
        g.fillAll (bg);
        g.drawImage (imgHeader, R (0, 0, 1672, 84));
        // A | B activo
        g.setColour (juce::Colours::white.withAlpha (0.85f)); g.fillRect (proc.abSlot == 0 ? R (1402, 54, 22, 2) : R (1444, 54, 22, 2));
        // foto del bajo
        g.drawImage (imgBass, R (22, 86, 394, 562));
        g.setGradientFill (juce::ColourGradient (juce::Colours::transparentBlack, 300, 0, bg.withAlpha (0.6f), 416, 0, false)); g.fillRect (R (300, 86, 116, 562));
        // barra de preset
        box (g, R (465, 88, 767, 48), false, 8);
        g.setColour (juce::Colour (0xff2e2e2e)); g.drawLine (535, 94, 535, 130, 1.0f); g.drawLine (1162, 94, 1162, 130, 1.0f);
        // instrumento
        panel (g, R (418, 150, 717, 162));
        label (g, "INSTRUMENT", R (437, 160, 300, 24), 18.0f, juce::Justification::centredLeft);
        box (g, R (436, 190, 435, 57), false, 6);
        g.drawImage (imgScroll, R (892, 156, 226, 98));
        // estilo
        panel (g, R (1155, 150, 495, 162));
        label (g, "PLAYING STYLE", R (1176, 160, 300, 24), 18.0f, juce::Justification::centredLeft);
        box (g, R (1176, 192, 458, 50), false, 7);
        label (g, juce::String ("ART: ") + WoodBassProcessor::artNames[proc.idx ("art")] + "   |   KEYSWITCH C7 - G#7   |   " + (proc.on ("mono") ? "MONO / LEGATO" : "POLY"), R (1176, 256, 458, 40), 13.5f, juce::Justification::centred, dim);
        // caracter
        panel (g, R (418, 323, 597, 322));
        label (g, "INSTRUMENT CHARACTER", R (439, 332, 400, 24), 18.0f, juce::Justification::centredLeft);
        const char* cn[8] = { "BODY", "WOOD", "STRING", "ATTACK", "FINGER", "ROUNDNESS", "RELEASE", "HUMANIZE" };
        for (int i = 0; i < 8; ++i)
        {
            const float cx = 513.0f + (i % 4) * 136.5f, cy = i < 4 ? 428.0f : 565.0f;
            label (g, cn[i], R (cx - 70, cy - 60, 140, 22), 16.0f);
            auto vb = R (cx - 42, cy + 43, 84, 26); box (g, vb, false, 4);
            label (g, juce::String ((int) proc.val (charK[i]->param->getParameterID())) + " %", vb, 16.0f);
        }
        // microfonos
        panel (g, R (1035, 323, 615, 322));
        label (g, "MICROPHONE BLEND", R (1055, 332, 400, 24), 18.0f, juce::Justification::centredLeft);
        const char* mn[3] = { "CLOSE", "ROOM", "PICKUP" };
        for (int i = 0; i < 3; ++i)
        {
            const float cx = 1111.0f + i * 105.0f;
            label (g, mn[i], R (cx - 50, 368, 100, 22), 16.0f);
            auto vb = R (cx - 40, 528, 80, 26); box (g, vb, false, 4);
            const float v = micS[i]->slider.getValue();
            label (g, v <= -59.5 ? juce::String ("OFF") : juce::String (v, 1) + " dB", vb, 15.5f);
        }
        g.drawImage (imgMic, R (1390, 340, 244, 212));
        label (g, "MIC POSITION", R (1057, 572, 200, 24), 16.0f, juce::Justification::centredLeft);
        label (g, "NEAR", R (1052, 606, 50, 22), 13.0f, juce::Justification::centredLeft, dim);
        label (g, "FAR", R (1340, 606, 40, 22), 13.0f, juce::Justification::centredLeft, dim);
        g.setColour (juce::Colour (0xff2e2e2e)); g.drawLine (1405, 575, 1405, 635, 1.0f);
        label (g, "ROOM", R (1432, 572, 200, 24), 16.0f, juce::Justification::centredLeft);
        // tone & fx
        panel (g, R (20, 658, 1186, 147));
        label (g, "TONE & FX", R (70, 666, 160, 24), 18.0f, juce::Justification::centredLeft);
        struct Sec { float x, w; const char* t; std::vector<const char*> labs; };
        const Sec secs[4] = { { 200, 262, "EQ", { "LOW", "MID", "HIGH" } }, { 494, 206, "TAPE", { "DRIVE", "MIX" } }, { 731, 207, "COMP", { "THRESH", "RATIO" } }, { 968, 210, "REVERB", { "SIZE", "MIX" } } };
        const char* pows[4] = { "eqOn", "tapeOn", "compOn", "revOn" };
        for (int i = 0; i < 4; ++i)
        {
            auto r = R (secs[i].x, 668, secs[i].w, 128);
            g.setColour (juce::Colour (0xff0b0b0b)); g.fillRoundedRectangle (r, 6); g.setColour (juce::Colour (0xff2c2c2c)); g.drawRoundedRectangle (r, 6, 1.0f);
            const bool o = proc.on ("fxOn") && proc.on (pows[i]);
            label (g, secs[i].t, R (r.getX() + 40, 672, r.getWidth() - 50, 26), 18.0f, juce::Justification::centred, o ? text : dim);
            const int nk = (int) secs[i].labs.size();
            for (int k = 0; k < nk; ++k) label (g, secs[i].labs[(size_t) k], R (r.getX() + r.getWidth() * (k + 0.5f) / nk - 45, 770, 90, 22), 14.5f, juce::Justification::centred, o ? text : dim);
        }
        // salida
        panel (g, R (1225, 658, 425, 147));
        label (g, "OUTPUT", R (1245, 666, 160, 24), 18.0f, juce::Justification::centredLeft);
        label (g, "VOLUME", R (1527, 666, 100, 24), 16.0f);
        auto vb = R (1535, 768, 84, 26); box (g, vb, false, 4); label (g, juce::String (proc.val ("volume"), 1) + " dB", vb, 15.5f);
        drawVu (g, R (1252, 692, 218, 98));
        // teclado: marco
        g.setColour (juce::Colour (0xff0b0b0b)); g.fillRoundedRectangle (R (20, 810, 1632, 118), 6);
    }

    void drawVu (juce::Graphics& g, R r)
    {
        g.setColour (juce::Colour (0xff1c1c1c)); g.fillRoundedRectangle (r, 5);
        auto face = r.reduced (7);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xffffdca8), face.getCentreX(), face.getBottom(), juce::Colour (0xff6a5236), face.getCentreX() - face.getWidth() * 0.7f, face.getY(), true));
        g.fillRoundedRectangle (face, 3);
        const auto piv = juce::Point<float> (face.getCentreX(), face.getBottom() + 30);
        const float rad = face.getHeight() + 14;
        g.setColour (juce::Colour (0xff1a1410));
        const float marks[] = { -20, -10, -7, -5, -3, -1, 0, 1, 2, 3 }; const float rad2 = rad;
        for (float m : marks)
        {
            const float t = juce::jmap (m, -20.0f, 3.0f, -0.8f, 0.8f);
            const auto a = piv + juce::Point<float> (std::sin (t), -std::cos (t)) * (rad - 10), b2 = piv + juce::Point<float> (std::sin (t), -std::cos (t)) * rad;
            g.setColour (m > 0 ? juce::Colour (0xffb0301e) : juce::Colour (0xff1a1410)); g.drawLine ({ a, b2 }, 1.4f);
            if (m == -20 || m == -10 || m == -5 || m == 0 || m == 3)
            { const auto lp = piv + juce::Point<float> (std::sin (t), -std::cos (t)) * (rad2 - 22); g.setFont (wbui::sans (10.5f)); g.drawText ((m > 0 ? "+" : "") + juce::String ((int) m), R (lp.x - 14, lp.y - 6, 28, 12), juce::Justification::centred); }
        }
        g.setColour (juce::Colour (0xff1a1410)); g.setFont (wbui::sans (18.0f, true)); g.drawText ("VU", face.withTrimmedTop (face.getHeight() * 0.5f), juce::Justification::centred);
        const float db = juce::Decibels::gainToDecibels (vuDisp, -40.0f) + 6.0f;
        const float t = juce::jmap (juce::jlimit (-20.0f, 3.0f, db), -20.0f, 3.0f, -0.8f, 0.8f);
        g.setColour (juce::Colour (0xff121212));
        g.drawLine ({ piv + juce::Point<float> (std::sin (t), -std::cos (t)) * 30.0f, piv + juce::Point<float> (std::sin (t), -std::cos (t)) * (rad - 2) }, 1.6f);
    }

    void layoutContent() override
    {
        for (int i = 0; i < 8; ++i)
        {
            const float cx = 513.0f + (i % 4) * 136.5f, cy = i < 4 ? 428.0f : 565.0f;
            charK[i]->setBounds (R (cx - 40, cy - 38, 80, 80).toNearestInt());
        }
        for (int i = 0; i < 3; ++i) micS[i]->setBounds ((int) (1111 + i * 105 - 22), 392, 44, 130);
        micPos->setBounds (1100, 600, 240, 36);
        room.setBounds (1432, 598, 200, 38);
        // fx
        const float fxX[9] = { 247, 331, 414, 549, 642, 788, 881, 1024, 1122 };
        for (int i = 0; i < 9; ++i) fxK[i]->setBounds (R (fxX[i] - 34, 700, 68, 68).toNearestInt());
        fxK[9]->setBounds (1540, 690, 74, 74);
        fxPow.setBounds (36, 666, 26, 26); eqPow.setBounds (216, 672, 26, 26); tapePow.setBounds (510, 672, 26, 26); compPow.setBounds (747, 672, 26, 26); revPow.setBounds (984, 672, 26, 26);
        // instrumento
        instPrev.setBounds (442, 196, 40, 44); instNext.setBounds (825, 196, 40, 44); instName.setBounds (485, 192, 338, 52);
        const float aw = 685.0f / 9.0f;
        for (int a = 0; a < 9; ++a) artB[a].setBounds (R (435 + a * aw, 262, aw, 40).toNearestInt());
        for (int s = 0; s < 3; ++s) styleB[s].setBounds (R (1178 + s * 152.0f, 194, 152, 46).toNearestInt());
        // preset
        listB.setBounds (482, 98, 38, 30); prevB.setBounds (582, 96, 54, 34); nextB.setBounds (1085, 96, 40, 34); nameB.setBounds (640, 92, 440, 40); dropB.setBounds (1175, 94, 46, 38);
        undoB.setBounds (1282, 18, 40, 40); redoB.setBounds (1338, 18, 40, 40); abB.setBounds (1395, 18, 76, 40); saveB.setBounds (1488, 18, 42, 40); favB.setBounds (1546, 18, 42, 40); gearB.setBounds (1602, 18, 42, 40);
        keys.setBounds (188, 814, 1458, 106); wheels.setBounds (36, 818, 120, 104);
    }

private:
    // ------------------------------------------------------------------ teclado de 88 teclas
    struct Keys : public juce::Component, private juce::MidiKeyboardState::Listener
    {
        WoodBassProcessor& p; int down = -1;
        explicit Keys (WoodBassProcessor& pp) : p (pp) { p.keyboard.addListener (this); }
        ~Keys() override { p.keyboard.removeListener (this); }
        void handleNoteOn (juce::MidiKeyboardState*, int, int, float) override { juce::MessageManager::callAsync ([sp = juce::Component::SafePointer<Keys> (this)] { if (sp) sp->repaint(); }); }
        void handleNoteOff (juce::MidiKeyboardState*, int, int, float) override { juce::MessageManager::callAsync ([sp = juce::Component::SafePointer<Keys> (this)] { if (sp) sp->repaint(); }); }
        static bool black (int n) { return juce::MidiMessage::isMidiNoteBlack (n); }
        R keyRect (int n) const
        {
            const float ww = getWidth() / 52.0f; int wi = 0;
            for (int k = 21; k < n; ++k) if (! black (k)) ++wi;
            if (! black (n)) return R (wi * ww, 0, ww, (float) getHeight());
            return R (wi * ww - ww * 0.3f, 0, ww * 0.6f, getHeight() * 0.62f);
        }
        int noteAt (juce::Point<float> pt) const
        {
            for (int n = 21; n <= 108; ++n) if (black (n) && keyRect (n).contains (pt)) return n;
            for (int n = 21; n <= 108; ++n) if (! black (n) && keyRect (n).contains (pt)) return n;
            return -1;
        }
        void paint (juce::Graphics& g) override
        {
            for (int n = 21; n <= 108; ++n)
                if (! black (n))
                {
                    auto r = keyRect (n).reduced (0.8f, 0);
                    const bool on = p.keyboard.isNoteOnForChannels (0xffff, n);
                    const bool ks = n >= 96 && n <= 104;
                    g.setGradientFill (juce::ColourGradient (on ? juce::Colour (0xffbdb6ad) : juce::Colour (0xfff4f2ee), r.getX(), r.getY(), on ? juce::Colour (0xff8e877f) : juce::Colour (0xffcfcbc4), r.getX(), r.getBottom(), false));
                    g.fillRoundedRectangle (r, 2.5f);
                    if (ks) { g.setColour ((p.idx ("art") == n - 96 ? juce::Colour (0xff8a5a32) : juce::Colour (0xff5a3420)).withAlpha (0.85f)); g.fillRect (r.withTop (r.getBottom() - 10)); }
                    g.setColour (juce::Colour (0xff5a5650)); g.drawRoundedRectangle (r, 2.5f, 0.8f);
                    if (n % 12 == 0) { g.setColour (juce::Colour (0xff6a655e)); g.setFont (wbui::sans (10.0f)); g.drawText ("C" + juce::String (n / 12 - 1), r.withTop (r.getBottom() - 24), juce::Justification::centred); }
                }
            for (int n = 21; n <= 108; ++n)
                if (black (n))
                {
                    auto r = keyRect (n);
                    const bool on = p.keyboard.isNoteOnForChannels (0xffff, n);
                    g.setGradientFill (juce::ColourGradient (on ? juce::Colour (0xff4a4a4a) : juce::Colour (0xff2a2a2a), r.getX(), r.getY(), juce::Colour (0xff050505), r.getX(), r.getBottom(), false));
                    g.fillRoundedRectangle (r, 2.0f);
                    g.setColour (juce::Colours::white.withAlpha (0.15f)); g.drawLine (r.getX() + 3, r.getY() + 2, r.getX() + 3, r.getBottom() - 6, 1.0f);
                }
        }
        void mouseDown (const juce::MouseEvent& e) override { down = noteAt (e.position); if (down >= 0) p.keyboard.noteOn (1, down, juce::jlimit (0.2f, 1.0f, e.position.y / getHeight() + 0.2f)); }
        void mouseDrag (const juce::MouseEvent& e) override { const int n = noteAt (e.position); if (n != down) { if (down >= 0) p.keyboard.noteOff (1, down, 0); down = n; if (n >= 0) p.keyboard.noteOn (1, n, 0.8f); } }
        void mouseUp (const juce::MouseEvent&) override { if (down >= 0) p.keyboard.noteOff (1, down, 0); down = -1; }
    };
    struct Wheels : public juce::Component
    {
        WoodBassProcessor& p; int drag = -1;
        explicit Wheels (WoodBassProcessor& pp) : p (pp) {}
        void paint (juce::Graphics& g) override
        {
            const float vals[2] = { p.pitchUi.load(), p.modUi.load() };
            const char* nm[2] = { "PITCH", "MOD" };
            for (int i = 0; i < 2; ++i)
            {
                auto r = R (8 + i * 62.0f, 4, 30, 74);
                g.setColour (juce::Colour (0xff050505)); g.fillRoundedRectangle (r.expanded (3), 5);
                g.setGradientFill (juce::ColourGradient (juce::Colour (0xff1a1a1a), r.getX(), r.getY(), juce::Colour (0xff6a6a6a), r.getX(), r.getCentreY(), false));
                g.fillRoundedRectangle (r, 4);
                const float pos = i == 0 ? r.getCentreY() - vals[0] * r.getHeight() * 0.42f : r.getBottom() - 6 - vals[1] * (r.getHeight() - 12);
                for (int k = -6; k <= 6; ++k) { const float yy = pos + k * 6.0f; if (yy > r.getY() + 2 && yy < r.getBottom() - 2) { g.setColour (juce::Colours::black.withAlpha (0.5f)); g.drawHorizontalLine ((int) yy, r.getX() + 2, r.getRight() - 2); } }
                g.setColour (juce::Colour (0xffd0ccc6)); g.fillRect (r.getX() + 2, pos - 2, r.getWidth() - 4, 4.0f);
                wbui::label (g, nm[i], R (r.getX() - 16, 84, r.getWidth() + 32, 18), 13.0f, juce::Justification::centred, wbui::dim);
            }
        }
        void set (const juce::MouseEvent& e)
        {
            const float v = juce::jlimit (0.0f, 1.0f, (78.0f - e.position.y) / 74.0f);
            if (drag == 0) p.uiBend = v * 2.0f - 1.0f; else if (drag == 1) p.uiMod = v;
            repaint();
        }
        void mouseDown (const juce::MouseEvent& e) override { drag = e.position.x < 54 ? 0 : 1; set (e); }
        void mouseDrag (const juce::MouseEvent& e) override { set (e); }
        void mouseUp (const juce::MouseEvent&) override { if (drag == 0) p.uiBend = 0.0f; drag = -1; repaint(); }
    };

    // ------------------------------------------------------------------ helpers
    void stepChoice (const juce::String& id, int d)
    {
        auto* c = dynamic_cast<juce::AudioParameterChoice*> (proc.apvts.getParameter (id)); if (c == nullptr) return;
        const int nI = c->choices.size(); proc.setParam (id, (float) ((proc.idx (id) + d + nI) % nI)); repaintAll();
    }
    void repaintAll() { content.repaint(); for (auto* c : content.getChildren()) c->repaint(); }
    void instMenu()
    {
        juce::PopupMenu m; std::map<juce::String, juce::PopupMenu> cats; juce::StringArray order;
        const auto& t = WoodBassProcessor::instruments();
        for (int i = 0; i < 50; ++i)
        {
            const juce::String c = t[(size_t) i].cat; if (! order.contains (c)) order.add (c);
            juce::String nm = juce::String (i + 1).paddedLeft ('0', 2) + "  " + t[(size_t) i].name;
            if (t[(size_t) i].cls == wb::PROVISIONAL) nm << "   (provisional)";
            cats[c].addItem (1 + i, nm, true, proc.idx ("inst") == i);
        }
        for (auto& c : order) m.addSubMenu (c, cats[c]);
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&instName), [this] (int r) { if (r > 0) { proc.setParam ("inst", (float) (r - 1)); repaintAll(); } });
    }
    juce::File favFile() const { return proc.userDir().getChildFile ("favorites.txt"); }
    juce::StringArray favs() const { juce::StringArray s; s.addLines (favFile().loadFileAsString()); s.removeEmptyStrings(); return s; }
    void toggleFav() { auto f = favs(); if (f.contains (proc.currentName)) f.removeString (proc.currentName); else f.add (proc.currentName); favFile().replaceWithText (f.joinIntoString ("\n")); repaintAll(); }
    void applyPreset (int i) { proc.setCurrentProgram (i); repaintAll(); }
    void step (int d) { const int nP = (int) proc.factory.size(); int c = proc.getCurrentProgram(); c = ((c + d) % nP + nP) % nP; applyPreset (c); }
    void presetMenu()
    {
        juce::PopupMenu m; std::map<juce::String, juce::PopupMenu> cats; juce::StringArray order;
        for (int i = 0; i < (int) proc.factory.size(); ++i)
        {
            const auto& c = proc.factory[(size_t) i].category; if (! order.contains (c)) order.add (c);
            cats[c].addItem (1 + i, proc.factory[(size_t) i].name, true, proc.currentName == proc.factory[(size_t) i].name);
        }
        m.addSectionHeader ("PRESETS (" + juce::String ((int) proc.factory.size()) + ")");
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
            else if (r < 2000) { proc.loadUser (users[r - 1000]); repaintAll(); }
            else if (r < 3000) { for (int i = 0; i < (int) proc.factory.size(); ++i) if (proc.factory[(size_t) i].name == f[r - 2000]) { applyPreset (i); return; } proc.loadUser (f[r - 2000]); repaintAll(); }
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
        const int slot = proc.idx ("inst");
        const auto& d = WoodBassProcessor::instruments()[(size_t) slot];
        juce::PopupMenu m;
        m.addSectionHeader (juce::String (d.name) + ": " + d.note);
        m.addItem (1, "Usar mis grabaciones para este bajo (elegir carpeta)...");
        m.addItem (2, "Volver a las grabaciones de fabrica", proc.userFolderFor (slot).isNotEmpty());
        m.addSeparator();
        m.addItem (3, "Mono / Legato", true, proc.on ("mono"));
        juce::PopupMenu gl; for (int ms : { 0, 40, 80, 150, 250, 400 }) gl.addItem (100 + ms, juce::String (ms) + " ms", true, std::abs (proc.val ("glide") - ms) < 1);
        m.addSubMenu ("Glide (en legato)", gl);
        juce::PopupMenu br; for (int st : { 1, 2, 5, 7, 12 }) br.addItem (1000 + st, juce::String (st) + " semitonos", true, (int) proc.val ("bendRange") == st);
        m.addSubMenu ("Rango del pitch bend", br);
        m.addSeparator();
        m.addSectionHeader ("Keyswitches: C7 a G#7 (las 9 articulaciones)");
        m.addSectionHeader ("Nombres de archivo: E1.wav  F#2_v2_rr1.wav  A1_arco.wav");
        m.showMenuAsync (juce::PopupMenu::Options().withParentComponent (this), [this, slot] (int r)
        {
            if (r == 1)
            {
                chooser = std::make_unique<juce::FileChooser> ("Carpeta con tus grabaciones de este bajo", juce::File::getSpecialLocation (juce::File::userDocumentsDirectory));
                juce::Component::SafePointer<WoodBassEditor> sp (this);
                chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories,
                    [sp, slot] (const juce::FileChooser& fc)
                    { if (sp != nullptr && fc.getResult().isDirectory()) { sp->proc.setUserFolder (slot, fc.getResult().getFullPathName()); sp->repaintAll(); } });
            }
            else if (r == 2) { proc.setUserFolder (slot, {}); repaintAll(); }
            else if (r == 3) proc.setParam ("mono", proc.on ("mono") ? 0.0f : 1.0f);
            else if (r >= 1000) proc.setParam ("bendRange", (float) (r - 1000));
            else if (r >= 100) proc.setParam ("glide", (float) (r - 100));
            repaintAll();
        });
    }

    void timerCallback() override
    {
        const float v = proc.vu.load(); vuDisp = v > vuDisp ? v : vuDisp * 0.9f + v * 0.1f;
        content.repaint (juce::Rectangle<int> (1250, 690, 222, 102));
        wheels.repaint();
        if (proc.currentName != lastName || proc.idx ("art") != lastArt) { lastName = proc.currentName; lastArt = proc.idx ("art"); repaintAll(); }
    }

    WoodBassProcessor& proc;
    wbui::Look look;
    juce::Image imgBass, imgScroll, imgMic, imgHeader;
    juce::OwnedArray<wbui::Attached> ctrls; juce::Array<wbui::Attached*> charK, fxK, micS; wbui::Attached* micPos = nullptr;
    juce::ComboBox room; std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> roomAtt;
    hk::Btn instPrev, instNext, instName, artB[9], styleB[3], fxPow, eqPow, tapePow, compPow, revPow, listB, prevB, nextB, nameB, dropB, undoB, redoB, abB, saveB, favB, gearB;
    Keys keys; Wheels wheels;
    std::unique_ptr<juce::TooltipWindow> tooltip; std::unique_ptr<juce::FileChooser> chooser;
    float vuDisp = 0; juce::String lastName; int lastArt = -1;
};
