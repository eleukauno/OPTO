#pragma once
#include "Processor.h"
#include "HustleKit.h"

// =====================================================================================
//  ZF - LOUDMETER — interfaz: grafito oscuro, numeros grandes, un solo color de acento elegible
// =====================================================================================
namespace lmui
{
    const juce::Colour bg { 0xff0a0b0d }, panel { 0xff121418 }, panel2 { 0xff181b20 }, line { 0xff262a31 }, text { 0xffeceef1 }, dim { 0xff7c838d },
                       warn { 0xffff4d5e }, amber { 0xffffb547 };
    inline juce::Colour accent (int theme)
    {
        static const juce::Colour c[] = { juce::Colour (0xff3fd0ff), juce::Colour (0xff46e08a), juce::Colour (0xffffb547), juce::Colour (0xffff4d5e), juce::Colour (0xfff2f2f2) };
        return c[juce::jlimit (0, 4, theme)];
    }
    inline void box (juce::Graphics& g, juce::Rectangle<float> r, float rad = 10)
    {
        g.setColour (juce::Colours::black.withAlpha (0.35f)); g.fillRoundedRectangle (r.translated (0, 2), rad);
        g.setGradientFill (juce::ColourGradient (panel2, r.getX(), r.getY(), panel, r.getX(), r.getBottom(), false)); g.fillRoundedRectangle (r, rad);
        g.setColour (line); g.drawRoundedRectangle (r.reduced (0.5f), rad, 1.0f);
    }
    inline void caption (juce::Graphics& g, const juce::String& t, juce::Rectangle<float> r, juce::Justification j = juce::Justification::topLeft)
    { g.setColour (dim); g.setFont (zfc::font (15.0f, true, 0.12f)); g.drawText (t.toUpperCase(), r, j); }
    inline juce::String num (float v, int dec = 1) { return v < -150 ? juce::String (juce::CharPointer_UTF8 ("\xe2\x80\x94")) : juce::String (v, dec); }
    inline void button (juce::Graphics& g, juce::Rectangle<float> r, bool hover, bool on, juce::Colour acc)
    {
        g.setColour (on ? acc.withAlpha (0.18f) : (hover ? panel2.brighter (0.08f) : panel2)); g.fillRoundedRectangle (r, 8);
        g.setColour (on ? acc : line.brighter (0.2f)); g.drawRoundedRectangle (r.reduced (0.5f), 8, 1.0f);
    }
}

// ---------------------------------------------------------------- historia
class LMGraph : public juce::Component
{
public:
    explicit LMGraph (LoudMeterProcessor& p) : proc (p) {}
    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        lmui::box (g, r);
        auto plot = r.reduced (54, 40).withTrimmedRight (-30).withTrimmedBottom (-12);
        const auto acc = lmui::accent (proc.idx ("theme"));
        const float target = proc.targetLufs();
        static const float ranges[] = { 12, 24, 48 };
        const float span = ranges[juce::jlimit (0, 2, proc.idx ("range"))];
        const float top = target + span * 0.35f, bot = top - span;
        auto y = [&] (float l) { return juce::jmap (juce::jlimit (bot, top, l), bot, top, plot.getBottom(), plot.getY()); };
        // banda del objetivo
        g.setColour (acc.withAlpha (0.07f)); g.fillRect (juce::Rectangle<float> (plot.getX(), y (target + 1), plot.getWidth(), y (target - 1) - y (target + 1)));
        // grilla
        g.setFont (zfc::font (14.0f, false));
        const float step = span <= 12 ? 2 : (span <= 24 ? 3 : 6);
        for (float l = std::ceil (bot / step) * step; l <= top; l += step)
        {
            g.setColour (lmui::line.withAlpha (0.8f)); g.drawHorizontalLine ((int) y (l), plot.getX(), plot.getRight());
            g.setColour (lmui::dim); g.drawText (unitText (l), juce::Rectangle<float> (r.getX() + 6, y (l) - 9, 44, 18), juce::Justification::centredRight);
        }
        g.setColour (acc.withAlpha (0.6f)); g.drawHorizontalLine ((int) y (target), plot.getX(), plot.getRight());
        g.setFont (zfc::font (13.0f, true)); g.drawText ("TARGET", juce::Rectangle<float> (plot.getRight() - 64, y (target) - 18, 60, 16), juce::Justification::centredRight);
        // datos
        auto& m = proc.meter;
        const int total = m.historyCount.load();
        static const int views[] = { 100, 300, 600, 1800, 6000, 0 };
        int len = views[juce::jlimit (0, 5, proc.idx ("view"))];
        if (len == 0) len = juce::jmax (100, juce::jmin (total, lm::Loudness::historyLen));
        const int first = total - len;
        auto x = [&] (int step) { return plot.getX() + plot.getWidth() * (float) (step - first) / (float) len; };
        // marcas de tiempo
        g.setFont (zfc::font (13.0f, false));
        const int tick = len <= 100 ? 10 : len <= 300 ? 50 : len <= 600 ? 100 : len <= 1800 ? 300 : len <= 6000 ? 600 : 1200;
        for (int s = (int) std::ceil (juce::jmax (0, first) / (double) tick) * tick; s <= total; s += tick)
        {
            const float xx = x (s); if (xx < plot.getX()) continue;
            g.setColour (lmui::line.withAlpha (0.5f)); g.drawVerticalLine ((int) xx, plot.getY(), plot.getBottom());
            g.setColour (lmui::dim); g.drawText (timeText (s / 10.0), juce::Rectangle<float> (xx - 30, plot.getBottom() + 4, 60, 16), juce::Justification::centred);
        }
        const int lo = juce::jmax (0, juce::jmax (first, total - lm::Loudness::historyLen));
        if (total - lo > 1)
        {
            juce::Path pm, ps;
            const int every = juce::jmax (1, (total - lo) / (int) plot.getWidth());
            bool startedM = false, startedS = false;
            for (int s = lo; s < total; s += every)
            {
                const int idx = s % lm::Loudness::historyLen;
                const float mv = m.histM[idx], sv = m.histS[idx];
                if (mv > -100) { if (! startedM) { pm.startNewSubPath (x (s), y (mv)); startedM = true; } else pm.lineTo (x (s), y (mv)); }
                if (sv > -100) { if (! startedS) { ps.startNewSubPath (x (s), y (sv)); startedS = true; } else ps.lineTo (x (s), y (sv)); }
                if (m.histTP[idx] > proc.targetTp()) { g.setColour (lmui::warn); g.fillRect (x (s), plot.getY() - 6, 2.0f, 5.0f); }
            }
            g.setColour (acc.withAlpha (0.35f)); g.strokePath (pm, juce::PathStrokeType (1.0f));
            // relleno bajo el short-term
            juce::Path fill (ps); fill.lineTo (x (total - 1), plot.getBottom()); fill.lineTo (x (lo), plot.getBottom()); fill.closeSubPath();
            g.setGradientFill (juce::ColourGradient (acc.withAlpha (0.18f), 0, plot.getY(), acc.withAlpha (0.0f), 0, plot.getBottom(), false)); g.fillPath (fill);
            g.setColour (acc); g.strokePath (ps, juce::PathStrokeType (2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
        const float I = m.integrated.load();
        if (I > -100)
        {
            const float dl[] = { 6, 5 }; juce::Path d; juce::Path ln; ln.startNewSubPath (plot.getX(), y (I)); ln.lineTo (plot.getRight(), y (I));
            juce::PathStrokeType (1.4f).createDashedStroke (d, ln, dl, 2); g.setColour (lmui::text.withAlpha (0.85f)); g.fillPath (d);
            g.setFont (zfc::font (13.0f, true)); g.drawText ("I " + unitText (I), juce::Rectangle<float> (plot.getX() + 4, y (I) - 17, 90, 15), juce::Justification::centredLeft);
        }
        // leyenda
        g.setFont (zfc::font (15.0f, true, 0.1f));
        g.setColour (lmui::text); g.drawText ("HISTORIA", r.reduced (16, 10).withHeight (20), juce::Justification::topLeft);
        auto lg = juce::Rectangle<float> (r.getRight() - 360, r.getY() + 12, 350, 18);
        auto key = [&] (juce::Colour c, const juce::String& t, float w) { g.setColour (c); g.fillRect (lg.getX(), lg.getCentreY() - 1.5f, 18.0f, 3.0f); g.setColour (lmui::dim); g.drawText (t, lg.withTrimmedLeft (24).withWidth (w), juce::Justification::centredLeft); lg.removeFromLeft (w + 30); };
        key (acc, "SHORT-TERM", 90); key (acc.withAlpha (0.4f), "MOMENTARY", 90); key (lmui::warn, "PICO > TECHO", 100);
        // lectura bajo el mouse
        if (hoverX >= plot.getX() && hoverX <= plot.getRight() && total > 0)
        {
            const int s = first + (int) ((hoverX - plot.getX()) / plot.getWidth() * len);
            if (s >= lo && s < total)
            {
                const int idx = s % lm::Loudness::historyLen;
                g.setColour (lmui::text.withAlpha (0.4f)); g.drawVerticalLine ((int) hoverX, plot.getY(), plot.getBottom());
                auto tip = juce::Rectangle<float> (juce::jmin (hoverX + 10, plot.getRight() - 170), plot.getY() + 8, 164, 76);
                g.setColour (juce::Colours::black.withAlpha (0.8f)); g.fillRoundedRectangle (tip, 6); g.setColour (lmui::line); g.drawRoundedRectangle (tip, 6, 1);
                g.setColour (lmui::text); g.setFont (zfc::font (14.0f, true));
                g.drawText (timeText (s / 10.0), tip.reduced (8, 4).withHeight (16), juce::Justification::centredLeft);
                g.setFont (zfc::font (14.0f, false));
                g.drawText ("S  " + unitText (m.histS[idx]), tip.reduced (8, 4).withTrimmedTop (18).withHeight (16), juce::Justification::centredLeft);
                g.drawText ("M  " + unitText (m.histM[idx]), tip.reduced (8, 4).withTrimmedTop (36).withHeight (16), juce::Justification::centredLeft);
                g.drawText ("TP " + lmui::num (m.histTP[idx]) + " dBTP", tip.reduced (8, 4).withTrimmedTop (54).withHeight (16), juce::Justification::centredLeft);
            }
        }
        if (proc.on ("pause")) { g.setColour (lmui::amber); g.setFont (zfc::font (16.0f, true, 0.15f)); g.drawText ("EN PAUSA", r.reduced (16, 10), juce::Justification::topRight); }
        else if (proc.idx ("measure") == 1 && ! proc.hostPlaying.load()) { g.setColour (lmui::dim); g.setFont (zfc::font (16.0f, true, 0.15f)); g.drawText ("ESPERANDO PLAY", r.reduced (16, 34), juce::Justification::topRight); }
    }
    void mouseMove (const juce::MouseEvent& e) override { hoverX = e.position.x; repaint(); }
    void mouseExit (const juce::MouseEvent&) override { hoverX = -1; repaint(); }
    juce::String unitText (float l) const
    {
        if (l < -150) return lmui::num (l);
        if (proc.idx ("unit") == 1) { const float d = l - proc.targetLufs(); return (d > 0 ? "+" : "") + juce::String (d, 1); }
        return juce::String (l, (std::abs (l - std::round (l)) < 0.05f) ? 0 : 1);
    }
    static juce::String timeText (double s) { const int t = (int) s; return juce::String (t / 60) + ":" + juce::String (t % 60).paddedLeft ('0', 2); }
private:
    LoudMeterProcessor& proc;
    float hoverX = -1;
};

// ---------------------------------------------------------------- barras verticales
class LMBars : public juce::Component
{
public:
    explicit LMBars (LoudMeterProcessor& p) : proc (p) {}
    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        lmui::box (g, r);
        const auto acc = lmui::accent (proc.idx ("theme"));
        auto& m = proc.meter;
        auto area = r.reduced (14, 12); area.removeFromTop (24); area.removeFromBottom (36);
        lmui::caption (g, "Medidores", r.reduced (16, 10));
        const float target = proc.targetLufs();
        // escala de loudness: target+9 .. target-27  |  escala de picos: 0 .. -36 dBTP
        const float lTop = target + 9, lBot = target - 27;
        auto yl = [&] (float v) { return juce::jmap (juce::jlimit (lBot, lTop, v), lBot, lTop, area.getBottom(), area.getY()); };
        auto yp = [&] (float v) { return juce::jmap (juce::jlimit (-36.0f, 0.0f, v), -36.0f, 0.0f, area.getBottom(), area.getY()); };
        struct B { juce::String name; float v; bool peak; };
        const B bars[] = { { "M", m.momentary.load(), false }, { "S", m.shortTerm.load(), false }, { "I", m.integrated.load(), false }, { "TP L", m.tpHoldL.load(), true }, { "TP R", m.tpHoldR.load(), true } };
        const float colW = (area.getWidth() - 34) / 5.0f;
        // escala
        g.setFont (zfc::font (12.0f, false));
        for (int k = 0; k <= 36; k += 6)
        {
            const float yy = yl (lTop - k);
            g.setColour (lmui::line); g.drawHorizontalLine ((int) yy, area.getX() + 30, area.getX() + 30 + colW * 3);
            g.setColour (lmui::dim); g.drawText (juce::String ((int) std::round (lTop - k)), juce::Rectangle<float> (area.getX() - 4, yy - 7, 32, 14), juce::Justification::centredRight);
        }
        for (int i = 0; i < 5; ++i)
        {
            const auto& b = bars[i];
            auto col = juce::Rectangle<float> (area.getX() + 34 + i * colW + (i >= 3 ? 8 : 0), area.getY(), colW - 10, area.getHeight());
            g.setColour (juce::Colour (0xff0d0f12)); g.fillRoundedRectangle (col, 4);
            const float yy = b.peak ? yp (b.v) : yl (b.v);
            if (b.v > -150)
            {
                auto fillR = col.withTop (yy);
                juce::Colour c = acc;
                if (b.peak && b.v > proc.targetTp()) c = lmui::warn;
                else if (! b.peak && b.v > target + 1) c = lmui::amber;
                g.setGradientFill (juce::ColourGradient (c, 0, fillR.getY(), c.withAlpha (0.35f), 0, col.getBottom(), false)); g.fillRoundedRectangle (fillR, 4);
            }
            if (! b.peak) { g.setColour (lmui::text.withAlpha (0.7f)); g.drawHorizontalLine ((int) yl (target), col.getX() - 2, col.getRight() + 2); }
            else { g.setColour (lmui::warn.withAlpha (0.8f)); g.drawHorizontalLine ((int) yp (proc.targetTp()), col.getX() - 2, col.getRight() + 2); }
            g.setColour (lmui::text); g.setFont (zfc::font (14.0f, true)); g.drawText (b.name, juce::Rectangle<float> (col.getX() - 6, area.getBottom() + 4, col.getWidth() + 12, 16), juce::Justification::centred);
            g.setColour (lmui::dim); g.setFont (zfc::font (13.0f, false)); g.drawText (lmui::num (b.v), juce::Rectangle<float> (col.getX() - 8, area.getBottom() + 19, col.getWidth() + 16, 16), juce::Justification::centred);
        }
        g.setColour (lmui::dim); g.setFont (zfc::font (11.0f, false));
        g.drawText ("dBTP", juce::Rectangle<float> (area.getRight() - colW * 2, area.getY() - 18, colW * 2, 14), juce::Justification::centred);
    }
private:
    LoudMeterProcessor& proc;
};

// ---------------------------------------------------------------- vectorscopio + correlacion
class LMScope : public juce::Component
{
public:
    explicit LMScope (LoudMeterProcessor& p) : proc (p) {}
    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        lmui::box (g, r);
        const auto acc = lmui::accent (proc.idx ("theme"));
        auto& m = proc.meter;
        auto sq = r.withWidth (r.getHeight()).reduced (12);
        lmui::caption (g, "Estereo", r.reduced (14, 8));
        const auto c = sq.getCentre(); const float R = sq.getWidth() * 0.46f;
        g.setColour (lmui::line); g.drawEllipse (c.x - R, c.y - R, R * 2, R * 2, 1.0f);
        g.drawLine (c.x, c.y - R, c.x, c.y + R, 0.8f); g.drawLine (c.x - R, c.y, c.x + R, c.y, 0.8f);
        g.setColour (lmui::dim); g.setFont (zfc::font (11.0f, false));
        g.drawText ("M", juce::Rectangle<float> (c.x - 8, c.y - R - 2, 16, 12), juce::Justification::centred);
        g.drawText ("L", juce::Rectangle<float> (c.x - R * 0.74f - 14, c.y - R * 0.74f - 6, 12, 12), juce::Justification::centred);
        g.drawText ("R", juce::Rectangle<float> (c.x + R * 0.74f + 2, c.y - R * 0.74f - 6, 12, 12), juce::Justification::centred);
        const int end = m.scopePos.load();
        float pk = 0.05f;
        for (int k = 0; k < 1024; ++k) { const int i = (end - 1 - k + lm::Loudness::scopeLen) % lm::Loudness::scopeLen; pk = juce::jmax (pk, std::abs (m.scopeL[i]), std::abs (m.scopeR[i])); }
        const float sc = R / juce::jmax (0.3f, pk) * 0.7f;
        for (int k = 0; k < 1024; ++k)
        {
            const int i = (end - 1 - k + lm::Loudness::scopeLen) % lm::Loudness::scopeLen;
            const float l = m.scopeL[i], rr = m.scopeR[i];
            const float x = c.x + (rr - l) * 0.7071f * sc, y = c.y - (l + rr) * 0.7071f * sc;
            g.setColour (acc.withAlpha (0.55f * (1.0f - k / 1024.0f) + 0.05f)); g.fillRect (x, y, 1.6f, 1.6f);
        }
        // medidores a la derecha
        auto side = r.withTrimmedLeft (r.getHeight()).reduced (6, 30);
        auto meterRow = [&] (const juce::String& name, float v, float lo, float hi, bool warnLow, juce::String txt)
        {
            auto row = side.removeFromTop (46);
            g.setColour (lmui::dim); g.setFont (zfc::font (13.0f, true, 0.08f)); g.drawText (name, row.withHeight (16), juce::Justification::centredLeft);
            g.setColour (lmui::text); g.setFont (zfc::font (14.0f, true)); g.drawText (txt, row.withHeight (16), juce::Justification::centredRight);
            auto bar = row.withTrimmedTop (22).withHeight (8);
            g.setColour (juce::Colour (0xff0d0f12)); g.fillRoundedRectangle (bar, 4);
            const float zero = juce::jmap (0.0f, lo, hi, bar.getX(), bar.getRight());
            const float pos = juce::jmap (juce::jlimit (lo, hi, v), lo, hi, bar.getX(), bar.getRight());
            g.setColour (warnLow && v < 0 ? lmui::warn : acc);
            g.fillRoundedRectangle (juce::Rectangle<float> (juce::jmin (zero, pos), bar.getY(), std::abs (pos - zero) + 2, bar.getHeight()), 4);
            g.setColour (lmui::text); g.fillRect (pos - 1, bar.getY() - 3, 2.0f, bar.getHeight() + 6);
        };
        const float corr = m.correlation.load(), low = m.lowCorrelation.load(), w = m.width.load();
        meterRow ("CORRELACION", corr, -1, 1, true, juce::String (corr, 2));
        meterRow ("GRAVES < 150 Hz", low, -1, 1, true, low > 0.9f ? juce::String ("MONO OK") : juce::String (low, 2));
        meterRow ("ANCHO (SIDE)", w * 100.0f, 0, 50, false, juce::String (juce::roundToInt (w * 100.0f)) + " %");
    }
private:
    LoudMeterProcessor& proc;
};

// ---------------------------------------------------------------- distribucion del short-term
class LMHist : public juce::Component
{
public:
    explicit LMHist (LoudMeterProcessor& p) : proc (p) {}
    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        lmui::box (g, r);
        const auto acc = lmui::accent (proc.idx ("theme"));
        auto& m = proc.meter;
        lmui::caption (g, "Distribucion (short-term) y LRA", r.reduced (16, 10));
        auto plot = r.reduced (16, 12).withTrimmedTop (26).withTrimmedBottom (18);
        const float target = proc.targetLufs();
        const float lo = target - 24, hi = target + 8;
        auto x = [&] (float l) { return juce::jmap (juce::jlimit (lo, hi, l), lo, hi, plot.getX(), plot.getRight()); };
        int peak = 1;
        const int b0 = (int) ((lo - (float) lm::Loudness::histMin) / 0.1f), b1 = (int) ((hi - (float) lm::Loudness::histMin) / 0.1f);
        // casilleros de 0.5 LU
        std::array<int, 64> agg {};
        for (int b = juce::jmax (0, b0); b < juce::jmin (lm::Loudness::histBins, b1); ++b) { const int k = (b - b0) / 5; if (k < 64) agg[(size_t) k] += m.stHist[b].load(); }
        for (int v : agg) peak = juce::jmax (peak, v);
        if (m.lra.load() > 0.05f)
        {
            g.setColour (acc.withAlpha (0.10f)); g.fillRect (juce::Rectangle<float> (x (m.lraLow), plot.getY(), x (m.lraHigh) - x (m.lraLow), plot.getHeight()));
            g.setColour (acc.withAlpha (0.6f)); g.drawVerticalLine ((int) x (m.lraLow), plot.getY(), plot.getBottom()); g.drawVerticalLine ((int) x (m.lraHigh), plot.getY(), plot.getBottom());
        }
        const float bw = plot.getWidth() / ((hi - lo) / 0.5f);
        for (int k = 0; k < 64; ++k)
        {
            if (agg[(size_t) k] == 0) continue;
            const float h = plot.getHeight() * agg[(size_t) k] / (float) peak;
            g.setColour (acc.withAlpha (0.85f)); g.fillRect (plot.getX() + k * bw + 1, plot.getBottom() - h, bw - 2, h);
        }
        g.setColour (lmui::text.withAlpha (0.6f)); g.drawVerticalLine ((int) x (target), plot.getY(), plot.getBottom());
        g.setColour (lmui::dim); g.setFont (zfc::font (12.0f, false));
        for (float l = std::ceil (lo / 4) * 4; l <= hi; l += 4) g.drawText (juce::String ((int) l), juce::Rectangle<float> (x (l) - 20, plot.getBottom() + 2, 40, 14), juce::Justification::centred);
    }
private:
    LoudMeterProcessor& proc;
};

// ---------------------------------------------------------------- que hace cada plataforma
class LMPlatforms : public juce::Component
{
public:
    explicit LMPlatforms (LoudMeterProcessor& p) : proc (p) {}
    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        lmui::box (g, r);
        const auto acc = lmui::accent (proc.idx ("theme"));
        auto& m = proc.meter;
        const float I = m.integrated.load(), tp = m.tpMax.load();
        lmui::caption (g, "Que hace cada plataforma con tu tema (normalizacion)", r.reduced (16, 10));
        auto area = r.reduced (16, 12).withTrimmedTop (26);
        const float colW = area.getWidth() / 2.0f, rowH = area.getHeight() / 6.0f;
        for (int i = 0; i < 12; ++i)
        {
            const auto& t = lm::targets()[(size_t) i];
            auto row = juce::Rectangle<float> (area.getX() + (i / 6) * colW, area.getY() + (i % 6) * rowH, colW - 12, rowH - 4);
            const bool sel = proc.idx ("target") == i;
            if (sel) { g.setColour (acc.withAlpha (0.12f)); g.fillRoundedRectangle (row, 5); }
            g.setColour (sel ? acc : lmui::text); g.setFont (zfc::font (16.0f, true));
            g.drawText (t.name, row.withWidth (170).withTrimmedLeft (8), juce::Justification::centredLeft);
            g.setColour (lmui::dim); g.setFont (zfc::font (14.0f, false));
            g.drawText (juce::String (t.lufs, 0) + " / " + juce::String (t.tp, 1), row.withTrimmedLeft (172).withWidth (80), juce::Justification::centredLeft);
            juce::String act; juce::Colour col = lmui::dim;
            if (I > -100)
            {
                const double gn = lm::Loudness::platformGain (I, tp, t.lufs, t.tp, t.raises);
                if (std::abs (gn) < 0.1) { act = "sin cambio"; col = acc; }
                else if (gn < 0) { act = "baja " + juce::String (-gn, 1) + " dB"; col = gn < -4 ? lmui::amber : lmui::text; }
                else { act = "sube " + juce::String (gn, 1) + " dB"; col = lmui::text; }
            }
            else act = "midiendo...";
            g.setColour (col); g.setFont (zfc::font (16.0f, true));
            g.drawText (act, row.withTrimmedLeft (256).withTrimmedRight (40), juce::Justification::centredLeft);
            if (tp > t.tp && tp > -150) { g.setColour (lmui::warn); g.setFont (zfc::font (13.0f, true)); g.drawText ("PICO", row.withTrimmedRight (6), juce::Justification::centredRight); }
        }
    }
    void mouseUp (const juce::MouseEvent& e) override
    {
        auto area = getLocalBounds().toFloat().reduced (16, 12).withTrimmedTop (26);
        const int col = e.position.x < area.getCentreX() ? 0 : 1, row = (int) ((e.position.y - area.getY()) / (area.getHeight() / 6.0f));
        if (row >= 0 && row < 6) proc.setParam ("target", (float) (col * 6 + row));
    }
private:
    LoudMeterProcessor& proc;
};

// ---------------------------------------------------------------- editor
class LoudMeterEditor : public hk::ScaledEditor, private juce::Timer
{
public:
    explicit LoudMeterEditor (LoudMeterProcessor& p) : hk::ScaledEditor (p), proc (p), look (pal), graph (p), bars (p), scope (p), hist (p), plats (p)
    {
        pal.text = lmui::text; pal.dim = lmui::dim; pal.panel = lmui::panel2; pal.line = lmui::line.brighter (0.2f); pal.knobStyle = 0; pal.lightUI = false;
        pal.font = [] (float h, bool b) { return zfc::font (h, b); };
        pal.labelFont = [] (float h, bool b) { return zfc::font (h, b); };
        updateAccent();
        setLookAndFeel (&look);
        auto& st = proc.apvts;
        for (auto id : { "target", "mode", "measure", "view", "range", "unit", "theme" }) { auto* c = combos.add (new hk::Combo (st, id)); content.addAndMakeVisible (c); }
        custom = std::make_unique<hk::HSlider> (st, "custom", pal, ""); custom->labelW = 0; custom->valueW = 84; content.addAndMakeVisible (*custom);
        ceiling = std::make_unique<hk::HSlider> (st, "ceiling", pal, ""); ceiling->labelW = 0; ceiling->valueW = 84; content.addAndMakeVisible (*ceiling);
        autoReset = std::make_unique<hk::Switch> (st, "autoReset", pal); content.addAndMakeVisible (*autoReset);
        auto btn = [this] (hk::Btn& b, const juce::String& label, std::function<bool()> isOn, std::function<void()> click)
        {
            b.onClick = std::move (click);
            b.draw = [this, label, isOn] (juce::Graphics& g, juce::Rectangle<float> r, bool h, bool) { lmui::button (g, r, h, isOn ? isOn() : false, lmui::accent (proc.idx ("theme"))); g.setColour (lmui::text); g.setFont (zfc::font (17.0f, true, 0.12f)); g.drawText (label, r, juce::Justification::centred); };
            content.addAndMakeVisible (b);
        };
        btn (presetB, "PRESETS", nullptr, [this] { presetMenu(); });
        btn (pauseB, "PAUSE", [this] { return proc.on ("pause"); }, [this] { proc.setParam ("pause", proc.on ("pause") ? 0.0f : 1.0f); });
        btn (resetB, "RESET", nullptr, [this] { proc.resetRequest = true; });
        btn (exportB, "EXPORT", nullptr, [this] { auto f = proc.exportReport (this); if (f.existsAsFile()) f.revealToUser(); });
        exportB.setTooltip ("Guarda un reporte (.txt con historia y tabla de plataformas) y una captura (.png) en Documentos/zerofive/LOUDMETER Reports");
        resetB.setTooltip ("Empieza la medicion de cero");
        for (auto* c : { (juce::Component*) &graph, (juce::Component*) &bars, (juce::Component*) &scope, (juce::Component*) &hist, (juce::Component*) &plats }) content.addAndMakeVisible (c);
        tooltip = std::make_unique<juce::TooltipWindow> (this, 600);
        custom->setVisible (proc.idx ("target") == 12);
        finishSetup();
        startTimerHz (25);
    }
    ~LoudMeterEditor() override { setLookAndFeel (nullptr); }

    void paintContent (juce::Graphics& g) override
    {
        const auto acc = lmui::accent (proc.idx ("theme"));
        g.fillAll (lmui::bg);
        g.setGradientFill (juce::ColourGradient (acc.withAlpha (0.06f), 800, 0, juce::Colours::transparentBlack, 800, 400, true)); g.fillRect (0, 0, W, 420);
        // logo
        g.setColour (lmui::dim); g.setFont (zfc::font (18.0f, true, 0.3f)); g.drawText ("ZF", juce::Rectangle<float> (24, 14, 60, 24), juce::Justification::centredLeft);
        g.setColour (lmui::text); g.setFont (zfc::font (46.0f, true, 0.06f)); g.drawText ("LOUDMETER", juce::Rectangle<float> (58, 6, 300, 50), juce::Justification::centredLeft);
        g.setColour (acc); g.fillRect (60.0f, 58.0f, 46.0f, 3.0f);
        g.setColour (lmui::dim); g.setFont (zfc::font (14.0f, true, 0.16f)); g.drawText ("BS.1770-4  /  EBU R128  /  TRUE PEAK X4", juce::Rectangle<float> (114, 50, 360, 18), juce::Justification::centredLeft);
        // etiquetas de los controles
        const char* labs[] = { "Objetivo", "Canales", "Medir", "Historia", "Rango", "Unidades", "Color" };
        for (int i = 0; i < combos.size(); ++i) lmui::caption (g, labs[i], combos[i]->getBounds().toFloat().translated (0, -20).withHeight (18));
        lmui::caption (g, proc.idx ("target") == 12 ? "Objetivo propio" : "Objetivo (LUFS)", custom->getBounds().toFloat().translated (0, -20).withHeight (18));
        if (proc.idx ("target") != 12)
        {
            g.setColour (lmui::text); g.setFont (zfc::font (22.0f, true));
            g.drawText (juce::String (proc.targetLufs(), 0) + " LUFS", custom->getBounds().toFloat(), juce::Justification::centredLeft);
        }
        lmui::caption (g, "Techo true peak", ceiling->getBounds().toFloat().translated (0, -20).withHeight (18));
        lmui::caption (g, "Auto reset", autoReset->getBounds().toFloat().translated (0, -20).withHeight (18).withWidth (130));

        // tiles
        auto& m = proc.meter;
        const float target = proc.targetLufs(), I = m.integrated.load(), tp = m.tpMax.load(), S = m.shortTerm.load();
        auto big = bigTile.toFloat();
        lmui::box (g, big, 14);
        lmui::caption (g, "Integrado", big.reduced (20, 14));
        g.setColour (lmui::dim); g.setFont (zfc::font (15.0f, true, 0.1f));
        g.drawText (LMGraph::timeText (m.seconds.load()), big.reduced (20, 14), juce::Justification::topRight);
        const bool lu = proc.idx ("unit") == 1;
        juce::String iv = I < -150 ? juce::String (juce::CharPointer_UTF8 ("\xe2\x80\x94")) : juce::String (lu ? I - target : I, 1);
        if (lu && I > -150 && I - target > 0) iv = "+" + iv;
        g.setColour (lmui::text); g.setFont (zfc::font (104.0f, true, -0.01f));
        g.drawText (iv, big.reduced (20, 0).withTrimmedTop (30).withHeight (100), juce::Justification::centredLeft);
        g.setColour (lmui::dim); g.setFont (zfc::font (24.0f, true, 0.08f));
        g.drawText (lu ? "LU" : "LUFS", big.reduced (24, 0).withTrimmedTop (40).withHeight (40), juce::Justification::centredRight);
        if (I > -150)
        {
            const float d = I - target;
            juce::Colour c = std::abs (d) <= 1.0f ? acc : (d > 0 ? lmui::amber : lmui::dim.brighter (0.4f));
            juce::String msg = std::abs (d) <= 1.0f ? juce::String ("EN EL OBJETIVO") : (d > 0 ? juce::String ("MAS FUERTE QUE ") : juce::String ("MAS BAJO QUE ")) + proc.targetName().toUpperCase();
            if (std::abs (d) <= 1.0f) msg << "  (" << proc.targetName().toUpperCase() << ")";
            auto badge = juce::Rectangle<float> (big.getX() + 20, big.getBottom() - 46, big.getWidth() - 40, 30);
            g.setColour (c.withAlpha (0.14f)); g.fillRoundedRectangle (badge, 6);
            g.setColour (c); g.setFont (zfc::font (16.0f, true, 0.08f));
            g.drawText ((d > 0 ? "+" : "") + juce::String (d, 1) + " LU   " + msg, badge.reduced (12, 0), juce::Justification::centredLeft);
        }
        struct T { juce::String name, value, unit; juce::Colour col; };
        auto lv = [&] (float v) { if (v < -150) return lmui::num (v); return lu ? ((v - target > 0 ? "+" : "") + juce::String (v - target, 1)) : juce::String (v, 1); };
        const juce::String uL = lu ? "LU" : "LUFS";
        const float psr = (S > -150 && m.tpHoldL.load() > -150) ? juce::jmax (m.tpHoldL.load(), m.tpHoldR.load()) - S : -200.0f;
        const T tiles[] = {
            { "Short-term", lv (S), uL, S > target + 1 ? lmui::amber : lmui::text },
            { "Momentaneo", lv (m.momentary.load()), uL, lmui::text },
            { "Rango (LRA)", lmui::num (m.lra.load() > 0 ? m.lra.load() : -200.0f), "LU", lmui::text },
            { m.overCount.load() > 0 ? "TP max  " + juce::String (m.overCount.load() / 10.0, 1) + " s arriba" : juce::String ("True peak max"), lmui::num (tp), "dBTP", tp > proc.targetTp() ? lmui::warn : lmui::text },
            { "Max momentaneo", lv (m.maxMomentary.load()), uL, lmui::text },
            { "Max short-term", lv (m.maxShort.load()), uL, lmui::text },
            { "PLR (pico - I)", (I > -150 && tp > -150) ? juce::String (tp - I, 1) : lmui::num (-200), "LU", (I > -150 && tp - I < 7) ? lmui::amber : lmui::text },
            { "PSR (pico - S)", psr > -150 ? juce::String (psr, 1) : lmui::num (-200), "LU", (psr > -150 && psr < 6) ? lmui::amber : lmui::text },
        };
        for (int i = 0; i < 8; ++i)
        {
            auto t = juce::Rectangle<float> ((float) bigTile.getX() + (i % 2) * 230.0f, (float) bigTile.getBottom() + 12 + (i / 2) * 82.0f, 220, 74);
            lmui::box (g, t, 10);
            lmui::caption (g, tiles[i].name, t.reduced (14, 10));
            g.setColour (tiles[i].col); g.setFont (zfc::font (36.0f, true));
            g.drawText (tiles[i].value, t.reduced (14, 0).withTrimmedTop (26), juce::Justification::centredLeft);
            g.setColour (lmui::dim); g.setFont (zfc::font (14.0f, true, 0.08f));
            g.drawText (tiles[i].unit, t.reduced (14, 0).withTrimmedTop (34), juce::Justification::centredRight);
        }
    }

    void layoutContent() override
    {
        presetB.setBounds (1040, 16, 130, 44); pauseB.setBounds (1184, 16, 120, 44); resetB.setBounds (1318, 16, 120, 44); exportB.setBounds (1452, 16, 128, 44);
        const int y = 104, h = 34;
        combos[0]->setBounds (20, y, 220, h);
        custom->setBounds (256, y, 200, h);
        ceiling->setBounds (472, y, 200, h);
        combos[1]->setBounds (690, y, 120, h);
        combos[2]->setBounds (826, y, 150, h);
        autoReset->setBounds (992, y + 3, 60, 28);
        combos[3]->setBounds (1096, y, 110, h);
        combos[4]->setBounds (1222, y, 100, h);
        combos[5]->setBounds (1338, y, 140, h);
        combos[6]->setBounds (1494, y, 86, h);
        bigTile = { 20, 156, 450, 176 };
        graph.setBounds (486, 156, 750, 516);
        bars.setBounds (1252, 156, 328, 306);
        scope.setBounds (1252, 472, 328, 200);
        plats.setBounds (20, 688, 1060, 196);
        hist.setBounds (1096, 688, 484, 196);
    }

private:
    LoudMeterProcessor& proc;
    hk::Palette pal;
    hk::Look look;
    juce::OwnedArray<hk::Combo> combos;
    std::unique_ptr<hk::HSlider> custom, ceiling;
    std::unique_ptr<hk::Switch> autoReset;
    hk::Btn presetB, pauseB, resetB, exportB;
    LMGraph graph; LMBars bars; LMScope scope; LMHist hist; LMPlatforms plats;
    std::unique_ptr<juce::TooltipWindow> tooltip;
    juce::Rectangle<int> bigTile;
    int lastTheme = -1;

    void updateAccent()
    {
        pal.accent = lmui::accent (proc.idx ("theme")); pal.accentText = juce::Colours::black; pal.pointer = pal.accent;
        look.refresh();
    }
    void timerCallback() override
    {
        if (proc.idx ("theme") != lastTheme) { lastTheme = proc.idx ("theme"); updateAccent(); }
        custom->setVisible (proc.idx ("target") == 12);
        content.repaint();
    }
    void presetMenu()
    {
        juce::PopupMenu m;
        for (int i = 0; i < (int) proc.factory.size(); ++i) m.addItem (1 + i, proc.factory[(size_t) i].category + "  -  " + proc.factory[(size_t) i].name, true, proc.currentName == proc.factory[(size_t) i].name);
        m.showMenuAsync (juce::PopupMenu::Options().withParentComponent (this), [this] (int r) { if (r > 0) { proc.applyFactory (r - 1); proc.resetRequest = true; } });
    }
};
