#pragma once
#include "Processor.h"
#include "HustleKit.h"
#include "ZFCustomUI.h"

// =====================================================================================
//  HUSTLE ABYSS — interfaz negra y blanca: serif editorial, bordes ornamentales finos,
//  perillas de metal negro con indicador blanco, textura vintage sutil. Sin colores.
// =====================================================================================
namespace abui
{
    const juce::Colour black { 0xff000000 }, charcoal { 0xff111111 }, graphite { 0xff1c1c1c }, ivory { 0xffe8e5de }, white { 0xffffffff }, grey { 0xff777777 };

    inline juce::Font serif (float h, bool bold = false, float kern = 0.0f) { return zfc::serif (h, bold, kern); }
    inline void spaced (juce::Graphics& g, const juce::String& t, juce::Rectangle<float> r, float h, float kern, juce::Justification j = juce::Justification::centredLeft, bool bold = false)
    { g.setFont (serif (h, bold, kern)); g.drawText (t, r, j); }

    // flor pequeña de esquina
    inline void flourish (juce::Graphics& g, juce::Point<float> c, float s, int quadrant)
    {
        const float sx = (quadrant == 1 || quadrant == 2) ? -1.0f : 1.0f, sy = (quadrant >= 2) ? -1.0f : 1.0f;
        juce::Path p;
        p.startNewSubPath (c.x, c.y + sy * s * 1.6f); p.lineTo (c.x, c.y); p.lineTo (c.x + sx * s * 1.6f, c.y);
        p.startNewSubPath (c.x + sx * s * 0.35f, c.y + sy * s * 0.35f);
        p.cubicTo (c.x + sx * s * 1.0f, c.y + sy * s * 0.2f, c.x + sx * s * 0.9f, c.y + sy * s * 0.9f, c.x + sx * s * 0.45f, c.y + sy * s * 0.8f);
        g.strokePath (p, juce::PathStrokeType (0.9f));
    }

    inline void panel (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& title = {}, bool centredTitle = false)
    {
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff101010), r.getX(), r.getY(), juce::Colour (0xff070707), r.getX(), r.getBottom(), false));
        g.fillRect (r);
        g.setColour (juce::Colour (0xff2e2e2e)); g.drawRect (r, 1.0f);
        g.setColour (juce::Colour (0xff1a1a1a)); g.drawRect (r.reduced (4), 1.0f);
        g.setColour (juce::Colour (0xff5a5a5a));
        const float s = 6;
        flourish (g, { r.getX() + 4, r.getY() + 4 }, s, 0); flourish (g, { r.getRight() - 4, r.getY() + 4 }, s, 1);
        flourish (g, { r.getX() + 4, r.getBottom() - 4 }, s, 3); flourish (g, { r.getRight() - 4, r.getBottom() - 4 }, s, 2);
        if (title.isNotEmpty())
        {
            g.setColour (ivory);
            spaced (g, title, r.reduced (22, 10).withHeight (26), 21.0f, 0.18f, centredTitle ? juce::Justification::centred : juce::Justification::centredLeft);
        }
    }
    inline void boxBtn (juce::Graphics& g, juce::Rectangle<float> r, bool on, bool hover)
    {
        g.setColour (on ? juce::Colour (0xff2a2a2a) : (hover ? juce::Colour (0xff181818) : juce::Colour (0xff0c0c0c))); g.fillRect (r);
        g.setColour (on ? ivory.withAlpha (0.8f) : juce::Colour (0xff3a3a3a)); g.drawRect (r, 1.0f);
    }
    inline void ornamentLine (juce::Graphics& g, float x0, float x1, float y, bool flip)
    {
        g.drawLine (x0, y, x1, y, 0.9f);
        const float cx = flip ? x0 + (x1 - x0) * 0.2f : x1 - (x1 - x0) * 0.2f;
        juce::Path p;
        p.addEllipse (cx - 3, y - 3, 6, 6);
        p.startNewSubPath (cx - 22, y); p.cubicTo (cx - 14, y - 10, cx - 6, y - 10, cx - 3, y - 2);
        p.startNewSubPath (cx + 22, y); p.cubicTo (cx + 14, y + 10, cx + 6, y + 10, cx + 3, y + 2);
        p.startNewSubPath (cx - 22, y); p.cubicTo (cx - 14, y + 8, cx - 6, y + 8, cx - 3, y + 2);
        p.startNewSubPath (cx + 22, y); p.cubicTo (cx + 14, y - 8, cx + 6, y - 8, cx + 3, y - 2);
        g.strokePath (p, juce::PathStrokeType (0.9f));
        juce::Path d; const float ex = flip ? x1 : x0; d.addStar ({ ex, y }, 4, 1.5f, 4.0f); g.fillPath (d);
    }

    // textura de fondo: grano, rayas finas y vineta
    inline juce::Image texture (int w, int h)
    {
        juce::Image img (juce::Image::ARGB, w, h, true);
        juce::Graphics t (img);
        t.fillAll (juce::Colours::black);
        juce::Random r (9);
        for (int i = 0; i < 26000; ++i) { t.setColour (juce::Colours::white.withAlpha (0.018f * r.nextFloat())); t.fillRect (r.nextFloat() * w, r.nextFloat() * h, 1.2f, 1.2f); }
        for (int i = 0; i < 140; ++i)
        {
            const float x = r.nextFloat() * w, y = r.nextFloat() * h, l = 20 + r.nextFloat() * 160, a = (r.nextFloat() - 0.5f) * 1.2f;
            t.setColour (juce::Colours::white.withAlpha (0.012f + 0.02f * r.nextFloat()));
            t.drawLine (x, y, x + std::cos (a) * l, y + std::sin (a) * l, 0.6f);
        }
        t.setGradientFill (juce::ColourGradient (juce::Colours::transparentBlack, w * 0.5f, h * 0.45f, juce::Colours::black.withAlpha (0.75f), 0, 0, true));
        t.fillRect (0, 0, w, h);
        return img;
    }
}

// ---------------------------------------------------------------- teclado
class AbyssKeyboard : public juce::MidiKeyboardComponent
{
public:
    explicit AbyssKeyboard (juce::MidiKeyboardState& s) : juce::MidiKeyboardComponent (s, juce::MidiKeyboardComponent::horizontalKeyboard)
    {
        setScrollButtonsVisible (false); setAvailableRange (24, 96); setBlackNoteLengthProportion (0.62f);
        setColour (juce::MidiKeyboardComponent::keyDownOverlayColourId, juce::Colours::transparentBlack);
        setColour (juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId, juce::Colours::transparentBlack);
        setWantsKeyboardFocus (false);
    }
    void resized() override { juce::MidiKeyboardComponent::resized(); setKeyWidth ((float) getWidth() / 43.0f); }
    void drawWhiteNote (int note, juce::Graphics& g, juce::Rectangle<float> a, bool down, bool over, juce::Colour, juce::Colour) override
    {
        auto r = a.reduced (0.6f, 0);
        g.setGradientFill (juce::ColourGradient (down ? juce::Colour (0xffb9b5ac) : juce::Colour (0xfff3f0e8), r.getX(), r.getY(), down ? juce::Colour (0xff8e8a82) : juce::Colour (0xffcfcbc2), r.getX(), r.getBottom(), false));
        g.fillRect (r);
        if (over && ! down) { g.setColour (juce::Colours::white.withAlpha (0.25f)); g.fillRect (r); }
        g.setColour (juce::Colour (0xff3a3835)); g.drawRect (r, 0.8f);
        g.setColour (juce::Colours::black.withAlpha (0.25f)); g.fillRect (r.withHeight (5));
        if (note % 12 == 0) { g.setColour (juce::Colour (0xff6a665e)); g.setFont (abui::serif (12.0f)); g.drawText ("C" + juce::String (note / 12 - 1), r.withTrimmedTop (r.getHeight() - 20), juce::Justification::centred); }
    }
    void drawBlackNote (int, juce::Graphics& g, juce::Rectangle<float> a, bool down, bool over, juce::Colour) override
    {
        auto r = a.reduced (1.0f, 0).withTrimmedBottom (2);
        g.setColour (juce::Colours::black.withAlpha (0.5f)); g.fillRect (r.translated (1.5f, 2.0f));
        g.setGradientFill (juce::ColourGradient (down ? juce::Colour (0xff3a3a3a) : juce::Colour (0xff1c1c1c), r.getX(), r.getY(), juce::Colour (0xff050505), r.getX(), r.getBottom(), false));
        g.fillRect (r);
        g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (over ? 0.22f : 0.13f), r.getX(), r.getY(), juce::Colours::transparentWhite, r.getX(), r.getY() + r.getHeight() * 0.7f, false));
        g.fillRect (r.reduced (r.getWidth() * 0.18f, 2).withTrimmedBottom (r.getHeight() * 0.15f));
    }
};

// ---------------------------------------------------------------- ruedas de pitch y mod
class AbyssWheel : public juce::Component, private juce::Timer
{
public:
    AbyssWheel (AbyssProcessor& p, juce::String id, bool spring, juce::String label) : proc (p), pid (std::move (id)), springBack (spring), name (std::move (label)) { startTimerHz (30); }
    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        auto slot = r.withTrimmedBottom (26).reduced (10, 6);
        g.setColour (juce::Colour (0xff050505)); g.fillRoundedRectangle (slot, 4);
        g.setColour (juce::Colour (0xff2e2e2e)); g.drawRoundedRectangle (slot, 4, 1.0f);
        auto w = slot.reduced (5, 6);
        auto* prm = proc.apvts.getParameter (pid);
        const float v = prm->getValue();
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff1a1a1a), w.getX(), w.getY(), juce::Colour (0xff2c2c2c), w.getCentreX(), w.getY(), true)); g.fillRoundedRectangle (w, 3);
        for (int i = 0; i < 16; ++i)
        {
            const float y = w.getY() + std::fmod ((float) i / 16.0f + (1.0f - v) * 0.4f, 1.0f) * w.getHeight();
            g.setColour (juce::Colours::white.withAlpha (0.05f + 0.1f * std::sin ((y - w.getY()) / w.getHeight() * 3.14f))); g.drawHorizontalLine ((int) y, w.getX() + 2, w.getRight() - 2);
        }
        const float y = w.getBottom() - v * w.getHeight();
        g.setColour (juce::Colours::white.withAlpha (0.85f)); g.fillRect (w.getX() + 2, y - 2, w.getWidth() - 4, 4.0f);
        g.setGradientFill (juce::ColourGradient (juce::Colours::black.withAlpha (0.7f), w.getX(), w.getY(), juce::Colours::transparentBlack, w.getX(), w.getY() + 26, false)); g.fillRect (w.withHeight (26));
        g.setGradientFill (juce::ColourGradient (juce::Colours::transparentBlack, w.getX(), w.getBottom() - 26, juce::Colours::black.withAlpha (0.7f), w.getX(), w.getBottom(), false)); g.fillRect (w.withTop (w.getBottom() - 26));
        g.setColour (abui::ivory); abui::spaced (g, name, r.withTop (r.getBottom() - 24), 14.0f, 0.12f, juce::Justification::centred);
    }
    void mouseDown (const juce::MouseEvent& e) override { startV = proc.apvts.getParameter (pid)->getValue(); startY = e.position.y; proc.apvts.getParameter (pid)->beginChangeGesture(); }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        auto* p = proc.apvts.getParameter (pid);
        p->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, startV - (e.position.y - startY) / (float) (getHeight() - 40)));
        repaint();
    }
    void mouseUp (const juce::MouseEvent&) override
    {
        auto* p = proc.apvts.getParameter (pid);
        if (springBack) p->setValueNotifyingHost (0.5f);
        p->endChangeGesture(); repaint();
    }
    void timerCallback() override { repaint(); }
private:
    AbyssProcessor& proc; juce::String pid; bool springBack; juce::String name; float startV = 0, startY = 0;
};

// ---------------------------------------------------------------- navegador de presets
class AbyssBrowser : public juce::Component
{
public:
    explicit AbyssBrowser (AbyssProcessor& p) : proc (p) {}
    std::function<void (int)> onLoad;
    std::function<void (const juce::String&)> onLoadUser;
    juce::String search; juce::StringArray tagFilters; bool favOnly = false;
    juce::String category;   // vacio = lista de categorias
    int scroll = 0;
    struct Row { juce::String text, right; int preset = -1; int kind = 0; juce::String cat; };   // kind: 0 categoria, 1 preset, 2 volver, 3 usuario, 4 especial
    std::vector<Row> rows;

    juce::StringArray favs() const { juce::StringArray s; s.addLines (proc.favFile().loadFileAsString()); s.removeEmptyStrings(); return s; }
    void toggleFav (const juce::String& n) { auto f = favs(); if (f.contains (n)) f.removeString (n); else f.add (n); proc.favFile().replaceWithText (f.joinIntoString ("\n")); rebuild(); }

    bool matches (int i) const
    {
        const auto& fp = proc.factory[(size_t) i]; const auto& m = proc.meta[(size_t) i];
        if (search.isNotEmpty())
        {
            const auto hay = (fp.name + " " + fp.category + " " + m.tags + " " + m.desc).toLowerCase();
            for (auto& w : juce::StringArray::fromTokens (search.toLowerCase(), " ", "")) if (w.isNotEmpty() && ! hay.contains (w)) return false;
        }
        for (auto& t : tagFilters) if (! m.tags.contains (t)) return false;
        return true;
    }
    void rebuild()
    {
        rows.clear();
        const auto f = favs();
        const bool filtering = search.isNotEmpty() || ! tagFilters.isEmpty() || favOnly;
        if (filtering)
        {
            for (int i = 0; i < (int) proc.factory.size(); ++i)
                if (matches (i) && (! favOnly || f.contains (proc.factory[(size_t) i].name))) rows.push_back ({ proc.factory[(size_t) i].name, proc.factory[(size_t) i].category.substring (0, 8), i, 1, {} });
            if (favOnly) for (auto& u : proc.userPresets()) if (f.contains (u)) rows.push_back ({ u, "User", -1, 3, {} });
            if (rows.empty()) rows.push_back ({ "Sin resultados", {}, -1, 4, {} });
        }
        else if (category.isEmpty())
        {
            for (auto& c : proc.categories())
            {
                int n = 0; for (auto& fp : proc.factory) n += fp.category == c;
                rows.push_back ({ c, "(" + juce::String (n) + ")", -1, 0, c });
            }
            rows.push_back ({ "Recent", {}, -1, 0, "__recent" });
            rows.push_back ({ "User Presets", "(" + juce::String (proc.userPresets().size()) + ")", -1, 0, "__user" });
        }
        else
        {
            rows.push_back ({ juce::String (juce::CharPointer_UTF8 ("\xe2\x80\xb9  ")) + (category.startsWith ("__") ? (category == "__user" ? "User Presets" : "Recent") : category), {}, -1, 2, {} });
            if (category == "__user") for (auto& u : proc.userPresets()) rows.push_back ({ u, {}, -1, 3, {} });
            else if (category == "__recent")
            {
                juce::StringArray r; r.addLines (proc.recentFile().loadFileAsString()); r.removeEmptyStrings();
                for (auto& n : r) { for (int i = 0; i < (int) proc.factory.size(); ++i) if (proc.factory[(size_t) i].name == n) { rows.push_back ({ n, {}, i, 1, {} }); break; } }
            }
            else for (int i = 0; i < (int) proc.factory.size(); ++i) if (proc.factory[(size_t) i].category == category) rows.push_back ({ proc.factory[(size_t) i].name, f.contains (proc.factory[(size_t) i].name) ? juce::String (juce::CharPointer_UTF8 ("\xe2\x98\x85")) : juce::String(), i, 1, {} });
        }
        scroll = juce::jlimit (0, juce::jmax (0, (int) rows.size() - visibleRows()), scroll);
        repaint();
    }
    int rowH() const { return 34; }
    int visibleRows() const { return juce::jmax (1, getHeight() / rowH()); }
    void showPresetCategory (int presetIndex)
    {
        if (! juce::isPositiveAndBelow (presetIndex, (int) proc.factory.size())) return;
        category = proc.factory[(size_t) presetIndex].category; rebuild();
        for (int i = 0; i < (int) rows.size(); ++i) if (rows[(size_t) i].preset == presetIndex) { scroll = juce::jlimit (0, juce::jmax (0, (int) rows.size() - visibleRows()), i - visibleRows() / 2); break; }
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        const int vr = visibleRows();
        for (int k = 0; k < vr && scroll + k < (int) rows.size(); ++k)
        {
            const auto& row = rows[(size_t) (scroll + k)];
            auto r = juce::Rectangle<float> (0, (float) (k * rowH()), (float) getWidth(), (float) rowH() - 2);
            const bool cur = (row.kind == 1 && row.preset == proc.getCurrentProgram() && proc.currentName == row.text) || (row.kind == 3 && proc.currentName == row.text);
            const bool hov = k == hover;
            if (cur || hov) { g.setColour (cur ? juce::Colour (0xff262626) : juce::Colour (0xff151515)); g.fillRect (r); g.setColour (juce::Colour (0xff3a3a3a)); g.drawRect (r, 0.8f); }
            g.setColour (abui::ivory.withAlpha (row.kind == 4 ? 0.4f : 0.92f));
            float x = 10;
            if (row.kind == 0)
            {
                // carpeta
                juce::Path p; const float fy = r.getCentreY();
                p.startNewSubPath (x, fy + 7); p.lineTo (x, fy - 7); p.lineTo (x + 7, fy - 7); p.lineTo (x + 9, fy - 4); p.lineTo (x + 20, fy - 4); p.lineTo (x + 20, fy + 7); p.closeSubPath();
                g.strokePath (p, juce::PathStrokeType (1.1f)); x += 32;
            }
            else if (row.kind == 1 || row.kind == 3) x += 6;
            g.setFont (abui::serif (row.kind == 0 ? 19.0f : 18.0f, false));
            g.drawFittedText (row.text, juce::Rectangle<int> ((int) x, (int) r.getY(), getWidth() - (int) x - 52, (int) r.getHeight()), juce::Justification::centredLeft, 1);
            g.setColour (abui::ivory.withAlpha (0.55f)); g.setFont (abui::serif (16.0f, false));
            g.drawText (row.right, r.withTrimmedRight (8), juce::Justification::centredRight);
        }
        if ((int) rows.size() > vr)
        {
            const float h = (float) getHeight(), th = juce::jmax (24.0f, h * vr / (float) rows.size()), ty = (h - th) * scroll / (float) juce::jmax (1, (int) rows.size() - vr);
            g.setColour (juce::Colour (0xff3a3a3a)); g.fillRect ((float) getWidth() - 3, ty, 2.0f, th);
        }
    }
    int rowAt (juce::Point<float> p) const { const int k = (int) (p.y / rowH()); return scroll + k < (int) rows.size() ? scroll + k : -1; }
    void mouseMove (const juce::MouseEvent& e) override { const int h = (int) (e.position.y / rowH()); if (h != hover) { hover = h; repaint(); } }
    void mouseExit (const juce::MouseEvent&) override { hover = -1; repaint(); }
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w) override { scroll = juce::jlimit (0, juce::jmax (0, (int) rows.size() - visibleRows()), scroll - (int) std::round (w.deltaY * 8.0f)); repaint(); }
    void mouseUp (const juce::MouseEvent& e) override
    {
        const int i = rowAt (e.position); if (i < 0) return;
        auto row = rows[(size_t) i];
        if (e.mods.isPopupMenu() && (row.kind == 1 || row.kind == 3))
        {
            juce::PopupMenu m; const bool f = favs().contains (row.text);
            m.addItem (1, f ? "Quitar de favoritos" : "Agregar a favoritos");
            if (row.kind == 1 && row.preset >= 0) { m.addSeparator(); m.addSectionHeader (proc.meta[(size_t) row.preset].desc); }
            m.showMenuAsync (juce::PopupMenu::Options(), [this, row] (int r) { if (r == 1) toggleFav (row.text); });
            return;
        }
        if (row.kind == 0) { category = row.cat; scroll = 0; rebuild(); }
        else if (row.kind == 2) { category = {}; scroll = 0; rebuild(); }
        else if (row.kind == 1 && onLoad) onLoad (row.preset);
        else if (row.kind == 3 && onLoadUser) onLoadUser (row.text);
        repaint();
    }
private:
    AbyssProcessor& proc;
    int hover = -1;
};

// ---------------------------------------------------------------- visualizacion principal (osciloscopio + espectro)
class AbyssScope : public juce::Component
{
public:
    explicit AbyssScope (AbyssProcessor& p) : proc (p) {}
    juce::String line1, line2;
    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        g.setColour (juce::Colour (0xff030303)); g.fillRect (r);
        // marmol oscuro (vetas finas)
        if (marble.isNull() || marble.getWidth() != getWidth()) marble = makeMarble (getWidth(), getHeight());
        g.drawImageAt (marble, 0, 0);
        g.setColour (juce::Colours::white.withAlpha (0.05f));
        for (int i = 1; i < 8; ++i) g.drawVerticalLine ((int) (r.getWidth() * i / 8), 0, r.getHeight());
        g.drawHorizontalLine ((int) r.getCentreY(), 0, r.getWidth());
        // onda: busca un cruce por cero para que quede quieta
        const int N = (int) proc.scope.size(); const int end = proc.scopePos.load();
        int startIdx = (end - 700 + N) % N;
        for (int k = 0; k < 300; ++k) { const int a = (startIdx + k) % N, b = (startIdx + k + 1) % N; if (proc.scope[(size_t) a] <= 0 && proc.scope[(size_t) b] > 0) { startIdx = a; break; } }
        juce::Path p;
        const int len = 360;
        float peak = 0.05f; for (int k = 0; k < len; ++k) peak = juce::jmax (peak, std::abs (proc.scope[(size_t) ((startIdx + k) % N)]));
        const float sc = 0.42f / juce::jmax (0.25f, peak);
        for (int k = 0; k < len; ++k)
        {
            const float x = r.getWidth() * k / (float) (len - 1), y = r.getCentreY() - proc.scope[(size_t) ((startIdx + k) % N)] * r.getHeight() * sc;
            if (k == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
        }
        g.setColour (juce::Colours::white.withAlpha (0.08f)); g.strokePath (p, juce::PathStrokeType (6.0f, juce::PathStrokeType::curved));
        g.setColour (juce::Colours::white.withAlpha (0.9f)); g.strokePath (p, juce::PathStrokeType (1.4f, juce::PathStrokeType::curved));
        g.setColour (abui::ivory.withAlpha (0.85f));
        g.setFont (abui::serif (22.0f, false)); zfu::italicText (g, line1, r.reduced (18, 10).withHeight (28), juce::Justification::topLeft, 0.18f);
        g.setColour (abui::ivory.withAlpha (0.5f)); g.setFont (abui::serif (16.0f, false));
        g.drawFittedText (line2, r.reduced (18, 10).withTrimmedTop (30).withHeight (22).toNearestInt(), juce::Justification::topLeft, 1);
        g.setColour (abui::ivory.withAlpha (0.45f)); g.setFont (abui::serif (14.0f, false));
        g.drawText ("VOICES " + juce::String (proc.activeVoices.load()), r.reduced (16, 8), juce::Justification::bottomRight);
    }
private:
    AbyssProcessor& proc;
    juce::Image marble;
    static juce::Image makeMarble (int w, int h)
    {
        juce::Image img (juce::Image::ARGB, juce::jmax (1, w), juce::jmax (1, h), true);
        juce::Graphics t (img); juce::Random r (21);
        for (int v = 0; v < 18; ++v)
        {
            juce::Path p; float x = r.nextFloat() * w, y = 0;
            p.startNewSubPath (x, y);
            while (y < h) { x += (r.nextFloat() - 0.5f) * 40; y += 10 + r.nextFloat() * 20; p.lineTo (x, y); }
            t.setColour (juce::Colours::white.withAlpha (0.015f + 0.025f * r.nextFloat())); t.strokePath (p, juce::PathStrokeType (0.5f + r.nextFloat() * 1.4f, juce::PathStrokeType::curved));
        }
        t.setGradientFill (juce::ColourGradient (juce::Colours::transparentBlack, w * 0.5f, h * 0.5f, juce::Colours::black.withAlpha (0.6f), 0, 0, true)); t.fillAll();
        return img;
    }
};

// ---------------------------------------------------------------- curva del filtro
class AbyssFilterCurve : public juce::Component
{
public:
    AbyssFilterCurve (AbyssProcessor& p) : proc (p) {}
    int layer = 0;
    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        g.setColour (juce::Colour (0xff060606)); g.fillRect (r);
        g.setColour (juce::Colour (0xff262626)); g.drawRect (r, 1.0f);
        const int type = proc.idx (ab::L (layer, "ftype"));
        const float cut = proc.val (ab::L (layer, "cut")), res = proc.val (ab::L (layer, "res")) / 100.0f;
        const double fs = 48000;
        juce::Path p, fill;
        for (int i = 0; i <= (int) r.getWidth(); ++i)
        {
            const double f = 20.0 * std::pow (1000.0, i / r.getWidth());
            const double w = f / cut, q = 0.55 + res * res * 16.0;
            auto lp2 = [&] (double qq) { return 1.0 / std::sqrt (std::pow (1 - w * w, 2) + std::pow (w / qq, 2)); };
            double m;
            switch (type)
            {
                case 0: m = lp2 (q); break;
                case 1: m = lp2 (q) * lp2 (0.6); break;
                case 2: m = lp2 (q) * lp2 (0.55) * lp2 (0.55); break;
                case 3: { const double hp = w * w / std::sqrt (std::pow (1 - w * w, 2) + std::pow (w / q, 2)); m = hp * hp / juce::jmax (1e-6, w * w / std::sqrt (std::pow (1 - w * w, 2) + std::pow (w / 0.6, 2))) * (w * w / std::sqrt (std::pow (1 - w * w, 2) + std::pow (w / 0.6, 2))) / juce::jmax (1e-6, hp); break; }
                case 4: m = (w / q) / std::sqrt (std::pow (1 - w * w, 2) + std::pow (w / q, 2)) * 1.4; break;
                case 5: m = std::abs (1 - w * w) / std::sqrt (std::pow (1 - w * w, 2) + std::pow (w / q, 2)); break;
                default: m = std::pow (lp2 (0.6), 2.0) * (1 + res * 2.5 * std::exp (-std::pow (std::log (w) * 3.0, 2.0))); break;
            }
            juce::ignoreUnused (fs);
            const float db = (float) juce::Decibels::gainToDecibels (m, -40.0);
            const float y = juce::jmap (juce::jlimit (-40.0f, 18.0f, db), -40.0f, 18.0f, r.getBottom() - 2, r.getY() + 4);
            if (i == 0) { p.startNewSubPath (r.getX() + i, y); fill.startNewSubPath (r.getX(), r.getBottom()); fill.lineTo (r.getX() + i, y); }
            else { p.lineTo (r.getX() + i, y); fill.lineTo (r.getX() + i, y); }
        }
        fill.lineTo (r.getRight(), r.getBottom()); fill.closeSubPath();
        g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.14f), 0, r.getY(), juce::Colours::white.withAlpha (0.0f), 0, r.getBottom(), false)); g.fillPath (fill);
        g.setColour (abui::ivory.withAlpha (0.85f)); g.strokePath (p, juce::PathStrokeType (1.4f));
    }
private:
    AbyssProcessor& proc;
};

// ---------------------------------------------------------------- envolvente dibujada
class AbyssEnvView : public juce::Component
{
public:
    AbyssEnvView (AbyssProcessor& p) : proc (p) {}
    int layer = 0; bool filterEnv = false;
    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat().reduced (2);
        const juce::String pre = filterEnv ? "f" : "a";
        const float A = proc.val (ab::L (layer, (pre + "A").toRawUTF8())), D = proc.val (ab::L (layer, (pre + "D").toRawUTF8())), S = proc.val (ab::L (layer, (pre + "S").toRawUTF8())) / 100.0f, R = proc.val (ab::L (layer, (pre + "R").toRawUTF8()));
        const float tot = A + D + R + 400.0f;
        auto x = [&] (float ms) { return r.getX() + r.getWidth() * std::sqrt (ms / tot); };
        juce::Path p; p.startNewSubPath (r.getX(), r.getBottom()); p.lineTo (x (A), r.getY());
        p.quadraticTo (x (A + D * 0.3f), r.getBottom() - (r.getHeight() * (S + (1 - S) * 0.15f)), x (A + D), r.getBottom() - r.getHeight() * S);
        p.lineTo (x (A + D + 400), r.getBottom() - r.getHeight() * S);
        p.quadraticTo (x (A + D + 400 + R * 0.25f), r.getBottom() - r.getHeight() * S * 0.15f, r.getRight(), r.getBottom());
        g.setColour (abui::ivory.withAlpha (0.12f)); g.strokePath (p, juce::PathStrokeType (4.0f));
        g.setColour (abui::ivory.withAlpha (0.7f)); g.strokePath (p, juce::PathStrokeType (1.2f));
    }
private:
    AbyssProcessor& proc;
};

// ---------------------------------------------------------------- vista del sample
class AbyssSampleView : public juce::Component
{
public:
    AbyssSampleView (AbyssProcessor& p) : proc (p) {}
    int layer = 0;
    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        g.setColour (juce::Colour (0xff050505)); g.fillRect (r); g.setColour (juce::Colour (0xff262626)); g.drawRect (r, 1.0f);
        const int smp = proc.idx (ab::L (layer, "smp"));
        const ab::Instrument* in = smp == ab::userInstrument ? proc.bank.user (layer) : proc.bank.get (smp);
        g.setFont (abui::serif (16.0f, false));
        if (! in)
        {
            g.setColour (abui::ivory.withAlpha (0.6f));
            const auto err = smp == ab::userInstrument ? proc.bank.userError (layer) : juce::String();
            g.drawFittedText (err.isNotEmpty() ? err : (smp == ab::userInstrument ? "Carga un WAV con LOAD WAV" : "Generando el instrumento..."), r.reduced (8).toNearestInt(), juce::Justification::centred, 2);
            return;
        }
        const auto* z = in->pick (60, 0.9f); if (! z) return;
        const int N = (int) z->data.size(); const float cy = r.getCentreY();
        const float st = proc.val (ab::L (layer, "smpStart")) / 100.0f, en = proc.val (ab::L (layer, "smpEnd")) / 100.0f;
        g.setColour (juce::Colours::white.withAlpha (0.06f)); g.fillRect (r.withX (r.getX() + r.getWidth() * st).withWidth (r.getWidth() * (en - st)));
        g.setColour (abui::ivory.withAlpha (0.75f));
        for (int px = 0; px < (int) r.getWidth(); ++px)
        {
            const int a = (int) ((double) px / r.getWidth() * N), b = (int) ((double) (px + 1) / r.getWidth() * N);
            float m = 0; for (int i = a; i < b && i < N; ++i) m = juce::jmax (m, std::abs (z->data[(size_t) i]));
            g.drawVerticalLine ((int) r.getX() + px, cy - m * r.getHeight() * 0.45f, cy + m * r.getHeight() * 0.45f);
        }
        if (z->loopStart >= 0)
        {
            g.setColour (juce::Colours::white.withAlpha (0.5f));
            const float lx = r.getX() + r.getWidth() * z->loopStart / (float) N, rx = r.getX() + r.getWidth() * z->loopEnd / (float) N;
            g.drawVerticalLine ((int) lx, r.getY(), r.getBottom()); g.drawVerticalLine ((int) rx, r.getY(), r.getBottom());
            g.setFont (abui::serif (13.0f, false)); g.drawText ("LOOP", juce::Rectangle<float> (lx + 4, r.getY() + 2, 60, 16), juce::Justification::centredLeft);
        }
        g.setColour (abui::ivory.withAlpha (0.55f)); g.setFont (abui::serif (14.0f, false));
        g.drawText (in->name + "   " + juce::String ((int) in->zones.size()) + " zones", r.reduced (6, 3), juce::Justification::topRight);
    }
private:
    AbyssProcessor& proc;
};

// ---------------------------------------------------------------- editor de pasos del secuenciador
class AbyssSeqView : public juce::Component
{
public:
    AbyssSeqView (AbyssProcessor& p) : proc (p) {}
    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        const float w = r.getWidth() / 16.0f;
        const int len = proc.idx ("seq_len") + 1, cur = proc.seqStep.load();
        for (int s = 0; s < 16; ++s)
        {
            auto c = juce::Rectangle<float> (r.getX() + s * w + 2, r.getY(), w - 4, r.getHeight());
            const bool active = s < len, gate = proc.on ("seq_g" + juce::String (s));
            g.setColour (s == cur ? juce::Colour (0xff222222) : juce::Colour (0xff0a0a0a)); g.fillRect (c);
            g.setColour (juce::Colour (0xff2c2c2c)); g.drawRect (c, 0.8f);
            auto gateBox = c.removeFromTop (16).reduced (4, 3);
            g.setColour (gate ? abui::ivory : juce::Colour (0xff333333)); g.fillRect (gateBox);
            auto velBox = c.removeFromBottom (18).reduced (4, 4);
            const float vv = proc.val ("seq_a" + juce::String (s)) / 100.0f;
            g.setColour (juce::Colour (0xff222222)); g.fillRect (velBox);
            g.setColour (abui::ivory.withAlpha (0.7f)); g.fillRect (velBox.withWidth (velBox.getWidth() * vv));
            const float v = proc.val ("seq_v" + juce::String (s)) / 100.0f;
            const float cy = c.getCentreY(), h = c.getHeight() * 0.48f;
            g.setColour (juce::Colour (0xff1e1e1e)); g.drawHorizontalLine ((int) cy, c.getX(), c.getRight());
            g.setColour ((gate ? abui::ivory : juce::Colour (0xff555555)).withAlpha (active ? 0.9f : 0.25f));
            g.fillRect (juce::Rectangle<float> (c.getX() + 4, v >= 0 ? cy - v * h : cy, c.getWidth() - 8, std::abs (v) * h));
        }
    }
    void mouseDown (const juce::MouseEvent& e) override { edit (e, true); }
    void mouseDrag (const juce::MouseEvent& e) override { edit (e, false); }
private:
    AbyssProcessor& proc;
    int dragMode = 0;
    void edit (const juce::MouseEvent& e, bool down)
    {
        auto r = getLocalBounds().toFloat();
        const int s = juce::jlimit (0, 15, (int) ((e.position.x - r.getX()) / (r.getWidth() / 16.0f)));
        const juce::String si (s);
        if (down) dragMode = e.position.y < 16 ? 1 : (e.position.y > r.getBottom() - 18 ? 2 : 0);
        if (dragMode == 1) { if (down) proc.setParam ("seq_g" + si, proc.on ("seq_g" + si) ? 0.0f : 1.0f); }
        else if (dragMode == 2) proc.setParam ("seq_a" + si, juce::jlimit (0.0f, 100.0f, (e.position.x - (r.getX() + s * r.getWidth() / 16.0f)) / (r.getWidth() / 16.0f) * 100.0f));
        else
        {
            const float top = r.getY() + 16, bot = r.getBottom() - 18, cy = (top + bot) * 0.5f, h = (bot - top) * 0.48f;
            proc.setParam ("seq_v" + si, juce::jlimit (-100.0f, 100.0f, (cy - e.position.y) / h * 100.0f));
        }
        repaint();
    }
};

// ---------------------------------------------------------------- cadena de efectos (arrastrar para reordenar)
class AbyssFxChain : public juce::Component
{
public:
    AbyssFxChain (AbyssProcessor& p) : proc (p) {}
    int selected = 9;
    std::function<void (int)> onSelect;
    juce::Rectangle<float> chip (int pos) const
    {
        const int perRow = 8; const float w = getWidth() / (float) perRow, h = getHeight() / 2.0f;
        return { (pos % perRow) * w + 2, (pos / perRow) * h + 2, w - 4, h - 4 };
    }
    void paint (juce::Graphics& g) override
    {
        for (int pos = 0; pos < ab::numFx; ++pos)
        {
            const int f = proc.fxOrder[(size_t) pos].load();
            auto r = chip (pos);
            if (dragFrom == pos) r = r.translated (dragNow.x - dragStart.x, dragNow.y - dragStart.y);
            const bool on = proc.on (ab::fxIds()[f] + "_on");
            abui::boxBtn (g, r, f == selected, false);
            g.setColour (on ? abui::white : juce::Colour (0xff444444)); g.fillEllipse (r.getX() + 7, r.getCentreY() - 3, 6, 6);
            g.setColour (on ? abui::ivory : abui::grey); g.setFont (abui::serif (15.0f, false));
            g.drawFittedText (juce::String (pos + 1) + "  " + ab::fxNames()[f], r.withTrimmedLeft (18).toNearestInt(), juce::Justification::centredLeft, 1);
        }
        g.setColour (abui::grey); g.setFont (abui::serif (13.0f, false));
        g.drawText (juce::String ("arrastrar = orden"), chip (15), juce::Justification::centred);
    }
    int posAt (juce::Point<float> p) const { for (int i = 0; i < ab::numFx; ++i) if (chip (i).contains (p)) return i; return -1; }
    void mouseDown (const juce::MouseEvent& e) override { dragFrom = posAt (e.position); dragStart = dragNow = e.position; if (dragFrom >= 0) { selected = proc.fxOrder[(size_t) dragFrom].load(); if (onSelect) onSelect (selected); } repaint(); }
    void mouseDrag (const juce::MouseEvent& e) override { dragNow = e.position; repaint(); }
    void mouseUp (const juce::MouseEvent& e) override
    {
        const int to = posAt (e.position);
        if (dragFrom >= 0 && to >= 0 && to != dragFrom && e.getDistanceFromDragStart() > 6)
        {
            std::array<int, ab::numFx> o; for (int i = 0; i < ab::numFx; ++i) o[(size_t) i] = proc.fxOrder[(size_t) i].load();
            const int v = o[(size_t) dragFrom];
            std::vector<int> lst (o.begin(), o.end()); lst.erase (lst.begin() + dragFrom); lst.insert (lst.begin() + to, v);
            for (int i = 0; i < ab::numFx; ++i) o[(size_t) i] = lst[(size_t) i];
            proc.setFxOrder (o);
        }
        else if (dragFrom >= 0 && e.mods.isPopupMenu() == false && e.getDistanceFromDragStart() < 6 && e.getNumberOfClicks() == 2)
        {
            const auto id = ab::fxIds()[proc.fxOrder[(size_t) dragFrom].load()] + "_on";
            proc.setParam (id, proc.on (id) ? 0.0f : 1.0f);
        }
        dragFrom = -1; repaint();
    }
private:
    AbyssProcessor& proc;
    int dragFrom = -1; juce::Point<float> dragStart, dragNow;
};

// ---------------------------------------------------------------- editor
class AbyssEditor : public hk::ScaledEditor, private juce::Timer
{
public:
    explicit AbyssEditor (AbyssProcessor& p)
        : hk::ScaledEditor (p), proc (p), look (pal), keyboard (p.keyboard), pitchW (p, "pitchWheel", true, "PITCH"), modW (p, "modWheel", false, "MOD"),
          browser (p), scope (p), fcurve (p), envView (p), sampleView (p), seqView (p), fxChain (p)
    {
        pal.text = abui::ivory; pal.dim = abui::grey; pal.accent = abui::ivory; pal.accentText = juce::Colours::black; pal.knobStyle = 0; pal.lightUI = false;
        pal.panel = juce::Colour (0xff0c0c0c); pal.line = juce::Colour (0xff333333);
        pal.font = [] (float h, bool b) { return zfc::serif (h, b); };
        pal.labelFont = [] (float h, bool) { return zfc::serif (h, false, 0.08f); };
        look.refresh();
        setLookAndFeel (&look);
        bg = abui::texture (hk::ScaledEditor::W, hk::ScaledEditor::H);
        zlook.accent = abui::ivory; zlook.text = abui::ivory; zlook.serifLabels = true; zlook.refresh();

        // header
        addBtn (prevB, [this] { stepPreset (-1); }, [] (juce::Graphics& g, juce::Rectangle<float> r, bool h, bool) { g.setColour (abui::ivory.withAlpha (h ? 1.0f : 0.7f)); hk::icon::chevron (g, r, false, 1.6f); });
        addBtn (nextB, [this] { stepPreset (1); }, [] (juce::Graphics& g, juce::Rectangle<float> r, bool h, bool) { g.setColour (abui::ivory.withAlpha (h ? 1.0f : 0.7f)); hk::icon::chevron (g, r, true, 1.6f); });
        addBtn (favB, [this] { browser.toggleFav (proc.currentName); favB.repaint(); }, [this] (juce::Graphics& g, juce::Rectangle<float> r, bool h, bool)
        { g.setColour (abui::ivory.withAlpha (h ? 1.0f : 0.85f)); hk::icon::star (g, r.withSizeKeepingCentre (24, 24), browser.favs().contains (proc.currentName), 1.3f); });
        addBtn (nameB, [this] { presetMenu(); }, [this] (juce::Graphics& g, juce::Rectangle<float> r, bool, bool)
        { g.setColour (abui::ivory); g.setFont (abui::serif (34.0f, false)); zfu::italicText (g, proc.currentName, r, juce::Justification::centred, 0.16f); });
        addBtn (saveB, [this] { savePreset(); }, hdrIcon ([] (juce::Graphics& g, juce::Rectangle<float> r) { hk::icon::save (g, r, 1.4f); }));
        addBtn (folderB, [this] { folderMenu(); }, hdrIcon ([] (juce::Graphics& g, juce::Rectangle<float> r) { hk::icon::folder (g, r, 1.4f); }));
        addBtn (gearB, [this] { settingsMenu(); }, hdrIcon ([] (juce::Graphics& g, juce::Rectangle<float> r) { hk::icon::gear (g, r, 1.4f); }));

        // navegador
        search.setFont (abui::serif (18.0f));
        search.setTextToShowWhenEmpty ("buscar...", abui::grey);
        search.setColour (juce::TextEditor::textColourId, abui::ivory);
        search.onTextChange = [this] { browser.search = search.getText(); browser.rebuild(); };
        search.setIndents (34, 6);
        content.addAndMakeVisible (search);
        addBtn (favFilterB, [this] { browser.favOnly = ! browser.favOnly; browser.rebuild(); favFilterB.repaint(); }, [this] (juce::Graphics& g, juce::Rectangle<float> r, bool h, bool)
        { abui::boxBtn (g, r, browser.favOnly, h); g.setColour (abui::ivory); hk::icon::star (g, r.withSizeKeepingCentre (20, 20), browser.favOnly, 1.2f); });
        addBtn (tagsB, [this] { tagMenu(); }, [this] (juce::Graphics& g, juce::Rectangle<float> r, bool h, bool)
        {
            abui::boxBtn (g, r, ! browser.tagFilters.isEmpty(), h); g.setColour (abui::ivory);
            auto c = r.withSizeKeepingCentre (18, 16); juce::Path f;
            f.startNewSubPath (c.getX(), c.getY()); f.lineTo (c.getRight(), c.getY()); f.lineTo (c.getCentreX() + 2, c.getCentreY() + 1); f.lineTo (c.getCentreX() + 2, c.getBottom()); f.lineTo (c.getCentreX() - 2, c.getBottom() - 2); f.lineTo (c.getCentreX() - 2, c.getCentreY() + 1); f.closeSubPath();
            if (browser.tagFilters.isEmpty()) g.strokePath (f, juce::PathStrokeType (1.2f)); else g.fillPath (f);
        });
        tagsB.setTooltip ("Filtros: tipo, caracter, atmosfera, brillo, movimiento, fuente");
        browser.onLoad = [this] (int i) { proc.loadPreset (i); onPresetChanged(); };
        browser.onLoadUser = [this] (const juce::String& n) { if (proc.loadUser (n)) { proc.setStateInformation (nullptr, 0); onPresetChanged(); } };
        content.addAndMakeVisible (browser);

        // centro: pestañas
        for (int i = 0; i < 3; ++i)
        {
            auto* b = layerTabs.add (new hk::Btn());
            b->onClick = [this, i] { selectLayer (i); };
            b->draw = [this, i] (juce::Graphics& g, juce::Rectangle<float> r, bool h, bool) { abui::boxBtn (g, r, layer == i, h); g.setColour (abui::ivory); g.setFont (abui::serif (20.0f, layer == i)); g.drawText (juce::String::charToString ((juce::juce_wchar) ('A' + i)), r, juce::Justification::centred); };
            content.addAndMakeVisible (b);
        }
        static const char* pn[] = { "VIEW", "OSC", "SAMPLE", "FILTER", "LFO", "FX", "ARP", "SEQ", "MACRO", "VOICE" };
        for (int i = 0; i < 10; ++i)
        {
            auto* b = pageTabs.add (new hk::Btn());
            b->onClick = [this, i] { showPage (i); };
            b->draw = [this, i] (juce::Graphics& g, juce::Rectangle<float> r, bool h, bool) { abui::boxBtn (g, r, page == i, h); g.setColour (page == i ? abui::white : abui::ivory.withAlpha (0.75f)); abui::spaced (g, pn[i], r, 14.0f, 0.12f, juce::Justification::centred); };
            content.addAndMakeVisible (b);
        }
        content.addAndMakeVisible (scope);
        content.addAndMakeVisible (sampleView);
        content.addAndMakeVisible (seqView);
        content.addAndMakeVisible (fxChain);
        fxChain.onSelect = [this] (int) { buildPage(); };

        // capas (derecha)
        for (int i = 0; i < 3; ++i)
        {
            auto& row = layerRows[i];
            row.power = std::make_unique<hk::Btn>();
            row.power->onClick = [this, i] { const auto id = ab::L (i, "on"); proc.setParam (id, proc.on (id) ? 0.0f : 1.0f); };
            row.power->draw = [this, i] (juce::Graphics& g, juce::Rectangle<float> r, bool, bool) { const bool o = proc.on (ab::L (i, "on")); g.setColour (o ? abui::white : juce::Colour (0xff4a4a4a)); hk::icon::power (g, r.withSizeKeepingCentre (24, 24), 1.6f); };
            content.addAndMakeVisible (*row.power);
            row.name = std::make_unique<hk::Btn>();
            row.name->onClick = [this, i] { selectLayer (i); };
            row.name->draw = [this, i] (juce::Graphics& g, juce::Rectangle<float> r, bool h, bool)
            {
                g.setColour (layer == i ? juce::Colour (0xff1e1e1e) : (h ? juce::Colour (0xff141414) : juce::Colour (0xff0a0a0a))); g.fillRect (r);
                g.setColour (layer == i ? abui::ivory.withAlpha (0.6f) : juce::Colour (0xff2a2a2a)); g.drawRect (r, 0.8f);
                g.setColour (abui::ivory.withAlpha (proc.on (ab::L (i, "on")) ? 1.0f : 0.35f)); g.setFont (abui::serif (18.0f)); g.drawFittedText (layerName (i), r.reduced (10, 0).toNearestInt(), juce::Justification::centredLeft, 1);
            };
            content.addAndMakeVisible (*row.name);
            row.vol = std::make_unique<juce::Slider> (juce::Slider::LinearHorizontal, juce::Slider::NoTextBox);
            row.volAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, ab::L (i, "vol"), *row.vol);
            row.vol->setDoubleClickReturnValue (true, -6.0);
            content.addAndMakeVisible (*row.vol);
            for (int k = 0; k < 2; ++k)
            {
                auto& b = k == 0 ? row.solo : row.mute;
                b = std::make_unique<hk::Btn>();
                const juce::String id = ab::L (i, k == 0 ? "solo" : "mute");
                b->onClick = [this, id] { proc.setParam (id, proc.on (id) ? 0.0f : 1.0f); };
                b->draw = [this, id, k] (juce::Graphics& g, juce::Rectangle<float> r, bool h, bool) { const bool o = proc.on (id); abui::boxBtn (g, r, o, h); if (o) { g.setColour (abui::ivory); g.fillRect (r.reduced (2)); } g.setColour (o ? juce::Colours::black : abui::ivory); g.setFont (abui::serif (15.0f, true)); g.drawText (k == 0 ? "S" : "M", r, juce::Justification::centred); };
                content.addAndMakeVisible (*b);
            }
        }

        // abajo
        content.addAndMakeVisible (keyboard);
        content.addAndMakeVisible (pitchW); content.addAndMakeVisible (modW);
        content.addAndMakeVisible (fcurve); content.addAndMakeVisible (envView);
        addBtn (envModeB, [this] { envView.filterEnv = ! envView.filterEnv; buildBottom(); }, [this] (juce::Graphics& g, juce::Rectangle<float> r, bool h, bool)
        { abui::boxBtn (g, r, false, h); g.setColour (abui::ivory); abui::spaced (g, envView.filterEnv ? "FILTER" : "AMP", r, 13.0f, 0.14f, juce::Justification::centred); });
        addBtn (lfoSelB, [this] { lfoSel = 1 - lfoSel; buildBottom(); }, [this] (juce::Graphics& g, juce::Rectangle<float> r, bool h, bool)
        { abui::boxBtn (g, r, false, h); g.setColour (abui::ivory); abui::spaced (g, lfoSel == 0 ? "1" : "2", r, 18.0f, 0.0f, juce::Justification::centred); });
        lfoSelB.setTooltip ("LFO 1 / LFO 2");
        modSource.addItemList ({ "LFO 1", "LFO 2", "Step Seq" }, 1);
        modSource.setSelectedId (1, juce::dontSendNotification);
        modSource.onChange = [this] { buildMod(); };
        content.addAndMakeVisible (modSource);

        // efectos rapidos y macros
        const int quick[] = { 4, 5, 7, 9, 1 };
        for (int k = 0; k < 5; ++k)
        {
            const int f = quick[k];
            auto* b = quickPow.add (new hk::Btn());
            const juce::String id = ab::fxIds()[f] + "_on";
            b->onClick = [this, id] { proc.setParam (id, proc.on (id) ? 0.0f : 1.0f); };
            b->draw = [this, id] (juce::Graphics& g, juce::Rectangle<float> r, bool, bool) { const bool o = proc.on (id); g.setColour (o ? abui::white : juce::Colour (0xff4a4a4a)); hk::icon::power (g, r.withSizeKeepingCentre (20, 20), 1.5f); };
            content.addAndMakeVisible (b);
            static const char* ql[] = { "CHORUS", "PHASER", "DELAY", "REVERB", "SAT" };
            auto* kn = quickKnobs.add (new hk::Knob (proc.apvts, ab::fxIds()[f] + (f == 1 ? "_amount" : "_mix"), pal, ql[k]));
            kn->labelOnTop = true; kn->showValue = false; kn->labelH = 15;
            content.addAndMakeVisible (kn);
        }
        const char* mn[] = { "Tone", "Movement", "Space", "Texture" };
        for (int m = 0; m < 4; ++m)
        {
            auto* kn = macroKnobs.add (new hk::Knob (proc.apvts, "m" + juce::String (m + 1), pal, juce::String (m + 1) + "  " + mn[m]));
            kn->showValue = false; kn->labelH = 17;
            kn->slider.addMouseListener (this, false);
            kn->slider.getProperties().set ("macro", m);
            content.addAndMakeVisible (kn);
        }
        tooltip = std::make_unique<juce::TooltipWindow> (this, 600);
        browser.rebuild();
        browser.showPresetCategory (proc.getCurrentProgram());
        selectLayer (0);
        showPage (0);
        finishSetup();
        startTimerHz (30);
    }
    ~AbyssEditor() override { pageControls.clear(); bottomControls.clear(); modControls.clear(); setLookAndFeel (nullptr); }

    void mouseUp (const juce::MouseEvent& e) override
    {
        // clic derecho en una macro: MIDI learn / editar asignaciones
        if (! e.mods.isPopupMenu()) return;
        if (auto* s = dynamic_cast<juce::Slider*> (e.eventComponent))
            if (s->getProperties().contains ("macro"))
            {
                const int m = s->getProperties()["macro"];
                juce::PopupMenu menu;
                const int cc = proc.macroCC[(size_t) m].load();
                menu.addItem (1, "MIDI Learn" + juce::String (cc >= 0 ? "  (CC " + juce::String (cc) + ")" : ""));
                menu.addItem (2, "Clear MIDI CC", cc >= 0);
                menu.addItem (3, "Edit assignments (MACRO page)");
                menu.showMenuAsync (juce::PopupMenu::Options(), [this, m] (int r) { if (r == 1) proc.learnMacro = m; else if (r == 2) proc.macroCC[(size_t) m] = -1; else if (r == 3) showPage (8); });
            }
    }

    void paintContent (juce::Graphics& g) override
    {
        g.drawImageAt (bg, 0, 0);
        // bordes ornamentales de toda la ventana
        g.setColour (juce::Colour (0xff3a3a3a)); g.drawRect (6.0f, 6.0f, (float) W - 12, (float) H - 12, 1.0f);
        g.setColour (juce::Colour (0xff1e1e1e)); g.drawRect (11.0f, 11.0f, (float) W - 22, (float) H - 22, 1.0f);
        g.setColour (juce::Colour (0xff6a6a6a));
        abui::flourish (g, { 11, 11 }, 14, 0); abui::flourish (g, { (float) W - 11, 11 }, 14, 1); abui::flourish (g, { 11, (float) H - 11 }, 14, 3); abui::flourish (g, { (float) W - 11, (float) H - 11 }, 14, 2);
        // titulo
        g.setColour (abui::ivory);
        abui::spaced (g, juce::String (juce::CharPointer_UTF8 ("HUSTLE\xc2\xae")), juce::Rectangle<float> (0, 10, (float) W, 30), 23.0f, 0.22f, juce::Justification::centred);
        {
            juce::GlyphArrangement ga; ga.addLineOfText (abui::serif (96.0f, true, 0.1f), "ABYSS", 0, 0);
            juce::Path p; ga.createPath (p);
            auto b = p.getBounds();
            p.applyTransform (juce::AffineTransform::translation (W * 0.5f - b.getCentreX(), 74 - b.getCentreY()));
            g.setColour (juce::Colours::black.withAlpha (0.6f)); g.fillPath (p, juce::AffineTransform::translation (2, 3));
            g.setGradientFill (juce::ColourGradient (abui::white, 0, 34, juce::Colour (0xffb9b6ae), 0, 112, false)); g.fillPath (p);
            g.setColour (juce::Colours::black.withAlpha (0.35f)); g.strokePath (p, juce::PathStrokeType (0.6f));
        }
        g.setColour (abui::ivory.withAlpha (0.85f));
        abui::spaced (g, "DARK  TRAP  INSTRUMENT", juce::Rectangle<float> (0, 104, (float) W, 20), 15.0f, 0.45f, juce::Justification::centred);
        g.setColour (abui::ivory.withAlpha (0.55f));
        abui::ornamentLine (g, 470, 640, 70, false); abui::ornamentLine (g, 960, 1130, 70, true);
        abui::spaced (g, "v1.0", juce::Rectangle<float> (48, 62, 100, 24), 17.0f, 0.1f);
        abui::spaced (g, juce::String ((int) proc.factory.size()) + " PRESETS", juce::Rectangle<float> (1380, 62, 172, 24), 16.0f, 0.3f, juce::Justification::centredRight);
        // barra del preset
        abui::panel (g, presetBar.toFloat());
        g.setColour (juce::Colour (0xff2e2e2e)); g.drawVerticalLine (presetBar.getX() + 60, (float) presetBar.getY() + 8, (float) presetBar.getBottom() - 8); g.drawVerticalLine (presetBar.getRight() - 60, (float) presetBar.getY() + 8, (float) presetBar.getBottom() - 8);
        for (auto* b : { &saveB, &folderB, &gearB }) { g.setColour (juce::Colour (0xff0d0d0d)); g.fillRect (b->getBounds()); g.setColour (juce::Colour (0xff333333)); g.drawRect (b->getBounds().toFloat(), 1.0f); }

        abui::panel (g, presetPanel.toFloat(), "PRESETS", true);
        g.setColour (juce::Colour (0xff0b0b0b)); g.fillRect (search.getBounds()); g.setColour (juce::Colour (0xff333333)); g.drawRect (search.getBounds().toFloat(), 1.0f);
        g.setColour (abui::ivory.withAlpha (0.7f));
        { auto sr = search.getBounds().toFloat(); g.drawEllipse (sr.getX() + 10, sr.getCentreY() - 8, 13, 13, 1.4f); g.drawLine (sr.getX() + 21, sr.getCentreY() + 3, sr.getX() + 27, sr.getCentreY() + 9, 1.6f); }

        abui::panel (g, centerPanel.toFloat());
        g.setColour (juce::Colour (0xff2a2a2a)); g.drawRect (pageArea.toFloat().expanded (1), 1.0f);
        if (page != 0) { g.setColour (juce::Colour (0xff060606)); g.fillRect (pageArea); }
        for (auto& lab : pageLabels)
        {
            if (lab.text.length() > 28)
            {   // texto de ayuda: varias lineas, a la izquierda
                g.setColour (abui::ivory.withAlpha (0.55f)); g.setFont (abui::serif (14.0f, false));
                g.drawFittedText (lab.text, lab.r.toNearestInt(), juce::Justification::topLeft, 3, 0.9f);
            }
            else { g.setColour (abui::ivory.withAlpha (0.8f)); abui::spaced (g, lab.text, lab.r, 14.0f, 0.12f, juce::Justification::centred); }
        }

        abui::panel (g, layersPanel.toFloat(), "LAYERS");
        for (int i = 0; i < 3; ++i) { g.setColour (layer == i ? abui::white : abui::ivory.withAlpha (0.7f)); g.setFont (abui::serif (28.0f)); g.drawText (juce::String::charToString ((juce::juce_wchar) ('A' + i)), juce::Rectangle<float> ((float) layersPanel.getX() + 60, (float) layerRows[i].name->getY(), 30, (float) layerRows[i].name->getHeight()), juce::Justification::centred); }

        abui::panel (g, envPanel.toFloat(), "ENVELOPE");
        abui::panel (g, filterPanel.toFloat(), "FILTER");
        abui::panel (g, lfoPanel.toFloat(), "LFO");
        abui::panel (g, modPanel.toFloat(), "MODULATION");
        g.setColour (abui::ivory.withAlpha (0.8f));
        abui::spaced (g, "SOURCE", juce::Rectangle<float> ((float) modPanel.getX() + 22, (float) modSource.getY(), 100, (float) modSource.getHeight()), 13.0f, 0.12f);
        abui::spaced (g, "DESTINATION", juce::Rectangle<float> ((float) modPanel.getX() + 22, (float) modSource.getY() + 42, 120, (float) modSource.getHeight()), 13.0f, 0.12f);
        abui::spaced (g, "AMOUNT", juce::Rectangle<float> ((float) modPanel.getX() + 22, (float) modSource.getY() + 84, 100, (float) modSource.getHeight()), 13.0f, 0.12f);
        abui::panel (g, fxPanel.toFloat(), "EFFECTS");
        for (int k = 0; k < 5; ++k) { auto r = quickKnobs[k]->getBounds().toFloat().withTop ((float) quickPow[k]->getY() - 4).expanded (4, 4); g.setColour (juce::Colour (0xff0a0a0a)); g.fillRect (r); g.setColour (juce::Colour (0xff2c2c2c)); g.drawRect (r, 1.0f); }
        abui::panel (g, macroPanel.toFloat(), "MACROS");
        // zona del teclado
        g.setColour (juce::Colour (0xff080808)); g.fillRect (keyArea); g.setColour (juce::Colour (0xff2e2e2e)); g.drawRect (keyArea.toFloat(), 1.0f);
        g.setColour (juce::Colour (0xff080808)); g.fillRect (wheelArea); g.setColour (juce::Colour (0xff2e2e2e)); g.drawRect (wheelArea.toFloat(), 1.0f);
    }

    void layoutContent() override
    {
        presetBar = { 424, 132, 736, 50 };
        prevB.setBounds (428, 134, 56, 46); nextB.setBounds (1100, 134, 56, 46); favB.setBounds (1046, 134, 50, 46); nameB.setBounds (490, 132, 550, 50);
        saveB.setBounds (1376, 132, 62, 50); folderB.setBounds (1444, 132, 62, 50); gearB.setBounds (1512, 132, 62, 50);

        presetPanel = { 24, 134, 276, 610 };
        search.setBounds (38, 178, 170, 36); favFilterB.setBounds (212, 178, 36, 36); tagsB.setBounds (38, 220, 210, 26);
        tagsB.setBounds (252, 178, 34, 36);
        browser.setBounds (36, 222, 252, 512);

        centerPanel = { 318, 192, 828, 228 };
        for (int i = 0; i < 3; ++i) layerTabs[i]->setBounds (330 + i * 40, 202, 36, 30);
        for (int i = 0; i < 10; ++i) pageTabs[i]->setBounds (456 + i * 68, 202, 64, 30);
        pageArea = { 330, 238, 804, 172 };
        scope.setBounds (pageArea);

        layersPanel = { 1160, 192, 416, 228 };
        for (int i = 0; i < 3; ++i)
        {
            const int y = 240 + i * 58;
            layerRows[i].power->setBounds (1176, y, 36, 44);
            layerRows[i].name->setBounds (1252, y + 4, 154, 36);
            layerRows[i].vol->setBounds (1412, y + 6, 92, 32);
            layerRows[i].solo->setBounds (1508, y + 8, 28, 28); layerRows[i].mute->setBounds (1540, y + 8, 28, 28);
        }

        envPanel = { 318, 434, 364, 134 }; filterPanel = { 694, 434, 482, 134 }; lfoPanel = { 1188, 434, 388, 134 };
        envModeB.setBounds (570, 444, 96, 24);
        envView.setBounds (578, 478, 96, 76);
        lfoSelB.setBounds (1206, 484, 40, 40);
        fcurve.setBounds (980, 476, 182, 82);
        modPanel = { 318, 580, 270, 156 }; fxPanel = { 600, 580, 562, 156 }; macroPanel = { 1174, 580, 402, 156 };
        modSource.setBounds (440, 618, 132, 30);
        for (int k = 0; k < 5; ++k) { quickPow[k]->setBounds (628 + k * 106, 624, 70, 24); quickKnobs[k]->setBounds (624 + k * 106, 646, 78, 82); quickKnobs[k]->maxKnob = 54; }
        for (int m = 0; m < 4; ++m) { macroKnobs[m]->setBounds (1190 + m * 96, 616, 92, 116); macroKnobs[m]->maxKnob = 60; }

        wheelArea = { 24, 752, 196, 136 };
        pitchW.setBounds (40, 758, 74, 126); modW.setBounds (128, 758, 74, 126);
        keyArea = { 232, 752, 1344, 136 };
        keyboard.setBounds (236, 756, 1336, 128);
    }

private:
    AbyssProcessor& proc;
    hk::Palette pal;
    hk::Look look;
    juce::Image bg;
    hk::Btn prevB, nextB, favB, nameB, saveB, folderB, gearB, favFilterB, tagsB, envModeB, lfoSelB;
    juce::TextEditor search;
    juce::OwnedArray<hk::Btn> layerTabs, pageTabs, quickPow;
    juce::OwnedArray<hk::Knob> quickKnobs, macroKnobs;
    AbyssKeyboard keyboard;
    AbyssWheel pitchW, modW;
    AbyssBrowser browser;
    AbyssScope scope;
    AbyssFilterCurve fcurve;
    AbyssEnvView envView;
    AbyssSampleView sampleView;
    AbyssSeqView seqView;
    AbyssFxChain fxChain;
    juce::ComboBox modSource;
    struct LayerRow { std::unique_ptr<hk::Btn> power, name, solo, mute; std::unique_ptr<juce::Slider> vol; std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> volAtt; };
    LayerRow layerRows[3];
    juce::OwnedArray<juce::Component> pageControls, bottomControls, modControls;
    struct Lab { juce::String text; juce::Rectangle<float> r; };
    std::vector<Lab> pageLabels;
    std::unique_ptr<juce::TooltipWindow> tooltip;
    std::unique_ptr<juce::FileChooser> chooser;
    juce::Rectangle<int> presetBar, presetPanel, centerPanel, pageArea, layersPanel, envPanel, filterPanel, lfoPanel, modPanel, fxPanel, macroPanel, wheelArea, keyArea;
    int layer = 0, page = 0, lfoSel = 0, lastProgram = -1;
    juce::String lastName;

    void addBtn (hk::Btn& b, std::function<void()> click, std::function<void (juce::Graphics&, juce::Rectangle<float>, bool, bool)> draw)
    { b.onClick = std::move (click); b.draw = std::move (draw); content.addAndMakeVisible (b); }
    static std::function<void (juce::Graphics&, juce::Rectangle<float>, bool, bool)> hdrIcon (std::function<void (juce::Graphics&, juce::Rectangle<float>)> ic)
    { return [ic] (juce::Graphics& g, juce::Rectangle<float> r, bool h, bool) { if (h) { g.setColour (juce::Colour (0xff1a1a1a)); g.fillRect (r.reduced (1)); } g.setColour (abui::ivory); ic (g, r.withSizeKeepingCentre (26, 26)); }; }

    juce::String layerName (int i) const
    {
        const int src = proc.idx (ab::L (i, "src"));
        const auto inst = ab::instruments()[proc.idx (ab::L (i, "smp"))];
        const auto w1 = ab::waves1()[proc.idx (ab::L (i, "w1"))];
        const int w2 = proc.idx (ab::L (i, "w2"));
        const juce::String osc = w2 > 0 ? w1 + " + " + ab::waves2()[w2] : w1;
        if (src == 0) return osc;
        if (src == 1) return (proc.idx (ab::L (i, "smp")) == ab::userInstrument && proc.bank.user (i)) ? proc.bank.user (i)->name : inst;
        return inst + " + " + w1;
    }

    void selectLayer (int i)
    {
        layer = i; fcurve.layer = i; envView.layer = i; sampleView.layer = i;
        buildBottom(); buildMod(); buildPage();
        content.repaint();
    }

    // ------------------------------------------------------------ helpers para armar controles
    hk::Knob* knob (juce::OwnedArray<juce::Component>& owner, const juce::String& id, const juce::String& label, juce::Rectangle<int> r, float maxK = 0, bool bip = false)
    {
        auto* k = new hk::Knob (proc.apvts, id, pal, label, bip);
        k->labelH = 14; k->labelOnTop = false; if (maxK > 0) k->maxKnob = maxK;
        owner.add (k); content.addAndMakeVisible (k); k->setBounds (r);
        return k;
    }
    hk::Combo* combo (juce::OwnedArray<juce::Component>& owner, const juce::String& id, juce::Rectangle<int> r)
    {
        auto* c = new hk::Combo (proc.apvts, id); owner.add (c); content.addAndMakeVisible (c); c->setBounds (r); return c;
    }
    hk::Switch* sw (juce::OwnedArray<juce::Component>& owner, const juce::String& id, juce::Rectangle<int> r)
    {
        auto* s = new hk::Switch (proc.apvts, id, pal); owner.add (s); content.addAndMakeVisible (s); s->setBounds (r); return s;
    }
    void label (const juce::String& t, juce::Rectangle<int> r) { pageLabels.push_back ({ t, r.toFloat() }); }

    // fila de abajo (envolvente / filtro / lfo de la capa elegida)
    void buildBottom()
    {
        bottomControls.clear();
        const juce::String pre = envView.filterEnv ? "f" : "a";
        const char* el[] = { "A", "D", "S", "R" };
        for (int k = 0; k < 4; ++k) knob (bottomControls, ab::L (layer, (pre + el[k]).toRawUTF8()), el[k], { 326 + k * 62, 470, 62, 92 }, 44);
        envView.repaint();
        auto* c = knob (bottomControls, ab::L (layer, "cut"), "CUTOFF", { 706, 466, 120, 98 }, 62);
        juce::ignoreUnused (c);
        knob (bottomControls, ab::L (layer, "res"), "RES", { 826, 480, 84, 84 }, 44);
        combo (bottomControls, ab::L (layer, "ftype"), { 980, 442, 100, 28 });
        knob (bottomControls, ab::L (layer, "fenv"), "ENV", { 908, 480, 70, 84 }, 40, true);
        fcurve.toFront (false);
        const juce::String lp = lfoSel == 0 ? "l1" : "l2";
        combo (bottomControls, ab::L (layer, (lp + "W").toRawUTF8()), { 1252, 488, 130, 32 });
        knob (bottomControls, ab::L (layer, (lp + "Rate").toRawUTF8()), "RATE", { 1388, 466, 90, 98 }, 52);
        knob (bottomControls, ab::L (layer, (lp + "Depth").toRawUTF8()), "DEPTH", { 1478, 466, 90, 98 }, 52);
        envModeB.toFront (false); lfoSelB.toFront (false);
        content.repaint();
    }

    void buildMod()
    {
        modControls.clear();
        const int src = modSource.getSelectedId() - 1;
        if (src <= 1)
        {
            const juce::String lp = src == 0 ? "l1" : "l2";
            combo (modControls, ab::L (layer, (lp + "Dest").toRawUTF8()), { 440, 660, 132, 30 });
            auto* s = new hk::HSlider (proc.apvts, ab::L (layer, (lp + "Depth").toRawUTF8()), pal, ""); s->labelW = 0; s->valueW = 46;
            modControls.add (s); content.addAndMakeVisible (s); s->setBounds (430, 702, 146, 30);
        }
        else
        {
            combo (modControls, "seq_dest", { 440, 660, 132, 30 });
            auto* s = new hk::HSlider (proc.apvts, "seq_depth", pal, ""); s->labelW = 0; s->valueW = 46;
            modControls.add (s); content.addAndMakeVisible (s); s->setBounds (430, 702, 146, 30);
        }
    }

public:
    void showPage (int p) { page = p; buildPage(); for (auto* t : pageTabs) t->repaint(); content.repaint(); }
    void selectLayerPublic (int l) { selectLayer (l); }
private:

    void buildPage()
    {
        pageControls.clear(); pageLabels.clear();
        scope.setVisible (page == 0); sampleView.setVisible (page == 2); seqView.setVisible (page == 7); fxChain.setVisible (page == 5);
        const int X = pageArea.getX(), Y = pageArea.getY();
        auto L = [this] (const char* id) { return ab::L (layer, id); };
        const int kw = 72, kh = 80;
        switch (page)
        {
            case 1:   // OSC
            {
                label ("SOURCE", { X + 4, Y + 2, 150, 16 });
                auto* srcBtns = new zfu::CButtons (proc.apvts, L ("src"), zlook); srcBtns->fontH = 13; pageControls.add (srcBtns); content.addAndMakeVisible (srcBtns); srcBtns->setBounds (X + 4, Y + 20, 150, 26);
                label ("OSC 1", { X + 160, Y + 2, 110, 16 }); combo (pageControls, L ("w1"), { X + 160, Y + 20, 110, 26 });
                label ("OSC 2", { X + 276, Y + 2, 110, 16 }); combo (pageControls, L ("w2"), { X + 276, Y + 20, 110, 26 });
                label ("UNISON", { X + 392, Y + 2, 70, 16 }); combo (pageControls, L ("uni"), { X + 392, Y + 20, 70, 26 });
                label ("OCTAVE", { X + 468, Y + 2, 70, 16 }); combo (pageControls, L ("oct"), { X + 468, Y + 20, 70, 26 });
                label ("PHASE", { X + 544, Y + 2, 84, 16 }); combo (pageControls, L ("phase"), { X + 544, Y + 20, 84, 26 });
                const char* ids[] = { "o2semi", "o2fine", "omix", "pw", "det", "spread", "sub", "noise", "drift", "semi", "fine" };
                const char* lb[] = { "SEMI 2", "FINE 2", "MIX", "PW", "DETUNE", "SPREAD", "SUB", "NOISE", "DRIFT", "SEMI", "FINE" };
                for (int k = 0; k < 11; ++k) knob (pageControls, L (ids[k]), lb[k], { X + 2 + k * kw, Y + 54, kw, kh + 30 }, 46, k == 0 || k == 1 || k == 9 || k == 10);
                label ("PAN", { X + 636, Y + 2, 160, 16 });
                { auto* hs = new hk::HSlider (proc.apvts, L ("pan"), pal, ""); hs->labelW = 0; hs->valueW = 40; pageControls.add (hs); content.addAndMakeVisible (hs); hs->setBounds (X + 636, Y + 20, 164, 26); }
                break;
            }
            case 2:   // SAMPLE
            {
                sampleView.setBounds (X + 2, Y + 64, 520, 104);
                label ("INSTRUMENT", { X + 4, Y + 2, 200, 16 }); combo (pageControls, L ("smp"), { X + 4, Y + 22, 200, 30 });
                auto* load = new hk::Btn(); pageControls.add (load); content.addAndMakeVisible (load); load->setBounds (X + 212, Y + 22, 110, 30);
                load->draw = [] (juce::Graphics& g, juce::Rectangle<float> r, bool h, bool) { abui::boxBtn (g, r, false, h); g.setColour (abui::ivory); abui::spaced (g, "LOAD WAV", r, 14.0f, 0.14f, juce::Justification::centred); };
                load->onClick = [this] { loadWav(); };
                label ("USER ROOT", { X + 330, Y + 2, 90, 16 }); combo (pageControls, L ("smpRoot"), { X + 330, Y + 22, 90, 30 });
                label ("REVERSE", { X + 430, Y + 2, 80, 16 }); sw (pageControls, L ("smpRev"), { X + 440, Y + 24, 56, 26 });
                knob (pageControls, L ("smpStart"), "START", { X + 530, Y + 2, kw, kh + 4 }, 46);
                knob (pageControls, L ("smpEnd"), "END", { X + 604, Y + 2, kw, kh + 4 }, 46);
                knob (pageControls, L ("smpMix"), "LEVEL", { X + 678, Y + 2, kw, kh + 4 }, 46);
                label ("LOOP", { X + 540, Y + 100, 60, 16 }); sw (pageControls, L ("smpLoop"), { X + 600, Y + 98, 56, 24 });
                label ("Hybrid = osciladores + sample. El LEVEL es el volumen del sample en modo hibrido.", { X + 530, Y + 132, 270, 34 });
                break;
            }
            case 3:   // FILTER
            {
                const char* ids[] = { "fA", "fD", "fS", "fR", "fenv", "kt", "fvel", "drive", "sendD", "sendR" };
                const char* lb[] = { "F.ATTACK", "F.DECAY", "F.SUSTAIN", "F.RELEASE", "ENV AMT", "KEYTRACK", "VELOCITY", "DRIVE", "DLY SEND", "REV SEND" };
                for (int k = 0; k < 10; ++k) knob (pageControls, L (ids[k]), lb[k], { X + 4 + k * 80, Y + 30, 78, 112 }, 54, k == 4);
                label ("FILTER ENVELOPE", { X + 4, Y + 6, 320, 16 }); label ("FILTER", { X + 324, Y + 6, 310, 16 }); label ("SENDS", { X + 644, Y + 6, 150, 16 });
                break;
            }
            case 4:   // LFO
            {
                for (int k = 0; k < 2; ++k)
                {
                    const juce::String p = k == 0 ? "l1" : "l2";
                    const int y = Y + 4 + k * 84;
                    label ("LFO " + juce::String (k + 1), { X + 2, y + 26, 52, 20 });
                    combo (pageControls, L ((p + "W").toRawUTF8()), { X + 58, y + 22, 118, 28 });
                    combo (pageControls, L ((p + "Dest").toRawUTF8()), { X + 182, y + 22, 128, 28 });
                    knob (pageControls, L ((p + "Rate").toRawUTF8()), "RATE", { X + 316, y, 70, 82 }, 40);
                    label ("SYNC", { X + 390, y + 6, 56, 16 }); sw (pageControls, L ((p + "Sync").toRawUTF8()), { X + 394, y + 26, 50, 24 });
                    combo (pageControls, L ((p + "Div").toRawUTF8()), { X + 452, y + 22, 80, 28 });
                    knob (pageControls, L ((p + "Depth").toRawUTF8()), "DEPTH", { X + 536, y, 70, 82 }, 40);
                    knob (pageControls, L ((p + "Fade").toRawUTF8()), "FADE", { X + 606, y, 66, 82 }, 40);
                    knob (pageControls, L ((p + "Phase").toRawUTF8()), "PHASE", { X + 672, y, 66, 82 }, 40);
                    label ("RETRIG", { X + 738, y + 6, 64, 16 }); sw (pageControls, L ((p + "Retrig").toRawUTF8()), { X + 744, y + 26, 50, 24 });
                }
                break;
            }
            case 5:   // FX
            {
                fxChain.setBounds (X + 2, Y + 2, 800, 64);
                const int f = fxChain.selected;
                const auto id = ab::fxIds()[f];
                label (ab::fxNames()[f].toUpperCase(), { X + 4, Y + 74, 160, 18 });
                label ("ON", { X + 8, Y + 98, 40, 16 }); sw (pageControls, id + "_on", { X + 48, Y + 96, 54, 24 });
                juce::StringArray extra;
                switch (f)
                {
                    case 0: extra = { "dist_drive", "dist_tone" }; break;
                    case 1: extra = { "sat_amount" }; break;
                    case 2: extra = { "tape_drive", "tape_wow" }; break;
                    case 3: extra = { "crush_bits", "crush_rate" }; break;
                    case 4: extra = { "chorus_rate", "chorus_depth" }; break;
                    case 5: extra = { "phaser_rate", "phaser_depth", "phaser_fb" }; break;
                    case 6: extra = { "flanger_rate", "flanger_depth", "flanger_fb" }; break;
                    case 7: extra = { "delay_fb", "delay_tone" }; break;
                    case 8: extra = { "pingpong_fb" }; break;
                    case 9: extra = { "reverb_size", "reverb_damp" }; break;
                    case 11: extra = { "width_amount" }; break;
                    case 12: extra = { "eq_low", "eq_mid", "eq_midf", "eq_high" }; break;
                    case 13: extra = { "comp_thr", "comp_ratio" }; break;
                    case 14: extra = { "trans_attack", "trans_sustain" }; break;
                    default: break;
                }
                int x = X + 170;
                if (f == 7) { label ("TIME", { x, Y + 72, 90, 16 }); combo (pageControls, "delay_div", { x, Y + 92, 90, 28 }); x += 98; }
                if (f == 8) { label ("TIME", { x, Y + 72, 90, 16 }); combo (pageControls, "pingpong_div", { x, Y + 92, 90, 28 }); x += 98; }
                if (f == 10) { label ("SPACE", { x, Y + 72, 160, 16 }); combo (pageControls, "conv_ir", { x, Y + 92, 160, 28 }); x += 168; }
                for (auto& e : extra)
                {
                    auto* prm = proc.apvts.getParameter (e);
                    auto lab = prm->getName (40).fromFirstOccurrenceOf (" ", false, false).toUpperCase();
                    if (lab.isEmpty()) lab = prm->getName (40).toUpperCase();
                    knob (pageControls, e, lab, { x, Y + 70, 78, 100 }, 46, e == "eq_low" || e == "eq_mid" || e == "eq_high" || e == "flanger_fb" || e == "trans_attack" || e == "trans_sustain");
                    x += 80;
                }
                knob (pageControls, id + "_mix", "MIX", { X + 642, Y + 70, 78, 100 }, 46);
                knob (pageControls, id + "_out", "OUTPUT", { X + 722, Y + 70, 78, 100 }, 46, true);
                if (f == 7 || f == 9) label ("cada capa tiene su envio (FILTER > SENDS)", { X + 4, Y + 130, 160, 34 });
                break;
            }
            case 6:   // ARP
            {
                label ("ARP", { X + 4, Y + 10, 60, 16 }); sw (pageControls, "arp_on", { X + 8, Y + 32, 56, 26 });
                label ("MODE", { X + 80, Y + 10, 110, 16 }); combo (pageControls, "arp_mode", { X + 80, Y + 30, 110, 28 });
                label ("OCTAVES", { X + 198, Y + 10, 80, 16 }); combo (pageControls, "arp_oct", { X + 198, Y + 30, 80, 28 });
                label ("RATE", { X + 286, Y + 10, 86, 16 }); combo (pageControls, "arp_rate", { X + 286, Y + 30, 86, 28 });
                label ("VELOCITY", { X + 380, Y + 10, 120, 16 }); combo (pageControls, "arp_vel", { X + 380, Y + 30, 120, 28 });
                label ("LATCH", { X + 510, Y + 10, 60, 16 }); sw (pageControls, "arp_latch", { X + 512, Y + 32, 56, 26 });
                knob (pageControls, "arp_gate", "GATE", { X + 590, Y + 4, 100, 110 }, 56);
                knob (pageControls, "arp_swing", "SWING", { X + 694, Y + 4, 100, 110 }, 56);
                label ("Toca las notas sostenidas en tempo (sigue al DAW). Up, Down, Up/Down, Random, Chord y en el orden tocado.", { X + 4, Y + 120, 580, 40 });
                break;
            }
            case 7:   // SEQ
            {
                seqView.setBounds (X + 2, Y + 2, 520, 166);
                sw (pageControls, "seq_on", { X + 534, Y + 4, 54, 24 }); label ("ON", { X + 588, Y + 8, 30, 16 });
                combo (pageControls, "seq_dest", { X + 624, Y + 2, 96, 28 });
                combo (pageControls, "seq_rate", { X + 724, Y + 2, 76, 28 });
                label ("LENGTH", { X + 534, Y + 36, 70, 16 }); combo (pageControls, "seq_len", { X + 604, Y + 34, 60, 26 });
                knob (pageControls, "seq_depth", "DEPTH", { X + 526, Y + 64, 70, 100 }, 40);
                knob (pageControls, "seq_swing", "SWING", { X + 594, Y + 64, 70, 100 }, 40);
                knob (pageControls, "seq_accent", "STEP VEL", { X + 662, Y + 64, 70, 100 }, 40);
                knob (pageControls, "seq_glide", "SMOOTH", { X + 730, Y + 64, 70, 100 }, 40);
                break;
            }
            case 8:   // MACRO
            {
                const char* mn[] = { "TONE", "MOVEMENT", "SPACE", "TEXTURE" };
                for (int m = 0; m < 4; ++m)
                {
                    const int x = X + 4 + m * 200;
                    const int cc = proc.macroCC[(size_t) m].load();
                    label (juce::String (m + 1) + "  " + mn[m] + (cc >= 0 ? "   CC " + juce::String (cc) : juce::String()), { x, Y + 2, 192, 18 });
                    for (int s = 0; s < 3; ++s)
                    {
                        const juce::String t = "m" + juce::String (m + 1) + "t" + juce::String (s + 1), a = "m" + juce::String (m + 1) + "a" + juce::String (s + 1);
                        combo (pageControls, t, { x, Y + 26 + s * 48, 188, 24 });
                        auto* hs = new hk::HSlider (proc.apvts, a, pal, ""); hs->labelW = 0; hs->valueW = 48;
                        pageControls.add (hs); content.addAndMakeVisible (hs); hs->setBounds (x, Y + 50 + s * 48, 188, 22);
                    }
                }
                break;
            }
            case 9:   // VOICE
            {
                label ("VOICES", { X + 10, Y + 10, 90, 16 }); combo (pageControls, "voices", { X + 10, Y + 30, 90, 28 });
                label ("MODE", { X + 110, Y + 10, 100, 16 }); combo (pageControls, "polyMode", { X + 110, Y + 30, 100, 28 });
                label ("BEND", { X + 220, Y + 10, 80, 16 }); combo (pageControls, "bend", { X + 220, Y + 30, 80, 28 });
                label ("MOD WHEEL", { X + 310, Y + 10, 150, 16 }); combo (pageControls, "mwDest", { X + 310, Y + 30, 150, 28 });
                knob (pageControls, "glide", "GLIDE", { X + 480, Y + 4, 100, 112 }, 56);
                knob (pageControls, "velSens", "VELOCITY", { X + 584, Y + 4, 100, 112 }, 56);
                knob (pageControls, "master", "MASTER", { X + 688, Y + 4, 100, 112 }, 56);
                label ("Mono: una voz con re-disparo. Legato: una voz, sin re-disparo y con glide entre notas ligadas.", { X + 10, Y + 72, 450, 40 });
                label ("Pedal (CC64), aftertouch -> cutoff, CC1 -> rueda. Clic derecho en una macro: MIDI Learn.", { X + 10, Y + 112, 450, 40 });
                break;
            }
            default: break;
        }
        // la vista del preset
        updateScopeText();
        content.repaint (pageArea.expanded (2));
    }

    zfu::Look zlook;

    void updateScopeText()
    {
        const int cur = proc.getCurrentProgram();
        if (juce::isPositiveAndBelow (cur, (int) proc.meta.size()) && proc.factory[(size_t) cur].name == proc.currentName)
        {
            scope.line1 = proc.currentName + "   \xc2\xb7   " + proc.factory[(size_t) cur].category;
            scope.line1 = juce::String (juce::CharPointer_UTF8 (scope.line1.toRawUTF8()));
            scope.line2 = proc.meta[(size_t) cur].desc;
        }
        else { scope.line1 = proc.currentName; scope.line2 = "User preset"; }
    }

    void onPresetChanged()
    {
        lastProgram = proc.getCurrentProgram(); lastName = proc.currentName;
        browser.repaint(); updateScopeText();
        buildPage();
        content.repaint();
    }

    void stepPreset (int d)
    {
        const int n = (int) proc.factory.size(); if (n == 0) return;
        int cur = proc.getCurrentProgram();
        cur = ((cur + d) % n + n) % n;
        proc.loadPreset (cur);
        browser.showPresetCategory (cur);
        onPresetChanged();
    }

    void timerCallback() override
    {
        if (page == 0) scope.repaint();
        if (page == 7) seqView.repaint();
        if (page == 2) sampleView.repaint();
        if (proc.getCurrentProgram() != lastProgram || proc.currentName != lastName) onPresetChanged();
        static int f = 0;
        if (++f % 6 == 0) { fcurve.repaint(); envView.repaint(); for (auto& r : layerRows) { r.name->repaint(); r.power->repaint(); r.solo->repaint(); r.mute->repaint(); } for (auto* q : quickPow) q->repaint(); if (page == 5) fxChain.repaint(); nameB.repaint(); favB.repaint(); }
    }

    void presetMenu()
    {
        juce::PopupMenu m; std::map<juce::String, juce::PopupMenu> cats;
        for (int i = 0; i < (int) proc.factory.size(); ++i) cats[proc.factory[(size_t) i].category].addItem (1 + i, proc.factory[(size_t) i].name, true, proc.currentName == proc.factory[(size_t) i].name);
        for (auto& c : proc.categories()) m.addSubMenu (c, cats[c]);
        auto users = proc.userPresets();
        if (! users.isEmpty()) { juce::PopupMenu u; for (int i = 0; i < users.size(); ++i) u.addItem (5000 + i, users[i]); m.addSubMenu ("User", u); }
        m.showMenuAsync (juce::PopupMenu::Options().withParentComponent (this), [this, users] (int r)
        {
            if (r <= 0) return;
            if (r < 5000) { proc.loadPreset (r - 1); browser.showPresetCategory (r - 1); onPresetChanged(); }
            else if (proc.loadUser (users[r - 5000])) { proc.setStateInformation (nullptr, 0); onPresetChanged(); }
        });
    }
    void savePreset()
    {
        auto* w = new juce::AlertWindow ("Save preset", "Name:", juce::MessageBoxIconType::NoIcon);
        w->addTextEditor ("name", proc.currentName);
        w->addButton ("Save", 1, juce::KeyPress (juce::KeyPress::returnKey)); w->addButton ("Cancel", 0);
        w->enterModalState (true, juce::ModalCallbackFunction::create ([this, w] (int r)
        {
            if (r == 1) { juce::MemoryBlock mb; proc.getStateInformation (mb); proc.saveUser (w->getTextEditorContents ("name")); browser.rebuild(); onPresetChanged(); }
        }), true);
    }
    void folderMenu()
    {
        juce::PopupMenu m;
        m.addItem (1, "Load WAV into layer " + juce::String::charToString ((juce::juce_wchar) ('A' + layer)) + "...");
        m.addItem (2, "Open user preset folder");
        m.addItem (3, "Open sample folder (Documents/zerofive/ABYSS Samples)");
        m.showMenuAsync (juce::PopupMenu::Options().withParentComponent (this), [this] (int r)
        {
            if (r == 1) loadWav();
            else if (r == 2) proc.userDir().revealToUser();
            else if (r == 3) { auto d = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("zerofive").getChildFile ("ABYSS Samples"); d.createDirectory(); d.revealToUser(); }
        });
    }
    void loadWav()
    {
        auto d = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("zerofive").getChildFile ("ABYSS Samples"); d.createDirectory();
        chooser = std::make_unique<juce::FileChooser> ("Load sample", d, "*.wav;*.aif;*.aiff;*.flac");
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this] (const juce::FileChooser& fc)
        {
            auto f = fc.getResult(); if (! f.existsAsFile()) return;
            proc.loadUserSample (layer, f); showPage (2);
        });
    }
    void settingsMenu()
    {
        juce::PopupMenu m;
        m.addSectionHeader ("HUSTLE ABYSS v1.0  -  " + juce::String ((int) proc.factory.size()) + " presets");
        m.addItem (1, "Panic (all notes off)");
        m.addItem (2, "Voice settings (VOICE page)");
        m.addItem (3, "Clear favorites");
        m.showMenuAsync (juce::PopupMenu::Options().withParentComponent (this), [this] (int r)
        {
            if (r == 1) proc.keyboard.allNotesOff (1);
            else if (r == 2) showPage (9);
            else if (r == 3) { proc.favFile().deleteFile(); browser.rebuild(); }
        });
    }
    void tagMenu()
    {
        // etiquetas de todos los presets agrupadas
        std::map<juce::String, juce::StringArray> groups;
        for (auto& mt : proc.meta)
            for (auto& t : juce::StringArray::fromTokens (mt.tags, ",", ""))
            { const auto g = t.upToFirstOccurrenceOf (":", false, false), v = t.fromFirstOccurrenceOf (":", false, false); if (v.isNotEmpty()) groups[g].addIfNotAlreadyThere (t); }
        static const std::map<juce::String, juce::String> nice { { "type", "Instrument type" }, { "char", "Character" }, { "atm", "Atmosphere" }, { "bright", "Brightness" }, { "move", "Movement" }, { "src", "Sound source" } };
        juce::PopupMenu m; std::vector<juce::String> ids;
        m.addItem (1, "Clear filters", ! browser.tagFilters.isEmpty());
        for (auto& [g, tags] : groups)
        {
            juce::PopupMenu sub; auto sorted = tags; sorted.sort (true);
            for (auto& t : sorted) { ids.push_back (t); sub.addItem (100 + (int) ids.size() - 1, t.fromFirstOccurrenceOf (":", false, false), true, browser.tagFilters.contains (t)); }
            m.addSubMenu (nice.count (g) ? nice.at (g) : g, sub);
        }
        m.showMenuAsync (juce::PopupMenu::Options().withParentComponent (this), [this, ids] (int r)
        {
            if (r == 1) browser.tagFilters.clear();
            else if (r >= 100) { const auto t = ids[(size_t) (r - 100)]; if (browser.tagFilters.contains (t)) browser.tagFilters.removeString (t); else browser.tagFilters.add (t); }
            browser.rebuild(); tagsB.repaint();
        });
    }
};
