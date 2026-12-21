#pragma once
#include "Processor.h"
#include "ZFLook.h"

// =====================================================================================
//  ZF DRUMVAULT - interfaz (lienzo 1600 x 1066, se abre a 1280 x 853 como la referencia)
// =====================================================================================
namespace dui
{
    using R = juce::Rectangle<float>;
    inline const juce::Colour bg { 0xff080303 }, text { 0xffe3d9d2 }, dim { 0xff8f7f78 }, amber { 0xffffc46a }, amberDim { 0xff7a4d18 }, red { 0xff8e1b1b }, line { 0xff3a1c1a };
    inline void panel (juce::Graphics& g, R r, float c = 6.0f)
    {
        g.setColour (juce::Colours::black.withAlpha (0.5f)); g.fillRoundedRectangle (r.translated (0, 2), c);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff2a0d0c), r.getX(), r.getY(), juce::Colour (0xff120605), r.getX(), r.getBottom(), false)); g.fillRoundedRectangle (r, c);
        g.setColour (juce::Colour (0xff4d2420)); g.drawRoundedRectangle (r.reduced (0.6f), c, 1.2f);
        g.setColour (juce::Colours::black.withAlpha (0.7f)); g.drawRoundedRectangle (r.reduced (2.2f), c, 1.0f);
    }
    inline void well (juce::Graphics& g, R r) { g.setColour (juce::Colour (0xff070202)); g.fillRoundedRectangle (r, 4); g.setColour (juce::Colour (0xff3a1a17)); g.drawRoundedRectangle (r, 4, 1.0f); }
    inline void button (juce::Graphics& g, R r, bool hover, bool on, juce::Colour onCol = amber)
    {
        r = r.reduced (1);
        if (on) { g.setColour (onCol.withAlpha (0.18f)); g.fillRoundedRectangle (r.expanded (3), 5); }
        g.setGradientFill (juce::ColourGradient (juce::Colour (on ? 0xff3a2016 : (hover ? 0xff2a1412 : 0xff1c0c0b)), r.getX(), r.getY(), juce::Colour (0xff0c0404), r.getX(), r.getBottom(), false));
        g.fillRoundedRectangle (r, 4);
        g.setColour (on ? onCol.withAlpha (0.9f) : juce::Colour (0xff4a2a26)); g.drawRoundedRectangle (r, 4, on ? 1.5f : 1.0f);
    }
    inline void led (juce::Graphics& g, juce::Point<float> c, bool on, float r = 5.0f)
    {
        if (on) { g.setColour (amber.withAlpha (0.3f)); g.fillEllipse (c.x - r * 2, c.y - r * 2, r * 4, r * 4); }
        g.setColour (on ? amber : juce::Colour (0xff3a2a1a)); g.fillEllipse (c.x - r, c.y - r, r * 2, r * 2);
    }
    inline void screw (juce::Graphics& g, float x, float y)
    {
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff7a706a), x - 5, y - 5, juce::Colour (0xff1a1312), x + 5, y + 5, false)); g.fillEllipse (x - 6.5f, y - 6.5f, 13, 13);
        g.setColour (juce::Colours::black.withAlpha (0.8f)); g.drawLine (x - 4, y + 2, x + 4, y - 2, 1.4f);
    }
    inline void label (juce::Graphics& g, const juce::String& s, R r, float h = 14.0f, juce::Colour c = text, juce::Justification j = juce::Justification::centred)
    {
        g.setColour (c); g.setFont (zfc::font (h, false, 0.04f)); g.drawText (s, r, j);
    }
}

class DrumVaultEditor : public hk::ScaledEditor, public juce::DragAndDropContainer, private juce::Timer
{
public:
    using R = juce::Rectangle<float>;

    // ------------------------------------------------------------------ boton generico de la UI
    struct B : public hk::Btn {};

    // ------------------------------------------------------------------ navegador
    struct Row { juce::String text, key, sub; int kind = 0; int idx = -1; };   // kind: 0 carpeta/accion, 1 sonido, 2 kit, 3 kit de usuario, 4 atras
    struct Browser : public juce::Component, public juce::SettableTooltipClient
    {
        DrumVaultEditor& ed; std::vector<Row> rows; int scroll = 0, hover = -1; juce::String selKey; const int rowH = 24;
        explicit Browser (DrumVaultEditor& e) : ed (e) {}
        int visible() const { return getHeight() / rowH; }
        void paint (juce::Graphics& g) override
        {
            for (int i = 0; i < visible() && i + scroll < (int) rows.size(); ++i)
            {
                const auto& r = rows[(size_t) (i + scroll)];
                auto a = R (0, (float) (i * rowH), (float) getWidth(), (float) rowH);
                const bool sel = r.key.isNotEmpty() && r.key == selKey;
                if (sel) { g.setColour (dui::amber.withAlpha (0.16f)); g.fillRect (a); }
                else if (i + scroll == hover) { g.setColour (juce::Colours::white.withAlpha (0.05f)); g.fillRect (a); }
                float x = 8;
                if (r.kind == 0 || r.kind == 4)
                {
                    g.setColour (dui::dim); juce::Path p;
                    if (r.kind == 4) { p.startNewSubPath (x + 8, a.getCentreY() - 5); p.lineTo (x + 3, a.getCentreY()); p.lineTo (x + 8, a.getCentreY() + 5); }
                    else { p.startNewSubPath (x + 3, a.getCentreY() - 5); p.lineTo (x + 8, a.getCentreY()); p.lineTo (x + 3, a.getCentreY() + 5); }
                    g.strokePath (p, juce::PathStrokeType (1.6f));
                    g.setColour (juce::Colour (0xff9a7a5a)); g.fillRoundedRectangle (x + 16, a.getCentreY() - 6, 16, 12, 2);
                    x += 40;
                }
                else { g.setColour (r.kind == 1 ? dui::amber.withAlpha (0.7f) : dui::dim); g.fillEllipse (x + 4, a.getCentreY() - 3, 6, 6); x += 18; }
                dui::label (g, r.text, a.withTrimmedLeft (x).withTrimmedRight (60), 14.5f, sel ? dui::amber : dui::text, juce::Justification::centredLeft);
                if (r.sub.isNotEmpty()) dui::label (g, r.sub, a.withTrimmedRight (26).withTrimmedLeft (a.getWidth() - 110), 11.5f, dui::dim, juce::Justification::centredRight);
                if (r.kind == 1) { g.setColour (ed.proc.favorites.contains (r.key) ? dui::amber : dui::dim.withAlpha (0.4f)); hk::icon::star (g, R (a.getRight() - 22, a.getY() + 5, 14, 14), ed.proc.favorites.contains (r.key), 1.2f); }
            }
            // barra de scroll
            if ((int) rows.size() > visible())
            {
                const float h = (float) getHeight() * visible() / (float) rows.size(), y = (float) getHeight() * scroll / (float) rows.size();
                g.setColour (juce::Colour (0xff5a3a30)); g.fillRoundedRectangle ((float) getWidth() - 5, y, 4, juce::jmax (16.0f, h), 2);
            }
        }
        int rowAt (juce::Point<int> p) const { const int i = p.y / rowH + scroll; return juce::isPositiveAndBelow (i, (int) rows.size()) ? i : -1; }
        void mouseMove (const juce::MouseEvent& e) override { hover = rowAt (e.getPosition()); repaint(); }
        void mouseExit (const juce::MouseEvent&) override { hover = -1; repaint(); }
        void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w) override { scroll = juce::jlimit (0, juce::jmax (0, (int) rows.size() - visible()), scroll - (int) std::round (w.deltaY * 8)); repaint(); }
        void mouseDown (const juce::MouseEvent& e) override
        {
            const int i = rowAt (e.getPosition()); if (i < 0) return;
            const auto r = rows[(size_t) i];
            if (r.kind == 1 && e.x > getWidth() - 28) { ed.proc.toggleFavorite (r.key); repaint(); return; }
            if (r.kind == 1) { selKey = r.key; ed.proc.preview (r.key); if (e.getNumberOfClicks() > 1) ed.loadToSelected (r.key); repaint(); }
            else if (e.getNumberOfClicks() == 1) ed.browserAction (r);
        }
        void mouseDrag (const juce::MouseEvent& e) override
        {
            if (e.getDistanceFromDragStart() < 8) return;
            const int i = rowAt (e.getMouseDownPosition()); if (i < 0) return;
            const auto& r = rows[(size_t) i];
            if (r.kind == 1) ed.startDragging ("snd|" + r.key, this);
        }
    };

    // ------------------------------------------------------------------ tira de canal (destino de arrastre)
    struct Strip : public juce::Component, public juce::DragAndDropTarget, public juce::FileDragAndDropTarget
    {
        DrumVaultEditor& ed; int ch; bool dragOver = false;
        Strip (DrumVaultEditor& e, int c) : ed (e), ch (c) { setInterceptsMouseClicks (true, true); }
        void mouseDown (const juce::MouseEvent&) override { ed.selectChannel (ch); }
        bool isInterestedInDragSource (const SourceDetails& d) override { return d.description.toString().startsWith ("snd|"); }
        void itemDragEnter (const SourceDetails&) override { dragOver = true; ed.content.repaint(); }
        void itemDragExit (const SourceDetails&) override { dragOver = false; ed.content.repaint(); }
        void itemDropped (const SourceDetails& d) override { dragOver = false; ed.proc.setChannelSound (ch, d.description.toString().substring (4), {}); ed.selectChannel (ch); }
        bool isInterestedInFileDrag (const juce::StringArray& f) override { return f.size() > 0 && (f[0].endsWithIgnoreCase (".wav") || f[0].endsWithIgnoreCase (".aif") || f[0].endsWithIgnoreCase (".aiff") || f[0].endsWithIgnoreCase (".mp3") || f[0].endsWithIgnoreCase (".flac")); }
        void filesDropped (const juce::StringArray& f, int, int) override { ed.proc.setChannelSound (ch, "file:" + f[0], {}); ed.selectChannel (ch); }
        void paintOverChildren (juce::Graphics& g) override { if (dragOver) { g.setColour (dui::amber.withAlpha (0.25f)); g.fillRoundedRectangle (getLocalBounds().toFloat(), 6); } }
    };

    // ------------------------------------------------------------------ pad
    struct Pad : public juce::Component, public juce::DragAndDropTarget, public juce::FileDragAndDropTarget
    {
        DrumVaultEditor& ed; int idx; bool over = false;
        Pad (DrumVaultEditor& e, int i) : ed (e), idx (i) {}
        int slot() const { return ed.proc.bank.load() * 16 + idx; }
        void mouseDown (const juce::MouseEvent& e) override
        {
            ed.selPad = slot();
            if (e.mods.isPopupMenu()) { ed.padMenu (slot(), this); return; }
            ed.proc.triggerPad (slot(), juce::jlimit (0.3f, 1.0f, 1.0f - (float) e.y / (float) getHeight() * 0.6f));
            ed.content.repaint();
        }
        bool isInterestedInDragSource (const SourceDetails& d) override { return d.description.toString().startsWith ("snd|"); }
        void itemDragEnter (const SourceDetails&) override { over = true; repaint(); }
        void itemDragExit (const SourceDetails&) override { over = false; repaint(); }
        void itemDropped (const SourceDetails& d) override { over = false; ed.proc.setPadSound (slot(), d.description.toString().substring (4)); repaint(); }
        bool isInterestedInFileDrag (const juce::StringArray&) override { return true; }
        void filesDropped (const juce::StringArray& f, int, int) override { ed.proc.setPadSound (slot(), "file:" + f[0]); repaint(); }
        void paint (juce::Graphics& g) override
        {
            auto r = getLocalBounds().toFloat().reduced (2);
            const float fl = ed.proc.padFlash[(size_t) slot()].load();
            const bool sel = ed.selPad == slot();
            g.setColour (juce::Colours::black.withAlpha (0.6f)); g.fillRoundedRectangle (r.translated (0, 2), 6);
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xff4a1a14).interpolatedWith (dui::amber, fl * 0.35f), r.getX(), r.getY(), juce::Colour (0xff250b09), r.getX(), r.getBottom(), false));
            g.fillRoundedRectangle (r, 6);
            g.setColour (sel || fl > 0.05f ? dui::amber.withAlpha (juce::jmax (0.6f, fl)) : juce::Colour (0xff5a2a22)); g.drawRoundedRectangle (r, 6, sel ? 2.0f : 1.0f);
            if (over) { g.setColour (dui::amber.withAlpha (0.3f)); g.fillRoundedRectangle (r, 6); }
            const char rowL = (char) ('A' + idx / 4);
            dui::label (g, juce::String::charToString ((juce::juce_wchar) rowL) + juce::String (idx % 4 + 1), r.reduced (8, 5), 15.0f, dui::text, juce::Justification::topLeft);
            const auto& s = ed.proc.pads[(size_t) slot()];
            const juce::String sub = s.link >= 0 ? "CH " + juce::String (s.link + 1) : (s.key.isNotEmpty() ? ed.proc.keyName (s.key) : juce::String ("vacio"));
            g.setColour (dui::dim); g.setFont (zfc::font (10.5f)); g.drawFittedText (sub, r.reduced (6, 4).toNearestInt(), juce::Justification::bottomLeft, 2, 0.8f);
        }
    };

    // ------------------------------------------------------------------ waveform del canal
    struct Wave : public juce::Component
    {
        DrumVaultEditor& ed; int drag = -1;
        explicit Wave (DrumVaultEditor& e) : ed (e) {}
        void paint (juce::Graphics& g) override
        {
            auto r = getLocalBounds().toFloat();
            const auto* s = ed.proc.chSample[(size_t) ed.sel].load();
            const float st = ed.proc.val (dv::cp (ed.sel, "start")), en = ed.proc.val (dv::cp (ed.sel, "end"));
            g.setColour (juce::Colours::black.withAlpha (0.35f)); g.fillRect (r.withWidth (r.getWidth() * st)); g.fillRect (r.withLeft (r.getX() + r.getWidth() * en));
            if (s != nullptr && s->size() > 4)
            {
                const int W = (int) r.getWidth(); const bool rev = ed.proc.on (dv::cp (ed.sel, "rev"));
                for (int x = 0; x < W; ++x)
                {
                    const int a = (int) ((double) x / W * s->size()), b = juce::jmax (a + 1, (int) ((double) (x + 1) / W * s->size()));
                    float m = 0; for (int k = a; k < b && k < s->size(); k += juce::jmax (1, (b - a) / 32)) m = juce::jmax (m, std::abs (s->L[(size_t) k]));
                    const float h = m * r.getHeight() * 0.48f; const float fx = (float) x / W;
                    const int px = rev ? W - 1 - x : x;
                    g.setColour ((fx >= st && fx <= en) ? juce::Colour (0xffe2c8b0) : juce::Colour (0xff6a5048));
                    g.drawVerticalLine (px, r.getCentreY() - h, r.getCentreY() + h);
                }
            }
            g.setColour (juce::Colour (0xff3a2420)); g.drawHorizontalLine ((int) r.getCentreY(), r.getX(), r.getRight());
            for (float m : { st, en }) { const float x = r.getX() + m * r.getWidth(); g.setColour (dui::amber); g.drawLine (x, r.getY(), x, r.getBottom(), 1.5f); g.fillEllipse (x - 4, r.getY(), 8, 8); }
        }
        void mouseDown (const juce::MouseEvent& e) override
        {
            const float fx = (float) e.x / (float) getWidth();
            drag = std::abs (fx - ed.proc.val (dv::cp (ed.sel, "start"))) < std::abs (fx - ed.proc.val (dv::cp (ed.sel, "end"))) ? 0 : 1;
            mouseDrag (e);
        }
        void mouseDrag (const juce::MouseEvent& e) override
        {
            const float fx = juce::jlimit (0.0f, 1.0f, (float) e.x / (float) getWidth());
            if (drag == 0) ed.proc.setParam (dv::cp (ed.sel, "start"), juce::jmin (fx, ed.proc.val (dv::cp (ed.sel, "end")) - 0.05f));
            else ed.proc.setParam (dv::cp (ed.sel, "end"), juce::jmax (fx, ed.proc.val (dv::cp (ed.sel, "start")) + 0.05f));
            repaint(); ed.content.repaint (412, 255, 400, 26);
        }
        void mouseDoubleClick (const juce::MouseEvent&) override { ed.proc.setParam (dv::cp (ed.sel, "start"), 0); ed.proc.setParam (dv::cp (ed.sel, "end"), 1); repaint(); }
    };

    // ------------------------------------------------------------------ editor de patrones (8 carriles)
    struct Lanes : public juce::Component
    {
        DrumVaultEditor& ed; explicit Lanes (DrumVaultEditor& e) : ed (e) {}
        void paint (juce::Graphics& g) override
        {
            auto r = getLocalBounds().toFloat();
            const auto& G = ed.proc.gen; const double total = juce::jmax (1, G.bars) * G.beatsPerBar;
            std::array<dv::Pattern, 8> copy; std::array<int, 8> sel;
            { const juce::SpinLock::ScopedLockType l (ed.proc.patLock); for (int c = 0; c < 8; ++c) { copy[(size_t) c] = ed.proc.pats[(size_t) c][(size_t) ed.proc.varSel[(size_t) c]]; sel[(size_t) c] = ed.proc.varSel[(size_t) c]; } }
            const float rh = r.getHeight() / 8.0f;
            for (int c = 0; c < 8; ++c)
            {
                auto lane = R (0, c * rh, r.getWidth(), rh).reduced (0, 1.5f);
                g.setColour (c % 2 ? juce::Colour (0xff120606) : juce::Colour (0xff170808)); g.fillRect (lane);
                for (int bt = 0; bt <= (int) total * 4; ++bt)
                {
                    const float x = (float) (bt / (total * 4)) * lane.getWidth();
                    g.setColour (bt % (G.beatsPerBar * 4) == 0 ? juce::Colour (0xff6a3a30) : (bt % 4 == 0 ? juce::Colour (0xff3a1f1a) : juce::Colour (0xff221010)));
                    g.drawVerticalLine ((int) x, lane.getY(), lane.getBottom());
                }
                for (auto& h : copy[(size_t) c].hits)
                {
                    const float x = (float) (h.pos / total) * lane.getWidth(), w = juce::jmax (3.0f, (float) (h.len / total) * lane.getWidth() * 0.8f);
                    g.setColour (dui::amber.withAlpha (0.35f + 0.65f * h.vel / 127.0f)); g.fillRoundedRectangle (x, lane.getY() + 2, w, lane.getHeight() - 4, 2);
                }
                if (ed.proc.patLock8[(size_t) c]) { g.setColour (dui::amber.withAlpha (0.08f)); g.fillRect (lane); }
            }
            const double pb = ed.proc.playBeat.load();
            if (pb >= 0) { const float x = (float) (pb / total) * r.getWidth(); g.setColour (juce::Colours::white.withAlpha (0.7f)); g.drawVerticalLine ((int) x, 0, r.getBottom()); }
        }
        void mouseDown (const juce::MouseEvent& e) override
        {
            // clic: agrega / borra un golpe en la grilla de semicorcheas
            const int c = juce::jlimit (0, 7, (int) (e.y / (getHeight() / 8.0f)));
            const auto& G = ed.proc.gen; const double total = juce::jmax (1, G.bars) * G.beatsPerBar;
            const double pos = std::floor ((double) e.x / getWidth() * total * 4.0) / 4.0;
            const juce::SpinLock::ScopedLockType l (ed.proc.patLock);
            auto& hits = ed.proc.pats[(size_t) c][(size_t) ed.proc.varSel[(size_t) c]].hits;
            auto it = std::find_if (hits.begin(), hits.end(), [pos] (const dv::Hit& h) { return std::abs (h.pos - pos) < 0.13; });
            if (it != hits.end()) hits.erase (it); else { hits.push_back ({ pos, 0.2, e.mods.isShiftDown() ? 60 : 105 }); std::sort (hits.begin(), hits.end(), [] (auto& a, auto& b) { return a.pos < b.pos; }); }
            repaint();
        }
    };

    // ------------------------------------------------------------------ constructor
    explicit DrumVaultEditor (DrumVaultProcessor& p) : hk::ScaledEditor (p, 1600, 1066), proc (p), look (pal), browser (*this), wave (*this), lanes (*this)
    {
        pal.text = dui::text; pal.dim = dui::dim; pal.panel = juce::Colour (0xff1a0909); pal.line = dui::line; pal.knobStyle = 0; pal.lightUI = false;
        pal.accent = dui::amber; pal.accentText = juce::Colours::black;
        pal.font = [] (float h, bool b) { return zfc::font (h, b); };
        pal.labelFont = [] (float h, bool b) { return zfc::font (h, b); };
        look.refresh(); setLookAndFeel (&look);

        // header
        txt (presetB, [this] { return proc.currentName; }, [this] { kitMenu(); }, 18.0f, false, true);
        icon (prevB, [] (juce::Graphics& g, R r) { hk::icon::chevron (g, r, false, 1.8f); }, [this] { stepKit (-1); });
        icon (nextB, [] (juce::Graphics& g, R r) { hk::icon::chevron (g, r, true, 1.8f); }, [this] { stepKit (1); });
        icon (saveB, [] (juce::Graphics& g, R r) { hk::icon::save (g, r, 1.6f); }, [this] { saveKitDialog(); });
        icon (favB, [] (juce::Graphics& g, R r) { hk::icon::star (g, r, false, 1.6f); }, [this] { proc.toggleFavorite ("kit:" + proc.currentName); });
        icon (gearB, [] (juce::Graphics& g, R r) { hk::icon::gear (g, r, 1.6f); }, [this] { settingsMenu(); });
        saveB.setTooltip ("Guardar kit (sonidos, canales, efectos, patrones y sonidos generados)"); favB.setTooltip ("Kit favorito"); gearB.setTooltip ("Ajustes");

        // navegador
        const char* tabs[5] = { "BROWSER", "KITS", "SAMPLES", "GENERATED", "FAVORITES" };
        for (int t = 0; t < 5; ++t) txt (tabB[t], [t, name = juce::String (tabs[t])] { return name; }, [this, t] { setTab (t); }, 12.5f, true, false, [this, t] { return tab == t; });
        search.setTextToShowWhenEmpty ("Buscar: kick dark, snare vinyl, 808...", dui::dim);
        search.setFont (zfc::font (14.0f)); search.setColour (juce::TextEditor::backgroundColourId, juce::Colour (0xff0b0404)); search.setColour (juce::TextEditor::outlineColourId, juce::Colour (0xff3a1a17));
        search.onTextChange = [this] { refreshBrowser(); };
        content.addAndMakeVisible (search); content.addAndMakeVisible (browser);

        // pads
        for (int i = 0; i < 16; ++i) { pads.add (new Pad (*this, i)); content.addAndMakeVisible (pads[i]); }
        for (int b = 0; b < 4; ++b) txt (bankB[b], [b] { return juce::String::charToString ((juce::juce_wchar) ('A' + b)); }, [this, b] { proc.bank = b; selPad = b * 16; content.repaint(); }, 15.0f, true, false, [this, b] { return proc.bank.load() == b; });
        icon (linkB, [] (juce::Graphics& g, R r) { g.drawRoundedRectangle (r.withWidth (r.getWidth() * 0.6f).withHeight (r.getHeight() * 0.45f).translated (0, r.getHeight() * 0.1f), 4, 1.6f); g.drawRoundedRectangle (r.withWidth (r.getWidth() * 0.6f).withHeight (r.getHeight() * 0.45f).translated (r.getWidth() * 0.4f, r.getHeight() * 0.45f), 4, 1.6f); }, [this] { linkPadsToChannels(); });
        icon (gridB, [] (juce::Graphics& g, R r) { for (int k = 0; k < 4; ++k) g.drawRect (r.getX() + (k % 2) * r.getWidth() * 0.55f, r.getY() + (k / 2) * r.getHeight() * 0.55f, r.getWidth() * 0.45f, r.getHeight() * 0.45f, 1.5f); }, [this] { padMenu (selPad, &gridB); });
        icon (moreB, [] (juce::Graphics& g, R r) { for (int k = 0; k < 3; ++k) g.fillEllipse (r.getX() + k * r.getWidth() * 0.4f, r.getCentreY() - 2, 4, 4); }, [this] { openPadEdit(); });
        linkB.setTooltip ("Pads 1-8 del banco = los 8 canales"); gridB.setTooltip ("Opciones del pad elegido"); moreB.setTooltip ("Editar el pad elegido (pitch, volumen, pan, ADSR, start/end, reverse, choke)");

        // seccion de sample
        content.addAndMakeVisible (wave);
        txt (loopB, [] { return juce::String ("LOOP"); }, [this] { toggle (dv::cp (sel, "loop")); }, 12.5f, true, false, [this] { return proc.on (dv::cp (sel, "loop")); });
        icon (revB, [] (juce::Graphics& g, R r) { g.drawEllipse (r.withWidth (r.getWidth() / 2).reduced (1), 1.6f); g.drawEllipse (r.withTrimmedLeft (r.getWidth() / 2).reduced (1), 1.6f); }, [this] { toggle (dv::cp (sel, "rev")); });
        revB.setTooltip ("Reverse (reproduce el sample al reves)");
        icon (smpPrevB, [] (juce::Graphics& g, R r) { hk::icon::chevron (g, r, false, 1.6f); }, [this] { stepSound (-1); });
        icon (smpNextB, [] (juce::Graphics& g, R r) { hk::icon::chevron (g, r, true, 1.6f); }, [this] { stepSound (1); });
        txt (velB, [] { return juce::String ("VEL"); }, [this] { proc.setParam (dv::cp (sel, "vsens"), proc.val (dv::cp (sel, "vsens")) > 1 ? 0.0f : 70.0f); }, 12.5f, false, false, [this] { return proc.val (dv::cp (sel, "vsens")) > 1; });
        txt (polyB, [this] { return "POLY " + juce::String (proc.idx (dv::cp (sel, "poly"))); }, [this] { const int p = proc.idx (dv::cp (sel, "poly")); proc.setParam (dv::cp (sel, "poly"), (float) (p >= 8 ? 1 : p * 2)); }, 12.5f, false, false, [this] { return proc.idx (dv::cp (sel, "poly")) > 1; });
        velB.setTooltip ("Sensibilidad a la velocidad (encendido 70 %)"); polyB.setTooltip ("Voces simultaneas del canal (1, 2, 4, 8)");

        // tiras de canal
        for (int c = 0; c < dv::kCh; ++c)
        {
            auto* s = strips.add (new Strip (*this, c)); content.addAndMakeVisible (s);
            txt (typeB[c], [c] { return juce::String (dv::slotNames()[c]); }, [this, c] { selectChannel (c); soundMenu (c, typeB[c]); }, 13.0f, true, false, [] { return false; });
            txt (fileB[c], [this, c] { return proc.chName[(size_t) c]; }, [this, c] { selectChannel (c); fileMenu (c); }, 11.5f, true, false, [] { return false; });
            txt (soloB[c], [] { return juce::String ("S"); }, [this, c] { toggle (dv::cp (c, "solo")); }, 14.0f, true, false, [this, c] { return proc.on (dv::cp (c, "solo")); });
            txt (muteB[c], [] { return juce::String ("M"); }, [this, c] { toggle (dv::cp (c, "mute")); }, 14.0f, true, false, [this, c] { return proc.on (dv::cp (c, "mute")); });
            stripKnob[c][0] = std::make_unique<hk::Knob> (proc.apvts, dv::cp (c, "pan"), pal, "PAN"); stripKnob[c][0]->slider.getProperties().set ("bipolar", true);
            stripKnob[c][1] = std::make_unique<hk::Knob> (proc.apvts, dv::cp (c, "vol"), pal, "VOL");
            for (auto& k : stripKnob[c]) { k->labelH = 13; k->showValue = false; k->maxKnob = 50; content.addAndMakeVisible (*k); }
            fader[c].setSliderStyle (juce::Slider::LinearVertical); fader[c].setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
            fader[c].setLookAndFeel (&faderLook); content.addAndMakeVisible (fader[c]);
            faderAtt[c] = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, dv::cp (c, "vol"), fader[c]);
        }
        // canal elegido: tune / pitch env / volume / choke / out
        buildSelKnobs();
        chokeC.onChange = [this] { proc.setParam (dv::cp (sel, "choke"), (float) (chokeC.getSelectedItemIndex())); };
        outC.onChange = [this] { proc.setParam (dv::cp (sel, "out"), (float) (outC.getSelectedItemIndex())); };
        for (auto s : { "OFF", "1", "2", "3", "4" }) chokeC.addItem (s, chokeC.getNumItems() + 1);
        outC.addItem ("MAIN", 1); for (int i = 1; i <= 8; ++i) outC.addItem ("OUT " + juce::String (i + 1), i + 1);
        content.addAndMakeVisible (chokeC); content.addAndMakeVisible (outC);
        chokeC.setTooltip ("Choke: los canales del mismo grupo se cortan entre si (hat cerrado corta al abierto)");
        outC.setTooltip ("Salida: MAIN o una salida propia del plugin (activala en el mixer del DAW)");

        // secciones de abajo
        const char* pages[6] = { "CHANNEL FX", "FX 2 / ENV", "PATTERNS", "GENERATOR", "MASTER", "MIDI MAP" };
        for (int t = 0; t < 6; ++t) txt (pageB[t], [t, name = juce::String (pages[t])] { return name; }, [this, t] { setPage (t); }, 11.5f, true, false, [this, t] { return page == t; });
        icon (chUpB, [] (juce::Graphics& g, R r) { hk::icon::chevron (g, r.reduced (0, 2), true, 1.4f); }, [this] { selectChannel ((sel + 1) % 8); });
        buildPages();

        tooltip = std::make_unique<juce::TooltipWindow> (this, 500);
        setTab (0);
        selectChannel (0);
        setPage (0);
        finishSetup();
        startTimerHz (30);
    }
    ~DrumVaultEditor() override { for (auto& f : fader) f.setLookAndFeel (nullptr); setLookAndFeel (nullptr); }

    // ------------------------------------------------------------------ helpers de botones
    void txt (hk::Btn& b, std::function<juce::String()> label, std::function<void()> click, float fh, bool boxed, bool big, std::function<bool()> isOn = nullptr)
    {
        b.onClick = std::move (click);
        b.draw = [label, fh, boxed, big, isOn] (juce::Graphics& g, R r, bool h, bool d)
        {
            const bool on = isOn ? isOn() : false;
            if (boxed) dui::button (g, r, h, on || d);
            dui::label (g, label(), r.reduced (4, 0), fh, on ? dui::amber : (big ? dui::text : dui::text.withAlpha (0.9f)));
        };
        content.addAndMakeVisible (b);
    }
    void icon (hk::Btn& b, std::function<void (juce::Graphics&, R)> d, std::function<void()> click)
    {
        b.onClick = std::move (click);
        b.draw = [d] (juce::Graphics& g, R r, bool h, bool dn) { dui::button (g, r, h, dn); g.setColour (h ? dui::amber : dui::text); d (g, r.reduced (r.getHeight() * 0.28f)); };
        content.addAndMakeVisible (b);
    }
    void toggle (const juce::String& id) { proc.setParam (id, proc.on (id) ? 0.0f : 1.0f); content.repaint(); }

    // ------------------------------------------------------------------ canal elegido
    int sel = 0, selPad = 0, tab = 0, page = 0;
    void buildSelKnobs()
    {
        for (auto& k : selKnobs) content.removeChildComponent (k.get());
        selKnobs.clear();
        const std::pair<const char*, const char*> ids[3] = { { "tune", "TUNE" }, { "penv", "PITCH ENV" }, { "vol", "VOLUME" } };
        for (auto& [id, lab] : ids)
        {
            auto k = std::make_unique<hk::Knob> (proc.apvts, dv::cp (sel, id), pal, lab); k->labelOnTop = true; k->labelH = 14; k->maxKnob = 64;
            if (juce::String (id) != "vol") k->slider.getProperties().set ("bipolar", true);
            content.addAndMakeVisible (*k); selKnobs.push_back (std::move (k));
        }
        layoutSel();
    }
    void layoutSel()
    {
        if (selKnobs.size() == 3) { selKnobs[0]->setBounds (1018, 128, 90, 140); selKnobs[1]->setBounds (1116, 128, 90, 140); selKnobs[2]->setBounds (1250, 128, 100, 140); }
    }
    void selectChannel (int c)
    {
        sel = juce::jlimit (0, 7, c);
        buildSelKnobs();
        chokeC.setSelectedItemIndex (proc.idx (dv::cp (sel, "choke")), juce::dontSendNotification);
        outC.setSelectedItemIndex (proc.idx (dv::cp (sel, "out")), juce::dontSendNotification);
        if (page <= 1) buildPages();
        content.repaint();
    }

    // ------------------------------------------------------------------ navegador
    juce::StringArray path;                // BROWSER: [] raiz, [genero], [genero, instrumento]
    juce::File samplesFolder;
    void setTab (int t) { tab = t; path.clear(); browser.scroll = 0; refreshBrowser(); for (auto& b : tabB) b.repaint(); }
    void refreshBrowser()
    {
        auto& rows = browser.rows; rows.clear();
        const auto q = search.getText().trim().toLowerCase();
        const auto& lib = dv::library();
        auto sound = [&] (const dv::LibEntry& e) { rows.push_back ({ e.name, "lib:" + juce::String (e.id), e.character, 1, e.id }); };
        if (q.isNotEmpty() && (tab == 0 || tab == 4))
        {
            auto toks = juce::StringArray::fromTokens (q, " ", "");
            for (auto& e : lib) { const auto hay = (e.name + " " + e.tags).toLowerCase(); bool ok = true; for (auto& t : toks) if (! hay.contains (t)) { ok = false; break; } if (ok) sound (e); if (rows.size() > 400) break; }
        }
        else if (tab == 0)
        {
            if (path.isEmpty())
            {
                rows.push_back ({ "ZF DrumVault  (" + juce::String ((int) lib.size()) + " sonidos)", {}, {}, 0, -1 });
                for (int g = 0; g < dv::kGenres; ++g) rows.push_back ({ dv::genres()[g], {}, "112", 0, g });
                rows.erase (rows.begin());
            }
            else if (path.size() == 1)
            {
                rows.push_back ({ path[0], {}, {}, 4, -1 });
                juce::StringArray insts; for (auto& e : lib) if (e.genre == path[0] && ! insts.contains (e.instrument)) insts.add (e.instrument);
                for (auto& i : insts) { int n = 0; for (auto& e : lib) if (e.genre == path[0] && e.instrument == i) ++n; rows.push_back ({ i, {}, juce::String (n), 0, -2 }); }
            }
            else
            {
                rows.push_back ({ path[0] + " / " + path[1], {}, {}, 4, -1 });
                for (auto& e : lib) if (e.genre == path[0] && e.instrument == path[1]) sound (e);
            }
        }
        else if (tab == 1)
        {
            const auto& kits = DrumVaultProcessor::factoryKits();
            for (auto& f : proc.kitDir().findChildFiles (juce::File::findFiles, false, "*.dvkit")) rows.push_back ({ f.getFileNameWithoutExtension(), f.getFullPathName(), "USER", 3, -1 });
            for (int i = 0; i < (int) kits.size(); ++i) if (q.isEmpty() || kits[(size_t) i].name.toLowerCase().contains (q)) rows.push_back ({ kits[(size_t) i].name, {}, kits[(size_t) i].genre, 2, i });
        }
        else if (tab == 2)
        {
            rows.push_back ({ "Abrir carpeta de samples...", {}, {}, 0, -10 });
            rows.push_back ({ "Cargar WAV en el canal " + juce::String (sel + 1) + "...", {}, {}, 0, -11 });
            if (samplesFolder.isDirectory())
                for (auto& f : samplesFolder.findChildFiles (juce::File::findFiles, true, "*.wav;*.aif;*.aiff;*.flac;*.mp3"))
                    if (q.isEmpty() || f.getFileName().toLowerCase().contains (q)) { rows.push_back ({ f.getFileNameWithoutExtension(), "file:" + f.getFullPathName(), {}, 1, -1 }); if (rows.size() > 600) break; }
        }
        else if (tab == 3)
        {
            for (int i = (int) proc.generated.size() - 1; i >= 0; --i) { const auto& g = proc.generated[(size_t) i]; rows.push_back ({ juce::String (dv::instNames()[g.second.inst]) + " " + g.first.substring (4, 10).toUpperCase(), g.first, dv::genres()[g.second.genre], 1, -1 }); }
            for (auto& f : proc.generatedDir().findChildFiles (juce::File::findFiles, false, "*.wav")) rows.push_back ({ f.getFileNameWithoutExtension(), "file:" + f.getFullPathName(), "WAV", 1, -1 });
        }
        else
        {
            for (auto& k : proc.favorites) if (! k.startsWith ("kit:")) rows.push_back ({ proc.keyName (k), k, "FAV", 1, -1 });
            for (auto& k : proc.favorites) if (k.startsWith ("kit:")) rows.push_back ({ k.substring (4), {}, "KIT", 2, kitIndex (k.substring (4)) });
            for (auto& k : proc.recent) rows.push_back ({ proc.keyName (k), k, "RECIENTE", 1, -1 });
        }
        browser.scroll = juce::jlimit (0, juce::jmax (0, (int) rows.size() - browser.visible()), browser.scroll);
        browser.repaint();
    }
    int kitIndex (const juce::String& n) const { const auto& k = DrumVaultProcessor::factoryKits(); for (int i = 0; i < (int) k.size(); ++i) if (k[(size_t) i].name == n) return i; return -1; }
    void browserAction (const Row& r)
    {
        if (r.kind == 4) { path.remove (path.size() - 1); browser.scroll = 0; refreshBrowser(); return; }
        if (r.kind == 2) { if (r.idx >= 0) loadKit (r.idx); return; }
        if (r.kind == 3) { proc.loadUserKit (juce::File (r.key)); afterKit(); return; }
        if (r.idx == -10) { chooser = std::make_unique<juce::FileChooser> ("Carpeta de samples", samplesFolder); chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories, [this] (const juce::FileChooser& fc) { if (fc.getResult().isDirectory()) { samplesFolder = fc.getResult(); refreshBrowser(); } }); return; }
        if (r.idx == -11) { fileMenu (sel); return; }
        if (tab == 0) { path.add (r.text); browser.scroll = 0; refreshBrowser(); }
    }
    void loadToSelected (const juce::String& key) { proc.setChannelSound (sel, key, {}); content.repaint(); }
    void stepSound (int d)
    {
        // siguiente / anterior sonido del mismo genero e instrumento que el actual
        const auto key = proc.chKey[(size_t) sel]; if (! key.startsWith ("lib:")) return;
        const auto& lib = dv::library(); const int id = key.substring (4).getIntValue(); if (! juce::isPositiveAndBelow (id, (int) lib.size())) return;
        const auto& e = lib[(size_t) id];
        std::vector<int> same; for (auto& x : lib) if (x.genre == e.genre && x.instrument == e.instrument) same.push_back (x.id);
        auto it = std::find (same.begin(), same.end(), id); int i = (int) (it - same.begin()); i = ((i + d) % (int) same.size() + (int) same.size()) % (int) same.size();
        proc.setChannelSound (sel, "lib:" + juce::String (same[(size_t) i]), {}); proc.preview ("lib:" + juce::String (same[(size_t) i]));
        content.repaint();
    }
    void soundMenu (int c, juce::Component& target)
    {
        // sonidos del tipo de la ranura, por genero
        const auto& lib = dv::library();
        juce::PopupMenu m; std::map<int, juce::PopupMenu> sub;
        for (auto& e : lib) if (e.slot == c || (c == 5 && e.slot == 4) || (c == 4 && e.slot == 5)) sub[e.params.genre].addItem (10000 + e.id, e.name, true, proc.chKey[(size_t) c] == "lib:" + juce::String (e.id));
        for (auto& [g, s] : sub) m.addSubMenu (dv::genres()[g], s);
        m.addSeparator(); m.addItem (1, "Cargar WAV...");
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&target), [this, c] (int r) { if (r >= 10000) { proc.setChannelSound (c, "lib:" + juce::String (r - 10000), {}); proc.preview ("lib:" + juce::String (r - 10000)); content.repaint(); } else if (r == 1) fileMenu (c); });
    }
    void fileMenu (int c)
    {
        chooser = std::make_unique<juce::FileChooser> ("Cargar sample en el canal " + juce::String (c + 1), samplesFolder, "*.wav;*.aif;*.aiff;*.flac;*.mp3");
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this, c] (const juce::FileChooser& fc) { if (fc.getResult().existsAsFile()) { proc.setChannelSound (c, "file:" + fc.getResult().getFullPathName(), {}); content.repaint(); } });
    }

    // ------------------------------------------------------------------ kits
    void loadKit (int i) { proc.loadKit (i); afterKit(); }
    void afterKit() { selectChannel (sel); refreshBrowser(); content.repaint(); }
    void stepKit (int d) { const int n = (int) DrumVaultProcessor::factoryKits().size(); int c = proc.getCurrentProgram(); loadKit (((c + d) % n + n) % n); }
    void kitMenu()
    {
        const auto& kits = DrumVaultProcessor::factoryKits();
        juce::PopupMenu m; std::map<juce::String, juce::PopupMenu> sub; juce::StringArray order;
        for (int i = 0; i < (int) kits.size(); ++i) { if (! order.contains (kits[(size_t) i].genre)) order.add (kits[(size_t) i].genre); sub[kits[(size_t) i].genre].addItem (1 + i, kits[(size_t) i].name, true, proc.currentName == kits[(size_t) i].name); }
        m.addSectionHeader ("KITS DE FABRICA (" + juce::String ((int) kits.size()) + ")");
        for (auto& o : order) m.addSubMenu (o, sub[o]);
        auto files = proc.kitDir().findChildFiles (juce::File::findFiles, false, "*.dvkit");
        if (! files.isEmpty()) { juce::PopupMenu um; for (int i = 0; i < files.size(); ++i) um.addItem (5000 + i, files[i].getFileNameWithoutExtension()); m.addSubMenu ("Mis kits", um); }
        m.addSeparator(); m.addItem (9000, "Guardar kit...");
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&presetB), [this, files] (int r)
        {
            if (r <= 0) return; if (r < 5000) loadKit (r - 1); else if (r < 9000) { proc.loadUserKit (files[r - 5000]); afterKit(); } else saveKitDialog();
        });
    }
    void saveKitDialog()
    {
        auto* w = new juce::AlertWindow ("Guardar kit", "Nombre del kit:", juce::MessageBoxIconType::NoIcon);
        w->addTextEditor ("name", proc.currentName + " Mio");
        w->addButton ("Guardar", 1, juce::KeyPress (juce::KeyPress::returnKey)); w->addButton ("Cancelar", 0);
        w->enterModalState (true, juce::ModalCallbackFunction::create ([this, w] (int r) { if (r == 1) { proc.saveUserKit (w->getTextEditorContents ("name")); refreshBrowser(); content.repaint(); } }), true);
    }
    void settingsMenu()
    {
        juce::PopupMenu m;
        m.addItem (1, "Abrir carpeta de kits"); m.addItem (2, "Abrir carpeta de sonidos generados"); m.addItem (3, "Abrir carpeta de MIDI");
        m.addSeparator(); m.addItem (4, "Ir a MIDI MAP"); m.addItem (5, "Ir a MASTER");
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&gearB), [this] (int r)
        {
            if (r == 1) proc.kitDir().revealToUser(); else if (r == 2) proc.generatedDir().revealToUser(); else if (r == 3) hk::midiFolder ("DRUMVAULT").revealToUser();
            else if (r == 4) setPage (5); else if (r == 5) setPage (4);
        });
    }

    // ------------------------------------------------------------------ pads
    void linkPadsToChannels() { const int b = proc.bank.load() * 16; for (int i = 0; i < 8; ++i) { proc.pads[(size_t) (b + i)].link = i; proc.padSample[(size_t) (b + i)].store (nullptr); } content.repaint(); }
    void padMenu (int slot, juce::Component* target)
    {
        juce::PopupMenu m, link;
        for (int c = 0; c < 8; ++c) link.addItem (100 + c, "Canal " + juce::String (c + 1) + " (" + dv::slotNames()[c] + ")", true, proc.pads[(size_t) slot].link == c);
        m.addSectionHeader ("PAD " + juce::String::charToString ((juce::juce_wchar) ('A' + (slot % 16) / 4)) + juce::String (slot % 4 + 1) + "  banco " + juce::String::charToString ((juce::juce_wchar) ('A' + slot / 16)));
        m.addItem (1, "Usar el sonido elegido en el navegador", browser.selKey.isNotEmpty());
        m.addSubMenu ("Disparar un canal", link);
        m.addItem (2, "Cargar WAV...");
        m.addItem (3, "Editar pad (pitch, volumen, ADSR...)");
        m.addItem (4, "Vaciar pad");
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (target), [this, slot] (int r)
        {
            if (r == 1) proc.setPadSound (slot, browser.selKey);
            else if (r >= 100) { proc.pads[(size_t) slot].link = r - 100; proc.padSample[(size_t) slot].store (nullptr); }
            else if (r == 2) { chooser = std::make_unique<juce::FileChooser> ("Sample del pad", samplesFolder, "*.wav;*.aif;*.aiff;*.flac;*.mp3"); chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this, slot] (const juce::FileChooser& fc) { if (fc.getResult().existsAsFile()) proc.setPadSound (slot, "file:" + fc.getResult().getFullPathName()); }); }
            else if (r == 3) { selPad = slot; openPadEdit(); }
            else if (r == 4) { proc.pads[(size_t) slot] = dv::PadSlot(); proc.padSample[(size_t) slot].store (nullptr); }
            content.repaint();
        });
    }
    struct PadEdit : public juce::Component
    {
        DrumVaultEditor& ed; juce::OwnedArray<juce::Slider> s; juce::StringArray names; hk::Btn close, rev, chokeB;
        explicit PadEdit (DrumVaultEditor& e) : ed (e) {}
        void paint (juce::Graphics& g) override
        {
            auto r = getLocalBounds().toFloat(); g.setColour (juce::Colour (0xff0c0404)); g.fillRoundedRectangle (r, 8); g.setColour (dui::amber.withAlpha (0.6f)); g.drawRoundedRectangle (r.reduced (1), 8, 1.4f);
            const int slot = ed.selPad;
            dui::label (g, "PAD " + juce::String::charToString ((juce::juce_wchar) ('A' + slot / 16)) + "-" + juce::String::charToString ((juce::juce_wchar) ('A' + (slot % 16) / 4)) + juce::String (slot % 4 + 1) + "   " + (ed.proc.pads[(size_t) slot].link >= 0 ? "dispara el canal " + juce::String (ed.proc.pads[(size_t) slot].link + 1) : ed.proc.keyName (ed.proc.pads[(size_t) slot].key)), R (16, 8, r.getWidth() - 140, 26), 16.0f, dui::text, juce::Justification::centredLeft);
            for (int i = 0; i < s.size(); ++i) dui::label (g, names[i], R (s[i]->getX() - 10.0f, (float) s[i]->getBottom(), (float) s[i]->getWidth() + 20, 16), 12.0f, dui::dim);
        }
    };
    void openPadEdit()
    {
        padEdit = std::make_unique<PadEdit> (*this);
        auto& pe = *padEdit; auto& P = proc.pads[(size_t) selPad];
        struct Def { const char* n; float lo, hi, step; float* v; };
        std::vector<Def> defs = { { "PITCH", -24, 24, 0.01f, &P.pitch }, { "VOLUME", -36, 6, 0.1f, &P.vol }, { "PAN", -100, 100, 1, &P.pan }, { "ATTACK", 0, 1000, 1, &P.a }, { "DECAY", 5, 5000, 1, &P.d },
                                  { "SUSTAIN", 0, 100, 1, &P.s }, { "RELEASE", 5, 3000, 1, &P.r }, { "START", 0, 0.95f, 0.001f, &P.start }, { "END", 0.05f, 1, 0.001f, &P.end }, { "VELOCITY", 0, 1, 0.01f, &P.vsens } };
        int i = 0;
        for (auto& d : defs)
        {
            auto* sl = pe.s.add (new juce::Slider (juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow));
            sl->setRange (d.lo, d.hi, d.step); sl->setValue (*d.v, juce::dontSendNotification); sl->setTextBoxStyle (juce::Slider::TextBoxBelow, false, 70, 18);
            sl->setRotaryParameters (juce::MathConstants<float>::pi * 1.2f, juce::MathConstants<float>::pi * 2.8f, true);
            float* target = d.v; sl->onValueChange = [sl, target] { *target = (float) sl->getValue(); };
            pe.addAndMakeVisible (sl); pe.names.add (d.n);
            sl->setBounds (20 + (i % 5) * 110, 46 + (i / 5) * 120, 90, 90); ++i;
        }
        pe.rev.onClick = [this] { auto& p = proc.pads[(size_t) selPad]; p.rev = ! p.rev; padEdit->repaint(); };
        pe.rev.draw = [this] (juce::Graphics& g, R r, bool h, bool) { dui::button (g, r, h, proc.pads[(size_t) selPad].rev); dui::label (g, "REVERSE", r, 13.0f); };
        pe.chokeB.onClick = [this] { auto& p = proc.pads[(size_t) selPad]; p.choke = (p.choke + 1) % 5; padEdit->repaint(); };
        pe.chokeB.draw = [this] (juce::Graphics& g, R r, bool h, bool) { const int c = proc.pads[(size_t) selPad].choke; dui::button (g, r, h, c > 0); dui::label (g, "CHOKE " + (c > 0 ? juce::String (c) : juce::String ("OFF")), r, 13.0f); };
        pe.close.onClick = [this] { padEdit.reset(); };
        pe.close.draw = [] (juce::Graphics& g, R r, bool h, bool) { dui::button (g, r, h, false); dui::label (g, "CERRAR", r, 13.0f); };
        for (auto* b : { &pe.rev, &pe.chokeB, &pe.close }) pe.addAndMakeVisible (b);
        pe.rev.setBounds (580, 60, 110, 30); pe.chokeB.setBounds (580, 100, 110, 30); pe.close.setBounds (580, 230, 110, 30);
        content.addAndMakeVisible (pe); pe.setBounds (420, 300, 720, 290); pe.toFront (false);
    }

    // ------------------------------------------------------------------ paginas de abajo
    juce::OwnedArray<juce::Component> pageItems;
    std::vector<std::function<void (juce::Graphics&)>> pagePaint;
    hk::Knob* pk (const juce::String& id, const juce::String& lab, int cx, int cy, int sz = 46, bool bip = false)
    {
        auto* k = new hk::Knob (proc.apvts, id, pal, lab); k->labelH = 13; k->showValue = true; k->maxKnob = (float) sz;
        if (bip) k->slider.getProperties().set ("bipolar", true);
        k->setBounds (cx - sz / 2 - 18, cy - sz / 2, sz + 36, sz + 40);
        pageItems.add (k); content.addAndMakeVisible (k); return k;
    }
    hk::Btn* pb (std::function<juce::String()> label, std::function<void()> click, R r, std::function<bool()> isOn = nullptr, float fh = 12.5f)
    {
        auto* b = new hk::Btn(); pageItems.add (b);
        txt (*b, std::move (label), std::move (click), fh, true, false, std::move (isOn));
        b->setBounds (r.toNearestInt()); return b;
    }
    void fxPanel (R r, const juce::String& title, const juce::String& onId)
    {
        pagePaint.push_back ([this, r, title, onId] (juce::Graphics& g)
        {
            dui::panel (g, r, 6);
            g.setColour (juce::Colour (0xff1a0707)); g.fillRoundedRectangle (r.withHeight (32).reduced (3), 4);
            dui::label (g, title, R (r.getX() + 32, r.getY() + 4, r.getWidth() - 40, 24), 14.0f, dui::text, juce::Justification::centredLeft);
            if (onId.isNotEmpty()) dui::led (g, { r.getX() + 18, r.getY() + 16 }, proc.on (onId), 5.0f);
        });
        if (onId.isNotEmpty()) { auto* b = new hk::Btn(); b->onClick = [this, onId] { toggle (onId); }; b->setTooltip ("Encender / apagar"); pageItems.add (b); content.addAndMakeVisible (b); b->setBounds ((int) r.getX() + 6, (int) r.getY() + 4, 26, 26); }
    }
    void buildPages()
    {
        pageItems.clear(); pagePaint.clear();
        genreC.reset(); barsC.reset(); sigC.reset(); resC.reset(); genSl.clear();
        lanes.setVisible (false);
        auto C = [this] (const char* id) { return dv::cp (sel, id); };
        if (page == 0)
        {
            fxPanel ({ 150, 836, 188, 190 }, "SATURATION", C ("satOn")); pk (C ("satDrive"), "DRIVE", 194, 930); pk (C ("satTone"), "TONE", 290, 930);
            fxPanel ({ 352, 836, 288, 190 }, "COMPRESSOR", C ("cmpOn")); pk (C ("cmpThr"), "THRESH", 390, 930, 42); pk (C ("cmpRat"), "RATIO", 458, 930, 42); pk (C ("cmpAtt"), "ATT", 528, 930, 42); pk (C ("cmpRel"), "REL", 598, 930, 42);
            fxPanel ({ 654, 836, 286, 190 }, "EQ", C ("eqOn")); pk (C ("eqLow"), "LOW", 692, 930, 42, true); pk (C ("eqLM"), "LM", 762, 930, 42, true); pk (C ("eqHM"), "HM", 832, 930, 42, true); pk (C ("eqHigh"), "HIGH", 902, 930, 42, true);
            fxPanel ({ 954, 836, 202, 190 }, "FILTER", C ("filOn")); pk (C ("filCut"), "CUTOFF", 1006, 930); pk (C ("filRes"), "RES", 1100, 930);
            { auto* c = new hk::Combo (proc.apvts, C ("filType")); pageItems.add (c); content.addAndMakeVisible (c); c->setBounds (1062, 842, 86, 26); }
            fxPanel ({ 1169, 836, 131, 190 }, "REVERSE", C ("rvsOn")); pk (C ("rvsMix"), "MIX", 1234, 930);
            fxPanel ({ 1312, 836, 250, 190 }, "DELAY", C ("dlyOn")); pk (C ("dlyTime"), "TIME", 1356, 930, 42); pk (C ("dlyFb"), "FDBK", 1436, 930, 42); pk (C ("dlyMix"), "MIX", 1514, 930, 42);
        }
        else if (page == 1)
        {
            fxPanel ({ 150, 836, 190, 190 }, "TRANSIENT", C ("trnOn")); pk (C ("trnAtk"), "ATTACK", 196, 930, 46, true); pk (C ("trnSus"), "SUSTAIN", 292, 930, 46, true);
            fxPanel ({ 352, 836, 130, 190 }, "DISTORTION", C ("dstOn")); pk (C ("dstAmt"), "AMOUNT", 417, 930);
            fxPanel ({ 494, 836, 190, 190 }, "BITCRUSH", C ("crsOn")); pk (C ("crsBits"), "BITS", 540, 930); pk (C ("crsRate"), "RATE", 636, 930);
            fxPanel ({ 696, 836, 370, 190 }, "AMP ENVELOPE", {}); pk (C ("atk"), "ATTACK", 744, 930, 42); pk (C ("dec"), "DECAY", 834, 930, 42); pk (C ("sus"), "SUSTAIN", 924, 930, 42); pk (C ("rel"), "RELEASE", 1014, 930, 42);
            fxPanel ({ 1078, 836, 484, 190 }, "PLAYBACK", {}); pk (C ("vsens"), "VELOCITY", 1128, 930, 42); pk (C ("ptime"), "P.ENV TIME", 1216, 930, 42); pk (C ("poly"), "POLY", 1300, 930, 42);
            pb ([] { return juce::String ("NOTE LENGTH"); }, [this, C] { toggle (C ("gate")); }, { 1360, 880, 180, 30 }, [this, C] { return proc.on (C ("gate")); });
            pb ([] { return juce::String ("REVERSE SAMPLE"); }, [this, C] { toggle (C ("rev")); }, { 1360, 918, 180, 30 }, [this, C] { return proc.on (C ("rev")); });
            pb ([] { return juce::String ("LOOP"); }, [this, C] { toggle (C ("loop")); }, { 1360, 956, 180, 30 }, [this, C] { return proc.on (C ("loop")); });
        }
        else if (page == 2) buildPatternPage();
        else if (page == 3) buildGeneratorPage();
        else if (page == 4)
        {
            fxPanel ({ 150, 836, 150, 190 }, "SATURATION", {}); pk ("mSat", "DRIVE", 225, 930);
            fxPanel ({ 312, 836, 250, 190 }, "COMPRESSOR", "mCompOn"); pk ("mThr", "THRESH", 380, 930); pk ("mRatio", "RATIO", 490, 930);
            fxPanel ({ 574, 836, 250, 190 }, "EQ", {}); pk ("mLow", "LOW", 642, 930, 46, true); pk ("mHigh", "HIGH", 752, 930, 46, true);
            fxPanel ({ 836, 836, 150, 190 }, "TRANSIENT", {}); pk ("mTrans", "PUNCH", 911, 930, 46, true);
            fxPanel ({ 998, 836, 250, 190 }, "LIMITER", "mLimOn"); pk ("mCeil", "CEILING", 1066, 930); pk ("mOut", "OUTPUT", 1176, 930, 46, true);
            fxPanel ({ 1260, 836, 302, 190 }, "MASTER METER", {});
            pagePaint.push_back ([this] (juce::Graphics& g)
            {
                for (int c = 0; c < 2; ++c)
                {
                    auto r = R (1300.0f + c * 40, 880, 24, 130); dui::well (g, r);
                    const float db = juce::Decibels::gainToDecibels (proc.masterMeter[c].load(), -60.0f); const float f = juce::jlimit (0.0f, 1.0f, (db + 60.0f) / 60.0f);
                    auto fillR = r.reduced (3).withTop (r.reduced (3).getBottom() - r.reduced (3).getHeight() * f);
                    g.setGradientFill (juce::ColourGradient (juce::Colour (0xffff5a3a), 0, r.getY(), dui::amber, 0, r.getBottom(), false)); g.fillRect (fillR);
                }
                const float pkDb = juce::Decibels::gainToDecibels (juce::jmax (proc.masterMeter[0].load(), proc.masterMeter[1].load()), -60.0f);
                dui::label (g, juce::String (pkDb, 1) + " dB", R (1390, 900, 150, 24), 18.0f, dui::amber);
                dui::label (g, "Picos del master (despues del limitador)", R (1390, 930, 160, 40), 11.0f, dui::dim);
            });
        }
        else buildMidiPage();
        content.repaint (0, 800, 1600, 266);
    }
    void setPage (int p) { page = p; buildPages(); for (auto& b : pageB) b.repaint(); }

    // ---- PATTERNS
    std::unique_ptr<juce::ComboBox> genreC, barsC, sigC, resC;
    juce::OwnedArray<juce::Slider> genSl;
    void buildPatternPage()
    {
        fxPanel ({ 150, 836, 540, 190 }, "PATTERN GENERATOR", {});
        auto combo = [this] (std::unique_ptr<juce::ComboBox>& c, juce::StringArray items, int selIdx, R r, std::function<void (int)> on)
        {
            c = std::make_unique<juce::ComboBox>(); c->addItemList (items, 1); c->setSelectedItemIndex (selIdx, juce::dontSendNotification);
            c->onChange = [cc = c.get(), on] { on (cc->getSelectedItemIndex()); };
            content.addAndMakeVisible (*c); c->setBounds (r.toNearestInt());
        };
        auto& G = proc.gen;
        combo (genreC, dv::genres(), G.genre, { 300, 842, 150, 24 }, [this] (int i) { proc.gen.genre = i; proc.gen.swing = dv::profile (i).swing; proc.gen.bpm = dv::profile (i).bpm; buildPages(); });
        const int barsList[5] = { 1, 2, 4, 8, 16 }; int bi = 1; for (int k = 0; k < 5; ++k) if (barsList[k] == G.bars) bi = k;
        combo (barsC, { "1 BAR", "2 BARS", "4 BARS", "8 BARS", "16 BARS" }, bi, { 456, 842, 80, 24 }, [this, barsList] (int i) { proc.gen.bars = barsList[i]; lanes.repaint(); });
        combo (sigC, { "4/4", "3/4", "6/8", "5/4", "7/8" }, G.beatsPerBar == 3 ? (G.resolution == 2 ? 2 : 1) : (G.beatsPerBar == 5 ? 3 : (G.beatsPerBar == 7 ? 4 : 0)), { 540, 842, 60, 24 },
               [this] (int i) { const int b[5] = { 4, 3, 3, 5, 4 }; proc.gen.beatsPerBar = b[i]; if (i == 2) proc.gen.resolution = 2; if (i == 4) proc.gen.beatsPerBar = 4, proc.gen.resolution = 1; lanes.repaint(); });
        combo (resC, dv::resolutions(), G.resolution, { 604, 842, 76, 24 }, [this] (int i) { proc.gen.resolution = i; });
        struct D { const char* n; float* v; };
        std::vector<D> ds = { { "DENSITY", &G.density }, { "COMPLEX", &G.complexity }, { "SWING", &G.swing }, { "HUMANIZE", &G.humanize }, { "VEL VAR", &G.velVar },
                              { "PROB", &G.probability }, { "SYNCOP", &G.syncopation }, { "REPEAT", &G.repetition }, { "RANDOM", &G.variation }, { "INTENSITY", &G.intensity } };
        genSl.clear();
        for (int i = 0; i < (int) ds.size(); ++i)
        {
            auto* s = genSl.add (new juce::Slider (juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::NoTextBox));
            s->setRange (0, 1, 0.01); s->setValue (*ds[(size_t) i].v, juce::dontSendNotification); s->setRotaryParameters (juce::MathConstants<float>::pi * 1.2f, juce::MathConstants<float>::pi * 2.8f, true);
            float* t = ds[(size_t) i].v; s->onValueChange = [this, s, t] { *t = (float) s->getValue(); content.repaint (150, 836, 540, 190); };
            content.addAndMakeVisible (s); s->setBounds (168 + (i % 5) * 104, 880 + (i / 5) * 72, 40, 40);
        }
        pagePaint.push_back ([this, ds] (juce::Graphics& g)
        {
            for (int i = 0; i < (int) ds.size(); ++i) dui::label (g, juce::String (ds[(size_t) i].n) + " " + juce::String ((int) (*ds[(size_t) i].v * 100)), R (148.0f + (i % 5) * 104, 921.0f + (i / 5) * 72, 104, 16), 11.0f, dui::dim);
            dui::label (g, juce::String (juce::roundToInt (proc.gen.bpm)) + " BPM", R (600, 870, 80, 18), 13.0f, dui::amber);
        });
        // carriles
        fxPanel ({ 702, 836, 860, 190 }, {}, {});
        content.addAndMakeVisible (lanes); lanes.setVisible (true); lanes.setBounds (836, 868, 600, 152);
        pagePaint.push_back ([this] (juce::Graphics& g)
        {
            for (int c = 0; c < 8; ++c) dui::label (g, juce::String (c + 1) + " " + dv::slotNames()[c], R (712, 868.0f + c * 19, 70, 19), 11.5f, dui::text, juce::Justification::centredLeft);
            dui::label (g, "Clic en la grilla: agregar / borrar golpe (Shift = suave)", R (836, 842, 420, 20), 11.0f, dui::dim, juce::Justification::centredLeft);
        });
        for (int c = 0; c < 8; ++c)
        {
            const float y = 868.0f + c * 19;
            pb ([] { return juce::String ("G"); }, [this, c] { proc.generatePattern (c, true); lanes.repaint(); }, { 784, y, 24, 18 }, nullptr, 10.5f)->setTooltip ("Generar solo este instrumento (las 4 variaciones)");
            pb ([] { return juce::String ("L"); }, [this, c] { proc.patLock8[(size_t) c] = ! proc.patLock8[(size_t) c]; lanes.repaint(); }, { 810, y, 24, 18 }, [this, c] { return proc.patLock8[(size_t) c]; }, 10.5f)->setTooltip ("Bloquear: MASTER GENERATE no lo cambia");
            auto* d = new hk::DragSource(); pageItems.add (d);
            d->makeFile = [this, c] { return proc.exportMidi (c); }; d->onClick = [this, c] { auto f = proc.exportMidi (c); if (f.existsAsFile()) f.revealToUser(); };
            d->draw = [] (juce::Graphics& g, R r, bool h, bool) { dui::button (g, r, h, false); g.setColour (h ? dui::amber : dui::text); hk::icon::grip (g, r.reduced (5, 3)); };
            d->setTooltip ("Arrastra el MIDI de este instrumento al DAW (clic: abre la carpeta)");
            content.addAndMakeVisible (d); d->setBounds (1440, (int) y, 26, 18);
            pb ([this, c] { return juce::String::charToString ((juce::juce_wchar) ('A' + proc.varSel[(size_t) c])); }, [this, c] { proc.varSel[(size_t) c] = (proc.varSel[(size_t) c] + 1) % 4; lanes.repaint(); content.repaint(); }, { 1468, y, 24, 18 }, nullptr, 10.5f)->setTooltip ("Variacion de este instrumento");
        }
        pb ([] { return juce::String ("GEN ALL"); }, [this] { proc.generateAll (true); lanes.repaint(); }, { 1496, 868, 60, 40 }, nullptr, 9.5f)->setTooltip ("Genera el beat completo (respeta los bloqueos)");
        for (int v = 0; v < 4; ++v) pb ([v] { return juce::String::charToString ((juce::juce_wchar) ('A' + v)); }, [this, v] { proc.setVariation (v); lanes.repaint(); content.repaint(); }, { 1496.0f + (v % 2) * 30, 912.0f + (v / 2) * 22, 28, 20 }, [this, v] { return proc.varSel[0] == v; }, 11.0f);
        pb ([this] { return juce::String (proc.internalPlay.load() ? "STOP" : "PLAY"); }, [this] { proc.internalPlay = ! proc.internalPlay.load(); }, { 1496, 958, 60, 22 }, [this] { return proc.internalPlay.load(); }, 11.0f)->setTooltip ("Escuchar el patron (sin el DAW)");
        pb ([] { return juce::String ("SYNC DAW"); }, [this] { toggle ("patPlay"); }, { 1496, 982, 60, 20 }, [this] { return proc.on ("patPlay"); }, 9.0f)->setTooltip ("El patron suena cuando el DAW esta en play");
        auto* all = new hk::DragSource(); pageItems.add (all);
        all->makeFile = [this] { return proc.exportMidi (-1); }; all->onClick = [this] { auto f = proc.exportMidi (-1); if (f.existsAsFile()) f.revealToUser(); };
        all->draw = [] (juce::Graphics& g, R r, bool h, bool) { dui::button (g, r, h, false); g.setColour (h ? dui::amber : dui::text); g.setFont (zfc::font (9.5f)); g.drawText ("DRAG BEAT", r, juce::Justification::centred); };
        all->setTooltip ("Arrastra el beat completo (8 instrumentos) al DAW; clic: exporta el .mid");
        content.addAndMakeVisible (all); all->setBounds (1496, 1004, 60, 20);
    }

    // ---- GENERATOR
    std::array<juce::String, 4> lastVars;
    void buildGeneratorPage()
    {
        auto& P = proc.genParams;
        fxPanel ({ 150, 836, 1100, 190 }, "SOUND GENERATOR", {});
        auto combo = [this] (juce::StringArray items, int s, R r, std::function<void (int)> on)
        {
            auto* c = new juce::ComboBox(); c->addItemList (items, 1); c->setSelectedItemIndex (s, juce::dontSendNotification); c->onChange = [c, on] { on (c->getSelectedItemIndex()); };
            pageItems.add (c); content.addAndMakeVisible (c); c->setBounds (r.toNearestInt());
        };
        combo (dv::instNames(), P.inst, { 330, 842, 130, 24 }, [this] (int i) { proc.genParams.inst = i; });
        combo (dv::genres(), P.genre, { 466, 842, 130, 24 }, [this] (int i) { proc.genParams.genre = i; });
        juce::StringArray chars; for (auto& c : dv::genericChars()) chars.add (c.name);
        combo (chars, P.character % 10, { 602, 842, 120, 24 }, [this] (int i)
        {
            // el caracter carga su receta como punto de partida
            const auto& ch = proc.genParams.inst == dv::iKick ? dv::kickChars() : proc.genParams.inst == dv::iSnare ? dv::snareChars() : (proc.genParams.inst == dv::iHat || proc.genParams.inst == dv::iOpenHat) ? dv::hatChars() : dv::genericChars();
            const auto& c = ch[(size_t) i]; auto& p = proc.genParams; p.character = i;
            float* f[12] = { &p.pitch, &p.attack, &p.decay, &p.body, &p.transient, &p.tone, &p.saturation, &p.distortion, &p.noise, &p.room, &p.texture, &p.dynamics };
            const float v[12] = { c.pitch, c.attack, c.decay, c.body, c.transient, c.tone, c.sat, c.dist, c.noise, c.room, c.texture, c.dyn };
            for (int k = 0; k < 12; ++k) if (! proc.genLock[(size_t) k + 3]) *f[k] = v[k];
            buildPages();
        });
        float* f[12] = { &P.pitch, &P.attack, &P.decay, &P.body, &P.transient, &P.tone, &P.saturation, &P.distortion, &P.noise, &P.room, &P.texture, &P.dynamics };
        const char* n[12] = { "PITCH", "ATTACK", "DECAY", "BODY", "TRANSIENT", "TONE", "SATURATION", "DISTORTION", "NOISE", "ROOM", "TEXTURE", "DYNAMICS" };
        for (int k = 0; k < 12; ++k)
        {
            auto* s = new juce::Slider (juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::NoTextBox); pageItems.add (s);
            s->setRange (0, 1, 0.01); s->setValue (*f[k], juce::dontSendNotification); s->setRotaryParameters (juce::MathConstants<float>::pi * 1.2f, juce::MathConstants<float>::pi * 2.8f, true);
            float* t = f[k]; s->onValueChange = [this, s, t] { *t = (float) s->getValue(); content.repaint (150, 836, 1100, 190); };
            content.addAndMakeVisible (s); s->setBounds (172 + (k % 6) * 92, 878 + (k / 6) * 74, 42, 42);
            pb ([] { return juce::String (""); }, [this, k] { proc.genLock[(size_t) k + 3] = ! proc.genLock[(size_t) k + 3]; content.repaint(); }, { 218.0f + (k % 6) * 92, 880.0f + (k / 6) * 74, 16, 16 }, [this, k] { return proc.genLock[(size_t) k + 3]; }, 8.0f)->setTooltip ("Bloquear este parametro");
        }
        pagePaint.push_back ([this, f, n] (juce::Graphics& g)
        {
            for (int k = 0; k < 12; ++k) dui::label (g, juce::String (n[k]) + " " + juce::String ((int) (*f[k] * 100)), R (150.0f + (k % 6) * 92, 921.0f + (k / 6) * 74, 92, 16), 10.5f, dui::dim);
            dui::label (g, "candado = parametro fijo", R (330, 868, 200, 14), 10.0f, dui::dim, juce::Justification::centredLeft);
            if (proc.lastRef.ok) dui::label (g, proc.lastRef.report, R (740, 1004, 500, 18), 10.5f, dui::amber, juce::Justification::centredLeft);
        });
        const float bx = 740;
        pb ([] { return juce::String ("GENERATE"); }, [this] { proc.generateSound (0, true, sel); proc.preview (proc.chKey[(size_t) sel]); refreshAfterGen(); }, { bx, 842, 120, 30 })->setTooltip ("Genera un sonido nuevo y lo carga en el canal elegido");
        pb ([] { return juce::String ("4 VARIATIONS"); }, [this] { proc.generateVariations (lastVars); refreshAfterGen(); }, { bx + 126, 842, 120, 30 });
        pb ([] { return juce::String ("GENERATE KIT"); }, [this] { proc.generateKit(); refreshAfterGen(); }, { bx + 252, 842, 120, 30 })->setTooltip ("Genera los 8 canales con la receta actual");
        pb ([] { return juce::String ("REGENERATE"); }, [this] { proc.generateSound (0, true, sel); proc.preview (proc.chKey[(size_t) sel]); refreshAfterGen(); }, { bx + 378, 842, 120, 30 })->setTooltip ("Otra version del sonido del canal elegido (respeta los bloqueos)");
        for (int v = 0; v < 4; ++v)
        {
            pb ([this, v] { return lastVars[(size_t) v].isEmpty() ? "VAR " + juce::String (v + 1) : "VAR " + juce::String (v + 1) + "  " + lastVars[(size_t) v].substring (4, 8).toUpperCase(); },
                [this, v] { if (lastVars[(size_t) v].isNotEmpty()) proc.preview (lastVars[(size_t) v]); }, { bx + v * 126.0f, 880, 92, 26 }, nullptr, 11.0f)->setTooltip ("Escuchar la variacion");
            pb ([] { return juce::String ("USE"); }, [this, v] { if (lastVars[(size_t) v].isNotEmpty()) { proc.setChannelSound (sel, lastVars[(size_t) v], {}); content.repaint(); } }, { bx + v * 126.0f + 94, 880, 30, 26 }, nullptr, 10.0f)->setTooltip ("Cargar en el canal elegido");
        }
        pb ([] { return juce::String ("SAVE TO GENERATED"); }, [this] { auto f = proc.saveGenerated (proc.chKey[(size_t) sel]); if (f.existsAsFile()) { refreshBrowser(); savedMsg = "Guardado: " + f.getFileName(); } content.repaint(); }, { bx, 914, 186, 28 });
        auto* exp = new hk::DragSource(); pageItems.add (exp);
        exp->makeFile = [this] { const auto* s = proc.chSample[(size_t) sel].load(); if (s == nullptr) return juce::File(); auto f = proc.generatedDir().getChildFile ("Export").getNonexistentChildFile (juce::File::createLegalFileName (proc.chName[(size_t) sel]), ".wav"); dv::writeWav (*s, f); return f; };
        exp->onClick = [this] { auto f = exp2(); if (f.existsAsFile()) f.revealToUser(); };
        exp->draw = [] (juce::Graphics& g, R r, bool h, bool) { dui::button (g, r, h, false); dui::label (g, "EXPORT WAV (drag)", r, 12.0f); };
        exp->setTooltip ("Arrastra el sonido del canal al DAW como WAV, o clic para exportarlo");
        content.addAndMakeVisible (exp); exp->setBounds ((int) bx + 192, 914, 186, 28);
        pb ([] { return juce::String ("REFERENCE ANALYSIS..."); }, [this] { openReference(); }, { bx, 950, 378, 28 })->setTooltip ("Analiza un audio de referencia (tempo, swing, densidad, brillo, graves) y crea sonidos y patrones originales parecidos. No copia audio.");
        pagePaint.push_back ([this] (juce::Graphics& g) { if (savedMsg.isNotEmpty()) dui::label (g, savedMsg, R (1126, 914, 120, 28), 10.5f, dui::amber); });
        // panel de la derecha: lo que se genero
        fxPanel ({ 1262, 836, 300, 190 }, "CANAL " + juce::String (sel + 1), {});
        pagePaint.push_back ([this] (juce::Graphics& g) { dui::label (g, proc.chName[(size_t) sel], R (1272, 870, 280, 20), 13.0f, dui::amber); g.setColour (dui::dim); g.setFont (zfc::font (11.5f)); g.drawFittedText ("Los sonidos generados quedan en la pestana GENERATED del navegador y se guardan con el proyecto. SAVE TO GENERATED los guarda como WAV.", juce::Rectangle<int> (1272, 900, 280, 80), juce::Justification::topLeft, 5); });
    }
    juce::File exp2() { const auto* s = proc.chSample[(size_t) sel].load(); if (s == nullptr) return {}; auto f = proc.generatedDir().getChildFile ("Export").getNonexistentChildFile (juce::File::createLegalFileName (proc.chName[(size_t) sel]), ".wav"); dv::writeWav (*s, f); return f; }
    juce::String savedMsg;
    void refreshAfterGen() { if (tab == 3) refreshBrowser(); content.repaint(); }
    void openReference()
    {
        chooser = std::make_unique<juce::FileChooser> ("Audio de referencia", juce::File(), "*.wav;*.mp3;*.aif;*.aiff;*.flac");
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this] (const juce::FileChooser& fc)
        {
            if (! fc.getResult().existsAsFile()) return;
            auto r = proc.analyzeReference (fc.getResult());
            proc.applyReference (r);
            if (! r.ok) savedMsg = r.report;
            afterKit(); buildPages();
        });
    }

    // ---- MIDI MAP
    void buildMidiPage()
    {
        fxPanel ({ 150, 836, 900, 190 }, "PIANO ROLL MAPPING", {});
        for (int c = 0; c < 8; ++c)
        {
            const float x = 170.0f + c * 108;
            pb ([] { return juce::String ("-"); }, [this, c] { proc.setParam (dv::cp (c, "note"), juce::jmax (0.0f, proc.val (dv::cp (c, "note")) - 1)); content.repaint(); }, { x, 932, 30, 24 });
            pb ([] { return juce::String ("+"); }, [this, c] { proc.setParam (dv::cp (c, "note"), juce::jmin (127.0f, proc.val (dv::cp (c, "note")) + 1)); content.repaint(); }, { x + 64, 932, 30, 24 });
            pb ([] { return juce::String ("LEARN"); }, [this, c] { proc.learnCh = c; content.repaint(); }, { x, 962, 94, 24 }, [this, c] { return proc.learnCh.load() == c; }, 11.0f)->setTooltip ("Toca una nota en tu teclado o DAW y queda asignada a este canal");
        }
        pagePaint.push_back ([this] (juce::Graphics& g)
        {
            for (int c = 0; c < 8; ++c)
            {
                const float x = 170.0f + c * 108; const int n = proc.idx (dv::cp (c, "note"));
                dui::label (g, juce::String (c + 1) + " " + dv::slotNames()[c], R (x, 872, 94, 18), 12.5f);
                dui::well (g, R (x, 894, 94, 32));
                dui::label (g, juce::MidiMessage::getMidiNoteName (n, true, true, 4) + "  (" + juce::String (n) + ")", R (x, 894, 94, 16), 13.0f, dui::amber);
                dui::label (g, "FL " + juce::MidiMessage::getMidiNoteName (n, true, true, 5) + "  ABL " + juce::MidiMessage::getMidiNoteName (n, true, true, 3), R (x, 910, 94, 14), 9.5f, dui::dim);
            }
            dui::label (g, "Arriba: nombre estandar (C4 = 60). Abajo: como lo muestra FL Studio y Ableton.", R (170, 994, 860, 20), 11.0f, dui::dim, juce::Justification::centredLeft);
        });
        fxPanel ({ 1062, 836, 500, 190 }, "MIDI", {});
        pb ([] { return juce::String ("C4 de FL STUDIO = KICK"); }, [this] { proc.mapPreset (48); content.repaint(); }, { 1076, 872, 230, 28 })->setTooltip ("Kick en la nota que FL Studio llama C4 (MIDI 48), snare en C#4, etc.");
        pb ([] { return juce::String ("C4 de ABLETON = KICK"); }, [this] { proc.mapPreset (72); content.repaint(); }, { 1076, 904, 230, 28 })->setTooltip ("Kick en la nota que Ableton llama C4 (MIDI 72)");
        pb ([] { return juce::String ("C4 ESTANDAR (60) = KICK"); }, [this] { proc.mapPreset (60); content.repaint(); }, { 1076, 936, 230, 28 });
        auto* mc = new hk::Combo (proc.apvts, "midiCh"); pageItems.add (mc); content.addAndMakeVisible (mc); mc->setBounds (1420, 872, 120, 26);
        auto* pbk = new hk::HSlider (proc.apvts, "padBase", pal, "PADS"); pbk->labelW = 50; pbk->valueW = 46; pageItems.add (pbk); content.addAndMakeVisible (pbk); pbk->setBounds (1320, 910, 230, 26);
        pagePaint.push_back ([this] (juce::Graphics& g)
        {
            dui::label (g, "CANAL MIDI", R (1320, 872, 100, 26), 12.0f, dui::dim, juce::Justification::centredLeft);
            const int b = proc.idx ("padBase");
            dui::label (g, "Pads del banco activo: " + juce::MidiMessage::getMidiNoteName (b, true, true, 4) + " a " + juce::MidiMessage::getMidiNoteName (b + 15, true, true, 4), R (1320, 940, 230, 20), 11.0f, dui::dim, juce::Justification::centredLeft);
            dui::label (g, "Note off: activa NOTE LENGTH en FX 2 para que el largo de la nota corte el sonido.", R (1076, 972, 470, 40), 11.0f, dui::dim, juce::Justification::centredLeft);
        });
    }

    // ------------------------------------------------------------------ layout y dibujo
    void layoutContent() override
    {
        presetB.setBounds (1170, 37, 204, 46); prevB.setBounds (1128, 37, 42, 46); nextB.setBounds (1374, 37, 42, 46);
        saveB.setBounds (1429, 35, 46, 48); favB.setBounds (1483, 35, 46, 48); gearB.setBounds (1537, 35, 46, 48);
        for (int t = 0; t < 5; ++t) tabB[t].setBounds (44 + t * 68, 119, 66, 30);
        search.setBounds (46, 154, 332, 26); browser.setBounds (46, 184, 334, 186);
        for (int i = 0; i < 16; ++i) pads[i]->setBounds (41 + (i % 4) * 88, 403 + (i / 4) * 81, 84, 77);
        for (int b = 0; b < 4; ++b) bankB[b].setBounds (44 + b * 48, 740, 44, 32);
        linkB.setBounds (252, 740, 40, 32); gridB.setBounds (298, 740, 40, 32); moreB.setBounds (344, 740, 40, 32);
        wave.setBounds (431, 152, 550, 98);
        revB.setBounds (812, 255, 42, 26); loopB.setBounds (860, 255, 54, 26); smpPrevB.setBounds (922, 255, 28, 26); smpNextB.setBounds (952, 255, 28, 26);
        velB.setBounds (1378, 156, 72, 26); polyB.setBounds (1378, 186, 72, 26);
        chokeC.setBounds (1379, 240, 78, 26); outC.setBounds (1485, 240, 78, 26);
        layoutSel();
        for (int c = 0; c < dv::kCh; ++c)
        {
            const int x = 412 + (int) (c * 145.6f);
            strips[c]->setBounds (x, 300, 141, 487); strips[c]->toBack();
            typeB[c].setBounds (x + 10, 335, 121, 26); fileB[c].setBounds (x + 10, 368, 121, 26);
            stripKnob[c][0]->setBounds (x + 30, 402, 82, 80); stripKnob[c][1]->setBounds (x + 30, 486, 82, 80);
            fader[c].setBounds (x + 22, 600, 50, 136);
            soloB[c].setBounds (x + 18, 744, 42, 30); muteB[c].setBounds (x + 76, 744, 42, 30);
        }
        for (int t = 0; t < 6; ++t) pageB[t].setBounds (44, 884 + t * 24, 92, 22);
        chUpB.setBounds (104, 846, 30, 30);
    }

    void paintContent (juce::Graphics& g) override
    {
        g.fillAll (dui::bg);
        // chasis
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff1e0706), 800, 0, juce::Colour (0xff0a0202), 800, 1066, false)); g.fillRect (0, 0, 1600, 1066);
        juce::Random rnd (3); for (int y = 0; y < 1066; y += 2) { g.setColour (juce::Colours::white.withAlpha (0.004f + rnd.nextFloat() * 0.008f)); g.drawHorizontalLine (y, 0, 1600); }
        g.setColour (juce::Colour (0xff3a1512)); g.drawRect (R (3, 3, 1594, 1060), 2.0f);
        for (auto pt : { juce::Point<float> (20, 20), { 1580, 20 }, { 20, 788 }, { 1580, 788 }, { 20, 1046 }, { 1580, 1046 }, { 20, 120 }, { 1580, 120 } }) dui::screw (g, pt.x, pt.y);
        // cabecera
        g.setColour (dui::text); g.setFont (zfc::serif (58.0f, true).italicised()); g.drawText ("ZF", R (88, 4, 140, 60), juce::Justification::centred);
        g.setFont (zfc::serif (19.0f, false, 0.2f)); g.drawText ("AUDIO LABS", R (68, 62, 180, 22), juce::Justification::centred);
        g.setColour (juce::Colour (0xff3a1a17)); g.drawVerticalLine (276, 20, 90);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xffd8cbc0), 0, 8, juce::Colour (0xff8a7a70), 0, 64, false));
        g.setFont (zfc::serif (54.0f, true, 0.06f).italicised()); g.drawText ("ZF - DRUMVAULT", R (480, 2, 660, 62), juce::Justification::centred);
        g.setColour (dui::text.withAlpha (0.85f)); g.setFont (zfc::serif (16.0f, false, 0.35f)); g.drawText (juce::CharPointer_UTF8 ("DRUM SAMPLER  \xc2\xb7  8 CHANNELS"), R (480, 64, 660, 22), juce::Justification::centred);
        dui::panel (g, R (1124, 33, 296, 54), 6);
        g.setColour (juce::Colour (0xff2c100e)); g.drawHorizontalLine (102, 14, 1586);
        // navegador y pads
        dui::panel (g, R (35, 110, 353, 271)); dui::well (g, R (44, 152, 336, 222));
        dui::panel (g, R (35, 392, 353, 392));
        // sample
        dui::panel (g, R (412, 110, 582, 177));
        dui::label (g, "CH " + juce::String (sel + 1) + " - " + dv::slotNames()[sel], R (432, 120, 300, 26), 19.0f, dui::text, juce::Justification::centredLeft);
        dui::label (g, proc.chName[(size_t) sel], R (640, 120, 340, 26), 14.5f, dui::text, juce::Justification::centredRight);
        dui::well (g, R (430, 150, 552, 102));
        {
            const auto* s = proc.chSample[(size_t) sel].load(); const double len = s ? s->size() / s->rate : 0.0;
            const float st = proc.val (dv::cp (sel, "start")), en = proc.val (dv::cp (sel, "end"));
            dui::label (g, "START " + juce::String (len * st, 3) + "s", R (432, 256, 120, 24), 12.5f, dui::text, juce::Justification::centredLeft);
            dui::label (g, "END " + juce::String (len * en, 3) + "s", R (560, 256, 120, 24), 12.5f, dui::text, juce::Justification::centredLeft);
            dui::label (g, "LEN " + juce::String (len * (en - st), 3) + "s", R (690, 256, 120, 24), 12.5f, dui::text, juce::Justification::centredLeft);
        }
        if (proc.on (dv::cp (sel, "rev"))) { g.setColour (dui::amber.withAlpha (0.2f)); g.fillRoundedRectangle (R (812, 255, 42, 26), 4); }
        dui::panel (g, R (1006, 110, 572, 177));
        dui::label (g, juce::String (proc.val (dv::cp (sel, "tune")), 2) + " st", R (1018, 250, 90, 20), 13.0f);
        dui::label (g, juce::String (proc.val (dv::cp (sel, "penv")), 1) + " st", R (1116, 250, 90, 20), 13.0f);
        dui::label (g, juce::String (proc.val (dv::cp (sel, "vol")), 1) + " dB", R (1250, 250, 100, 20), 13.0f);
        g.setColour (dui::line); g.drawVerticalLine (1226, 126, 272); g.drawVerticalLine (1364, 126, 272); g.drawVerticalLine (1472, 126, 272);
        dui::label (g, "PAD", R (1378, 126, 72, 20), 13.0f); dui::label (g, "CHOKE", R (1379, 218, 78, 20), 12.0f); dui::label (g, "OUT", R (1485, 126, 78, 20), 13.0f); dui::label (g, "OUT", R (1485, 218, 78, 20), 12.0f);
        dui::led (g, { 1392, 169 }, proc.val (dv::cp (sel, "vsens")) > 1, 4.5f); dui::led (g, { 1392, 199 }, proc.idx (dv::cp (sel, "poly")) > 1, 4.5f);
        // tiras
        for (int c = 0; c < dv::kCh; ++c)
        {
            const float x = 412 + c * 145.6f;
            dui::panel (g, R (x, 300, 141, 487), 6);
            if (c == sel) { g.setColour (dui::amber.withAlpha (0.55f)); g.drawRoundedRectangle (R (x, 300, 141, 487).reduced (1), 6, 1.6f); }
            dui::label (g, juce::String (c + 1), R (x, 306, 141, 24), 17.0f);
            dui::led (g, { x + 22, 348 }, proc.chFlash[(size_t) c].load() > 0.1f, 4.5f);
            // vumetro
            auto m = R (x + 92, 606, 16, 128); dui::well (g, m);
            const float lv = juce::jlimit (0.0f, 1.0f, (juce::Decibels::gainToDecibels (proc.meter[(size_t) c].load(), -48.0f) + 48.0f) / 48.0f);
            const int segs = 14;
            for (int k = 0; k < segs; ++k)
            {
                const float on = (float) k / segs < lv ? 1.0f : 0.0f;
                g.setColour ((k > 11 ? juce::Colour (0xffff5a3a) : dui::amber).withAlpha (on > 0 ? 1.0f : 0.12f));
                g.fillRect (m.getX() + 3, m.getBottom() - 4 - (k + 1) * 8.6f, m.getWidth() - 6, 6.0f);
            }
            // escala del fader
            g.setColour (dui::dim.withAlpha (0.6f)); for (int k = 0; k < 8; ++k) g.drawHorizontalLine ((int) (608 + k * 17), x + 20, x + 28);
            dui::label (g, juce::String (proc.val (dv::cp (c, "vol")), 1) + " dB", R (x, 566, 141, 18), 12.5f);
            if (proc.on (dv::cp (c, "mute"))) { g.setColour (dui::red.withAlpha (0.5f)); g.fillRoundedRectangle (R (x + 76, 744, 42, 30), 4); }
        }
        // abajo
        dui::panel (g, R (35, 812, 1543, 225), 6);
        dui::well (g, R (44, 846, 58, 30)); dui::label (g, "CH " + juce::String (sel + 1), R (44, 846, 58, 30), 16.0f);
        for (auto& f : pagePaint) f (g);
        if (proc.learnCh.load() >= 0) dui::label (g, "MIDI LEARN: toca una nota para el canal " + juce::String (proc.learnCh.load() + 1), R (412, 286, 580, 14), 11.0f, dui::amber);
    }

    void timerCallback() override
    {
        bool any = false;
        for (auto& f : proc.padFlash) { const float v = f.load(); if (v > 0.01f) { f = v * 0.8f; any = true; } }
        for (auto& f : proc.chFlash) { const float v = f.load(); if (v > 0.01f) { f = v * 0.8f; any = true; } }
        for (int i = 0; i < 16; ++i) pads[i]->repaint();
        content.repaint (412, 300, 1166, 487);
        if (page == 2) lanes.repaint();
        if (page == 4) content.repaint (1260, 836, 302, 190);
        if (++tick % 10 == 0)
        {
            juce::String sig = proc.currentName + juce::String (sel);
            for (int c = 0; c < 8; ++c) sig << proc.chName[(size_t) c];
            if (sig != lastSig) { lastSig = sig; content.repaint(); }
        }
        juce::ignoreUnused (any);
    }

    // fader de canal
    struct FaderLook : public juce::LookAndFeel_V4
    {
        void drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float, float, juce::Slider::SliderStyle, juce::Slider&) override
        {
            const float cx = x + w * 0.5f;
            g.setColour (juce::Colours::black); g.fillRoundedRectangle (cx - 3, (float) y + 6, 6, (float) h - 12, 3);
            auto cap = R (cx - 16, pos - 12, 32, 24);
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xffd8d2cc), cap.getX(), cap.getY(), juce::Colour (0xff57514d), cap.getX(), cap.getBottom(), false)); g.fillRoundedRectangle (cap, 3);
            g.setColour (juce::Colours::black.withAlpha (0.6f)); for (int k = 0; k < 3; ++k) g.drawHorizontalLine ((int) (cap.getY() + 7 + k * 5), cap.getX() + 4, cap.getRight() - 4);
            g.setColour (juce::Colours::black); g.drawRoundedRectangle (cap, 3, 1);
        }
    };

    DrumVaultProcessor& proc;
    hk::Palette pal; hk::Look look; FaderLook faderLook;
    hk::Btn presetB, prevB, nextB, saveB, favB, gearB, tabB[5], bankB[4], linkB, gridB, moreB, loopB, revB, smpPrevB, smpNextB, velB, polyB;
    hk::Btn typeB[8], fileB[8], soloB[8], muteB[8], pageB[6], chUpB;
    juce::TextEditor search; Browser browser; Wave wave; Lanes lanes;
    juce::OwnedArray<Pad> pads; juce::OwnedArray<Strip> strips;
    std::unique_ptr<hk::Knob> stripKnob[8][2]; juce::Slider fader[8]; std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> faderAtt[8];
    std::vector<std::unique_ptr<hk::Knob>> selKnobs;
    juce::ComboBox chokeC, outC;
    std::unique_ptr<PadEdit> padEdit;
    std::unique_ptr<juce::FileChooser> chooser;
    std::unique_ptr<juce::TooltipWindow> tooltip;
    juce::String lastSig; int tick = 0;
};
