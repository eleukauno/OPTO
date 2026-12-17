#pragma once
#include "ZFBase.h"
#include "ZFLook.h"

// ============================================================
//  zerofive — componentes y editor generico
// ============================================================
namespace zf
{
    using SA = juce::AudioProcessorValueTreeState::SliderAttachment;
    using BA = juce::AudioProcessorValueTreeState::ButtonAttachment;
    using CA = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    // --------------------------------------------------------------- perilla
    struct Knob : public juce::Component
    {
        juce::Slider slider { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow };
        juce::Label label;
        std::unique_ptr<SA> att;

        Knob (juce::AudioProcessorValueTreeState& st, juce::RangedAudioParameter& p, bool bipolar)
        {
            slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 90, 18);
            slider.getProperties().set ("bipolar", bipolar);
            slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.22f, juce::MathConstants<float>::pi * 2.78f, true);
            slider.setVelocityBasedMode (false);
            slider.setDoubleClickReturnValue (true, p.convertFrom0to1 (p.getDefaultValue()));
            slider.setTooltip (p.getName (64) + "  -  doble click: valor por defecto, ctrl/cmd + arrastrar: ajuste fino");
            addAndMakeVisible (slider);
            att = std::make_unique<SA> (st, p.getParameterID(), slider);
            label.setText (p.getName (32).toUpperCase(), juce::dontSendNotification);
            label.setJustificationType (juce::Justification::centred);
            label.setFont (zfc::font (zfc::realStyle ? 11.5f : 10.5f, true, 0.14f));
            label.setColour (juce::Label::textColourId, zfc::realStyle ? zfc::engrave : zfc::dim);
            label.setInterceptsMouseClicks (false, false);
            addAndMakeVisible (label);
        }

        void resized() override
        {
            auto r = getLocalBounds();
            label.setBounds (r.removeFromTop (15));
            slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, juce::jmin (84, r.getWidth() - 4), 18);
            slider.setBounds (r);
        }
    };

    // --------------------------------------------------------------- interruptor
    struct Toggle : public juce::Component
    {
        juce::TextButton button;
        std::unique_ptr<BA> att;

        Toggle (juce::AudioProcessorValueTreeState& st, juce::RangedAudioParameter& p)
        {
            button.setButtonText (p.getName (32).toUpperCase());
            button.setClickingTogglesState (true);
            button.setTooltip (p.getName (64));
            addAndMakeVisible (button);
            att = std::make_unique<BA> (st, p.getParameterID(), button);
        }
        void resized() override
        {
            auto r = getLocalBounds();
            button.setBounds (r.withSizeKeepingCentre (r.getWidth(), juce::jmin (r.getHeight(), 26)));
        }
    };

    // --------------------------------------------------------------- selector segmentado
    struct Segmented : public juce::Component, private juce::AudioProcessorValueTreeState::Listener, private juce::AsyncUpdater
    {
        juce::AudioProcessorValueTreeState& st;
        juce::AudioParameterChoice& param;
        juce::OwnedArray<juce::TextButton> buttons;
        juce::Label label;
        bool vertical = false;
        int minButtonW = 0;           // > 0: grilla con botones de este ancho minimo

        Segmented (juce::AudioProcessorValueTreeState& s, juce::AudioParameterChoice& p) : st (s), param (p)
        {
            label.setText (p.getName (32).toUpperCase(), juce::dontSendNotification);
            label.setJustificationType (juce::Justification::centred);
            label.setFont (zfc::font (zfc::realStyle ? 11.5f : 10.5f, true, 0.14f));
            if (zfc::realStyle) label.setColour (juce::Label::textColourId, zfc::engrave);
            addAndMakeVisible (label);
            for (int i = 0; i < p.choices.size(); ++i)
            {
                auto* b = buttons.add (new juce::TextButton (p.choices[i]));
                b->setRadioGroupId (0x5e6 + (int) (size_t) this % 1000);
                b->onClick = [this, i]
                {
                    param.beginChangeGesture();
                    param.setValueNotifyingHost (param.convertTo0to1 ((float) i));
                    param.endChangeGesture();
                };
                addAndMakeVisible (b);
            }
            st.addParameterListener (p.getParameterID(), this);
            refresh();
        }
        ~Segmented() override { st.removeParameterListener (param.getParameterID(), this); cancelPendingUpdate(); }

        void parameterChanged (const juce::String&, float) override { triggerAsyncUpdate(); }
        void handleAsyncUpdate() override { refresh(); }
        void refresh()
        {
            for (int i = 0; i < buttons.size(); ++i)
                buttons[i]->setToggleState (i == param.getIndex(), juce::dontSendNotification);
        }

        void resized() override
        {
            auto r = getLocalBounds();
            label.setBounds (r.removeFromTop (15));
            r.removeFromTop (3);
            const int n = buttons.size();
            if (n == 0) return;
            // tantas filas como hagan falta para que cada boton tenga ~64 px
            int perRow = juce::jlimit (1, n, r.getWidth() / (minButtonW > 0 ? minButtonW : (n > 8 ? 120 : (n > 4 ? 40 : 64))));
            int rows = (n + perRow - 1) / perRow;
            while (rows > 1 && rows * 26 > r.getHeight()) { ++perRow; rows = (n + perRow - 1) / perRow; }
            perRow = (n + rows - 1) / rows;   // reparte parejo
            const int bh = juce::jmin (26, (r.getHeight() - (rows - 1) * 5) / rows);
            auto area = r.withSizeKeepingCentre (r.getWidth(), bh * rows + (rows - 1) * 5);
            for (int row = 0; row < rows; ++row)
            {
                auto rr = area.removeFromTop (bh); area.removeFromTop (5);
                const int cnt = juce::jmin (perRow, n - row * perRow);
                const int bw = rr.getWidth() / juce::jmax (1, cnt);
                for (int k = 0; k < cnt; ++k)
                    buttons[row * perRow + k]->setBounds (rr.removeFromLeft (bw).reduced (2, 0));
            }
        }
    };

    // --------------------------------------------------------------- menu desplegable
    struct Choice : public juce::Component
    {
        juce::ComboBox box;
        juce::Label label;
        std::unique_ptr<CA> att;
        Choice (juce::AudioProcessorValueTreeState& st, juce::AudioParameterChoice& p)
        {
            box.addItemList (p.choices, 1);
            addAndMakeVisible (box);
            att = std::make_unique<CA> (st, p.getParameterID(), box);
            label.setText (p.getName (32).toUpperCase(), juce::dontSendNotification);
            label.setJustificationType (juce::Justification::centred);
            label.setFont (zfc::font (10.5f, true, 0.14f));
            addAndMakeVisible (label);
        }
        void resized() override
        {
            auto r = getLocalBounds();
            label.setBounds (r.removeFromTop (15));
            r.removeFromTop (3);
            box.setBounds (r.withSizeKeepingCentre (r.getWidth(), juce::jmin (26, r.getHeight())));
        }
    };

    // --------------------------------------------------------------- medidor vertical
    struct Meter : public juce::Component
    {
        juce::String name;
        float level = -100, peak = -100;
        float minDb = -60, maxDb = 6;
        bool gr = false;           // true: barra de reduccion (crece hacia abajo)
        int peakHold = 0;

        explicit Meter (juce::String n, bool isGR = false) : name (std::move (n)), gr (isGR)
        {
            if (gr) { minDb = -24; maxDb = 0; }
        }

        void push (float db)
        {
            if (gr) { level = juce::jmax (db, level * 0.86f); }
            else    { level = db > level ? db : juce::jmax (db, level - 1.4f); }
            if (level > peak || --peakHold <= 0) { peak = level; peakHold = 45; }
            repaint();
        }

        void paint (juce::Graphics& g) override
        {
            using namespace zfc;
            auto r = getLocalBounds().toFloat();
            auto lab = r.removeFromBottom (14);
            g.setColour (dim);
            g.setFont (font (9.5f, true, 0.12f));
            g.drawText (name, lab, juce::Justification::centred);
            auto bar = r.reduced (juce::jmax (0.0f, (r.getWidth() - 10) * 0.5f), 0);
            g.setColour (bg);
            g.fillRoundedRectangle (bar, 2.0f);
            g.setColour (line);
            g.drawRoundedRectangle (bar, 2.0f, 1.0f);
            auto inner = bar.reduced (2.0f);
            if (gr)
            {
                const float t = juce::jlimit (0.0f, 1.0f, level / -minDb);
                g.setColour (text);
                g.fillRect (inner.withHeight (inner.getHeight() * t));
            }
            else
            {
                const float t = juce::jlimit (0.0f, 1.0f, (level - minDb) / (maxDb - minDb));
                auto f = inner.withTop (inner.getBottom() - inner.getHeight() * t);
                g.setColour (level > 0 ? juce::Colours::white : text.withAlpha (0.85f));
                g.fillRect (f);
                const float tp = juce::jlimit (0.0f, 1.0f, (peak - minDb) / (maxDb - minDb));
                g.setColour (text);
                g.fillRect (inner.getX(), inner.getBottom() - inner.getHeight() * tp, inner.getWidth(), 1.5f);
                // marca de 0 dB
                const float z = inner.getBottom() - inner.getHeight() * (-minDb / (maxDb - minDb));
                g.setColour (faint);
                g.drawLine (bar.getX() - 3, z, bar.getX(), z, 1.0f);
            }
        }
    };

    // --------------------------------------------------------------- VU de aguja analogico
    // Cara crema retroiluminada, escala -20..+3 (o reduccion 0..-20), aguja con balistica de VU (300 ms).
    struct VUMeter : public juce::Component
    {
        juce::String label;
        bool grMode = false;          // true: muestra reduccion de ganancia (aguja cae hacia la izquierda)
        float needle = 0.0f, target = 0.0f;

        explicit VUMeter (juce::String l, bool gr = false) : label (std::move (l)), grMode (gr) {}

        // db: nivel (o reduccion positiva en modo GR)
        void push (float db)
        {
            float t;
            if (grMode) t = 1.0f - juce::jlimit (0.0f, 20.0f, db) / 20.0f;           // 0 dB de reduccion = aguja a la derecha
            else        t = juce::jlimit (0.0f, 1.0f, (db + 20.0f) / 23.0f);         // -20..+3
            target = t;
            needle += (target - needle) * 0.18f;                                       // balistica suave
            repaint();
        }

        void paint (juce::Graphics& g) override
        {
            using namespace zfc;
            auto r = getLocalBounds().toFloat().reduced (2);
            // marco
            g.setColour (juce::Colours::black.withAlpha (0.6f)); g.fillRoundedRectangle (r.translated (0, 2), 6);
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xff4a4c50), r.getX(), r.getY(), juce::Colour (0xff151618), r.getX(), r.getBottom(), false));
            g.fillRoundedRectangle (r, 6);
            auto face = r.reduced (6);
            // cara crema con iluminacion calida
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xfff6e7bf), face.getCentreX(), face.getY() + face.getHeight() * 0.35f,
                                                     juce::Colour (0xffcdb57d), face.getCentreX(), face.getBottom() + face.getHeight() * 0.4f, true));
            g.fillRoundedRectangle (face, 3);
            const float H = face.getHeight(), W = face.getWidth();
            const auto pivot = juce::Point<float> (face.getCentreX(), face.getBottom() + H * 0.12f);
            const float rad = juce::jmin (H * 0.92f, W * 0.62f);
            const float a0 = -0.80f, a1 = 0.80f;
            auto at = [&] (float t, float rr) { const float a = a0 + (a1 - a0) * t; return juce::Point<float> (pivot.x + std::sin (a) * rr, pivot.y - std::cos (a) * rr); };
            // escala
            juce::Path arc;
            for (int i = 0; i <= 40; ++i) { auto pt = at (i / 40.0f, rad * 0.86f); if (i == 0) arc.startNewSubPath (pt); else arc.lineTo (pt); }
            g.setColour (juce::Colour (0xff2a2520)); g.strokePath (arc, juce::PathStrokeType (1.2f));
            // zona roja
            const float redFrom = grMode ? 0.0f : 20.0f / 23.0f;
            const float redTo = grMode ? 0.25f : 1.0f;
            juce::Path red;
            for (int i = 0; i <= 12; ++i) { auto pt = at (redFrom + (redTo - redFrom) * i / 12.0f, rad * 0.86f); if (i == 0) red.startNewSubPath (pt); else red.lineTo (pt); }
            g.setColour (juce::Colour (0xffc0392b)); g.strokePath (red, juce::PathStrokeType (3.0f));
            const float marks[] = { 0.0f, 0.15f, 0.3f, 0.45f, 0.6f, 0.75f, 0.87f, 1.0f };
            const char* lab[] = { "20", "10", "7", "5", "3", "0", "+2", "+3" };
            const char* labGr[] = { "20", "15", "10", "7", "5", "3", "1", "0" };
            g.setFont (font (juce::jlimit (8.0f, 13.0f, H * 0.075f), true));
            for (int i = 0; i < 8; ++i)
            {
                auto p1 = at (marks[i], rad * 0.86f), p2 = at (marks[i], rad * 0.93f), pl = at (marks[i], rad * 1.03f);
                g.setColour (juce::Colour (0xff2a2520)); g.drawLine ({ p1, p2 }, 1.2f);
                g.drawText (grMode ? labGr[i] : lab[i], juce::Rectangle<float> (pl.x - 14, pl.y - 8, 28, 14), juce::Justification::centred);
            }
            g.setFont (font (juce::jlimit (8.0f, 12.0f, H * 0.07f), true, 0.25f));
            g.setColour (juce::Colour (0xff2a2520));
            g.drawText (label, juce::Rectangle<float> (face.getX(), face.getY() + H * 0.58f, W, H * 0.12f), juce::Justification::centred);
            g.setFont (font (juce::jlimit (7.0f, 10.0f, H * 0.055f), false, 0.3f));
            g.setColour (juce::Colour (0xff2a2520).withAlpha (0.6f));
            g.drawText ("zerofive", juce::Rectangle<float> (face.getX(), face.getY() + H * 0.70f, W, H * 0.09f), juce::Justification::centred);
            // aguja con sombra
            g.saveState();
            g.reduceClipRegion (face.toNearestInt());
            const auto tip = at (needle, rad * 0.95f);
            g.setColour (juce::Colours::black.withAlpha (0.2f)); g.drawLine (pivot.x + 2, pivot.y, tip.x + 3, tip.y + 2, 1.6f);
            g.setColour (juce::Colour (0xff141210)); g.drawLine ({ pivot, tip }, 1.4f);
            g.restoreState();
            // tapa del eje y vidrio
            g.setColour (juce::Colour (0xff1b1b1d)); g.fillRect (face.withTop (face.getBottom() - H * 0.10f));
            g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.22f), face.getX(), face.getY(), juce::Colours::white.withAlpha (0.0f), face.getX(), face.getCentreY(), false));
            g.fillRoundedRectangle (face.withHeight (face.getHeight() * 0.45f), 3);
        }
    };

    // --------------------------------------------------------------- declaracion de la grilla
    struct Section
    {
        juce::String title;
        juce::StringArray ids;
        float weight = 1.0f;
        juce::StringArray bipolar {};     // ids que se dibujan desde el centro
        juce::String knobStyle {};        // "", "white" o "black"
    };
    using Row = std::vector<Section>;

    // --------------------------------------------------------------- barra superior
    class Header : public juce::Component
    {
    public:
        Header (ProcessorBase& p, juce::String productName, juce::String tagline)
            : proc (p), product (std::move (productName)), tag (std::move (tagline))
        {
            addAndMakeVisible (presetBox);
            presetBox.setTextWhenNothingSelected (proc.currentName);
            presetBox.onChange = [this] { onPresetChosen(); };
            for (auto* b : { &prevB, &nextB, &saveB, &abB, &copyB, &menuB, &undoB, &redoB })
                addAndMakeVisible (*b);
            undoB.setButtonText (juce::CharPointer_UTF8 ("\xe2\x86\xb6")); redoB.setButtonText (juce::CharPointer_UTF8 ("\xe2\x86\xb7"));
            undoB.setTooltip ("Deshacer"); redoB.setTooltip ("Rehacer");
            undoB.onClick = [this] { proc.undo.undo(); };
            redoB.onClick = [this] { proc.undo.redo(); };
            prevB.setButtonText ("<"); nextB.setButtonText (">");
            saveB.setButtonText ("SAVE"); abB.setButtonText ("A"); copyB.setButtonText ("A>B");
            menuB.setButtonText ("...");
            prevB.setTooltip ("Preset anterior"); nextB.setTooltip ("Preset siguiente");
            saveB.setTooltip ("Guardar preset de usuario");
            abB.setTooltip ("Comparar A / B"); copyB.setTooltip ("Copiar el ajuste actual al otro slot");
            menuB.setTooltip ("Tamano de la ventana, borrar presets, carpeta de presets");
            prevB.onClick = [this] { step (-1); };
            nextB.onClick = [this] { step (1); };
            saveB.onClick = [this] { askSave(); };
            abB.onClick = [this] { proc.switchAB(); refreshAB(); };
            copyB.onClick = [this] { proc.copyToOther(); };
            menuB.onClick = [this] { showMenu(); };
            refreshAB();
            rebuild();
        }

        std::function<void (float)> onScale;
        bool showTitle = true;          // false: el editor dibuja su propio titulo
        void hideButtonsForCustom (bool hideUndo) { undoB.setVisible (! hideUndo); redoB.setVisible (! hideUndo); copyB.setVisible (false); }

        void rebuild()
        {
            presetBox.clear (juce::dontSendNotification);
            entries.clear();
            juce::String lastCat;
            int itemId = 1;
            for (int i = 0; i < (int) proc.factory.size(); ++i)
            {
                const auto& f = proc.factory[(size_t) i];
                if (f.category != lastCat) { presetBox.addSectionHeading (f.category.toUpperCase()); lastCat = f.category; }
                presetBox.addItem (f.name, itemId++);
                entries.push_back ({ false, i, f.name });
            }
            auto user = proc.userPresets();
            if (! user.isEmpty())
            {
                presetBox.addSectionHeading ("USUARIO");
                for (auto& n : user) { presetBox.addItem (n, itemId++); entries.push_back ({ true, -1, n }); }
            }
            selectCurrent();
        }

        void paint (juce::Graphics& g) override
        {
            using namespace zfc;
            if (! showTitle) return;
            if (realStyle)
            {
                auto r = getLocalBounds().toFloat().reduced (24, 0);
                // placa con el nombre, atornillada
                g.setColour (juce::Colours::black.withAlpha (0.35f)); g.fillRect (getLocalBounds().toFloat().removeFromBottom (2));
                g.setFont (font (11.0f, false, 0.6f));
                g.setColour (juce::Colours::black.withAlpha (0.5f)); g.drawText ("zerofive", r.withY (9).withHeight (14).translated (0, -1), juce::Justification::centredLeft);
                g.setColour (engrave.withAlpha (0.8f)); g.drawText ("zerofive", r.withY (9).withHeight (14), juce::Justification::centredLeft);
                g.setFont (font (24.0f, true, 0.14f));
                g.setColour (juce::Colours::black.withAlpha (0.55f)); g.drawText (product, r.withY (24).withHeight (30).translated (0, -1), juce::Justification::centredLeft);
                g.setColour (engrave); g.drawText (product, r.withY (24).withHeight (30), juce::Justification::centredLeft);
                return;
            }
            g.setColour (line);
            g.fillRect (getLocalBounds().removeFromBottom (1));
            auto r = getLocalBounds().reduced (18, 0);
            g.setColour (dim);
            g.setFont (font (10.5f, false, 0.45f));
            g.drawText ("zerofive", r.withY (12).withHeight (14), juce::Justification::centredLeft);
            g.setColour (text);
            g.setFont (font (19.0f, true, 0.12f));
            g.drawText (product, r.withY (28).withHeight (24), juce::Justification::centredLeft);
            juce::ignoreUnused (tag);
        }

        void resized() override
        {
            auto r = getLocalBounds().reduced (14, 13);
            menuB.setBounds (r.removeFromRight (34)); r.removeFromRight (6);
            redoB.setBounds (r.removeFromRight (30)); r.removeFromRight (4);
            undoB.setBounds (r.removeFromRight (30)); r.removeFromRight (10);
            copyB.setBounds (r.removeFromRight (44)); r.removeFromRight (4);
            abB.setBounds (r.removeFromRight (30)); r.removeFromRight (10);
            saveB.setBounds (r.removeFromRight (50)); r.removeFromRight (4);
            nextB.setBounds (r.removeFromRight (26)); r.removeFromRight (4);
            presetBox.setBounds (r.removeFromRight (juce::jmin (230, r.getWidth() / 2))); r.removeFromRight (4);
            prevB.setBounds (r.removeFromRight (26));
        }

    private:
        struct Entry { bool user; int factoryIndex; juce::String name; };
        ProcessorBase& proc;
        juce::String product, tag;
        juce::ComboBox presetBox;
        juce::TextButton prevB, nextB, saveB, abB, copyB, menuB, undoB, redoB;
        std::vector<Entry> entries;
        std::unique_ptr<juce::AlertWindow> saveWin;

        void selectCurrent()
        {
            for (int i = 0; i < (int) entries.size(); ++i)
                if (entries[(size_t) i].name == proc.currentName) { presetBox.setSelectedId (i + 1, juce::dontSendNotification); return; }
            presetBox.setText (proc.currentName, juce::dontSendNotification);
        }

        void load (int i)
        {
            if (! juce::isPositiveAndBelow (i, (int) entries.size())) return;
            const auto& e = entries[(size_t) i];
            if (e.user) proc.loadUser (e.name); else proc.applyFactory (e.factoryIndex);
            presetBox.setSelectedId (i + 1, juce::dontSendNotification);
        }

        void onPresetChosen() { load (presetBox.getSelectedId() - 1); }

        void step (int d)
        {
            if (entries.empty()) return;
            int cur = presetBox.getSelectedId() - 1;
            if (cur < 0) cur = d > 0 ? -1 : 0;
            load ((cur + d + (int) entries.size()) % (int) entries.size());
        }

        void refreshAB()
        {
            abB.setButtonText (proc.abSlot == 0 ? "A" : "B");
            abB.setToggleState (proc.abSlot == 1, juce::dontSendNotification);
            copyB.setButtonText (proc.abSlot == 0 ? "A>B" : "B>A");
        }

        void askSave()
        {
            saveWin = std::make_unique<juce::AlertWindow> ("Guardar preset", "Nombre del preset:", juce::MessageBoxIconType::NoIcon);
            saveWin->addTextEditor ("name", proc.currentName);
            saveWin->addButton ("GUARDAR", 1, juce::KeyPress (juce::KeyPress::returnKey));
            saveWin->addButton ("CANCELAR", 0, juce::KeyPress (juce::KeyPress::escapeKey));
            saveWin->enterModalState (true, juce::ModalCallbackFunction::create ([this] (int res)
            {
                if (res == 1 && saveWin != nullptr)
                    if (proc.saveUser (saveWin->getTextEditorContents ("name"))) rebuild();
                saveWin.reset();
            }), false);
        }

        void showMenu()
        {
            juce::PopupMenu m, scale, del;
            const float cur = proc.uiScale.load();
            int i = 1;
            for (float s : { 0.75f, 0.9f, 1.0f, 1.25f, 1.5f, 1.75f, 2.0f })
                scale.addItem (i++, juce::String (juce::roundToInt (s * 100)) + " %", true, std::abs (cur - s) < 0.01f);
            m.addSubMenu ("Tamano (o arrastra la esquina)", scale);
            auto user = proc.userPresets();
            for (int k = 0; k < user.size(); ++k) del.addItem (100 + k, user[k]);
            m.addSubMenu ("Borrar preset de usuario", del, ! user.isEmpty());
            m.addItem (50, "Abrir carpeta de presets");
            m.addSeparator();
            m.addItem (51, "Restablecer todo a default");
            m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (menuB), [this, user] (int r)
            {
                const float scales[] = { 0.75f, 0.9f, 1.0f, 1.25f, 1.5f, 1.75f, 2.0f };
                if (r >= 1 && r <= 7 && onScale) onScale (scales[r - 1]);
                else if (r == 50) proc.userDir().startAsProcess();
                else if (r == 51)
                {
                    for (auto* p : proc.getParameters()) p->setValueNotifyingHost (p->getDefaultValue());
                    proc.currentName = "Default"; selectCurrent();
                }
                else if (r >= 100) { proc.deleteUser (user[r - 100]); rebuild(); }
            });
        }
    };

    // --------------------------------------------------------------- editor generico
    class EditorBase : public juce::AudioProcessorEditor, private juce::Timer
    {
    public:
        EditorBase (ProcessorBase& p, const juce::String& productName, const juce::String& tagline,
                    std::vector<Row> layout, int w, int h, float displayHeightFraction)
            : juce::AudioProcessorEditor (p), proc (p), header (p, productName, tagline),
              baseW (w), baseH (h), displayFrac (displayHeightFraction)
        {
            pages.push_back (std::move (layout));
            setLookAndFeel (&look);
            addAndMakeVisible (content);
            content.addAndMakeVisible (header);
            header.onScale = [this] (float s) { proc.uiScale = s; applyScale(); };

            createControls (pages[0]);

            tooltip.setMillisecondsBeforeTipAppears (900);
            // tamano libre: se arrastra la esquina, se mantiene la proporcion (60 % a 200 %)
            // (se guarda la escala antes: fijar los limites dispara resized() con la ventana al minimo)
            const float startScale = juce::jlimit (0.6f, 2.0f, proc.uiScale.load());
            setResizable (true, true);
            setResizeLimits (juce::roundToInt (baseW * 0.6f), juce::roundToInt (baseH * 0.6f),
                             juce::roundToInt (baseW * 2.0f), juce::roundToInt (baseH * 2.0f));
            if (auto* c = getConstrainer()) c->setFixedAspectRatio ((double) baseW / (double) baseH);
            proc.uiScale = startScale;
            applyScale();
            startTimerHz (30);
        }

        ~EditorBase() override { setLookAndFeel (nullptr); }

        // Paginas extra (pestanas debajo del header). La pagina 0 es la que se pasa al constructor.
        void addPage (const juce::String& name, std::vector<Row> rowsOfPage)
        {
            if (pageNames.isEmpty()) pageNames.add ("MAIN");
            pageNames.add (name);
            pages.push_back (std::move (rowsOfPage));
            createControls (pages.back());
            rebuildTabs();
        }
        void setFirstPageName (const juce::String& name)
        {
            if (pageNames.isEmpty()) pageNames.add (name); else pageNames.set (0, name);
            rebuildTabs();
        }

        int numPages() const { return (int) pages.size(); }
        void showPage (int i)
        {
            page = juce::jlimit (0, (int) pages.size() - 1, i);
            for (int k = 0; k < tabs.size(); ++k) tabs[k]->setToggleState (k == page, juce::dontSendNotification);
            resized(); repaint();
        }

        // Cada plugin define su pantalla y sus medidores
        void setDisplay (juce::Component* d) { display = d; content.addAndMakeVisible (d); resized(); }
        virtual void tick() {}

        juce::Component* control (const juce::String& pid) { const int i = controlIds.indexOf (pid); return i >= 0 ? controls[i] : nullptr; }

        void paint (juce::Graphics& g) override { g.fillAll (zfc::bg); }

        void resized() override
        {
            // la escala sale del ancho real de la ventana (sirve para la esquina y para el menu)
            const float s = juce::jlimit (0.5f, 2.5f, (float) getWidth() / (float) baseW);
            proc.uiScale = s;
            content.setBounds (0, 0, baseW, baseH);
            content.setTransform (juce::AffineTransform::scale (s));
            layoutContent();
        }

        struct Content : public juce::Component
        {
            EditorBase* owner = nullptr;
            void paint (juce::Graphics& g) override { if (owner) owner->paintContent (g); }
        };

    protected:
        void createControls (const std::vector<Row>& rowsToCreate)
        {
            auto& p = proc;
            for (auto& row : rowsToCreate)
                for (auto& sec : row)
                    for (auto& pid : sec.ids)
                    {
                        auto* param = p.apvts.getParameter (pid);
                        jassert (param != nullptr);
                        if (param == nullptr) continue;
                        juce::Component* c = nullptr;
                        if (auto* ch = dynamic_cast<juce::AudioParameterChoice*> (param))
                        {
                            if (ch->choices.size() <= 8 || sec.knobStyle == "grid")
                            {
                                auto* sg = new Segmented (p.apvts, *ch);
                                if (sec.knobStyle == "grid") sg->minButtonW = 88;
                                c = sg;
                            }
                            else c = new Choice (p.apvts, *ch);
                        }
                        else if (dynamic_cast<juce::AudioParameterBool*> (param) != nullptr)
                            c = new Toggle (p.apvts, *param);
                        else
                        {
                            auto* k = new Knob (p.apvts, *param, sec.bipolar.contains (pid));
                            if (sec.knobStyle.isNotEmpty()) k->slider.getProperties().set ("knob", sec.knobStyle);
                            c = k;
                        }
                        controls.add (c);
                        controlIds.add (pid);
                        content.addAndMakeVisible (c);
                    }

        }

        void rebuildTabs()
        {
            tabs.clear();
            for (int i = 0; i < pageNames.size(); ++i)
            {
                auto* b = tabs.add (new juce::TextButton (pageNames[i]));
                b->setClickingTogglesState (false);
                b->onClick = [this, i] { page = i; for (int k = 0; k < tabs.size(); ++k) tabs[k]->setToggleState (k == page, juce::dontSendNotification); resized(); repaint(); };
                b->setToggleState (i == page, juce::dontSendNotification);
                content.addAndMakeVisible (b);
            }
            resized();
        }

        ProcessorBase& proc;
        ZFLook look;
        Content content;
        Header header;
        juce::Component* display = nullptr;
        std::vector<std::vector<Row>> pages;
        juce::StringArray pageNames;
        juce::OwnedArray<juce::TextButton> tabs;
        int page = 0;
        juce::OwnedArray<juce::Component> controls;
        juce::StringArray controlIds;
        std::vector<std::pair<juce::Rectangle<int>, juce::String>> sectionRects;
        juce::TooltipWindow tooltip { this };
        int baseW, baseH;
        float displayFrac;

        void applyScale()
        {
            const float s = proc.uiScale.load();
            content.owner = this;
            setSize (juce::roundToInt (baseW * s), juce::roundToInt (baseH * s));
            resized();
        }

        int undoTick = 0;
        void timerCallback() override
        {
            if (++undoTick >= 15) { undoTick = 0; proc.undo.beginNewTransaction(); }
            tick();
        }

        // aluminio cepillado (se genera una vez por color)
        juce::Image metalImg;
        void buildMetal()
        {
            using namespace zfc;
            metalImg = juce::Image (juce::Image::ARGB, baseW, baseH, true);
            juce::Graphics gm (metalImg);
            gm.fillAll (plate);
            juce::Random r (11);
            for (int y = 0; y < baseH; ++y)
            {
                const float v = r.nextFloat();
                gm.setColour ((v > 0.5f ? juce::Colours::white : juce::Colours::black).withAlpha (0.015f + 0.03f * std::abs (v - 0.5f)));
                gm.drawHorizontalLine (y, 0.0f, (float) baseW);
            }
            for (int i = 0; i < baseH * 3; ++i)   // vetas cortas
            {
                const float y = r.nextFloat() * baseH, x = r.nextFloat() * baseW, l = 20 + r.nextFloat() * 160;
                gm.setColour ((r.nextBool() ? juce::Colours::white : juce::Colours::black).withAlpha (0.03f));
                gm.drawLine (x, y, x + l, y, 0.7f);
            }
            gm.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.07f), 0, 0, juce::Colours::black.withAlpha (0.18f), 0, (float) baseH, false));
            gm.fillAll();
        }

        static void screw (juce::Graphics& g, juce::Point<float> p, float r, float ang)
        {
            g.setColour (juce::Colours::black.withAlpha (0.5f)); g.fillEllipse (p.x - r + 0.8f, p.y - r + 1.2f, r * 2, r * 2);
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xffd8dadd), p.x - r * 0.5f, p.y - r * 0.6f, juce::Colour (0xff5d6066), p.x + r * 0.6f, p.y + r * 0.7f, true));
            g.fillEllipse (p.x - r, p.y - r, r * 2, r * 2);
            g.setColour (juce::Colour (0xff2a2b2e));
            g.drawLine (p.x - std::cos (ang) * r * 0.7f, p.y - std::sin (ang) * r * 0.7f, p.x + std::cos (ang) * r * 0.7f, p.y + std::sin (ang) * r * 0.7f, 1.6f);
        }

        // texto grabado: sombra clara abajo, oscuro arriba
        static void engraved (juce::Graphics& g, const juce::String& t, juce::Rectangle<float> r, juce::Justification j)
        {
            g.setColour (juce::Colours::black.withAlpha (0.55f)); g.drawText (t, r.translated (0, -1), j);
            g.setColour (zfc::engrave); g.drawText (t, r, j);
        }

        void paintRealContent (juce::Graphics& g)
        {
            using namespace zfc;
            if (metalImg.isNull()) buildMetal();
            // rack: fondo oscuro, frente de metal con bisel
            g.fillAll (bg);
            auto front = juce::Rectangle<float> (6, 6, baseW - 12.0f, baseH - 12.0f);
            if (rackEars > 0)
            {
                for (int side = 0; side < 2; ++side)
                {
                    auto ear = juce::Rectangle<float> (side == 0 ? 2.0f : baseW - rackEars - 2.0f, 2, (float) rackEars, baseH - 4.0f);
                    g.setGradientFill (juce::ColourGradient (plate.brighter (0.25f), ear.getX(), 0, plate.darker (0.5f), ear.getRight(), 0, false));
                    g.fillRoundedRectangle (ear, 4.0f);
                    g.setColour (juce::Colours::black.withAlpha (0.7f)); g.drawRoundedRectangle (ear, 4.0f, 1.2f);
                    for (float fy : { 0.12f, 0.88f })   // ranuras de rack
                    {
                        auto slot = juce::Rectangle<float> (ear.getCentreX() - 6, ear.getY() + ear.getHeight() * fy - 13, 12, 26);
                        g.setColour (juce::Colours::black); g.fillRoundedRectangle (slot, 6.0f);
                        g.setColour (juce::Colours::white.withAlpha (0.12f)); g.drawRoundedRectangle (slot.translated (0, 1), 6.0f, 0.8f);
                    }
                    // manija
                    auto h = juce::Rectangle<float> (ear.getCentreX() - 9, ear.getY() + ear.getHeight() * 0.25f, 18, ear.getHeight() * 0.5f);
                    g.setColour (juce::Colours::black.withAlpha (0.6f)); g.fillRoundedRectangle (h.translated (2, 4), 9.0f);
                    g.setGradientFill (juce::ColourGradient (juce::Colour (0xffd8d2c4), h.getX(), 0, juce::Colour (0xff5a554c), h.getRight(), 0, false));
                    g.fillRoundedRectangle (h, 9.0f);
                    g.setColour (juce::Colours::white.withAlpha (0.35f)); g.drawLine (h.getX() + 5, h.getY() + 10, h.getX() + 5, h.getBottom() - 10, 1.5f);
                }
                front = front.reduced ((float) rackEars, 0);
            }
            g.saveState();
            juce::Path fp; fp.addRoundedRectangle (front, 8.0f);
            g.reduceClipRegion (fp);
            g.drawImageAt (metalImg, 0, 0);
            g.restoreState();
            g.setColour (juce::Colours::white.withAlpha (0.18f)); g.drawLine (front.getX() + 8, front.getY() + 1, front.getRight() - 8, front.getY() + 1, 1.2f);
            g.setColour (juce::Colours::black.withAlpha (0.7f)); g.drawRoundedRectangle (front, 8.0f, 1.5f);
            for (auto p : { front.getTopLeft() + juce::Point<float> (16, 16), front.getTopRight() + juce::Point<float> (-16, 16),
                            front.getBottomLeft() + juce::Point<float> (16, -16), front.getBottomRight() + juce::Point<float> (-16, -16) })
                screw (g, p, 6.0f, 0.6f + p.x * 0.01f);

            // secciones: bajorrelieve con borde serigrafiado
            for (auto& [r, title] : sectionRects)
            {
                auto rf = r.toFloat();
                g.setColour (juce::Colours::black.withAlpha (0.22f)); g.fillRoundedRectangle (rf, 6.0f);
                g.setColour (juce::Colours::black.withAlpha (0.55f)); g.drawLine (rf.getX() + 6, rf.getY() + 0.5f, rf.getRight() - 6, rf.getY() + 0.5f, 1.0f);
                g.setColour (juce::Colours::white.withAlpha (0.10f)); g.drawLine (rf.getX() + 6, rf.getBottom() - 0.5f, rf.getRight() - 6, rf.getBottom() - 0.5f, 1.0f);
                g.setColour (engrave.withAlpha (0.35f)); g.drawRoundedRectangle (rf.reduced (4), 4.0f, 0.8f);
                if (title.isNotEmpty())
                {
                    g.setFont (font (11.5f, true, 0.35f));
                    const float tw = juce::GlyphArrangement::getStringWidth (g.getCurrentFont(), title.toUpperCase()) + 18.0f;
                    auto tr = juce::Rectangle<float> (rf.getCentreX() - tw * 0.5f, rf.getY() - 1, tw, 14);
                    g.setColour (plate.darker (0.25f)); g.fillRect (tr.reduced (0, 3));
                    engraved (g, title.toUpperCase(), tr.translated (0, 3), juce::Justification::centred);
                }
            }
            // pie: marca grabada
            g.setFont (font (11.0f, true, 0.5f));
            engraved (g, "ZEROFIVE AUDIO", juce::Rectangle<float> (34.0f + rackEars, baseH - 26.0f, 240, 16), juce::Justification::centredLeft);
            g.setFont (font (10.0f, false, 0.2f));
            engraved (g, "v" JucePlugin_VersionString, juce::Rectangle<float> (baseW - 274.0f - rackEars, baseH - 26.0f, 240, 16), juce::Justification::centredRight);
        }

        virtual void paintContent (juce::Graphics& g)
        {
            using namespace zfc;
            if (realStyle) { paintRealContent (g); return; }
            g.setGradientFill (juce::ColourGradient (bg2, 0, 0, bg, 0, (float) baseH, false));
            g.fillRect (0, 0, baseW, baseH);
            if (grime) paintGrime (g);
            for (auto& [r, title] : sectionRects)
            {
                auto rf = r.toFloat();
                g.setColour (panel);
                g.fillRoundedRectangle (rf, 10.0f);
                g.setColour (line);
                g.drawRoundedRectangle (rf.reduced (0.5f), 10.0f, 1.0f);
                if (grime && grimeImg.isValid())
                {
                    g.saveState();
                    g.reduceClipRegion (r);
                    g.setOpacity (0.6f);
                    g.drawImageAt (grimeImg, 0, 0);
                    g.restoreState();
                }
                if (title.isNotEmpty())
                {
                    g.setFont (font (10.0f, true, 0.30f));
                    if (tagTitles)
                    {
                        const int tw = juce::roundToInt (juce::GlyphArrangement::getStringWidth (g.getCurrentFont(), title.toUpperCase())) + 22;
                        auto tag = juce::Rectangle<int> (r.getX() + 12, r.getY() + 8, tw, 18).toFloat();
                        g.setColour (accent); g.fillRoundedRectangle (tag, 3.0f);
                        g.setColour (onText);
                        g.drawText (title.toUpperCase(), tag, juce::Justification::centred);
                        g.setColour (text);
                    }
                    else
                    {
                        g.setColour (text);
                        g.drawText (title.toUpperCase(), r.reduced (14, 0).withHeight (26).withY (r.getY() + 4),
                                    juce::Justification::centredLeft);
                    }
                    g.setColour (line);
                    g.fillRect (r.getX() + 14, r.getY() + 28, r.getWidth() - 28, 1);
                }
            }
            // pie
            g.setColour (faint);
            g.setFont (font (9.5f, false, 0.25f));
            g.drawText ("ZEROFIVE AUDIO", juce::Rectangle<int> (18, baseH - 22, 200, 16), juce::Justification::centredLeft);
            g.drawText ("v" JucePlugin_VersionString, juce::Rectangle<int> (baseW - 218, baseH - 22, 200, 16), juce::Justification::centredRight);
        }

        // textura sucia (se genera una vez): polvo, pelusas, rayas finas y vineta
        juce::Image grimeImg;
        void paintGrime (juce::Graphics& g)
        {
            using namespace zfc;
            if (grimeImg.isNull())
            {
                grimeImg = juce::Image (juce::Image::ARGB, baseW, baseH, true);
                juce::Graphics gi (grimeImg);
                juce::Random r (5);
                for (int i = 0; i < baseW * baseH / 90; ++i)
                {
                    gi.setColour ((r.nextBool() ? text : juce::Colours::black).withAlpha (0.03f + 0.05f * r.nextFloat()));
                    const float x = r.nextFloat() * baseW, y = r.nextFloat() * baseH, s = 0.6f + r.nextFloat() * 1.6f;
                    gi.fillEllipse (x, y, s, s);
                }
                for (int i = 0; i < 40; ++i)
                {
                    gi.setColour (text.withAlpha (0.025f + 0.03f * r.nextFloat()));
                    const float x = r.nextFloat() * baseW, y = r.nextFloat() * baseH;
                    gi.drawLine (x, y, x + (r.nextFloat() - 0.5f) * 220.0f, y + (r.nextFloat() - 0.5f) * 40.0f, 0.6f);
                }
                gi.setGradientFill (juce::ColourGradient (juce::Colours::transparentBlack, baseW * 0.5f, baseH * 0.45f,
                                                          juce::Colours::black.withAlpha (0.55f), 0.0f, 0.0f, true));
                gi.fillAll();
            }
            g.drawImageAt (grimeImg, 0, 0);
        }

        int rackEars = 0;   // > 0: orejas de rack a los costados (estilo vintage)

        virtual void layoutContent()
        {
            auto r = juce::Rectangle<int> (0, 0, baseW, baseH);
            r.reduce (rackEars, 0);
            header.setBounds (r.removeFromTop (62));
            r.removeFromBottom (24);
            r.reduce (14, 12);
            if (tabs.size() > 1)
            {
                auto strip = r.removeFromTop (30);
                r.removeFromTop (10);
                const int tw = juce::jmin (180, strip.getWidth() / tabs.size());
                for (auto* t : tabs) t->setBounds (strip.removeFromLeft (tw).reduced (3, 0));
            }
            const auto& rows = pages[(size_t) juce::jlimit (0, (int) pages.size() - 1, page)];
            {
                juce::StringArray visibleIds;
                for (auto& row : rows) for (auto& sec : row) visibleIds.addArray (sec.ids);
                for (int i = 0; i < controls.size(); ++i) controls[i]->setVisible (visibleIds.contains (controlIds[i]));
            }
            if (display != nullptr && displayFrac > 0)
            {
                display->setBounds (r.removeFromTop (juce::roundToInt (r.getHeight() * displayFrac)));
                r.removeFromTop (10);
            }
            sectionRects.clear();
            const int nRows = (int) rows.size();
            if (nRows == 0) return;
            const int gap = 10;
            const int rowH = (r.getHeight() - gap * (nRows - 1)) / nRows;
            for (int ri = 0; ri < nRows; ++ri)
            {
                auto rr = r.removeFromTop (rowH); r.removeFromTop (gap);
                float total = 0; for (auto& s : rows[(size_t) ri]) total += s.weight;
                const int avail = rr.getWidth() - gap * ((int) rows[(size_t) ri].size() - 1);
                for (size_t si = 0; si < rows[(size_t) ri].size(); ++si)
                {
                    auto& sec = rows[(size_t) ri][si];
                    const int sw = si + 1 == rows[(size_t) ri].size() ? rr.getWidth()
                                 : juce::roundToInt (avail * sec.weight / total);
                    auto sr = rr.removeFromLeft (sw); rr.removeFromLeft (gap);
                    sectionRects.push_back ({ sr, sec.title });
                    auto inner = sr.reduced (10, 8);
                    if (sec.title.isNotEmpty()) inner.removeFromTop (26);
                    layoutSection (sec, inner);
                }
            }
        }

        void layoutSection (const Section& sec, juce::Rectangle<int> r)
        {
            // botones/selectores en una franja abajo; perillas arriba
            juce::Array<juce::Component*> knobs, small;
            for (auto& pid : sec.ids)
                if (auto* c = control (pid))
                    (dynamic_cast<Knob*> (c) != nullptr ? knobs : small).add (c);

            if (! small.isEmpty())
            {
                const bool onlySmall = knobs.isEmpty();
                bool hasSeg = false;
                for (auto* c : small) if (auto* sg = dynamic_cast<Segmented*> (c)) hasSeg |= sg->buttons.size() > 4;
                int stripH = onlySmall ? r.getHeight()
                           : (hasSeg ? juce::jmin (84, (int) (r.getHeight() * 0.42f)) : juce::jmin (54, r.getHeight() / 3));
                auto strip = r.removeFromBottom (stripH);
                if (! onlySmall) r.removeFromBottom (4);
                // toggles juntos en una fila; selectores ocupan mas
                float total = 0;
                for (auto* c : small) total += dynamic_cast<Toggle*> (c) ? 1.0f : 2.8f;
                if (onlySmall && small.size() == 1)
                {
                    small[0]->setBounds (strip.reduced (2, 3));   // un solo selector: usa todo el lugar
                }
                else if (onlySmall && (small.size() > 2 || strip.getWidth() < 220))
                {
                    // columna: uno debajo del otro
                    const int h = juce::jmin (58, strip.getHeight() / small.size());
                    for (auto* c : small) c->setBounds (strip.removeFromTop (h).reduced (2, 3));
                }
                else
                {
                    const int w0 = strip.getWidth();
                    for (auto* c : small)
                    {
                        const float wt = dynamic_cast<Toggle*> (c) ? 1.0f : 2.8f;
                        auto cell = strip.removeFromLeft (juce::roundToInt (w0 * wt / total)).reduced (3, 0);
                        if (dynamic_cast<Toggle*> (c) != nullptr) cell = cell.withTrimmedTop (juce::jmax (0, cell.getHeight() - 30));
                        c->setBounds (cell);
                    }
                }
            }
            if (knobs.isEmpty()) return;
            // grilla de perillas: una fila si entran, si no dos
            const int n = knobs.size();
            int cols = n, rowsK = 1;
            if (r.getWidth() / n < 70 && r.getHeight() > 170) { rowsK = 2; cols = (n + 1) / 2; }
            const int cw = r.getWidth() / cols, ch = r.getHeight() / rowsK;
            const int size = juce::jmin (cw, ch, 118);
            for (int i = 0; i < n; ++i)
            {
                const int cx = i % cols, cy = i / cols;
                const int inRow = cy == rowsK - 1 ? n - cy * cols : cols;
                const int offX = (cols - inRow) * cw / 2;
                auto cell = juce::Rectangle<int> (r.getX() + offX + cx * cw, r.getY() + cy * ch, cw, ch);
                knobs[i]->setBounds (cell.withSizeKeepingCentre (juce::jmin (cw, size + 10), juce::jmin (ch, size + 22)));
            }
        }
    };
}
