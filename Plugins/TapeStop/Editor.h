#pragma once
#include "Processor.h"
#include "HustleKit.h"
#include "ZFLook.h"

// =====================================================================================
//  ZF TAPE STOP - interfaz (lienzo 1600 x 800, se abre a 1280 x 640 como la referencia)
// =====================================================================================
namespace tsui
{
    inline const juce::Colour bg { 0xff0b0a09 }, panel { 0xff141210 }, line { 0xff2a2724 }, text { 0xffd9d3cb }, dim { 0xff8a847c }, glow { 0xfff1e6d6 };

    inline void metalPanel (juce::Graphics& g, juce::Rectangle<float> r, float corner = 6.0f)
    {
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff1a1815), r.getX(), r.getY(), juce::Colour (0xff0d0c0b), r.getX(), r.getBottom(), false));
        g.fillRoundedRectangle (r, corner);
        g.setColour (juce::Colour (0xff35312c)); g.drawRoundedRectangle (r.reduced (0.5f), corner, 1.2f);
        g.setColour (juce::Colours::black.withAlpha (0.6f)); g.drawRoundedRectangle (r.reduced (2.0f), corner, 1.0f);
    }
    inline void button (juce::Graphics& g, juce::Rectangle<float> r, bool hover, bool on)
    {
        r = r.reduced (1.5f);
        if (on)
        {
            g.setColour (glow.withAlpha (0.10f)); g.fillRoundedRectangle (r.expanded (4), 7);
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xff3b3631), r.getX(), r.getY(), juce::Colour (0xff201d1a), r.getX(), r.getBottom(), false));
        }
        else g.setGradientFill (juce::ColourGradient (juce::Colour (hover ? 0xff1f1c19 : 0xff171512), r.getX(), r.getY(), juce::Colour (0xff0c0b0a), r.getX(), r.getBottom(), false));
        g.fillRoundedRectangle (r, 4);
        g.setColour (on ? glow.withAlpha (0.85f) : juce::Colour (0xff3a3632)); g.drawRoundedRectangle (r, 4, on ? 1.6f : 1.1f);
    }
    inline void screw (juce::Graphics& g, float x, float y)
    {
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff6d6862), x - 6, y - 6, juce::Colour (0xff1a1816), x + 6, y + 6, false));
        g.fillEllipse (x - 8, y - 8, 16, 16);
        g.setColour (juce::Colours::black.withAlpha (0.8f)); g.drawEllipse (x - 8, y - 8, 16, 16, 1.0f);
        g.drawLine (x - 5, y - 3, x + 5, y + 3, 1.6f);
    }
    inline void ticks (juce::Graphics& g, juce::Point<float> c, float r0, float r1, int n, float a0 = juce::MathConstants<float>::pi * 1.2f, float a1 = juce::MathConstants<float>::pi * 2.8f)
    {
        g.setColour (juce::Colour (0xffbab3aa));
        for (int i = 0; i < n; ++i)
        {
            const float a = a0 + (a1 - a0) * (float) i / (float) (n - 1);
            const float rr = (i % 2 == 0) ? r1 : r0 + (r1 - r0) * 0.55f;
            g.drawLine (c.x + r0 * std::sin (a), c.y - r0 * std::cos (a), c.x + rr * std::sin (a), c.y - rr * std::cos (a), i % 2 == 0 ? 1.8f : 1.2f);
        }
    }
    inline void label (juce::Graphics& g, const juce::String& s, juce::Rectangle<float> r, float h = 23.0f, juce::Justification j = juce::Justification::centred)
    {
        g.setColour (text); g.setFont (zfc::serif (h, false, 0.06f)); g.drawText (s, r, j);
    }
}

class TapeStopEditor : public hk::ScaledEditor, private juce::Timer
{
public:
    using W2 = juce::Rectangle<float>;
    explicit TapeStopEditor (TapeStopProcessor& p) : hk::ScaledEditor (p, 1600, 800), proc (p), look (pal), wave (p, *this)
    {
        pal.text = tsui::text; pal.dim = tsui::dim; pal.panel = tsui::panel; pal.line = tsui::line; pal.knobStyle = 0; pal.lightUI = false;
        pal.accent = tsui::glow; pal.accentText = juce::Colours::black;
        pal.font = [] (float h, bool b) { return zfc::font (h, b); };
        pal.labelFont = [] (float h, bool b) { return zfc::serif (h, b); };
        look.refresh();
        setLookAndFeel (&look);
        auto& st = proc.apvts;

        auto mk = [this, &st] (std::unique_ptr<hk::Knob>& k, const char* id)
        {
            k = std::make_unique<hk::Knob> (st, id, pal, " ");
            k->showValue = false; k->labelH = 1; content.addAndMakeVisible (*k);
        };
        mk (speedK, "speed"); mk (pitchK, "pitch"); mk (rampK, "ramp"); mk (syncK, "rampsync"); mk (mixK, "mix"); mk (outK, "output");
        pitchK->slider.getProperties().set ("bipolar", true);

        auto txtBtn = [this] (hk::Btn& b, juce::String label, std::function<bool()> isOn, std::function<void()> click, float fh = 17.0f)
        {
            b.onClick = std::move (click);
            b.draw = [label, isOn, fh] (juce::Graphics& g, W2 r, bool h, bool d) { const bool on = isOn ? isOn() : d; tsui::button (g, r, h, on); g.setColour (on ? tsui::glow : tsui::text.withAlpha (0.9f)); g.setFont (zfc::font (fh, false, 0.04f)); g.drawText (label, r, juce::Justification::centred); };
            content.addAndMakeVisible (b);
        };
        const char* modes[] = { "SLOW DOWN", "REVERSE", "PITCH RAMP", "STOP" };
        for (int i = 0; i < 4; ++i) txtBtn (modeB[i], modes[i], [this, i] { return proc.idx ("mode") == i; }, [this, i] { proc.setParam ("mode", (float) i); });
        txtBtn (syncB, "TEMPO SYNC", [this] { return proc.on ("sync"); }, [this] { proc.setParam ("sync", 1); });
        txtBtn (freeB, "FREE", [this] { return ! proc.on ("sync"); }, [this] { proc.setParam ("sync", 0); });
        linkB.onClick = [this] { proc.setParam ("link", proc.on ("link") ? 0.0f : 1.0f); };
        linkB.draw = [this] (juce::Graphics& g, W2 r, bool h, bool)
        {
            const bool on = proc.on ("link"); tsui::button (g, r, h, on);
            auto ic = W2 (r.getX() + 22, r.getCentreY() - 9, 20, 18);
            g.setColour (on ? tsui::glow : tsui::text);
            juce::Path p; p.addRoundedRectangle (ic.getX(), ic.getY() + 3, 12, 8, 4); p.addRoundedRectangle (ic.getX() + 8, ic.getY() + 7, 12, 8, 4);
            p.applyTransform (juce::AffineTransform::rotation (-0.7f, ic.getCentreX(), ic.getCentreY()));
            g.strokePath (p, juce::PathStrokeType (1.6f));
            g.setFont (zfc::font (17.0f, false, 0.04f)); g.drawText ("LINK", r.withTrimmedLeft (34), juce::Justification::centred);
        };
        linkB.setTooltip ("LINK encendido: el pitch sigue a la velocidad, como una cinta real.\nApagado: la afinacion se mantiene y la perilla PITCH la mueve aparte.");
        content.addAndMakeVisible (linkB);

        for (int i = 0; i < 4; ++i)
        {
            curveB[i].onClick = [this, i] { proc.setParam ("curve", (float) i); proc.rebuildTable(); wave.repaint(); };
            curveB[i].draw = [this, i] (juce::Graphics& g, W2 r, bool h, bool)
            {
                const bool on = proc.idx ("curve") == i; tsui::button (g, r, h, on);
                auto a = r.reduced (12, 8); juce::Path p;
                for (int k = 0; k <= 24; ++k)
                {
                    const float x = (float) k / 24.0f;
                    float y = i == 0 ? 1.0f - ts::shapeCurve (ts::cSmooth, x) : ts::shapeCurve (i == 1 ? ts::cLinear : (i == 2 ? ts::cMech : ts::cS), x);
                    if (i == 2) y = x * x;
                    const juce::Point<float> pt (a.getX() + x * a.getWidth(), a.getBottom() - y * a.getHeight());
                    if (k == 0) p.startNewSubPath (pt); else p.lineTo (pt);
                }
                g.setColour (on ? tsui::glow : tsui::text.withAlpha (0.85f)); g.strokePath (p, juce::PathStrokeType (on ? 2.2f : 1.6f));
            };
            content.addAndMakeVisible (curveB[i]);
        }
        curveB[0].setTooltip ("Smooth: frenado suave de cinta"); curveB[1].setTooltip ("Linear"); curveB[2].setTooltip ("Exponential"); curveB[3].setTooltip ("S-Curve");
        const char* dirs[] = { "Forward", "Backward", "Ping-Pong" };
        for (int i = 0; i < 3; ++i)
        {
            dirB[i].onClick = [this, i] { proc.setParam ("dir", (float) i); };
            dirB[i].draw = [this, i] (juce::Graphics& g, W2 r, bool h, bool)
            {
                const bool on = proc.idx ("dir") == i; tsui::button (g, r, h, on);
                g.setColour (on ? tsui::glow : tsui::text);
                const float cy = r.getCentreY(), x0 = r.getCentreX() - 13, x1 = r.getCentreX() + 13;
                g.drawLine (x0, cy, x1, cy, 1.8f);
                auto head = [&] (float x, float d) { juce::Path p; p.startNewSubPath (x - d * 7, cy - 6); p.lineTo (x, cy); p.lineTo (x - d * 7, cy + 6); g.strokePath (p, juce::PathStrokeType (1.8f)); };
                if (i == 0 || i == 2) head (x1, 1); if (i == 1 || i == 2) head (x0, -1);
            };
            dirB[i].setTooltip (juce::String ("Direccion de la rampa: ") + dirs[i]);
            content.addAndMakeVisible (dirB[i]);
        }

        // preset / iconos
        auto iconBtn = [this] (hk::Btn& b, std::function<void (juce::Graphics&, W2)> ic, std::function<void()> click)
        {
            b.onClick = std::move (click);
            b.draw = [ic] (juce::Graphics& g, W2 r, bool h, bool) { tsui::button (g, r, h, false); g.setColour (tsui::text); ic (g, r.reduced (13)); };
            content.addAndMakeVisible (b);
        };
        iconBtn (prevB, [] (juce::Graphics& g, W2 r) { hk::icon::chevron (g, r.reduced (2), false); }, [this] { step (-1); });
        iconBtn (nextB, [] (juce::Graphics& g, W2 r) { hk::icon::chevron (g, r.reduced (2), true); }, [this] { step (1); });
        iconBtn (saveB, [] (juce::Graphics& g, W2 r) { hk::icon::save (g, r); }, [this] { savePreset(); });
        favB.onClick = [this] { toggleFav(); };
        favB.draw = [this] (juce::Graphics& g, W2 r, bool h, bool) { tsui::button (g, r, h, false); g.setColour (tsui::text); hk::icon::star (g, r.reduced (12), isFav()); };
        content.addAndMakeVisible (favB);
        iconBtn (gearB, [] (juce::Graphics& g, W2 r) { hk::icon::gear (g, r); }, [this] { settingsMenu(); });
        presetB.onClick = [this] { presetMenu(); };
        presetB.draw = [this] (juce::Graphics& g, W2 r, bool h, bool) { g.setColour (tsui::text); g.setFont (zfc::font (19.0f)); g.drawText (proc.currentName, r, juce::Justification::centred); juce::ignoreUnused (h); };
        content.addAndMakeVisible (presetB);
        saveB.setTooltip ("Guardar preset"); favB.setTooltip ("Favorito"); gearB.setTooltip ("Ajustes avanzados, MIDI y renders");

        // controles de la herramienta de curva y render
        auto smallBtn = [this] (hk::Btn& b, juce::String label, std::function<void()> click, std::function<bool()> isOn = nullptr)
        {
            b.onClick = std::move (click);
            b.draw = [label, isOn] (juce::Graphics& g, W2 r, bool h, bool) { const bool on = isOn && isOn(); tsui::button (g, r, h, on); g.setColour (on ? tsui::glow : tsui::dim.brighter (0.4f)); g.setFont (zfc::font (13.5f, false, 0.05f)); g.drawText (label, r, juce::Justification::centred); };
            content.addAndMakeVisible (b);
        };
        smallBtn (shapeB, "CURVA", [this] { shapeMenu(); }, [this] { return proc.idx ("curve") >= 4; });
        smallBtn (drawB, "DRAW", [this] { wave.drawMode = ! wave.drawMode; drawB.repaint(); }, [this] { return wave.drawMode; });
        smallBtn (invB, "INVERTIR", [this] { wave.invert(); });
        smallBtn (resetB, "RESET", [this] { wave.resetPoints(); });
        renderB.onClick = [this] { auto f = proc.writeRender(); if (f.existsAsFile()) f.revealToUser(); };
        renderB.makeFile = [this] { return proc.writeRender(); };
        renderB.draw = [this] (juce::Graphics& g, W2 r, bool h, bool) { const bool ok = proc.renderReady.load(); tsui::button (g, r, h, false); g.setColour (ok ? tsui::glow : tsui::dim); g.setFont (zfc::font (13.5f, false, 0.05f)); g.drawText ("RENDER WAV", r.withTrimmedLeft (18), juce::Justification::centred); hk::icon::download (g, W2 (r.getX() + 8, r.getCentreY() - 8, 16, 16), 1.6f); };
        renderB.setTooltip ("Ultimo efecto grabado: arrastralo a tu DAW como WAV o hace clic para abrir la carpeta");
        drawB.setTooltip ("Dibujar la curva a mano alzada"); invB.setTooltip ("Invertir la curva"); resetB.setTooltip ("Volver a una curva simple");
        shapeB.setTooltip ("Mas formas: Mechanical y Custom");
        content.addAndMakeVisible (renderB);

        // boton de disparo (la placa TAPE STOP ENGINE)
        content.addAndMakeVisible (engine);
        engine.onDown = [this] { proc.uiTrigger = true; };
        engine.onUp = [this] { proc.uiRelease = true; };
        engine.setTooltip ("Clic: dispara el efecto. Si ONE SHOT esta apagado, mantene apretado.\nMIDI: cualquier nota lo dispara; C3, C#3, D3 y D#3 eligen SLOW DOWN, REVERSE, PITCH RAMP y STOP.");

        content.addAndMakeVisible (wave);
        for (juce::Component* c : { (juce::Component*) &shapeB, (juce::Component*) &drawB, (juce::Component*) &invB, (juce::Component*) &resetB, (juce::Component*) &renderB }) c->toFront (false);
        buildAdvanced();
        tooltip = std::make_unique<juce::TooltipWindow> (this, 500);
        finishSetup();
        startTimerHz (40);
    }
    ~TapeStopEditor() override { setLookAndFeel (nullptr); }

    // ------------------------------------------------------------------ disparo
    struct EngineButton : public juce::Component, public juce::SettableTooltipClient
    {
        std::function<void()> onDown, onUp; bool lit = false;
        void mouseDown (const juce::MouseEvent&) override { if (onDown) onDown(); repaint(); }
        void mouseUp (const juce::MouseEvent&) override { if (onUp) onUp(); repaint(); }
        void mouseEnter (const juce::MouseEvent&) override { repaint(); }
        void mouseExit (const juce::MouseEvent&) override { repaint(); }
        void paint (juce::Graphics& g) override
        {
            auto r = getLocalBounds().toFloat().reduced (2);
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xff5a5550), r.getX(), r.getY(), juce::Colour (0xff1d1b19), r.getX(), r.getBottom(), false));
            g.fillRoundedRectangle (r, 5);
            auto in = r.reduced (34, 7);
            g.setColour (juce::Colour (0xff0d0c0b)); g.fillRoundedRectangle (in, 3);
            if (lit) { g.setColour (tsui::glow.withAlpha (0.18f)); g.fillRoundedRectangle (in, 3); }
            g.setColour (lit ? tsui::glow : juce::Colour (0xffb8b0a6).withAlpha (isMouseOver() ? 1.0f : 0.85f));
            g.setFont (zfc::serif (17.0f, false, 0.22f)); g.drawText ("TAPE STOP ENGINE", in, juce::Justification::centred);
            for (float x : { r.getX() + 16, r.getRight() - 16 }) tsui::screw (g, x, r.getCentreY());
            // led
            g.setColour (lit ? juce::Colour (0xffff6a3d) : juce::Colour (0xff3a1a12)); g.fillEllipse (in.getRight() - 14, in.getCentreY() - 4, 8, 8);
        }
    };

    // ------------------------------------------------------------------ forma de onda + curva editable
    struct Wave : public juce::Component
    {
        TapeStopProcessor& p; TapeStopEditor& ed; bool drawMode = false; int dragIdx = -1; float lastDrawX = -1;
        Wave (TapeStopProcessor& pr, TapeStopEditor& e) : p (pr), ed (e) {}
        W2 area() const { return getLocalBounds().toFloat().reduced (22, 18); }
        juce::Point<float> toScreen (ts::Pt q) const { auto a = area(); return { a.getX() + q.x * a.getWidth(), a.getY() + q.y * a.getHeight() }; }
        ts::Pt fromScreen (juce::Point<float> s) const { auto a = area(); return { juce::jlimit (0.0f, 1.0f, (s.x - a.getX()) / a.getWidth()), juce::jlimit (0.0f, 1.0f, (s.y - a.getY()) / a.getHeight()) }; }
        void toCustom()
        {
            if (p.idx ("curve") == ts::cCustom) return;
            std::vector<ts::Pt> pts;
            for (int i = 0; i <= 6; ++i) { const float x = (float) i / 6.0f; pts.push_back ({ x, p.curveAt (x) }); }
            p.setParam ("curve", (float) ts::cCustom);
            p.setPoints (pts);
        }
        void invert() { toCustom(); auto pts = p.points; for (auto& q : pts) q.y = 1.0f - q.y; p.setPoints (pts); repaint(); }
        void resetPoints() { p.setParam ("curve", (float) ts::cCustom); p.setPoints ({ { 0, 0 }, { 0.5f, 0.5f }, { 1, 1 } }); repaint(); ed.repaintButtons(); }
        int hit (juce::Point<float> s) const
        {
            if (p.idx ("curve") != ts::cCustom) return -1;
            for (int i = 0; i < (int) p.points.size(); ++i) if (toScreen (p.points[(size_t) i]).getDistanceFrom (s) < 12) return i;
            return -1;
        }
        void mouseDown (const juce::MouseEvent& e) override
        {
            if (e.mods.isPopupMenu())
            {
                const int i = hit (e.position);
                if (i > 0 && i < (int) p.points.size() - 1) { auto pts = p.points; pts.erase (pts.begin() + i); p.setPoints (pts); repaint(); }
                return;
            }
            if (drawMode) { toCustom(); lastDrawX = -1; mouseDrag (e); return; }
            dragIdx = hit (e.position);
            if (dragIdx < 0)
            {
                // agarrar la curva en cualquier punto la vuelve editable
                toCustom();
                auto q = fromScreen (e.position);
                if (std::abs (toScreen ({ q.x, p.curveAt (q.x) }).y - e.position.y) < 18 || e.getNumberOfClicks() > 1)
                {
                    auto pts = p.points; pts.push_back (q); p.setPoints (pts);
                    dragIdx = hit (e.position);
                }
            }
            ed.repaintButtons(); repaint();
        }
        void mouseDrag (const juce::MouseEvent& e) override
        {
            auto q = fromScreen (e.position);
            if (drawMode)
            {
                auto pts = p.points;
                // reemplaza los puntos en el tramo recorrido
                const float x0 = lastDrawX < 0 ? q.x : juce::jmin (lastDrawX, q.x), x1 = lastDrawX < 0 ? q.x : juce::jmax (lastDrawX, q.x);
                pts.erase (std::remove_if (pts.begin(), pts.end(), [&] (const ts::Pt& a) { return a.x > 0.0f && a.x < 1.0f && a.x >= x0 - 0.015f && a.x <= x1 + 0.015f; }), pts.end());
                if (q.x <= 0.0f) pts.front().y = q.y; else if (q.x >= 1.0f) pts.back().y = q.y; else pts.push_back (q);
                if (pts.size() > 64) return;
                p.setPoints (pts); lastDrawX = q.x; repaint(); return;
            }
            if (dragIdx < 0) return;
            auto pts = p.points;
            const bool first = dragIdx == 0, last = dragIdx == (int) pts.size() - 1;
            if (first) q.x = 0; else if (last) q.x = 1;
            else q.x = juce::jlimit (pts[(size_t) dragIdx - 1].x + 0.005f, pts[(size_t) dragIdx + 1].x - 0.005f, q.x);
            pts[(size_t) dragIdx] = q; p.points = pts; p.setPoints (pts); repaint();
        }
        void mouseUp (const juce::MouseEvent&) override { dragIdx = -1; lastDrawX = -1; }
        void paint (juce::Graphics& g) override
        {
            auto b = getLocalBounds().toFloat();
            g.setColour (juce::Colour (0xff070707)); g.fillRoundedRectangle (b, 6);
            g.setColour (juce::Colour (0xff35312c)); g.drawRoundedRectangle (b.reduced (0.5f), 6, 1.2f);
            auto a = area();
            // grilla tenue
            g.setColour (juce::Colours::white.withAlpha (0.035f));
            for (int i = 1; i < 8; ++i) g.drawVerticalLine ((int) (a.getX() + a.getWidth() * i / 8.0f), a.getY(), a.getBottom());
            // forma de onda de la entrada reciente
            const int N = TapeStopProcessor::ovSize, pos = p.ovPos.load();
            const float cy = a.getCentreY(), hh = a.getHeight() * 0.42f;
            g.setColour (juce::Colour (0xff9b948b).withAlpha (0.8f));
            const int cols = (int) a.getWidth();
            for (int x = 0; x < cols; ++x)
            {
                const int i0 = (int) ((float) x / cols * N), i1 = juce::jmax (i0 + 1, (int) ((float) (x + 1) / cols * N));
                float m = 0; for (int i = i0; i < i1; ++i) m = juce::jmax (m, p.overview[(size_t) ((pos + i) % N)].load (std::memory_order_relaxed));
                const float h = juce::jmin (1.0f, std::pow (m, 0.7f)) * hh;
                if (h > 0.4f) g.drawVerticalLine ((int) a.getX() + x, cy - h, cy + h);
            }
            // curva
            juce::Path c;
            for (int i = 0; i <= 200; ++i) { const float x = (float) i / 200.0f; auto s = toScreen ({ x, p.curveAt (x) }); if (i == 0) c.startNewSubPath (s); else c.lineTo (s); }
            g.setColour (tsui::glow.withAlpha (0.15f)); g.strokePath (c, juce::PathStrokeType (6.0f));
            g.setColour (tsui::glow.withAlpha (0.95f)); g.strokePath (c, juce::PathStrokeType (2.0f));
            if (p.idx ("curve") == ts::cCustom)
                for (auto& q : p.points) { auto s = toScreen (q); g.setColour (juce::Colour (0xff0b0a09)); g.fillEllipse (s.x - 7, s.y - 7, 14, 14); g.setColour (tsui::glow); g.drawEllipse (s.x - 7, s.y - 7, 14, 14, 2.0f); }
            else for (float x : { 0.0f, 1.0f }) { auto s = toScreen ({ x, p.curveAt (x) }); g.setColour (juce::Colour (0xff0b0a09)); g.fillEllipse (s.x - 7, s.y - 7, 14, 14); g.setColour (tsui::glow); g.drawEllipse (s.x - 7, s.y - 7, 14, 14, 2.0f); }
            // cabezal del efecto
            if (p.active.load())
            {
                const float x = a.getX() + p.progress.load() * a.getWidth();
                g.setColour (juce::Colour (0xffff6a3d).withAlpha (0.8f)); g.drawLine (x, a.getY() - 6, x, a.getBottom() + 6, 1.6f);
            }
            // escala
            const int mode = p.idx ("mode");
            g.setColour (tsui::dim); g.setFont (zfc::font (13.0f));
            juce::String top, bot;
            if (mode == ts::kPitch) { top = juce::String (p.val ("startpitch"), 1) + " st"; bot = juce::String (p.val ("pitch"), 1) + " st"; }
            else { top = juce::String (p.val ("startspd"), 2) + "x"; bot = juce::String (mode == ts::kStop ? 0.0f : p.val ("speed"), 2) + "x"; }
            g.drawText (top, W2 (b.getRight() - 90, a.getY() - 16, 80, 14), juce::Justification::centredRight);
            g.drawText (bot, W2 (b.getRight() - 90, a.getBottom() + 1, 80, 14), juce::Justification::centredRight);
            if (p.idx ("curve") == ts::cCustom)
            {
                g.setColour (tsui::dim.withAlpha (0.7f));
                g.drawText ("doble clic agrega punto  |  clic derecho borra  |  arrastra para mover", W2 (a.getX() + 14, b.getBottom() - 17, 520, 14), juce::Justification::centredLeft);
            }
        }
    };

    // ------------------------------------------------------------------ panel avanzado (lo que pide el prompt y la imagen no muestra)
    struct Advanced : public juce::Component
    {
        TapeStopEditor& ed;
        explicit Advanced (TapeStopEditor& e) : ed (e) {}
        void paint (juce::Graphics& g) override
        {
            auto r = getLocalBounds().toFloat();
            g.setColour (juce::Colour (0xff0b0a09)); g.fillRoundedRectangle (r, 8);
            g.setColour (tsui::glow.withAlpha (0.5f)); g.drawRoundedRectangle (r.reduced (1), 8, 1.4f);
            tsui::label (g, "AJUSTES AVANZADOS", W2 (r.getX(), r.getY() + 8, r.getWidth(), 28), 21.0f);
            g.setColour (tsui::dim); g.setFont (zfc::font (14.0f));
            g.drawText ("ONE SHOT", W2 (30, 232, 120, 18), juce::Justification::centredLeft);
            g.drawText ("MIDI TRIGGER", W2 (30, 270, 120, 18), juce::Justification::centredLeft);
            g.drawText ("PITCH", W2 (250, 232, 80, 18), juce::Justification::centredLeft);
            g.drawText ("RETORNO", W2 (250, 270, 80, 18), juce::Justification::centredLeft);
        }
    };
    void buildAdvanced()
    {
        auto& st = proc.apvts;
        advanced = std::make_unique<Advanced> (*this);
        content.addChildComponent (*advanced);
        const std::pair<const char*, const char*> ks[] = { { "startspd", "START SPEED" }, { "startpitch", "START PITCH" }, { "hold", "HOLD" }, { "input", "INPUT" } };
        for (auto& [id, lab] : ks) { auto* k = advKnobs.add (new hk::Knob (st, id, pal, lab)); k->labelH = 14; advanced->addAndMakeVisible (k); }
        advKnobs[1]->slider.getProperties().set ("bipolar", true);
        advKnobs[3]->slider.getProperties().set ("bipolar", true);
        oneshotS = std::make_unique<hk::Switch> (st, "oneshot", pal); advanced->addAndMakeVisible (*oneshotS);
        midiS = std::make_unique<hk::Switch> (st, "midi", pal); advanced->addAndMakeVisible (*midiS);
        auto seg = [this] (hk::Btn& b, const char* id, int v, juce::String label)
        {
            b.onClick = [this, id, v] { proc.setParam (id, (float) v); advanced->repaint(); };
            b.draw = [this, id, v, label] (juce::Graphics& g, W2 r, bool h, bool) { const bool on = proc.idx (id) == v; tsui::button (g, r, h, on); g.setColour (on ? tsui::glow : tsui::text); g.setFont (zfc::font (13.5f)); g.drawText (label, r, juce::Justification::centred); };
            advanced->addAndMakeVisible (b);
        };
        seg (pmB[0], "pitchmode", 0, "TAPE"); seg (pmB[1], "pitchmode", 1, "DIGITAL");
        seg (relB[0], "release", 0, "SALTO"); seg (relB[1], "release", 1, "SPIN UP");
        pmB[0].setTooltip ("Pitch ramp como cinta (cambia la velocidad)"); pmB[1].setTooltip ("Pitch ramp digital (mantiene el tiempo)");
        relB[0].setTooltip ("Al terminar vuelve al audio en vivo con un cruce"); relB[1].setTooltip ("Al terminar la cinta vuelve a acelerar");
        closeAdvB.onClick = [this] { advanced->setVisible (false); };
        closeAdvB.draw = [] (juce::Graphics& g, W2 r, bool h, bool) { tsui::button (g, r, h, false); g.setColour (tsui::text); g.setFont (zfc::font (14.0f)); g.drawText ("CERRAR", r, juce::Justification::centred); };
        advanced->addAndMakeVisible (closeAdvB);
        advanced->setBounds (406, 125, 631, 337);
        for (int i = 0; i < 4; ++i) advKnobs[i]->setBounds (30 + i * 148, 50, 128, 150);
        oneshotS->setBounds (160, 228, 52, 26); midiS->setBounds (160, 266, 52, 26);
        pmB[0].setBounds (340, 224, 120, 34); pmB[1].setBounds (466, 224, 130, 34);
        relB[0].setBounds (340, 262, 120, 34); relB[1].setBounds (466, 262, 130, 34);
        closeAdvB.setBounds (250, 300, 130, 30);
    }

    // ------------------------------------------------------------------ layout
    void layoutContent() override
    {
        presetB.setBounds (1086, 40, 244, 40); prevB.setBounds (1042, 38, 44, 44); nextB.setBounds (1330, 38, 44, 44);
        saveB.setBounds (1398, 36, 46, 46); favB.setBounds (1460, 36, 46, 46); gearB.setBounds (1520, 36, 46, 46);
        const int my[] = { 179, 237, 296, 354 };
        for (int i = 0; i < 4; ++i) modeB[i].setBounds (90, my[i], 238, 45);
        rampK->setBounds (115, 490, 128, 128); syncK->setBounds (115, 490, 128, 128);
        speedK->setBounds (1106, 186, 146, 160); pitchK->setBounds (1371, 186, 146, 160);
        syncB.setBounds (1090, 412, 145, 42); freeB.setBounds (1244, 412, 125, 42); linkB.setBounds (1414, 412, 121, 42);
        engine.setBounds (556, 424, 325, 40);
        wave.setBounds (332, 487, 1205, 148);
        shapeB.setBounds (1092, 491, 70, 24); drawB.setBounds (1166, 491, 62, 24); invB.setBounds (1232, 491, 84, 24); resetB.setBounds (1320, 491, 62, 24); renderB.setBounds (1386, 491, 140, 24);
        for (int i = 0; i < 4; ++i) curveB[i].setBounds (170 + i * 75, 701, 66, 40);
        for (int i = 0; i < 3; ++i) dirB[i].setBounds (662 + i * 74, 701, 67, 40);
        mixK->setBounds (1048, 670, 86, 92); outK->setBounds (1389, 670, 86, 92);
        mixK->maxKnob = 76; outK->maxKnob = 76; rampK->maxKnob = 116; syncK->maxKnob = 116; speedK->maxKnob = 132; pitchK->maxKnob = 132;
        for (auto* k : { rampK.get(), syncK.get(), mixK.get(), outK.get(), speedK.get(), pitchK.get() }) k->resized();
        updateVisibility();
    }
    void updateVisibility()
    {
        const bool sync = proc.on ("sync");
        rampK->setVisible (! sync); syncK->setVisible (sync);
    }
    void repaintButtons() { for (auto* c : content.getChildren()) if (dynamic_cast<hk::Btn*> (c) != nullptr) c->repaint(); }

    // ------------------------------------------------------------------ dibujo
    void paintContent (juce::Graphics& g) override
    {
        g.fillAll (tsui::bg);
        // textura de metal cepillado
        juce::Random rnd (7);
        for (int y = 0; y < 800; y += 2) { g.setColour (juce::Colours::white.withAlpha (0.006f + rnd.nextFloat() * 0.01f)); g.drawHorizontalLine (y, 0, 1600); }
        g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.05f), 800, 0, juce::Colours::transparentBlack, 800, 420, true)); g.fillRect (0, 0, 1600, 420);
        g.setColour (juce::Colour (0xff2c2925)); g.drawRect (W2 (4, 4, 1592, 792), 2.0f);
        for (auto pt : { juce::Point<float> (32, 18), { 1568, 18 }, { 32, 140 }, { 1568, 140 }, { 32, 762 }, { 1568, 762 }, { 32, 655 }, { 1568, 655 } }) tsui::screw (g, pt.x, pt.y);

        // cabecera
        g.setColour (tsui::text); g.setFont (zfc::serif (64.0f, true).italicised()); g.drawText ("ZF", W2 (88, 8, 190, 64), juce::Justification::centred);
        g.setFont (zfc::serif (19.0f, false, 0.18f)); g.drawText ("AUDIO LABS", W2 (88, 66, 190, 24), juce::Justification::centred);
        g.setColour (tsui::line); g.drawVerticalLine (278, 22, 92);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xffd8d1c7), 0, 10, juce::Colour (0xff8c857c), 0, 76, false));
        g.setFont (zfc::serif (66.0f, true, 0.06f).italicised()); g.drawText ("ZF TAPE STOP", W2 (390, 4, 700, 70), juce::Justification::centred);
        g.setColour (tsui::text.withAlpha (0.85f)); g.setFont (zfc::serif (18.0f, false, 0.32f));
        g.drawText (juce::CharPointer_UTF8 ("SPEED  \xc2\xb7  REVERSE  \xc2\xb7  PITCH  \xc2\xb7  RAMP"), W2 (390, 72, 700, 24), juce::Justification::centred);
        tsui::metalPanel (g, W2 (1038, 36, 340, 48), 6);
        g.setColour (juce::Colour (0xff2c2925)); g.drawHorizontalLine (115, 18, 1582);

        // MODE
        tsui::label (g, "MODE", W2 (90, 134, 238, 34), 24.0f);
        g.setColour (tsui::line); g.drawHorizontalLine (428, 60, 352); g.drawVerticalLine (378, 135, 640);
        // RAMP
        tsui::label (g, "RAMP", W2 (90, 445, 178, 32), 24.0f);
        const juce::Point<float> rc (179, 548);
        tsui::ticks (g, rc, 62, 72, 15);
        g.setColour (tsui::text.withAlpha (0.85f)); g.setFont (zfc::font (15.0f));
        const bool sync = proc.on ("sync");
        g.drawText (sync ? "1/16" : "0 ms", W2 (80, 607, 70, 18), juce::Justification::centred);
        g.drawText (sync ? "4 BARS" : "5000 ms", W2 (225, 607, 90, 18), juce::Justification::centred);
        g.setFont (zfc::font (18.0f));
        g.drawText (sync ? proc.apvts.getParameter ("rampsync")->getCurrentValueAsText() : juce::String (juce::roundToInt (proc.val ("ramp"))) + " ms", W2 (110, 630, 140, 22), juce::Justification::centred);

        // ventana de cinta
        tsui::metalPanel (g, W2 (406, 125, 631, 337), 6);
        drawDeck (g, W2 (410, 129, 623, 329));

        // SPEED / PITCH
        tsui::label (g, "SPEED", W2 (1106, 134, 146, 32), 24.0f);
        tsui::label (g, "PITCH", W2 (1371, 134, 146, 32), 24.0f);
        g.setColour (tsui::line); g.drawVerticalLine (1316, 145, 380); g.drawVerticalLine (1392, 416, 450); g.drawVerticalLine (1056, 130, 465);
        tsui::ticks (g, { 1179, 266 }, 70, 82, 15); tsui::ticks (g, { 1444, 266 }, 70, 82, 15);
        g.setColour (tsui::text.withAlpha (0.9f)); g.setFont (zfc::font (18.0f));
        const int mode = proc.idx ("mode");
        g.drawText (mode == ts::kStop ? "0.00x" : juce::String (proc.val ("speed"), 2) + "x", W2 (1106, 358, 146, 24), juce::Justification::centred);
        g.drawText (juce::String (proc.val ("pitch"), 2) + " st", W2 (1371, 358, 146, 24), juce::Justification::centred);
        if (mode == ts::kPitch) { g.setColour (tsui::dim); g.setFont (zfc::font (12.0f)); g.drawText ("(sin uso en PITCH RAMP)", W2 (1106, 378, 146, 16), juce::Justification::centred); }
        else if (proc.on ("link")) { g.setColour (tsui::dim); g.setFont (zfc::font (12.0f)); g.drawText ("(LINK: sigue a SPEED)", W2 (1371, 378, 146, 16), juce::Justification::centred); }

        // fila de abajo
        g.setColour (juce::Colour (0xff2c2925)); g.drawHorizontalLine (660, 18, 1582);
        for (int x : { 509, 921, 1245 }) g.drawVerticalLine (x, 680, 770);
        g.setColour (tsui::text); g.setFont (zfc::font (18.0f, false, 0.06f));
        g.drawText ("CURVE", W2 (66, 708, 90, 26), juce::Justification::centredRight);
        g.drawText ("DIRECTION", W2 (540, 708, 112, 26), juce::Justification::centredRight);
        g.drawText ("MIX", W2 (960, 703, 80, 26), juce::Justification::centredRight);
        g.drawText ("OUTPUT", W2 (1280, 703, 104, 26), juce::Justification::centredRight);
        tsui::ticks (g, { 1091, 711 }, 40, 47, 11); tsui::ticks (g, { 1432, 711 }, 40, 47, 11);
        g.setFont (zfc::font (15.0f)); g.setColour (tsui::text.withAlpha (0.85f));
        g.drawText ("0 %", W2 (1004, 745, 60, 18), juce::Justification::centred); g.drawText ("100 %", W2 (1128, 745, 70, 18), juce::Justification::centred);
        g.drawText (juce::CharPointer_UTF8 ("-\xe2\x88\x9e"), W2 (1346, 745, 60, 18), juce::Justification::centred); g.drawText ("+12 dB", W2 (1466, 745, 70, 18), juce::Justification::centred);
        g.setColour (tsui::glow.withAlpha (0.8f)); g.setFont (zfc::font (13.0f));
        g.drawText (proc.apvts.getParameter ("mix")->getCurrentValueAsText(), W2 (1050, 762, 82, 16), juce::Justification::centred);
        g.drawText (proc.apvts.getParameter ("output")->getCurrentValueAsText(), W2 (1391, 762, 82, 16), juce::Justification::centred);
    }

    void drawReel (juce::Graphics& g, juce::Point<float> c, float r, float angle, float tapeR)
    {
        // cinta enrollada
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff2a241f), c.x, c.y, juce::Colour (0xff120f0d), c.x + tapeR, c.y, true));
        g.fillEllipse (c.x - tapeR, c.y - tapeR, tapeR * 2, tapeR * 2);
        // disco de metal con tres ventanas
        juce::Path disc; disc.addEllipse (c.x - r, c.y - r, r * 2, r * 2);
        for (int k = 0; k < 3; ++k)
        {
            juce::Path w; const float a0 = angle + k * juce::MathConstants<float>::twoPi / 3.0f;
            w.addCentredArc (c.x, c.y, r * 0.80f, r * 0.80f, 0, a0 - 0.62f, a0 + 0.62f, true);
            w.addCentredArc (c.x, c.y, r * 0.36f, r * 0.36f, 0, a0 + 0.95f, a0 - 0.95f, false);
            w.closeSubPath();
            disc.addPath (w);
        }
        disc.setUsingNonZeroWinding (false);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff8d8780), c.x - r, c.y - r, juce::Colour (0xff2b2825), c.x + r, c.y + r, false));
        g.fillPath (disc);
        // brillo cepillado concentrico
        for (float rr = r * 0.4f; rr < r; rr += 5.0f) { g.setColour (juce::Colours::white.withAlpha (0.025f)); g.drawEllipse (c.x - rr, c.y - rr, rr * 2, rr * 2, 1.0f); }
        g.setColour (juce::Colours::black.withAlpha (0.7f)); g.strokePath (disc, juce::PathStrokeType (1.4f));
        g.setColour (juce::Colour (0xffb5aea5).withAlpha (0.5f)); g.drawEllipse (c.x - r + 2, c.y - r + 2, r * 2 - 4, r * 2 - 4, 1.2f);
        // centro
        const float h = r * 0.27f;
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff5e5953), c.x - h, c.y - h, juce::Colour (0xff141210), c.x + h, c.y + h, false));
        g.fillEllipse (c.x - h, c.y - h, h * 2, h * 2);
        g.setColour (juce::Colour (0xff0b0a09)); g.fillEllipse (c.x - h * 0.35f, c.y - h * 0.35f, h * 0.7f, h * 0.7f);
        for (int k = 0; k < 3; ++k)
        {
            const float a = angle + 0.5f + k * juce::MathConstants<float>::twoPi / 3.0f;
            g.setColour (juce::Colour (0xff9a948c)); g.fillEllipse (c.x + h * 0.7f * std::sin (a) - 2.5f, c.y - h * 0.7f * std::cos (a) - 2.5f, 5, 5);
        }
    }
    void drawDeck (juce::Graphics& g, W2 r)
    {
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff23201d), r.getCentreX(), r.getY(), juce::Colour (0xff0c0b0a), r.getCentreX(), r.getBottom(), false));
        g.fillRoundedRectangle (r, 4);
        const juce::Point<float> L (r.getX() + 149, r.getY() + 130), R (r.getX() + 424, r.getY() + 130);
        const float rr = 134.0f;
        // la cinta pasa de una bobina a la otra: el carrete izquierdo se vacia con el tiempo
        const float fill = 0.5f + 0.15f * std::sin (tapePhase * 0.002f);
        const float tl = rr * (0.48f + 0.4f * fill), tr = rr * (0.48f + 0.4f * (1.0f - fill));
        // camino de la cinta por los cabezales
        const float hy = r.getBottom() - 78;
        g.setColour (juce::Colour (0xff1a1512));
        juce::Path tape; tape.startNewSubPath (L.x - tl * 0.2f, L.y + tl * 0.98f); tape.lineTo (L.x + 70, hy + 14); tape.lineTo (R.x - 70, hy + 14); tape.lineTo (R.x + tr * 0.2f, R.y + tr * 0.98f);
        g.strokePath (tape, juce::PathStrokeType (4.0f));
        // bloque de cabezales
        auto hb = W2 (r.getCentreX() - 70, hy - 4, 140, 36);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff6c665f), hb.getX(), hb.getY(), juce::Colour (0xff22201d), hb.getX(), hb.getBottom(), false)); g.fillRoundedRectangle (hb, 3);
        for (int k = 0; k < 3; ++k) { g.setColour (juce::Colour (0xff0e0d0c)); g.fillRoundedRectangle (hb.getX() + 18 + k * 40, hb.getY() + 8, 22, 20, 2); }
        for (float x : { L.x + 70, R.x - 70 }) { g.setColour (juce::Colour (0xff77716a)); g.fillEllipse (x - 9, hy + 5, 18, 18); g.setColour (juce::Colour (0xff1a1816)); g.fillEllipse (x - 3, hy + 11, 6, 6); }
        drawReel (g, L, rr, reelAngle, tl);
        drawReel (g, R, rr, reelAngle * (tl / juce::jmax (1.0f, tr)), tr);
        // tornillos y pequena perilla central
        tsui::screw (g, r.getCentreX(), r.getY() + 108);
        for (auto pt : { juce::Point<float> (r.getX() + 22, r.getBottom() - 28), { r.getRight() - 22, r.getBottom() - 28 } }) tsui::screw (g, pt.x, pt.y);
        // velocidad actual
        const float rate = proc.rateNow.load();
        g.setColour (proc.active.load() ? tsui::glow : tsui::dim); g.setFont (zfc::font (14.0f));
        g.drawText (proc.idx ("mode") == ts::kPitch ? juce::String (proc.valueNow.load(), 1) + " st" : juce::String (rate, 2) + "x", W2 (r.getCentreX() - 50, r.getY() + 10, 100, 18), juce::Justification::centred);
    }

    void timerCallback() override
    {
        const float rate = proc.rateNow.load();
        const float target = proc.idx ("mode") == ts::kPitch && proc.active.load() ? 1.0f : rate;
        reelAngle += target * 0.10f; tapePhase += std::abs (target) * 25.0f;
        engine.lit = proc.active.load(); engine.repaint();
        content.repaint (410, 129, 623, 290);
        wave.repaint();
        const bool sync = proc.on ("sync");
        if (sync != lastSync) { lastSync = sync; updateVisibility(); content.repaint(); }
        const auto sig = juce::String (proc.idx ("mode")) + juce::String (proc.idx ("curve")) + juce::String (proc.idx ("dir")) + juce::String ((int) proc.on ("link")) + proc.currentName
                         + juce::String (proc.val ("speed"), 2) + juce::String (proc.val ("pitch"), 2) + juce::String (proc.val ("ramp"), 0) + juce::String (proc.val ("mix"), 0) + juce::String (proc.val ("output"), 1) + juce::String (proc.idx ("rampsync"));
        if (sig != lastSig)
        {
            if (proc.idx ("curve") != lastCurve) { lastCurve = proc.idx ("curve"); proc.rebuildTable(); }
            lastSig = sig; repaintButtons(); content.repaint();
        }
    }

    // ------------------------------------------------------------------ presets
    juce::File favFile() const { return proc.userDir().getChildFile ("favorites.txt"); }
    juce::StringArray favs() const { juce::StringArray s; s.addLines (favFile().loadFileAsString()); s.removeEmptyStrings(); return s; }
    bool isFav() const { return favs().contains (proc.currentName); }
    void toggleFav() { auto f = favs(); if (f.contains (proc.currentName)) f.removeString (proc.currentName); else f.add (proc.currentName); favFile().replaceWithText (f.joinIntoString ("\n")); favB.repaint(); }
    void applyPreset (int i) { proc.loadTsPreset (i); lastCurve = proc.idx ("curve"); repaintButtons(); content.repaint(); }
    void step (int d) { const int n = (int) proc.factory.size(); int c = proc.getCurrentProgram(); c = ((c + d) % n + n) % n; applyPreset (c); }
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
        if (! f.isEmpty()) { juce::PopupMenu fm; for (int i = 0; i < f.size(); ++i) fm.addItem (2000 + i, f[i]); m.addSubMenu ("Favorites", fm); }
        m.addSeparator(); m.addItem (3000, "Guardar preset...");
        m.showMenuAsync (juce::PopupMenu::Options().withParentComponent (this), [this, users, f] (int r)
        {
            if (r <= 0) return;
            if (r < 1000) applyPreset (r - 1);
            else if (r < 2000) loadUser (users[r - 1000]);
            else if (r < 3000)
            {
                for (int i = 0; i < (int) proc.factory.size(); ++i) if (proc.factory[(size_t) i].name == f[r - 2000]) { applyPreset (i); return; }
                loadUser (f[r - 2000]);
            }
            else savePreset();
        });
    }
    void loadUser (const juce::String& n) { if (proc.loadUser (n)) { proc.pointsFromState(); lastCurve = proc.idx ("curve"); repaintButtons(); content.repaint(); } }
    void savePreset()
    {
        auto* w = new juce::AlertWindow ("Guardar preset", "Nombre del preset (guarda tambien la curva):", juce::MessageBoxIconType::NoIcon);
        w->addTextEditor ("name", proc.currentName);
        w->addButton ("Guardar", 1, juce::KeyPress (juce::KeyPress::returnKey)); w->addButton ("Cancelar", 0);
        w->enterModalState (true, juce::ModalCallbackFunction::create ([this, w] (int r) { if (r == 1) { proc.saveUser (w->getTextEditorContents ("name")); content.repaint(); } }), true);
    }
    void shapeMenu()
    {
        juce::PopupMenu m; const int c = proc.idx ("curve");
        const char* n[] = { "Smooth", "Linear", "Exponential", "S-Curve", "Mechanical", "Custom (puntos)" };
        for (int i = 0; i < 6; ++i) m.addItem (1 + i, n[i], true, c == i);
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&shapeB), [this] (int r) { if (r > 0) { proc.setParam ("curve", (float) (r - 1)); proc.rebuildTable(); repaintButtons(); wave.repaint(); } });
    }
    void settingsMenu()
    {
        juce::PopupMenu m;
        m.addItem (1, "Ajustes avanzados (start speed, hold, one shot, MIDI...)");
        m.addItem (2, "Abrir carpeta de renders");
        m.addSeparator();
        m.addItem (3, "Disparar efecto");
        m.addItem (4, "Automatizable: parametro ENGAGE (subida = dispara)", false);
        m.addSectionHeader ("MIDI: cualquier nota dispara | C3 C#3 D3 D#3 = modos");
        m.showMenuAsync (juce::PopupMenu::Options().withParentComponent (this), [this] (int r)
        {
            if (r == 1) { advanced->setVisible (true); advanced->toFront (false); }
            else if (r == 2) { auto d = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("zerofive").getChildFile ("TAPE STOP Renders"); d.createDirectory(); d.revealToUser(); }
            else if (r == 3) { proc.uiTrigger = true; }
        });
    }

    TapeStopProcessor& proc;
    hk::Palette pal; hk::Look look;
    std::unique_ptr<hk::Knob> speedK, pitchK, rampK, syncK, mixK, outK;
    hk::Btn modeB[4], syncB, freeB, linkB, curveB[4], dirB[3], prevB, nextB, presetB, saveB, favB, gearB, shapeB, drawB, invB, resetB, pmB[2], relB[2], closeAdvB;
    hk::DragSource renderB;
    EngineButton engine;
    Wave wave;
    std::unique_ptr<Advanced> advanced;
    juce::OwnedArray<hk::Knob> advKnobs;
    std::unique_ptr<hk::Switch> oneshotS, midiS;
    std::unique_ptr<juce::TooltipWindow> tooltip;
    float reelAngle = 0, tapePhase = 0; bool lastSync = false; int lastCurve = -1; juce::String lastSig;
};
