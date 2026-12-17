#pragma once
#include "ZFCustomUI.h"
#include "Processor.h"

// =====================================================================================
//  ZFIVECHOPPER: metal negro rayado con un color de tema (azul, rojo, marron, naranja,
//  rosa o violeta). Casillas con la forma de onda de cada slice; en MANUAL se editan con clic.
// =====================================================================================
namespace zfchop
{
    inline juce::Colour themeColour (int i)
    {
        const juce::uint32 c[6] = { 0xff3d8bff, 0xffe8413a, 0xffc07a3e, 0xffff7d1f, 0xffff4fa8, 0xffa463ff };
        return juce::Colour (c[juce::jlimit (0, 5, i)]);
    }
}

// casillas del patron
class ChopTiles : public juce::Component
{
public:
    ChopTiles (ChopShopProcessor& p, zfu::Look& l) : proc (p), look (l) {}
    std::function<void()> onEdit;

    juce::Rectangle<float> tile (int i, int n) const
    {
        auto r = getLocalBounds().toFloat().reduced (14, 14);
        const int rows = n > 16 ? 2 : 1, perRow = n / rows;
        const float w = r.getWidth() / perRow, h = r.getHeight() / rows;
        return { r.getX() + (i % perRow) * w + 3, r.getY() + (i / perRow) * h + 3, w - 6, h - 6 };
    }
    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        g.setColour (juce::Colour (0xcc07080b)); g.fillRoundedRectangle (r, 8);
        g.setColour (juce::Colour (0xff23252c)); g.drawRoundedRectangle (r.reduced (0.5f), 8, 1.2f);
        const int n = proc.numSlicesNow.load(), cur = proc.curSlice.load();
        const bool manual = proc.idx ("detect") == 2;
        for (int i = 0; i < n; ++i)
        {
            const auto& st = manual ? proc.manual[i] : proc.pattern[i];
            auto c = tile (i, n);
            const bool on = i == cur;
            g.setColour (on ? look.accent.withAlpha (0.22f) : juce::Colour (0xff0e1014)); g.fillRoundedRectangle (c, 5);
            if (on) { g.setColour (look.accent.withAlpha (0.25f)); g.drawRoundedRectangle (c.expanded (2), 6, 4.0f); }
            g.setColour (on ? look.accent : juce::Colour (0xff272a32)); g.drawRoundedRectangle (c, 5, on ? 1.8f : 1.0f);
            const float numH = juce::jmin (26.0f, c.getHeight() * 0.22f);
            g.setColour (on ? juce::Colours::white : look.text.withAlpha (0.85f));
            g.setFont (zfc::font (numH, true));
            g.drawText (st.mute ? "-" : juce::String (st.src + 1), c.withHeight (numH + 10), juce::Justification::centred);
            // forma de onda del slice fuente
            auto wv = c.withTrimmedTop (numH + 10).reduced (6, 8);
            if (! st.mute && wv.getHeight() > 6)
            {
                const int P = ChopShopProcessor::wavePts;
                const int a = st.src * P / n, b = (st.src + 1) * P / n;
                const int cols = juce::jmax (2, (int) wv.getWidth());
                juce::Path p;
                for (int k = 0; k < cols; ++k)
                {
                    float t = (float) k / (cols - 1);
                    if (st.rev) t = 1.0f - t;
                    const int idx = juce::jlimit (0, P - 1, a + (int) (t * (b - a - 1)));
                    const float v = juce::jmin (1.0f, proc.wave[idx].load() * 1.4f);
                    const float x = wv.getX() + k, h = v * wv.getHeight() * 0.5f;
                    p.addRectangle (x, wv.getCentreY() - h, 1.0f, juce::jmax (1.0f, h * 2));
                }
                g.setColour (on ? look.accent.brighter (0.3f) : look.text.withAlpha (0.55f));
                g.fillPath (p);
                g.setColour ((on ? look.accent : look.dim).withAlpha (0.5f)); g.drawHorizontalLine ((int) wv.getCentreY(), wv.getX(), wv.getRight());
            }
            // etiquetas de efecto
            juce::String tag = juce::String (st.rev ? "R " : "") + (st.half ? "1/2 " : "") + (st.stut > 1 ? "x" + juce::String (st.stut) : "");
            if (tag.isNotEmpty())
            {
                g.setColour (look.accent.brighter (0.2f)); g.setFont (zfc::font (juce::jmin (13.0f, c.getWidth() * 0.22f), true));
                g.drawText (tag.trim(), c.reduced (5, 3), juce::Justification::bottomRight);
            }
        }
        if (manual)
        {
            g.setColour (look.dim); g.setFont (zfc::font (12.0f, true));
            g.drawText ("MANUAL: CLIC EN UNA CASILLA PARA EDITARLA", r.reduced (14, 1).withTrimmedTop (r.getHeight() - 14), juce::Justification::centredRight);
        }
    }
    void mouseUp (const juce::MouseEvent& e) override
    {
        const int n = proc.numSlicesNow.load();
        for (int i = 0; i < n; ++i)
            if (tile (i, n).contains (e.position))
            {
                // editar a mano: si no estaba en MANUAL, se copia el patron actual
                if (proc.idx ("detect") != 2)
                {
                    proc.copyPatternToManual();
                    auto* p = proc.apvts.getParameter ("detect");
                    p->beginChangeGesture(); p->setValueNotifyingHost (p->convertTo0to1 (2.0f)); p->endChangeGesture();
                }
                auto& st = proc.manual[i];
                juce::PopupMenu m, srcMenu;
                for (int k = 0; k < n; ++k) srcMenu.addItem (100 + k, "Slice " + juce::String (k + 1), true, st.src == k);
                m.addSectionHeader ("CASILLA " + juce::String (i + 1));
                m.addSubMenu ("Que slice suena", srcMenu);
                m.addItem (1, "Al reves", true, st.rev);
                m.addItem (2, "Media velocidad", true, st.half);
                m.addItem (3, "Stutter x2", true, st.stut == 2);
                m.addItem (4, "Stutter x4", true, st.stut == 4);
                m.addItem (5, "Silencio", true, st.mute);
                m.addSeparator();
                m.addItem (6, "Volver a como estaba (slice " + juce::String (i + 1) + " normal)");
                m.setLookAndFeel (&look);
                m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withTargetScreenArea (localAreaToGlobal (tile (i, n).toNearestInt())),
                    [this, i] (int res)
                    {
                        if (res == 0) return;
                        auto& s2 = proc.manual[i];
                        if (res >= 100) s2.src = res - 100;
                        if (res == 1) s2.rev = ! s2.rev;
                        if (res == 2) s2.half = ! s2.half;
                        if (res == 3) s2.stut = s2.stut == 2 ? 1 : 2;
                        if (res == 4) s2.stut = s2.stut == 4 ? 1 : 4;
                        if (res == 5) s2.mute = ! s2.mute;
                        if (res == 6) s2 = { i, false, false, 1, false };
                        proc.saveManual();
                        repaint();
                    });
                return;
            }
    }
private:
    ChopShopProcessor& proc;
    zfu::Look& look;
};

class ChopShopEditor : public zf::EditorBase
{
public:
    explicit ChopShopEditor (ChopShopProcessor& p)
        : EditorBase (p, "ZFIVECHOPPER", "auto chopper", {}, 1600, 900, 0.0f), proc (p), tiles (p, look)
    {
        header.showTitle = false;
        header.hideButtonsForCustom (false);
        look.style = zfu::KnobStyle::knurled;
        auto& st = p.apvts;
        auto knob = [&] (const char* id, const char* name, bool bip = false, float nameH = 15.0f)
        {
            auto* k = knobs.add (new zfu::CKnob (st, id, look, name, bip));
            k->nameH = nameH; content.addAndMakeVisible (k); return k;
        };
        kInput = knob ("input", "INPUT", true, 18.0f);
        kDrive = knob ("drive", "DRIVE", false, 18.0f);
        for (auto [id, nm] : std::initializer_list<std::pair<const char*, const char*>> { { "revP", "REVERSE" }, { "halfP", "HALF SPEED" }, { "repP", "REPEAT" }, { "stutP", "STUTTER" }, { "muteP", "GAPS" }, { "fade", "FADE" }, { "mix", "MIX" }, { "output", "OUTPUT" } })
            fx.add (knob (id, nm, juce::String (id) == "output"));
        kPattern = knob ("seed", "PATTERN"); kPattern->showValue = false;
        kThr = knob ("cThr", "THRESH"); kRatio = knob ("cRatio", "RATIO");
        kHigh = knob ("eqHigh", "HIGH", true); kMid = knob ("eqMid", "MID", true); kLow = knob ("eqLow", "LOW", true);
        for (auto* k : { kThr, kRatio }) k->showValue = false;
        for (auto* k : { kHigh, kMid, kLow }) { k->showName = false; k->showValue = false; }

        auto buttons = [&] (const char* id, juce::StringArray lab = {}, bool vertical = false)
        {
            auto* b = btns.add (new zfu::CButtons (st, id, look, lab));
            b->vertical = vertical; content.addAndMakeVisible (b); return b;
        };
        bBars = buttons ("bars"); bSlices = buttons ("slices"); bCut = buttons ("detect");
        bOrder = buttons ("order", {}, true);
        bHpf = buttons ("hpf", { "HPF" }); bLpf = buttons ("lpf", { "LPF" });
        bTape = buttons ("tape", { "" }); bNew = buttons ("newEach", { "NEW EVERY CYCLE" });
        for (auto* b : { bHpf, bLpf, bTape, bNew }) b->toggleMode = true;
        for (auto* b : { bHpf, bLpf }) b->fontH = 17.0f;
        bBars->fontH = bSlices->fontH = bCut->fontH = bOrder->fontH = 15.0f;
        bNew->fontH = 12.0f;

        power = std::make_unique<zfu::PowerButton> (st, "power", look);
        content.addAndMakeVisible (*power);
        regen.onClick = [this] { proc.regenerate.store (true); };
        content.addAndMakeVisible (regen);
        content.addAndMakeVisible (tiles);

        themeBox.addItemList ({ "AZUL", "ROJO", "MARRON", "NARANJA", "ROSA", "VIOLETA" }, 1);
        themeBox.setLookAndFeel (&look);
        themeAtt = std::make_unique<zf::CA> (st, "theme", themeBox);
        themeBox.onChange = [this] { applyTheme(); };
        content.addAndMakeVisible (themeBox);
        applyTheme();
        layoutContent();
    }
    ~ChopShopEditor() override { themeBox.setLookAndFeel (nullptr); }

    void applyTheme()
    {
        const int t = proc.idx ("theme");
        if (t == lastTheme) return;
        lastTheme = t;
        look.accent = zfchop::themeColour (t);
        look.text = juce::Colour (0xffe8eaf0); look.dim = juce::Colour (0xff7e828c);
        look.refresh();
        zfc::accent = look.accent; zfc::onFill = look.accent;
        texture = zfu::metalTexture (baseW, baseH, look.accent, 1.0f, 11);
        repaint(); content.repaint();
        for (auto* c : content.getChildren()) c->repaint();
    }

    void tick() override
    {
        applyTheme();
        const float target = juce::jlimit (-20.0f, 3.0f, proc.vuDb.load() + 18.0f);   // 0 VU = -18 dBFS RMS
        vu += (target - vu) * 0.25f;
        tiles.repaint();
        repaint (vuArea.toNearestInt().expanded (4));
        repaint (infoArea.toNearestInt());
    }

    void paintContent (juce::Graphics& g) override
    {
        const float W = (float) baseW, H = (float) baseH;
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff121419), W * 0.5f, H * 0.3f, juce::Colour (0xff050608), 0, H, true));
        g.fillAll();
        g.drawImageAt (texture, 0, 0);
        g.setColour (juce::Colour (0xff2a2d35)); g.drawRect (juce::Rectangle<float> (6, 6, W - 12, H - 12), 1.5f);
        // titulo con brillo metalico
        {
            auto tr = juce::Rectangle<float> (0, 12, W, 86);
            g.setFont (zfc::serif (84.0f, true, 0.0f));
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xfff4f5f8), 0, tr.getY() + 10, juce::Colour (0xff8d929c), 0, tr.getBottom(), false));
            zfu::italicText (g, "ZFIVECHOPPER", tr, juce::Justification::centred, 0.22f);
            g.setColour (look.accent.withAlpha (0.5f)); g.fillRect (W * 0.5f - 160, tr.getBottom() + 2, 320.0f, 1.5f);
        }
        // paneles laterales atornillados
        for (auto r : { leftPanel, rightPanel })
        {
            g.setColour (juce::Colour (0xd008090c)); g.fillRoundedRectangle (r, 10);
            g.setColour (juce::Colour (0xff2b2e36)); g.drawRoundedRectangle (r, 10, 1.5f);
            for (auto pt : { r.getTopLeft() + juce::Point<float> (18, 18), r.getTopRight() + juce::Point<float> (-18, 18), r.getBottomLeft() + juce::Point<float> (18, -18), r.getBottomRight() + juce::Point<float> (-18, -18) })
                zfu::screw (g, pt, 7.0f);
        }
        // paneles centrales
        auto box = [&] (juce::Rectangle<float> r, const juce::String& t)
        {
            g.setColour (juce::Colour (0xcc0a0b0f)); g.fillRoundedRectangle (r, 9);
            g.setColour (juce::Colour (0xff262931)); g.drawRoundedRectangle (r, 9, 1.3f);
            if (t.isNotEmpty())
            {
                g.setColour (look.accent); g.fillEllipse (r.getX() + 20, r.getY() + 21, 7, 7);
                g.setColour (look.text); g.setFont (zfc::font (24.0f, false, 0.04f));
                zfu::italicText (g, t, juce::Rectangle<float> (r.getX() + 38, r.getY() + 8, 300, 34), juce::Justification::centredLeft, 0.18f);
            }
        };
        box (loopPanel, "LOOP"); box (orderPanel, "ORDER"); box (fxPanel, "CHOP FX"); box (outPanel, "OUTPUT");
        // separadores de CHOP FX
        g.setColour (juce::Colour (0xff23262d));
        for (int i = 1; i < 5; ++i) { const float x = fx[i]->getX() - 2.0f; g.drawVerticalLine ((int) x, fx[0]->getY() + 10.0f, fx[0]->getBottom() - 10.0f); }
        g.drawVerticalLine ((int) (fx[6]->getX() - 2.0f), fx[0]->getY() + 10.0f, fx[0]->getBottom() - 10.0f);
        // etiquetas
        g.setColour (look.text.withAlpha (0.85f)); g.setFont (zfc::font (15.0f, true));
        g.drawText ("SLICES", bSlices->getBounds().toFloat().translated (0, -24).withHeight (20), juce::Justification::centred);
        g.drawText ("CUT MODE", bCut->getBounds().toFloat().translated (0, -24).withHeight (20), juce::Justification::centred);
        g.setFont (zfc::font (20.0f, true));
        g.drawText ("TAPE", juce::Rectangle<float> (leftPanel.getX(), bTape->getY() - 34.0f, leftPanel.getWidth(), 24), juce::Justification::centred);
        g.drawText ("COMP", juce::Rectangle<float> (rightPanel.getX(), kThr->getY() - 34.0f, rightPanel.getWidth(), 26), juce::Justification::centred);
        g.drawText ("EQ", juce::Rectangle<float> (rightPanel.getX(), kHigh->getY() - 36.0f, rightPanel.getWidth(), 26), juce::Justification::centred);
        g.setFont (zfc::font (15.0f, true));
        g.drawText ("THRESH", kThr->getBounds().toFloat().withTop (kThr->getBottom() - 18.0f), juce::Justification::centred);
        g.drawText ("RATIO", kRatio->getBounds().toFloat().withTop (kRatio->getBottom() - 18.0f), juce::Justification::centred);
        g.drawText ("THEME", themeBox.getBounds().toFloat().translated (0, -22).withHeight (18), juce::Justification::centred);
        // escalas del INPUT y DRIVE
        g.setFont (zfc::font (13.0f, false)); g.setColour (look.dim);
        g.drawText ("-24", kInput->getBounds().toFloat().withTop (kInput->getBottom() - 20.0f).withWidth (50), juce::Justification::centred);
        g.drawText ("+24", kInput->getBounds().toFloat().withTop (kInput->getBottom() - 20.0f).withLeft (kInput->getRight() - 50.0f), juce::Justification::centred);
        // EQ: valor y simbolo de cada banda
        for (auto [k, nm] : std::initializer_list<std::pair<zfu::CKnob*, const char*>> { { kHigh, "HIGH" }, { kMid, "MID" }, { kLow, "LOW" } })
        {
            auto lr = juce::Rectangle<float> ((float) k->getRight() + 6, (float) k->getY(), 120, (float) k->getHeight());
            g.setColour (look.text); g.setFont (zfc::font (16.0f, true));
            g.drawText (juce::String ("- ") + nm, lr.removeFromTop (lr.getHeight() * 0.55f), juce::Justification::bottomLeft);
            g.setColour (look.dim); g.setFont (zfc::mono (12.0f));
            g.drawText (k->param->getCurrentValueAsText(), lr, juce::Justification::topLeft);
        }
        // info de entrada
        g.setColour (juce::Colour (0xff0b0c10)); g.fillRoundedRectangle (infoArea, 6);
        g.setColour (juce::Colour (0xff2a2c34)); g.drawRoundedRectangle (infoArea, 6, 1.2f);
        g.setColour (look.accent); g.setFont (zfc::font (16.0f, true));
        g.drawText ("INPUT EN VIVO", infoArea.reduced (16, 0), juce::Justification::centredLeft);
        g.setColour (look.text);
        g.drawText (juce::String (juce::roundToInt (proc.bpmNow)) + " BPM   |   " + proc.apvts.getParameter ("bars")->getCurrentValueAsText()
                    + " / " + juce::String (proc.numSlicesNow.load()), infoArea.reduced (16, 0), juce::Justification::centredRight);
        // icono de "nuevo patron"
        {
            auto rc = regen.getBounds().toFloat();
            g.setColour (juce::Colour (0xff0e0f13)); g.fillRoundedRectangle (rc, 6);
            g.setColour (juce::Colour (0xff2a2c34)); g.drawRoundedRectangle (rc, 6, 1.2f);
            juce::Path a; const auto c = rc.getCentre(); const float rr = rc.getWidth() * 0.26f;
            a.addCentredArc (c.x, c.y, rr, rr, 0, 0.5f, juce::MathConstants<float>::twoPi - 0.4f, true);
            g.setColour (look.text); g.strokePath (a, juce::PathStrokeType (2.0f));
            juce::Path h; h.addTriangle (c.x + rr * 0.2f, c.y - rr - 4, c.x + rr * 0.2f, c.y - rr + 4, c.x + rr * 0.9f, c.y - rr);
            g.fillPath (h);
        }
        // VU
        drawVU (g);
    }

    void drawVU (juce::Graphics& g)
    {
        auto r = vuArea;
        g.setColour (juce::Colours::black); g.fillRoundedRectangle (r.expanded (4), 8);
        g.setGradientFill (juce::ColourGradient (look.accent.withAlpha (0.35f).interpolatedWith (juce::Colour (0xff0a1628), 0.6f), r.getCentreX(), r.getY(), juce::Colour (0xff04070d), r.getCentreX(), r.getBottom(), false));
        g.fillRoundedRectangle (r, 6);
        const auto pv = juce::Point<float> (r.getCentreX(), r.getBottom() + r.getHeight() * 0.35f);
        const float rad = r.getHeight() * 1.05f, A = 0.62f;
        auto mapDb = [&] (float db) { const float lin = std::pow (10.0f, db / 20.0f); return juce::jmap ((lin - 0.1f) / (1.4125f - 0.1f), -A, A); };
        auto at = [&] (float a, float rr) { return juce::Point<float> (pv.x + std::sin (a) * rr, pv.y - std::cos (a) * rr); };
        g.saveState(); g.reduceClipRegion (r.toNearestInt());
        juce::Path arc; for (int i = 0; i <= 40; ++i) { auto p = at (-A + 2 * A * i / 40.0f, rad * 0.78f); if (i == 0) arc.startNewSubPath (p); else arc.lineTo (p); }
        g.setColour (look.accent.brighter (0.4f)); g.strokePath (arc, juce::PathStrokeType (1.4f));
        g.setFont (zfc::font (11.0f, true));
        for (float m : { -20.0f, -10.0f, -5.0f, -3.0f, -1.0f, 0.0f, 1.0f, 2.0f, 3.0f })
        {
            const float a = mapDb (m);
            g.setColour (m > 0 ? juce::Colour (0xffff5a4a) : look.accent.brighter (0.5f));
            g.drawLine ({ at (a, rad * 0.78f), at (a, rad * 0.85f) }, 1.4f);
            auto p = at (a, rad * 0.93f);
            g.drawText (m > 0 ? "+" + juce::String ((int) m) : juce::String ((int) m), juce::Rectangle<float> (p.x - 14, p.y - 7, 28, 14), juce::Justification::centred);
        }
        g.setColour (juce::Colours::white.withAlpha (0.9f));
        g.drawLine ({ pv, at (mapDb (vu), rad * 0.9f) }, 1.8f);
        g.restoreState();
        g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.12f), r.getX(), r.getY(), juce::Colours::transparentWhite, r.getX(), r.getCentreY(), false));
        g.fillRoundedRectangle (r.withHeight (r.getHeight() * 0.5f), 6);
    }

    void layoutContent() override
    {
        leftPanel = { 24, 108, 222, 766 };
        rightPanel = { 1354, 108, 222, 766 };
        header.setBounds (790, 118, 548, 58);
        infoArea = { 270, 126, 500, 44 };
        power->setBounds (36, 22, 58, 58);
        kInput->setBounds (40, 140, 190, 230);
        bHpf->setBounds (44, 398, 90, 42); bLpf->setBounds (136, 398, 90, 42);
        kDrive->setBounds (40, 470, 190, 220);
        bTape->setBounds (105, 760, 60, 42);
        tiles.setBounds (266, 190, 1070, 182);
        loopPanel = { 266, 388, 580, 240 }; orderPanel = { 866, 388, 470, 240 };
        fxPanel = { 266, 646, 662, 228 }; outPanel = { 946, 646, 390, 228 };
        bBars->setBounds (290, 440, 530, 36);
        bSlices->setBounds (290, 508, 530, 36);
        bCut->setBounds (290, 576, 530, 36);
        kPattern->setBounds (890, 430, 170, 190);
        bOrder->setBounds (1100, 438, 170, 180);
        regen.setBounds (1278, 400, 46, 40);
        bNew->setBounds (1100, 400, 170, 30);
        for (int i = 0; i < 5; ++i) fx[i]->setBounds (280 + i * 128, 690, 124, 176);
        for (int i = 5; i < 8; ++i) fx[i]->setBounds (956 + (i - 5) * 126, 690, 124, 176);
        vuArea = { 1372, 132, 186, 120 };
        kThr->setBounds (1366, 318, 100, 120); kRatio->setBounds (1464, 318, 100, 120);
        kHigh->setBounds (1372, 506, 82, 82); kMid->setBounds (1372, 596, 82, 82); kLow->setBounds (1372, 686, 82, 82);
        themeBox.setBounds (1374, 810, 182, 34);
        for (auto* k : { kThr, kRatio }) { k->nameH = 0; k->showName = false; }
    }

private:
    ChopShopProcessor& proc;
    zfu::Look look;
    ChopTiles tiles;
    juce::OwnedArray<zfu::CKnob> knobs;
    juce::Array<zfu::CKnob*> fx;
    zfu::CKnob *kInput, *kDrive, *kPattern, *kThr, *kRatio, *kHigh, *kMid, *kLow;
    juce::OwnedArray<zfu::CButtons> btns;
    zfu::CButtons *bBars, *bSlices, *bCut, *bOrder, *bHpf, *bLpf, *bTape, *bNew;
    std::unique_ptr<zfu::PowerButton> power;
    zfu::ClickArea regen;
    juce::ComboBox themeBox; std::unique_ptr<zf::CA> themeAtt;
    juce::Image texture;
    juce::Rectangle<float> leftPanel, rightPanel, loopPanel, orderPanel, fxPanel, outPanel, vuArea, infoArea;
    float vu = -20.0f;
    int lastTheme = -1;
};
