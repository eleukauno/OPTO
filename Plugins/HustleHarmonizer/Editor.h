#pragma once
#include "Processor.h"

// =====================================================================================
//  HUSTLE HARMONIZER — interfaz celeste electrico, blanco y plata (paneles tipo vidrio)
// =====================================================================================
namespace hhui
{
    const juce::Colour accent { 0xff1db4ea }, accent2 { 0xff0a8fc6 }, ink { 0xff17212c }, dim { 0xff5f6c79 }, navy { 0xff1b2a39 };

    inline void glassPanel (juce::Graphics& g, juce::Rectangle<float> r, float rad = 16.0f)
    {
        for (int i = 6; i >= 1; --i) { g.setColour (juce::Colour (0xff6d8aa3).withAlpha (0.035f)); g.fillRoundedRectangle (r.translated (0, 3).expanded ((float) i), rad + i); }
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xf7ffffff), r.getX(), r.getY(), juce::Colour (0xe8eef3f7), r.getX(), r.getBottom(), false));
        g.fillRoundedRectangle (r, rad);
        g.setColour (juce::Colours::white); g.drawRoundedRectangle (r.reduced (0.5f), rad, 1.4f);
        g.setColour (juce::Colour (0x14000000)); g.drawRoundedRectangle (r.expanded (0.5f), rad, 0.8f);
    }
    inline void softButton (juce::Graphics& g, juce::Rectangle<float> r, bool hover, bool down, bool on = false, float rad = 9.0f)
    {
        g.setColour (juce::Colour (0x10000000)); g.fillRoundedRectangle (r.translated (0, down ? 0.5f : 2.0f), rad);
        if (on) g.setGradientFill (juce::ColourGradient (juce::Colour (0xff3ccaf5), r.getX(), r.getY(), accent2, r.getX(), r.getBottom(), false));
        else g.setGradientFill (juce::ColourGradient (hover ? juce::Colours::white : juce::Colour (0xfffbfcfd), r.getX(), r.getY(), juce::Colour (0xffe3e9ef), r.getX(), r.getBottom(), false));
        g.fillRoundedRectangle (r, rad);
        g.setColour (on ? juce::Colour (0x66ffffff) : juce::Colours::white); g.drawRoundedRectangle (r.reduced (0.6f), rad, 1.0f);
        g.setColour (juce::Colour (0x1c000000)); g.drawRoundedRectangle (r, rad, 0.8f);
    }
    inline void sectionTitle (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& t)
    {
        juce::Path p; p.addTriangle (r.getX(), r.getCentreY() - 6, r.getX() + 9, r.getCentreY(), r.getX(), r.getCentreY() + 6);
        g.setColour (ink); g.strokePath (p, juce::PathStrokeType (1.8f));
        g.setFont (zfc::font (21.0f, true, 0.06f)); g.drawText (t, r.withTrimmedLeft (20), juce::Justification::centredLeft);
    }

    // iconos de los estilos
    inline void styleIcon (juce::Graphics& g, int s, juce::Rectangle<float> r, float th = 1.7f)
    {
        const auto c = r.getCentre(); const float w = r.getWidth(), h = r.getHeight();
        juce::PathStrokeType st (th, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
        switch (s)
        {
            case 0: { juce::Path p; p.addRoundedRectangle (r.getX() + w * 0.15f, c.y - h * 0.1f, w * 0.7f, h * 0.3f, 3); p.addRoundedRectangle (r.getX(), c.y - h * 0.25f, w * 0.18f, h * 0.45f, 3); p.addRoundedRectangle (r.getRight() - w * 0.18f, c.y - h * 0.25f, w * 0.18f, h * 0.45f, 3); p.addRoundedRectangle (r.getX() + w * 0.2f, c.y - h * 0.38f, w * 0.6f, h * 0.28f, 3); g.strokePath (p, st); break; }
            case 1: hk::icon::waveMark (g, r.reduced (w * 0.12f, h * 0.1f), th); break;
            case 2: { juce::Path p; p.addCentredArc (c.x, c.y, w * 0.38f, w * 0.38f, 0, 0.6f, juce::MathConstants<float>::twoPi - 0.6f, true);
                      p.addCentredArc (c.x + w * 0.16f, c.y - h * 0.08f, w * 0.3f, w * 0.3f, 0, juce::MathConstants<float>::twoPi - 0.9f, 0.9f - juce::MathConstants<float>::twoPi + juce::MathConstants<float>::twoPi * 0.0f, true); g.strokePath (p, st); break; }
            case 3: hk::icon::heart (g, r.reduced (w * 0.08f), false, th); break;
            case 4: { for (int i = 0; i < 3; ++i) { juce::Path p; const float y = c.y - h * 0.22f + i * h * 0.2f; p.startNewSubPath (c.x - w * 0.42f, y); p.lineTo (c.x, y - h * 0.16f); p.lineTo (c.x + w * 0.42f, y); p.lineTo (c.x, y + h * 0.16f); p.closeSubPath(); g.strokePath (p, st); } break; }
            case 5: { juce::Path p; p.startNewSubPath (c.x - w * 0.1f, c.y + h * 0.3f); p.lineTo (c.x - w * 0.1f, c.y - h * 0.38f); p.cubicTo (c.x + w * 0.2f, c.y - h * 0.3f, c.x + w * 0.25f, c.y - h * 0.1f, c.x + w * 0.1f, c.y); g.strokePath (p, st); g.fillEllipse (c.x - w * 0.35f, c.y + h * 0.18f, w * 0.27f, h * 0.22f); break; }
            case 6: { g.drawEllipse (r.reduced (w * 0.1f), th); g.drawEllipse (r.reduced (w * 0.3f), th); g.fillEllipse (c.x - 2, c.y - 2, 4, 4); break; }
            case 7: { juce::Path p; p.startNewSubPath (c.x, c.y + h * 0.42f); p.quadraticTo (c.x + w * 0.05f, c.y, c.x - w * 0.02f, c.y - h * 0.25f);
                      for (int k = -2; k <= 2; ++k) { if (k == 0) continue; p.startNewSubPath (c.x - w * 0.02f, c.y - h * 0.25f); p.quadraticTo (c.x + k * w * 0.18f, c.y - h * 0.45f, c.x + k * w * 0.24f, c.y - h * 0.05f); } g.strokePath (p, st); break; }
            case 8: { auto b = r.reduced (w * 0.1f, h * 0.18f); g.drawRect (b.withTrimmedTop (b.getHeight() * 0.3f), th); juce::Path p; p.startNewSubPath (b.getX(), b.getY() + b.getHeight() * 0.3f); p.lineTo (b.getRight(), b.getY()); g.strokePath (p, st);
                      for (int k = 1; k < 4; ++k) g.drawLine (b.getX() + b.getWidth() * k / 4.0f, b.getY() + b.getHeight() * 0.3f, b.getX() + b.getWidth() * k / 4.0f - 4, b.getY() + b.getHeight() * 0.55f, th * 0.7f); break; }
            case 9: { juce::Path p; p.startNewSubPath (c.x - w * 0.12f, r.getY() + h * 0.1f); p.lineTo (c.x - w * 0.12f, c.y - h * 0.05f); p.lineTo (c.x - w * 0.38f, r.getBottom() - h * 0.1f); p.lineTo (c.x + w * 0.38f, r.getBottom() - h * 0.1f); p.lineTo (c.x + w * 0.12f, c.y - h * 0.05f); p.lineTo (c.x + w * 0.12f, r.getY() + h * 0.1f); g.strokePath (p, st); g.drawLine (c.x - w * 0.2f, r.getY() + h * 0.1f, c.x + w * 0.2f, r.getY() + h * 0.1f, th); break; }
            default: break;
        }
    }
}

// ---------------------------------------------------------------- tarjetas de acordes (alineadas con el piano roll)
class HHCards : public juce::Component
{
public:
    HHCards (HarmonizerProcessor& p, hk::PianoRoll& r) : proc (p), roll (r) {}
    int selected = 0;
    std::function<void (int)> onSelect, onMenu, onLock, onRegen;

    juce::Rectangle<float> cardRect (int i) const
    {
        const double s = hh::startOf (proc.prog, i), e = s + proc.prog[(size_t) i].beats;
        const float x0 = roll.xOf (s) - (float) getX() + (float) roll.getX(), x1 = roll.xOf (e) - (float) getX() + (float) roll.getX();
        return juce::Rectangle<float> (x0 + 3, 2, juce::jmax (20.0f, x1 - x0 - 6), (float) getHeight() - 4);
    }
    juce::Rectangle<float> lockRect (juce::Rectangle<float> c) const { return { c.getRight() - 30, c.getY() + 6, 24, 24 }; }
    juce::Rectangle<float> regenRect (juce::Rectangle<float> c) const { return { c.getX() + 6, c.getY() + 6, 24, 24 }; }
    juce::Rectangle<float> menuRect (juce::Rectangle<float> c) const { return { c.getRight() - 30, c.getBottom() - 22, 24, 18 }; }

    void paint (juce::Graphics& g) override
    {
        const bool fl = proc.flats();
        g.reduceClipRegion (getLocalBounds());
        for (int i = 0; i < (int) proc.prog.size(); ++i)
        {
            auto& c = proc.prog[(size_t) i];
            auto r = cardRect (i);
            if (r.getRight() < 0 || r.getX() > getWidth()) continue;
            const bool sel = i == selected;
            for (int k = 3; k >= 1; --k) { g.setColour (hhui::accent.withAlpha (sel ? 0.12f : 0.06f)); g.fillRoundedRectangle (r.expanded ((float) k * 2), 10 + k); }
            g.setGradientFill (juce::ColourGradient (c.locked ? juce::Colour (0xff6fd6f8) : juce::Colour (0xff45c9f3), r.getX(), r.getY(), c.locked ? juce::Colour (0xff1489ba) : juce::Colour (0xff12a0d8), r.getX(), r.getBottom(), false));
            g.fillRoundedRectangle (r, 9);
            g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.35f), r.getX(), r.getY(), juce::Colours::white.withAlpha (0.0f), r.getX(), r.getY() + r.getHeight() * 0.5f, false));
            g.fillRoundedRectangle (r.reduced (1).withHeight (r.getHeight() * 0.5f), 9);
            g.setColour (sel ? juce::Colours::white : juce::Colour (0x66ffffff)); g.drawRoundedRectangle (r.reduced (0.8f), 9, sel ? 2.6f : 1.0f);
            g.setColour (juce::Colours::white);
            g.setFont (zfc::font (r.getWidth() > 150 ? 28.0f : 23.0f, true, 0.02f));
            g.drawFittedText (hh::chordName (c, fl), r.withTrimmedTop (3).withHeight (32).toNearestInt(), juce::Justification::centred, 1);
            g.setFont (zfc::font (16.0f, false));
            const int inv = hh::inversionOf (c);
            juce::String sub = c.roman;
            if (r.getWidth() > 120) sub << (inv > 0 ? "  inv " + juce::String (inv) : (inv < 0 ? "  ext bass" : "  root"));
            g.drawFittedText (sub, r.withTrimmedTop (33).withHeight (18).toNearestInt(), juce::Justification::centred, 1);
            if (r.getWidth() > 150)
            {
                juce::StringArray ns; for (int p : c.pitches) ns.add (hk::midiName (p, fl));
                g.setColour (juce::Colours::white.withAlpha (0.8f)); g.setFont (zfc::mono (12.0f));
                g.drawFittedText (ns.joinIntoString (" "), r.withTrimmedTop (50).withHeight (15).reduced (30, 0).toNearestInt(), juce::Justification::centred, 1);
            }
            g.setColour (juce::Colours::white.withAlpha (c.locked ? 1.0f : 0.55f)); hk::icon::lock (g, lockRect (r), c.locked, 1.8f);
            g.setColour (juce::Colours::white.withAlpha (c.locked ? 0.25f : 0.6f)); hk::icon::refresh (g, regenRect (r).reduced (2), 1.7f);
            g.setColour (juce::Colours::white.withAlpha (0.75f));
            auto m = menuRect (r); for (int k = 0; k < 3; ++k) g.fillEllipse (m.getX() + 4 + k * 6.5f, m.getCentreY() - 2, 4, 4);
        }
    }
    void mouseUp (const juce::MouseEvent& e) override
    {
        for (int i = 0; i < (int) proc.prog.size(); ++i)
        {
            auto r = cardRect (i);
            if (! r.contains (e.position)) continue;
            if (lockRect (r).contains (e.position)) { if (onLock) onLock (i); return; }
            if (regenRect (r).contains (e.position)) { if (onRegen) onRegen (i); return; }
            selected = i; repaint();
            if (e.mods.isPopupMenu() || menuRect (r).contains (e.position)) { if (onMenu) onMenu (i); return; }
            if (onSelect) onSelect (i);
            return;
        }
    }
private:
    HarmonizerProcessor& proc;
    hk::PianoRoll& roll;
};

// ---------------------------------------------------------------- orbe de GENERATE
class HHOrb : public juce::Component, private juce::Timer
{
public:
    std::function<void()> onClick;
    HHOrb() { startTimerHz (30); }
    void timerCallback() override { ph += 0.02f; if (flash > 0) flash -= 0.05f; repaint(); }
    void mouseUp (const juce::MouseEvent& e) override { if (getLocalBounds().contains (e.getPosition())) { flash = 1.0f; if (onClick) onClick(); } }
    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        const auto c = r.getCentre(); const float R = juce::jmin (r.getWidth(), r.getHeight()) * 0.5f - 6;
        for (int k = 10; k >= 1; --k) { g.setColour (hhui::accent.withAlpha (0.018f + flash * 0.02f)); g.fillEllipse (c.x - R - k * 2.5f, c.y - R - k * 2.5f, (R + k * 2.5f) * 2, (R + k * 2.5f) * 2); }
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xffeaf3f8), c.x, c.y - R, juce::Colour (0xffc6d6e2), c.x, c.y + R, false));
        g.fillEllipse (c.x - R, c.y - R, R * 2, R * 2);
        // aros de luz que giran
        for (int k = 0; k < 2; ++k)
        {
            juce::Path a; const float rr = R - 8 - k * 9; const float st = ph * (k == 0 ? 1.0f : -1.4f);
            a.addCentredArc (c.x, c.y, rr, rr, 0, st, st + 1.3f, true);
            a.addCentredArc (c.x, c.y, rr, rr, 0, st + 3.4f, st + 4.4f, true);
            g.setColour (hhui::accent.withAlpha (0.25f)); g.strokePath (a, juce::PathStrokeType (9.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.setColour (hhui::accent); g.strokePath (a, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
        const float ir = R * 0.66f;
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff9fe6ff), c.x - ir * 0.3f, c.y - ir * 0.6f, juce::Colour (0xff0b6f9f), c.x + ir * 0.4f, c.y + ir, true));
        g.fillEllipse (c.x - ir, c.y - ir, ir * 2, ir * 2);
        g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.55f), c.x, c.y - ir, juce::Colours::white.withAlpha (0.0f), c.x, c.y, false));
        g.fillEllipse (c.x - ir * 0.7f, c.y - ir * 0.95f, ir * 1.4f, ir * 0.9f);
        g.setColour (juce::Colours::white);
        hk::icon::waveMark (g, juce::Rectangle<float> (ir * 1.1f, ir * 0.8f).withCentre (c), 3.0f);
        juce::Random rr (11);
        for (int i = 0; i < 9; ++i)
        {
            const float a = rr.nextFloat() * 6.28f, d = rr.nextFloat() * ir * 0.9f, s = 1.5f + rr.nextFloat() * 2.5f;
            const float tw = 0.5f + 0.5f * std::sin (ph * 3 + i);
            g.setColour (juce::Colours::white.withAlpha (0.4f + 0.5f * tw));
            juce::Path st; st.addStar ({ c.x + std::cos (a) * d, c.y + std::sin (a) * d }, 4, s * 0.3f, s * 1.6f, 0); g.fillPath (st);
        }
    }
private:
    float ph = 0, flash = 0;
};

// ---------------------------------------------------------------- editor
class HarmonizerEditor : public hk::ScaledEditor, private juce::Timer
{
public:
    explicit HarmonizerEditor (HarmonizerProcessor& p) : hk::ScaledEditor (p), proc (p), look (pal), cards (p, roll)
    {
        pal.bg = juce::Colour (0xffe9eff4); pal.panel = juce::Colours::white; pal.text = hhui::ink; pal.dim = hhui::dim;
        pal.accent = hhui::accent; pal.accentText = juce::Colours::white; pal.pointer = hhui::accent2; pal.knobStyle = 1; pal.lightUI = true;
        pal.font = [] (float h, bool b) { return zfc::font (h, b); };
        pal.labelFont = [] (float h, bool b) { return zfc::font (h, b); };
        look.refresh();
        setLookAndFeel (&look);
        auto& st = proc.apvts;

        // ---- header
        addBtn (prevB, [this] { stepPreset (-1); }, [] (juce::Graphics& g, juce::Rectangle<float> r, bool h, bool) { g.setColour (juce::Colours::white.withAlpha (h ? 1.0f : 0.8f)); hk::icon::chevron (g, r, false, 2.4f); });
        addBtn (nextB, [this] { stepPreset (1); }, [] (juce::Graphics& g, juce::Rectangle<float> r, bool h, bool) { g.setColour (juce::Colours::white.withAlpha (h ? 1.0f : 0.8f)); hk::icon::chevron (g, r, true, 2.4f); });
        addBtn (presetB, [this] { presetMenu(); }, [this] (juce::Graphics& g, juce::Rectangle<float> r, bool, bool)
        {
            g.setColour (juce::Colours::white);
            g.setFont (zfc::font (22.0f, true));
            auto t = r.reduced (20, 0);
            juce::Path inf; const float cx = t.getX() + 14, cy = t.getCentreY();
            inf.addCentredArc (cx - 5, cy, 5, 4, 0, 0, juce::MathConstants<float>::twoPi, true); inf.addCentredArc (cx + 5, cy, 5, 4, 0, 0, juce::MathConstants<float>::twoPi, true);
            g.strokePath (inf, juce::PathStrokeType (1.8f));
            g.drawText (proc.currentName, t.withTrimmedLeft (34).withTrimmedRight (30), juce::Justification::centredLeft);
            juce::Path a; a.startNewSubPath (r.getRight() - 30, cy - 3); a.lineTo (r.getRight() - 24, cy + 3); a.lineTo (r.getRight() - 18, cy - 3);
            g.strokePath (a, juce::PathStrokeType (2.0f));
        });
        addBtn (favB, [this] { toggleFav(); }, [this] (juce::Graphics& g, juce::Rectangle<float> r, bool h, bool d) { hhui::softButton (g, r, h, d); g.setColour (hhui::ink); hk::icon::heart (g, r.withSizeKeepingCentre (24, 22), isFav(), 2.0f); });
        addBtn (saveB, [this] { savePreset(); }, [] (juce::Graphics& g, juce::Rectangle<float> r, bool h, bool d) { hhui::softButton (g, r, h, d); g.setColour (hhui::ink); hk::icon::save (g, r.withSizeKeepingCentre (26, 26), 2.0f); });
        addBtn (diceB, [this] { randomKey(); }, [] (juce::Graphics& g, juce::Rectangle<float> r, bool h, bool d) { hhui::softButton (g, r, h, d); g.setColour (hhui::ink); hk::icon::dice (g, r.withSizeKeepingCentre (30, 30), 2.0f); });
        diceB.setTooltip ("Tonalidad y escala al azar (inteligente) + generar");
        addBtn (undoB, [this] { proc.undo(); refreshAll(); }, [] (juce::Graphics& g, juce::Rectangle<float> r, bool h, bool d) { hhui::softButton (g, r, h, d); g.setColour (hhui::ink); hk::icon::undo (g, r.withSizeKeepingCentre (26, 26), false, 2.2f); });
        addBtn (redoB, [this] { proc.redo(); refreshAll(); }, [] (juce::Graphics& g, juce::Rectangle<float> r, bool h, bool d) { hhui::softButton (g, r, h, d); g.setColour (hhui::ink); hk::icon::undo (g, r.withSizeKeepingCentre (26, 26), true, 2.2f); });
        addBtn (gearB, [this] { settingsMenu(); }, [] (juce::Graphics& g, juce::Rectangle<float> r, bool h, bool d) { hhui::softButton (g, r, h, d); g.setColour (hhui::ink); hk::icon::gear (g, r.withSizeKeepingCentre (26, 26), 2.0f); });
        addBtn (powerB, [this] { proc.setParam ("power", proc.on ("power") ? 0.0f : 1.0f); }, [this] (juce::Graphics& g, juce::Rectangle<float> r, bool, bool)
        {
            const bool o = proc.on ("power");
            auto c = r.reduced (4);
            for (int k = 4; k >= 1; --k) { g.setColour (hhui::accent.withAlpha (o ? 0.1f : 0.0f)); g.fillEllipse (c.expanded ((float) k * 2.5f)); }
            g.setGradientFill (juce::ColourGradient (o ? juce::Colour (0xff4fd3fb) : juce::Colour (0xffd8dee5), c.getX(), c.getY(), o ? hhui::accent2 : juce::Colour (0xffaab4be), c.getX(), c.getBottom(), false));
            g.fillEllipse (c);
            g.setColour (juce::Colours::white); hk::icon::power (g, c.reduced (c.getWidth() * 0.26f), 2.6f);
        });

        // ---- estilos
        for (int i = 0; i < hh::numStyles; ++i)
        {
            auto* b = styleBtns.add (new hk::Btn());
            b->onClick = [this, i] { proc.setParam ("style", (float) i); proc.generate (! proc.on ("lockScale")); refreshAll(); };
            b->draw = [this, i] (juce::Graphics& g, juce::Rectangle<float> r, bool h, bool d)
            {
                const bool on = proc.idx ("style") == i;
                hhui::softButton (g, r, h, d, on, 10);
                g.setColour (on ? juce::Colours::white : hhui::ink);
                hhui::styleIcon (g, i, juce::Rectangle<float> (r.getX() + 16, r.getCentreY() - 13, 28, 26), 1.8f);
                g.setFont (zfc::font (20.0f, true));
                static const char* nums[] = { "01", "02", "03", "04", "05", "06", "07", "08", "09", "10" };
                g.drawText (nums[i], r.withTrimmedLeft (58).withWidth (34), juce::Justification::centredLeft);
                g.drawFittedText (hh::styleNames()[i], r.withTrimmedLeft (94).withTrimmedRight (30).toNearestInt(), juce::Justification::centredLeft, 1);
                if (on) hk::icon::chevron (g, juce::Rectangle<float> (r.getRight() - 30, r.getY(), 20, r.getHeight()), true, 2.0f);
            };
            content.addAndMakeVisible (b);
        }

        // ---- progression
        addBtn (cntMinus, [this] { stepParam ("count", -1); }, pmDraw (false));
        addBtn (cntPlus, [this] { stepParam ("count", 1); }, pmDraw (true));
        addBtn (lenMinus, [this] { stepParam ("beats", -1); }, pmDraw (false));
        addBtn (lenPlus, [this] { stepParam ("beats", 1); }, pmDraw (true));
        continuous = std::make_unique<hk::Switch> (st, "continuous", pal); content.addAndMakeVisible (*continuous);

        orb.onClick = [this] { doGenerate(); }; content.addAndMakeVisible (orb);
        addBtn (genB, [this] { doGenerate(); }, [] (juce::Graphics& g, juce::Rectangle<float> r, bool h, bool d)
        {
            for (int k = 4; k >= 1; --k) { g.setColour (hhui::accent.withAlpha (0.07f)); g.fillRoundedRectangle (r.expanded ((float) k * 2), r.getHeight() * 0.5f + k); }
            g.setGradientFill (juce::ColourGradient (h ? juce::Colour (0xff5fdbff) : juce::Colour (0xff3ccaf5), r.getX(), r.getY(), d ? juce::Colour (0xff077aab) : hhui::accent2, r.getX(), r.getBottom(), false));
            g.fillRoundedRectangle (r, r.getHeight() * 0.5f);
            g.setColour (juce::Colours::white.withAlpha (0.6f)); g.drawRoundedRectangle (r.reduced (1), r.getHeight() * 0.5f, 1.2f);
            g.setColour (juce::Colours::white);
            hk::icon::dice (g, juce::Rectangle<float> (r.getX() + 40, r.getCentreY() - 13, 26, 26), 2.0f);
            g.setFont (zfc::font (26.0f, true, 0.12f)); g.drawText ("GENERATE", r.withTrimmedLeft (60), juce::Justification::centred);
        });

        scaleBox = std::make_unique<hk::Combo> (st, "scale"); content.addAndMakeVisible (*scaleBox);
        keyBox = std::make_unique<hk::Combo> (st, "key"); content.addAndMakeVisible (*keyBox);
        lockScale = std::make_unique<hk::Switch> (st, "lockScale", pal); content.addAndMakeVisible (*lockScale);

        for (auto id : { "complexity", "tension", "emotion", "variation" })
        { auto* s = sliders.add (new hk::HSlider (st, id, pal)); s->labelW = 0; s->valueW = 100; content.addAndMakeVisible (s); }

        // ---- transporte
        addBtn (playB, [this] { proc.previewPlaying = ! proc.previewPlaying.load(); }, [this] (juce::Graphics& g, juce::Rectangle<float> r, bool h, bool d)
        {
            const bool on = proc.previewPlaying.load();
            auto c = r.reduced (2);
            g.setColour (juce::Colour (0x14000000)); g.fillEllipse (c.translated (0, 2));
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xff4fd3fb), c.getX(), c.getY(), hhui::accent2, c.getX(), c.getBottom(), false)); g.fillEllipse (c);
            if (h || d) { g.setColour (juce::Colours::white.withAlpha (0.15f)); g.fillEllipse (c); }
            g.setColour (juce::Colours::white);
            if (on) { g.fillRect (c.getCentreX() - 8, c.getCentreY() - 9, 5.0f, 18.0f); g.fillRect (c.getCentreX() + 3, c.getCentreY() - 9, 5.0f, 18.0f); }
            else hk::icon::play (g, c.withSizeKeepingCentre (18, 20).translated (2, 0));
        });
        addBtn (stopB, [this] { proc.stopAll(); }, [] (juce::Graphics& g, juce::Rectangle<float> r, bool h, bool d) { hhui::softButton (g, r.reduced (2), h, d, false, r.getHeight() * 0.5f); g.setColour (hhui::ink.withAlpha (0.8f)); hk::icon::stop (g, r.withSizeKeepingCentre (16, 16)); });
        addBtn (bpmUp, [this] { proc.setParam ("bpm", proc.val ("bpm") + 1); }, arrowDraw (true));
        addBtn (bpmDown, [this] { proc.setParam ("bpm", proc.val ("bpm") - 1); }, arrowDraw (false));
        addBtn (regenB, [this] { proc.generate (false); refreshAll(); }, [] (juce::Graphics& g, juce::Rectangle<float> r, bool h, bool d)
        { hhui::softButton (g, r, h, d, false, r.getHeight() * 0.5f); g.setColour (hhui::ink); hk::icon::refresh (g, juce::Rectangle<float> (r.getX() + 22, r.getCentreY() - 11, 22, 22), 2.0f);
          g.setFont (zfc::font (19.0f, true)); g.drawText ("Regenerate", r.withTrimmedLeft (52), juce::Justification::centredLeft); });
        regenB.setTooltip ("Nueva progresion en la misma tonalidad (respeta los acordes bloqueados)");
        addBtn (quantB, [this] { quantMenu(); }, [this] (juce::Graphics& g, juce::Rectangle<float> r, bool h, bool d)
        { hhui::softButton (g, r, h, d, false, r.getHeight() * 0.5f); g.setColour (hhui::ink); g.setFont (zfc::font (17.0f, true));
          g.drawText ("Grid " + gridName(), r, juce::Justification::centred); });
        quantB.setTooltip ("Grilla del piano roll y cuantizacion de las notas");
        addBtn (varB, [this] { variationMenu(); }, [this] (juce::Graphics& g, juce::Rectangle<float> r, bool h, bool d)
        { hhui::softButton (g, r, h, d, false, r.getHeight() * 0.5f); g.setColour (hhui::ink); hk::icon::dice (g, juce::Rectangle<float> (r.getX() + 22, r.getCentreY() - 12, 24, 24), 1.8f);
          g.setFont (zfc::font (19.0f, true)); g.drawText ("Variations (" + juce::String ((int) proc.variations.size()) + ")", r.withTrimmedLeft (60), juce::Justification::centredLeft);
          hk::icon::chevron (g, juce::Rectangle<float> (r.getRight() - 34, r.getY(), 20, r.getHeight()), true, 2.0f); });

        // ---- acordes + piano roll
        roll.notes = &proc.notes;
        roll.col.bg = juce::Colour (0xfff4f8fb); roll.col.rowDark = juce::Colour (0xffe6eef4); roll.col.rowLight = juce::Colour (0xfff7fafc);
        roll.col.grid = juce::Colour (0x14000000); roll.col.beat = juce::Colour (0x22000000); roll.col.bar = juce::Colour (0x50000000);
        roll.col.note = hhui::accent; roll.col.noteSel = hhui::navy; roll.col.noteEdge = juce::Colour (0xffbfeeff); roll.col.keyW = juce::Colours::white; roll.col.keyB = juce::Colour (0xff1d2833);
        roll.col.text = hhui::ink; roll.col.velBg = juce::Colour (0xffeaf0f5); roll.col.playhead = hhui::accent2; roll.col.marquee = hhui::accent2; roll.col.glow = true;
        roll.velH = 30; roll.rulerH = 20; roll.grid = 0.25;
        roll.beforeEdit = [this] { proc.pushHistory(); };
        roll.afterEdit = [this] { proc.chordsFromNotes(); cards.repaint(); };
        roll.onUndo = [this] { proc.undo(); refreshAll(); };
        roll.onRedo = [this] { proc.redo(); refreshAll(); };
        content.addAndMakeVisible (roll);
        cards.onSelect = [this] (int i) { proc.audition (proc.prog[(size_t) i].pitches); };
        cards.onLock = [this] (int i) { proc.pushHistory(); proc.prog[(size_t) i].locked = ! proc.prog[(size_t) i].locked; cards.repaint(); };
        cards.onRegen = [this] (int i) { proc.regenerateChord (i); refreshAll(); proc.audition (proc.prog[(size_t) i].pitches); };
        cards.onMenu = [this] (int i) { chordMenu (i); };
        content.addAndMakeVisible (cards);

        // ---- salida
        midiOut = std::make_unique<hk::Switch> (st, "midiOut", pal); content.addAndMakeVisible (*midiOut);
        preview = std::make_unique<hk::Switch> (st, "preview", pal); content.addAndMakeVisible (*preview);
        humanize = std::make_unique<hk::HSlider> (st, "humanize", pal); humanize->labelW = 0; humanize->valueW = 54; content.addAndMakeVisible (*humanize);
        spread = std::make_unique<hk::HSlider> (st, "spread", pal); spread->labelW = 0; spread->valueW = 54; content.addAndMakeVisible (*spread);
        voicingBox = std::make_unique<hk::Combo> (st, "voicing"); content.addAndMakeVisible (*voicingBox);
        inversionBox = std::make_unique<hk::Combo> (st, "inversion"); content.addAndMakeVisible (*inversionBox);
        rhythmBox = std::make_unique<hk::Combo> (st, "rhythm"); content.addAndMakeVisible (*rhythmBox);

        // ---- perillas de abajo
        const char* kn[] = { "extensions", "voiceLead", "color", "strum", "octave", "velocity" };
        const char* kl[] = { "Extensions", "Voice Leading", "Color", "Strum", "Octave", "Velocity" };
        for (int i = 0; i < 6; ++i) { auto* k = knobs.add (new hk::Knob (st, kn[i], pal, kl[i], juce::String (kn[i]) == "octave")); k->labelH = 17; content.addAndMakeVisible (k); }

        // ---- export
        addBtn (expMidi, [this] { exportMidi(); }, exportDraw ("MIDI", 0));
        expMidi.setTooltip ("Guardar la progresion como archivo .mid");
        dragMidi.makeFile = [this] { return proc.writeMidiFile(); };
        dragMidi.draw = exportDraw ("Drag MIDI", 1);
        dragMidi.onClick = [this] { auto f = proc.writeMidiFile(); if (f.existsAsFile()) f.revealToUser(); };
        dragMidi.setTooltip ("Arrastralo al playlist / piano roll del DAW. Clic: guarda y abre la carpeta");
        content.addAndMakeVisible (dragMidi);
        dragAudio.makeFile = [this] { return proc.renderAudioFile(); };
        dragAudio.draw = exportDraw ("Audio", 2);
        dragAudio.onClick = [this] { auto f = proc.renderAudioFile(); if (f.existsAsFile()) f.revealToUser(); };
        dragAudio.setTooltip ("Arrastra el audio del piano de escucha (WAV). Clic: guarda y abre la carpeta");
        content.addAndMakeVisible (dragAudio);

        for (auto id : { "style", "key", "scale", "voicing", "inversion", "rhythm", "octave", "velocity", "strum", "humanize", "power", "count", "beats" }) proc.apvts.addParameterListener (id, &relay);
        relay.fn = [this] (const juce::String& id) { onParam (id); };
        tooltip = std::make_unique<juce::TooltipWindow> (this, 700);
        roll.fitToNotes (proc.loopBeats());
        finishSetup();
        startTimerHz (30);
    }

    ~HarmonizerEditor() override
    {
        for (auto id : { "style", "key", "scale", "voicing", "inversion", "rhythm", "octave", "velocity", "strum", "humanize", "power", "count", "beats" }) proc.apvts.removeParameterListener (id, &relay);
        setLookAndFeel (nullptr);
    }

    // ------------------------------------------------------------ dibujo
    void paintContent (juce::Graphics& g) override
    {
        const float W = (float) hk::ScaledEditor::W, H = (float) hk::ScaledEditor::H;
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xffdde7ee), 0, 0, juce::Colour (0xfff1f5f8), W * 0.6f, H, false)); g.fillAll();
        // brillo suave
        g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.7f), W * 0.5f, 80, juce::Colours::white.withAlpha (0.0f), W * 0.5f, 500, true)); g.fillRect (0.0f, 0.0f, W, 520.0f);

        // header: placa de metal azul con el logo
        {
            juce::Path plate; plate.startNewSubPath (0, 0); plate.lineTo (500, 0); plate.lineTo (455, 100); plate.lineTo (0, 100); plate.closeSubPath();
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xff6f8ea8), 0, 0, juce::Colour (0xff2f4659), 0, 100, false)); g.fillPath (plate);
            g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.28f), 0, 0, juce::Colours::white.withAlpha (0.0f), 0, 50, false)); g.fillPath (plate);
            g.setColour (juce::Colours::white.withAlpha (0.4f)); g.strokePath (plate, juce::PathStrokeType (1.0f));
            g.setColour (juce::Colours::white);
            for (int k = 3; k >= 1; --k) { g.setColour (hhui::accent.withAlpha (0.12f)); hk::icon::waveMark (g, { 34, 28, 72, 46 }, 2.8f + k * 2.0f); }
            g.setColour (juce::Colours::white); hk::icon::waveMark (g, { 34, 28, 72, 46 }, 2.8f);
            g.setFont (zfc::font (24.0f, true, 0.3f)); g.drawText ("HUSTLE", juce::Rectangle<float> (134, 12, 300, 26), juce::Justification::centredLeft);
            g.setFont (zfc::font (52.0f, true, 0.04f)); g.drawText ("HARMONIZER", juce::Rectangle<float> (132, 30, 330, 50), juce::Justification::centredLeft);
            g.setColour (juce::Colours::white.withAlpha (0.8f)); g.setFont (zfc::font (16.0f, true, 0.18f));
            g.drawText ("INTELLIGENT CHORD GENERATOR", juce::Rectangle<float> (134, 76, 330, 20), juce::Justification::centredLeft);
        }
        // barra de presets (azul marino)
        {
            auto r = presetBar.toFloat();
            g.setColour (juce::Colour (0x22000000)); g.fillRoundedRectangle (r.translated (0, 3), 12);
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xff26394c), r.getX(), r.getY(), hhui::navy, r.getX(), r.getBottom(), false)); g.fillRoundedRectangle (r, 12);
            g.setColour (juce::Colours::white.withAlpha (0.12f)); g.drawRoundedRectangle (r.reduced (0.5f), 12, 1.0f);
            g.setColour (juce::Colours::white.withAlpha (0.12f));
            g.drawVerticalLine ((int) r.getX() + 52, r.getY() + 10, r.getBottom() - 10);
        }

        // paneles
        hhui::glassPanel (g, leftPanel.toFloat());
        hhui::sectionTitle (g, leftPanel.toFloat().withTrimmedLeft (24).withTrimmedTop (16).withHeight (32), "STYLE / MOOD");
        g.setColour (hhui::dim); g.setFont (zfc::font (21.0f, false)); g.drawText ("(10)", leftPanel.toFloat().withTrimmedLeft (196).withTrimmedTop (16).withHeight (32), juce::Justification::centredLeft);

        hhui::glassPanel (g, topPanel.toFloat());
        auto prog = progBox.toFloat();
        g.setColour (juce::Colour (0x0d0b5c86)); g.fillRoundedRectangle (prog, 12);
        hhui::sectionTitle (g, prog.reduced (18, 12).withHeight (30), "PROGRESSION");
        g.setColour (hhui::ink); g.setFont (zfc::font (19.0f, false));
        g.drawText ("Chords (Total)", juce::Rectangle<float> (prog.getX() + 22, (float) cntMinus.getY(), 150, 40), juce::Justification::centredLeft);
        g.drawText ("Chord Length", juce::Rectangle<float> (prog.getX() + 22, (float) lenMinus.getY(), 150, 40), juce::Justification::centredLeft);
        g.drawText ("Continuous", juce::Rectangle<float> (prog.getX() + 22, (float) continuous->getY(), 150, 34), juce::Justification::centredLeft);
        valueBox (g, cntMinus, cntPlus, juce::String (proc.idx ("count") + 2));
        static const char* lens[] = { "1 beat", "2 beats", "1 bar", "2 bars" };
        valueBox (g, lenMinus, lenPlus, lens[juce::jlimit (0, 3, proc.idx ("beats"))]);
        g.setColour (hhui::dim); g.setFont (zfc::font (16.0f, false));
        g.drawText ("Total: " + juce::String (proc.loopBeats() / 4.0, proc.loopBeats() == std::floor (proc.loopBeats() / 4) * 4 ? 0 : 2) + " bars", juce::Rectangle<float> (prog.getX() + 22, prog.getBottom() - 34, 250, 24), juce::Justification::centredLeft);

        // ENGINE
        g.setColour (hhui::ink); g.setFont (zfc::font (19.0f, true, 0.2f));
        g.drawText ("ENGINE", juce::Rectangle<float> ((float) orb.getX() - 20, 122, 150, 26), juce::Justification::centredRight);
        auto badge = juce::Rectangle<float> ((float) orb.getX() + 138, 124, 92, 24);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff3ccaf5), badge.getX(), badge.getY(), hhui::accent2, badge.getX(), badge.getBottom(), false)); g.fillRoundedRectangle (badge, 12);
        g.setColour (juce::Colours::white); g.setFont (zfc::font (15.0f, true, 0.15f)); g.drawText ("THEORY", badge, juce::Justification::centred);

        auto sk = scaleKeyBox.toFloat();
        g.setColour (juce::Colour (0x0d0b5c86)); g.fillRoundedRectangle (sk, 12);
        hhui::sectionTitle (g, sk.reduced (18, 12).withHeight (30), "SCALE & KEY");
        g.setColour (hhui::ink); g.setFont (zfc::font (18.0f, false));
        g.drawText ("Scale", scaleBox->getBounds().toFloat().translated (0, -26).withHeight (22), juce::Justification::centredLeft);
        g.drawText ("Key", keyBox->getBounds().toFloat().translated (0, -26).withHeight (22), juce::Justification::centredLeft);
        g.setColour (hhui::ink); hk::icon::lock (g, juce::Rectangle<float> (sk.getX() + 20, (float) lockScale->getY() + 4, 22, 26), proc.on ("lockScale"), 1.8f);
        g.drawText ("Lock Scale", juce::Rectangle<float> (sk.getX() + 50, (float) lockScale->getY(), 140, 34), juce::Justification::centredLeft);
        if (proc.idx ("key") >= 12 || proc.idx ("scale") >= 9)
        {
            g.setColour (hhui::accent2); g.setFont (zfc::font (16.0f, true));
            g.drawText ("Now: " + hk::noteName (proc.resolvedKey, proc.flats()) + " " + hk::scaleNames()[proc.resolvedScale], juce::Rectangle<float> (sk.getX() + 20, sk.getBottom() - 30, sk.getWidth() - 40, 22), juce::Justification::centredLeft);
        }

        hhui::glassPanel (g, intelPanel.toFloat());
        hhui::sectionTitle (g, intelPanel.toFloat().reduced (22, 16).withHeight (30), "INTELLIGENCE");
        g.setColour (hhui::ink); g.setFont (zfc::font (19.0f, false));
        const char* sl[] = { "Complexity", "Tension", "Emotion", "Variation" };
        for (int i = 0; i < 4; ++i) g.drawText (sl[i], sliders[i]->getBounds().toFloat().translated (0, -24).withHeight (22), juce::Justification::centredLeft);

        hhui::glassPanel (g, midPanel.toFloat());
        // BPM y compas
        g.setColour (hhui::ink); g.setFont (zfc::font (19.0f, true));
        g.drawText ("BPM", juce::Rectangle<float> ((float) stopB.getRight() + 16, (float) stopB.getY(), 50, (float) stopB.getHeight()), juce::Justification::centredLeft);
        auto bb = juce::Rectangle<float> ((float) stopB.getRight() + 64, (float) stopB.getY() + 2, 96, (float) stopB.getHeight() - 4);
        hhui::softButton (g, bb, false, false, false, 8);
        g.setColour (hhui::ink); g.setFont (zfc::font (22.0f, true));
        const double shownBpm = proc.hostBpm.load() > 0 ? proc.hostBpm.load() : (double) proc.val ("bpm");
        g.drawText (juce::String ((int) std::round (shownBpm)), bb.withTrimmedRight (30), juce::Justification::centred);
        g.setFont (zfc::font (19.0f, true)); g.drawText ("Time", juce::Rectangle<float> (bb.getRight() + 22, bb.getY(), 50, bb.getHeight()), juce::Justification::centredLeft);
        auto tb = juce::Rectangle<float> (bb.getRight() + 72, bb.getY(), 64, bb.getHeight());
        hhui::softButton (g, tb, false, false, false, 8); g.setColour (hhui::ink); g.setFont (zfc::font (20.0f, true)); g.drawText ("4/4", tb, juce::Justification::centred);
        // medidor
        const float lv = juce::jlimit (0.0f, 1.0f, proc.level.load() * 1.6f);
        for (int i = 0; i < 7; ++i)
        {
            const float hh = 10.0f + (i % 3) * 6.0f;
            auto r = juce::Rectangle<float> (tb.getRight() + 34 + i * 12.0f, tb.getCentreY() - hh * 0.5f, 6, hh);
            g.setColour ((i / 7.0f) < lv ? hhui::accent : juce::Colour (0x22000000)); g.fillRoundedRectangle (r, 2);
        }
        if (proc.notesEdited) { g.setColour (hhui::dim); g.setFont (zfc::font (15.0f, false)); g.drawText ("notes edited", juce::Rectangle<float> ((float) regenB.getX() - 150, tb.getY(), 140, tb.getHeight()), juce::Justification::centredRight); }

        hhui::glassPanel (g, outPanel.toFloat());
        hhui::sectionTitle (g, outPanel.toFloat().reduced (20, 16).withHeight (30), "OUTPUT");
        g.setColour (hhui::ink); g.setFont (zfc::font (18.0f, false));
        g.drawText ("MIDI Out", juce::Rectangle<float> ((float) outPanel.getX() + 20, (float) midiOut->getY(), 120, 30), juce::Justification::centredLeft);
        g.drawText ("Audio (Preview)", juce::Rectangle<float> ((float) outPanel.getX() + 20, (float) preview->getY(), 140, 30), juce::Justification::centredLeft);
        g.drawText ("Humanize", humanize->getBounds().toFloat().translated (0, -22).withHeight (20), juce::Justification::centredLeft);
        g.drawText ("Voicing", voicingBox->getBounds().toFloat().translated (0, -22).withHeight (20), juce::Justification::centredLeft);
        g.drawText ("Inversion", inversionBox->getBounds().toFloat().translated (0, -22).withHeight (20), juce::Justification::centredLeft);
        g.drawText ("Rhythm", rhythmBox->getBounds().toFloat().translated (0, -22).withHeight (20), juce::Justification::centredLeft);
        g.drawText ("Spread (Stereo)", spread->getBounds().toFloat().translated (0, -22).withHeight (20), juce::Justification::centredLeft);

        hhui::glassPanel (g, bottomPanel.toFloat());
        g.setColour (hhui::ink); g.setFont (zfc::font (24.0f, true, 0.1f));
        g.drawText ("CHORD", juce::Rectangle<float> (46, (float) bottomPanel.getY() + 24, 160, 26), juce::Justification::centredLeft);
        g.drawText ("CONTROLS", juce::Rectangle<float> (46, (float) bottomPanel.getY() + 50, 160, 26), juce::Justification::centredLeft);
        g.setColour (juce::Colour (0x22000000)); g.drawVerticalLine (1180, (float) bottomPanel.getY() + 18, (float) bottomPanel.getBottom() - 18);
        g.setColour (hhui::ink); g.setFont (zfc::font (22.0f, true, 0.1f));
        g.drawText ("EXPORT", juce::Rectangle<float> (1214, (float) bottomPanel.getY() + 10, 200, 28), juce::Justification::centredLeft);
    }

    void layoutContent() override
    {
        presetBar = { 590, 22, 450, 54 };
        prevB.setBounds (594, 26, 46, 46); presetB.setBounds (644, 22, 352, 54); nextB.setBounds (994, 26, 42, 46);
        favB.setBounds (1060, 24, 56, 50); saveB.setBounds (1122, 24, 56, 50); diceB.setBounds (1200, 24, 60, 50);
        undoB.setBounds (1290, 24, 54, 50); redoB.setBounds (1348, 24, 54, 50); gearB.setBounds (1424, 24, 54, 50); powerB.setBounds (1518, 14, 66, 66);

        leftPanel = { 14, 112, 306, 666 };
        for (int i = 0; i < hh::numStyles; ++i) styleBtns[i]->setBounds (30, 170 + i * 59, 274, 50);

        topPanel = { 334, 112, 960, 290 };
        progBox = { 350, 128, 300, 258 };
        cntMinus.setBounds (490, 182, 44, 40); cntPlus.setBounds (594, 182, 44, 40);
        lenMinus.setBounds (490, 238, 44, 40); lenPlus.setBounds (594, 238, 44, 40);
        continuous->setBounds (566, 296, 72, 32);
        orb.setBounds (690, 146, 236, 186);
        genB.setBounds (700, 330, 216, 56);
        scaleKeyBox = { 972, 128, 306, 258 };
        scaleBox->setBounds (992, 202, 266, 40);
        keyBox->setBounds (992, 274, 266, 40);
        lockScale->setBounds (1186, 322, 72, 32);

        intelPanel = { 1306, 112, 280, 290 };
        for (int i = 0; i < 4; ++i) sliders[i]->setBounds (1322, 188 + i * 56, 250, 30);

        midPanel = { 334, 414, 1028, 364 };
        playB.setBounds (352, 426, 50, 50); stopB.setBounds (408, 428, 46, 46);
        bpmUp.setBounds (604, 430, 22, 21); bpmDown.setBounds (604, 451, 22, 21);
        quantB.setBounds (842, 430, 110, 42);
        regenB.setBounds (962, 428, 160, 46); varB.setBounds (1130, 428, 216, 46);
        roll.setBounds (350, 552, 996, 220);
        cards.setBounds (350 + roll.keyW, 482, 996 - roll.keyW, 68);

        outPanel = { 1374, 414, 212, 364 };
        midiOut->setBounds (1510, 466, 62, 30); preview->setBounds (1510, 504, 62, 30);
        humanize->setBounds (1388, 562, 186, 24);
        spread->setBounds (1388, 608, 186, 24);
        voicingBox->setBounds (1388, 654, 186, 26);
        inversionBox->setBounds (1388, 702, 186, 26);
        rhythmBox->setBounds (1388, 750, 186, 26);

        bottomPanel = { 14, 790, 1572, 98 };
        for (int i = 0; i < 6; ++i) knobs[i]->setBounds (230 + i * 156, 796, 140, 90);
        expMidi.setBounds (1212, 840, 108, 40); dragMidi.setBounds (1330, 840, 132, 40); dragAudio.setBounds (1472, 840, 104, 40);
    }

private:
    struct Relay : public juce::AudioProcessorValueTreeState::Listener
    {
        std::function<void (const juce::String&)> fn;
        void parameterChanged (const juce::String& id, float) override { juce::MessageManager::callAsync ([f = fn, id] { if (f) f (id); }); }
    };

    HarmonizerProcessor& proc;
    hk::Palette pal;
    hk::Look look;
    hk::Btn prevB, nextB, presetB, favB, saveB, diceB, undoB, redoB, gearB, powerB;
    juce::OwnedArray<hk::Btn> styleBtns;
    hk::Btn cntMinus, cntPlus, lenMinus, lenPlus, genB, playB, stopB, bpmUp, bpmDown, regenB, varB, expMidi, quantB;
    hk::DragSource dragMidi, dragAudio;
    std::unique_ptr<hk::Switch> continuous, lockScale, midiOut, preview;
    std::unique_ptr<hk::Combo> scaleBox, keyBox, voicingBox, inversionBox, rhythmBox;
    std::unique_ptr<hk::HSlider> humanize, spread;
    juce::OwnedArray<hk::HSlider> sliders;
    juce::OwnedArray<hk::Knob> knobs;
    HHOrb orb;
    hk::PianoRoll roll;
    HHCards cards;
    Relay relay;
    std::unique_ptr<juce::TooltipWindow> tooltip;
    std::unique_ptr<juce::FileChooser> chooser;
    juce::Rectangle<int> presetBar, leftPanel, topPanel, progBox, scaleKeyBox, intelPanel, midPanel, outPanel, bottomPanel;
    double lastLoop = -1; bool regenPending = false; int regenCountdown = 0;

    void addBtn (hk::Btn& b, std::function<void()> click, std::function<void (juce::Graphics&, juce::Rectangle<float>, bool, bool)> draw)
    { b.onClick = std::move (click); b.draw = std::move (draw); content.addAndMakeVisible (b); }

    static std::function<void (juce::Graphics&, juce::Rectangle<float>, bool, bool)> pmDraw (bool plus)
    {
        return [plus] (juce::Graphics& g, juce::Rectangle<float> r, bool h, bool d)
        { hhui::softButton (g, r, h, d, false, 8); g.setColour (hhui::ink); const auto c = r.getCentre(); g.drawLine (c.x - 7, c.y, c.x + 7, c.y, 2.0f); if (plus) g.drawLine (c.x, c.y - 7, c.x, c.y + 7, 2.0f); };
    }
    static std::function<void (juce::Graphics&, juce::Rectangle<float>, bool, bool)> arrowDraw (bool up)
    {
        return [up] (juce::Graphics& g, juce::Rectangle<float> r, bool h, bool) { g.setColour (hhui::ink.withAlpha (h ? 1.0f : 0.7f)); juce::Path p; const auto c = r.getCentre();
            if (up) p.addTriangle (c.x - 5, c.y + 3, c.x + 5, c.y + 3, c.x, c.y - 4); else p.addTriangle (c.x - 5, c.y - 3, c.x + 5, c.y - 3, c.x, c.y + 4); g.fillPath (p); };
    }
    static std::function<void (juce::Graphics&, juce::Rectangle<float>, bool, bool)> exportDraw (juce::String label, int ic)
    {
        return [label, ic] (juce::Graphics& g, juce::Rectangle<float> r, bool h, bool d)
        {
            hhui::softButton (g, r, h, d, false, 10); g.setColour (hhui::ink);
            auto ir = juce::Rectangle<float> (r.getX() + 14, r.getCentreY() - 10, 20, 20);
            if (ic == 0) hk::icon::download (g, ir, 2.0f); else if (ic == 1) hk::icon::grip (g, ir.reduced (2)); else hk::icon::waveMark (g, ir, 1.6f);
            g.setFont (zfc::font (19.0f, true)); g.drawText (label, r.withTrimmedLeft (38), juce::Justification::centred);
        };
    }
    void valueBox (juce::Graphics& g, const juce::Component& minus, const juce::Component& plus, const juce::String& v)
    {
        auto r = juce::Rectangle<float> ((float) minus.getRight() + 2, (float) minus.getY(), (float) (plus.getX() - minus.getRight() - 4), (float) minus.getHeight());
        g.setColour (juce::Colours::white); g.fillRoundedRectangle (r, 6);
        g.setColour (juce::Colour (0x18000000)); g.drawRoundedRectangle (r, 6, 1.0f);
        g.setColour (hhui::ink); g.setFont (zfc::font (21.0f, true)); g.drawFittedText (v, r.toNearestInt(), juce::Justification::centred, 1);
    }

    void stepParam (const juce::String& id, int d)
    {
        auto* p = dynamic_cast<juce::AudioParameterChoice*> (proc.apvts.getParameter (id));
        const int v = juce::jlimit (0, p->choices.size() - 1, p->getIndex() + d);
        proc.setParam (id, (float) v);
    }

    void doGenerate() { proc.generate (! proc.on ("lockScale")); refreshAll(); }
    void randomKey()
    {
        proc.setParam ("key", 12); proc.setParam ("scale", 9);
        proc.generate (true); refreshAll();
    }

    void refreshAll()
    {
        cards.selected = juce::jlimit (0, juce::jmax (0, (int) proc.prog.size() - 1), cards.selected);
        if (std::abs (proc.loopBeats() - lastLoop) > 1e-6) { roll.fitToNotes (proc.loopBeats()); lastLoop = proc.loopBeats(); }
        roll.flats = proc.flats();
        content.repaint();
    }

    // al cambiar parametros que afectan las notas o la cantidad, se rehace (con un pequeno retraso para los arrastres)
    void onParam (const juce::String& id)
    {
        if (id == "power") { powerB.repaint(); return; }
        if (id == "style") { content.repaint(); return; }
        if (id == "count") { regenPending = true; regenCountdown = 4; return; }
        if (id == "beats") { proc.pushHistory(); static const double b[4] = { 1, 2, 4, 8 }; for (auto& c : proc.prog) c.beats = b[juce::jlimit (0, 3, proc.idx ("beats"))]; proc.rebuildNotes(); refreshAll(); return; }
        if (id == "key" || id == "scale")
        {
            // tonalidad fija nueva: se transpone / reconstruye en la nueva tonalidad
            regenPending = true; regenCountdown = 6; return;
        }
        if (id == "voicing" || id == "inversion" || id == "octave") { proc.pushHistory(); proc.engine.voiceAll (proc.prog, proc.settings()); proc.rebuildNotes(); refreshAll(); return; }
        if (id == "rhythm" || id == "velocity" || id == "strum" || id == "humanize") { regenNotesPending = true; notesCountdown = 4; return; }
    }
    bool regenNotesPending = false; int notesCountdown = 0;

    void timerCallback() override
    {
        roll.playBeat = proc.playBeat.load();
        roll.repaint();
        if (regenPending && --regenCountdown <= 0) { regenPending = false; proc.generate (false); refreshAll(); }
        if (regenNotesPending && --notesCountdown <= 0) { regenNotesPending = false; proc.pushHistory(); proc.rebuildNotes(); refreshAll(); }
        static int frame = 0;
        if (++frame % 3 == 0) { content.repaint (midPanel.getX(), midPanel.getY(), midPanel.getWidth(), 70); playB.repaint(); }
    }

    // ------------------------------------------------------------ menus
    void chordMenu (int i)
    {
        auto& c = proc.prog[(size_t) i];
        const bool fl = proc.flats();
        juce::PopupMenu m, q, inv, voi, oct, dur;
        const auto& Q = hk::qualities();
        for (int k = 0; k < (int) Q.size(); ++k) q.addItem (100 + k, hk::noteName (c.root, fl) + Q[(size_t) k].suffix, true, k == c.quality);
        inv.addItem (200, "Auto (global)", true, c.inversion < 0);
        const char* iv[] = { "Root position", "1st inversion", "2nd inversion", "3rd inversion" };
        for (int k = 0; k < 4; ++k) inv.addItem (201 + k, iv[k], k < (int) std::count_if (Q[(size_t) c.quality].iv.begin(), Q[(size_t) c.quality].iv.end(), [] (int x) { return x < 12; }), c.inversion == k);
        voi.addItem (300, "Global", true, c.voicing < 0);
        for (int k = 0; k < 7; ++k) voi.addItem (301 + k, hh::voicingNames()[k], true, c.voicing == k);
        for (int k = -2; k <= 2; ++k) oct.addItem (402 + k, (k > 0 ? "+" : "") + juce::String (k), true, c.octave == k);
        const double durs[] = { 1, 2, 4, 8 }; const char* dn[] = { "1 beat", "2 beats", "1 bar", "2 bars" };
        for (int k = 0; k < 4; ++k) dur.addItem (500 + k, dn[k], true, std::abs (c.beats - durs[k]) < 1e-6);
        m.addSectionHeader (hh::chordName (c, fl) + "   (" + c.roman + ")");
        m.addItem (1, "Play");
        m.addItem (2, "Regenerate this chord", ! c.locked);
        m.addItem (3, c.locked ? "Unlock" : "Lock");
        m.addSeparator();
        m.addSubMenu ("Quality", q, ! c.locked);
        m.addSubMenu ("Inversion", inv, ! c.locked);
        m.addSubMenu ("Voicing", voi, ! c.locked);
        m.addSubMenu ("Octave", oct, ! c.locked);
        m.addSubMenu ("Duration", dur);
        m.addSeparator();
        m.addItem (4, "Duplicate", proc.prog.size() < 8);
        m.addItem (5, "Delete", proc.prog.size() > 2);
        m.showMenuAsync (juce::PopupMenu::Options().withParentComponent (this), [this, i] (int r)
        {
            if (r == 0 || i >= (int) proc.prog.size()) return;
            auto s = proc.settings();
            auto& c = proc.prog[(size_t) i];
            if (r == 1) proc.audition (c.pitches);
            else if (r == 2) proc.regenerateChord (i);
            else if (r == 3) { proc.pushHistory(); c.locked = ! c.locked; }
            else if (r == 4) proc.duplicateChord (i);
            else if (r == 5) proc.deleteChord (i);
            else if (r >= 100 && r < 200) { proc.pushHistory(); proc.engine.setQuality (proc.prog, i, r - 100, s); proc.rebuildChordNotes (i); proc.audition (c.pitches); }
            else if (r >= 200 && r < 300) { proc.pushHistory(); c.inversion = r == 200 ? -1 : r - 201; proc.engine.revoice (proc.prog, i, s); proc.rebuildChordNotes (i); proc.audition (c.pitches); }
            else if (r >= 300 && r < 400) { proc.pushHistory(); c.voicing = r == 300 ? -1 : r - 301; proc.engine.revoice (proc.prog, i, s); proc.rebuildChordNotes (i); proc.audition (c.pitches); }
            else if (r >= 400 && r < 500) { proc.pushHistory(); c.octave = r - 402; proc.engine.revoice (proc.prog, i, s); proc.rebuildChordNotes (i); }
            else if (r >= 500) { const double durs[] = { 1, 2, 4, 8 }; proc.setChordBeats (i, durs[r - 500]); }
            refreshAll();
        });
    }

    juce::String gridName() const
    {
        const double g = roll.grid;
        if (std::abs (g - 1.0 / 3.0) < 1e-6) return "1/8T"; if (std::abs (g - 1.0 / 6.0) < 1e-6) return "1/16T";
        return "1/" + juce::String ((int) std::round (4.0 / g));
    }
    void quantMenu()
    {
        juce::PopupMenu m;
        const double grids[] = { 1, 0.5, 0.25, 0.125, 1.0 / 3.0, 1.0 / 6.0 }; const char* gn[] = { "1/4", "1/8", "1/16", "1/32", "1/8 T", "1/16 T" };
        for (int i = 0; i < 6; ++i) m.addItem (1 + i, "Grid " + juce::String (gn[i]), true, std::abs (roll.grid - grids[i]) < 1e-6);
        m.addSeparator();
        m.addItem (20, "Quantize selected notes (or all) to grid");
        m.addItem (21, "Quantize 50% (keep some feel)");
        m.showMenuAsync (juce::PopupMenu::Options().withParentComponent (this), [this, grids] (int r)
        {
            if (r >= 1 && r <= 6) { roll.grid = grids[r - 1]; quantB.repaint(); roll.repaint(); }
            else if (r == 20 || r == 21)
            {
                proc.pushHistory();
                hk::quantize (proc.notes, roll.grid, r == 20 ? 1.0f : 0.5f, true);
                proc.chordsFromNotes(); refreshAll();
            }
        });
    }

    void variationMenu()
    {
        juce::PopupMenu m;
        m.addItem (1, "Generate 10 variations");
        m.addSeparator();
        const bool fl = proc.flats();
        auto names = [fl] (const hh::Progression& p) { juce::String s; for (auto& c : p) s << hh::chordName (c, fl) << "  "; return s.trim(); };
        if (! proc.original.empty()) m.addItem (2, "Original:  " + names (proc.original));
        for (int i = 0; i < (int) proc.variations.size(); ++i) m.addItem (10 + i, "Variation " + juce::String (i + 1) + ":  " + names (proc.variations[(size_t) i]));
        m.showMenuAsync (juce::PopupMenu::Options().withParentComponent (this), [this] (int r)
        {
            if (r == 1) { proc.makeVariations (10); refreshAll(); variationMenu(); }
            else if (r == 2) { proc.loadVariation (-1); refreshAll(); }
            else if (r >= 10) { proc.loadVariation (r - 10); refreshAll(); }
        });
    }

    juce::File favFile() const { return proc.userDir().getChildFile ("favorites.txt"); }
    juce::StringArray favs() const { juce::StringArray s; s.addLines (favFile().loadFileAsString()); s.removeEmptyStrings(); return s; }
    bool isFav() const { return favs().contains (proc.currentName); }
    void toggleFav() { auto f = favs(); if (f.contains (proc.currentName)) f.removeString (proc.currentName); else f.add (proc.currentName); favFile().replaceWithText (f.joinIntoString ("\n")); favB.repaint(); }

    void applyPreset (int i) { proc.applyFactory (i); proc.generate (true); refreshAll(); }
    void stepPreset (int d)
    {
        const int n = (int) proc.factory.size();
        int cur = proc.getCurrentProgram(); cur = ((cur + d) % n + n) % n;
        applyPreset (cur);
    }
    void presetMenu()
    {
        juce::PopupMenu m; std::map<juce::String, juce::PopupMenu> cats;
        for (int i = 0; i < (int) proc.factory.size(); ++i) cats[proc.factory[(size_t) i].category].addItem (1 + i, proc.factory[(size_t) i].name, true, proc.currentName == proc.factory[(size_t) i].name);
        m.addSectionHeader ("Factory");
        for (auto& [c, sub] : cats) m.addSubMenu (c, sub);
        auto users = proc.userPresets();
        if (! users.isEmpty()) { m.addSectionHeader ("User"); for (int i = 0; i < users.size(); ++i) m.addItem (1000 + i, users[i]); }
        auto f = favs();
        if (! f.isEmpty()) { juce::PopupMenu fm; for (int i = 0; i < f.size(); ++i) fm.addItem (2000 + i, f[i]); m.addSubMenu ("Favorites", fm); }
        m.addSeparator(); m.addItem (3000, "Save current settings...");
        m.showMenuAsync (juce::PopupMenu::Options().withParentComponent (this), [this, users, f] (int r)
        {
            if (r <= 0) return;
            if (r < 1000) applyPreset (r - 1);
            else if (r < 2000) { if (proc.loadUser (users[r - 1000])) readBack(); }
            else if (r < 3000)
            {
                const auto name = f[r - 2000];
                for (int i = 0; i < (int) proc.factory.size(); ++i) if (proc.factory[(size_t) i].name == name) { applyPreset (i); return; }
                if (proc.loadUser (name)) readBack();
            }
            else savePreset();
        });
    }
    void readBack()
    {
        // los presets de usuario guardan tambien la progresion
        proc.setStateInformation (nullptr, 0);
        lastLoop = -1; refreshAll();
    }
    void savePreset()
    {
        auto* w = new juce::AlertWindow ("Save preset", "Name of the harmonic configuration (saves style, controls, key and the current progression):", juce::MessageBoxIconType::NoIcon);
        w->addTextEditor ("name", proc.currentName);
        w->addButton ("Save", 1, juce::KeyPress (juce::KeyPress::returnKey)); w->addButton ("Cancel", 0);
        w->enterModalState (true, juce::ModalCallbackFunction::create ([this, w] (int r)
        {
            if (r == 1) { proc.syncProg(); proc.saveUser (w->getTextEditorContents ("name")); content.repaint(); }
        }), true);
    }
    void settingsMenu()
    {
        juce::PopupMenu m;
        m.addItem (1, "Open MIDI folder");
        m.addItem (2, "Export MIDI to...");
        m.addItem (3, "Import MIDI file into the piano roll...");
        m.addSeparator();
        m.addItem (4, "Clear undo history");
        m.addSectionHeader ("Shortcuts: Del = delete | Ctrl+D = duplicate | Ctrl+Z / Ctrl+Y | arrows = move / transpose");
        m.addSectionHeader ("Mouse: Ctrl+wheel = zoom | Shift+wheel = scroll | Alt+drag = copy");
        m.showMenuAsync (juce::PopupMenu::Options().withParentComponent (this), [this] (int r)
        {
            if (r == 1) hk::midiFolder ("Harmonizer").revealToUser();
            else if (r == 2) exportMidi();
            else if (r == 3) importMidi();
            else if (r == 4) proc.history.clear();
        });
    }
    void exportMidi()
    {
        chooser = std::make_unique<juce::FileChooser> ("Export MIDI", hk::midiFolder ("Harmonizer").getChildFile ("Harmonizer.mid"), "*.mid");
        chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting,
            [this] (const juce::FileChooser& fc)
            {
                auto f = fc.getResult(); if (f == juce::File()) return;
                if (! f.hasFileExtension ("mid")) f = f.withFileExtension ("mid");
                hk::writeMidi (proc.notes, proc.exportBpm(), f, false, proc.presetLabel());
            });
    }
    void importMidi()
    {
        chooser = std::make_unique<juce::FileChooser> ("Import MIDI", hk::midiFolder ("Harmonizer"), "*.mid");
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this] (const juce::FileChooser& fc)
        {
            auto f = fc.getResult(); if (! f.existsAsFile()) return;
            auto n = hk::readMidi (f); if (n.empty()) return;
            proc.pushHistory(); proc.notes = n; proc.chordsFromNotes(); roll.fitToNotes (proc.loopBeats()); refreshAll();
        });
    }
};
