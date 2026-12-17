#pragma once
#include "ZFEditor.h"
#include "Processor.h"

// =====================================================================================
//  MULTIPLEMODULE: diseno de Lucas (imagen 4). Barra lateral, cadena de modulos con iconos,
//  secciones con punto rojo, curva de EQ con puntos arrastrables y lista de saturacion.
// =====================================================================================
namespace mm
{
    const juce::Colour red   { 0xffd2202a };
    const juce::Colour red2  { 0xff7a0f16 };
    const juce::Colour box   { 0xff0b0b0c };
    const juce::Colour edge  { 0xff2c2c30 };
    const juce::Colour txt   { 0xfff1eee8 };
    const juce::Colour sub   { 0xffa9a4a0 };

    inline void panel (juce::Graphics& g, juce::Rectangle<float> r)
    {
        g.setColour (box); g.fillRoundedRectangle (r, 12.0f);
        g.setColour (edge); g.drawRoundedRectangle (r.reduced (0.5f), 12.0f, 1.2f);
    }
    inline void title (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& t)
    {
        g.setColour (red); g.fillEllipse (r.getX() + 18, r.getY() + 22, 12, 12);
        g.setColour (txt); g.setFont (zfc::serif (22.0f, true));
        g.drawText (t, juce::Rectangle<float> (r.getX() + 38, r.getY() + 12, 300, 32), juce::Justification::centredLeft);
    }

    // ---- iconos vectoriales de la cadena
    inline void icon (juce::Graphics& g, int kind, juce::Rectangle<float> r, juce::Colour c)
    {
        g.setColour (c);
        const auto ce = r.getCentre();
        juce::Path p;
        switch (kind)
        {
            case 0: // PRE: forma de onda
                for (int i = 0; i <= 40; ++i)
                {
                    const float x = r.getX() + r.getWidth() * i / 40.0f;
                    const float a = std::sin (i * 0.9f) * r.getHeight() * 0.42f * std::sin (juce::MathConstants<float>::pi * i / 40.0f);
                    if (i == 0) p.startNewSubPath (x, ce.y); else p.lineTo (x, ce.y - a);
                }
                g.strokePath (p, juce::PathStrokeType (1.8f));
                break;
            case 1: // GATE: pulso cuadrado (abre / cierra)
            {
                const float x0 = r.getX(), w = r.getWidth(), yT = r.getY() + 3, yB = r.getBottom() - 3;
                p.startNewSubPath (x0, yB); p.lineTo (x0 + w * 0.2f, yB); p.lineTo (x0 + w * 0.2f, yT); p.lineTo (x0 + w * 0.55f, yT);
                p.lineTo (x0 + w * 0.55f, yB); p.lineTo (x0 + w * 0.7f, yB); p.lineTo (x0 + w * 0.7f, ce.y); p.lineTo (x0 + w * 0.85f, ce.y); p.lineTo (x0 + w * 0.85f, yB); p.lineTo (x0 + w, yB);
                g.strokePath (p, juce::PathStrokeType (1.8f));
                break;
            }
            case 2: // COMP: medidor
            {
                const float R = r.getHeight() * 0.75f;
                p.addCentredArc (ce.x, r.getBottom(), R, R, 0, -1.2f, 1.2f, true);
                g.strokePath (p, juce::PathStrokeType (1.8f));
                for (int i = 0; i <= 4; ++i)
                {
                    const float a = -1.2f + 2.4f * i / 4.0f;
                    g.drawLine (ce.x + std::sin (a) * R * 0.8f, r.getBottom() - std::cos (a) * R * 0.8f, ce.x + std::sin (a) * R, r.getBottom() - std::cos (a) * R, 1.2f);
                }
                g.drawLine (ce.x, r.getBottom(), ce.x + R * 0.45f, r.getBottom() - R * 0.55f, 2.0f);
                break;
            }
            case 3: // EQ: faders
                for (int i = 0; i < 3; ++i)
                {
                    const float y = r.getY() + r.getHeight() * (0.2f + 0.3f * i);
                    g.drawLine (r.getX() + r.getWidth() * 0.15f, y, r.getRight() - r.getWidth() * 0.15f, y, 1.6f);
                    const float kx = r.getX() + r.getWidth() * (0.3f + 0.2f * ((i * 7) % 3));
                    g.fillEllipse (kx - 3.5f, y - 3.5f, 7, 7);
                }
                break;
            case 4: // SAT: tres circulos
                for (int i = -1; i <= 1; ++i)
                    g.drawEllipse (ce.x + i * r.getHeight() * 0.45f - r.getHeight() * 0.32f, ce.y - r.getHeight() * 0.32f, r.getHeight() * 0.64f, r.getHeight() * 0.64f, 1.8f);
                break;
            default: // OUT: rombo + parlante
            {
                const float s = r.getHeight() * 0.38f;
                p.startNewSubPath (ce.x - s * 1.8f, ce.y); p.lineTo (ce.x - s * 0.9f, ce.y - s); p.lineTo (ce.x, ce.y); p.lineTo (ce.x - s * 0.9f, ce.y + s); p.closeSubPath();
                g.strokePath (p, juce::PathStrokeType (1.8f));
                juce::Path sp;
                sp.startNewSubPath (ce.x + s * 0.3f, ce.y - s * 0.4f); sp.lineTo (ce.x + s * 0.8f, ce.y - s * 0.4f); sp.lineTo (ce.x + s * 1.4f, ce.y - s);
                sp.lineTo (ce.x + s * 1.4f, ce.y + s); sp.lineTo (ce.x + s * 0.8f, ce.y + s * 0.4f); sp.lineTo (ce.x + s * 0.3f, ce.y + s * 0.4f); sp.closeSubPath();
                g.strokePath (sp, juce::PathStrokeType (1.8f));
                break;
            }
        }
    }
}

// ---- boton rojo / oscuro con icono de encendido opcional (GATE ON, COMP ON, PHASE, estilos)
struct MMButton : public juce::Component, private juce::AudioProcessorValueTreeState::Listener, private juce::AsyncUpdater
{
    juce::AudioProcessorValueTreeState& st; juce::String pid; juce::String text; int choiceIndex; bool power;
    MMButton (juce::AudioProcessorValueTreeState& s, juce::String id, juce::String t, int choice = -1, bool pwr = false)
        : st (s), pid (std::move (id)), text (std::move (t)), choiceIndex (choice), power (pwr)
    { st.addParameterListener (pid, this); }
    ~MMButton() override { st.removeParameterListener (pid, this); cancelPendingUpdate(); }
    void parameterChanged (const juce::String&, float) override { triggerAsyncUpdate(); }
    void handleAsyncUpdate() override { repaint(); }
    bool isOn() const
    {
        auto* p = st.getParameter (pid);
        const float v = p->convertFrom0to1 (p->getValue());
        return choiceIndex >= 0 ? (int) std::lround (v) == choiceIndex : v > 0.5f;
    }
    void mouseUp (const juce::MouseEvent& e) override
    {
        if (! getLocalBounds().contains (e.getPosition())) return;
        auto* p = st.getParameter (pid);
        p->beginChangeGesture();
        p->setValueNotifyingHost (choiceIndex >= 0 ? p->convertTo0to1 ((float) choiceIndex) : (isOn() ? 0.0f : 1.0f));
        p->endChangeGesture();
    }
    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat().reduced (1);
        const bool on = isOn();
        if (on && ! power) { g.setGradientFill (juce::ColourGradient (mm::red, r.getX(), r.getY(), mm::red2, r.getX(), r.getBottom(), false)); g.fillRoundedRectangle (r, 6); }
        else { g.setColour (juce::Colour (0xff111113)); g.fillRoundedRectangle (r, 6); }
        g.setColour (on && ! power ? mm::red.brighter (0.2f) : mm::edge); g.drawRoundedRectangle (r, 6, 1.2f);
        auto tr = r;
        if (power)
        {
            auto ic = tr.removeFromLeft (r.getHeight()).reduced (r.getHeight() * 0.28f);
            g.setColour (on ? mm::red : mm::sub);
            juce::Path p; p.addCentredArc (ic.getCentreX(), ic.getCentreY(), ic.getWidth() * 0.5f, ic.getWidth() * 0.5f, 0, 0.6f, juce::MathConstants<float>::twoPi - 0.6f, true);
            g.strokePath (p, juce::PathStrokeType (2.0f));
            g.drawLine (ic.getCentreX(), ic.getY() - 1, ic.getCentreX(), ic.getCentreY(), 2.0f);
            tr.removeFromRight (r.getHeight() * 0.5f);
        }
        g.setColour (mm::txt); g.setFont (zfc::serif (juce::jmin (17.0f, r.getHeight() * 0.55f), true));
        g.drawText (text, tr, juce::Justification::centred);
    }
};

// ---- boton simple (barra lateral, bandas, presets) con tipografia serif
struct MMNav : public juce::Component
{
    juce::String text; std::function<bool()> selected; std::function<void()> onClick; bool side = false;
    MMNav (juce::String t, bool isSide) : text (std::move (t)), side (isSide) {}
    void mouseUp (const juce::MouseEvent& e) override { if (getLocalBounds().contains (e.getPosition()) && onClick) onClick(); }
    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { repaint(); }
    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat().reduced (1);
        const bool on = selected && selected();
        if (on) { g.setGradientFill (juce::ColourGradient (mm::red, r.getX(), r.getY(), mm::red2, r.getX(), r.getBottom(), false)); g.fillRoundedRectangle (r, 6); }
        else if (! side || isMouseOver()) { g.setColour (juce::Colour (isMouseOver() ? 0xff18181b : 0xff111113)); g.fillRoundedRectangle (r, 6); }
        if (! side || on) { g.setColour (on ? mm::red.brighter (0.2f) : mm::edge); g.drawRoundedRectangle (r, 6, 1.2f); }
        g.setColour (on ? mm::txt : (side ? mm::sub : mm::txt));
        g.setFont (zfc::serif (side ? 18.0f : juce::jmin (17.0f, r.getHeight() * 0.55f), true, side ? 0.12f : 0.0f));
        if (side) g.drawText (text, r.withTrimmedLeft (22), juce::Justification::centredLeft);
        else g.drawFittedText (text, r.reduced (4, 0).toNearestInt(), juce::Justification::centred, 1);
    }
};

// ---- curva de EQ con 4 puntos arrastrables
struct MMEq : public juce::Component
{
    MultipleModuleProcessor& proc; int sel = 0, drag = -1;
    explicit MMEq (MultipleModuleProcessor& p) : proc (p) {}
    const char* gId[4] = { "eLowG", "eLmG", "eHmG", "eHighG" };
    const char* fId[4] = { "eLowF", "eLmF", "eHmF", "eHighF" };
    juce::Rectangle<float> plot() const { return getLocalBounds().toFloat().reduced (44, 10).withTrimmedBottom (22); }
    float xOf (double f) const { auto p = plot(); return p.getX() + p.getWidth() * (float) (std::log (f / 20.0) / std::log (1000.0)); }
    double fOf (float x) const { auto p = plot(); return 20.0 * std::pow (1000.0, juce::jlimit (0.0, 1.0, (double) ((x - p.getX()) / p.getWidth()))); }
    float yOf (double db) const { auto p = plot(); return p.getCentreY() - p.getHeight() * 0.5f * (float) (db / 12.0); }
    void paint (juce::Graphics& g) override
    {
        auto p = plot();
        g.setFont (zfc::serif (15.0f, false));
        for (int db : { 12, 6, 0, -6, -12 })
        {
            g.setColour (juce::Colour (0xff232326)); g.drawHorizontalLine ((int) yOf (db), p.getX(), p.getRight());
            g.setColour (mm::sub); g.drawText ((db > 0 ? "+" : "") + juce::String (db), juce::Rectangle<float> (0, yOf (db) - 9, 38, 18), juce::Justification::centredRight);
        }
        for (double f : { 20.0, 50.0, 100.0, 200.0, 500.0, 1000.0, 2000.0, 5000.0, 10000.0, 20000.0 })
        {
            g.setColour (juce::Colour (0xff1c1c1f)); g.drawVerticalLine ((int) xOf (f), p.getY(), p.getBottom());
            g.setColour (mm::sub);
            g.drawText (f >= 1000 ? juce::String ((int) (f / 1000)) + "k" : juce::String ((int) f), juce::Rectangle<float> (xOf (f) - 20, p.getBottom() + 4, 40, 18), juce::Justification::centred);
        }
        // curva (mismos filtros que el procesador)
        const double fs = 48000.0;
        zf::Biquad b[4];
        b[0].setLowShelf (fs, proc.val ("eLowF"), proc.val ("eLowG"), 0.8);
        b[1].setPeak (fs, proc.val ("eLmF"), proc.val ("eLmG"), 0.5 + std::abs (proc.val ("eLmG")) / 15.0f);
        b[2].setPeak (fs, proc.val ("eHmF"), proc.val ("eHmG"), 0.5 + std::abs (proc.val ("eHmG")) / 15.0f);
        b[3].setHighShelf (fs, proc.val ("eHighF"), proc.val ("eHighG"), 0.8);
        juce::Path c, fill;
        const int N = (int) p.getWidth();
        for (int i = 0; i <= N; ++i)
        {
            const double f = 20.0 * std::pow (1000.0, (double) i / N);
            double m = 1; for (auto& q : b) m *= q.magnitude (f, fs);
            const float y = juce::jlimit (p.getY(), p.getBottom(), yOf (20 * std::log10 (m)));
            if (i == 0) { c.startNewSubPath (p.getX(), y); fill.startNewSubPath (p.getX(), yOf (0)); }
            c.lineTo (p.getX() + i, y); fill.lineTo (p.getX() + i, y);
        }
        fill.lineTo (p.getRight(), yOf (0)); fill.closeSubPath();
        const bool on = proc.on ("eOn");
        g.setColour (mm::red.withAlpha (on ? 0.16f : 0.05f)); g.fillPath (fill);
        g.setColour (on ? mm::red : mm::sub); g.strokePath (c, juce::PathStrokeType (2.6f));
        for (int i = 0; i < 4; ++i)
        {
            const float x = xOf (proc.val (fId[i])), y = yOf (proc.val (gId[i]));
            g.setColour (i == sel ? mm::red : mm::box); g.fillEllipse (x - 8, y - 8, 16, 16);
            g.setColour (i == sel ? mm::txt : mm::txt); g.drawEllipse (x - 8, y - 8, 16, 16, 2.2f);
        }
    }
    void mouseDown (const juce::MouseEvent& e) override
    {
        drag = -1; float best = 400;
        for (int i = 0; i < 4; ++i)
        {
            const float d = e.position.getDistanceSquaredFrom ({ xOf (proc.val (fId[i])), yOf (proc.val (gId[i])) });
            if (d < best) { best = d; drag = i; }
        }
        if (drag >= 0) { sel = drag; for (auto* id : { fId[drag], gId[drag] }) proc.apvts.getParameter (id)->beginChangeGesture(); if (onSelect) onSelect (sel); }
    }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (drag < 0) return;
        proc.setParam (fId[drag], (float) fOf (e.position.x));
        proc.setParam (gId[drag], juce::jlimit (-15.0f, 15.0f, (float) ((plot().getCentreY() - e.position.y) / (plot().getHeight() * 0.5f) * 12.0)));
        repaint();
    }
    void mouseUp (const juce::MouseEvent&) override
    {
        if (drag >= 0) for (auto* id : { fId[drag], gId[drag] }) proc.apvts.getParameter (id)->endChangeGesture();
        drag = -1;
    }
    std::function<void (int)> onSelect;
};

class MultipleModuleEditor : public zf::EditorBase
{
public:
    explicit MultipleModuleEditor (MultipleModuleProcessor& p)
        : EditorBase (p, "MULTIPLEMODULE", "multi effects processor", {}, 1560, 880, 0.0f), proc (p), eq (p)
    {
        header.showTitle = false;
        header.hideButtonsForCustom (false);
        auto& st = p.apvts;
        auto knob = [&] (const char* id, bool bip = false)
        {
            auto* k = knobs.add (new zf::Knob (st, *st.getParameter (id), bip));
            k->label.setFont (zfc::serif (16.0f, false)); k->label.setColour (juce::Label::textColourId, mm::txt);
            k->slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 100, 24);
            content.addAndMakeVisible (k); ids.set (id, k); return k;
        };
        for (auto* id : { "preGain", "preHpf", "preIron", "gThr", "gRange", "gRel", "cThr", "cRatio", "cAtk", "cRel", "cMakeup", "cMix", "sDrive", "sMix", "width", "output" })
            knob (id);
        // nombres cortos como en el diseno
        for (auto [id, t] : std::initializer_list<std::pair<const char*, const char*>> { { "gThr", "THRESH" }, { "gRange", "RANGE" }, { "gRel", "RELEASE" }, { "cThr", "THRESH" }, { "cRatio", "RATIO" }, { "cAtk", "ATTACK" }, { "cRel", "RELEASE" }, { "cMakeup", "MAKEUP" }, { "cMix", "MIX" }, { "sDrive", "SAT DRIVE" }, { "sMix", "SAT MIX" }, { "preIron", "IRON" } })
            static_cast<zf::Knob*> (ids[id])->label.setText (t, juce::dontSendNotification);

        auto btn = [&] (const char* id, const juce::String& t, int ch = -1, bool pw = false) { auto* b = buttons.add (new MMButton (st, id, t, ch, pw)); content.addAndMakeVisible (b); return b; };
        phaseB = btn ("prePhase", juce::CharPointer_UTF8 ("\xc3\x98  PHASE"));
        gateOnB = btn ("gOn", "GATE ON", -1, true);
        compOnB = btn ("cOn", "ON", -1, true);
        for (int i = 0; i < 3; ++i) styleB[i] = btn ("cStyle", juce::StringArray { "VCA", "OPTO", "FET" }[i], i);
        // lista de saturacion en el orden del diseno: TUBE, TAPE, TRANS, DIODE
        const int satIdx[4] = { 1, 0, 3, 2 };
        for (int i = 0; i < 4; ++i) satB[i] = btn ("sType", juce::StringArray { "TUBE", "TAPE", "TRANS", "DIODE" }[i], satIdx[i]);
        for (int i = 0; i < 4; ++i)
        {
            auto* b = bandB.add (new MMNav (juce::String (i + 1), false));
            b->selected = [this, i] { return eq.sel == i; };
            b->onClick = [this, i] { eq.sel = i; eq.repaint(); refreshBands(); };
            content.addAndMakeVisible (b);
        }
        curveB = btn ("eOn", "ON");
        eq.onSelect = [this] (int) { refreshBands(); };
        content.addAndMakeVisible (eq);
        // selectores de la cadena
        for (int i = 0; i < 6; ++i)
        {
            auto* cb = chainBoxes.add (new juce::ComboBox());
            if (i == 0 || i == 5) { cb->addItem (i == 0 ? "PRE" : "OUT", 1); cb->setSelectedId (1); cb->setEnabled (false); }
            else
            {
                cb->addItemList (MultipleModuleProcessor::moduleNames, 1);
                slotAtt.add (new zf::CA (st, "slot" + juce::String (i), *cb));
            }
            content.addAndMakeVisible (cb);
        }
        // barra lateral
        const char* nav[5] = { "MODULES", "PRESETS", "ROUTING", "MIXER", "SETTINGS" };
        for (int i = 0; i < 5; ++i)
        {
            auto* b = navB.add (new MMNav (nav[i], true));
            b->selected = [this, i] { return view == i; };
            b->onClick = [this, i] { view = i; layoutContent(); repaint(); };
            content.addAndMakeVisible (b);
        }
        // pagina de presets: botones con todos los de fabrica
        for (int i = 0; i < (int) p.factory.size(); ++i)
        {
            auto* b = presetB.add (new MMNav (p.factory[(size_t) i].name, false));
            b->selected = [this, i] { return lastPreset == i; };
            b->onClick = [this, i] { lastPreset = i; proc.applyFactory (i); header.rebuild(); for (auto* x : presetB) x->repaint(); };
            content.addChildComponent (b);
        }
        // settings
        osBox.addItemList ({ "OVERSAMPLE OFF", "OVERSAMPLE 2X", "OVERSAMPLE 4X" }, 1);
        osAtt = std::make_unique<zf::CA> (st, "os", osBox);
        content.addChildComponent (osBox);
        for (auto* m : { &mIn, &mOut }) content.addAndMakeVisible (m);
        layoutContent();
    }

    void tick() override
    {
        mIn.push (proc.mIn.take()); mOut.push (proc.mOut.take());
        gr = juce::jmax (proc.grComp.load(), gr * 0.85f);
        eq.repaint(); repaint (chainArea);
        auto dim = [this] (std::initializer_list<const char*> l, bool a) { for (auto* id : l) if (auto* c = ids[id]) c->setAlpha (a ? 1.0f : 0.4f); };
        dim ({ "gThr", "gRange", "gRel" }, proc.on ("gOn"));
        dim ({ "cThr", "cRatio", "cAtk", "cRel", "cMakeup", "cMix" }, proc.on ("cOn"));
        dim ({ "sDrive", "sMix" }, proc.on ("sOn"));
    }

    void refreshBands() { for (auto* b : bandB) b->repaint(); }

    void paintContent (juce::Graphics& g) override
    {
        using namespace mm;
        g.fillAll (juce::Colour (0xff050505));
        // barra lateral
        auto side = juce::Rectangle<float> (0, 0, 190, (float) baseH);
        g.setColour (juce::Colour (0xff0c0c0d)); g.fillRect (side);
        g.setColour (edge); g.drawVerticalLine (190, 0, (float) baseH);
        // escudo de la marca (estrellas + HUSTLE)
        auto lg = juce::Rectangle<float> (20, 18, 150, 140);
        g.setColour (txt);
        auto star = [&] (float cx, float cy, float r)
        {
            juce::Path s; s.addStar ({ cx, cy }, 5, r * 0.42f, r, 0.0f); g.fillPath (s);
        };
        star (lg.getCentreX(), lg.getY() + 14, 12); star (lg.getX() + 18, lg.getY() + 46, 7); star (lg.getRight() - 18, lg.getY() + 46, 7);
        g.setFont (zfc::serif (72.0f, true));
        g.drawText ("H", juce::Rectangle<float> (lg.getX(), lg.getY() + 22, lg.getWidth(), 70), juce::Justification::centred);
        auto band = juce::Rectangle<float> (lg.getX() + 6, lg.getY() + 98, lg.getWidth() - 12, 30);
        g.setColour (juce::Colour (0xff050505)); g.fillRect (band);
        g.setColour (txt); g.drawRect (band, 1.5f);
        g.setFont (zfc::serif (22.0f, true, 0.08f)); g.drawText ("HUSTLE", band, juce::Justification::centred);
        // titulo
        g.setColour (txt);
        g.setFont (zfc::serif (24.0f, true, 0.05f)); g.drawText ("HUSTLE", juce::Rectangle<float> (214, 14, 400, 26), juce::Justification::centredLeft);
        g.setFont (zfc::serif (46.0f, true, 0.02f)); g.drawText ("MULTIPLEMODULE", juce::Rectangle<float> (212, 34, 520, 54), juce::Justification::centredLeft);
        g.setFont (zfc::serif (16.0f, false, 0.45f)); g.drawText ("MULTI EFFECTS PROCESSOR", juce::Rectangle<float> (640, 44, 460, 30), juce::Justification::centredLeft);

        if (view == 0 || view == 2)
        {
            // panel de la cadena
            panel (g, chainArea.toFloat());
            g.setColour (txt); g.setFont (zfc::serif (17.0f, false, 0.45f));
            g.drawText (juce::CharPointer_UTF8 ("CADENA DE M\xc3\x93" "DULOS"), chainArea.toFloat().reduced (24, 12).withHeight (24), juce::Justification::centredLeft);
            const juce::String vals[6] = { (proc.val ("preGain") >= 0 ? "+" : "") + juce::String (proc.val ("preGain"), 1) + " dB",
                                           "", "", "", "", juce::String (proc.val ("output"), 1) + " dB" };
            for (int i = 0; i < 6; ++i)
            {
                auto b = blocks[i];
                int kind = i == 0 ? 0 : (i == 5 ? 5 : 1 + proc.idx ("slot" + juce::String (i)));
                juce::String name = i == 0 ? "PRE" : (i == 5 ? "OUT" : MultipleModuleProcessor::moduleNames[kind - 1]);
                juce::String v = vals[i];
                bool active = true;
                if (kind == 1) { active = proc.on ("gOn"); v = active ? "-" + juce::String (proc.grGate.load(), 1) + " dB" : "OFF"; }
                if (kind == 2) { active = proc.on ("cOn"); v = active ? "-" + juce::String (gr, 1) + " dB" : "OFF"; }
                if (kind == 3) { active = proc.on ("eOn"); v = active ? "4 BANDAS" : "OFF"; }
                if (kind == 4) { active = proc.on ("sOn"); v = active ? proc.apvts.getParameter ("sType")->getCurrentValueAsText() : "OFF"; }
                if (i < 5)
                {
                    g.setColour (red2); g.fillRect (b.getRight(), b.getCentreY() - 3, blocks[i + 1].getX() - b.getRight(), 6.0f);
                }
                if (i == 0) { g.setGradientFill (juce::ColourGradient (red, b.getX(), b.getY(), red2, b.getX(), b.getBottom(), false)); g.fillRoundedRectangle (b, 10); }
                else { g.setColour (juce::Colour (0xff101012)); g.fillRoundedRectangle (b, 10); }
                g.setColour (i == 0 ? red.brighter (0.3f) : edge); g.drawRoundedRectangle (b, 10, 1.5f);
                g.setColour (active ? txt : sub);
                g.setFont (zfc::serif (19.0f, true)); g.drawText (name, b.withHeight (30).translated (0, 4), juce::Justification::centred);
                icon (g, kind, b.withTrimmedTop (32).withHeight (28).reduced (b.getWidth() * 0.3f, 2), active ? txt : sub);
                g.setFont (zfc::serif (16.0f, false)); g.drawText (v, b.withTrimmedTop (b.getHeight() - 30), juce::Justification::centred);
            }
            g.setColour (txt);
            juce::Path d; const auto a = blocks[0].getTopLeft(); const float y = blocks[0].getCentreY();
            d.addStar ({ a.x - 22, y }, 4, 4, 9, 0.785f); g.setColour (juce::Colour (0xff8aa0b8)); g.fillPath (d);
            g.setColour (txt); g.drawArrow ({ blocks[5].getRight() + 6, y, blocks[5].getRight() + 34, y }, 1.6f, 9, 9);
        }
        if (view == 0)
        {
            const char* names[6] = { "PRE", "GATE", "COMP", "EQ", "SAT", "OUT" };
            for (int i = 0; i < 6; ++i) { panel (g, secs[i].toFloat()); title (g, secs[i].toFloat(), names[i]); }
            // separador COMP STYLE
            auto cs = compStyleLine;
            g.setColour (edge); g.drawHorizontalLine (cs.getCentreY(), cs.getX(), cs.getX() + cs.getWidth() * 0.32f);
            g.drawHorizontalLine (cs.getCentreY(), cs.getRight() - cs.getWidth() * 0.32f, cs.getRight());
            g.setColour (txt); g.setFont (zfc::serif (17.0f, false)); g.drawText ("COMP STYLE", cs, juce::Justification::centred);
            // marco de la lista de saturacion
            g.setColour (edge); g.drawRoundedRectangle (satBox.toFloat(), 8, 1.2f);
        }
        if (view == 1 || view == 3 || view == 4)
        {
            auto r = juce::Rectangle<float> (214, 110, baseW - 234.0f, baseH - 130.0f);
            panel (g, r);
            title (g, r, view == 1 ? "PRESETS" : (view == 3 ? "MIXER" : "SETTINGS"));
            if (view == 4)
            {
                g.setColour (sub); g.setFont (zfc::serif (17.0f, false));
                g.drawText (juce::CharPointer_UTF8 ("Tama\xc3\xb1o de la ventana: arrastr\xc3\xa1 la esquina de abajo a la derecha o us\xc3\xa1 el men\xc3\xba ..."), r.reduced (40, 0).withTrimmedTop (150).withHeight (30), juce::Justification::centredLeft);
            }
        }
    }

    void layoutContent() override
    {
        auto full = juce::Rectangle<int> (0, 0, baseW, baseH);
        header.setBounds (full.withTrimmedLeft (1080).withHeight (100).reduced (0, 18));
        for (int i = 0; i < navB.size(); ++i) navB[i]->setBounds (20, 200 + i * 60, 160, 46);
        for (auto* k : knobs) k->setVisible (false);
        for (auto* b : buttons) b->setVisible (false);
        for (auto* b : bandB) b->setVisible (false);
        for (auto* c : chainBoxes) c->setVisible (false);
        for (auto* b : presetB) b->setVisible (false);
        eq.setVisible (false); osBox.setVisible (false);
        mIn.setBounds (baseW - 64, 118, 20, 200); mOut.setBounds (baseW - 40, 118, 20, 200);
        mIn.setVisible (view == 3); mOut.setVisible (view == 3);
        auto area = juce::Rectangle<int> (214, 106, baseW - 230, baseH - 120);

        if (view == 0 || view == 2)
        {
            chainArea = area.removeFromTop (view == 2 ? 300 : 214);
            area.removeFromTop (16);
            auto cr = chainArea.reduced (60, 0).withTrimmedTop (50);
            const int bw = (cr.getWidth() - 5 * 34) / 6;
            for (int i = 0; i < 6; ++i)
            {
                blocks[i] = juce::Rectangle<float> ((float) (cr.getX() + i * (bw + 34)), (float) cr.getY(), (float) bw, 96.0f);
                chainBoxes[i]->setBounds (blocks[i].toNearestInt().translated (0, 106).withHeight (34).reduced (18, 0));
                chainBoxes[i]->setVisible (true);
            }
        }
        if (view == 0)
        {
            auto row1 = area.removeFromTop ((area.getHeight() - 16) / 2); area.removeFromTop (16);
            auto row2 = area;
            secs[0] = row1.removeFromLeft ((int) (row1.getWidth() * 0.29f)); row1.removeFromLeft (16);
            secs[1] = row1.removeFromLeft ((int) (row1.getWidth() * 0.40f)); row1.removeFromLeft (16);
            secs[2] = row1;
            secs[3] = row2.removeFromLeft ((int) (row2.getWidth() * 0.47f)); row2.removeFromLeft (16);
            secs[4] = row2.removeFromLeft ((int) (row2.getWidth() * 0.55f)); row2.removeFromLeft (16);
            secs[5] = row2;
            auto knobsIn = [this] (juce::Rectangle<int> r, std::initializer_list<const char*> l)
            {
                const int w = r.getWidth() / (int) l.size(); int i = 0;
                for (auto* id : l) { auto* k = ids[id]; k->setBounds (r.getX() + i * w, r.getY(), w, r.getHeight()); k->setVisible (true); ++i; }
            };
            auto inner = [] (juce::Rectangle<int> r) { return r.reduced (16, 0).withTrimmedTop (52).withTrimmedBottom (12); };
            { auto r = inner (secs[0]); auto bt = r.removeFromBottom (44); knobsIn (r.withTrimmedBottom (8), { "preGain", "preHpf", "preIron" }); phaseB->setBounds (bt.reduced (bt.getWidth() / 5, 2)); phaseB->setVisible (true); }
            { auto r = inner (secs[1]); auto bt = r.removeFromBottom (44); knobsIn (r.withTrimmedBottom (8), { "gThr", "gRange", "gRel" }); gateOnB->setBounds (bt.reduced (bt.getWidth() / 5, 2)); gateOnB->setVisible (true); }
            { auto r = inner (secs[2]); auto bt = r.removeFromBottom (44); compStyleLine = r.removeFromBottom (28); knobsIn (r, { "cThr", "cRatio", "cAtk", "cRel", "cMakeup", "cMix" });
              const int w = bt.getWidth() / 4; for (int i = 0; i < 3; ++i) { styleB[i]->setBounds (bt.getX() + i * w + 6, bt.getY() + 2, w - 12, 40); styleB[i]->setVisible (true); }
              compOnB->setBounds (bt.getX() + 3 * w + 6, bt.getY() + 2, w - 12, 40); compOnB->setVisible (true); }
            { auto r = inner (secs[3]); auto bands = r.removeFromRight (56); eq.setBounds (r); eq.setVisible (true);
              for (int i = 0; i < 4; ++i) { bandB[i]->setBounds (bands.getX() + 6, bands.getY() + 4 + i * 40, 44, 32); bandB[i]->setVisible (true); }
              curveB->setBounds (bands.getX() + 6, bands.getY() + 4 + 4 * 40, 44, 32); curveB->setVisible (true); refreshBands(); }
            { auto r = inner (secs[4]); satBox = r.removeFromRight ((int) (r.getWidth() * 0.34f)).reduced (6, 10); knobsIn (r, { "sDrive", "sMix" });
              for (int i = 0; i < 4; ++i) { satB[i]->setBounds (satBox.getX() + 8, satBox.getY() + 8 + i * (satBox.getHeight() - 16) / 4, satBox.getWidth() - 16, (satBox.getHeight() - 16) / 4 - 4); satB[i]->setVisible (true); } }
            { auto r = inner (secs[5]); knobsIn (r, { "width", "output" }); }
        }
        if (view == 1)
        {
            auto r = juce::Rectangle<int> (250, 180, baseW - 310, baseH - 220);
            const int cols = 4, bh = 44;
            for (int i = 0; i < presetB.size(); ++i)
            {
                const int cx = i % cols, cy = i / cols;
                presetB[i]->setBounds (r.getX() + cx * (r.getWidth() / cols) + 6, r.getY() + cy * (bh + 10), r.getWidth() / cols - 12, bh);
                presetB[i]->setVisible (true);
            }
        }
        if (view == 3)
        {
            auto r = juce::Rectangle<int> (260, 190, baseW - 380, 300);
            const int w = r.getWidth() / 5; int i = 0;
            for (auto* id : { "preGain", "cMix", "sMix", "width", "output" }) { auto* k = ids[id]; k->setBounds (r.getX() + i * w, r.getY(), w, 200); k->setVisible (true); ++i; }
        }
        if (view == 4) { osBox.setBounds (260, 190, 320, 40); osBox.setVisible (true); }
        for (auto* b : navB) b->repaint();
    }

private:
    MultipleModuleProcessor& proc;
    juce::OwnedArray<zf::Knob> knobs;
    juce::HashMap<juce::String, juce::Component*> ids;
    juce::OwnedArray<MMButton> buttons;
    MMButton *phaseB, *gateOnB, *compOnB, *curveB, *styleB[3], *satB[4];
    juce::OwnedArray<MMNav> bandB, navB, presetB;
    int lastPreset = -1;
    juce::OwnedArray<juce::ComboBox> chainBoxes;
    juce::OwnedArray<zf::CA> slotAtt;
    juce::ComboBox osBox; std::unique_ptr<zf::CA> osAtt;
    MMEq eq;
    zf::Meter mIn { "IN" }, mOut { "OUT" };
    juce::Rectangle<int> chainArea, secs[6], compStyleLine, satBox;
    juce::Rectangle<float> blocks[6];
    int view = 0;
    float gr = 0;
};
