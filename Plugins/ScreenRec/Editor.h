#pragma once
#include "Processor.h"
#include "HustleKit.h"
#include "ZFLook.h"

// =====================================================================================
//  ZF SCREEN RECORDER — interfaz (lienzo 1540 x 1000): negro mate, grafito, acero, blanco
//  y rojo profundo solo para grabar
// =====================================================================================
namespace zsr
{
    using R = juce::Rectangle<float>;
    inline const juce::Colour bg { 0xff0b0b0c }, panel { 0xff141416 }, panel2 { 0xff1a1a1d }, border { 0xff2c2c31 }, steel { 0xff60646b },
                              dim { 0xff8c8d94 }, text { 0xfff4f4f5 }, red { 0xffd2202b }, redHi { 0xffff3b45 }, green { 0xffd8dade };
    inline juce::Font F (float h, bool bold = false, float k = 0.0f) { return zfc::font (h, bold, k); }

    inline void box (juce::Graphics& g, R r, float rad = 10.0f, juce::Colour c = panel)
    {
        g.setColour (juce::Colours::black.withAlpha (0.55f)); g.fillRoundedRectangle (r.translated (0, 2).expanded (1), rad);
        g.setGradientFill (juce::ColourGradient (c.brighter (0.06f), r.getX(), r.getY(), c.darker (0.25f), r.getX(), r.getBottom(), false));
        g.fillRoundedRectangle (r, rad);
        g.setColour (border); g.drawRoundedRectangle (r.reduced (0.5f), rad, 1.0f);
    }
    inline void label (juce::Graphics& g, R r, const juce::String& t, float h = 15.0f, juce::Colour c = text, juce::Justification j = juce::Justification::centredLeft)
    {
        g.setColour (c); g.setFont (F (h, true, 0.12f)); g.drawText (t, r, j, true);
    }
    inline void pill (juce::Graphics& g, R r, bool on, bool hover, bool recRed = false)
    {
        g.setColour (on ? (recRed ? red.withAlpha (0.85f) : juce::Colour (0xff2e2f34)) : (hover ? juce::Colour (0xff1f2023) : juce::Colour (0xff141416)));
        g.fillRoundedRectangle (r, 7.0f);
        g.setColour (on ? (recRed ? redHi : juce::Colour (0xffbfc2c8)) : border.brighter (hover ? 0.4f : 0.0f));
        g.drawRoundedRectangle (r.reduced (0.5f), 7.0f, on ? 1.4f : 1.0f);
    }
    inline juce::String hms (double s)
    {
        const int t = juce::jmax (0, (int) s);
        return juce::String (t / 3600).paddedLeft ('0', 2) + ":" + juce::String ((t / 60) % 60).paddedLeft ('0', 2) + ":" + juce::String (t % 60).paddedLeft ('0', 2);
    }

    class Look : public juce::LookAndFeel_V4
    {
    public:
        Look()
        {
            setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff141416));
            setColour (juce::PopupMenu::textColourId, text);
            setColour (juce::PopupMenu::highlightedBackgroundColourId, juce::Colour (0xff34353a));
            setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
            setColour (juce::PopupMenu::headerTextColourId, dim);
            setColour (juce::ComboBox::textColourId, text);
            setColour (juce::TextEditor::backgroundColourId, juce::Colour (0xff101012));
            setColour (juce::TextEditor::textColourId, text);
            setColour (juce::TextEditor::outlineColourId, border);
            setColour (juce::TextEditor::focusedOutlineColourId, steel);
            setColour (juce::TooltipWindow::backgroundColourId, juce::Colour (0xff18181b));
            setColour (juce::TooltipWindow::textColourId, text);
            setColour (juce::TooltipWindow::outlineColourId, border);
            setColour (juce::AlertWindow::backgroundColourId, juce::Colour (0xff141416));
            setColour (juce::AlertWindow::textColourId, text);
            setColour (juce::TextButton::buttonColourId, juce::Colour (0xff222327));
            setColour (juce::TextButton::textColourOffId, text);
        }
        juce::Font getPopupMenuFont() override { return F (16.0f); }
        juce::Font getComboBoxFont (juce::ComboBox&) override { return F (17.0f); }
        void drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& b) override
        {
            R r (0, 0, (float) w, (float) h);
            g.setColour (juce::Colour (0xff101012)); g.fillRoundedRectangle (r.reduced (0.5f), 7.0f);
            g.setColour (b.isMouseOver() ? juce::Colour (0xff6b6e75) : juce::Colour (0xff3a3b41)); g.drawRoundedRectangle (r.reduced (0.75f), 7.0f, 1.3f);
            juce::Path p; const float cx = w - 20.0f, cy = h * 0.5f;
            p.startNewSubPath (cx - 5, cy - 2.5f); p.lineTo (cx, cy + 2.5f); p.lineTo (cx + 5, cy - 2.5f);
            g.setColour (text); g.strokePath (p, juce::PathStrokeType (1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
        void positionComboBoxText (juce::ComboBox& b, juce::Label& l) override { l.setBounds (12, 0, b.getWidth() - 36, b.getHeight()); l.setFont (getComboBoxFont (b)); }
        void drawPopupMenuBackground (juce::Graphics& g, int w, int h) override { g.fillAll (juce::Colour (0xff141416)); g.setColour (border); g.drawRect (0, 0, w, h, 1); }
        void drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float, float, juce::Slider::SliderStyle, juce::Slider&) override
        {
            const float cy = y + h * 0.5f;
            g.setColour (juce::Colour (0xff0d0d0f)); g.fillRoundedRectangle ((float) x, cy - 3, (float) w, 6, 3);
            g.setColour (juce::Colour (0xff8f939a)); g.fillRoundedRectangle ((float) x, cy - 3, pos - x, 6, 3);
            g.setColour (juce::Colours::black.withAlpha (0.5f)); g.fillEllipse (pos - 8, cy - 7, 16, 16);
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xffe8e9eb), pos, cy - 8, juce::Colour (0xff8a8d93), pos, cy + 8, false));
            g.fillEllipse (pos - 8, cy - 8, 16, 16);
        }
        void drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool hover, bool) override
        {
            // interruptor tipo hardware
            const bool on = b.getToggleState();
            R sw (2, (b.getHeight() - 22) * 0.5f, 44, 22);
            g.setColour (on ? juce::Colour (0xff4a4c52) : juce::Colour (0xff1a1a1d)); g.fillRoundedRectangle (sw, 11);
            g.setColour (hover ? juce::Colour (0xff70737a) : border); g.drawRoundedRectangle (sw.reduced (0.5f), 11, 1);
            const float kx = on ? sw.getRight() - 20 : sw.getX() + 2;
            g.setGradientFill (juce::ColourGradient (juce::Colours::white, kx, sw.getY(), juce::Colour (0xffa2a5ab), kx, sw.getBottom(), false));
            g.fillEllipse (kx, sw.getY() + 2, 18, 18);
            g.setColour (on ? text : dim); g.setFont (F (15.0f, true, 0.08f));
            g.drawText (b.getButtonText(), juce::Rectangle<int> (54, 0, b.getWidth() - 54, b.getHeight()), juce::Justification::centredLeft);
        }
    };

    // ------------------------------------------------------------------ medidor horizontal segmentado
    inline void meter (juce::Graphics& g, R r, float lin)
    {
        const int segs = 32; const float db = juce::Decibels::gainToDecibels (lin, -60.0f);
        const float lit = juce::jlimit (0.0f, 1.0f, (db + 60.0f) / 60.0f) * segs;
        const float w = r.getWidth() / segs;
        for (int i = 0; i < segs; ++i)
        {
            R s (r.getX() + i * w + 1, r.getY(), w - 2, r.getHeight());
            juce::Colour c = i < lit ? (i >= segs - 2 ? redHi : i >= segs - 6 ? juce::Colour (0xffd9dbe0) : juce::Colour (0xffb7bac0)) : juce::Colour (0xff26272b);
            g.setColour (c); g.fillRect (s);
        }
    }

    // ------------------------------------------------------------------ vista previa con region arrastrable
    class Preview : public juce::Component
    {
    public:
        juce::Image img; juce::Rectangle<int> desktop { 0, 0, 1920, 1080 };
        std::function<zfr::Settings()> getS; std::function<void (const zfr::Settings&)> setS;
        bool recording = false; bool engineMissing = false; juce::String flTitle;

        R imageArea() const
        {
            auto r = getLocalBounds().toFloat().reduced (8);
            const float ar = img.isValid() ? (float) img.getWidth() / (float) img.getHeight() : (float) desktop.getWidth() / (float) desktop.getHeight();
            if (r.getWidth() / r.getHeight() > ar) r = r.withSizeKeepingCentre (r.getHeight() * ar, r.getHeight());
            else r = r.withSizeKeepingCentre (r.getWidth(), r.getWidth() / ar);
            return r;
        }
        // escritorio (coordenadas de ffmpeg) <-> pantalla
        R toScreen (juce::Rectangle<int> d) const
        {
            auto a = imageArea(); const float sx = a.getWidth() / desktop.getWidth(), sy = a.getHeight() / desktop.getHeight();
            return { a.getX() + (d.getX() - desktop.getX()) * sx, a.getY() + (d.getY() - desktop.getY()) * sy, d.getWidth() * sx, d.getHeight() * sy };
        }
        juce::Rectangle<int> toDesktop (R s) const
        {
            auto a = imageArea(); const float sx = desktop.getWidth() / a.getWidth(), sy = desktop.getHeight() / a.getHeight();
            return { desktop.getX() + juce::roundToInt ((s.getX() - a.getX()) * sx), desktop.getY() + juce::roundToInt ((s.getY() - a.getY()) * sy),
                     juce::roundToInt (s.getWidth() * sx), juce::roundToInt (s.getHeight() * sy) };
        }
        void paint (juce::Graphics& g) override
        {
            auto r = getLocalBounds().toFloat();
            g.setColour (juce::Colour (0xff070708)); g.fillRoundedRectangle (r, 8);
            const auto s = getS();
            auto a = imageArea();
            if (img.isValid()) { g.setOpacity (0.82f); g.drawImage (img, a, juce::RectanglePlacement::stretchToFit); g.setOpacity (1.0f); }
            else
            {
                g.setColour (juce::Colour (0xff111113)); g.fillRect (a);
                g.setColour (dim); g.setFont (F (16.0f)); g.drawText (engineMissing ? "" : "Loading preview...", a, juce::Justification::centred);
            }
            // area que se graba
            R sel;
            if (s.capture == 2) sel = toScreen (s.region);
            else sel = a;
            // recorte por relacion de aspecto
            const float A = (float) zfr::Settings::aspectValue (s.aspect);
            R crop = sel;
            if (s.capture != 2)
            {
                if (sel.getWidth() / sel.getHeight() > A) crop = sel.withSizeKeepingCentre (sel.getHeight() * A, sel.getHeight()).withX (sel.getX() + (sel.getWidth() - sel.getHeight() * A) * s.cropX);
                else crop = sel.withSizeKeepingCentre (sel.getWidth(), sel.getWidth() / A);
            }
            juce::Path shade; shade.addRectangle (a); shade.addRectangle (crop); shade.setUsingNonZeroWinding (false);
            g.setColour (juce::Colours::black.withAlpha (0.55f)); g.fillPath (shade);
            g.setColour (recording ? redHi : juce::Colours::white); g.drawRect (crop, recording ? 2.5f : 2.0f);
            if (s.capture == 2 && ! recording)
            {
                for (auto p : handles (crop)) { g.setColour (juce::Colours::white); g.fillRect (R (10, 10).withCentre (p)); g.setColour (juce::Colours::black); g.drawRect (R (10, 10).withCentre (p), 1.0f); }
                // icono de mover
                auto c = crop.getCentre(); juce::Path m;
                for (int k = 0; k < 4; ++k) { const float ang = k * juce::MathConstants<float>::halfPi; juce::Path ar; ar.startNewSubPath (0, -6); ar.lineTo (0, -22); ar.startNewSubPath (-5, -17); ar.lineTo (0, -22); ar.lineTo (5, -17);
                                              ar.applyTransform (juce::AffineTransform::rotation (ang).translated (c)); m.addPath (ar); }
                g.setColour (juce::Colours::white); g.strokePath (m, juce::PathStrokeType (2.0f));
            }
            const auto o = s.outSize();
            juce::String info = juce::String (o.x) + " x " + juce::String (o.y);
            if (s.capture == 1) info = (flTitle.isNotEmpty() ? "FL Studio window  |  " : "FL Studio window (not found)  |  ") + info;
            if (s.capture == 0) info = "Screen " + juce::String (s.monitor + 1) + "  |  " + info;
            g.setFont (F (15.0f, true)); const float tw = juce::jmax (110.0f, (float) info.length() * 8.2f);
            R tag (r.getRight() - tw - 18, r.getBottom() - 38, tw + 8, 26);
            g.setColour (juce::Colours::black.withAlpha (0.7f)); g.fillRoundedRectangle (tag, 5);
            g.setColour (text); g.drawText (info, tag, juce::Justification::centred);
            if (recording) { g.setColour (redHi); g.fillEllipse (r.getX() + 20, r.getY() + 18, 12, 12); g.setFont (F (15.0f, true, 0.2f)); g.drawText ("REC", r.getX() + 38, r.getY() + 12, 60, 24, juce::Justification::centredLeft); }
        }
        std::array<juce::Point<float>, 8> handles (R c) const
        {
            return { c.getTopLeft(), c.getTopRight(), c.getBottomLeft(), c.getBottomRight(),
                     { c.getCentreX(), c.getY() }, { c.getCentreX(), c.getBottom() }, { c.getX(), c.getCentreY() }, { c.getRight(), c.getCentreY() } };
        }
        int dragMode = -1; R startSel; juce::Point<float> startPos;
        void mouseDown (const juce::MouseEvent& e) override
        {
            const auto s = getS(); if (s.capture != 2 || recording) return;
            auto c = toScreen (s.region); startSel = c; startPos = e.position; dragMode = -1;
            auto hs = handles (c);
            for (int i = 0; i < 8; ++i) if (hs[(size_t) i].getDistanceFrom (e.position) < 12) { dragMode = i; return; }
            if (c.contains (e.position)) dragMode = 8;
            else
            {
                // clic fuera: nueva region centrada donde clickeaste
                dragMode = 8; auto n = c.withCentre (e.position); startSel = n; startPos = e.position; apply (n);
            }
        }
        void mouseDrag (const juce::MouseEvent& e) override
        {
            if (dragMode < 0) return;
            const auto s = getS(); const float A = (float) zfr::Settings::aspectValue (s.aspect);
            auto d = e.position - startPos; R n = startSel; auto a = imageArea();
            if (dragMode == 8) n = n.translated (d.x, d.y);
            else
            {
                // cambio de tamano manteniendo la relacion de aspecto, anclado al lado opuesto
                const bool left = dragMode == 0 || dragMode == 2 || dragMode == 6, top = dragMode == 0 || dragMode == 1 || dragMode == 4;
                float w = startSel.getWidth() + (dragMode == 4 || dragMode == 5 ? (top ? -d.y : d.y) * A : (left ? -d.x : d.x));
                w = juce::jlimit (60.0f, a.getWidth(), w); const float h = w / A;
                const float ax = left ? startSel.getRight() : startSel.getX(), ay = top ? startSel.getBottom() : startSel.getY();
                n = R (left ? ax - w : ax, top ? ay - h : ay, w, h);
                if (dragMode >= 4) n = n.withX (startSel.getCentreX() - w * 0.5f);
            }
            apply (n);
        }
        void apply (R n)
        {
            auto a = imageArea();
            const auto s0 = getS(); const float A = (float) zfr::Settings::aspectValue (s0.aspect);
            if (n.getWidth() > a.getWidth()) n = n.withSizeKeepingCentre (a.getWidth(), a.getWidth() / A);
            if (n.getHeight() > a.getHeight()) n = n.withSizeKeepingCentre (a.getHeight() * A, a.getHeight());
            n = n.withX (juce::jlimit (a.getX(), a.getRight() - n.getWidth(), n.getX())).withY (juce::jlimit (a.getY(), a.getBottom() - n.getHeight(), n.getY()));
            auto s = s0; auto d = toDesktop (n);
            s.region = { d.getX(), d.getY(), juce::jmax (64, d.getWidth() & ~1), juce::jmax (64, d.getHeight() & ~1) };
            setS (s); repaint();
        }
        void mouseUp (const juce::MouseEvent&) override { dragMode = -1; }
    };

    // ------------------------------------------------------------------ analisis: espectro, forma de onda, tonalidad
    struct Analysis
    {
        static constexpr int order = 12, N = 1 << order;
        juce::dsp::FFT fft { order };
        std::vector<float> ring = std::vector<float> (N, 0.0f); int rpos = 0;
        std::vector<float> work = std::vector<float> (N * 2, 0.0f);
        std::array<float, 72> bands {};
        std::array<float, 12> chroma {};
        std::vector<std::pair<float, float>> wave = std::vector<std::pair<float, float>> (360, { 0.0f, 0.0f }); int wpos = 0;
        juce::String key { "--" }; float keyConf = 0;

        void pull (zfr::Tap& t)
        {
            int s1, n1, s2, n2; const int avail = t.fifo.getNumReady();
            t.fifo.prepareToRead (avail, s1, n1, s2, n2);
            float mn = 0, mx = 0;
            auto push = [&] (float v) { ring[(size_t) rpos] = v; rpos = (rpos + 1) % N; mn = juce::jmin (mn, v); mx = juce::jmax (mx, v); };
            for (int i = 0; i < n1; ++i) push (t.fifoBuf[(size_t) (s1 + i)]);
            for (int i = 0; i < n2; ++i) push (t.fifoBuf[(size_t) (s2 + i)]);
            t.fifo.finishedRead (n1 + n2);
            wave[(size_t) wpos] = { mn, mx }; wpos = (wpos + 1) % (int) wave.size();
            // FFT
            for (int i = 0; i < N; ++i) { const float w = 0.5f - 0.5f * std::cos (juce::MathConstants<float>::twoPi * i / (N - 1)); work[(size_t) i] = ring[(size_t) ((rpos + i) % N)] * w; }
            std::fill (work.begin() + N, work.end(), 0.0f);
            fft.performFrequencyOnlyForwardTransform (work.data());
            const double sr = t.sampleRate > 0 ? t.sampleRate : 48000.0;
            for (int b = 0; b < (int) bands.size(); ++b)
            {
                const double f0 = 30.0 * std::pow (18000.0 / 30.0, (double) b / bands.size()), f1 = 30.0 * std::pow (18000.0 / 30.0, (double) (b + 1) / bands.size());
                int i0 = juce::jlimit (1, N / 2 - 1, (int) (f0 / sr * N)), i1 = juce::jlimit (i0 + 1, N / 2, (int) (f1 / sr * N));
                float m = 0; for (int i = i0; i < i1; ++i) m = juce::jmax (m, work[(size_t) i]);
                const float db = juce::Decibels::gainToDecibels (m / (N * 0.25f), -90.0f);
                const float v = juce::jlimit (0.0f, 1.0f, (db + 80.0f) / 74.0f);
                bands[(size_t) b] = v > bands[(size_t) b] ? v : bands[(size_t) b] * 0.86f + v * 0.14f;
            }
            // croma (para la tonalidad)
            float energy = 0;
            std::array<float, 12> c {};
            for (int i = 2; i < N / 2; ++i)
            {
                const double f = i * sr / N; if (f < 55 || f > 4200) continue;
                const int pc = ((int) std::lround (12.0 * std::log2 (f / 440.0)) + 69 + 1200) % 12;
                const float m = work[(size_t) i]; c[(size_t) pc] += m * m; energy += m * m;
            }
            if (energy > 1e-3f) for (int k = 0; k < 12; ++k) chroma[(size_t) k] = chroma[(size_t) k] * 0.985f + 0.015f * c[(size_t) k] / energy;
            // Krumhansl-Schmuckler
            static const float maj[12] = { 6.35f, 2.23f, 3.48f, 2.33f, 4.38f, 4.09f, 2.52f, 5.19f, 2.39f, 3.66f, 2.29f, 2.88f };
            static const float mnr[12] = { 6.33f, 2.68f, 3.52f, 5.38f, 2.60f, 3.53f, 2.54f, 4.75f, 3.98f, 2.69f, 3.34f, 3.17f };
            static const char* names[12] = { "C", "Db", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B" };
            float best = -2, second = -2; int bk = 0; bool bm = false;
            auto corr = [&] (const float* prof, int k) {
                double mx2 = 0, my = 0; for (int i = 0; i < 12; ++i) { mx2 += chroma[(size_t) ((i + k) % 12)]; my += prof[i]; } mx2 /= 12; my /= 12;
                double sxy = 0, sxx = 0, syy = 0; for (int i = 0; i < 12; ++i) { const double x = chroma[(size_t) ((i + k) % 12)] - mx2, y = prof[i] - my; sxy += x * y; sxx += x * x; syy += y * y; }
                return (float) (sxx > 1e-12 ? sxy / std::sqrt (sxx * syy) : 0.0); };
            for (int k = 0; k < 12; ++k) for (int m = 0; m < 2; ++m)
            {
                const float r = corr (m ? mnr : maj, k);
                if (r > best) { second = best; best = r; bk = k; bm = m == 1; } else if (r > second) second = r;
            }
            float sum = 0; for (auto v : chroma) sum += v;
            if (sum > 0.05f) { key = juce::String (names[bk]) + (bm ? " min" : " maj"); keyConf = juce::jlimit (0.0f, 1.0f, (best - second) * 6.0f + best * 0.5f); }
        }
    };
}

// =====================================================================================
class ScreenRecEditor : public hk::ScaledEditor, private juce::Timer
{
public:
    explicit ScreenRecEditor (ScreenRecProcessor& p) : hk::ScaledEditor (p, 1540, 1000), proc (p), sess (zfr::Session::get())
    {
        using namespace zsr;
        setLookAndFeel (&look); content.setLookAndFeel (&look);
        auto& st = proc.apvts;
        const auto s = sess.getSettings();

        // ---------------- ajustes de video (panel izquierdo)
        auto mk = [this] (juce::ComboBox& c, const juce::StringArray& items, int sel, std::function<void (zfr::Settings&, int)> f, const char* tip)
        {
            c.addItemList (items, 1); c.setSelectedItemIndex (sel, juce::dontSendNotification); c.setTooltip (tip);
            c.onChange = [this, &c, f] { auto s2 = sess.getSettings(); f (s2, c.getSelectedItemIndex()); sess.setSettings (s2); refreshAll(); };
            content.addAndMakeVisible (c);
        };
        mk (captureBox, { "Pantalla completa", "Ventana de FL Studio", juce::String (juce::CharPointer_UTF8 ("\xc3\x81rea personalizada")) }, s.capture, [] (zfr::Settings& x, int i) { x.capture = i; }, "What to record");
        mk (monitorBox, { "Pantalla 1", "Pantalla 2", "Pantalla 3", "Pantalla 4" }, s.monitor, [] (zfr::Settings& x, int i) { x.monitor = i; }, "Which screen (full screen mode)");
        mk (apiBox, { "Desktop Duplication (fast)", "GDI (compatible)" }, s.api, [] (zfr::Settings& x, int i) { x.api = i; }, "Capture method for full screen. If the video is black, use GDI.");
        mk (resBox, { "1280 x 720", "1920 x 1080", "2560 x 1440", "3840 x 2160 (4K)" }, s.resolution, [] (zfr::Settings& x, int i) { x.resolution = i; }, "Output resolution");
        mk (fpsBox, { "24 FPS", "30 FPS", "50 FPS", "60 FPS", "120 FPS" }, s.fps, [] (zfr::Settings& x, int i) { x.fps = i; }, "Frames per second");
        mk (fmtBox, { "MP4", "MOV", "MKV" }, s.format, [] (zfr::Settings& x, int i) { x.format = i; }, "Container");
        mk (codecBox, { "H.264", "H.265 (HEVC)" }, s.codec, [] (zfr::Settings& x, int i) { x.codec = i; }, "Video codec");
        mk (encBox, { "CPU (x264 / x265)", "NVIDIA (NVENC)", "AMD (AMF)", "Intel (QuickSync)" }, s.encoder, [] (zfr::Settings& x, int i) { x.encoder = i; }, "Encoder: a GPU encoder frees the CPU for FL Studio");
        mk (qualBox, { "Baja (8 Mbps)", "Media (16 Mbps)", "Alta (40 Mbps)", "Custom" }, s.quality, [] (zfr::Settings& x, int i) { x.quality = i; }, "Video bitrate");
        mk (audioModeBox, { "Mezcla + pistas separadas", "Solo mezcla" }, s.audioMode, [] (zfr::Settings& x, int i) { x.audioMode = i; }, "Mix + one audio track per tap (Beat, Voice...) in the video and as WAV, or only the mix");
        mbpsSlider.setSliderStyle (juce::Slider::LinearHorizontal); mbpsSlider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        mbpsSlider.setRange (4, 120, 1); mbpsSlider.setValue (s.customMbps, juce::dontSendNotification);
        mbpsSlider.onValueChange = [this] { auto s2 = sess.getSettings(); s2.customMbps = (int) mbpsSlider.getValue(); s2.quality = 3; qualBox.setSelectedItemIndex (3, juce::dontSendNotification); sess.setSettings (s2); content.repaint(); };
        content.addAndMakeVisible (mbpsSlider);
        nameEd.setText (s.nameTemplate, false); nameEd.setFont (F (15.0f));
        nameEd.setTooltip ("File name: {project} = FL project, {date}, {time}");
        nameEd.onTextChange = [this] { auto s2 = sess.getSettings(); s2.nameTemplate = nameEd.getText(); sess.setSettings (s2); };
        content.addAndMakeVisible (nameEd);
        folderBtn.draw = [this] (juce::Graphics& g, R r, bool h, bool) { pill (g, r, false, h); g.setColour (text); hk::icon::folder (g, R (r.getX() + 10, r.getCentreY() - 8, 18, 16), 1.6f);
            g.setFont (F (13.5f)); g.drawFittedText (sess.outFolder().getFullPathName(), r.withTrimmedLeft (36).reduced (4, 0).toNearestInt(), juce::Justification::centredLeft, 1, 0.6f); };
        folderBtn.setTooltip ("Recordings folder (click to change)");
        folderBtn.onClick = [this] { chooseFolder(); };
        content.addAndMakeVisible (folderBtn);

        // ---------------- vista previa
        preview.getS = [this] { return sess.getSettings(); };
        preview.setS = [this] (const zfr::Settings& x) { sess.setSettings (x); };
        content.addAndMakeVisible (preview);
        installBtn.draw = [this] (juce::Graphics& g, R r, bool h, bool) {
            pill (g, r, true, h); g.setColour (text); hk::icon::download (g, R (r.getX() + 16, r.getCentreY() - 9, 18, 18), 1.8f);
            g.setFont (F (16.0f, true, 0.1f));
            g.drawText (installer.busy.load() ? "INSTALLING " + juce::String ((int) (installer.progress.load() * 100)) + "%" : "INSTALL CAPTURE ENGINE", r.withTrimmedLeft (30), juce::Justification::centred); };
        installBtn.onClick = [this] { installer.install(); };
        locateBtn.draw = [] (juce::Graphics& g, R r, bool h, bool) { pill (g, r, false, h); g.setColour (text); g.setFont (F (14.0f, true, 0.1f)); g.drawText ("LOCATE ffmpeg.exe", r, juce::Justification::centred); };
        locateBtn.onClick = [this] { locateEngine(); };
        content.addChildComponent (installBtn); content.addChildComponent (locateBtn);

        // ---------------- este canal (la instancia actual)
        roleBox.addItemList ({ "BEAT (Master)", "MIC (Voice)", "AUX 1", "AUX 2" }, 1);
        roleAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (st, "role", roleBox);
        roleBox.setTooltip ("Role of THIS mixer channel: BEAT on the Master, MIC on your voice channel (after its effects)");
        content.addAndMakeVisible (roleBox);
        capBtn.setButtonText ("CAPTURE"); capAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (st, "capture", capBtn);
        capBtn.setTooltip ("Record this channel. OFF = audio passes untouched and is not recorded");
        masterBtn.setButtonText ("TO MASTER"); masterAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (st, "tomaster", masterBtn);
        masterBtn.setTooltip ("MIC / AUX: ON = you hear it through FL (the mix takes it from the Master, never twice). OFF = recorded apart and muted in FL (use your interface direct monitor)");
        gainSlider.setSliderStyle (juce::Slider::LinearHorizontal); gainSlider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        gainAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (st, "gain", gainSlider);
        gainSlider.setDoubleClickReturnValue (true, 0.0); gainSlider.setTooltip ("Record gain of this channel (does not change what you hear)");
        for (auto* c : std::initializer_list<juce::Component*> { &capBtn, &masterBtn, &gainSlider }) content.addAndMakeVisible (c);

        // ---------------- exportaciones para redes
        auto exp = [this] (juce::ToggleButton& b, const char* t, bool v, std::function<void (zfr::Settings&, bool)> f)
        {
            b.setButtonText (t); b.setToggleState (v, juce::dontSendNotification);
            b.onClick = [this, &b, f] { auto s2 = sess.getSettings(); f (s2, b.getToggleState()); sess.setSettings (s2); };
            content.addAndMakeVisible (b);
        };
        exp (expReels, "REELS / TIKTOK 9:16", s.expReels, [] (zfr::Settings& x, bool v) { x.expReels = v; });
        exp (expSquare, "SQUARE 1:1", s.expSquare, [] (zfr::Settings& x, bool v) { x.expSquare = v; });
        exp (expYoutube, "YOUTUBE 16:9", s.expYoutube, [] (zfr::Settings& x, bool v) { x.expYoutube = v; });
        cropSlider.setSliderStyle (juce::Slider::LinearHorizontal); cropSlider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        cropSlider.setRange (0.0, 1.0, 0.01); cropSlider.setValue (s.cropX, juce::dontSendNotification);
        cropSlider.setTooltip ("Crop position (left - centre - right) for vertical / square");
        cropSlider.onValueChange = [this] { auto s2 = sess.getSettings(); s2.cropX = (float) cropSlider.getValue(); sess.setSettings (s2); preview.repaint(); };
        content.addAndMakeVisible (cropSlider);

        // ---------------- historial
        for (int i = 0; i < 5; ++i)
        {
            auto* b = histBtns.add (new hk::Btn());
            b->draw = [this, i] (juce::Graphics& g, R r, bool h, bool) {
                if (i >= hist.size()) return;
                if (h) { g.setColour (juce::Colour (0xff1f2023)); g.fillRoundedRectangle (r, 5); }
                g.setColour (text); hk::icon::play (g, R (r.getX() + 8, r.getCentreY() - 6, 11, 12));
                g.setFont (F (13.5f)); g.drawFittedText (hist[i].getFileName(), r.withTrimmedLeft (26).withTrimmedRight (60).toNearestInt(), juce::Justification::centredLeft, 1, 0.7f);
                g.setColour (dim); g.setFont (F (12.0f)); g.drawText (hist[i].getCreationTime().formatted ("%d/%m %H:%M"), r.withTrimmedRight (6), juce::Justification::centredRight); };
            b->onClick = [this, i] { if (i < hist.size()) { auto v = zfr::Session::mainVideoIn (hist[i]); if (v.existsAsFile()) v.startAsProcess(); else hist[i].revealToUser(); } };
            b->setTooltip ("Play (right side: date). The folder has the stems and exports.");
            content.addAndMakeVisible (b);
        }
        openFolderBtn.draw = [] (juce::Graphics& g, R r, bool h, bool) { pill (g, r, false, h); g.setColour (text); hk::icon::folder (g, r.reduced (8, 7), 1.6f); };
        openFolderBtn.onClick = [this] { auto f = sess.outFolder(); f.createDirectory(); f.revealToUser(); };
        openFolderBtn.setTooltip ("Open recordings folder");
        content.addAndMakeVisible (openFolderBtn);

        // ---------------- barra inferior
        const char* capTips[3] = { "Custom region", "Full screen", "FL Studio window" };
        const int capMap[3] = { 2, 0, 1 };
        for (int i = 0; i < 3; ++i)
        {
            auto* b = capBtns.add (new hk::Btn());
            const int m = capMap[i];
            b->draw = [this, i, m] (juce::Graphics& g, R r, bool h, bool) {
                pill (g, r, sess.getSettings().capture == m, h); g.setColour (text);
                auto c = r.withSizeKeepingCentre (34, 22);
                if (i == 0) { const float dl[2] = { 4, 3 }; juce::Path p; p.addRectangle (c); juce::Path d; juce::PathStrokeType (1.6f).createDashedStroke (d, p, dl, 2); g.fillPath (d); }
                if (i == 1) { auto e = c.reduced (2); const float k = 7; juce::Path p;
                    p.startNewSubPath (e.getX(), e.getY() + k); p.lineTo (e.getX(), e.getY()); p.lineTo (e.getX() + k, e.getY());
                    p.startNewSubPath (e.getRight() - k, e.getY()); p.lineTo (e.getRight(), e.getY()); p.lineTo (e.getRight(), e.getY() + k);
                    p.startNewSubPath (e.getX(), e.getBottom() - k); p.lineTo (e.getX(), e.getBottom()); p.lineTo (e.getX() + k, e.getBottom());
                    p.startNewSubPath (e.getRight() - k, e.getBottom()); p.lineTo (e.getRight(), e.getBottom()); p.lineTo (e.getRight(), e.getBottom() - k);
                    g.strokePath (p, juce::PathStrokeType (1.8f)); }
                if (i == 2) { g.drawRoundedRectangle (c, 2, 1.6f); g.drawLine (c.getX(), c.getY() + 6, c.getRight(), c.getY() + 6, 1.6f); } };
            b->setTooltip (capTips[i]);
            b->onClick = [this, m] { if (sess.state.load() != zfr::Session::idle) return; auto s2 = sess.getSettings(); s2.capture = m; sess.setSettings (s2); refreshAll(); };
            content.addAndMakeVisible (b);
        }
        const char* asp[3] = { "16:9", "9:16", "1:1" };
        for (int i = 0; i < 3; ++i)
        {
            auto* b = aspBtns.add (new hk::Btn());
            const juce::String t (asp[i]);
            b->draw = [this, i, t] (juce::Graphics& g, R r, bool h, bool) { pill (g, r, sess.getSettings().aspect == i, h); g.setColour (text); g.setFont (F (18.0f)); g.drawText (t, r, juce::Justification::centred); };
            b->setTooltip ("Recording aspect ratio");
            b->onClick = [this, i] { if (sess.state.load() != zfr::Session::idle) return; setAspect (i); };
            content.addAndMakeVisible (b);
        }
        recBtn.draw = [this] (juce::Graphics& g, R r, bool h, bool) {
            const int stt = sess.state.load();
            const bool rec = stt == zfr::Session::recording, pa = stt == zfr::Session::paused;
            auto c = r.withWidth (r.getHeight()).reduced (2);
            g.setColour (juce::Colours::black.withAlpha (0.6f)); g.fillEllipse (c.translated (0, 2));
            g.setColour (h ? juce::Colour (0xffe6e7ea) : juce::Colour (0xffc9cbd0)); g.drawEllipse (c.reduced (2), 3.0f);
            const float blink = rec ? (0.6f + 0.4f * std::sin ((float) juce::Time::getMillisecondCounter() * 0.006f)) : 1.0f;
            g.setColour (rec || pa ? redHi.withAlpha (blink) : juce::Colour (0xffe2e3e6)); g.fillEllipse (c.reduced (c.getWidth() * 0.2f));
            g.setColour (text); g.setFont (F (30.0f, true, 0.06f));
            g.drawText (rec ? "REC" : pa ? "PAUSE" : stt == zfr::Session::processing ? "SAVE" : "REC", R (c.getRight() + 18, r.getY(), 130, r.getHeight()), juce::Justification::centredLeft); };
        recBtn.onClick = [this] { recPressed(); };
        recBtn.setTooltip ("REC / STOP");
        pauseBtn.draw = [this] (juce::Graphics& g, R r, bool h, bool) { pill (g, r, sess.state.load() == zfr::Session::paused, h); g.setColour (text);
            auto c = r.withSizeKeepingCentre (18, 24); g.fillRoundedRectangle (c.withWidth (6), 1.5f); g.fillRoundedRectangle (c.withTrimmedLeft (12), 1.5f); };
        pauseBtn.onClick = [this] { if (sess.state.load() == zfr::Session::recording) sess.pause(); else if (sess.state.load() == zfr::Session::paused) sess.resume(); };
        pauseBtn.setTooltip ("Pause / resume");
        stopBtn.draw = [] (juce::Graphics& g, R r, bool h, bool) { pill (g, r, false, h); g.setColour (juce::Colours::white); g.fillRoundedRectangle (r.withSizeKeepingCentre (22, 22), 2.0f); };
        stopBtn.onClick = [this] { sess.stop(); };
        stopBtn.setTooltip ("Stop and save");
        markBtn.draw = [this] (juce::Graphics& g, R r, bool h, bool) { pill (g, r, false, h); g.setColour (text);
            juce::Path p; auto c = r.withSizeKeepingCentre (16, 22); p.startNewSubPath (c.getX(), c.getBottom()); p.lineTo (c.getX(), c.getY()); p.lineTo (c.getRight(), c.getY() + 5); p.lineTo (c.getX(), c.getY() + 10);
            g.strokePath (p, juce::PathStrokeType (1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            if (sess.numMarkers() > 0) { g.setFont (F (11.0f, true)); g.drawText (juce::String (sess.numMarkers()), r.reduced (4).toNearestInt(), juce::Justification::topRight); } };
        markBtn.onClick = [this] { sess.addMarker(); };
        markBtn.setTooltip ("Add a marker (saved as chapters + markers.txt)");
        gearBtn.draw = [] (juce::Graphics& g, R r, bool h, bool) { pill (g, r, false, h); g.setColour (juce::Colours::white); hk::icon::gear (g, r.withSizeKeepingCentre (30, 30), 2.0f); };
        gearBtn.onClick = [this] { gearMenu(); };
        for (auto* b : { &recBtn, &pauseBtn, &stopBtn, &markBtn, &gearBtn }) content.addAndMakeVisible (*b);

        proc.tap.wantAnalysis = true;
        refreshAll();
        finishSetup();
        startTimerHz (30);
        previewThread.startThread();
    }

    ~ScreenRecEditor() override
    {
        stopTimer();
        previewThread.stopThread (6000);
        content.setLookAndFeel (nullptr); setLookAndFeel (nullptr);
    }

    // ------------------------------------------------------------------ dibujo
    void paintContent (juce::Graphics& g) override
    {
        using namespace zsr;
        g.fillAll (bg);
        // grano mate muy sutil
        juce::Random rr (3);
        for (int i = 0; i < 1600; ++i) { g.setColour (juce::Colours::white.withAlpha (0.012f)); g.fillRect (rr.nextFloat() * 1540, rr.nextFloat() * 1000, 1.5f, 1.5f); }
        box (g, R (6, 6, 1528, 988), 16, juce::Colour (0xff111113));

        // encabezado
        {
            juce::Path z; // logo ZF en italica
            g.setColour (text); g.setFont (F (54.0f, true, -0.04f));
            juce::GlyphArrangement ga; ga.addLineOfText (F (54.0f, true, -0.04f), "ZF", 0, 0); ga.createPath (z);
            z.applyTransform (juce::AffineTransform::shear (-0.28f, 0).translated (56, 64));
            g.setGradientFill (juce::ColourGradient (juce::Colours::white, 60, 20, juce::Colour (0xff9da0a6), 60, 70, false)); g.fillPath (z);
            g.setColour (border.brighter (0.2f)); g.drawLine (162, 26, 162, 70, 1.4f);
            label (g, R (190, 24, 500, 48), "SCREEN RECORDER", 30.0f, text);
            label (g, R (190, 62, 600, 20), "PROFESSIONAL DAW CAPTURE SYSTEM", 11.5f, dim);
            // estado
            const int stt = sess.state.load();
            juce::String sTxt = stt == zfr::Session::recording ? "RECORDING" : stt == zfr::Session::paused ? "PAUSED" : stt == zfr::Session::processing ? "SAVING " + juce::String ((int) (sess.progress.load() * 100)) + "%" : "READY";
            R chip (1020, 32, 170, 34);
            g.setColour (stt == zfr::Session::recording ? red.withAlpha (0.25f) : juce::Colour (0xff1a1a1d)); g.fillRoundedRectangle (chip, 17);
            g.setColour (stt == zfr::Session::recording ? redHi : border); g.drawRoundedRectangle (chip, 17, 1.2f);
            g.setColour (stt == zfr::Session::recording ? redHi : (stt == zfr::Session::idle ? juce::Colour (0xffbfc2c8) : juce::Colours::white)); g.fillEllipse (chip.getX() + 14, chip.getCentreY() - 5, 10, 10);
            g.setColour (text); g.setFont (F (14.0f, true, 0.15f)); g.drawText (sTxt, chip.withTrimmedLeft (32), juce::Justification::centredLeft);
            // disco
            const auto free = sess.outFolder().getParentDirectory().getBytesFreeOnVolume();
            const double gb = free / (1024.0 * 1024.0 * 1024.0);
            const auto st = sess.getSettings();
            const double mins = free / ((st.mbps() + 1.4) * 125000.0) / 60.0;
            label (g, R (1210, 28, 300, 20), "DISK  " + juce::String (gb, 1) + " GB FREE", 13.0f, text, juce::Justification::centredRight);
            label (g, R (1210, 48, 300, 20), "~" + juce::String ((int) mins) + " MIN AT THIS QUALITY", 11.5f, dim, juce::Justification::centredRight);
        }

        // panel izquierdo
        box (g, R (22, 96, 400, 744));
        const char* lab[] = { "CAPTURA", "PANTALLA / API", "RESOLUCI\xc3\x93N", "FPS", "FORMATO / C\xc3\x93" "DEC", "ENCODER", "CALIDAD (BITRATE)", "AUDIO", "NOMBRE", "CARPETA" };
        const int ly[] = { 110, 184, 258, 332, 406, 480, 554, 640, 714, 778 };
        for (int i = 0; i < 10; ++i) label (g, R (44, (float) ly[i], 360, 20), juce::String (juce::CharPointer_UTF8 (lab[i])), 14.5f, text);
        if (sess.getSettings().quality == 3) label (g, R (290, 554, 112, 20), juce::String (sess.getSettings().customMbps) + " Mbps", 13.5f, dim, juce::Justification::centredRight);

        // vista previa + audio
        box (g, R (438, 96, 760, 492));
        box (g, R (438, 600, 760, 240));
        label (g, R (460, 612, 300, 20), "AUDIO", 15.0f);
        label (g, R (900, 612, 280, 20), "THIS CHANNEL", 13.0f, dim, juce::Justification::centredRight);
        paintTaps (g);

        // panel derecho
        box (g, R (1214, 96, 304, 744));
        paintProducer (g);

        // barra inferior
        box (g, R (22, 856, 628, 128));
        box (g, R (662, 856, 700, 128));
        box (g, R (1374, 856, 144, 128));
        g.setColour (border); g.drawLine (1012, 880, 1012, 960, 1.2f);
        g.setColour (text); g.setFont (F (40.0f, false, 0.04f));
        g.drawText (hms (sess.elapsed()), R (1026, 880, 180, 80), juce::Justification::centred);
        // estado / mensaje
        auto msg = sess.getStatus();
        if (installer.busy.load() || ! sess.hasFfmpeg()) msg = installer.message().isNotEmpty() ? installer.message() : "Capture engine not installed";
        if (toast.isNotEmpty() && juce::Time::getMillisecondCounter() < toastUntil) msg = toast;
        label (g, R (676, 958, 680, 20), msg, 12.5f, dim, juce::Justification::centred);
    }

    void layoutContent() override
    {
        const int x = 44, w = 356;
        captureBox.setBounds (x, 132, w, 44);
        monitorBox.setBounds (x, 206, 150, 44); apiBox.setBounds (x + 158, 206, w - 158, 44);
        resBox.setBounds (x, 280, w, 44);
        fpsBox.setBounds (x, 354, w, 44);
        fmtBox.setBounds (x, 428, 120, 44); codecBox.setBounds (x + 128, 428, w - 128, 44);
        encBox.setBounds (x, 502, w, 44);
        qualBox.setBounds (x, 576, w, 44); mbpsSlider.setBounds (x, 622, w, 16);
        audioModeBox.setBounds (x, 662, w, 44);
        nameEd.setBounds (x, 736, w, 36);
        folderBtn.setBounds (x, 800, w, 32);

        preview.setBounds (452, 110, 732, 464);
        installBtn.setBounds (618 + 40, 300, 320, 52); locateBtn.setBounds (698 + 40, 362, 160, 34);

        roleBox.setBounds (898, 640, 286, 36);
        capBtn.setBounds (898, 684, 140, 30); masterBtn.setBounds (1040, 684, 150, 30);
        gainSlider.setBounds (960, 724, 224, 24);

        expReels.setBounds (1232, 662, 270, 28); expSquare.setBounds (1232, 692, 270, 28); expYoutube.setBounds (1232, 722, 270, 28);
        cropSlider.setBounds (1290, 760, 212, 20);
        openFolderBtn.setBounds (1466, 490, 36, 24);
        for (int i = 0; i < histBtns.size(); ++i) histBtns[i]->setBounds (1226, 516 + i * 22, 280, 21);

        for (int i = 0; i < 3; ++i) capBtns[i]->setBounds (46 + i * 92, 884, 76, 56);
        for (int i = 0; i < 3; ++i) aspBtns[i]->setBounds (360 + i * 96, 884, 80, 56);
        recBtn.setBounds (690, 880, 240, 76);
        pauseBtn.setBounds (1210, 884, 66, 56); stopBtn.setBounds (1284, 884, 66, 56);
        markBtn.setBounds (940, 892, 56, 44);
        gearBtn.setBounds (1408, 884, 76, 72);
    }

private:
    ScreenRecProcessor& proc;
    zfr::Session& sess;
    zsr::Look look;
    juce::TooltipWindow tooltip { this, 600 };
    zfr::EngineInstaller installer;
    zsr::Analysis ana;
    juce::Array<juce::File> hist; int histCountdown = 0;
    juce::String toast; juce::uint32 toastUntil = 0;
    std::unique_ptr<juce::FileChooser> chooser;

    juce::ComboBox captureBox, monitorBox, apiBox, resBox, fpsBox, fmtBox, codecBox, encBox, qualBox, audioModeBox, roleBox;
    juce::Slider mbpsSlider, gainSlider, cropSlider;
    juce::TextEditor nameEd;
    juce::ToggleButton capBtn, masterBtn, expReels, expSquare, expYoutube;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> roleAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> capAtt, masterAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> gainAtt;
    hk::Btn folderBtn, installBtn, locateBtn, recBtn, pauseBtn, stopBtn, markBtn, gearBtn, openFolderBtn;
    juce::OwnedArray<hk::Btn> capBtns, aspBtns, histBtns;
    zsr::Preview preview;

    // captura de la vista previa en segundo plano (no se usa mientras graba)
    struct PreviewThread : public juce::Thread
    {
        ScreenRecEditor& ed;
        explicit PreviewThread (ScreenRecEditor& e) : juce::Thread ("ZF preview"), ed (e) {}
        void run() override
        {
            auto f = zfr::Session::appDir().getChildFile ("preview_" + juce::String (juce::Random::getSystemRandom().nextInt (99999)) + ".jpg");
            while (! threadShouldExit())
            {
                if (ed.sess.state.load() == zfr::Session::idle && ed.sess.hasFfmpeg())
                {
                    juce::Rectangle<int> d;
                    if (ed.sess.grabPreview (f, d))
                    {
                        auto img = juce::ImageFileFormat::loadFrom (f);
                        auto title = zfr::findFLWindowTitle();
                        juce::Component::SafePointer<ScreenRecEditor> sp (&ed);
                        juce::MessageManager::callAsync ([sp, img, d, title] { if (sp) { if (img.isValid()) sp->preview.img = img; if (! d.isEmpty()) { sp->preview.desktop = d; sp->fitRegion (d); } sp->preview.flTitle = title; sp->preview.repaint(); } });
                    }
                }
                wait (2500);
            }
            f.deleteFile();
        }
    } previewThread { *this };

    void refreshAll()
    {
        const auto s = sess.getSettings();
        monitorBox.setEnabled (s.capture == 0); apiBox.setEnabled (s.capture == 0);
        mbpsSlider.setVisible (s.quality == 3);
        captureBox.setSelectedItemIndex (s.capture, juce::dontSendNotification);
        for (auto* b : capBtns) b->repaint();
        for (auto* b : aspBtns) b->repaint();
        preview.repaint(); content.repaint();
    }

    // si el area guardada no entra en tu escritorio (otra resolucion de pantalla), se ajusta sola
    void fitRegion (juce::Rectangle<int> d)
    {
        auto s = sess.getSettings();
        if (d.contains (s.region)) return;
        const double A = zfr::Settings::aspectValue (s.aspect);
        int w = d.getWidth(), h = (int) (w / A);
        if (h > d.getHeight()) { h = d.getHeight(); w = (int) (h * A); }
        s.region = juce::Rectangle<int> (w & ~1, h & ~1).withCentre (d.getCentre());
        sess.setSettings (s);
    }

    void setAspect (int a)
    {
        auto s = sess.getSettings(); s.aspect = a;
        // la region mantiene el centro y toma la nueva relacion de aspecto
        const double A = zfr::Settings::aspectValue (a);
        auto c = s.region.getCentre(); int h = s.region.getHeight(); int w = (int) (h * A);
        if (a == 1) { w = (int) (s.region.getHeight() * A); }
        s.region = juce::Rectangle<int> (juce::jmax (64, w & ~1), juce::jmax (64, h & ~1)).withCentre (c);
        sess.setSettings (s); refreshAll();
    }

    void showToast (const juce::String& t) { toast = t; toastUntil = juce::Time::getMillisecondCounter() + 6000; }

    void recPressed()
    {
        const int stt = sess.state.load();
        if (stt == zfr::Session::recording || stt == zfr::Session::paused) { sess.stop(); return; }
        if (stt == zfr::Session::processing) { showToast ("Still saving the last take..."); return; }
        juce::String err;
        if (! sess.start (err)) showToast (err);
    }

    void chooseFolder()
    {
        chooser = std::make_unique<juce::FileChooser> ("Recordings folder", sess.outFolder());
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories, [this] (const juce::FileChooser& fc) {
            auto f = fc.getResult(); if (f == juce::File()) return;
            auto s = sess.getSettings(); s.folder = f.getFullPathName(); sess.setSettings (s); content.repaint(); });
    }
    void locateEngine()
    {
        chooser = std::make_unique<juce::FileChooser> ("ffmpeg.exe", juce::File(), "*.exe");
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this] (const juce::FileChooser& fc) {
            auto f = fc.getResult(); if (! f.existsAsFile()) return;
            auto s = sess.getSettings(); s.ffmpegPath = f.getFullPathName(); sess.setSettings (s); content.repaint(); });
    }
    void gearMenu()
    {
        juce::PopupMenu m;
        m.addSectionHeader ("CAPTURE ENGINE");
        m.addItem (1, sess.hasFfmpeg() ? "Reinstall capture engine (ffmpeg)" : "Install capture engine (ffmpeg)");
        m.addItem (2, "Locate ffmpeg.exe...");
        m.addSeparator();
        m.addItem (3, "Open recordings folder");
        m.addItem (4, "Open last take");
        m.addItem (5, "Change recordings folder...");
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&gearBtn), [this] (int r) {
            if (r == 1) installer.install();
            if (r == 2) locateEngine();
            if (r == 3) { auto f = sess.outFolder(); f.createDirectory(); f.revealToUser(); }
            if (r == 4) { auto f = sess.lastTake(); if (f.existsAsFile()) f.startAsProcess(); else if (f.isDirectory()) f.revealToUser(); }
            if (r == 5) chooseFolder(); });
    }

    zfr::Tap* analysisTap()
    {
        auto act = sess.activeTaps();
        if (proc.tap.role.load() == zfr::roleBeat || act[zfr::roleBeat] == nullptr) return &proc.tap;
        return act[zfr::roleBeat];
    }

    void timerCallback() override
    {
        auto* t = analysisTap(); t->wantAnalysis = true;
        ana.pull (*t);
        const bool missing = ! sess.hasFfmpeg();
        installBtn.setVisible (missing || installer.busy.load()); locateBtn.setVisible (missing && ! installer.busy.load());
        preview.engineMissing = missing;
        preview.recording = sess.state.load() == zfr::Session::recording;
        if (--histCountdown <= 0 || (sess.state.load() == zfr::Session::idle && lastState == zfr::Session::processing)) { hist = sess.history (5); histCountdown = 90; for (auto* b : histBtns) b->repaint(); }
        lastState = sess.state.load();
        const bool idle = lastState == zfr::Session::idle;
        for (auto* c : std::initializer_list<juce::Component*> { &captureBox, &resBox, &fpsBox, &fmtBox, &codecBox, &encBox, &qualBox, &audioModeBox, &nameEd, &roleBox }) c->setEnabled (idle);
        masterBtn.setEnabled (proc.tap.role.load() != zfr::roleBeat);
        content.repaint();
    }
    int lastState = 0;

    void paintTaps (juce::Graphics& g)
    {
        using namespace zsr;
        auto taps = sess.allTaps();
        const auto act = sess.activeTaps();
        float y = 644;
        int shown = 0;
        for (auto* t : taps)
        {
            if (shown >= 4) break;
            const bool active = std::find (act.begin(), act.end(), t) != act.end();
            const bool me = t == &proc.tap;
            R row (456, y, 426, 34);
            g.setColour (me ? juce::Colour (0xff1d1e21) : juce::Colour (0xff151517)); g.fillRoundedRectangle (row, 6);
            if (me) { g.setColour (juce::Colour (0xff4a4c52)); g.drawRoundedRectangle (row, 6, 1); }
            // icono
            g.setColour (active ? text : dim);
            auto ic = R (row.getX() + 10, row.getCentreY() - 9, 18, 18);
            if (t->role.load() == zfr::roleMic) { g.drawRoundedRectangle (ic.reduced (5, 0).withTrimmedBottom (6), 4, 1.5f); g.drawLine (ic.getCentreX(), ic.getBottom() - 4, ic.getCentreX(), ic.getBottom(), 1.5f); }
            else { juce::Path p; p.addTriangle (ic.getX() + 2, ic.getCentreY(), ic.getX() + 9, ic.getY() + 3, ic.getX() + 9, ic.getBottom() - 3); g.fillPath (p); g.fillRect (ic.getX(), ic.getCentreY() - 3, 4.0f, 6.0f);
                   g.drawLine (ic.getX() + 12, ic.getY() + 5, ic.getX() + 15, ic.getCentreY(), 1.4f); g.drawLine (ic.getX() + 15, ic.getCentreY(), ic.getX() + 12, ic.getBottom() - 5, 1.4f); }
            g.setFont (F (14.5f, true)); g.setColour (active ? text : dim);
            juce::String nm = zfr::roleName (t->role.load()); if (me) nm << "  (this)";
            g.drawText (nm, R (row.getX() + 36, row.getY(), 170, row.getHeight()), juce::Justification::centredLeft);
            g.setFont (F (11.5f)); g.setColour (dim);
            juce::String st = ! t->capture.load() ? "OFF" : ! active ? "DUPLICATE - NOT RECORDED" : t->role.load() == zfr::roleBeat ? "ONCE" : t->toMaster.load() ? "IN MASTER" : "APART";
            g.drawText (st, R (row.getX() + 196, row.getY(), 74, row.getHeight()), juce::Justification::centredLeft);
            meter (g, R (row.getX() + 272, row.getY() + 9, 146, 7), t->peakL.load());
            meter (g, R (row.getX() + 272, row.getY() + 18, 146, 7), t->peakR.load());
            y += 40; ++shown;
        }
        if (taps.empty()) label (g, R (456, 650, 426, 30), "Add ZF SCREEN RECORDER to the Master and to your mic channel", 13.0f, dim);
        // chequeo de ruteo
        bool ok = true; auto rep = sess.routingReport (ok);
        g.setFont (F (12.0f));
        for (int i = 0; i < juce::jmin (3, rep.size()); ++i)
        {
            const bool warn = rep[i].startsWith ("!");
            g.setColour (warn ? redHi : (i == 0 && ok ? juce::Colour (0xffd8dade) : dim));
            g.drawFittedText (warn ? rep[i].substring (2) : rep[i], juce::Rectangle<int> (898, 756 + i * 26, 288, 24), juce::Justification::centredLeft, 2, 0.8f);
        }
        label (g, R (898, 724, 60, 24), "GAIN", 12.5f, dim);
    }

    void paintProducer (juce::Graphics& g)
    {
        using namespace zsr;
        auto* t = analysisTap();
        label (g, R (1232, 108, 280, 20), "PRODUCER", 15.0f);
        auto stat = [&] (float x, float y, const juce::String& k, const juce::String& v, float vs = 24.0f) {
            label (g, R (x, y, 130, 16), k, 11.5f, dim); g.setColour (text); g.setFont (F (vs, false)); g.drawText (v, R (x, y + 14, 140, 30), juce::Justification::centredLeft); };
        const double bpm = t->bpm.load();
        stat (1232, 136, "BPM (FL)", bpm > 0 ? juce::String (bpm, 1) : "--");
        stat (1376, 136, "KEY", ana.key);
        g.setColour (juce::Colour (0xff26272b)); g.fillRect (1376.0f, 184.0f, 120.0f, 3.0f); g.setColour (juce::Colour (0xffbfc2c8)); g.fillRect (1376.0f, 184.0f, 120.0f * ana.keyConf, 3.0f);
        auto lu = [] (float v) { return v <= -69.0f ? juce::String ("--") : juce::String (v, 1); };
        stat (1232, 196, "LUFS M", lu (t->loud.momentary.load()), 20.0f);
        stat (1320, 196, "LUFS S", lu (t->loud.shortTerm.load()), 20.0f);
        stat (1408, 196, "LUFS I", lu (t->loud.integrated()), 20.0f);
        const float pk = juce::jmax (t->peakL.load(), t->peakR.load());
        stat (1232, 246, "PEAK", pk > 0.00001f ? juce::String (juce::Decibels::gainToDecibels (pk), 1) + " dB" : "--", 18.0f);
        meter (g, R (1320, 268, 182, 8), pk);
        // espectro
        R sp (1230, 300, 272, 120);
        g.setColour (juce::Colour (0xff0d0d0f)); g.fillRoundedRectangle (sp, 6);
        const float bw = sp.getWidth() / ana.bands.size();
        for (size_t b = 0; b < ana.bands.size(); ++b)
        {
            const float h = ana.bands[b] * (sp.getHeight() - 8);
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xffeeeff1), 0, sp.getBottom() - h, juce::Colour (0xff50535a), 0, sp.getBottom(), false));
            g.fillRect (sp.getX() + b * bw + 0.5f, sp.getBottom() - 4 - h, bw - 1.0f, h);
        }
        label (g, sp.reduced (8, 4), "SPECTRUM", 10.5f, dim, juce::Justification::topLeft);
        // forma de onda
        R wv (1230, 426, 272, 56);
        g.setColour (juce::Colour (0xff0d0d0f)); g.fillRoundedRectangle (wv, 6);
        g.setColour (juce::Colour (0xffc9cbd0));
        const int Nw = (int) ana.wave.size();
        for (int i = 0; i < Nw; ++i)
        {
            const auto& p = ana.wave[(size_t) ((ana.wpos + i) % Nw)];
            const float x = wv.getX() + 2 + (wv.getWidth() - 4) * i / Nw;
            g.drawVerticalLine ((int) x, wv.getCentreY() - juce::jmin (1.0f, p.second) * wv.getHeight() * 0.46f, wv.getCentreY() - juce::jmax (-1.0f, p.first) * wv.getHeight() * 0.46f + 1);
        }
        label (g, R (1232, 492, 200, 18), "HISTORY", 13.0f);
        if (hist.isEmpty()) label (g, R (1232, 516, 270, 24), "No recordings yet", 12.5f, dim);
        g.setColour (border); g.drawLine (1230, 628, 1502, 628, 1.0f);
        label (g, R (1232, 636, 280, 20), "SOCIAL EXPORT", 13.0f);
        label (g, R (1232, 760, 60, 20), "CROP", 11.5f, dim);
        g.setColour (dim); g.setFont (F (11.5f)); g.drawFittedText ("Extra files made after STOP. Vertical and square use the crop position.", juce::Rectangle<int> (1232, 790, 270, 34), juce::Justification::topLeft, 2, 0.9f);
    }
};
