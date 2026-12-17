#pragma once
#include "ZFCustomUI.h"
#include "Processor.h"

// =====================================================================================
//  CLEANVOCALEQ v2: blanco y negro. Pantalla grande con espectro (entrada y salida),
//  curva total y 6 puntos que se arrastran. Abajo los controles de la banda elegida y PUSH.
// =====================================================================================

class VEQGraph : public juce::Component
{
public:
    VEQGraph (VocalEqProcessor& p, zfu::Look& l) : proc (p), look (l) {}
    std::function<void (int)> onSelect;
    int selected = 0;

    juce::Rectangle<float> plot() const { return getLocalBounds().toFloat().withTrimmedLeft (46).withTrimmedBottom (26).reduced (4, 8); }
    float yOfDb (float db) const { auto p = plot(); return juce::jmap (juce::jlimit (-24.0f, 24.0f, db), -24.0f, 24.0f, p.getBottom(), p.getY()); }
    float dbOfY (float y) const { auto p = plot(); return juce::jmap (y, p.getBottom(), p.getY(), -24.0f, 24.0f); }
    void refresh()
    {
        const int a = proc.idx ("analyzer");
        if (a == 1 || a == 3) sIn.update (proc.tapIn, proc.sampleRate());
        if (a >= 2) sOut.update (proc.tapOut, proc.sampleRate());
        repaint();
    }
    double bandMag (int b, double f, bool withDyn) const
    {
        if (! proc.on (VocalEqProcessor::bid (b, "On"))) return 1.0;
        const int type = proc.idx (VocalEqProcessor::bid (b, "Type"));
        const int stages = (type == 3 || type == 4) ? (proc.idx (VocalEqProcessor::bid (b, "Slope")) == 0 ? 1 : proc.idx (VocalEqProcessor::bid (b, "Slope")) == 1 ? 2 : 4) : 1;
        zf::Biquad bq;
        const double g = proc.val (VocalEqProcessor::bid (b, "Gain")) + (withDyn ? proc.dynGain[b].load() : 0.0f);
        VocalEqProcessor::design (bq, type, 48000.0, proc.val (VocalEqProcessor::bid (b, "Freq")), g, stages > 1 ? 0.7071 : proc.val (VocalEqProcessor::bid (b, "Q")));
        return std::pow (bq.magnitude (f, 48000.0), (double) stages);
    }
    juce::Point<float> node (int b) const
    {
        auto p = plot();
        const int type = proc.idx (VocalEqProcessor::bid (b, "Type"));
        const float f = proc.val (VocalEqProcessor::bid (b, "Freq"));
        const bool gainType = type <= 2;
        const float y = gainType ? yOfDb (proc.val (VocalEqProcessor::bid (b, "Gain"))) : yOfDb ((float) juce::Decibels::gainToDecibels (bandMag (b, f, false), -24.0));
        return { zf::freqToX (f, p), juce::jlimit (p.getY(), p.getBottom(), y) };
    }

    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        g.setColour (juce::Colour (0xff050505)); g.fillRoundedRectangle (r, 10);
        g.setColour (juce::Colour (0xff2a2a2a)); g.drawRoundedRectangle (r.reduced (0.5f), 10, 1.2f);
        auto p = plot();
        g.setFont (zfc::mono (12.0f));
        for (int db = -24; db <= 24; db += 6)
        {
            const float y = yOfDb ((float) db);
            g.setColour (juce::Colours::white.withAlpha (db == 0 ? 0.16f : 0.05f)); g.drawHorizontalLine ((int) y, p.getX(), p.getRight());
            g.setColour (juce::Colours::white.withAlpha (0.45f));
            g.drawText ((db > 0 ? "+" : "") + juce::String (db), juce::Rectangle<float> (0, y - 8, 40, 16), juce::Justification::centredRight);
        }
        for (double f : { 20.0, 50.0, 100.0, 200.0, 500.0, 1000.0, 2000.0, 5000.0, 10000.0, 20000.0 })
        {
            const float x = zf::freqToX (f, p);
            g.setColour (juce::Colours::white.withAlpha (0.05f)); g.drawVerticalLine ((int) x, p.getY(), p.getBottom());
            g.setColour (juce::Colours::white.withAlpha (0.45f));
            g.drawText (f >= 1000 ? juce::String ((int) (f / 1000)) + "k" : juce::String ((int) f), juce::Rectangle<float> (x - 24, p.getBottom() + 6, 48, 16), juce::Justification::centred);
        }
        // espectro: entrada gris, salida blanco
        const int a = proc.idx ("analyzer");
        if (a == 1 || a == 3) sIn.draw (g, p, juce::Colours::white.withAlpha (0.06f), juce::Colours::white.withAlpha (0.18f), -96.0f, 0.0f);
        if (a >= 2) sOut.draw (g, p, juce::Colours::white.withAlpha (0.14f), juce::Colours::white.withAlpha (0.35f), -96.0f, 0.0f);
        // banda elegida (relleno)
        const int N = (int) p.getWidth();
        if (proc.on (VocalEqProcessor::bid (selected, "On")))
        {
            juce::Path sp; sp.startNewSubPath (p.getX(), yOfDb (0));
            for (int i = 0; i <= N; i += 2) { const double f = zf::xToFreq (p.getX() + i, p); sp.lineTo (p.getX() + i, juce::jlimit (p.getY(), p.getBottom(), yOfDb ((float) juce::Decibels::gainToDecibels (bandMag (selected, f, true), -30.0)))); }
            sp.lineTo (p.getRight(), yOfDb (0)); sp.closeSubPath();
            g.setColour (juce::Colours::white.withAlpha (0.10f)); g.fillPath (sp);
        }
        // curva total (estatica y con la parte dinamica)
        for (int pass = 0; pass < 2; ++pass)
        {
            juce::Path c;
            for (int i = 0; i <= N; ++i)
            {
                const double f = zf::xToFreq (p.getX() + i, p);
                double m = 1; for (int b = 0; b < VocalEqProcessor::NB; ++b) m *= bandMag (b, f, pass == 1);
                const float y = juce::jlimit (p.getY(), p.getBottom(), yOfDb ((float) juce::Decibels::gainToDecibels (m, -30.0)));
                if (i == 0) c.startNewSubPath (p.getX(), y); else c.lineTo (p.getX() + i, y);
            }
            if (pass == 0) { g.setColour (juce::Colours::white.withAlpha (0.35f)); g.strokePath (c, juce::PathStrokeType (1.2f, juce::PathStrokeType::curved), juce::AffineTransform()); }
            else { g.setColour (juce::Colours::white.withAlpha (0.12f)); g.strokePath (c, juce::PathStrokeType (7.0f)); g.setColour (juce::Colours::white); g.strokePath (c, juce::PathStrokeType (2.4f)); }
        }
        // puntos
        for (int b = 0; b < VocalEqProcessor::NB; ++b)
        {
            const bool onB = proc.on (VocalEqProcessor::bid (b, "On"));
            auto pt = node (b);
            const float rr = b == selected ? 15.0f : 12.0f;
            if (proc.on (VocalEqProcessor::bid (b, "Dyn")) && onB)
            {
                const float dy = yOfDb (proc.val (VocalEqProcessor::bid (b, "Gain")) + proc.dynGain[b].load()) - yOfDb (proc.val (VocalEqProcessor::bid (b, "Gain")));
                g.setColour (juce::Colours::white.withAlpha (0.5f));
                g.drawLine (pt.x, pt.y, pt.x, pt.y + dy, 2.0f);
                g.drawEllipse (pt.x - 5, pt.y + dy - 5, 10, 10, 1.5f);
            }
            g.setColour (onB ? (b == selected ? juce::Colours::white : juce::Colour (0xff1a1a1a)) : juce::Colour (0xff0d0d0d));
            g.fillEllipse (pt.x - rr, pt.y - rr, rr * 2, rr * 2);
            g.setColour (onB ? juce::Colours::white : juce::Colours::white.withAlpha (0.3f));
            g.drawEllipse (pt.x - rr, pt.y - rr, rr * 2, rr * 2, 1.8f);
            g.setColour (b == selected && onB ? juce::Colours::black : (onB ? juce::Colours::white : juce::Colours::white.withAlpha (0.35f)));
            g.setFont (zfc::font (14.0f, true));
            g.drawText (juce::String (b + 1), juce::Rectangle<float> (pt.x - rr, pt.y - rr, rr * 2, rr * 2), juce::Justification::centred);
        }
        g.setColour (juce::Colours::white.withAlpha (0.35f)); g.setFont (zfc::font (12.0f, true));
        g.drawText ("ARRASTRA LOS PUNTOS  |  RUEDA: Q  |  DOBLE CLIC: PRENDER / APAGAR", p.reduced (8, 6), juce::Justification::topRight);
    }

    int hit (juce::Point<float> pos) const
    {
        int best = -1; float bd = 22 * 22;
        for (int b = 0; b < VocalEqProcessor::NB; ++b) { const float d = pos.getDistanceSquaredFrom (node (b)); if (d < bd) { bd = d; best = b; } }
        return best;
    }
    void mouseDown (const juce::MouseEvent& e) override
    {
        drag = hit (e.position);
        if (drag >= 0)
        {
            selected = drag; if (onSelect) onSelect (drag);
            for (auto* s : { "Freq", "Gain", "Q" }) proc.apvts.getParameter (VocalEqProcessor::bid (drag, s))->beginChangeGesture();
        }
    }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (drag < 0) return;
        auto p = plot();
        proc.setParam (VocalEqProcessor::bid (drag, "Freq"), (float) zf::xToFreq (e.position.x, p));
        const int type = proc.idx (VocalEqProcessor::bid (drag, "Type"));
        if (type <= 2) proc.setParam (VocalEqProcessor::bid (drag, "Gain"), juce::jlimit (-24.0f, 24.0f, dbOfY (e.position.y)));
        if (! proc.on (VocalEqProcessor::bid (drag, "On"))) proc.setParam (VocalEqProcessor::bid (drag, "On"), 1.0f);
        repaint();
    }
    void mouseUp (const juce::MouseEvent&) override
    {
        if (drag >= 0) for (auto* s : { "Freq", "Gain", "Q" }) proc.apvts.getParameter (VocalEqProcessor::bid (drag, s))->endChangeGesture();
        drag = -1;
    }
    void mouseDoubleClick (const juce::MouseEvent& e) override
    {
        const int b = hit (e.position);
        if (b >= 0) { proc.setParam (VocalEqProcessor::bid (b, "On"), proc.on (VocalEqProcessor::bid (b, "On")) ? 0.0f : 1.0f); return; }
        // doble clic en un lugar vacio: prende la primera banda apagada ahi
        for (int k = 0; k < VocalEqProcessor::NB; ++k)
            if (! proc.on (VocalEqProcessor::bid (k, "On")))
            {
                proc.setParam (VocalEqProcessor::bid (k, "On"), 1.0f);
                proc.setParam (VocalEqProcessor::bid (k, "Type"), 0.0f);
                proc.setParam (VocalEqProcessor::bid (k, "Freq"), (float) zf::xToFreq (e.position.x, plot()));
                proc.setParam (VocalEqProcessor::bid (k, "Gain"), juce::jlimit (-24.0f, 24.0f, dbOfY (e.position.y)));
                selected = k; if (onSelect) onSelect (k);
                return;
            }
    }
    void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override
    {
        int b = hit (e.position); if (b < 0) b = selected;
        auto* q = proc.apvts.getParameter (VocalEqProcessor::bid (b, "Q"));
        q->beginChangeGesture(); q->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, q->getValue() + w.deltaY * 0.08f)); q->endChangeGesture();
    }
private:
    VocalEqProcessor& proc; zfu::Look& look;
    zf::SpectrumView sIn, sOut;
    int drag = -1;
};

// pestanas de bandas
struct VEQTabs : public juce::Component, private juce::Timer
{
    VocalEqProcessor& proc; int* selected; std::function<void (int)> onSelect;
    VEQTabs (VocalEqProcessor& p, int* sel) : proc (p), selected (sel) { startTimerHz (8); }
    void timerCallback() override { repaint(); }
    juce::Rectangle<float> cell (int i) const { auto r = getLocalBounds().toFloat(); const float w = r.getWidth() / VocalEqProcessor::NB; return { r.getX() + i * w, r.getY(), w, r.getHeight() }; }
    void mouseUp (const juce::MouseEvent& e) override { for (int i = 0; i < VocalEqProcessor::NB; ++i) if (cell (i).contains (e.position) && onSelect) onSelect (i); }
    void paint (juce::Graphics& g) override
    {
        const char* shortT[7] = { "BELL", "LO SHELF", "HI SHELF", "HP", "LP", "NOTCH", "BP" };
        for (int i = 0; i < VocalEqProcessor::NB; ++i)
        {
            auto c = cell (i).reduced (3, 0);
            const bool sel = i == *selected, onB = proc.on (VocalEqProcessor::bid (i, "On"));
            g.setColour (sel ? juce::Colours::white : juce::Colour (0xff101010)); g.fillRoundedRectangle (c, 6);
            g.setColour (juce::Colour (0xff3a3a3a)); g.drawRoundedRectangle (c, 6, 1.0f);
            g.setColour (sel ? juce::Colours::black : juce::Colours::white.withAlpha (onB ? 0.95f : 0.4f));
            g.setFont (zfc::font (17.0f, true));
            g.drawText (juce::String (i + 1), c.withWidth (34), juce::Justification::centred);
            g.setFont (zfc::font (12.0f, true));
            juce::String tag = shortT[proc.idx (VocalEqProcessor::bid (i, "Type"))];
            if (proc.idx (VocalEqProcessor::bid (i, "Ch")) > 0) tag << "  " << VocalEqProcessor::chans[proc.idx (VocalEqProcessor::bid (i, "Ch"))].substring (0, 1);
            if (proc.on (VocalEqProcessor::bid (i, "Dyn"))) tag << "  DYN";
            g.drawText (tag, c.withTrimmedLeft (30).reduced (4, 0), juce::Justification::centredLeft);
            g.setColour (onB ? (sel ? juce::Colours::black : juce::Colours::white) : juce::Colours::white.withAlpha (0.2f));
            g.fillEllipse (c.getRight() - 14, c.getCentreY() - 3, 6, 6);
        }
    }
};

class VocalEqEditor : public zf::EditorBase
{
public:
    explicit VocalEqEditor (VocalEqProcessor& p)
        : EditorBase (p, "CLEANVOCALEQ", "dynamic eq", {}, 1520, 900, 0.0f), proc (p), graph (p, look), tabs (p, &graph.selected)
    {
        header.showTitle = false;
        header.hideButtonsForCustom (false);
        look.style = zfu::KnobStyle::knurled;
        look.accent = juce::Colour (0xfff0f0f0); look.text = juce::Colour (0xfff2f2f2); look.dim = juce::Colour (0xff8a8a8a);
        look.refresh();
        auto& st = p.apvts;
        content.addAndMakeVisible (graph);
        content.addAndMakeVisible (tabs);
        graph.onSelect = [this] (int b) { select (b); };
        tabs.onSelect = [this] (int b) { select (b); };
        for (int b = 0; b < VocalEqProcessor::NB; ++b)
        {
            auto& bc = bands[b];
            auto mk = [&] (const char* sfx, const char* nm, bool bip = false)
            {
                auto* k = new zfu::CKnob (st, VocalEqProcessor::bid (b, sfx), look, nm, bip);
                k->nameH = 14.0f; k->valueH = 14.0f; k->maxKnob = 78;
                bc.knobs.add (k); content.addChildComponent (k); return k;
            };
            mk ("Freq", "FREQ"); mk ("Gain", "GAIN", true); mk ("Q", "Q");
            mk ("Thr", "THRESHOLD"); mk ("Range", "RANGE", true); mk ("Atk", "ATTACK"); mk ("Rel", "RELEASE");
            auto btn = [&] (const char* sfx, juce::StringArray lab = {})
            {
                auto* bt = new zfu::CButtons (st, VocalEqProcessor::bid (b, sfx), look, lab);
                bt->fontH = 13.0f; bc.btns.add (bt); content.addChildComponent (bt); return bt;
            };
            bc.on = btn ("On", { "BAND ON" }); bc.on->toggleMode = true;
            bc.type = btn ("Type"); bc.ch = btn ("Ch"); bc.slope = btn ("Slope");
            bc.dyn = btn ("Dyn", { "DYNAMIC" }); bc.dyn->toggleMode = true;
        }
        auto knob = [&] (const char* id, const char* nm, bool bip = false)
        {
            auto* k = knobs.add (new zfu::CKnob (st, id, look, nm, bip));
            k->nameH = 14.0f; k->valueH = 14.0f; k->maxKnob = 80; content.addAndMakeVisible (k); return k;
        };
        kPush = knob ("push", "DRIVE"); kAir = knob ("air", "AIR"); kPMix = knob ("pushMix", "MIX");
        kIn = knob ("input", "INPUT", true); kOut = knob ("output", "OUTPUT", true);
        pushOn = std::make_unique<zfu::CButtons> (st, "pushOn", look, juce::StringArray { "PUSH" }); pushOn->toggleMode = true; pushOn->fontH = 18.0f;
        pushChar = std::make_unique<zfu::CButtons> (st, "pushChar", look); pushChar->fontH = 13.0f;
        analyzer = std::make_unique<zfu::CButtons> (st, "analyzer", look, juce::StringArray { "OFF", "PRE", "POST", "BOTH" }); analyzer->fontH = 12.0f;
        for (auto* c : { pushOn.get(), pushChar.get(), analyzer.get() }) content.addAndMakeVisible (*c);
        select (0);
        layoutContent();
    }

    void select (int b)
    {
        graph.selected = b;
        for (int i = 0; i < VocalEqProcessor::NB; ++i)
        {
            for (auto* k : bands[i].knobs) k->setVisible (i == b);
            for (auto* bt : bands[i].btns) bt->setVisible (i == b);
        }
        graph.repaint(); tabs.repaint();
    }

    void tick() override
    {
        graph.refresh();
        // la pendiente solo tiene sentido en HIGH PASS / LOW PASS; lo dinamico solo en BELL y SHELF
        auto& bc = bands[graph.selected];
        const int t = proc.idx (VocalEqProcessor::bid (graph.selected, "Type"));
        bc.slope->setAlpha (t == 3 || t == 4 ? 1.0f : 0.3f);
        const bool dynOk = t <= 2, dynOn = proc.on (VocalEqProcessor::bid (graph.selected, "Dyn"));
        bc.dyn->setAlpha (dynOk ? 1.0f : 0.3f);
        for (int k = 3; k < 7; ++k) bc.knobs[k]->setAlpha (dynOk && dynOn ? 1.0f : 0.35f);
        bc.knobs[1]->setAlpha (dynOk ? 1.0f : 0.35f);
        for (auto* k : { kPush, kAir, kPMix }) k->setAlpha (proc.on ("pushOn") ? 1.0f : 0.4f);
        pushChar->setAlpha (proc.on ("pushOn") ? 1.0f : 0.4f);
    }

    void paintContent (juce::Graphics& g) override
    {
        const float W = (float) baseW, H = (float) baseH;
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff111111), W * 0.5f, 0, juce::Colour (0xff030303), W * 0.5f, H, false));
        g.fillAll();
        g.setColour (juce::Colours::white);
        g.setFont (zfc::serif (54.0f, true, 0.12f));
        g.drawText ("CLEANVOCALEQ", juce::Rectangle<float> (30, 14, 600, 60), juce::Justification::centredLeft);
        g.setColour (juce::Colours::white.withAlpha (0.5f)); g.setFont (zfc::font (14.0f, true, 0.4f));
        g.drawText ("ZEROFIVE  /  DYNAMIC  MID-SIDE  EQ  +  PUSH", juce::Rectangle<float> (36, 70, 600, 20), juce::Justification::centredLeft);
        auto box = [&] (juce::Rectangle<float> r, const juce::String& t)
        {
            g.setColour (juce::Colour (0xff0b0b0b)); g.fillRoundedRectangle (r, 10);
            g.setColour (juce::Colour (0xff2a2a2a)); g.drawRoundedRectangle (r, 10, 1.2f);
            if (t.isNotEmpty()) { g.setColour (juce::Colours::white.withAlpha (0.6f)); g.setFont (zfc::font (13.0f, true, 0.35f)); g.drawText (t, r.reduced (16, 8).withHeight (18), juce::Justification::centredLeft); }
        };
        box (bandPanel, "BANDA " + juce::String (graph.selected + 1));
        box (pushPanel, "");
        box (ioPanel, "");
        g.setColour (juce::Colours::white.withAlpha (0.55f)); g.setFont (zfc::font (12.0f, true, 0.3f));
        auto& bc = bands[graph.selected];
        g.drawText ("TIPO", bc.type->getBounds().toFloat().translated (0, -18).withHeight (16), juce::Justification::centredLeft);
        g.drawText ("CANAL", bc.ch->getBounds().toFloat().translated (0, -18).withHeight (16), juce::Justification::centredLeft);
        g.drawText ("PENDIENTE (HP / LP)", bc.slope->getBounds().toFloat().translated (0, -18).withHeight (16), juce::Justification::centredLeft);
        g.drawText ("CARACTER", pushChar->getBounds().toFloat().translated (0, -18).withHeight (16), juce::Justification::centredLeft);
        g.drawText ("ANALIZADOR", analyzer->getBounds().toFloat().translated (0, -18).withHeight (16), juce::Justification::centredLeft);
        g.setColour (juce::Colour (0xff2a2a2a));
        g.drawVerticalLine (bandPanel.toNearestInt().getX() + 560, bandPanel.getY() + 140, bandPanel.getBottom() - 14);
    }

    void layoutContent() override
    {
        header.setBounds (980, 22, 512, 56);
        graph.setBounds (30, 100, 1460, 470);
        tabs.setBounds (30, 584, 1000, 40);
        bandPanel = { 30, 636, 1000, 250 };
        pushPanel = { 1046, 584, 290, 302 };
        ioPanel = { 1350, 584, 140, 302 };
        for (int b = 0; b < VocalEqProcessor::NB; ++b)
        {
            auto& bc = bands[b];
            bc.on->setBounds (850, 650, 164, 32);
            bc.type->setBounds (48, 692, 610, 34);
            bc.ch->setBounds (676, 692, 338, 34);
            for (int k = 0; k < 3; ++k) bc.knobs[k]->setBounds (44 + k * 110, 740, 106, 140);
            bc.slope->setBounds (380, 770, 170, 32);
            bc.dyn->setBounds (604, 744, 120, 32);
            for (int k = 3; k < 7; ++k) bc.knobs[k]->setBounds (594 + (k - 3) * 106, 780, 104, 104);
        }
        for (int b = 0; b < VocalEqProcessor::NB; ++b) for (int k = 3; k < 7; ++k) bands[b].knobs[k]->maxKnob = 60;
        pushOn->setBounds (1062, 598, 258, 40);
        pushChar->setBounds (1062, 666, 258, 32);
        kPush->setBounds (1052, 716, 92, 150); kAir->setBounds (1144, 716, 92, 150); kPMix->setBounds (1236, 716, 92, 150);
        kIn->setBounds (1356, 592, 128, 116); kOut->setBounds (1356, 702, 128, 116);
        analyzer->setBounds (1358, 850, 124, 28);
        for (auto* k : { kIn, kOut }) k->maxKnob = 64;
        for (auto* c : content.getChildren()) c->resized();
    }

private:
    struct BandControls
    {
        juce::OwnedArray<zfu::CKnob> knobs;
        juce::OwnedArray<zfu::CButtons> btns;
        zfu::CButtons *on = nullptr, *type = nullptr, *ch = nullptr, *slope = nullptr, *dyn = nullptr;
    };
    VocalEqProcessor& proc;
    zfu::Look look;
    VEQGraph graph;
    VEQTabs tabs;
    BandControls bands[VocalEqProcessor::NB];
    juce::OwnedArray<zfu::CKnob> knobs;
    zfu::CKnob *kPush, *kAir, *kPMix, *kIn, *kOut;
    std::unique_ptr<zfu::CButtons> pushOn, pushChar, analyzer;
    juce::Rectangle<float> bandPanel, pushPanel, ioPanel;
};
