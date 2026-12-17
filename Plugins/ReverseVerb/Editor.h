#pragma once
#include "ZFCustomUI.h"
#include "Processor.h"

// =====================================================================================
//  REVERSEVERB v2 (diseno de Lucas, imagen 3): negro profundo, violeta con brillo, serif en
//  cursiva. Pantalla con la forma de onda y una seleccion movil que se ajusta a la rejilla.
// =====================================================================================

class RVWaveView : public juce::Component
{
public:
    RVWaveView (ReverseVerbProcessor& p, zfu::Look& l) : proc (p), look (l) {}

    juce::Rectangle<float> plot() const { return getLocalBounds().toFloat().reduced (24, 12).withTrimmedBottom (44); }
    int divisions() const
    {
        const float cyc = ReverseVerbProcessor::loopBars[proc.idx ("loopLen")] * 4.0f;
        return juce::jmax (1, (int) std::round (cyc / ReverseVerbProcessor::gridBeats[proc.idx ("grid")]));
    }
    float snap (float u) const { const int d = divisions(); return juce::jlimit (0.0f, 1.0f, std::round (u * d) / d); }
    float xOf (float u) const { auto p = plot(); return p.getX() + u * p.getWidth(); }
    float uOf (float x) const { auto p = plot(); return juce::jlimit (0.0f, 1.0f, (x - p.getX()) / p.getWidth()); }

    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        g.setColour (juce::Colour (0xff050506)); g.fillRoundedRectangle (r, 10);
        g.setColour (juce::Colour (0xff3a3540)); g.drawRoundedRectangle (r.reduced (0.5f), 10, 1.4f);
        auto p = plot();
        // rejilla
        const int d = divisions();
        for (int i = 0; i <= d; ++i)
        {
            const float x = p.getX() + p.getWidth() * i / d;
            g.setColour (juce::Colours::white.withAlpha (d > 32 && i % 4 ? 0.035f : 0.08f));
            g.drawVerticalLine ((int) x, p.getY(), p.getBottom());
        }
        const float s0 = juce::jmin (proc.val ("selStart"), proc.val ("selEnd")), s1 = juce::jmax (proc.val ("selStart"), proc.val ("selEnd"));
        const bool selOn = proc.on ("selOn");
        auto sel = juce::Rectangle<float> (xOf (s0), p.getY(), xOf (s1) - xOf (s0), p.getHeight());
        if (selOn)
        {
            g.setColour (look.accent.withAlpha (0.16f)); g.fillRect (sel);
        }
        // forma de onda (espejada)
        const float cy = p.getCentreY(), hh = p.getHeight() * 0.46f;
        const int P = ReverseVerbProcessor::wavePts;
        juce::Path wave, wet;
        for (int k = 0; k < P; ++k)
        {
            const float x = p.getX() + p.getWidth() * k / P;
            const float v = juce::jmin (1.0f, proc.wave[k].load() * 1.25f);
            wave.addRectangle (x, cy - v * hh, juce::jmax (1.0f, p.getWidth() / P), juce::jmax (1.0f, v * hh * 2));
            const float wv = juce::jmin (1.0f, proc.wetWave[k].load() * 1.6f);
            wet.addRectangle (x, cy - wv * hh, juce::jmax (1.0f, p.getWidth() / P), juce::jmax (0.5f, wv * hh * 2));
        }
        g.setColour (look.accent.withAlpha (0.55f));
        g.fillPath (wave);
        if (selOn) { g.saveState(); g.reduceClipRegion (sel.toNearestInt()); g.setColour (look.accent.brighter (0.35f)); g.fillPath (wave); g.restoreState(); }
        g.setColour (juce::Colours::white.withAlpha (0.22f)); g.fillPath (wet);   // la reverb que sale
        g.setColour (look.accent.withAlpha (0.35f)); g.drawHorizontalLine ((int) cy, p.getX(), p.getRight());
        // seleccion: bordes y manijas
        if (selOn)
        {
            g.setColour (juce::Colours::white.withAlpha (0.9f));
            g.drawVerticalLine ((int) sel.getX(), sel.getY(), sel.getBottom());
            g.drawVerticalLine ((int) sel.getRight(), sel.getY(), sel.getBottom());
            g.setColour (look.accent.withAlpha (0.85f)); g.drawLine (sel.getX(), sel.getY(), sel.getRight(), sel.getY(), 1.5f);
            for (float x : { sel.getX(), sel.getRight() })
            {
                auto h = juce::Rectangle<float> (x - 8, sel.getY() - 8, 16, 16);
                g.setColour (look.accent); g.fillRect (h);
                g.setColour (juce::Colours::white.withAlpha (0.8f)); g.drawRect (h, 1.2f);
            }
        }
        // cabezal de reproduccion
        const float ph = xOf (proc.playPos.load());
        g.setColour (juce::Colours::white.withAlpha (0.5f)); g.drawVerticalLine ((int) ph, p.getY(), p.getBottom());
        // eje de tiempo
        auto axis = r.reduced (24, 0).withTop (p.getBottom() + 4).withHeight (40);
        g.setColour (juce::Colours::white.withAlpha (0.7f)); g.drawHorizontalLine ((int) axis.getY() + 2, p.getX(), p.getRight());
        const float secs = proc.cycleSeconds.load();
        const int labels = 6;
        g.setFont (zfc::serif (19.0f, false));
        for (int i = 0; i < labels; ++i)
        {
            const float u = (float) i / (labels - 1), x = xOf (u);
            g.drawVerticalLine ((int) x, axis.getY() - 6, axis.getY() + 8);
            const float t = u * secs;
            const juce::String lab = juce::String ((int) t / 60) + ":" + juce::String ((int) std::fmod (t, 60.0f)).paddedLeft ('0', 2) + "." + juce::String ((int) (std::fmod (t, 1.0f) * 10));
            auto lr = i == 0 ? juce::Rectangle<float> (x - 4, axis.getY() + 10, 90, 26) : i == labels - 1 ? juce::Rectangle<float> (x - 86, axis.getY() + 10, 90, 26) : juce::Rectangle<float> (x - 45, axis.getY() + 10, 90, 26);
            zfu::italicText (g, lab, lr, i == 0 ? juce::Justification::centredLeft : i == labels - 1 ? juce::Justification::centredRight : juce::Justification::centred, 0.15f);
        }
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        const float s0 = juce::jmin (proc.val ("selStart"), proc.val ("selEnd")), s1 = juce::jmax (proc.val ("selStart"), proc.val ("selEnd"));
        const float x = e.position.x;
        if (std::abs (x - xOf (s0)) < 12) drag = 1;
        else if (std::abs (x - xOf (s1)) < 12) drag = 2;
        else if (x > xOf (s0) && x < xOf (s1)) { drag = 3; grabU = uOf (x); grab0 = s0; grab1 = s1; }
        else { drag = 2; anchor = snap (uOf (x)); set (anchor, anchor); }
        for (auto* id : { "selStart", "selEnd" }) proc.apvts.getParameter (id)->beginChangeGesture();
        if (! proc.on ("selOn")) proc.setParam ("selOn", 1.0f);
    }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        const float s0 = juce::jmin (proc.val ("selStart"), proc.val ("selEnd")), s1 = juce::jmax (proc.val ("selStart"), proc.val ("selEnd"));
        const float u = snap (uOf (e.position.x));
        if (drag == 1) set (u, s1);
        else if (drag == 2) set (s0 == s1 ? anchor : s0, u);
        else if (drag == 3)
        {
            const float du = uOf (e.position.x) - grabU, w = grab1 - grab0;
            const float n0 = snap (juce::jlimit (0.0f, 1.0f - w, grab0 + du));
            set (n0, n0 + w);
        }
        repaint();
    }
    void mouseUp (const juce::MouseEvent&) override { for (auto* id : { "selStart", "selEnd" }) proc.apvts.getParameter (id)->endChangeGesture(); drag = 0; }
    void mouseDoubleClick (const juce::MouseEvent&) override { set (0.0f, 1.0f); }
    void set (float a, float b) { proc.setParam ("selStart", juce::jmin (a, b)); proc.setParam ("selEnd", juce::jmax (a, b)); }

private:
    ReverseVerbProcessor& proc;
    zfu::Look& look;
    int drag = 0; float grabU = 0, grab0 = 0, grab1 = 0, anchor = 0;
};

// boton de transporte dibujado (play / stop / loop)
struct RVTransport : public juce::Component, private juce::Timer
{
    int kind; std::function<bool()> lit; std::function<void()> onClick; zfu::Look* look;
    RVTransport (int k, zfu::Look& l) : kind (k), look (&l) { startTimerHz (10); }
    void timerCallback() override { repaint(); }
    void mouseUp (const juce::MouseEvent& e) override { if (getLocalBounds().contains (e.getPosition()) && onClick) onClick(); }
    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat().reduced (1);
        const bool on = lit && lit();
        g.setColour (juce::Colour (on ? 0xff1a1222 : 0xff0b0b0d)); g.fillRoundedRectangle (r, 5);
        if (on) { g.setColour (look->accent.withAlpha (0.3f)); g.drawRoundedRectangle (r.expanded (1), 6, 4.0f); }
        g.setColour (on ? look->accent : juce::Colour (0xff34313a)); g.drawRoundedRectangle (r, 5, 1.4f);
        g.setColour (juce::Colours::white.withAlpha (0.92f));
        auto c = r.getCentre(); const float s = r.getHeight() * 0.22f;
        juce::Path p;
        if (kind == 0) { p.addTriangle (c.x - s * 0.8f, c.y - s, c.x - s * 0.8f, c.y + s, c.x + s, c.y); g.fillPath (p); }
        else if (kind == 1) g.fillRect (juce::Rectangle<float> (s * 1.6f, s * 1.6f).withCentre (c));
        else
        {
            p.addCentredArc (c.x, c.y, s * 1.4f, s, 0, 0.4f, juce::MathConstants<float>::pi - 0.4f, true);
            p.addCentredArc (c.x, c.y, s * 1.4f, s, 0, juce::MathConstants<float>::pi + 0.4f, juce::MathConstants<float>::twoPi - 0.4f, true);
            g.strokePath (p, juce::PathStrokeType (2.0f));
            juce::Path a; a.addTriangle (c.x + s * 0.5f, c.y + s - 4, c.x + s * 0.5f, c.y + s + 4, c.x - s * 0.1f, c.y + s); g.fillPath (a);
            juce::Path b; b.addTriangle (c.x - s * 0.5f, c.y - s - 4, c.x - s * 0.5f, c.y - s + 4, c.x + s * 0.1f, c.y - s); g.fillPath (b);
        }
    }
};

// boton para arrastrar el audio con la succion al playlist del DAW
struct RVDragOut : public juce::Component, public juce::SettableTooltipClient
{
    ReverseVerbProcessor& proc; zfu::Look* look;
    juce::String status;
    bool dragging = false;
    RVDragOut (ReverseVerbProcessor& p, zfu::Look& l) : proc (p), look (&l)
    {
        setTooltip ("Arrastralo al playlist: la succion termina justo donde arranca la parte elegida");
        setMouseCursor (juce::MouseCursor::DraggingHandCursor);
    }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (dragging || e.getDistanceFromDragStart() < 6) return;
        dragging = true;
        juce::String err;
        const auto f = proc.renderSelection (proc.on ("dragWet"), err);
        if (f.existsAsFile())
        {
            status = "LISTO";
            juce::DragAndDropContainer::performExternalDragDropOfFiles ({ f.getFullPathName() }, false, this, [this] { dragging = false; });
        }
        else { status = "SIN AUDIO"; dragging = false; juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::InfoIcon, "REVERSEVERB", err); }
        repaint();
    }
    void mouseUp (const juce::MouseEvent& e) override
    {
        if (e.getDistanceFromDragStart() >= 6) { dragging = false; return; }
        // clic: lo guarda y abre la carpeta
        juce::String err;
        const auto f = proc.renderSelection (proc.on ("dragWet"), err);
        if (f.existsAsFile()) { f.revealToUser(); status = "GUARDADO"; }
        else juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::InfoIcon, "REVERSEVERB", err);
        repaint();
    }
    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat().reduced (1);
        g.setColour (juce::Colour (0xff140f1a)); g.fillRoundedRectangle (r, 5);
        g.setColour (look->accent.withAlpha (0.3f)); g.drawRoundedRectangle (r.expanded (1), 6, 3.0f);
        g.setColour (look->accent); g.drawRoundedRectangle (r, 5, 1.4f);
        // icono: onda + flecha
        auto ic = r.removeFromLeft (r.getHeight()).reduced (10);
        g.setColour (juce::Colours::white.withAlpha (0.9f));
        for (int i = 0; i < 5; ++i) { const float h = ic.getHeight() * (i == 2 ? 0.9f : i % 2 ? 0.6f : 0.35f); g.fillRect (ic.getX() + i * ic.getWidth() / 5.0f, ic.getCentreY() - h * 0.5f, 2.2f, h); }
        juce::Path a; a.addArrow ({ ic.getRight() - 4, ic.getBottom(), ic.getRight() + 8, ic.getY() + 2 }, 2.0f, 8.0f, 7.0f);
        g.setColour (look->accent.brighter (0.4f)); g.fillPath (a);
        g.setColour (juce::Colours::white);
        g.setFont (zfc::serif (16.0f, false));
        g.drawText (status.isNotEmpty() ? status : "ARRASTRAR", r.reduced (4, 0), juce::Justification::centred);
    }
};

class ReverseVerbEditor : public zf::EditorBase
{
public:
    explicit ReverseVerbEditor (ReverseVerbProcessor& p)
        : EditorBase (p, "REVERSEVERB", "reverse reverb", {}, 1600, 820, 0.0f), proc (p), wave (p, look)
    {
        header.showTitle = false;
        header.hideButtonsForCustom (false);
        look.style = zfu::KnobStyle::glow;
        look.serifLabels = true;
        look.accent = juce::Colour (0xffb45cff);
        look.text = juce::Colour (0xffece8f2); look.dim = juce::Colour (0xff8b8594);
        look.refresh();
        auto& st = p.apvts;
        auto knob = [&] (const char* id, const char* nm, float nameH = 19.0f)
        {
            auto* k = knobs.add (new zfu::CKnob (st, id, look, nm));
            k->italic = true; k->nameH = nameH; k->valueH = 19.0f;
            content.addAndMakeVisible (k); return k;
        };
        for (auto [id, nm] : std::initializer_list<std::pair<const char*, const char*>> { { "revTime", "REVERSE TIME" }, { "decay", "DECAY" }, { "damp", "DAMP" }, { "lpf", "HIGH CUT" }, { "hpf", "LOW CUT" } })
            row.add (knob (id, nm));
        kMix = knob ("mix", "MIX", 22.0f); kOut = knob ("output", "OUTPUT", 22.0f);
        kPre = knob ("predelay", ""); kPre->showName = false; kPre->showValue = false;
        kSuck = knob ("curve", ""); kSuck->showName = false; kSuck->showValue = false;

        mode = std::make_unique<zfu::CButtons> (st, "mode", look);
        mode->fontH = 17.0f; mode->radius = 8.0f;
        content.addAndMakeVisible (*mode);
        align = std::make_unique<zfu::CButtons> (st, "align", look, juce::StringArray { "ALIGN (SUCCION ANTES DE LA VOZ)" });
        align->toggleMode = true; align->fontH = 13.0f;
        content.addAndMakeVisible (*align);

        power = std::make_unique<zfu::PowerButton> (st, "power", look);
        content.addAndMakeVisible (*power);
        for (int i = 0; i < 3; ++i) { tr[i] = std::make_unique<RVTransport> (i, look); content.addAndMakeVisible (*tr[i]); }
        tr[0]->lit = [this] { return proc.on ("power"); };       tr[0]->onClick = [this] { proc.setParam ("power", 1.0f); };
        tr[1]->lit = [this] { return ! proc.on ("power"); };     tr[1]->onClick = [this] { proc.setParam ("power", 0.0f); };
        tr[2]->lit = [this] { return proc.on ("selOn"); };       tr[2]->onClick = [this] { proc.setParam ("selOn", proc.on ("selOn") ? 0.0f : 1.0f); };

        for (auto* cb : { &loopBox, &gridBox }) { cb->setLookAndFeel (&look); content.addAndMakeVisible (*cb); }
        loopBox.addItemList ({ "Pantalla: 1 comp.", "Pantalla: 2 comp.", "Pantalla: 4 comp.", "Pantalla: 8 comp." }, 1);
        gridBox.addItemList ({ "1/4", "1/8", "1/16", "1 Bar" }, 1);
        loopAtt = std::make_unique<zf::CA> (st, "loopLen", loopBox);
        gridAtt = std::make_unique<zf::CA> (st, "grid", gridBox);
        content.addAndMakeVisible (wave);
        dragOut = std::make_unique<RVDragOut> (p, look);
        content.addAndMakeVisible (*dragOut);
        wetOnly = std::make_unique<zfu::CButtons> (st, "dragWet", look, juce::StringArray { "SOLO REVERB" });
        wetOnly->toggleMode = true; wetOnly->fontH = 13.0f;
        content.addAndMakeVisible (*wetOnly);
        layoutContent();
    }
    ~ReverseVerbEditor() override { loopBox.setLookAndFeel (nullptr); gridBox.setLookAndFeel (nullptr); }

    void tick() override { wave.repaint(); }

    void paintContent (juce::Graphics& g) override
    {
        const float W = (float) baseW, H = (float) baseH;
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff0c0b0f), W * 0.5f, H * 0.2f, juce::Colour (0xff030304), 0, H, true));
        g.fillAll();
        // titulo
        g.setColour (juce::Colours::white.withAlpha (0.96f));
        g.setFont (zfc::serif (78.0f, false, 0.06f));
        auto tr2 = juce::Rectangle<float> (300, 4, 800, 92);
        zfu::italicText (g, "REVERSE  VERB", tr2, juce::Justification::centred, 0.2f);
        for (auto lr : { juce::Rectangle<float> (390, 102, 190, 1.4f), juce::Rectangle<float> (820, 102, 190, 1.4f) })
        {
            g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.0f), lr.getX(), 0, juce::Colours::white.withAlpha (0.7f), lr.getCentreX(), 0, false));
            g.fillRect (lr.withWidth (lr.getWidth() * 0.5f));
            g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.7f), lr.getCentreX(), 0, juce::Colours::white.withAlpha (0.0f), lr.getRight(), 0, false));
            g.fillRect (lr.withLeft (lr.getCentreX()));
        }
        // icono de onda (en lugar del de carpeta: es audio en vivo)
        {
            auto ic = juce::Rectangle<float> (48, 150, 70, 46);
            g.setColour (juce::Colour (0xff0b0b0d)); g.fillRoundedRectangle (ic, 5);
            g.setColour (juce::Colour (0xff34313a)); g.drawRoundedRectangle (ic, 5, 1.3f);
            g.setColour (juce::Colours::white.withAlpha (0.85f));
            for (int i = 0; i < 9; ++i) { const float h = (i % 3 == 1 ? 18.0f : i % 2 ? 10.0f : 6.0f); g.fillRect (ic.getX() + 15 + i * 4.6f, ic.getCentreY() - h * 0.5f, 2.4f, h); }
        }
        // divisores
        g.setColour (juce::Colours::white.withAlpha (0.12f));
        g.drawVerticalLine (1086, 156, 190);
        g.drawVerticalLine (560, 556, 790);
        g.drawVerticalLine (1416, 236, 790);
        // rotulos
        g.setColour (look.text);
        g.setFont (zfc::serif (20.0f, false, 0.25f));
        g.drawText ("GRID", juce::Rectangle<float> (1120, 152, 100, 46), juce::Justification::centredRight);
        g.drawText ("MODE", juce::Rectangle<float> (52, 552, 200, 30), juce::Justification::centredLeft);
        g.drawText ("PRE-DELAY", juce::Rectangle<float> (50, 716, 160, 30), juce::Justification::centredLeft);
        g.drawText ("SUCK", juce::Rectangle<float> (330, 716, 100, 30), juce::Justification::centredLeft);
        g.setFont (zfc::serif (20.0f, false));
        zfu::italicText (g, kPre->param->getCurrentValueAsText(), juce::Rectangle<float> (262, 716, 70, 30), juce::Justification::centredLeft, 0.16f);
        zfu::italicText (g, kSuck->param->getCurrentValueAsText(), juce::Rectangle<float> (494, 716, 70, 30), juce::Justification::centredLeft, 0.16f);
        g.setColour (look.dim); g.setFont (zfc::serif (14.0f, false));
        g.drawText (juce::CharPointer_UTF8 ("Arrastr\xc3\xa1 en la onda para elegir la parte (doble clic: todo).  ARRASTRAR: lleva la succi\xc3\xb3n al playlist  |  clic: guarda el WAV en Documentos/zerofive"), juce::Rectangle<float> (48, 518, 1300, 22), juce::Justification::centredLeft);
    }

    void layoutContent() override
    {
        power->setBounds (36, 22, 66, 66);
        header.setBounds (1068, 24, 512, 56);
        loopBox.setBounds (128, 150, 262, 46);
        dragOut->setBounds (398, 150, 150, 46);
        wetOnly->setBounds (554, 150, 106, 46);
        tr[0]->setBounds (672, 150, 84, 46); tr[1]->setBounds (784, 150, 84, 46); tr[2]->setBounds (894, 150, 84, 46);
        gridBox.setBounds (1236, 150, 146, 46);
        wave.setBounds (48, 234, 1340, 282);
        mode->setBounds (48, 590, 470, 48);
        align->setBounds (48, 652, 470, 34);
        kPre->setBounds (196, 700, 64, 64);
        kSuck->setBounds (420, 700, 64, 64);
        for (int i = 0; i < row.size(); ++i) { row[i]->setBounds (590 + i * 166, 548, 160, 238); row[i]->maxKnob = 118; row[i]->resized(); }
        kOut->maxKnob = 120; kOut->resized();
        kMix->setBounds (1432, 240, 156, 250);
        kOut->setBounds (1442, 520, 136, 230);
    }

private:
    ReverseVerbProcessor& proc;
    zfu::Look look;
    RVWaveView wave;
    juce::OwnedArray<zfu::CKnob> knobs;
    juce::Array<zfu::CKnob*> row;
    zfu::CKnob *kMix, *kOut, *kPre, *kSuck;
    std::unique_ptr<zfu::CButtons> mode, align, wetOnly;
    std::unique_ptr<RVDragOut> dragOut;
    std::unique_ptr<zfu::PowerButton> power;
    std::unique_ptr<RVTransport> tr[3];
    juce::ComboBox loopBox, gridBox;
    std::unique_ptr<zf::CA> loopAtt, gridAtt;
};
