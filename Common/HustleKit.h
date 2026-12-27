#pragma once
#include "ZFBase.h"
#include "ZFLook.h"

// =====================================================================================
//  HUSTLE KIT — piezas compartidas por HUSTLE ABYSS, HUSTLE HARMONIZER y HUSTLE AUDIO TO MIDI
//   - editor escalable (lienzo 1600x900, abre a 1280x720, mantiene la proporcion)
//   - notas MIDI, historial deshacer/rehacer, escritura de archivos .mid, arrastre al DAW
//   - nombres de acordes (deteccion a partir de las notas)
//   - piano roll editable (mover, estirar, dibujar, borrar, cortar, seleccionar, velocity)
// =====================================================================================
namespace hk
{
    // ------------------------------------------------------------------ notas
    struct Note
    {
        int pitch = 60; double start = 0, len = 1; int vel = 100;
        bool sel = false; int part = 0;   // part: pista / voz (para exportar en pistas separadas)
        bool operator== (const Note& o) const { return pitch == o.pitch && start == o.start && len == o.len && vel == o.vel; }
    };
    using Notes = std::vector<Note>;

    inline double notesEnd (const Notes& n) { double e = 0; for (auto& x : n) e = juce::jmax (e, x.start + x.len); return e; }

    template <typename T>
    struct History
    {
        std::vector<T> undo, redo; size_t limit = 200;
        void push (const T& s) { undo.push_back (s); if (undo.size() > limit) undo.erase (undo.begin()); redo.clear(); }
        bool doUndo (T& cur) { if (undo.empty()) return false; redo.push_back (cur); cur = undo.back(); undo.pop_back(); return true; }
        bool doRedo (T& cur) { if (redo.empty()) return false; undo.push_back (cur); cur = redo.back(); redo.pop_back(); return true; }
        void clear() { undo.clear(); redo.clear(); }
    };

    // ------------------------------------------------------------------ nombres
    inline juce::String noteName (int pc, bool flats = true)
    {
        static const char* s[] = { "C","C#","D","D#","E","F","F#","G","G#","A","A#","B" };
        static const char* f[] = { "C","Db","D","Eb","E","F","Gb","G","Ab","A","Bb","B" };
        pc = ((pc % 12) + 12) % 12;
        return flats ? f[pc] : s[pc];
    }
    inline juce::String midiName (int n, bool flats = true) { return noteName (n, flats) + juce::String (n / 12 - 1); }

    // tabla de calidades: sufijo + intervalos (con extensiones en su octava real, para armar voicings)
    struct Quality { const char* suffix; std::vector<int> iv; int family; };   // family: 0 mayor 1 menor 2 dom 3 dism 4 sus 5 aum
    inline const std::vector<Quality>& qualities()
    {
        static const std::vector<Quality> q = {
            { "",        { 0, 4, 7 }, 0 },              // 0
            { "m",       { 0, 3, 7 }, 1 },              // 1
            { "dim",     { 0, 3, 6 }, 3 },              // 2
            { "aug",     { 0, 4, 8 }, 5 },              // 3
            { "sus2",    { 0, 2, 7 }, 4 },              // 4
            { "sus4",    { 0, 5, 7 }, 4 },              // 5
            { "maj7",    { 0, 4, 7, 11 }, 0 },          // 6
            { "m7",      { 0, 3, 7, 10 }, 1 },          // 7
            { "7",       { 0, 4, 7, 10 }, 2 },          // 8
            { "m(maj7)", { 0, 3, 7, 11 }, 1 },          // 9
            { "dim7",    { 0, 3, 6, 9 }, 3 },           // 10
            { "m7b5",    { 0, 3, 6, 10 }, 3 },          // 11
            { "6",       { 0, 4, 7, 9 }, 0 },           // 12
            { "m6",      { 0, 3, 7, 9 }, 1 },           // 13
            { "7sus4",   { 0, 5, 7, 10 }, 4 },          // 14
            { "maj9",    { 0, 4, 7, 11, 14 }, 0 },      // 15
            { "m9",      { 0, 3, 7, 10, 14 }, 1 },      // 16
            { "9",       { 0, 4, 7, 10, 14 }, 2 },      // 17
            { "add9",    { 0, 4, 7, 14 }, 0 },          // 18
            { "madd9",   { 0, 3, 7, 14 }, 1 },          // 19
            { "6/9",     { 0, 4, 7, 9, 14 }, 0 },       // 20
            { "m11",     { 0, 3, 7, 10, 14, 17 }, 1 },  // 21
            { "11",      { 0, 7, 10, 14, 17 }, 2 },     // 22
            { "maj7#11", { 0, 4, 7, 11, 18 }, 0 },      // 23
            { "maj9#11", { 0, 4, 7, 11, 14, 18 }, 0 },  // 24
            { "13",      { 0, 4, 7, 10, 14, 21 }, 2 },  // 25
            { "m13",     { 0, 3, 7, 10, 14, 21 }, 1 },  // 26
            { "maj13",   { 0, 4, 7, 11, 14, 21 }, 0 },  // 27
            { "7b9",     { 0, 4, 7, 10, 13 }, 2 },      // 28
            { "7#9",     { 0, 4, 7, 10, 15 }, 2 },      // 29
            { "7#11",    { 0, 4, 7, 10, 18 }, 2 },      // 30
            { "7b13",    { 0, 4, 7, 10, 20 }, 2 },      // 31
            { "7alt",    { 0, 4, 10, 13, 15, 20 }, 2 }, // 32
            { "m7(11)",  { 0, 3, 7, 10, 17 }, 1 },      // 33
            { "add11",   { 0, 4, 7, 17 }, 0 },          // 34
            { "aug7",    { 0, 4, 8, 10 }, 5 },          // 35
            { "maj7#5",  { 0, 4, 8, 11 }, 5 },          // 36
            { "m9b5",    { 0, 3, 6, 10, 14 }, 3 },      // 37
            { "9sus4",   { 0, 5, 7, 10, 14 }, 4 },      // 38
            { "m(add11)",{ 0, 3, 7, 17 }, 1 },          // 39
            { "7b9b13",  { 0, 4, 7, 10, 13, 20 }, 2 },  // 40
            { "13sus4",  { 0, 5, 7, 10, 14, 21 }, 4 },  // 41
            { "m11b5",   { 0, 3, 6, 10, 14, 17 }, 3 },  // 42
            { "5",       { 0, 7 }, 4 },                 // 43
        };
        return q;
    }

    struct ChordGuess { int root = -1, bass = -1, quality = -1; float score = -100; juce::String name; };

    // Nombre del acorde a partir de las notas (respeta extensiones e inversiones)
    inline ChordGuess detectChord (const std::vector<int>& pitches, bool flats = true)
    {
        ChordGuess best;
        if (pitches.empty()) return best;
        int bass = 1000, mask = 0;
        for (int p : pitches) { bass = juce::jmin (bass, p); mask |= 1 << (((p % 12) + 12) % 12); }
        const int bpc = bass % 12;
        int count = 0; for (int i = 0; i < 12; ++i) if (mask & (1 << i)) ++count;
        if (count == 1) { best.root = bpc; best.bass = bpc; best.quality = -1; best.name = noteName (bpc, flats); best.score = 0; return best; }
        const auto& Q = qualities();
        for (int root = 0; root < 12; ++root)
        {
            const bool rootIn = (mask >> root) & 1;
            for (int qi = 0; qi < (int) Q.size(); ++qi)
            {
                const auto& q = Q[(size_t) qi];
                int tm = 0; for (int iv : q.iv) tm |= 1 << ((root + iv) % 12);
                const int fifth = 1 << ((root + 7) % 12);
                const bool hasSeventhOrMore = q.iv.size() >= 4;
                int need = tm; if (hasSeventhOrMore && (tm & fifth)) need &= ~fifth;   // la quinta puede faltar
                if (! rootIn) need &= ~(1 << root);                                       // voicing sin fundamental
                if ((mask & need) != need) continue;
                int extras = 0, matched = 0;
                for (int i = 0; i < 12; ++i) { const bool in = (mask >> i) & 1; if (in && ! ((tm >> i) & 1)) ++extras; if (in && ((tm >> i) & 1)) ++matched; }
                float s = matched * 2.0f - extras * 3.0f - (rootIn ? 0.0f : 2.5f) - ((tm & fifth) && ! (mask & fifth) ? 0.4f : 0.0f);
                if (root == bpc) s += 0.9f;
                if (qi <= 1) s += 0.2f;   // triadas simples ganan en empate
                if (s > best.score) { best.score = s; best.root = root; best.quality = qi; }
            }
        }
        if (best.quality < 0) { best.root = bpc; best.name = noteName (bpc, flats) + "?"; return best; }
        best.bass = bpc;
        best.name = noteName (best.root, flats) + Q[(size_t) best.quality].suffix;
        if (bpc != best.root) best.name << "/" << noteName (bpc, flats);
        return best;
    }

    // ------------------------------------------------------------------ escalas
    inline const juce::StringArray& scaleNames()
    {
        static const juce::StringArray s { "Major", "Natural Minor", "Harmonic Minor", "Melodic Minor", "Dorian", "Phrygian", "Lydian", "Mixolydian", "Locrian" };
        return s;
    }
    inline const std::array<int, 7>& scaleSteps (int s)
    {
        static const std::array<std::array<int, 7>, 9> t {{
            {{ 0, 2, 4, 5, 7, 9, 11 }}, {{ 0, 2, 3, 5, 7, 8, 10 }}, {{ 0, 2, 3, 5, 7, 8, 11 }}, {{ 0, 2, 3, 5, 7, 9, 11 }},
            {{ 0, 2, 3, 5, 7, 9, 10 }}, {{ 0, 1, 3, 5, 7, 8, 10 }}, {{ 0, 2, 4, 6, 7, 9, 11 }}, {{ 0, 2, 4, 5, 7, 9, 10 }},
            {{ 0, 1, 3, 5, 6, 8, 10 }} }};
        return t[(size_t) juce::jlimit (0, 8, s)];
    }
    inline bool inScale (int pitch, int key, int scale)
    {
        const int pc = (((pitch - key) % 12) + 12) % 12;
        for (int s : scaleSteps (scale)) if (s == pc) return true;
        return false;
    }
    inline bool keyUsesFlats (int key, int scale)
    {
        // relativo mayor de la escala -> armadura
        static const int rel[9] = { 0, 3, 3, 3, 10, 8, 7, 5, 1 };
        const int maj = (key + rel[juce::jlimit (0, 8, scale)]) % 12;
        return maj == 5 || maj == 10 || maj == 3 || maj == 8 || maj == 1 || maj == 6;
    }

    // ------------------------------------------------------------------ archivos MIDI
    inline juce::File midiFolder (const juce::String& product)
    {
        auto d = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("zerofive").getChildFile (product + " MIDI");
        d.createDirectory();
        return d;
    }

    // Escribe un .mid estandar (960 ticks por negra, tempo y compas 4/4; una pista por "part" si hay varias)
    inline bool writeMidi (const Notes& notes, double bpm, const juce::File& f, bool selectedOnly = false, const juce::String& trackName = {})
    {
        juce::MidiFile mf; const int tpq = 960; mf.setTicksPerQuarterNote (tpq);
        int maxPart = 0; for (auto& n : notes) maxPart = juce::jmax (maxPart, n.part);
        bool any = false;
        for (int part = 0; part <= maxPart; ++part)
        {
            juce::MidiMessageSequence seq;
            if (part == 0)
            {
                auto t = juce::MidiMessage::tempoMetaEvent (juce::roundToInt (60000000.0 / juce::jlimit (20.0, 400.0, bpm))); t.setTimeStamp (0); seq.addEvent (t);
                auto ts = juce::MidiMessage::timeSignatureMetaEvent (4, 4); ts.setTimeStamp (0); seq.addEvent (ts);
                if (trackName.isNotEmpty()) { auto tn = juce::MidiMessage::textMetaEvent (3, trackName); tn.setTimeStamp (0); seq.addEvent (tn); }
            }
            double first = 1e9;
            if (selectedOnly) for (auto& n : notes) if (n.sel) first = juce::jmin (first, n.start);
            if (first > 1e8) first = 0;
            // si se exporta solo lo elegido, arranca en el compas donde empieza la seleccion
            first = std::floor (first / 4.0) * 4.0;
            for (auto& n : notes)
            {
                if (n.part != part || (selectedOnly && ! n.sel)) continue;
                const double s = (n.start - first) * tpq, e = (n.start - first + juce::jmax (0.01, n.len)) * tpq;
                auto on = juce::MidiMessage::noteOn (1 + juce::jlimit (0, 15, part), juce::jlimit (0, 127, n.pitch), (juce::uint8) juce::jlimit (1, 127, n.vel));
                auto off = juce::MidiMessage::noteOff (1 + juce::jlimit (0, 15, part), juce::jlimit (0, 127, n.pitch));
                on.setTimeStamp (juce::jmax (0.0, s)); off.setTimeStamp (juce::jmax (1.0, e));
                seq.addEvent (on); seq.addEvent (off); any = true;
            }
            seq.updateMatchedPairs(); seq.sort();
            mf.addTrack (seq);
        }
        if (! any) return false;
        f.deleteFile();
        juce::FileOutputStream os (f);
        if (! os.openedOk()) return false;
        const bool ok = mf.writeTo (os, 1);
        os.flush();
        return ok;
    }

    // lee un .mid (para abrir proyectos guardados o arrastrar midis al plugin)
    inline Notes readMidi (const juce::File& f, double* bpmOut = nullptr)
    {
        Notes out; juce::FileInputStream is (f); juce::MidiFile mf;
        if (! is.openedOk() || ! mf.readFrom (is)) return out;
        const double tpq = juce::jmax (1, (int) mf.getTimeFormat());
        for (int t = 0; t < mf.getNumTracks(); ++t)
        {
            juce::MidiMessageSequence seq (*mf.getTrack (t)); seq.updateMatchedPairs();
            for (int i = 0; i < seq.getNumEvents(); ++i)
            {
                auto* e = seq.getEventPointer (i);
                if (e->message.isTempoMetaEvent() && bpmOut) *bpmOut = 60.0 / e->message.getTempoSecondsPerQuarterNote();
                if (e->message.isNoteOn() && e->noteOffObject)
                    out.push_back ({ e->message.getNoteNumber(), e->message.getTimeStamp() / tpq,
                                     (e->noteOffObject->message.getTimeStamp() - e->message.getTimeStamp()) / tpq, e->message.getVelocity(), false, t > 0 ? t - 1 : 0 });
            }
        }
        return out;
    }

    // arrastre real de un archivo hacia el DAW (FL Studio y Ableton aceptan .mid y .wav)
    inline void dragFile (juce::Component* src, const juce::File& f)
    {
        if (f.existsAsFile())
            juce::DragAndDropContainer::performExternalDragDropOfFiles ({ f.getFullPathName() }, false, src, nullptr);
    }

    // texto con las notas (lo que va al portapapeles con COPIAR MIDI, ademas de la ruta del .mid)
    inline juce::String notesAsText (const Notes& n, bool flats)
    {
        juce::String s;
        for (auto& x : n) s << midiName (x.pitch, flats) << "  start " << juce::String (x.start, 3) << "  len " << juce::String (x.len, 3) << "  vel " << x.vel << "\n";
        return s;
    }

    // ------------------------------------------------------------------ editor escalable
    // Todo se dibuja en un lienzo de 1600x900 que se escala; la ventana abre a 1280x720 (80 %).
    class ScaledEditor : public juce::AudioProcessorEditor
    {
    public:
        static constexpr int W = 1600, H = 900;
        struct Content : public juce::Component
        {
            ScaledEditor* owner = nullptr;
            void paint (juce::Graphics& g) override { owner->paintContent (g); }
            void paintOverChildren (juce::Graphics& g) override { owner->paintOverContent (g); }
        };

        explicit ScaledEditor (zf::ProcessorBase& p, int canvasW = W, int canvasH = H) : juce::AudioProcessorEditor (p), cw (canvasW), chh (canvasH), base (p)
        {
            content.owner = this;
            addAndMakeVisible (content);
            content.setBounds (0, 0, cw, chh);
        }
        const int cw, chh;   // tamano del lienzo (por defecto 1600 x 900)

        // llamar al final del constructor del editor
        void finishSetup()
        {
            const float s = juce::jlimit (0.55f, 1.25f, base.uiScale.load());
            setResizable (true, true);
            setResizeLimits (juce::roundToInt (cw * 0.55f), juce::roundToInt (chh * 0.55f), juce::roundToInt (cw * 1.25f), juce::roundToInt (chh * 1.25f));
            if (auto* c = getConstrainer()) c->setFixedAspectRatio ((double) cw / (double) chh);
            layoutContent();
            setSize (juce::roundToInt (cw * s), juce::roundToInt (chh * s));
        }

        void resized() override
        {
            const float s = juce::jlimit (0.4f, 2.0f, (float) getWidth() / (float) cw);
            base.uiScale = s;
            content.setTransform (juce::AffineTransform::scale (s));
        }
        void paint (juce::Graphics& g) override { g.fillAll (juce::Colours::black); }

        virtual void paintContent (juce::Graphics&) {}
        virtual void paintOverContent (juce::Graphics&) {}
        virtual void layoutContent() {}

        Content content;
    protected:
        zf::ProcessorBase& base;
    };

    // ------------------------------------------------------------------ paleta de los controles
    struct Palette
    {
        juce::Colour bg { 0xff000000 }, panel { 0xff111111 }, panel2 { 0xff1c1c1c }, line { 0xff2c2c2c },
                     text { 0xffe8e5de }, dim { 0xff777777 }, accent { 0xffe8e5de }, accentText { 0xff000000 },
                     knobTop { 0xff3a3a3a }, knobBot { 0xff050505 }, pointer { 0xffffffff };
        std::function<juce::Font (float, bool)> font = [] (float h, bool b) { return zfc::serif (h, b); };
        std::function<juce::Font (float, bool)> labelFont = [] (float h, bool b) { return zfc::serif (h, b); };
        int knobStyle = 0;   // 0 metal negro (ABYSS), 1 metal claro (HARMONIZER / AUDIO TO MIDI)
        bool lightUI = false;
    };

    class Look : public juce::LookAndFeel_V4
    {
    public:
        Palette* pal = nullptr;
        explicit Look (Palette& p) : pal (&p) { refresh(); }
        void refresh()
        {
            setColour (juce::PopupMenu::backgroundColourId, pal->lightUI ? juce::Colour (0xfff4f6f8) : juce::Colour (0xff0d0d0d));
            setColour (juce::PopupMenu::textColourId, pal->lightUI ? juce::Colour (0xff1b2430) : pal->text);
            setColour (juce::PopupMenu::highlightedBackgroundColourId, pal->accent.withAlpha (0.85f));
            setColour (juce::PopupMenu::highlightedTextColourId, pal->accentText);
            setColour (juce::ComboBox::textColourId, pal->text);
            setColour (juce::Label::textColourId, pal->text);
            setColour (juce::TextEditor::textColourId, pal->text);
            setColour (juce::TextEditor::backgroundColourId, juce::Colours::transparentBlack);
            setColour (juce::TextEditor::outlineColourId, juce::Colours::transparentBlack);
            setColour (juce::TextEditor::focusedOutlineColourId, juce::Colours::transparentBlack);
            setColour (juce::CaretComponent::caretColourId, pal->text);
            setColour (juce::ListBox::backgroundColourId, juce::Colours::transparentBlack);
            setColour (juce::ScrollBar::thumbColourId, pal->dim.withAlpha (0.5f));
            setColour (juce::TooltipWindow::backgroundColourId, juce::Colour (0xff101010));
            setColour (juce::TooltipWindow::textColourId, juce::Colour (0xffeeeeee));
        }
        juce::Font getPopupMenuFont() override { return pal->font (17.0f, false); }
        juce::Font getComboBoxFont (juce::ComboBox&) override { return pal->font (17.0f, false); }
        juce::Font getLabelFont (juce::Label&) override { return pal->font (16.0f, false); }
        juce::Font getTextButtonFont (juce::TextButton&, int) override { return pal->font (16.0f, true); }

        void drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox&) override
        {
            auto r = juce::Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f);
            if (pal->lightUI)
            {
                g.setGradientFill (juce::ColourGradient (juce::Colour (0xffffffff), 0, 0, juce::Colour (0xffe9eef3), 0, (float) h, false));
                g.fillRoundedRectangle (r, 6);
                g.setColour (juce::Colour (0x22000000)); g.drawRoundedRectangle (r, 6, 1.0f);
            }
            else
            {
                g.setColour (pal->panel); g.fillRoundedRectangle (r, 3);
                g.setColour (pal->line); g.drawRoundedRectangle (r, 3, 1.0f);
            }
            juce::Path a; const float cx = (float) w - 16, cy = h * 0.5f;
            a.startNewSubPath (cx - 5, cy - 2.5f); a.lineTo (cx, cy + 2.5f); a.lineTo (cx + 5, cy - 2.5f);
            g.setColour (pal->text.withAlpha (0.8f)); g.strokePath (a, juce::PathStrokeType (1.6f));
        }
        void positionComboBoxText (juce::ComboBox& b, juce::Label& l) override
        {
            l.setBounds (10, 1, b.getWidth() - 34, b.getHeight() - 2);
            l.setFont (getComboBoxFont (b));
            l.setColour (juce::Label::textColourId, pal->text);
        }

        void drawPopupMenuBackground (juce::Graphics& g, int w, int h) override
        {
            g.fillAll (findColour (juce::PopupMenu::backgroundColourId));
            g.setColour (pal->lightUI ? juce::Colour (0x22000000) : pal->line); g.drawRect (0, 0, w, h);
        }

        void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& s) override
        {
            auto b = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h);
            const float R = juce::jmin (b.getWidth(), b.getHeight()) * 0.5f - 2.0f;
            const auto c = b.getCentre();
            const float ang = a0 + pos * (a1 - a0);
            const bool bip = s.getProperties().getWithDefault ("bipolar", false);
            const float from = bip ? (a0 + a1) * 0.5f : a0;
            auto pt = [&] (float a, float r) { return juce::Point<float> (c.x + std::sin (a) * r, c.y - std::cos (a) * r); };

            if (pal->knobStyle == 0)
            {
                // ABYSS: perilla de metal negro con marcas finas y arco blanco
                for (int i = 0; i <= 10; ++i)
                {
                    const float a = a0 + (a1 - a0) * i / 10.0f;
                    g.setColour (pal->text.withAlpha (i % 5 == 0 ? 0.55f : 0.22f));
                    g.drawLine ({ pt (a, R - 3), pt (a, R + 1) }, 1.0f);
                }
                const float ar = R - 6;
                juce::Path tr; tr.addCentredArc (c.x, c.y, ar, ar, 0, a0, a1, true);
                g.setColour (juce::Colours::white.withAlpha (0.07f)); g.strokePath (tr, juce::PathStrokeType (1.6f));
                juce::Path val; val.addCentredArc (c.x, c.y, ar, ar, 0, juce::jmin (from, ang), juce::jmax (from, ang), true);
                g.setColour (pal->text.withAlpha (0.85f)); g.strokePath (val, juce::PathStrokeType (1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
                const float kr = ar - 5;
                for (int i = 6; i >= 1; --i) { g.setColour (juce::Colours::black.withAlpha (0.16f)); g.fillEllipse (c.x - kr - i * 0.6f, c.y - kr - i * 0.6f + 3.5f, (kr + i * 0.6f) * 2, (kr + i * 0.6f) * 2); }
                g.setGradientFill (juce::ColourGradient (juce::Colour (0xff4a4a4a), c.x, c.y - kr, juce::Colour (0xff040404), c.x, c.y + kr, false));
                g.fillEllipse (c.x - kr, c.y - kr, kr * 2, kr * 2);
                const float cr = kr * 0.84f;
                g.setGradientFill (juce::ColourGradient (juce::Colour (0xff262626), c.x - cr * 0.5f, c.y - cr * 0.8f, juce::Colour (0xff070707), c.x + cr * 0.6f, c.y + cr, true));
                g.fillEllipse (c.x - cr, c.y - cr, cr * 2, cr * 2);
                g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.13f), c.x, c.y - cr, juce::Colours::white.withAlpha (0.0f), c.x, c.y - cr * 0.1f, false));
                g.fillEllipse (c.x - cr * 0.75f, c.y - cr * 0.95f, cr * 1.5f, cr * 0.9f);
                g.setColour (juce::Colours::white.withAlpha (0.10f)); g.drawEllipse (c.x - kr, c.y - kr, kr * 2, kr * 2, 0.8f);
                g.setColour (juce::Colours::white);
                g.drawLine ({ pt (ang, cr * 0.35f), pt (ang, cr * 0.95f) }, juce::jmax (1.8f, kr * 0.08f));
            }
            else
            {
                // claro: perilla plateada con aro de color (HARMONIZER / AUDIO TO MIDI)
                const float ar = R - 3;
                juce::Path tr; tr.addCentredArc (c.x, c.y, ar, ar, 0, a0, a1, true);
                g.setColour (juce::Colour (0x1a000000)); g.strokePath (tr, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
                juce::Path val; val.addCentredArc (c.x, c.y, ar, ar, 0, juce::jmin (from, ang), juce::jmax (from, ang), true);
                g.setColour (pal->accent.withAlpha (0.25f)); g.strokePath (val, juce::PathStrokeType (7.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
                g.setColour (pal->accent); g.strokePath (val, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
                const float kr = ar - 7;
                for (int i = 6; i >= 1; --i) { g.setColour (juce::Colours::black.withAlpha (0.05f)); g.fillEllipse (c.x - kr - i * 0.8f, c.y - kr - i * 0.8f + 4, (kr + i * 0.8f) * 2, (kr + i * 0.8f) * 2); }
                g.setGradientFill (juce::ColourGradient (juce::Colour (0xffffffff), c.x, c.y - kr, juce::Colour (0xffb9c0c8), c.x, c.y + kr, false));
                g.fillEllipse (c.x - kr, c.y - kr, kr * 2, kr * 2);
                const float cr = kr * 0.8f;
                g.setGradientFill (juce::ColourGradient (juce::Colour (0xffe7ebef), c.x, c.y + cr, juce::Colour (0xfffdfdfd), c.x, c.y - cr, false));
                g.fillEllipse (c.x - cr, c.y - cr, cr * 2, cr * 2);
                g.setColour (juce::Colour (0x30000000)); g.drawEllipse (c.x - kr, c.y - kr, kr * 2, kr * 2, 0.8f);
                g.setColour (pal->pointer);
                g.drawLine ({ pt (ang, cr * 0.3f), pt (ang, cr * 0.92f) }, juce::jmax (2.0f, kr * 0.09f));
            }
        }

        void drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float, float, juce::Slider::SliderStyle st, juce::Slider& s) override
        {
            if (st != juce::Slider::LinearHorizontal) { LookAndFeel_V4::drawLinearSlider (g, x, y, w, h, pos, 0, 0, st, s); return; }
            const float cy = y + h * 0.5f;
            auto track = juce::Rectangle<float> ((float) x + 6, cy - 2.5f, (float) w - 12, 5.0f);
            g.setColour (pal->lightUI ? juce::Colour (0x1f000000) : juce::Colour (0xff262626)); g.fillRoundedRectangle (track, 2.5f);
            auto fill = track.withRight (pos);
            g.setColour (pal->accent); g.fillRoundedRectangle (fill, 2.5f);
            const float tr = juce::jmin (10.0f, h * 0.42f);
            g.setColour (juce::Colours::black.withAlpha (0.25f)); g.fillEllipse (pos - tr, cy - tr + 2, tr * 2, tr * 2);
            g.setGradientFill (juce::ColourGradient (pal->lightUI ? juce::Colours::white : juce::Colour (0xff5a5a5a), pos, cy - tr, pal->lightUI ? juce::Colour (0xffcdd3da) : juce::Colour (0xff121212), pos, cy + tr, false));
            g.fillEllipse (pos - tr, cy - tr, tr * 2, tr * 2);
            g.setColour (pal->accent); g.fillEllipse (pos - tr * 0.32f, cy - tr * 0.32f, tr * 0.64f, tr * 0.64f);
        }
    };

    // ------------------------------------------------------------------ controles ligados a parametros
    struct Knob : public juce::Component
    {
        juce::Slider slider { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::NoTextBox };
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
        juce::RangedAudioParameter* param = nullptr; Palette* pal; juce::String label;
        bool showValue = true, labelOnTop = false; float labelH = 15.0f, maxKnob = 0;
        Knob (juce::AudioProcessorValueTreeState& st, const juce::String& id, Palette& p, juce::String lab = {}, bool bipolar = false)
            : param (st.getParameter (id)), pal (&p)
        {
            jassert (param != nullptr);
            label = lab.isNotEmpty() ? lab : param->getName (24);
            slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.2f, juce::MathConstants<float>::pi * 2.8f, true);
            slider.getProperties().set ("bipolar", bipolar);
            slider.setDoubleClickReturnValue (true, param->convertFrom0to1 (param->getDefaultValue()));
            slider.setPopupDisplayEnabled (false, false, nullptr);
            slider.onValueChange = [this] { repaint(); };
            addAndMakeVisible (slider);
            att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (st, id, slider);
        }
        void resized() override
        {
            auto r = getLocalBounds();
            if (labelOnTop) r.removeFromTop ((int) labelH + 4); else r.removeFromBottom ((int) labelH + 4);
            if (showValue) r.removeFromBottom ((int) labelH + 2);
            if (maxKnob > 0) r = r.withSizeKeepingCentre (juce::jmin (r.getWidth(), (int) maxKnob), juce::jmin (r.getHeight(), (int) maxKnob));
            else r = r.withSizeKeepingCentre (juce::jmin (r.getWidth(), r.getHeight()), juce::jmin (r.getWidth(), r.getHeight()));
            slider.setBounds (r);
        }
        void paint (juce::Graphics& g) override
        {
            auto r = getLocalBounds().toFloat();
            g.setColour (pal->text);
            g.setFont (pal->labelFont (labelH, false));
            if (labelOnTop) g.drawFittedText (label, r.removeFromTop (labelH + 4).toNearestInt(), juce::Justification::centred, 1);
            if (showValue)
            {
                auto v = r.removeFromBottom (labelH + 2);
                g.setColour (pal->text.withAlpha (0.75f)); g.setFont (pal->font (labelH * 0.92f, false));
                g.drawFittedText (param->getCurrentValueAsText(), v.toNearestInt(), juce::Justification::centred, 1);
            }
            if (! labelOnTop) { g.setColour (pal->text); g.setFont (pal->labelFont (labelH, false)); g.drawFittedText (label, r.removeFromBottom (labelH + 4).toNearestInt(), juce::Justification::centred, 1); }
        }
    };

    struct HSlider : public juce::Component
    {
        juce::Slider slider { juce::Slider::LinearHorizontal, juce::Slider::NoTextBox };
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
        juce::RangedAudioParameter* param; Palette* pal; juce::String label; float labelW = 120, valueW = 64;
        HSlider (juce::AudioProcessorValueTreeState& st, const juce::String& id, Palette& p, juce::String lab = {})
            : param (st.getParameter (id)), pal (&p)
        {
            label = lab.isNotEmpty() ? lab : param->getName (24);
            slider.setDoubleClickReturnValue (true, param->convertFrom0to1 (param->getDefaultValue()));
            slider.onValueChange = [this] { repaint(); };
            addAndMakeVisible (slider);
            att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (st, id, slider);
        }
        void resized() override { auto r = getLocalBounds(); r.removeFromLeft ((int) labelW); r.removeFromRight ((int) valueW); slider.setBounds (r); }
        void paint (juce::Graphics& g) override
        {
            auto r = getLocalBounds().toFloat();
            g.setColour (pal->text); g.setFont (pal->font (16.0f, false));
            if (labelW > 0) g.drawFittedText (label, r.removeFromLeft (labelW).toNearestInt(), juce::Justification::centredLeft, 1);
            g.setFont (pal->font (16.0f, true));
            g.drawFittedText (param->getCurrentValueAsText(), r.removeFromRight (valueW).toNearestInt(), juce::Justification::centredRight, 1);
        }
    };

    // ComboBox ligado a un parametro de opciones
    struct Combo : public juce::ComboBox
    {
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> att;
        Combo (juce::AudioProcessorValueTreeState& st, const juce::String& id)
        {
            if (auto* c = dynamic_cast<juce::AudioParameterChoice*> (st.getParameter (id))) addItemList (c->choices, 1);
            att = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (st, id, *this);
        }
    };

    // interruptor (pastilla) ligado a un bool
    struct Switch : public juce::Component, private juce::AudioProcessorValueTreeState::Listener, private juce::AsyncUpdater
    {
        juce::AudioProcessorValueTreeState& st; juce::String pid; Palette* pal;
        Switch (juce::AudioProcessorValueTreeState& s, juce::String id, Palette& p) : st (s), pid (std::move (id)), pal (&p) { st.addParameterListener (pid, this); }
        ~Switch() override { st.removeParameterListener (pid, this); cancelPendingUpdate(); }
        void parameterChanged (const juce::String&, float) override { triggerAsyncUpdate(); }
        void handleAsyncUpdate() override { repaint(); }
        bool isOn() const { return st.getParameter (pid)->getValue() > 0.5f; }
        void mouseUp (const juce::MouseEvent& e) override
        {
            if (! getLocalBounds().contains (e.getPosition())) return;
            auto* p = st.getParameter (pid); p->beginChangeGesture(); p->setValueNotifyingHost (isOn() ? 0.0f : 1.0f); p->endChangeGesture();
        }
        void paint (juce::Graphics& g) override
        {
            auto r = getLocalBounds().toFloat().reduced (1);
            r = r.withSizeKeepingCentre (juce::jmin (r.getWidth(), r.getHeight() * 1.9f), r.getHeight());
            const bool on = isOn();
            g.setColour (on ? pal->accent : (pal->lightUI ? juce::Colour (0xffcfd5dc) : juce::Colour (0xff2a2a2a)));
            g.fillRoundedRectangle (r, r.getHeight() * 0.5f);
            const float d = r.getHeight() - 6;
            auto k = juce::Rectangle<float> (on ? r.getRight() - d - 3 : r.getX() + 3, r.getY() + 3, d, d);
            g.setColour (juce::Colours::black.withAlpha (0.2f)); g.fillEllipse (k.translated (0, 1.5f));
            g.setColour (on ? (pal->lightUI ? juce::Colours::white : juce::Colours::black) : (pal->lightUI ? juce::Colours::white : juce::Colour (0xff9a9a9a)));
            g.fillEllipse (k);
        }
    };

    // boton dibujado a mano (icono por funcion)
    struct Btn : public juce::Component, public juce::SettableTooltipClient
    {
        std::function<void()> onClick;
        std::function<void (juce::Graphics&, juce::Rectangle<float>, bool hover, bool down)> draw;
        bool toggled = false;
        void paint (juce::Graphics& g) override { if (draw) draw (g, getLocalBounds().toFloat(), isMouseOver(), isMouseButtonDown()); }
        void mouseEnter (const juce::MouseEvent&) override { repaint(); }
        void mouseExit (const juce::MouseEvent&) override { repaint(); }
        void mouseDown (const juce::MouseEvent&) override { repaint(); }
        void mouseUp (const juce::MouseEvent& e) override { repaint(); if (getLocalBounds().contains (e.getPosition()) && onClick) onClick(); }
    };

    // boton que sirve para arrastrar un archivo generado al momento (DRAG MIDI / ARRASTRAR)
    struct DragSource : public Btn
    {
        std::function<juce::File()> makeFile;   // genera el archivo cuando empieza el arrastre
        bool dragging = false;
        void mouseDrag (const juce::MouseEvent& e) override
        {
            if (dragging || e.getDistanceFromDragStart() < 6 || ! makeFile) return;
            dragging = true;
            auto f = makeFile();
            if (f.existsAsFile())
                juce::DragAndDropContainer::performExternalDragDropOfFiles ({ f.getFullPathName() }, false, this, [this] { dragging = false; repaint(); });
            else dragging = false;
        }
        void mouseUp (const juce::MouseEvent& e) override { if (! dragging && e.getDistanceFromDragStart() < 6) Btn::mouseUp (e); dragging = false; repaint(); }
    };

    // ------------------------------------------------------------------ iconos vectoriales
    namespace icon
    {
        inline void play (juce::Graphics& g, juce::Rectangle<float> r) { juce::Path p; p.addTriangle (r.getX() + r.getWidth() * 0.2f, r.getY(), r.getRight(), r.getCentreY(), r.getX() + r.getWidth() * 0.2f, r.getBottom()); g.fillPath (p); }
        inline void stop (juce::Graphics& g, juce::Rectangle<float> r) { g.fillRoundedRectangle (r.reduced (r.getWidth() * 0.1f), 2.0f); }
        inline void record (juce::Graphics& g, juce::Rectangle<float> r) { g.fillEllipse (r.reduced (r.getWidth() * 0.15f)); }
        inline void undo (juce::Graphics& g, juce::Rectangle<float> r, bool redo = false, float th = 2.0f)
        {
            juce::Path p; const float cx = r.getCentreX(), cy = r.getCentreY() + r.getHeight() * 0.1f, rad = r.getWidth() * 0.36f;
            p.addCentredArc (cx, cy, rad, rad, 0, redo ? -2.4f : 2.4f, redo ? 1.4f : -1.4f, true);
            g.strokePath (p, juce::PathStrokeType (th, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            const float ex = cx + (redo ? 1 : -1) * std::sin (2.4f) * rad, ey = cy - std::cos (2.4f) * rad;
            juce::Path a; a.startNewSubPath (ex + (redo ? 5 : -5), ey - 4); a.lineTo (ex, ey); a.lineTo (ex + (redo ? 6 : -6), ey + 4);
            g.strokePath (a, juce::PathStrokeType (th, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
        inline void folder (juce::Graphics& g, juce::Rectangle<float> r, float th = 1.8f)
        {
            juce::Path p; auto b = r.reduced (r.getWidth() * 0.08f, r.getHeight() * 0.18f);
            p.startNewSubPath (b.getX(), b.getBottom()); p.lineTo (b.getX(), b.getY()); p.lineTo (b.getX() + b.getWidth() * 0.38f, b.getY());
            p.lineTo (b.getX() + b.getWidth() * 0.48f, b.getY() + b.getHeight() * 0.18f); p.lineTo (b.getRight(), b.getY() + b.getHeight() * 0.18f);
            p.lineTo (b.getRight(), b.getBottom()); p.closeSubPath();
            g.strokePath (p, juce::PathStrokeType (th, juce::PathStrokeType::mitered, juce::PathStrokeType::rounded));
        }
        inline void save (juce::Graphics& g, juce::Rectangle<float> r, float th = 1.8f)
        {
            auto b = r.reduced (r.getWidth() * 0.12f);
            juce::Path p; p.startNewSubPath (b.getX(), b.getY()); p.lineTo (b.getRight() - b.getWidth() * 0.2f, b.getY()); p.lineTo (b.getRight(), b.getY() + b.getHeight() * 0.2f);
            p.lineTo (b.getRight(), b.getBottom()); p.lineTo (b.getX(), b.getBottom()); p.closeSubPath();
            g.strokePath (p, juce::PathStrokeType (th));
            g.drawRect (b.getX() + b.getWidth() * 0.25f, b.getY(), b.getWidth() * 0.45f, b.getHeight() * 0.3f, th * 0.8f);
            g.drawRect (b.getX() + b.getWidth() * 0.2f, b.getY() + b.getHeight() * 0.55f, b.getWidth() * 0.6f, b.getHeight() * 0.45f, th * 0.8f);
        }
        inline void gear (juce::Graphics& g, juce::Rectangle<float> r, float th = 1.8f)
        {
            const auto c = r.getCentre(); const float R = r.getWidth() * 0.42f, rr = R * 0.72f;
            juce::Path p;
            for (int i = 0; i < 16; ++i)
            {
                const float a = juce::MathConstants<float>::twoPi * i / 16.0f, rad = (i % 2 == 0) ? R : rr;
                const float a2 = juce::MathConstants<float>::twoPi * (i + 1) / 16.0f;
                if (i == 0) p.startNewSubPath (c.x + std::sin (a) * rad, c.y - std::cos (a) * rad); else p.lineTo (c.x + std::sin (a) * rad, c.y - std::cos (a) * rad);
                p.lineTo (c.x + std::sin (a2 - 0.02f) * rad, c.y - std::cos (a2 - 0.02f) * rad);
            }
            p.closeSubPath();
            g.strokePath (p, juce::PathStrokeType (th, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.drawEllipse (c.x - R * 0.32f, c.y - R * 0.32f, R * 0.64f, R * 0.64f, th);
        }
        inline void star (juce::Graphics& g, juce::Rectangle<float> r, bool filled, float th = 1.5f)
        {
            juce::Path p; p.addStar (r.getCentre(), 5, r.getWidth() * 0.2f, r.getWidth() * 0.48f, 0.0f);
            if (filled) g.fillPath (p); else g.strokePath (p, juce::PathStrokeType (th, juce::PathStrokeType::mitered, juce::PathStrokeType::rounded));
        }
        inline void heart (juce::Graphics& g, juce::Rectangle<float> r, bool filled, float th = 1.8f)
        {
            juce::Path p; const float x = r.getX(), y = r.getY(), w = r.getWidth(), h = r.getHeight();
            p.startNewSubPath (x + w * 0.5f, y + h * 0.9f);
            p.cubicTo (x - w * 0.1f, y + h * 0.45f, x + w * 0.15f, y - h * 0.05f, x + w * 0.5f, y + h * 0.28f);
            p.cubicTo (x + w * 0.85f, y - h * 0.05f, x + w * 1.1f, y + h * 0.45f, x + w * 0.5f, y + h * 0.9f);
            p.closeSubPath();
            if (filled) g.fillPath (p); else g.strokePath (p, juce::PathStrokeType (th, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
        inline void chevron (juce::Graphics& g, juce::Rectangle<float> r, bool right, float th = 2.0f)
        {
            juce::Path p; const float cx = r.getCentreX(), cy = r.getCentreY(), s = r.getHeight() * 0.28f;
            p.startNewSubPath (cx + (right ? -s * 0.5f : s * 0.5f), cy - s); p.lineTo (cx + (right ? s * 0.5f : -s * 0.5f), cy); p.lineTo (cx + (right ? -s * 0.5f : s * 0.5f), cy + s);
            g.strokePath (p, juce::PathStrokeType (th, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
        inline void power (juce::Graphics& g, juce::Rectangle<float> r, float th = 2.2f)
        {
            juce::Path p; p.addCentredArc (r.getCentreX(), r.getCentreY(), r.getWidth() * 0.38f, r.getWidth() * 0.38f, 0, 0.62f, juce::MathConstants<float>::twoPi - 0.62f, true);
            g.strokePath (p, juce::PathStrokeType (th, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.drawLine (r.getCentreX(), r.getY() + r.getHeight() * 0.06f, r.getCentreX(), r.getCentreY(), th);
        }
        inline void waveMark (juce::Graphics& g, juce::Rectangle<float> r, float th = 2.0f)
        {
            // logo de onda (lineas verticales de distinto alto)
            const float hs[] = { 0.15f, 0.35f, 0.6f, 0.95f, 0.5f, 1.0f, 0.7f, 0.4f, 0.8f, 0.3f, 0.12f };
            const int n = 11;
            for (int i = 0; i < n; ++i)
            {
                const float x = r.getX() + r.getWidth() * (i + 0.5f) / n, h = r.getHeight() * hs[i] * 0.5f;
                g.drawLine (x, r.getCentreY() - h, x, r.getCentreY() + h, th);
            }
            g.drawLine (r.getX() - r.getWidth() * 0.12f, r.getCentreY(), r.getX(), r.getCentreY(), th * 0.8f);
            g.drawLine (r.getRight(), r.getCentreY(), r.getRight() + r.getWidth() * 0.12f, r.getCentreY(), th * 0.8f);
        }
        inline void download (juce::Graphics& g, juce::Rectangle<float> r, float th = 2.0f)
        {
            const float cx = r.getCentreX();
            g.drawLine (cx, r.getY(), cx, r.getBottom() - r.getHeight() * 0.3f, th);
            juce::Path a; a.startNewSubPath (cx - r.getWidth() * 0.25f, r.getCentreY() - 2); a.lineTo (cx, r.getBottom() - r.getHeight() * 0.3f); a.lineTo (cx + r.getWidth() * 0.25f, r.getCentreY() - 2);
            g.strokePath (a, juce::PathStrokeType (th, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            juce::Path b; b.startNewSubPath (r.getX(), r.getBottom() - r.getHeight() * 0.25f); b.lineTo (r.getX(), r.getBottom()); b.lineTo (r.getRight(), r.getBottom()); b.lineTo (r.getRight(), r.getBottom() - r.getHeight() * 0.25f);
            g.strokePath (b, juce::PathStrokeType (th, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
        inline void grip (juce::Graphics& g, juce::Rectangle<float> r)
        {
            for (int i = 0; i < 3; ++i) for (int j = 0; j < 2; ++j)
                g.fillEllipse (r.getX() + j * r.getWidth() * 0.55f, r.getY() + i * r.getHeight() * 0.4f, r.getWidth() * 0.32f, r.getWidth() * 0.32f);
        }
        inline void copy (juce::Graphics& g, juce::Rectangle<float> r, float th = 1.8f)
        {
            auto b = r.reduced (r.getWidth() * 0.1f);
            g.drawRoundedRectangle (b.withTrimmedLeft (b.getWidth() * 0.3f).withTrimmedBottom (b.getHeight() * 0.3f), 2, th);
            g.drawRoundedRectangle (b.withTrimmedRight (b.getWidth() * 0.3f).withTrimmedTop (b.getHeight() * 0.3f), 2, th);
        }
        inline void dice (juce::Graphics& g, juce::Rectangle<float> r, float th = 1.8f)
        {
            // cubo en perspectiva
            const auto c = r.getCentre(); const float s = r.getWidth() * 0.42f;
            juce::Path p;
            p.startNewSubPath (c.x, c.y - s); p.lineTo (c.x + s, c.y - s * 0.5f); p.lineTo (c.x + s, c.y + s * 0.5f); p.lineTo (c.x, c.y + s);
            p.lineTo (c.x - s, c.y + s * 0.5f); p.lineTo (c.x - s, c.y - s * 0.5f); p.closeSubPath();
            p.startNewSubPath (c.x - s, c.y - s * 0.5f); p.lineTo (c.x, c.y); p.lineTo (c.x + s, c.y - s * 0.5f);
            p.startNewSubPath (c.x, c.y); p.lineTo (c.x, c.y + s);
            g.strokePath (p, juce::PathStrokeType (th, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
        inline void lock (juce::Graphics& g, juce::Rectangle<float> r, bool closed, float th = 1.8f)
        {
            auto b = r.reduced (r.getWidth() * 0.2f, r.getHeight() * 0.1f);
            auto body = b.withTrimmedTop (b.getHeight() * 0.45f);
            g.drawRoundedRectangle (body, 2, th);
            juce::Path p; const float rad = body.getWidth() * 0.32f;
            p.addCentredArc (body.getCentreX(), body.getY(), rad, rad, 0, -juce::MathConstants<float>::halfPi, closed ? juce::MathConstants<float>::halfPi : 0.3f, true);
            p.lineTo (body.getCentreX() + (closed ? rad : rad * 1.1f), body.getY());
            g.strokePath (p, juce::PathStrokeType (th));
        }
        inline void refresh (juce::Graphics& g, juce::Rectangle<float> r, float th = 1.8f)
        {
            juce::Path p; const auto c = r.getCentre(); const float rad = r.getWidth() * 0.36f;
            p.addCentredArc (c.x, c.y, rad, rad, 0, 0.5f, 5.6f, true);
            g.strokePath (p, juce::PathStrokeType (th, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            const float ex = c.x + std::sin (5.6f) * rad, ey = c.y - std::cos (5.6f) * rad;
            juce::Path a; a.addTriangle (ex - 4, ey - 5, ex + 5, ey - 1, ex - 1, ey + 5); g.fillPath (a);
        }
    }

    // ------------------------------------------------------------------ piano roll
    struct RollColours
    {
        juce::Colour bg { 0xff160606 }, rowDark { 0xff1b0707 }, rowLight { 0xff230909 }, grid { 0x22ffffff }, beat { 0x38ffffff }, bar { 0x66ffffff },
                     note { 0xffff3b3b }, noteSel { 0xffffffff }, noteEdge { 0xffffd0d0 }, keyW { 0xfff3f0ea }, keyB { 0xff111111 }, text { 0xffffffff },
                     velBg { 0xff120505 }, playhead { 0xffffffff }, marquee { 0x55ffffff };
        bool glow = true;
    };

    class PianoRoll : public juce::Component
    {
    public:
        enum Tool { select = 0, draw, erase, marquee, split };
        Notes* notes = nullptr;
        RollColours col;
        Tool tool = select;
        double grid = 0.25;            // en negras (1/16)
        double viewStart = 0, viewBeats = 16;
        float lowNote = 48, rows = 30;
        int keyW = 46, rulerH = 24, velH = 64;
        bool showVel = true, flats = true;
        double maxBeats = 64;          // largo maximo para desplazar
        double beatsPerBar = 4.0;      // compas (4/4 por defecto)
        std::atomic<double> playBeat { -1.0 };
        std::function<void()> beforeEdit, afterEdit, onUndo, onRedo;
        std::function<juce::Colour (const Note&)> noteColour;   // opcional (colores por acorde)

        PianoRoll() { setWantsKeyboardFocus (true); }

        juce::Rectangle<float> gridArea() const { auto r = getLocalBounds().toFloat(); r.removeFromLeft ((float) keyW); r.removeFromTop ((float) rulerH); if (showVel) r.removeFromBottom ((float) velH); return r; }
        juce::Rectangle<float> velArea() const { auto r = getLocalBounds().toFloat(); r.removeFromLeft ((float) keyW); return r.removeFromBottom ((float) velH); }
        float rowH() const { return gridArea().getHeight() / rows; }
        float xOf (double beat) const { auto g = gridArea(); return g.getX() + (float) ((beat - viewStart) / viewBeats) * g.getWidth(); }
        double beatOf (float x) const { auto g = gridArea(); return viewStart + (x - g.getX()) / g.getWidth() * viewBeats; }
        float yOf (int pitch) const { auto g = gridArea(); return g.getBottom() - (pitch - lowNote + 1) * rowH(); }
        int pitchOf (float y) const { auto g = gridArea(); return (int) std::floor (lowNote + (g.getBottom() - y) / rowH()); }
        double snap (double b) const { return grid > 0 ? std::round (b / grid) * grid : b; }
        double snapDown (double b) const { return grid > 0 ? std::floor (b / grid) * grid : b; }
        juce::Rectangle<float> noteRect (const Note& n) const { return { xOf (n.start), yOf (n.pitch), juce::jmax (3.0f, xOf (n.start + n.len) - xOf (n.start)), rowH() }; }

        // encuadrar las notas (rango de alturas y largo)
        void fitToNotes (double minBeats = 8)
        {
            if (notes == nullptr) return;
            int lo = 127, hi = 0;
            for (auto& n : *notes) { lo = juce::jmin (lo, n.pitch); hi = juce::jmax (hi, n.pitch); }
            if (notes->empty()) { lo = 48; hi = 72; }
            const int span = juce::jmax (14, hi - lo + 5);
            rows = (float) juce::jmin (60, span); lowNote = (float) juce::jlimit (0, 127 - (int) rows, (lo + hi) / 2 - (int) rows / 2);
            viewStart = 0;
            viewBeats = juce::jmax (minBeats, std::ceil (notesEnd (*notes) / 4.0) * 4.0);
            repaint();
        }

        void paint (juce::Graphics& g) override
        {
            auto ga = gridArea();
            g.setColour (col.bg); g.fillRect (getLocalBounds());
            const float rh = rowH();
            // filas
            for (int p = (int) lowNote; p < (int) (lowNote + rows) + 1; ++p)
            {
                const int pc = ((p % 12) + 12) % 12; const bool black = pc == 1 || pc == 3 || pc == 6 || pc == 8 || pc == 10;
                const float y = yOf (p);
                g.setColour (black ? col.rowDark : col.rowLight);
                g.fillRect (juce::Rectangle<float> (ga.getX(), y, ga.getWidth(), rh).getIntersection (ga));
                if (pc == 0) { g.setColour (col.grid.withMultipliedAlpha (1.8f)); g.drawHorizontalLine ((int) (y + rh), ga.getX(), ga.getRight()); }
            }
            // lineas verticales
            {
                const double step = grid > 0 ? grid : 0.25;
                const double first = std::floor (viewStart / step) * step;
                for (double b = first; b <= viewStart + viewBeats + 1e-6; b += step)
                {
                    const float x = xOf (b); if (x < ga.getX() - 1) continue;
                    const bool bar = std::fmod (b + 1e-6, beatsPerBar) < 2e-6 * 2, beat = std::fmod (b + 1e-6, 1.0) < 2e-6 * 2;
                    g.setColour (bar ? col.bar : beat ? col.beat : col.grid);
                    g.drawVerticalLine ((int) x, ga.getY(), ga.getBottom());
                }
            }
            // regla
            auto ruler = juce::Rectangle<float> (ga.getX(), 0, ga.getWidth(), (float) rulerH);
            g.setColour (col.velBg); g.fillRect (ruler);
            g.setColour (col.text.withAlpha (0.85f)); g.setFont (zfc::font (15.0f, true));
            for (int bar = (int) (viewStart / beatsPerBar); bar * beatsPerBar <= viewStart + viewBeats; ++bar)
            {
                const float x = xOf (bar * beatsPerBar); if (x < ga.getX() - 1) continue;
                g.drawText (juce::String (bar + 1), juce::Rectangle<float> (x + 4, 2, 40, (float) rulerH - 4), juce::Justification::centredLeft);
                g.drawVerticalLine ((int) x, 2, (float) rulerH);
            }
            // notas
            {
                juce::Graphics::ScopedSaveState ss (g);
                g.reduceClipRegion (ga.toNearestInt());
                if (notes) for (auto& n : *notes)
                {
                    auto r = noteRect (n); if (! r.intersects (ga)) continue;
                    auto c = noteColour ? noteColour (n) : col.note;
                    if (col.glow) { g.setColour (c.withAlpha (0.22f)); g.fillRoundedRectangle (r.expanded (2.5f, 1.5f), 4); }
                    const float pad = rh < 9.0f ? 0.4f : 1.5f, rad = juce::jmin (3.0f, rh * 0.4f);
                    g.setColour (n.sel ? col.noteSel : c);
                    g.fillRoundedRectangle (r.reduced (0.5f, pad), rad);
                    g.setColour ((n.sel ? c : col.noteEdge).withAlpha (0.9f));
                    g.drawRoundedRectangle (r.reduced (0.5f, pad), rad, rh < 9.0f ? 0.6f : 1.0f);
                    // brillo segun velocity
                    g.setColour (juce::Colours::black.withAlpha (0.35f * (1.0f - n.vel / 127.0f)));
                    g.fillRoundedRectangle (r.reduced (0.5f, pad), rad);
                    if (r.getWidth() > 34 && rh > 13)
                    {
                        g.setColour (n.sel ? c.darker (0.6f) : juce::Colours::white.withAlpha (0.9f)); g.setFont (zfc::font (juce::jmin (13.0f, rh - 2), true));
                        g.drawText (midiName (n.pitch, flats), r.reduced (4, 0), juce::Justification::centredLeft);
                    }
                }
                if (dragMode == DragMode::marquee)
                {
                    auto m = juce::Rectangle<float> (dragStart, dragNow);
                    g.setColour (col.marquee.withMultipliedAlpha (0.4f)); g.fillRect (m);
                    g.setColour (col.marquee); g.drawRect (m, 1.0f);
                }
                const double pb = playBeat.load();
                if (pb >= 0) { const float x = xOf (pb); g.setColour (col.playhead); g.drawLine (x, ga.getY(), x, ga.getBottom(), 1.5f); }
            }
            // teclado
            auto kb = juce::Rectangle<float> (0, ga.getY(), (float) keyW, ga.getHeight());
            {
                juce::Graphics::ScopedSaveState ss (g);
                g.reduceClipRegion (kb.toNearestInt());
                for (int p = (int) lowNote; p < (int) (lowNote + rows) + 1; ++p)
                {
                    const int pc = ((p % 12) + 12) % 12; const bool black = pc == 1 || pc == 3 || pc == 6 || pc == 8 || pc == 10;
                    auto r = juce::Rectangle<float> (0, yOf (p), (float) keyW, rh);
                    g.setColour (black ? col.keyB : col.keyW); g.fillRect (black ? r.withWidth (keyW * 0.66f) : r);
                    if (black) { g.setColour (col.keyW); g.fillRect (r.withLeft (keyW * 0.66f)); g.setColour (col.keyB); g.fillRect (r.withWidth (keyW * 0.66f)); }
                    g.setColour (juce::Colours::black.withAlpha (0.25f)); g.drawHorizontalLine ((int) r.getBottom(), 0, (float) keyW);
                    if (pc == 0 && rh > 7) { g.setColour (juce::Colours::black.withAlpha (0.7f)); g.setFont (zfc::font (juce::jmin (12.0f, rh + 2), true)); g.drawText ("C" + juce::String (p / 12 - 1), r.withTrimmedLeft (keyW * 0.5f), juce::Justification::centredRight); }
                }
            }
            g.setColour (col.bar); g.drawVerticalLine (keyW, ga.getY(), ga.getBottom());
            // velocity
            if (showVel)
            {
                auto va = velArea();
                g.setColour (col.velBg); g.fillRect (va);
                g.setColour (col.grid); g.drawHorizontalLine ((int) va.getY(), va.getX(), va.getRight());
                g.setColour (col.text.withAlpha (0.55f)); g.setFont (zfc::font (12.0f, true));
                g.drawText ("VEL", juce::Rectangle<float> (0, va.getY(), (float) keyW, va.getHeight()), juce::Justification::centred);
                juce::Graphics::ScopedSaveState ss (g);
                g.reduceClipRegion (va.toNearestInt());
                if (notes) for (auto& n : *notes)
                {
                    const float x = xOf (n.start), h = (va.getHeight() - 8) * n.vel / 127.0f;
                    auto c = noteColour ? noteColour (n) : col.note;
                    g.setColour (n.sel ? col.noteSel : c);
                    g.fillRect (juce::Rectangle<float> (x, va.getBottom() - 4 - h, 3.0f, h));
                    g.fillEllipse (x - 2.5f, va.getBottom() - 4 - h - 3, 8, 6);
                }
            }
        }

        // ---------------------------------------------------------------- mouse
        void mouseDown (const juce::MouseEvent& e) override
        {
            grabKeyboardFocus();
            if (notes == nullptr) return;
            dragStart = dragNow = e.position; dragMode = DragMode::none; editedThisDrag = false;
            auto ga = gridArea();
            if (showVel && velArea().contains (e.position)) { dragMode = DragMode::velocity; velDrag (e.position); return; }
            if (! ga.contains (e.position)) return;
            const int hit = hitNote (e.position);
            const double b = beatOf (e.position.x);
            const int p = pitchOf (e.position.y);

            if (tool == erase || e.mods.isRightButtonDown())
            {
                if (hit >= 0) { edit(); notes->erase (notes->begin() + hit); changed(); }
                dragMode = DragMode::erase; return;
            }
            if (tool == split)
            {
                if (hit >= 0)
                {
                    auto& n = (*notes)[(size_t) hit]; const double at = snap (b);
                    if (at > n.start + 1e-4 && at < n.start + n.len - 1e-4)
                    { edit(); Note m = n; m.start = at; m.len = n.start + n.len - at; n.len = at - n.start; notes->push_back (m); changed(); }
                }
                return;
            }
            if (hit < 0)
            {
                if (tool == draw)
                {
                    edit(); for (auto& n : *notes) n.sel = false;
                    Note n; n.pitch = juce::jlimit (0, 127, p); n.start = juce::jmax (0.0, snapDown (b)); n.len = grid > 0 ? grid : 0.25; n.vel = lastVel; n.sel = true;
                    notes->push_back (n); dragIdx = (int) notes->size() - 1; dragMode = DragMode::resize; origin = *notes; changed();
                    return;
                }
                if (! e.mods.isShiftDown()) for (auto& n : *notes) n.sel = false;
                dragMode = DragMode::marquee; repaint(); return;
            }
            auto& n = (*notes)[(size_t) hit];
            if (e.mods.isShiftDown() || e.mods.isCommandDown()) n.sel = ! n.sel;
            else if (! n.sel) { for (auto& x : *notes) x.sel = false; n.sel = true; }
            lastVel = n.vel;
            dragIdx = hit; origin = *notes;
            const auto r = noteRect (n);
            dragMode = (e.position.x > r.getRight() - juce::jmin (8.0f, r.getWidth() * 0.3f)) ? DragMode::resize : DragMode::move;
            if (e.mods.isAltDown() && dragMode == DragMode::move)
            {   // alt + arrastrar = duplicar
                edit(); std::vector<Note> add; for (auto& x : *notes) if (x.sel) { Note c = x; add.push_back (c); }
                for (auto& x : *notes) x.sel = false;
                for (auto& c : add) { c.sel = true; notes->push_back (c); }
                origin = *notes; editedThisDrag = true;
                for (int i = (int) notes->size() - 1; i >= 0; --i) if ((*notes)[(size_t) i].sel && (*notes)[(size_t) i].pitch == p) { dragIdx = i; break; }
            }
            repaint();
        }

        void mouseDrag (const juce::MouseEvent& e) override
        {
            if (notes == nullptr) return;
            dragNow = e.position;
            if (dragMode == DragMode::velocity) { velDrag (e.position); return; }
            if (dragMode == DragMode::erase)
            {
                const int hit = hitNote (e.position);
                if (hit >= 0) { edit(); notes->erase (notes->begin() + hit); changed(); }
                return;
            }
            if (dragMode == DragMode::marquee)
            {
                auto m = juce::Rectangle<float> (dragStart, dragNow);
                for (auto& n : *notes) if (noteRect (n).intersects (m)) n.sel = true; else if (! e.mods.isShiftDown()) n.sel = false;
                repaint(); return;
            }
            if (dragIdx < 0 || dragIdx >= (int) origin.size()) return;
            const double db = beatOf (dragNow.x) - beatOf (dragStart.x);
            const int dp = pitchOf (dragNow.y) - pitchOf (dragStart.y);
            if (dragMode == DragMode::move)
            {
                const auto& anchor = origin[(size_t) dragIdx];
                double ns = snap (anchor.start + db); if (e.mods.isCommandDown()) ns = anchor.start + db;
                double shift = ns - anchor.start;
                double minStart = 1e9; for (auto& o : origin) if (o.sel) minStart = juce::jmin (minStart, o.start);
                if (minStart + shift < 0) shift = -minStart;
                if (std::abs (shift) < 1e-9 && dp == 0) return;
                edit();
                for (size_t i = 0; i < notes->size() && i < origin.size(); ++i)
                    if (origin[i].sel) { (*notes)[i].start = origin[i].start + shift; (*notes)[i].pitch = juce::jlimit (0, 127, origin[i].pitch + dp); }
                changed();
            }
            else if (dragMode == DragMode::resize)
            {
                edit();
                for (size_t i = 0; i < notes->size() && i < origin.size(); ++i)
                    if (origin[i].sel || (int) i == dragIdx)
                    {
                        double end = snap (origin[i].start + origin[i].len + db);
                        if (e.mods.isCommandDown()) end = origin[i].start + origin[i].len + db;
                        (*notes)[i].len = juce::jmax (grid > 0 ? grid * 0.5 : 0.05, end - origin[i].start);
                    }
                changed();
            }
        }

        void mouseUp (const juce::MouseEvent&) override
        {
            if (dragMode == DragMode::marquee) { dragMode = DragMode::none; repaint(); }
            if (editedThisDrag && afterEdit) afterEdit();
            dragMode = DragMode::none; dragIdx = -1; editedThisDrag = false;
        }

        void mouseDoubleClick (const juce::MouseEvent& e) override
        {
            if (notes == nullptr || ! gridArea().contains (e.position) || tool != select) return;
            const int hit = hitNote (e.position);
            edit();
            if (hit >= 0) notes->erase (notes->begin() + hit);
            else { for (auto& n : *notes) n.sel = false; Note n; n.pitch = pitchOf (e.position.y); n.start = juce::jmax (0.0, snapDown (beatOf (e.position.x))); n.len = juce::jmax (grid, 0.25); n.vel = lastVel; n.sel = true; notes->push_back (n); }
            changed();
            if (afterEdit) afterEdit();
            editedThisDrag = false;
        }

        void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override
        {
            const float d = (w.deltaY != 0 ? w.deltaY : w.deltaX);
            if (e.mods.isCommandDown())
            {   // zoom horizontal alrededor del mouse
                const double at = beatOf (e.position.x);
                const double nb = juce::jlimit (2.0, 256.0, viewBeats * (d > 0 ? 0.85 : 1.18));
                viewStart = juce::jmax (0.0, at - (at - viewStart) * nb / viewBeats); viewBeats = nb;
            }
            else if (e.mods.isAltDown()) rows = juce::jlimit (12.0f, 88.0f, rows * (d > 0 ? 0.9f : 1.1f));
            else if (e.mods.isShiftDown() || w.deltaX != 0) viewStart = juce::jlimit (0.0, juce::jmax (0.0, maxBeats - viewBeats), viewStart - d * viewBeats * 0.25);
            else lowNote = juce::jlimit (0.0f, 127.0f - rows, lowNote + d * 6.0f);
            repaint();
        }

        bool keyPressed (const juce::KeyPress& k) override
        {
            if (notes == nullptr) return false;
            const auto m = k.getModifiers();
            if (k.isKeyCode (juce::KeyPress::deleteKey) || k.isKeyCode (juce::KeyPress::backspaceKey)) { deleteSelected(); return true; }
            if (m.isCommandDown() && k.getKeyCode() == 'A') { for (auto& n : *notes) n.sel = true; repaint(); return true; }
            if (m.isCommandDown() && k.getKeyCode() == 'D') { duplicateSelected(); return true; }
            if (m.isCommandDown() && k.getKeyCode() == 'Z') { if (m.isShiftDown()) { if (onRedo) onRedo(); } else if (onUndo) onUndo(); return true; }
            if (m.isCommandDown() && k.getKeyCode() == 'Y') { if (onRedo) onRedo(); return true; }
            if (k.isKeyCode (juce::KeyPress::upKey) || k.isKeyCode (juce::KeyPress::downKey))
            {
                transposeSelected ((k.isKeyCode (juce::KeyPress::upKey) ? 1 : -1) * (m.isShiftDown() ? 12 : 1)); return true;
            }
            if (k.isKeyCode (juce::KeyPress::leftKey) || k.isKeyCode (juce::KeyPress::rightKey))
            {
                bool any = false; for (auto& n : *notes) any |= n.sel; if (! any) return false;
                const double d = (k.isKeyCode (juce::KeyPress::rightKey) ? 1 : -1) * (grid > 0 ? grid : 0.25);
                beforeEdit ? beforeEdit() : void(); for (auto& n : *notes) if (n.sel) n.start = juce::jmax (0.0, n.start + d);
                changed(); if (afterEdit) afterEdit(); return true;
            }
            return false;
        }

        // ---------------------------------------------------------------- operaciones (tambien desde botones)
        void deleteSelected()
        {
            if (notes == nullptr) return;
            bool any = false; for (auto& n : *notes) any |= n.sel; if (! any) return;
            if (beforeEdit) beforeEdit();
            notes->erase (std::remove_if (notes->begin(), notes->end(), [] (const Note& n) { return n.sel; }), notes->end());
            changed(); if (afterEdit) afterEdit();
        }
        void duplicateSelected()
        {
            if (notes == nullptr) return;
            double s = 1e9, e = -1e9; for (auto& n : *notes) if (n.sel) { s = juce::jmin (s, n.start); e = juce::jmax (e, n.start + n.len); }
            if (e < s) return;
            const double len = grid > 0 ? std::ceil ((e - s) / grid - 1e-6) * grid : e - s;
            if (beforeEdit) beforeEdit();
            Notes add; for (auto& n : *notes) if (n.sel) { Note c = n; c.start += len; add.push_back (c); n.sel = false; }
            for (auto& c : add) notes->push_back (c);
            changed(); if (afterEdit) afterEdit();
        }
        void transposeSelected (int semis)
        {
            if (notes == nullptr) return;
            bool any = false; for (auto& n : *notes) any |= n.sel;
            if (beforeEdit) beforeEdit();
            for (auto& n : *notes) if (n.sel || ! any) n.pitch = juce::jlimit (0, 127, n.pitch + semis);
            changed(); if (afterEdit) afterEdit();
        }

    private:
        enum class DragMode { none, move, resize, marquee, velocity, erase };
        DragMode dragMode = DragMode::none;
        juce::Point<float> dragStart, dragNow;
        int dragIdx = -1, lastVel = 100;
        Notes origin;
        bool editedThisDrag = false;

        void edit() { if (! editedThisDrag) { if (beforeEdit) beforeEdit(); editedThisDrag = true; } }
        void changed() { repaint(); }
        int hitNote (juce::Point<float> p) const
        {
            if (notes == nullptr) return -1;
            for (int i = (int) notes->size() - 1; i >= 0; --i) if (noteRect ((*notes)[(size_t) i]).contains (p)) return i;
            return -1;
        }
        void velDrag (juce::Point<float> p)
        {
            auto va = velArea();
            const int v = juce::jlimit (1, 127, (int) std::round ((va.getBottom() - 4 - p.y) / (va.getHeight() - 8) * 127.0f));
            // la nota mas cercana en x (si esta elegida, se mueve todo el grupo elegido)
            int best = -1; float bd = 10.0f;
            for (int i = 0; i < (int) notes->size(); ++i) { const float d = std::abs (xOf ((*notes)[(size_t) i].start) - p.x); if (d < bd) { bd = d; best = i; } }
            if (best < 0) return;
            edit();
            if ((*notes)[(size_t) best].sel) { const int dv = v - (*notes)[(size_t) best].vel; for (auto& n : *notes) if (n.sel) n.vel = juce::jlimit (1, 127, n.vel + dv); }
            else (*notes)[(size_t) best].vel = v;
            lastVel = v; repaint();
        }
    };

    // ------------------------------------------------------------------ herramientas de edicion MIDI
    inline void quantize (Notes& n, double grid, float strength, bool onlySel, float swing = 0.0f)
    {
        bool any = false; for (auto& x : n) any |= x.sel;
        for (auto& x : n)
        {
            if (onlySel && any && ! x.sel) continue;
            double target = std::round (x.start / grid) * grid;
            const long idx = (long) std::llround (target / grid);
            if (swing > 0 && (idx % 2) == 1) target += grid * 0.5 * swing;   // corre los contratiempos
            x.start = juce::jmax (0.0, x.start + (target - x.start) * strength);
            const double qEnd = std::round ((x.start + x.len) / grid) * grid;
            if (qEnd - x.start >= grid * 0.5) x.len = x.len + ((qEnd - x.start) - x.len) * strength;
        }
    }
    inline void humanize (Notes& n, float amount, bool onlySel, juce::uint32 seed = 7)
    {
        juce::Random r ((juce::int64) seed);
        bool any = false; for (auto& x : n) any |= x.sel;
        for (auto& x : n)
        {
            if (onlySel && any && ! x.sel) continue;
            x.start = juce::jmax (0.0, x.start + (r.nextFloat() - 0.5) * 0.06 * amount);   // hasta +-15 ms a 120 bpm
            x.vel = juce::jlimit (1, 127, x.vel + (int) std::round ((r.nextFloat() - 0.5f) * 30.0f * amount));
        }
    }
}
