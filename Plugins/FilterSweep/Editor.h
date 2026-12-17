#pragma once
#include "ZFCustomUI.h"
#include "Processor.h"

// =====================================================================================
//  FILTERSWEEP v2 (diseno de Lucas, imagen 1): negro calido, naranja con brillo.
//  Espectro + curva del filtro arriba, automatizacion editable abajo, filtro a la derecha.
// =====================================================================================

// respuesta aproximada del filtro (para dibujar)
inline double fsMagnitude (int type, int stages, double f, double fc, double q, double gainDb, double fs)
{
    if (type >= 4)
    {
        zf::Biquad b;
        if (type == 4) b.setPeak (fs, fc, gainDb, q); else b.setHighShelf (fs, fc, gainDb, 0.7);
        return b.magnitude (f, fs);
    }
    double m = 1.0;
    for (int k = 0; k < stages; ++k)
    {
        const double qq = k == stages - 1 ? q : 0.707, x = f / fc;
        const double den = std::sqrt ((1 - x * x) * (1 - x * x) + (x / qq) * (x / qq));
        m *= type == 0 ? 1.0 / den : type == 1 ? x * x / den : type == 2 ? (x / qq) / den * qq / qq : std::abs (1 - x * x) / den;
    }
    return m;
}

class FSSpectrum : public juce::Component
{
public:
    FSSpectrum (FilterSweepProcessor& p, zfu::Look& l) : proc (p), look (l) {}
    juce::Rectangle<float> plot() const { return getLocalBounds().toFloat().withTrimmedLeft (52).withTrimmedBottom (34).withTrimmedTop (8).withTrimmedRight (8); }
    void refresh() { spec.update (proc.tap, proc.sampleRate()); repaint(); }
    float yOfDb (float db) const { auto p = plot(); return juce::jmap (juce::jlimit (-24.0f, 12.0f, db), -24.0f, 12.0f, p.getBottom(), p.getY()); }

    void paint (juce::Graphics& g) override
    {
        auto p = plot();
        g.setColour (juce::Colour (0xff0d0c0b)); g.fillRect (p);
        g.setColour (juce::Colour (0xff2b2724)); g.drawRect (p, 1.0f);
        g.setFont (zfc::font (17.0f, false));
        for (int db : { 12, 6, 0, -6, -12, -18, -24 })
        {
            const float y = yOfDb ((float) db);
            g.setColour (juce::Colours::white.withAlpha (0.05f)); g.drawHorizontalLine ((int) y, p.getX(), p.getRight());
            g.setColour (look.text.withAlpha (0.85f));
            g.drawText ((db > 0 ? "+" : "") + juce::String (db), juce::Rectangle<float> (0, y - 10, 44, 20), juce::Justification::centredRight);
        }
        for (double f : { 20.0, 50.0, 100.0, 200.0, 500.0, 1000.0, 2000.0, 5000.0, 10000.0, 20000.0 })
        {
            const float x = zf::freqToX (f, p);
            g.setColour (juce::Colours::white.withAlpha (0.05f)); g.drawVerticalLine ((int) x, p.getY(), p.getBottom());
            g.setColour (look.text.withAlpha (0.85f));
            g.drawText (f >= 1000 ? juce::String ((int) (f / 1000)) + "k" : juce::String ((int) f), juce::Rectangle<float> (x - 26, p.getBottom() + 8, 52, 22), juce::Justification::centred);
        }
        // espectro (gris) debajo de la curva
        spec.draw (g, p, juce::Colours::white.withAlpha (0.22f), juce::Colours::white.withAlpha (0.12f), -90.0f, 0.0f);
        // curva del filtro
        const int type = proc.idx ("type"), stages = proc.idx ("slope") + 1;
        const double fc = proc.cutoffNow.load(), q = FilterSweepProcessor::qFromRes (proc.val ("res")), gdb = proc.val ("gain");
        juce::Path c, fill;
        const int N = (int) p.getWidth();
        for (int i = 0; i <= N; ++i)
        {
            const double f = zf::xToFreq (p.getX() + i, p);
            const float db = (float) juce::Decibels::gainToDecibels (fsMagnitude (type, stages, f, fc, q, gdb, 48000.0), -60.0);
            const float y = juce::jlimit (p.getY(), p.getBottom(), yOfDb (db));
            if (i == 0) { c.startNewSubPath (p.getX(), y); fill.startNewSubPath (p.getX(), p.getBottom()); fill.lineTo (p.getX(), y); }
            c.lineTo (p.getX() + i, y); fill.lineTo (p.getX() + i, y);
        }
        fill.lineTo (p.getRight(), p.getBottom()); fill.closeSubPath();
        g.setGradientFill (juce::ColourGradient (look.accent.withAlpha (0.28f), 0, p.getY(), look.accent.withAlpha (0.02f), 0, p.getBottom(), false));
        g.fillPath (fill);
        for (int k = 3; k >= 1; --k) { g.setColour (look.accent.withAlpha (0.08f)); g.strokePath (c, juce::PathStrokeType (2.0f + k * 4.0f)); }
        g.setColour (look.accent); g.strokePath (c, juce::PathStrokeType (2.6f));
        // punto de control en la frecuencia de corte
        const float hx = zf::freqToX (fc, p);
        const float hdb = (float) juce::Decibels::gainToDecibels (fsMagnitude (type, stages, fc, fc, q, gdb, 48000.0), -60.0);
        const float hy = juce::jlimit (p.getY() + 10, p.getBottom() - 10, yOfDb (type >= 4 ? hdb : hdb - 3.0f));
        g.setColour (look.accent.withAlpha (0.3f)); g.fillEllipse (hx - 16, hy - 16, 32, 32);
        g.setColour (juce::Colour (0xff120f0c)); g.fillEllipse (hx - 11, hy - 11, 22, 22);
        g.setColour (look.accent.brighter (0.3f)); g.drawEllipse (hx - 11, hy - 11, 22, 22, 2.4f);
    }
    // arrastrar: horizontal = corte, vertical = resonancia (o ganancia en PEAK/SHELF)
    void mouseDown (const juce::MouseEvent& e) override { for (auto* id : { "cutoff", "res", "gain" }) proc.apvts.getParameter (id)->beginChangeGesture(); mouseDrag (e); }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        auto p = plot();
        proc.setParam ("cutoff", (float) zf::xToFreq (e.position.x, p));
        const float t = juce::jlimit (0.0f, 1.0f, (p.getBottom() - e.position.y) / p.getHeight());
        if (proc.idx ("type") >= 4) proc.setParam ("gain", juce::jmap (t, -18.0f, 18.0f));
        else proc.setParam ("res", t * 100.0f);
    }
    void mouseUp (const juce::MouseEvent&) override { for (auto* id : { "cutoff", "res", "gain" }) proc.apvts.getParameter (id)->endChangeGesture(); }
private:
    FilterSweepProcessor& proc; zfu::Look& look;
    zf::SpectrumView spec;
};

// curva de automatizacion con 4 puntos
class FSAutomation : public juce::Component
{
public:
    FSAutomation (FilterSweepProcessor& p, zfu::Look& l) : proc (p), look (l) {}
    juce::Rectangle<float> area() const { return getLocalBounds().toFloat().reduced (12, 14); }
    juce::Point<float> pt (int i) const
    {
        auto a = area();
        const float xs[4] = { 0.0f, proc.val ("p1x"), proc.val ("p2x"), 1.0f };
        const float ys[4] = { proc.val ("p0y"), proc.val ("p1y"), proc.val ("p2y"), proc.val ("p3y") };
        return { a.getX() + xs[i] * a.getWidth(), a.getBottom() - ys[i] * a.getHeight() };
    }
    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        g.setColour (juce::Colour (0xff0c0b0a)); g.fillRoundedRectangle (r, 6);
        g.setColour (juce::Colour (0xff2a2622)); g.drawRoundedRectangle (r, 6, 1.0f);
        auto a = area();
        for (int i = 1; i < 16; ++i) { g.setColour (juce::Colours::white.withAlpha (i % 4 ? 0.025f : 0.05f)); g.drawVerticalLine ((int) (a.getX() + a.getWidth() * i / 16), a.getY(), a.getBottom()); }
        for (int i = 1; i < 4; ++i) { g.setColour (juce::Colours::white.withAlpha (0.035f)); g.drawHorizontalLine ((int) (a.getY() + a.getHeight() * i / 4), a.getX(), a.getRight()); }
        const bool env = proc.idx ("mode") == 2;
        juce::Path c, fill;
        const int N = (int) a.getWidth();
        for (int i = 0; i <= N; ++i)
        {
            const float t = (float) i / N;
            const float v = proc.idx ("mode") == 3 ? proc.shapeAt (std::floor (t * 8.0f) / 8.0f + 1.0f / 16.0f) : proc.shapeAt (t);
            const float y = a.getBottom() - v * a.getHeight();
            if (i == 0) { c.startNewSubPath (a.getX(), y); fill.startNewSubPath (a.getX(), a.getBottom()); fill.lineTo (a.getX(), y); }
            c.lineTo (a.getX() + i, y); fill.lineTo (a.getX() + i, y);
        }
        fill.lineTo (a.getRight(), a.getBottom()); fill.closeSubPath();
        g.setGradientFill (juce::ColourGradient (look.accent.withAlpha (env ? 0.08f : 0.3f), 0, a.getY(), look.accent.withAlpha (0.02f), 0, a.getBottom(), false));
        g.fillPath (fill);
        g.setColour (look.accent.withAlpha (env ? 0.35f : 1.0f)); g.strokePath (c, juce::PathStrokeType (2.4f));
        for (int i = 0; i < 4; ++i)
        {
            auto p = pt (i);
            auto b = juce::Rectangle<float> (14, 14).withCentre (p);
            g.setColour (juce::Colour (0xff120f0c)); g.fillRect (b);
            g.setColour (look.accent.brighter (0.2f)); g.drawRect (b, 2.0f);
        }
        // cabezal
        const float ph = proc.phaseNow.load();
        if (! env)
        {
            const int dir = proc.idx ("dir");
            float t = ph;
            if (dir == 1) t = ph < 0.5f ? ph * 2.0f : 2.0f - ph * 2.0f; else if (dir == 2) t = 1.0f - ph;
            const float x = a.getX() + t * a.getWidth();
            g.setColour (juce::Colours::white.withAlpha (0.5f)); g.drawVerticalLine ((int) x, a.getY(), a.getBottom());
        }
        else
        {
            const float y = a.getBottom() - ph * a.getHeight();
            g.setColour (juce::Colours::white.withAlpha (0.5f)); g.drawHorizontalLine ((int) y, a.getX(), a.getRight());
            g.setColour (look.text.withAlpha (0.6f)); g.setFont (zfc::font (14.0f, true));
            g.drawText ("ENV: EL FILTRO SIGUE EL VOLUMEN DE LA ENTRADA", a.reduced (10), juce::Justification::topLeft);
        }
    }
    void mouseDown (const juce::MouseEvent& e) override
    {
        drag = -1; float best = 900;
        for (int i = 0; i < 4; ++i) { const float d = e.position.getDistanceSquaredFrom (pt (i)); if (d < best) { best = d; drag = i; } }
        if (drag >= 0) for (auto* id : ids (drag)) if (id) proc.apvts.getParameter (id)->beginChangeGesture();
    }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (drag < 0) return;
        auto a = area();
        const float x = juce::jlimit (0.0f, 1.0f, (e.position.x - a.getX()) / a.getWidth());
        const float y = juce::jlimit (0.0f, 1.0f, (a.getBottom() - e.position.y) / a.getHeight());
        auto id = ids (drag);
        if (id[0]) proc.setParam (id[0], x);
        proc.setParam (id[1], y);
        repaint();
    }
    void mouseUp (const juce::MouseEvent&) override { if (drag >= 0) for (auto* id : ids (drag)) if (id) proc.apvts.getParameter (id)->endChangeGesture(); drag = -1; }
    static std::array<const char*, 2> ids (int i)
    {
        switch (i) { case 0: return { nullptr, "p0y" }; case 1: return { "p1x", "p1y" }; case 2: return { "p2x", "p2y" }; default: return { nullptr, "p3y" }; }
    }
private:
    FilterSweepProcessor& proc; zfu::Look& look; int drag = -1;
};

// cajita de valor con flechas (START, END, TIME)
struct FSValueBox : public juce::Component, private juce::AudioProcessorValueTreeState::Listener, private juce::AsyncUpdater
{
    juce::AudioProcessorValueTreeState& st; juce::String pid; zfu::Look* look; juce::RangedAudioParameter* p;
    float startY = 0, startV = 0;
    FSValueBox (juce::AudioProcessorValueTreeState& s, juce::String id, zfu::Look& l) : st (s), pid (std::move (id)), look (&l), p (s.getParameter (pid)) { st.addParameterListener (pid, this); }
    ~FSValueBox() override { st.removeParameterListener (pid, this); cancelPendingUpdate(); }
    void parameterChanged (const juce::String&, float) override { triggerAsyncUpdate(); }
    void handleAsyncUpdate() override { repaint(); }
    bool isChoice() const { return dynamic_cast<juce::AudioParameterChoice*> (p) != nullptr; }
    void step (int d)
    {
        p->beginChangeGesture();
        if (isChoice()) { auto* c = dynamic_cast<juce::AudioParameterChoice*> (p); p->setValueNotifyingHost (p->convertTo0to1 ((float) juce::jlimit (0, c->choices.size() - 1, c->getIndex() + d))); }
        else p->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, p->getValue() + d * 0.01f));
        p->endChangeGesture();
    }
    void mouseDown (const juce::MouseEvent& e) override
    {
        if (e.position.x > getWidth() - 28) { step (e.position.y < getHeight() * 0.5f ? 1 : -1); return; }
        startY = e.position.y; startV = p->getValue(); p->beginChangeGesture();
    }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (e.mouseDownPosition.x > getWidth() - 28) return;
        const float sens = isChoice() ? 0.006f : 0.004f;
        p->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, startV - (e.position.y - startY) * sens));
    }
    void mouseUp (const juce::MouseEvent& e) override { if (e.mouseDownPosition.x <= getWidth() - 28) p->endChangeGesture(); }
    void mouseDoubleClick (const juce::MouseEvent&) override { p->setValueNotifyingHost (p->getDefaultValue()); }
    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat().reduced (0.5f);
        g.setColour (juce::Colour (0xff0e0d0c)); g.fillRoundedRectangle (r, 5);
        g.setColour (juce::Colour (0xff2e2a26)); g.drawRoundedRectangle (r, 5, 1.2f);
        g.setColour (look->text); g.setFont (zfc::font (20.0f, false));
        juce::String t = p->getCurrentValueAsText();
        if (! isChoice())
        {
            const float v = p->convertFrom0to1 (p->getValue());
            t = v >= 1000 ? juce::String (v / 1000.0f, 2) + " kHz" : juce::String (juce::roundToInt (v)) + " Hz";
        }
        g.drawText (t, r.withTrimmedRight (28).reduced (12, 0), juce::Justification::centredLeft);
        auto ar = r.removeFromRight (26);
        juce::Path up, dn; const float cx = ar.getCentreX(), cy = ar.getCentreY();
        up.addTriangle (cx - 5, cy - 3, cx + 5, cy - 3, cx, cy - 9);
        dn.addTriangle (cx - 5, cy + 3, cx + 5, cy + 3, cx, cy + 9);
        g.setColour (look->text.withAlpha (0.7f)); g.fillPath (up); g.fillPath (dn);
    }
};

// botones con dibujo (tipos de filtro, formas de curva, direccion)
struct FSIconButtons : public juce::Component, private juce::Timer
{
    enum Kind { filterTypes, shapes, directions };
    Kind kind; int count; std::function<int()> get; std::function<void (int)> set; zfu::Look* look; juce::StringArray labels; int cols;
    FSIconButtons (Kind k, int n, zfu::Look& l, int columns) : kind (k), count (n), look (&l), cols (columns) { startTimerHz (10); }
    void timerCallback() override { repaint(); }
    juce::Rectangle<float> cell (int i) const
    {
        const int rows = (count + cols - 1) / cols;
        auto r = getLocalBounds().toFloat();
        const float w = r.getWidth() / cols, h = r.getHeight() / rows;
        return { r.getX() + (i % cols) * w, r.getY() + (i / cols) * h, w, h };
    }
    void mouseUp (const juce::MouseEvent& e) override { for (int i = 0; i < count; ++i) if (cell (i).contains (e.position) && set) { set (i); repaint(); } }
    void paint (juce::Graphics& g) override
    {
        const int sel = get ? get() : -1;
        for (int i = 0; i < count; ++i)
        {
            auto c = cell (i).reduced (6, 6);
            const bool on = i == sel;
            g.setColour (juce::Colour (on ? 0xff1d140c : 0xff121110)); g.fillRoundedRectangle (c, 6);
            if (on) { g.setColour (look->accent.withAlpha (0.25f)); g.drawRoundedRectangle (c.expanded (1.5f), 7, 4.0f); }
            g.setColour (on ? look->accent : juce::Colour (0xff2e2a26)); g.drawRoundedRectangle (c, 6, 1.4f);
            const auto col = on ? look->accent.brighter (0.25f) : look->text.withAlpha (0.85f);
            g.setColour (col);
            auto ic = kind == filterTypes ? c.withTrimmedBottom (c.getHeight() * 0.42f).reduced (c.getWidth() * 0.18f, c.getHeight() * 0.1f) : c.reduced (c.getWidth() * 0.22f, c.getHeight() * 0.25f);
            juce::Path p;
            auto X = [&] (float t) { return ic.getX() + t * ic.getWidth(); };
            auto Y = [&] (float t) { return ic.getBottom() - t * ic.getHeight(); };
            if (kind == filterTypes)
            {
                switch (i)
                {
                    case 0: p.startNewSubPath (X (0), Y (0.7f)); p.lineTo (X (0.5f), Y (0.7f)); p.quadraticTo (X (0.7f), Y (0.75f), X (1), Y (0.05f)); break;
                    case 1: p.startNewSubPath (X (0), Y (0.05f)); p.quadraticTo (X (0.3f), Y (0.75f), X (0.5f), Y (0.7f)); p.lineTo (X (1), Y (0.7f)); break;
                    case 2: p.startNewSubPath (X (0), Y (0.05f)); p.quadraticTo (X (0.5f), Y (1.4f), X (1), Y (0.05f)); break;
                    case 3: p.startNewSubPath (X (0), Y (0.75f)); p.quadraticTo (X (0.42f), Y (0.75f), X (0.5f), Y (0.05f)); p.quadraticTo (X (0.58f), Y (0.75f), X (1), Y (0.75f)); break;
                    case 4: p.startNewSubPath (X (0), Y (0.2f)); p.quadraticTo (X (0.4f), Y (0.2f), X (0.5f), Y (0.9f)); p.quadraticTo (X (0.6f), Y (0.2f), X (1), Y (0.2f)); break;
                    default: p.startNewSubPath (X (0), Y (0.15f)); p.lineTo (X (0.35f), Y (0.15f)); p.quadraticTo (X (0.55f), Y (0.15f), X (0.65f), Y (0.6f)); p.lineTo (X (1), Y (0.75f)); break;
                }
                g.strokePath (p, juce::PathStrokeType (2.2f));
                g.setFont (zfc::font (17.0f, false));
                g.drawText (labels[i], c.withTop (c.getBottom() - c.getHeight() * 0.42f), juce::Justification::centred);
            }
            else if (kind == shapes)
            {
                switch (i)
                {
                    case 0: p.startNewSubPath (X (0), Y (0)); p.quadraticTo (X (0.5f), Y (1.6f), X (1), Y (0)); break;
                    case 1: p.startNewSubPath (X (0), Y (0)); p.lineTo (X (1), Y (1)); break;
                    case 2: p.startNewSubPath (X (0), Y (0)); p.lineTo (X (0.5f), Y (1)); p.lineTo (X (1), Y (0)); break;
                    default: p.startNewSubPath (X (0), Y (0)); p.lineTo (X (0.25f), Y (0)); p.lineTo (X (0.25f), Y (1)); p.lineTo (X (0.75f), Y (1)); p.lineTo (X (0.75f), Y (0)); p.lineTo (X (1), Y (0)); break;
                }
                g.strokePath (p, juce::PathStrokeType (2.0f));
            }
            else
            {
                const float y = ic.getCentreY();
                g.drawLine (X (0), y, X (1), y, 2.0f);
                juce::Path h;
                if (i == 0 || i == 1) { h.addTriangle (X (1) + 2, y, X (1) - 8, y - 6, X (1) - 8, y + 6); }
                if (i == 1 || i == 2) { h.addTriangle (X (0) - 2, y, X (0) + 8, y - 6, X (0) + 8, y + 6); }
                g.fillPath (h);
            }
        }
    }
};

class FilterSweepEditor : public zf::EditorBase
{
public:
    explicit FilterSweepEditor (FilterSweepProcessor& p)
        : EditorBase (p, "FILTERSWEEP", "filter + automation", {}, 1600, 900, 0.0f), proc (p), spectrum (p, look), autom (p, look)
    {
        header.showTitle = false;
        header.hideButtonsForCustom (false);
        look.style = zfu::KnobStyle::modern;
        look.accent = juce::Colour (0xffff7a1c);
        look.text = juce::Colour (0xffeee8e0); look.dim = juce::Colour (0xff8f877d);
        look.refresh();
        auto& st = p.apvts;
        content.addAndMakeVisible (spectrum);
        content.addAndMakeVisible (autom);
        auto knob = [&] (const char* id, const char* nm, float nameH = 17.0f, bool bip = false)
        {
            auto* k = knobs.add (new zfu::CKnob (st, id, look, nm, bip));
            k->nameH = nameH; k->valueH = 17.0f; content.addAndMakeVisible (k); return k;
        };
        kCut = knob ("cutoff", "CUTOFF", 21.0f); kRes = knob ("res", "RES", 19.0f);
        kAmount = knob ("amount", ""); kAmount->showName = false; kAmount->showValue = false;
        kSmooth = knob ("smooth", ""); kSmooth->showName = false; kSmooth->showValue = false;
        for (auto [id, nm] : std::initializer_list<std::pair<const char*, const char*>> { { "gain", "GAIN" }, { "drive", "DRIVE" }, { "water", "WATER" }, { "mix", "MIX" }, { "output", "OUT" } })
            small.add (knob (id, nm, 13.0f, juce::String (id) == "gain" || juce::String (id) == "output"));
        for (auto* k : small) k->valueH = 13.0f;

        auto choiceIcons = [&] (FSIconButtons::Kind kind, int n, int cols, const char* id)
        {
            auto* b = icons.add (new FSIconButtons (kind, n, look, cols));
            auto* prm = proc.apvts.getParameter (id);
            b->get = [prm] { return juce::roundToInt (prm->convertFrom0to1 (prm->getValue())); };
            b->set = [prm] (int i) { prm->beginChangeGesture(); prm->setValueNotifyingHost (prm->convertTo0to1 ((float) i)); prm->endChangeGesture(); };
            content.addAndMakeVisible (b); return b;
        };
        types = choiceIcons (FSIconButtons::filterTypes, 6, 3, "type");
        types->labels = { "LP", "HP", "BP", "NOTCH", "PEAK", "SHELF" };
        dirs = choiceIcons (FSIconButtons::directions, 3, 3, "dir");
        shapes = icons.add (new FSIconButtons (FSIconButtons::shapes, 4, look, 4));
        shapes->get = [this] { return currentShape(); };
        shapes->set = [this] (int i) { applyShape (i); };
        content.addAndMakeVisible (shapes);

        slope = std::make_unique<zfu::CButtons> (st, "slope", look); slope->fontH = 17.0f;
        mode = std::make_unique<zfu::CButtons> (st, "mode", look); mode->fontH = 18.0f;
        sync = std::make_unique<zfu::CButtons> (st, "sync", look, juce::StringArray { "SYNC" }); sync->toggleMode = true; sync->fontH = 18.0f;
        for (auto* b : { slope.get(), mode.get(), sync.get() }) content.addAndMakeVisible (*b);
        for (auto [box, id] : std::initializer_list<std::pair<std::unique_ptr<FSValueBox>*, const char*>> { { &vFrom, "from" }, { &vTo, "to" }, { &vTime, "time" } })
        {
            *box = std::make_unique<FSValueBox> (st, id, look);
            content.addAndMakeVisible (**box);
        }
        power = std::make_unique<zfu::PowerButton> (st, "power", look);
        content.addAndMakeVisible (*power);
        for (int i = 0; i < 3; ++i) { tr[i] = std::make_unique<RVTransportFS> (i, look); content.addAndMakeVisible (*tr[i]); }
        tr[0]->lit = [this] { return proc.on ("run"); };      tr[0]->onClick = [this] { proc.setParam ("run", 1.0f); };
        tr[1]->lit = [this] { return ! proc.on ("run"); };    tr[1]->onClick = [this] { proc.setParam ("run", 0.0f); };
        tr[2]->lit = [this] { return proc.idx ("repeat") > 0; };
        tr[2]->onClick = [this] { const int r = proc.idx ("repeat"); proc.setParam ("repeat", r > 0 ? 0.0f : 2.0f); };
        repeatBox.addItemList ({ "Sin repetir", "Repite cada 4", "Repite cada 8", "Repite cada 16", "Repite cada 32" }, 1);
        repeatBox.setLookAndFeel (&look);
        repeatAtt = std::make_unique<zf::CA> (st, "repeat", repeatBox);
        content.addAndMakeVisible (repeatBox);
        layoutContent();
    }
    ~FilterSweepEditor() override { repeatBox.setLookAndFeel (nullptr); }

    int currentShape() const
    {
        const float a = proc.val ("p0y"), b = proc.val ("p1y"), c = proc.val ("p2y"), d = proc.val ("p3y"), x1 = proc.val ("p1x"), x2 = proc.val ("p2x");
        if (a < 0.05f && d < 0.05f && b > 0.95f && c > 0.95f) return std::abs (x1 - x2) < 0.02f ? 2 : (x1 < 0.05f ? 3 : 0);
        if (a < 0.05f && d > 0.95f) return 1;
        return -1;
    }
    void applyShape (int i)
    {
        const float S[4][6] = { { 0, 0.37f, 1, 0.63f, 1, 0 }, { 0, 0.33f, 0.33f, 0.66f, 0.66f, 1 }, { 0, 0.5f, 1, 0.5f, 1, 0 }, { 0, 0.02f, 1, 0.98f, 1, 0 } };
        const char* ids[6] = { "p0y", "p1x", "p1y", "p2x", "p2y", "p3y" };
        for (int k = 0; k < 6; ++k) proc.setParam (ids[k], S[i][k]);
        autom.repaint();
    }

    void tick() override { spectrum.refresh(); autom.repaint(); kCut->repaint(); }

    void paintContent (juce::Graphics& g) override
    {
        const float W = (float) baseW, H = (float) baseH;
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff15120f), W * 0.45f, H * 0.25f, juce::Colour (0xff070605), 0, H, true));
        g.fillAll();
        if (texture.isNull()) texture = zfu::metalTexture (baseW, baseH, look.accent, 0.5f, 21);
        g.drawImageAt (texture, 0, 0);
        // titulo con orbita
        {
            juce::Path orbit; orbit.addEllipse (440, 26, 720, 70);
            g.setGradientFill (juce::ColourGradient (look.accent.withAlpha (0.9f), 440, 60, look.accent.withAlpha (0.1f), 800, 60, false));
            g.strokePath (orbit, juce::PathStrokeType (1.6f));
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xfff5f3f0), 0, 14, juce::Colour (0xff9a948c), 0, 100, false));
            g.setFont (zfc::serif (78.0f, false, 0.08f));
            zfu::italicText (g, "FILTER  SWEEP", juce::Rectangle<float> (400, 8, 800, 96), juce::Justification::centred, 0.2f);
        }
        // panel de automatizacion y panel de filtro
        auto box = [&] (juce::Rectangle<float> r)
        {
            g.setColour (juce::Colour (0xd00d0c0b)); g.fillRoundedRectangle (r, 10);
            g.setColour (juce::Colour (0xff2a2622)); g.drawRoundedRectangle (r, 10, 1.3f);
        };
        box (autoPanel); box (filterPanel);
        g.setColour (look.accent); g.fillEllipse (autoPanel.getX() + 30, autoPanel.getY() + 30, 9, 9);
        g.setColour (look.text); g.setFont (zfc::font (23.0f, false, 0.3f));
        zfu::italicText (g, "AUTOMATION", juce::Rectangle<float> (autoPanel.getX() + 50, autoPanel.getY() + 16, 260, 36), juce::Justification::centredLeft, 0.18f);
        g.setFont (zfc::font (22.0f, false, 0.3f));
        g.drawText ("FILTER", juce::Rectangle<float> (filterPanel.getX() + 22, filterPanel.getY() + 18, 200, 34), juce::Justification::centredLeft);
        g.drawText ("SLOPE", juce::Rectangle<float> (filterPanel.getX() + 22, slope->getY() - 40.0f, 200, 32), juce::Justification::centredLeft);
        g.setFont (zfc::font (19.0f, false, 0.06f));
        for (auto [c, t] : std::initializer_list<std::pair<juce::Component*, const char*>> { { vFrom.get(), "START" }, { vTo.get(), "END" }, { vTime.get(), "TIME" }, { dirs, "DIRECTION" } })
            g.drawText (t, juce::Rectangle<float> ((float) c->getX(), c->getY() - 36.0f, 200, 30), juce::Justification::centredLeft);
        g.drawText ("AMOUNT", juce::Rectangle<float> (kAmount->getX() - 10.0f, kAmount->getY() - 36.0f, 130, 30), juce::Justification::centredLeft);
        g.drawText ("SMOOTH", juce::Rectangle<float> (kSmooth->getX() - 10.0f, kSmooth->getY() - 36.0f, 130, 30), juce::Justification::centredLeft);
        g.drawText (kAmount->param->getCurrentValueAsText(), juce::Rectangle<float> ((float) kAmount->getRight() + 8, (float) kAmount->getY(), 90, (float) kAmount->getHeight()), juce::Justification::centredLeft);
        g.drawText (kSmooth->param->getCurrentValueAsText(), juce::Rectangle<float> ((float) kSmooth->getRight() + 8, (float) kSmooth->getY(), 90, (float) kSmooth->getHeight()), juce::Justification::centredLeft);
        g.setColour (juce::Colours::white.withAlpha (0.08f));
        g.drawVerticalLine (618, 790, 870); g.drawVerticalLine (896, 790, 870); g.drawVerticalLine (1078, 790, 870);
        // info de entrada
        auto info = juce::Rectangle<float> (56, 124, 500, 46);
        g.setColour (juce::Colour (0xff0e0d0c)); g.fillRoundedRectangle (info, 6);
        g.setColour (juce::Colour (0xff2e2a26)); g.drawRoundedRectangle (info, 6, 1.2f);
        g.setColour (look.accent); g.setFont (zfc::font (17.0f, false));
        g.drawText ("INPUT EN VIVO", info.reduced (16, 0), juce::Justification::centredLeft);
        g.setColour (look.text);
        g.drawText (juce::String (proc.cutoffNow.load() >= 1000 ? juce::String (proc.cutoffNow.load() / 1000.0f, 2) + " kHz" : juce::String ((int) proc.cutoffNow.load()) + " Hz"), info.reduced (16, 0), juce::Justification::centredRight);
    }

    void layoutContent() override
    {
        power->setBounds (52, 22, 64, 64);
        header.setBounds (1080, 26, 500, 54);
        tr[0]->setBounds (624, 124, 80, 46); tr[1]->setBounds (726, 124, 80, 46); tr[2]->setBounds (828, 124, 80, 46);
        sync->setBounds (948, 124, 82, 46);
        repeatBox.setBounds (1040, 124, 200, 46);
        spectrum.setBounds (44, 190, 1170, 304);
        autoPanel = { 32, 508, 1196, 372 };
        mode->setBounds (310, 526, 460, 46);
        shapes->setBounds (900, 522, 318, 56);
        autom.setBounds (52, 584, 1156, 182);
        vFrom->setBounds (60, 826, 150, 44); vTo->setBounds (250, 826, 150, 44); vTime->setBounds (436, 826, 150, 44);
        dirs->setBounds (632, 820, 220, 54);
        kAmount->setBounds (912, 812, 62, 62); kSmooth->setBounds (1094, 812, 62, 62);
        filterPanel = { 1250, 124, 330, 756 };
        types->setBounds (1258, 168, 316, 230);
        slope->setBounds (1262, 446, 306, 40);
        kCut->setBounds (1258, 500, 200, 230); kCut->maxKnob = 170; kCut->resized();
        kRes->setBounds (1446, 520, 128, 170); kRes->maxKnob = 92; kRes->resized();
        for (int i = 0; i < small.size(); ++i) { small[i]->setBounds (1258 + i * 64, 742, 64, 124); small[i]->maxKnob = 50; small[i]->resized(); }
    }

private:
    // botones de transporte (mismo dibujo que REVERSEVERB)
    struct RVTransportFS : public juce::Component, private juce::Timer
    {
        int kind; std::function<bool()> lit; std::function<void()> onClick; zfu::Look* look;
        RVTransportFS (int k, zfu::Look& l) : kind (k), look (&l) { startTimerHz (10); }
        void timerCallback() override { repaint(); }
        void mouseUp (const juce::MouseEvent& e) override { if (getLocalBounds().contains (e.getPosition()) && onClick) onClick(); }
        void paint (juce::Graphics& g) override
        {
            auto r = getLocalBounds().toFloat().reduced (1);
            const bool on = lit && lit();
            if (on) { g.setGradientFill (juce::ColourGradient (look->accent, r.getX(), r.getY(), look->accent.darker (0.5f), r.getX(), r.getBottom(), false)); g.fillRoundedRectangle (r, 5); }
            else { g.setColour (juce::Colour (0xff121110)); g.fillRoundedRectangle (r, 5); }
            g.setColour (on ? look->accent.brighter (0.3f) : juce::Colour (0xff2e2a26)); g.drawRoundedRectangle (r, 5, 1.3f);
            g.setColour (on && kind == 0 ? juce::Colour (0xff1a0f05) : juce::Colours::white.withAlpha (0.9f));
            auto c = r.getCentre(); const float s = r.getHeight() * 0.22f;
            juce::Path p;
            if (kind == 0) { p.addTriangle (c.x - s * 0.8f, c.y - s, c.x - s * 0.8f, c.y + s, c.x + s, c.y); g.fillPath (p); }
            else if (kind == 1) g.fillRect (juce::Rectangle<float> (s * 1.6f, s * 1.6f).withCentre (c));
            else { p.addCentredArc (c.x, c.y, s * 1.3f, s * 1.1f, 0, 0.5f, juce::MathConstants<float>::twoPi - 0.3f, true); g.strokePath (p, juce::PathStrokeType (2.0f)); juce::Path a; a.addTriangle (c.x + 2, c.y - s * 1.1f - 5, c.x + 2, c.y - s * 1.1f + 5, c.x + 9, c.y - s * 1.1f); g.fillPath (a); }
        }
    };

    FilterSweepProcessor& proc;
    zfu::Look look;
    FSSpectrum spectrum;
    FSAutomation autom;
    juce::OwnedArray<zfu::CKnob> knobs;
    juce::Array<zfu::CKnob*> small;
    zfu::CKnob *kCut, *kRes, *kAmount, *kSmooth;
    juce::OwnedArray<FSIconButtons> icons;
    FSIconButtons *types, *dirs, *shapes;
    std::unique_ptr<zfu::CButtons> slope, mode, sync;
    std::unique_ptr<FSValueBox> vFrom, vTo, vTime;
    std::unique_ptr<zfu::PowerButton> power;
    std::unique_ptr<RVTransportFS> tr[3];
    juce::ComboBox repeatBox; std::unique_ptr<zf::CA> repeatAtt;
    juce::Rectangle<float> autoPanel, filterPanel;
    juce::Image texture;
};
