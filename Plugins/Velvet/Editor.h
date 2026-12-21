#pragma once
#include "Processor.h"
#include "HustleKit.h"
#include "ZFLook.h"

// =====================================================================================
//  ZF VELVET - interfaz (lienzo 1600 x 900, se abre a 1280 x 720 como la referencia)
// =====================================================================================
namespace vui
{
    inline const juce::Colour bg { 0xff0b080d }, text { 0xffdcd6e2 }, dim { 0xff8d8396 }, purple { 0xffa45cff }, purpleHi { 0xffd7b6ff }, line { 0xff2c2333 };
    using R = juce::Rectangle<float>;
    inline void chassis (juce::Graphics& g, R r, float c = 8.0f)
    {
        g.setColour (juce::Colours::black.withAlpha (0.55f)); g.fillRoundedRectangle (r.translated (0, 3), c);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff1d1820), r.getX(), r.getY(), juce::Colour (0xff0d0a0f), r.getX(), r.getBottom(), false));
        g.fillRoundedRectangle (r, c);
        g.setColour (juce::Colour (0xff3d3343)); g.drawRoundedRectangle (r.reduced (0.6f), c, 1.3f);
        g.setColour (juce::Colours::black.withAlpha (0.7f)); g.drawRoundedRectangle (r.reduced (2.5f), c, 1.0f);
    }
    inline void screen (juce::Graphics& g, R r)
    {
        g.setColour (juce::Colour (0xff050307)); g.fillRoundedRectangle (r, 5);
        g.setGradientFill (juce::ColourGradient (purple.withAlpha (0.10f), r.getCentreX(), r.getBottom(), juce::Colours::transparentBlack, r.getCentreX(), r.getY(), false)); g.fillRoundedRectangle (r, 5);
        g.setColour (juce::Colour (0xff2e2536)); g.drawRoundedRectangle (r, 5, 1.2f);
    }
    inline void led (juce::Graphics& g, R r, bool on)
    {
        if (on) { g.setColour (purple.withAlpha (0.35f)); g.fillRoundedRectangle (r.expanded (5), 4); }
        g.setColour (juce::Colour (0xff121014)); g.fillRoundedRectangle (r.expanded (2), 3);
        g.setColour (on ? juce::Colour (0xfff3e6ff) : juce::Colour (0xff3a3040)); g.fillRoundedRectangle (r, 2);
    }
    inline void screw (juce::Graphics& g, float x, float y)
    {
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff6e6872), x - 5, y - 5, juce::Colour (0xff17141a), x + 5, y + 5, false)); g.fillEllipse (x - 6.5f, y - 6.5f, 13, 13);
        g.setColour (juce::Colours::black.withAlpha (0.8f)); g.drawLine (x - 4, y - 2, x + 4, y + 2, 1.4f);
    }
    inline void title (juce::Graphics& g, const juce::String& s, R r, float h = 21.0f, juce::Justification j = juce::Justification::centred)
    {
        g.setColour (text); g.setFont (zfc::serif (h, false, 0.08f)); g.drawText (s, r, j);
    }
    inline void small (juce::Graphics& g, const juce::String& s, R r, float h = 14.0f, juce::Colour c = text)
    {
        g.setColour (c); g.setFont (zfc::serif (h, false, 0.06f)); g.drawText (s, r, juce::Justification::centred);
    }
}

// teclado violeta
class VelvetKeyboard : public juce::MidiKeyboardComponent
{
public:
    explicit VelvetKeyboard (juce::MidiKeyboardState& s) : juce::MidiKeyboardComponent (s, juce::MidiKeyboardComponent::horizontalKeyboard)
    {
        setScrollButtonsVisible (false); setAvailableRange (36, 96); setBlackNoteLengthProportion (0.6f);
        setColour (juce::MidiKeyboardComponent::keyDownOverlayColourId, juce::Colours::transparentBlack);
        setColour (juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId, juce::Colours::transparentBlack);
        setWantsKeyboardFocus (false);
    }
    void resized() override { juce::MidiKeyboardComponent::resized(); setKeyWidth ((float) getWidth() / 36.0f); }
    void drawWhiteNote (int note, juce::Graphics& g, juce::Rectangle<float> a, bool down, bool over, juce::Colour, juce::Colour) override
    {
        auto r = a.reduced (0.8f, 0);
        g.setGradientFill (juce::ColourGradient (down ? juce::Colour (0xffb98fd6) : juce::Colour (0xffd9cbe2), r.getX(), r.getY(), down ? juce::Colour (0xff8a5fae) : juce::Colour (0xffa184b2), r.getX(), r.getBottom(), false));
        g.fillRoundedRectangle (r, 2.5f);
        if (down) { g.setColour (vui::purple.withAlpha (0.35f)); g.fillRoundedRectangle (r, 2.5f); }
        if (over && ! down) { g.setColour (juce::Colours::white.withAlpha (0.18f)); g.fillRoundedRectangle (r, 2.5f); }
        g.setColour (juce::Colour (0xff241a2b)); g.drawRoundedRectangle (r, 2.5f, 0.9f);
        g.setColour (juce::Colours::black.withAlpha (0.35f)); g.fillRect (r.withHeight (6));
        if (note % 12 == 0) { g.setColour (juce::Colour (0xff5a4766)); g.setFont (zfc::serif (12.0f)); g.drawText ("C" + juce::String (note / 12 - 1), r.withTrimmedTop (r.getHeight() - 20), juce::Justification::centred); }
    }
    void drawBlackNote (int, juce::Graphics& g, juce::Rectangle<float> a, bool down, bool over, juce::Colour) override
    {
        auto r = a.reduced (1.2f, 0).withTrimmedBottom (2);
        g.setColour (juce::Colours::black.withAlpha (0.5f)); g.fillRect (r.translated (1.5f, 2.0f));
        g.setGradientFill (juce::ColourGradient (down ? juce::Colour (0xff4a2a5e) : juce::Colour (0xff1e1922), r.getX(), r.getY(), juce::Colour (0xff050406), r.getX(), r.getBottom(), false));
        g.fillRoundedRectangle (r, 2);
        g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (over ? 0.24f : 0.14f), r.getX(), r.getY(), juce::Colours::transparentWhite, r.getX(), r.getY() + r.getHeight() * 0.7f, false));
        g.fillRect (r.reduced (r.getWidth() * 0.2f, 2).withTrimmedBottom (r.getHeight() * 0.15f));
    }
};

// rueda de pitch / mod
struct VelvetWheel : public juce::Component, public juce::SettableTooltipClient
{
    std::atomic<float>& target; bool spring; float v; std::function<void()> changed;
    VelvetWheel (std::atomic<float>& t, bool springBack) : target (t), spring (springBack), v (springBack ? 0.5f : 0.0f) {}
    void set (float nv) { v = juce::jlimit (0.0f, 1.0f, nv); target = spring ? v * 2.0f - 1.0f : v; repaint(); }
    void mouseDown (const juce::MouseEvent& e) override { start = v; startY = e.position.y; }
    void mouseDrag (const juce::MouseEvent& e) override { set (start - (e.position.y - startY) / (float) getHeight()); }
    void mouseUp (const juce::MouseEvent&) override { if (spring) set (0.5f); }
    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat().reduced (3, 2);
        g.setColour (juce::Colour (0xff060407)); g.fillRoundedRectangle (r, 6);
        auto w = r.reduced (5, 6);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff1b1520), w.getX(), w.getY(), juce::Colour (0xff4a3b56), w.getCentreX(), w.getY(), true)); g.fillRoundedRectangle (w, 5);
        for (int i = 0; i < 18; ++i)
        {
            const float y = w.getY() + std::fmod ((float) i / 18.0f + (1.0f - v) * 0.35f, 1.0f) * w.getHeight();
            g.setColour (juce::Colours::white.withAlpha (0.05f + 0.12f * std::sin ((y - w.getY()) / w.getHeight() * 3.14f))); g.drawHorizontalLine ((int) y, w.getX() + 2, w.getRight() - 2);
        }
        const float y = w.getBottom() - v * w.getHeight();
        g.setColour (vui::purpleHi.withAlpha (0.9f)); g.fillRect (w.getX() + 2, y - 2, w.getWidth() - 4, 4.0f);
        g.setGradientFill (juce::ColourGradient (juce::Colours::black.withAlpha (0.75f), w.getX(), w.getY(), juce::Colours::transparentBlack, w.getX(), w.getY() + 24, false)); g.fillRect (w.withHeight (24));
        g.setGradientFill (juce::ColourGradient (juce::Colours::transparentBlack, w.getX(), w.getBottom() - 24, juce::Colours::black.withAlpha (0.75f), w.getX(), w.getBottom(), false)); g.fillRect (w.withTop (w.getBottom() - 24));
    }
    float start = 0, startY = 0;
};

class VelvetEditor : public hk::ScaledEditor, private juce::Timer
{
public:
    using R = juce::Rectangle<float>;
    explicit VelvetEditor (VelvetProcessor& p)
        : hk::ScaledEditor (p), proc (p), look (pal), kb (p.keyboard), bendW (p.uiBend, true), modW (p.uiMod, false)
    {
        pal.text = vui::text; pal.dim = vui::dim; pal.panel = juce::Colour (0xff141017); pal.line = vui::line; pal.knobStyle = 0; pal.lightUI = false;
        pal.accent = vui::purple; pal.accentText = juce::Colours::white;
        pal.font = [] (float h, bool b) { return zfc::font (h, b); };
        pal.labelFont = [] (float h, bool b) { return zfc::serif (h, b); };
        look.refresh(); setLookAndFeel (&look);
        auto& st = proc.apvts;

        // ---- motores
        for (int e = 0; e < 4; ++e)
        {
            const juce::String id = vv::engId (e);
            const char* labs[4] = { "TUNE", "DETUNE", "UNISON", "LEVEL" };
            const char* ids[4] = { "Tune", "Det", "Uni", "Level" };
            for (int k = 0; k < 4; ++k) { auto* kn = knob (id + ids[k], labs[k], 15.0f); engKnobs[e][k] = kn; }
            engKnobs[e][0]->slider.getProperties().set ("bipolar", true);
            engLed[e].onClick = [this, id] { toggle (id + "On"); };
            engLed[e].draw = [this, id] (juce::Graphics& g, R r, bool, bool) { vui::led (g, r.reduced (3), proc.on (id + "On")); };
            content.addAndMakeVisible (engLed[e]);
            for (int d = 0; d < 2; ++d)
            {
                arrow[e][d].onClick = [this, e, d] { stepType (e, d == 0 ? -1 : 1); };
                arrow[e][d].draw = [d] (juce::Graphics& g, R r, bool h, bool) { g.setColour (vui::text.withAlpha (h ? 1.0f : 0.7f)); hk::icon::chevron (g, r.reduced (6, 9), d == 1, 1.6f); };
                content.addAndMakeVisible (arrow[e][d]);
            }
            display[e].onClick = [this, e] { openEngine (e); };
            display[e].draw = [this, e] (juce::Graphics& g, R r, bool h, bool) { drawEngineDisplay (g, e, r, h); };
            display[e].setTooltip ("Clic: editar el motor (perillas extra, modelo, paneo)");
            content.addAndMakeVisible (display[e]);
        }

        // ---- modulacion
        const char* tabs[6] = { "LFO 1", "LFO 2", "ENV 1", "ENV 2", "VEL", "MW" };
        for (int t = 0; t < 6; ++t)
        {
            modTab[t].onClick = [this, t] { setModTab (t); };
            modTab[t].draw = [this, t, name = juce::String (tabs[t])] (juce::Graphics& g, R r, bool h, bool)
            {
                const bool on = modSel == t;
                g.setColour (on ? juce::Colour (0xff2b1f36) : juce::Colour (0xff120e15).brighter (h ? 0.08f : 0.0f)); g.fillRect (r.reduced (0, 0.5f));
                g.setColour (on ? vui::purple : juce::Colour (0xff2c2333)); g.drawRect (r.reduced (0, 0.5f), on ? 1.4f : 1.0f);
                g.setColour (on ? vui::purpleHi : vui::text.withAlpha (0.8f)); g.setFont (zfc::serif (14.0f)); g.drawText (name, r, juce::Justification::centred);
            };
            content.addAndMakeVisible (modTab[t]);
        }
        modDisplay.draw = [this] (juce::Graphics& g, R r, bool, bool) { drawModDisplay (g, r); };
        modDisplay.onClick = [this] { modWaveMenu(); };
        modDisplay.setTooltip ("Clic: forma del LFO / destino");
        content.addAndMakeVisible (modDisplay);
        modDest.onClick = [this] { modDestMenu(); };
        modDest.draw = [this] (juce::Graphics& g, R r, bool h, bool)
        {
            g.setColour (juce::Colour (0xff0a070c).withAlpha (0.85f)); g.fillRoundedRectangle (r, 3);
            g.setColour (h ? vui::purpleHi : vui::purple.withAlpha (0.7f)); g.drawRoundedRectangle (r, 3, 1);
            g.setColour (vui::text); g.setFont (zfc::font (13.0f));
            g.drawText (juce::String (juce::CharPointer_UTF8 ("\xe2\x86\x92 ")) + vv::dests()[proc.idx (destId())].toUpperCase(), r, juce::Justification::centred);
        };
        content.addAndMakeVisible (modDest);
        matrixB.onClick = [this] { openMatrix(); };
        matrixB.draw = [] (juce::Graphics& g, R r, bool h, bool) { g.setColour (h ? vui::purpleHi : vui::dim); g.setFont (zfc::serif (13.0f, false, 0.1f)); g.drawText ("MATRIX", r, juce::Justification::centred); g.drawRoundedRectangle (r.reduced (1), 3, 1); };
        matrixB.setTooltip ("Matriz de modulacion completa: LFOs, envolventes, velocidad, mod wheel, aftertouch y 6 slots libres");
        content.addAndMakeVisible (matrixB);
        buildModKnobs();

        // ---- filtro
        fLed.onClick = [this] { toggle ("fOn"); }; fLed.draw = [this] (juce::Graphics& g, R r, bool, bool) { vui::led (g, r.reduced (3), proc.on ("fOn")); }; content.addAndMakeVisible (fLed);
        knob ("fCut", "CUTOFF", 15.0f); knob ("fRes", "RES", 15.0f); knob ("fDrive", "DRIVE", 15.0f); knob ("fKey", "KEY", 13.0f);
        fType = std::make_unique<hk::Combo> (st, "fType"); content.addAndMakeVisible (*fType);
        fDisplay.draw = [this] (juce::Graphics& g, R r, bool, bool) { drawFilterDisplay (g, r); };
        content.addAndMakeVisible (fDisplay);
        // ---- env (sliders verticales)
        for (int k = 0; k < 4; ++k)
        {
            const char* ids[4] = { "aA", "aD", "aS", "aR" };
            auto* s = envS.add (new juce::Slider (juce::Slider::LinearVertical, juce::Slider::NoTextBox));
            s->setLookAndFeel (&faderLook); content.addAndMakeVisible (s);
            envAtt.add (new juce::AudioProcessorValueTreeState::SliderAttachment (st, ids[k], *s));
            s->onValueChange = [this] { content.repaint (909, 390, 256, 197); };
        }
        // ---- fx
        fxLed.onClick = [this] { const bool any = proc.val ("fxCh") + proc.val ("fxDly") + proc.val ("fxRev") > 0.5f; if (any) { for (auto id : { "fxCh", "fxDly", "fxRev" }) proc.setParam (id, 0); } else { proc.setParam ("fxCh", 20); proc.setParam ("fxRev", 20); } };
        fxLed.draw = [this] (juce::Graphics& g, R r, bool, bool) { vui::led (g, r.reduced (3), proc.val ("fxCh") + proc.val ("fxDly") + proc.val ("fxRev") > 0.5f); }; content.addAndMakeVisible (fxLed);
        knob ("fxCh", "CHORUS", 15.0f); knob ("fxDly", "DELAY", 15.0f); knob ("fxRev", "REVERB", 15.0f); knob ("fxSpace", "SPACE", 15.0f);
        fxEdit.onClick = [this] { openFx(); };
        fxEdit.draw = [] (juce::Graphics& g, R r, bool h, bool) { g.setColour (h ? vui::purpleHi : vui::dim); g.setFont (zfc::serif (13.0f, false, 0.1f)); g.drawText ("PHASER  SAT  DIST  COMP  EQ  WIDTH  ...", r, juce::Justification::centred); };
        fxEdit.setTooltip ("Todos los efectos: chorus, delay, reverb, phaser, saturacion, distorsion, ancho estereo, compresion y EQ");
        content.addAndMakeVisible (fxEdit);

        // ---- firmas
        knob ("morph", " ", 1.0f);
        knob ("hTime", "TIMING", 15.0f); knob ("hVelo", "VELO", 15.0f); knob ("hTune", "TUNE", 15.0f);
        knob ("dark", "AMOUNT", 15.0f);
        knob ("crRange", "RANGE", 15.0f); knob ("crMix", "MIX", 15.0f);
        knob ("texMix", "MIX", 15.0f); knob ("texRate", "MOTION", 13.0f);
        pairB.onClick = [this] { menuFor ("morphPair", pairB); };
        pairB.draw = [this] (juce::Graphics& g, R r, bool h, bool) { g.setColour (h ? vui::purpleHi : vui::dim); g.setFont (zfc::font (11.5f)); g.drawText (vv::morphPairs()[proc.idx ("morphPair")], r, juce::Justification::centred); };
        pairB.setTooltip ("Que motores mezcla VELVET MORPH (A a la izquierda, B a la derecha)");
        content.addAndMakeVisible (pairB);

        // ---- cabecera: modo de voz, glide, voces, sensibilidad, master, ajustes
        modeB.onClick = [this] { proc.setParam ("mode", (float) ((proc.idx ("mode") + 1) % 3)); };
        modeB.draw = [this] (juce::Graphics& g, R r, bool, bool) { vui::led (g, r.reduced (3), proc.idx ("mode") != 0); };
        modeB.setTooltip ("Modo de voz: POLY / MONO / LEGATO");
        content.addAndMakeVisible (modeB);
        knob ("glide", " ", 1.0f); knob ("voices", " ", 1.0f); knob ("velSens", " ", 1.0f); knob ("master", " ", 1.0f);
        gearB.onClick = [this] { settingsMenu(); };
        gearB.draw = [] (juce::Graphics& g, R r, bool h, bool) { vui::led (g, r.reduced (3), false); g.setColour (h ? vui::purpleHi : vui::text.withAlpha (0.6f)); hk::icon::gear (g, r.reduced (6), 1.3f); };
        gearB.setTooltip ("Ajustes: bend, init, carpeta de presets");
        content.addAndMakeVisible (gearB);

        // ---- presets
        presetB.onClick = [this] { presetMenu(); };
        presetB.draw = [this] (juce::Graphics& g, R r, bool h, bool)
        {
            vui::screen (g, r);
            g.setColour (h ? vui::purpleHi : vui::text); g.setFont (zfc::serif (17.0f));
            g.drawText (proc.currentName, r.withTrimmedBottom (14), juce::Justification::centred);
            const int i = proc.getCurrentProgram();
            g.setColour (vui::dim); g.setFont (zfc::font (11.5f));
            if (juce::isPositiveAndBelow (i, (int) proc.factory.size()) && proc.factory[(size_t) i].name == proc.currentName) g.drawText (proc.factory[(size_t) i].category.toUpperCase() + "  |  " + juce::String (i + 1) + " / " + juce::String ((int) proc.factory.size()), r.withTrimmedTop (r.getHeight() - 20), juce::Justification::centred);
            else g.drawText ("USER", r.withTrimmedTop (r.getHeight() - 20), juce::Justification::centred);
        };
        content.addAndMakeVisible (presetB);
        auto ic = [this] (hk::Btn& b, std::function<void (juce::Graphics&, R)> d, std::function<void()> click, const char* tip)
        {
            b.onClick = std::move (click); b.setTooltip (tip);
            b.draw = [d] (juce::Graphics& g, R r, bool h, bool) { g.setColour (h ? vui::purpleHi : vui::text.withAlpha (0.75f)); d (g, r.reduced (8)); };
            content.addAndMakeVisible (b);
        };
        ic (prevB, [] (juce::Graphics& g, R r) { hk::icon::chevron (g, r, false, 1.8f); }, [this] { step (-1); }, "Preset anterior");
        ic (nextB, [] (juce::Graphics& g, R r) { hk::icon::chevron (g, r, true, 1.8f); }, [this] { step (1); }, "Preset siguiente");
        ic (saveB, [] (juce::Graphics& g, R r) { hk::icon::save (g, r, 1.5f); }, [this] { savePreset(); }, "Guardar preset");
        ic (undoB, [] (juce::Graphics& g, R r) { hk::icon::undo (g, r, false, 1.6f); }, [this] { proc.undo.undo(); }, "Deshacer");
        ic (redoB, [] (juce::Graphics& g, R r) { hk::icon::undo (g, r, true, 1.6f); }, [this] { proc.undo.redo(); }, "Rehacer");
        favB.onClick = [this] { toggleFav(); }; favB.setTooltip ("Favorito");
        favB.draw = [this] (juce::Graphics& g, R r, bool h, bool) { g.setColour (h || isFav() ? vui::purpleHi : vui::text.withAlpha (0.75f)); hk::icon::star (g, r.reduced (8), isFav()); };
        content.addAndMakeVisible (favB);

        // ---- teclado y ruedas
        content.addAndMakeVisible (kb); content.addAndMakeVisible (bendW); content.addAndMakeVisible (modW);
        bendW.setTooltip ("Pitch bend"); modW.setTooltip ("Mod wheel");

        buildOverlays();
        tooltip = std::make_unique<juce::TooltipWindow> (this, 500);
        finishSetup();
        startTimerHz (30);
    }
    ~VelvetEditor() override { for (auto* s : envS) s->setLookAndFeel (nullptr); setLookAndFeel (nullptr); }

    // ------------------------------------------------------------------ helpers
    hk::Knob* knob (const juce::String& id, const juce::String& lab, float lh, juce::Component* parent = nullptr)
    {
        auto* k = knobs.add (new hk::Knob (proc.apvts, id, pal, lab));
        k->showValue = false; k->labelH = lh;
        (parent ? parent : &content)->addAndMakeVisible (k);
        knobById[id] = k;
        k->slider.onDragStart = [this, id] { hover = id; };
        return k;
    }
    hk::Knob* K (const juce::String& id) { return knobById.count (id) ? knobById[id] : nullptr; }
    void toggle (const juce::String& id) { proc.setParam (id, proc.on (id) ? 0.0f : 1.0f); }
    void stepType (int e, int d)
    {
        const juce::String id = juce::String (vv::engId (e)) + "Type";
        const int n = vv::engTypes (e).size();
        proc.setParam (id, (float) (((proc.idx (id) + d) % n + n) % n));
        if (! proc.on (juce::String (vv::engId (e)) + "On")) proc.setParam (juce::String (vv::engId (e)) + "On", 1);
        proc.requestSamples();
    }
    void menuFor (const juce::String& id, juce::Component& target)
    {
        auto* c = dynamic_cast<juce::AudioParameterChoice*> (proc.apvts.getParameter (id)); if (c == nullptr) return;
        juce::PopupMenu m; for (int i = 0; i < c->choices.size(); ++i) m.addItem (i + 1, c->choices[i], true, c->getIndex() == i);
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&target), [this, id] (int r) { if (r > 0) { proc.setParam (id, (float) (r - 1)); content.repaint(); } });
    }

    // ------------------------------------------------------------------ modulacion
    int modSel = 0;
    juce::String destId() const
    {
        switch (modSel) { case 0: return "l1Dst"; case 1: return "l2Dst"; case 2: return "e1Dst"; case 3: return "e2Dst"; case 4: return "velDst"; default: return "mwDst"; }
    }
    void buildModKnobs()
    {
        for (int k = 0; k < 2; ++k)
        {
            const juce::String s = juce::String (k + 1);
            modK[k][0] = knob ("l" + s + "Rate", "RATE", 15.0f); modK[k][1] = knob ("l" + s + "Depth", "DEPTH", 15.0f); modK[k][2] = knob ("l" + s + "Fade", "FADE", 15.0f);
            modK[2 + k][0] = knob ("e" + s + "A", "ATTACK", 15.0f); modK[2 + k][1] = knob ("e" + s + "Amt", "AMOUNT", 15.0f); modK[2 + k][2] = knob ("e" + s + "D", "DECAY", 15.0f);
            modK[k][1]->slider.getProperties().set ("bipolar", true); modK[2 + k][1]->slider.getProperties().set ("bipolar", true);
        }
        modK[4][1] = knob ("velAmt", "AMOUNT", 15.0f); modK[4][0] = knob ("velSens", "VEL > AMP", 13.0f); modK[4][2] = nullptr;
        modK[5][1] = knob ("mwAmt", "AMOUNT", 15.0f); modK[5][0] = knob ("atAmt", "AFTERTOUCH", 13.0f); modK[5][2] = nullptr;
        modK[4][1]->slider.getProperties().set ("bipolar", true); modK[5][1]->slider.getProperties().set ("bipolar", true);
        knobById.erase ("velSens");   // la de la cabecera es la principal
        setModTab (0);
    }
    void setModTab (int t)
    {
        modSel = t;
        for (int a = 0; a < 6; ++a) for (int b = 0; b < 3; ++b) if (modK[a][b]) modK[a][b]->setVisible (a == t);
        for (auto& b : modTab) b.repaint();
        modDisplay.repaint(); modDest.repaint();
    }
    void modDestMenu() { menuFor (destId(), modDest); }
    void modWaveMenu()
    {
        if (modSel > 1) { modDestMenu(); return; }
        const juce::String s = juce::String (modSel + 1);
        juce::PopupMenu m, w, dv;
        for (int i = 0; i < vv::lfoWaves().size(); ++i) w.addItem (1 + i, vv::lfoWaves()[i], true, proc.idx ("l" + s + "W") == i);
        for (int i = 0; i < vv::divs().size(); ++i) dv.addItem (100 + i, vv::divs()[i], true, proc.idx ("l" + s + "Div") == i);
        m.addSubMenu ("Forma", w);
        m.addItem (50, "Sincronizado al tempo", true, proc.on ("l" + s + "Sync"));
        m.addSubMenu ("Division (sync)", dv);
        m.addItem (51, "Reiniciar con cada nota", true, proc.on ("l" + s + "Retrig"));
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&modDisplay), [this, s] (int r)
        {
            if (r <= 0) return;
            if (r < 50) proc.setParam ("l" + s + "W", (float) (r - 1));
            else if (r == 50) toggle ("l" + s + "Sync");
            else if (r == 51) toggle ("l" + s + "Retrig");
            else proc.setParam ("l" + s + "Div", (float) (r - 100));
            modDisplay.repaint();
        });
    }
    void drawModDisplay (juce::Graphics& g, R r)
    {
        vui::screen (g, r);
        auto a = r.reduced (10, 12);
        juce::Path p;
        const int N = 120;
        for (int i = 0; i <= N; ++i)
        {
            const float x = (float) i / N; float y = 0;
            if (modSel <= 1)
            {
                const int w = proc.idx ("l" + juce::String (modSel + 1) + "W");
                const float ph = std::fmod (x * 2.0f, 1.0f);
                switch (w)
                {
                    case 1: y = 1.0f - 4.0f * std::abs (ph - 0.5f); break;
                    case 2: y = 2.0f * ph - 1.0f; break;
                    case 3: y = ph < 0.5f ? 1.0f : -1.0f; break;
                    case 4: { juce::Random rr (7 + (int) (x * 8)); y = rr.nextFloat() * 2 - 1; break; }
                    case 5: { const float q = x * 8; const int k = (int) q; juce::Random r1 (7 + k), r2 (8 + k); const float a1 = r1.nextFloat() * 2 - 1, a2 = r2.nextFloat() * 2 - 1; const float t = q - k; y = a1 + (a2 - a1) * t * t * (3 - 2 * t); break; }
                    default: y = std::sin (x * juce::MathConstants<float>::twoPi * 2.0f);
                }
                y *= 0.85f;
            }
            else if (modSel <= 3)
            {
                const juce::String s = juce::String (modSel - 1);
                const float A = juce::jmax (1.0f, proc.val ("e" + s + "A")), Dd = juce::jmax (1.0f, proc.val ("e" + s + "D")), S = proc.val ("e" + s + "S") / 100.0f, Rr = juce::jmax (1.0f, proc.val ("e" + s + "R"));
                const float tot = A + Dd + 600 + Rr, t = x * tot;
                if (t < A) y = t / A; else if (t < A + Dd) y = S + (1 - S) * std::exp (-4.6f * (t - A) / Dd); else if (t < A + Dd + 600) y = S; else y = S * std::exp (-4.6f * (t - A - Dd - 600) / Rr);
                y = y * 1.7f - 0.85f;
            }
            else { y = (x * 1.7f - 0.85f) * (proc.val (modSel == 4 ? "velAmt" : "mwAmt") / 100.0f); }
            const juce::Point<float> pt (a.getX() + x * a.getWidth(), a.getCentreY() - y * a.getHeight() * 0.5f);
            if (i == 0) p.startNewSubPath (pt); else p.lineTo (pt);
        }
        g.setColour (vui::purple.withAlpha (0.22f)); g.strokePath (p, juce::PathStrokeType (6.0f));
        g.setColour (vui::purpleHi); g.strokePath (p, juce::PathStrokeType (1.8f));
        // valor en vivo
        float live = 0;
        if (modSel <= 1) live = proc.lfoOut[modSel].load(); else if (modSel == 2) live = proc.env1Out.load() * 1.7f - 0.85f; else if (modSel == 3) live = proc.env2Out.load() * 1.7f - 0.85f;
        if (modSel <= 3) { g.setColour (juce::Colours::white); g.fillEllipse (a.getRight() - 6, a.getCentreY() - live * a.getHeight() * 0.5f - 3, 6, 6); }
        g.setColour (vui::dim); g.setFont (zfc::font (11.5f));
        juce::String info;
        if (modSel <= 1) { const juce::String s = juce::String (modSel + 1); info = vv::lfoWaves()[proc.idx ("l" + s + "W")] + (proc.on ("l" + s + "Sync") ? "  " + vv::divs()[proc.idx ("l" + s + "Div")] : ""); }
        else if (modSel <= 3) { const juce::String s = juce::String (modSel - 1); info = "S " + juce::String ((int) proc.val ("e" + s + "S")) + "%  R " + juce::String ((int) proc.val ("e" + s + "R")) + " ms"; }
        else info = modSel == 4 ? "VELOCITY" : "MOD WHEEL";
        g.drawText (info, r.reduced (8, 4), juce::Justification::topLeft);
    }

    // ------------------------------------------------------------------ pantallas
    void drawEngineDisplay (juce::Graphics& g, int e, R r, bool hover)
    {
        vui::screen (g, r);
        const bool on = proc.on (juce::String (vv::engId (e)) + "On");
        auto a = r.reduced (30, 10);
        const int ty = proc.idx (juce::String (vv::engId (e)) + "Type");
        const juce::Colour c = vui::purple.withAlpha (on ? 1.0f : 0.25f), ch = vui::purpleHi.withAlpha (on ? 0.9f : 0.3f);
        juce::Path p;
        switch (e)
        {
            case 0:   // forma de onda analogica
            {
                for (int i = 0; i <= 160; ++i)
                {
                    const float x = (float) i / 160.0f, ph = std::fmod (x * 2.0f, 1.0f); float y;
                    switch (ty) { case 1: y = ph < 0.5f ? 0.8f : -0.8f; break; case 2: y = 1.0f - 4.0f * std::abs (ph - 0.5f); break; case 3: y = std::sin (ph * 6.2832f); break; case 4: y = ph < 0.25f ? 0.8f : -0.8f; break; case 5: y = 0.5f * (2 * ph - 1) + 0.4f * (ph < 0.5f ? 1.f : -1.f); break; default: y = 2 * ph - 1; }
                    y *= 0.8f; const juce::Point<float> pt (a.getX() + x * a.getWidth(), a.getCentreY() - y * a.getHeight() * 0.42f);
                    if (i == 0) p.startNewSubPath (pt); else p.lineTo (pt);
                }
                juce::Path fill (p); fill.lineTo (a.getRight(), a.getBottom()); fill.lineTo (a.getX(), a.getBottom()); fill.closeSubPath();
                g.setGradientFill (juce::ColourGradient (c.withAlpha (on ? 0.5f : 0.15f), a.getCentreX(), a.getY(), juce::Colours::transparentBlack, a.getCentreX(), a.getBottom(), false)); g.fillPath (fill);
                g.setColour (ch); g.strokePath (p, juce::PathStrokeType (2.0f));
                break;
            }
            case 1:   // teclas
            {
                auto kr = a.reduced (4, 6);
                g.setGradientFill (juce::ColourGradient (c.withAlpha (on ? 0.55f : 0.15f), kr.getX(), kr.getY(), juce::Colours::transparentBlack, kr.getX(), kr.getBottom(), false));
                g.fillRoundedRectangle (kr.withTrimmedTop (kr.getHeight() * 0.35f), 3);
                const int wk = 14;
                for (int i = 0; i <= wk; ++i) { const float x = kr.getX() + kr.getWidth() * i / wk; g.setColour (ch.withAlpha (0.6f)); g.drawLine (x, kr.getY() + kr.getHeight() * 0.35f, x - 6, kr.getBottom(), 1.0f); }
                for (int i = 0; i < wk; ++i) if (i % 7 != 2 && i % 7 != 6) { const float x = kr.getX() + kr.getWidth() * (i + 0.7f) / wk; g.setColour (juce::Colours::black.withAlpha (0.75f)); g.fillRect (x, kr.getY() + kr.getHeight() * 0.35f, kr.getWidth() / wk * 0.55f, kr.getHeight() * 0.35f); }
                break;
            }
            case 2:   // espectro digital
            {
                for (int i = 0; i < 40; ++i)
                {
                    const float x = a.getX() + a.getWidth() * (i + 0.5f) / 40.0f;
                    const float env = std::exp (-std::pow ((i - 20.0f) / (7.0f + 3.0f * proc.val ("dgX1") / 100.0f), 2.0f));
                    const float h = a.getHeight() * (0.15f + 0.85f * env) * (0.6f + 0.4f * std::abs (std::sin (i * 1.7f + ty)));
                    g.setColour (ch.withAlpha (0.35f + 0.6f * env)); g.fillRect (x - 1.2f, a.getBottom() - h, 2.4f, h);
                }
                break;
            }
            default:  // ondas organicas
            {
                for (int w = 0; w < 3; ++w)
                {
                    juce::Path q;
                    for (int i = 0; i <= 120; ++i)
                    {
                        const float x = (float) i / 120.0f, env = std::sin (x * 3.1416f);
                        const float y = env * 0.55f * std::sin (x * 6.2832f * (1.4f + w * 0.35f) + w * 1.3f + phase * (0.4f + w * 0.2f));
                        const juce::Point<float> pt (a.getX() + x * a.getWidth(), a.getCentreY() - y * a.getHeight() * 0.5f);
                        if (i == 0) q.startNewSubPath (pt); else q.lineTo (pt);
                    }
                    g.setColour (ch.withAlpha (0.35f + 0.25f * w)); g.strokePath (q, juce::PathStrokeType (1.3f + 0.4f * w));
                }
                if (! proc.bank.get (vv::organicInstrument (ty))) { g.setColour (vui::dim); g.setFont (zfc::font (11.0f)); g.drawText ("cargando...", a, juce::Justification::topRight); }
                break;
            }
        }
        g.setColour (on ? vui::text : vui::dim); g.setFont (zfc::font (13.0f, true));
        g.drawText (vv::engTypes (e)[ty].toUpperCase(), r.reduced (8, 3), juce::Justification::bottomLeft);
        if (hover) { g.setColour (vui::purpleHi.withAlpha (0.6f)); g.drawRoundedRectangle (r.reduced (1), 5, 1.2f); g.setFont (zfc::font (11.0f)); g.drawText ("EDIT", r.reduced (8, 3), juce::Justification::bottomRight); }
    }
    void drawFilterDisplay (juce::Graphics& g, R r)
    {
        vui::screen (g, r);
        auto a = r.reduced (10, 10);
        const float cut = proc.val ("fCut"), res = proc.val ("fRes") / 100.0f; const int ty = proc.idx ("fType");
        const bool on = proc.on ("fOn");
        juce::Path p;
        for (int i = 0; i <= 160; ++i)
        {
            const float x = (float) i / 160.0f; const float f = 20.0f * std::pow (1000.0f, x);
            const float w = f / juce::jmax (20.0f, cut);
            const float q = 0.5f + res * res * 14.0f;
            const float lp2 = 1.0f / std::sqrt (std::pow (1 - w * w, 2.0f) + std::pow (w / q, 2.0f));
            float m;
            switch (ty) { case 0: m = lp2; break; case 1: case 5: m = lp2 * (1.0f / std::sqrt (1 + w * w)) * (ty == 5 ? 1.0f + res * 0.3f : 1.0f); break; case 2: m = lp2 * w * w; break; case 3: m = lp2 * w / q; break; default: m = std::abs (1 - w * w) * lp2; }
            if (! on) m = 1.0f;
            const float db = juce::jlimit (-30.0f, 18.0f, 20.0f * std::log10 (juce::jmax (1e-4f, m)));
            const juce::Point<float> pt (a.getX() + x * a.getWidth(), a.getY() + (1.0f - (db + 30.0f) / 48.0f) * a.getHeight());
            if (i == 0) p.startNewSubPath (pt); else p.lineTo (pt);
        }
        juce::Path fill (p); fill.lineTo (a.getRight(), a.getBottom()); fill.lineTo (a.getX(), a.getBottom()); fill.closeSubPath();
        g.setGradientFill (juce::ColourGradient (vui::purple.withAlpha (on ? 0.45f : 0.12f), a.getCentreX(), a.getY(), juce::Colours::transparentBlack, a.getCentreX(), a.getBottom(), false)); g.fillPath (fill);
        g.setColour (vui::purpleHi.withAlpha (on ? 0.95f : 0.3f)); g.strokePath (p, juce::PathStrokeType (1.8f));
        g.setColour (vui::dim); g.setFont (zfc::font (11.5f));
        g.drawText (juce::String (juce::roundToInt (cut)) + " Hz", r.reduced (8, 4), juce::Justification::topRight);
    }

    // ------------------------------------------------------------------ overlays (todo lo que pide el prompt y la imagen no muestra)
    struct Overlay : public juce::Component
    {
        juce::String title; std::function<void (juce::Graphics&)> extra;
        void paint (juce::Graphics& g) override
        {
            auto r = getLocalBounds().toFloat();
            g.setColour (juce::Colour (0xff090609)); g.fillRoundedRectangle (r, 10);
            g.setColour (vui::purple.withAlpha (0.7f)); g.drawRoundedRectangle (r.reduced (1), 10, 1.5f);
            vui::title (g, title, R (0, 10, r.getWidth(), 30), 22.0f);
            if (extra) extra (g);
        }
        void mouseDown (const juce::MouseEvent&) override {}
    };
    struct Close : public hk::Btn
    {
        Close() { draw = [] (juce::Graphics& g, R r, bool h, bool) { g.setColour (h ? vui::purpleHi : vui::text); g.setFont (zfc::serif (14.0f)); g.drawText ("CERRAR", r, juce::Justification::centred); g.drawRoundedRectangle (r.reduced (1), 4, 1); }; }
    };
    void buildOverlays()
    {
        // motor
        engOv.title = "MOTOR"; content.addChildComponent (engOv);
        engOv.addAndMakeVisible (engClose); engClose.onClick = [this] { engOv.setVisible (false); };
        // fx
        fxOv.title = "EFECTOS"; content.addChildComponent (fxOv);
        fxOv.addAndMakeVisible (fxClose); fxClose.onClick = [this] { fxOv.setVisible (false); };
        const std::pair<const char*, const char*> fxk[] = { { "chRate", "CHORUS RATE" }, { "chDepth", "CHORUS DEPTH" }, { "dlyFb", "DELAY FDBK" }, { "dlyTone", "DELAY TONE" }, { "rvSize", "REVERB SIZE" }, { "rvDamp", "REVERB DAMP" },
                                                            { "phMix", "PHASER" }, { "phRate", "PHASER RATE" }, { "phDepth", "PHASER DEPTH" }, { "satAmt", "SATURATION" }, { "distAmt", "DISTORTION" }, { "compAmt", "COMPRESSION" },
                                                            { "eqLow", "EQ LOW" }, { "eqHigh", "EQ HIGH" }, { "width", "WIDTH" } };
        int i = 0;
        for (auto& [id, lab] : fxk)
        {
            auto* k = new hk::Knob (proc.apvts, id, pal, lab); k->labelH = 13; ovKnobs.add (k); fxOv.addAndMakeVisible (k);
            if (juce::String (id).startsWith ("eq")) k->slider.getProperties().set ("bipolar", true);
            k->setBounds (30 + (i % 6) * 150, 55 + (i / 6) * 150, 130, 140); ++i;
        }
        dlyDivC = std::make_unique<hk::Combo> (proc.apvts, "dlyDiv"); fxOv.addAndMakeVisible (*dlyDivC);
        // matriz
        mxOv.title = "MATRIZ DE MODULACION"; content.addChildComponent (mxOv);
        mxOv.addAndMakeVisible (mxClose); mxClose.onClick = [this] { mxOv.setVisible (false); };
        int y = 60;
        auto row = [&] (const juce::String& label, std::vector<std::pair<juce::String, juce::String>> ks, std::vector<juce::String> combos)
        {
            mxLabels.push_back ({ label, y });
            int x = 190;
            for (auto& id : combos) { auto* c = mxCombos.add (new hk::Combo (proc.apvts, id)); mxOv.addAndMakeVisible (c); c->setBounds (x, y + 4, 150, 28); x += 160; }
            for (auto& [id, lab] : ks) { auto* k = new hk::Knob (proc.apvts, id, pal, lab); k->labelH = 11; k->showValue = true; k->labelOnTop = false; ovKnobs.add (k); mxOv.addAndMakeVisible (k); k->setBounds (x, y - 8, 78, 70); x += 82; }
            y += 72;
        };
        row ("LFO 1", { { "l1Rate", "RATE" }, { "l1Depth", "DEPTH" }, { "l1Fade", "FADE" } }, { "l1W", "l1Dst" });
        row ("LFO 2", { { "l2Rate", "RATE" }, { "l2Depth", "DEPTH" }, { "l2Fade", "FADE" } }, { "l2W", "l2Dst" });
        row ("ENV 1", { { "e1A", "A" }, { "e1D", "D" }, { "e1S", "S" }, { "e1R", "R" }, { "e1Amt", "AMOUNT" } }, { "e1Dst" });
        row ("ENV 2", { { "e2A", "A" }, { "e2D", "D" }, { "e2S", "S" }, { "e2R", "R" }, { "e2Amt", "AMOUNT" } }, { "e2Dst" });
        row ("VEL / MW / AT", { { "velAmt", "VEL" }, { "mwAmt", "MW" }, { "atAmt", "AT" } }, { "velDst", "mwDst", "atDst" });
        for (int s = 1; s <= 6; ++s)
        {
            const juce::String k = juce::String (s);
            auto* a = mxCombos.add (new hk::Combo (proc.apvts, "m" + k + "Src")); mxOv.addAndMakeVisible (a);
            auto* b = mxCombos.add (new hk::Combo (proc.apvts, "m" + k + "Dst")); mxOv.addAndMakeVisible (b);
            auto* h = new hk::HSlider (proc.apvts, "m" + k + "Amt", pal, "SLOT " + k); h->labelW = 70; h->valueW = 60; ovSliders.add (h); mxOv.addAndMakeVisible (h);
            const int cx = 40 + ((s - 1) % 2) * 640, cy = 470 + ((s - 1) / 2) * 44;
            h->setBounds (cx, cy, 250, 32); a->setBounds (cx + 260, cy + 2, 150, 28); b->setBounds (cx + 420, cy + 2, 170, 28);
        }
        mxOv.extra = [this] (juce::Graphics& g) { for (auto& [l, yy] : mxLabels) { g.setColour (vui::purpleHi); g.setFont (zfc::serif (16.0f)); g.drawText (l, 30, yy + 6, 150, 24, juce::Justification::centredLeft); }
                                                  g.setColour (vui::dim); g.setFont (zfc::font (13.0f)); g.drawText ("MATRIZ LIBRE (fuente > destino)", 40, 440, 400, 20, juce::Justification::centredLeft); };
    }
    void openEngine (int e)
    {
        engSel = e;
        for (auto* c : engOvItems) engOv.removeChildComponent (c);
        engOvItems.clear(); engOvOwned.clear();
        const juce::String id = vv::engId (e);
        engOv.title = juce::String (vv::engName (e)) + "  -  " + vv::engTypes (e)[proc.idx (id + "Type")].toUpperCase();
        auto addK = [this] (const juce::String& pid, const juce::String& lab, int x, int y, bool bip = false)
        {
            auto k = std::make_unique<hk::Knob> (proc.apvts, pid, pal, lab); k->labelH = 14; k->setBounds (x, y, 120, 140);
            if (bip) k->slider.getProperties().set ("bipolar", true);
            engOv.addAndMakeVisible (*k); engOvItems.push_back (k.get()); engOvOwned.push_back (std::move (k));
        };
        for (int k = 0; k < 3; ++k) addK (id + "X" + juce::String (k + 1), vv::extraName (e, k), 30 + k * 135, 60);
        addK (id + "Pan", "PAN", 30 + 3 * 135, 60, true);
        if (e == 0) { addK ("an2Semi", "OSC 2 SEMI", 30, 220, true); addK ("an2Mix", "OSC 2 MIX", 165, 220); auto c = std::make_unique<hk::Combo> (proc.apvts, "an2Wave"); c->setBounds (310, 270, 160, 30); engOv.addAndMakeVisible (*c); engOvItems.push_back (c.get()); engOvOwned.push_back (std::move (c)); }
        if (e == 1) { addK ("elNoise", "MECH NOISE", 30, 220); addK ("elVelT", "VELOCITY TIMBRE", 165, 220); }
        if (e == 2) { auto c = std::make_unique<hk::Combo> (proc.apvts, "dgRatio"); c->setBounds (40, 270, 140, 30); engOv.addAndMakeVisible (*c); engOvItems.push_back (c.get()); engOvOwned.push_back (std::move (c)); }
        if (e == 3) addK ("ogStart", "SAMPLE START", 30, 220);
        auto tc = std::make_unique<hk::Combo> (proc.apvts, id + "Type"); tc->setBounds (330, 222, 220, 30); tc->onChange = [this] { proc.requestSamples(); engOv.repaint(); };
        engOv.addAndMakeVisible (*tc); engOvItems.push_back (tc.get()); engOvOwned.push_back (std::move (tc));
        engOv.extra = [this, e] (juce::Graphics& g)
        {
            g.setColour (vui::dim); g.setFont (zfc::font (13.0f));
            if (e == 2) g.drawText ("FM RATIO (modos FM Bell / FM Pluck)", 40, 245, 300, 20, juce::Justification::centredLeft);
            if (e == 0) g.drawText ("OSCILADOR 2", 310, 245, 200, 20, juce::Justification::centredLeft);
            g.drawText ("MODELO", 330, 200, 200, 20, juce::Justification::centredLeft);
            const char* help[4] = { "SUB: oscilador una octava abajo | DRIFT: inestabilidad de afinacion vintage | WARMTH: saturacion calida",
                                    "TINE: brillo metalico del ataque | TINE DECAY: cuanto dura el tine y la nota | BELL: armonico de campana",
                                    "POSITION: posicion en la tabla / indice FM | SHAPE: forma armonica (plegado) | MOTION: la tabla se mueve sola",
                                    "NOISE: soplo afinado a la nota | MOVEMENT: movimiento natural de afinacion y volumen | AIR: brillo y aire" };
            g.drawFittedText (help[e], 30, 366, 560, 40, juce::Justification::centredLeft, 2);
        };
        engOv.setBounds (440, 150, 620, 420);
        engClose.setBounds (480, 18, 110, 30);
        engOv.setVisible (true); engOv.toFront (false); engOv.repaint();
    }
    void openFx()
    {
        fxOv.setBounds (300, 150, 960, 390); fxClose.setBounds (820, 16, 110, 30);
        dlyDivC->setBounds (330, 355, 130, 26);
        fxOv.extra = [] (juce::Graphics& g) { g.setColour (vui::dim); g.setFont (zfc::font (13.0f)); g.drawText ("DELAY TIME", 330, 334, 130, 20, juce::Justification::centred); };
        fxOv.setVisible (true); fxOv.toFront (false);
    }
    void openMatrix()
    {
        mxOv.setBounds (130, 130, 1340, 610); mxClose.setBounds (1210, 16, 110, 30);
        mxOv.setVisible (true); mxOv.toFront (false);
    }

    // ------------------------------------------------------------------ layout
    void layoutContent() override
    {
        const float ex[4] = { 56, 437, 815, 1194 };
        const float kx[4] = { 56, 140, 223, 306 };
        for (int e = 0; e < 4; ++e)
        {
            engLed[e].setBounds ((int) ex[e] + 50, 171, 22, 22);
            display[e].setBounds ((int) ex[e] + 35, 206, 293, 69);
            arrow[e][0].setBounds ((int) ex[e] + 37, 225, 24, 32); arrow[e][1].setBounds ((int) ex[e] + 302, 225, 24, 32);
            arrow[e][0].toFront (false); arrow[e][1].toFront (false);
            for (int k = 0; k < 4; ++k) { engKnobs[e][k]->setBounds ((int) (ex[e] + kx[k] - 32), 290, 64, 80); engKnobs[e][k]->maxKnob = 48; }
        }
        for (int t = 0; t < 6; ++t) modTab[t].setBounds (78, 432 + t * 23, 108, 23);
        modDisplay.setBounds (212, 431, 259, 69);
        modDest.setBounds (340, 476, 126, 20); modDest.toFront (false);
        matrixB.setBounds (390, 398, 84, 22);
        for (int a = 0; a < 6; ++a) for (int b = 0; b < 3; ++b) if (modK[a][b]) { modK[a][b]->setBounds (220 + b * 90, 506, 64, 80); modK[a][b]->maxKnob = 44; }
        fLed.setBounds (529, 399, 22, 22);
        fDisplay.setBounds (529, 431, 250, 69);
        fType->setBounds (787, 520, 86, 32);
        auto place = [this] (const char* id, int cx, int cy, int sz, int lh = 20) { if (auto* k = K (id)) { k->setBounds (cx - sz / 2 - 6, cy - sz / 2, sz + 12, sz + lh + 6); k->maxKnob = (float) sz; } };
        place ("fCut", 570, 537, 44); place ("fRes", 651, 537, 44); place ("fDrive", 731, 537, 44);
        place ("fKey", 829, 464, 36, 16);
        for (int k = 0; k < 4; ++k) envS[k]->setBounds (936 + k * 56, 434, 36, 126);
        fxLed.setBounds (1213, 399, 22, 22);
        place ("fxCh", 1234, 475, 50); place ("fxDly", 1325, 475, 50); place ("fxRev", 1416, 475, 50); place ("fxSpace", 1502, 475, 50);
        fxEdit.setBounds (1195, 556, 340, 24);
        place ("morph", 220, 680, 56, 2); pairB.setBounds (100, 706, 240, 16);
        place ("hTime", 468, 662, 46); place ("hVelo", 551, 662, 46); place ("hTune", 634, 662, 46);
        place ("dark", 856, 662, 52);
        place ("crRange", 1077, 662, 46); place ("crMix", 1180, 662, 46);
        place ("texMix", 1380, 662, 52); place ("texRate", 1478, 668, 36, 16);
        modeB.setBounds (78, 74, 22, 22);
        place ("glide", 162, 80, 50, 2); place ("voices", 256, 80, 50, 2); place ("velSens", 1346, 80, 50, 2); place ("master", 1440, 80, 50, 2);
        gearB.setBounds (1503, 72, 26, 26);
        presetB.setBounds (330, 22, 260, 56);
        prevB.setBounds (300, 32, 30, 36); nextB.setBounds (590, 32, 30, 36);
        saveB.setBounds (1010, 30, 36, 36); favB.setBounds (1050, 30, 36, 36); undoB.setBounds (1090, 30, 36, 36); redoB.setBounds (1130, 30, 36, 36);
        bendW.setBounds (64, 754, 38, 116); modW.setBounds (106, 754, 38, 116);
        kb.setBounds (171, 750, 1317, 122);
    }

    // ------------------------------------------------------------------ dibujo
    void paintContent (juce::Graphics& g) override
    {
        g.fillAll (vui::bg);
        // chasis exterior con brillo violeta arriba
        auto outer = R (14, 14, 1572, 872);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff1d1720), 800, 14, juce::Colour (0xff0b090c), 800, 886, false)); g.fillRoundedRectangle (outer, 18);
        g.setColour (juce::Colour (0xff3a3140)); g.drawRoundedRectangle (outer.reduced (1), 18, 2.0f);
        // ondas de luz de la cabecera
        for (int side = 0; side < 2; ++side)
        {
            juce::Path w;
            const float s = side == 0 ? -1.0f : 1.0f;
            w.startNewSubPath (800 + s * 760, 120);
            w.cubicTo (800 + s * 520, 120, 800 + s * 360, 20, 800 + s * 150, 22);
            g.setColour (vui::purple.withAlpha (0.18f)); g.strokePath (w, juce::PathStrokeType (16.0f));
            g.setColour (vui::purple.withAlpha (0.45f)); g.strokePath (w, juce::PathStrokeType (4.0f));
            g.setColour (vui::purpleHi.withAlpha (0.8f)); g.strokePath (w, juce::PathStrokeType (1.3f));
        }
        g.setGradientFill (juce::ColourGradient (vui::purple.withAlpha (0.25f), 800, 0, juce::Colours::transparentBlack, 800, 160, true)); g.fillRect (500, 14, 600, 150);
        for (auto pt : { juce::Point<float> (40, 40), { 1560, 40 }, { 40, 720 }, { 1560, 720 }, { 40, 860 }, { 1560, 860 } }) vui::screw (g, pt.x, pt.y);
        // logo
        g.setColour (vui::text); g.setFont (zfc::serif (40.0f, true).italicised()); g.drawText ("ZF", R (740, 8, 120, 46), juce::Justification::centred);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xffece6f2), 0, 62, juce::Colour (0xff8f8698), 0, 118, false));
        g.setFont (zfc::serif (64.0f, false, 0.22f)); g.drawText ("VELVET", R (560, 54, 480, 66), juce::Justification::centred);
        g.setColour (vui::dim); g.setFont (zfc::serif (14.0f, false, 0.55f)); g.drawText ("R&B SYNTHESIZER", R (560, 118, 480, 20), juce::Justification::centred);
        // etiquetas cabecera
        vui::small (g, proc.idx ("mode") == 0 ? "POLY" : (proc.idx ("mode") == 1 ? "MONO" : "LEGATO"), R (58, 102, 64, 16), 11.5f, vui::dim);
        vui::small (g, "GLIDE", R (122, 112, 80, 16), 11.5f, vui::dim); vui::small (g, "VOICES " + juce::String (proc.idx ("voices")), R (206, 112, 100, 16), 11.5f, vui::dim);
        vui::small (g, "VEL SENS", R (1306, 112, 80, 16), 11.5f, vui::dim); vui::small (g, "MASTER", R (1400, 112, 80, 16), 11.5f, vui::dim);
        vui::small (g, juce::String (proc.activeVoices.load()) + " VOCES", R (1480, 102, 70, 16), 10.5f, vui::dim);

        // motores
        const float ex[4] = { 56, 437, 815, 1194 };
        for (int e = 0; e < 4; ++e)
        {
            auto r = R (ex[e], 159, 363, 216);
            vui::chassis (g, r);
            vui::screw (g, r.getX() + 14, r.getY() + 14); vui::screw (g, r.getRight() - 14, r.getY() + 14);
            vui::title (g, vv::engName (e), R (r.getX(), 168, r.getWidth(), 28), 22.0f);
        }
        // fila 2
        const R row2[4] = { { 56, 390, 435, 197 }, { 506, 390, 388, 197 }, { 909, 390, 256, 197 }, { 1179, 390, 375, 197 } };
        for (auto& r : row2) { vui::chassis (g, r); vui::screw (g, r.getX() + 12, r.getY() + 12); vui::screw (g, r.getRight() - 12, r.getY() + 12); }
        vui::title (g, "MODULATION", R (86, 396, 200, 28), 18.0f, juce::Justification::centredLeft);
        g.setColour (juce::Colour (0xff0a070c)); g.fillRect (R (78, 432, 108, 138));
        vui::title (g, "FILTER", R (560, 396, 200, 28), 18.0f, juce::Justification::centredLeft);
        vui::small (g, "KEY", R (806, 486, 46, 14), 11.0f, vui::dim);
        vui::title (g, "ENV", R (946, 396, 120, 28), 18.0f, juce::Justification::centredLeft);
        g.setColour (vui::line);
        const char* adsr[4] = { "A", "D", "S", "R" };
        for (int k = 0; k < 4; ++k)
        {
            const float x = 936 + k * 56;
            g.setColour (juce::Colour (0xff070508)); g.fillRoundedRectangle (R (x - 2, 430, 40, 134), 4);
            g.setColour (juce::Colour (0xff2a2130)); g.drawRoundedRectangle (R (x - 2, 430, 40, 134), 4, 1);
            vui::small (g, adsr[k], R (x, 568, 36, 16), 14.0f);
        }
        vui::title (g, "FX", R (1243, 396, 100, 28), 18.0f, juce::Justification::centredLeft);
        // firmas
        const R row3[5] = { { 71, 602, 300, 123 }, { 381, 602, 340, 123 }, { 731, 602, 246, 123 }, { 988, 602, 278, 123 }, { 1276, 602, 259, 123 } };
        const char* sigs[5] = { "VELVET MORPH", "SOUL HUMANIZE", "DARK COLOR", "CHORD RESONANCE", "INFINITE TEXTURE" };
        for (int i = 0; i < 5; ++i) { vui::chassis (g, row3[i]); vui::title (g, sigs[i], R (row3[i].getX(), 608, row3[i].getWidth(), 26), 17.0f); }
        // arco del morph
        {
            const float mv = proc.val ("morph") / 100.0f; const float cx = 220, cy = 680, rr = 40;
            juce::Path arc; arc.addCentredArc (cx, cy, rr, rr, 0, -2.2f, 2.2f, true);
            g.setColour (juce::Colour (0xff2a2130)); g.strokePath (arc, juce::PathStrokeType (3.0f));
            juce::Path on; on.addCentredArc (cx, cy, rr, rr, 0, -2.2f, -2.2f + 4.4f * mv, true);
            g.setColour (vui::purple.withAlpha (0.35f)); g.strokePath (on, juce::PathStrokeType (8.0f)); g.setColour (vui::purpleHi); g.strokePath (on, juce::PathStrokeType (2.5f));
            vui::small (g, "A", R (140, 690, 24, 20), 16.0f); vui::small (g, "B", R (276, 690, 24, 20), 16.0f);
        }
        // teclado
        auto kr = R (52, 740, 1496, 140);
        vui::chassis (g, kr, 10);
        // medidor de salida a la derecha
        {
            auto m = R (1500, 756, 38, 112);
            g.setColour (juce::Colour (0xff050307)); g.fillRoundedRectangle (m, 4);
            float pk = 0; for (int i = 0; i < 512; i += 4) pk = juce::jmax (pk, std::abs (proc.scope[(size_t) i].load()));
            const float lv = juce::jlimit (0.0f, 1.0f, (juce::Decibels::gainToDecibels (pk, -60.0f) + 60.0f) / 60.0f);
            auto bar = m.reduced (12, 6); auto fillR = bar.withTop (bar.getBottom() - bar.getHeight() * lv);
            g.setGradientFill (juce::ColourGradient (vui::purpleHi, 0, bar.getY(), vui::purple, 0, bar.getBottom(), false)); g.fillRoundedRectangle (fillR, 2);
            g.setColour (juce::Colour (0xff2a2130)); g.drawRoundedRectangle (bar, 2, 1);
        }
    }
    void paintOverContent (juce::Graphics& g) override
    {
        // valor de la perilla que se esta moviendo
        if (hover.isEmpty()) return;
        if (auto* k = K (hover)) if (k->isVisible() && k->slider.isMouseButtonDown())
        {
            auto b = k->getBounds().toFloat();
            const juce::String t = k->param->getName (30) + ": " + k->param->getCurrentValueAsText();
            g.setFont (zfc::font (13.0f)); const float w = juce::jmax (90.0f, (float) juce::GlyphArrangement::getStringWidthInt (g.getCurrentFont(), t) + 16.0f);
            auto r = R (b.getCentreX() - w / 2, b.getY() - 26, w, 22);
            g.setColour (juce::Colour (0xee0b080d)); g.fillRoundedRectangle (r, 4); g.setColour (vui::purple); g.drawRoundedRectangle (r, 4, 1);
            g.setColour (vui::text); g.drawText (t, r, juce::Justification::centred);
        }
    }

    void timerCallback() override
    {
        phase += 0.05f;
        for (int e = 0; e < 4; ++e) display[e].repaint();
        modDisplay.repaint(); fDisplay.repaint();
        content.repaint (1500, 756, 38, 112);
        if (++undoTick >= 15) { undoTick = 0; proc.undo.beginNewTransaction(); }
        juce::String sig = proc.currentName;
        for (auto id : { "anOn", "elOn", "dgOn", "ogOn", "fOn", "mode", "voices", "morph", "morphPair", "fType", "fxCh", "fxDly", "fxRev", "anType", "elType", "dgType", "ogType", "aA", "aD", "aS", "aR" }) sig << proc.val (id) << ",";
        sig << proc.activeVoices.load();
        if (sig != lastSig) { lastSig = sig; content.repaint(); for (auto* c : content.getChildren()) if (dynamic_cast<hk::Btn*> (c)) c->repaint(); }
        if (hover.isNotEmpty()) content.repaint();
    }

    // ------------------------------------------------------------------ presets
    juce::File favFile() const { return proc.userDir().getChildFile ("favorites.txt"); }
    juce::StringArray favs() const { juce::StringArray s; s.addLines (favFile().loadFileAsString()); s.removeEmptyStrings(); return s; }
    bool isFav() const { return favs().contains (proc.currentName); }
    void toggleFav() { auto f = favs(); if (f.contains (proc.currentName)) f.removeString (proc.currentName); else f.add (proc.currentName); favFile().replaceWithText (f.joinIntoString ("\n")); favB.repaint(); }
    void applyPreset (int i) { proc.loadPreset (i); engOv.setVisible (false); content.repaint(); }
    void step (int d) { const int n = (int) proc.factory.size(); int c = proc.getCurrentProgram(); c = ((c + d) % n + n) % n; applyPreset (c); }
    void presetMenu()
    {
        juce::PopupMenu m; std::map<juce::String, juce::PopupMenu> cats;
        for (int i = 0; i < (int) proc.factory.size(); ++i) cats[proc.factory[(size_t) i].category].addItem (1 + i, proc.factory[(size_t) i].name, true, proc.getCurrentProgram() == i && proc.currentName == proc.factory[(size_t) i].name);
        m.addSectionHeader ("FACTORY (" + juce::String ((int) proc.factory.size()) + ")");
        for (auto& c : proc.categories()) m.addSubMenu (c, cats[c]);
        auto users = proc.userPresets();
        if (! users.isEmpty()) { juce::PopupMenu um; for (int i = 0; i < users.size(); ++i) um.addItem (5000 + i, users[i]); m.addSubMenu ("User", um); }
        auto f = favs();
        if (! f.isEmpty()) { juce::PopupMenu fm; for (int i = 0; i < f.size(); ++i) fm.addItem (6000 + i, f[i]); m.addSubMenu ("Favorites", fm); }
        m.addSeparator(); m.addItem (7000, "Guardar preset...");
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&presetB), [this, users, f] (int r)
        {
            if (r <= 0) return;
            if (r < 5000) applyPreset (r - 1);
            else if (r < 6000) { if (proc.loadUser (users[r - 5000])) { proc.requestSamples(); content.repaint(); } }
            else if (r < 7000)
            {
                for (int i = 0; i < (int) proc.factory.size(); ++i) if (proc.factory[(size_t) i].name == f[r - 6000]) { applyPreset (i); return; }
                if (proc.loadUser (f[r - 6000])) content.repaint();
            }
            else savePreset();
        });
    }
    void savePreset()
    {
        auto* w = new juce::AlertWindow ("Guardar preset", "Nombre del preset:", juce::MessageBoxIconType::NoIcon);
        w->addTextEditor ("name", proc.currentName);
        w->addButton ("Guardar", 1, juce::KeyPress (juce::KeyPress::returnKey)); w->addButton ("Cancelar", 0);
        w->enterModalState (true, juce::ModalCallbackFunction::create ([this, w] (int r) { if (r == 1) { proc.saveUser (w->getTextEditorContents ("name")); content.repaint(); } }), true);
    }
    void settingsMenu()
    {
        juce::PopupMenu m, bendM, mp;
        for (int b : { 1, 2, 3, 5, 7, 12, 24 }) bendM.addItem (100 + b, juce::String (b) + " st", true, proc.idx ("bendRange") == b);
        for (int i = 0; i < vv::morphPairs().size(); ++i) mp.addItem (200 + i, vv::morphPairs()[i], true, proc.idx ("morphPair") == i);
        m.addSubMenu ("Pitch bend", bendM); m.addSubMenu ("Velvet Morph: motores", mp);
        m.addItem (1, "Matriz de modulacion..."); m.addItem (2, "Efectos..."); m.addSeparator();
        m.addItem (3, "Abrir carpeta de presets");
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&gearB), [this] (int r)
        {
            if (r >= 200) proc.setParam ("morphPair", (float) (r - 200));
            else if (r >= 100) proc.setParam ("bendRange", (float) (r - 100));
            else if (r == 1) openMatrix(); else if (r == 2) openFx(); else if (r == 3) proc.userDir().revealToUser();
            content.repaint();
        });
    }

    // fader de la envolvente
    struct FaderLook : public juce::LookAndFeel_V4
    {
        void drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float, float, juce::Slider::SliderStyle, juce::Slider&) override
        {
            const float cx = x + w * 0.5f;
            g.setColour (juce::Colour (0xff000000)); g.fillRoundedRectangle (cx - 2.5f, (float) y + 4, 5, (float) h - 8, 2);
            g.setColour (vui::purple.withAlpha (0.6f)); g.fillRoundedRectangle (cx - 1.5f, pos, 3, (float) (y + h - 4) - pos, 1.5f);
            auto cap = R (cx - 13, pos - 9, 26, 18);
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xff8a7d94), cap.getX(), cap.getY(), juce::Colour (0xff2b2430), cap.getX(), cap.getBottom(), false)); g.fillRoundedRectangle (cap, 3);
            g.setColour (vui::purpleHi); g.fillRect (cap.getX() + 3, cap.getCentreY() - 1, cap.getWidth() - 6, 2.0f);
            g.setColour (juce::Colours::black); g.drawRoundedRectangle (cap, 3, 1);
        }
    };

    VelvetProcessor& proc;
    hk::Palette pal; hk::Look look; FaderLook faderLook;
    juce::OwnedArray<hk::Knob> knobs, ovKnobs; std::map<juce::String, hk::Knob*> knobById;
    juce::OwnedArray<hk::HSlider> ovSliders; juce::OwnedArray<hk::Combo> mxCombos;
    hk::Knob* engKnobs[4][4] {}; hk::Knob* modK[6][3] {};
    hk::Btn engLed[4], arrow[4][2], display[4], modTab[6], modDisplay, modDest, matrixB, fLed, fDisplay, fxLed, fxEdit, pairB, modeB, gearB, presetB, prevB, nextB, saveB, favB, undoB, redoB;
    std::unique_ptr<hk::Combo> fType, dlyDivC;
    juce::OwnedArray<juce::Slider> envS; juce::OwnedArray<juce::AudioProcessorValueTreeState::SliderAttachment> envAtt;
    VelvetKeyboard kb; VelvetWheel bendW, modW;
    Overlay engOv, fxOv, mxOv; Close engClose, fxClose, mxClose;
    std::vector<juce::Component*> engOvItems; std::vector<std::unique_ptr<juce::Component>> engOvOwned; int engSel = 0;
    std::vector<std::pair<juce::String, int>> mxLabels;
    std::unique_ptr<juce::TooltipWindow> tooltip;
    juce::String hover, lastSig; float phase = 0; int undoTick = 0;
};
