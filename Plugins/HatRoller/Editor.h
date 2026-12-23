#pragma once
#include "ZFEditor.h"
#include "Processor.h"

// pantalla: mapa MIDI de rolls (teclado con zonas), carga de muestra propia y actividad
class HatRollerDisplay : public juce::Component, public juce::FileDragAndDropTarget
{
public:
    explicit HatRollerDisplay (HatRollerProcessor& p) : proc (p)
    {
        addAndMakeVisible (load); addAndMakeVisible (clear);
        load.onClick = [this]
        {
            chooser = std::make_unique<juce::FileChooser> ("Cargar hi-hat", juce::File(), "*.wav;*.aif;*.aiff;*.flac;*.mp3");
            chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                                  [this] (const juce::FileChooser& fc) { if (fc.getResult().existsAsFile()) proc.loadUserSample (fc.getResult()); repaint(); });
        };
        clear.onClick = [this] { proc.clearUserSample(); repaint(); };
    }
    bool isInterestedInFileDrag (const juce::StringArray& f) override { return f.size() > 0; }
    void filesDropped (const juce::StringArray& f, int, int) override { proc.loadUserSample (juce::File (f[0])); repaint(); }

    void resized() override
    {
        auto r = getLocalBounds().reduced (14);
        auto top = r.removeFromTop (30);
        clear.setBounds (top.removeFromRight (90)); top.removeFromRight (8);
        load.setBounds (top.removeFromRight (170));
    }

    void paint (juce::Graphics& g) override
    {
        using namespace zfc;
        auto r = getLocalBounds().toFloat();
        g.setColour (panel); g.fillRoundedRectangle (r, 10);
        g.setColour (line); g.drawRoundedRectangle (r.reduced (0.5f), 10, 1);
        auto in = r.reduced (14);
        auto top = in.removeFromTop (30);
        g.setColour (text); g.setFont (font (15.0f, true));
        const auto nm = proc.userSampleName();
        g.drawText (nm.isEmpty() ? juce::String ("SONIDO: KIT INTERNO  (arrastra un .wav aca para usar tu hat)") : "SONIDO: " + nm.toUpperCase(),
                    top.withTrimmedRight (280), juce::Justification::centredLeft);
        in.removeFromTop (8);
        // teclado C1..C5 con zonas
        const int lo = 36, hi = 84;
        int whites = 0; for (int k = lo; k <= hi; ++k) if (! juce::MidiMessage::isMidiNoteBlack (k)) ++whites;
        auto labels = in.removeFromBottom (36);
        auto kb = in;
        const float ww = kb.getWidth() / whites;
        auto zoneCol = [] (int k) { return k < 48 ? juce::Colour (0xff6fd3ff) : (k < 60 ? juce::Colour (0xffffc04d) : juce::Colour (0xffff6b8a)); };
        const int hits = proc.hitCounter.load();
        const bool flash = hits != lastHits; lastHits = hits;
        int wi = 0;
        for (int k = lo; k <= hi; ++k)
            if (! juce::MidiMessage::isMidiNoteBlack (k))
            {
                auto key = juce::Rectangle<float> (kb.getX() + wi * ww, kb.getY(), ww - 1, kb.getHeight());
                g.setColour (text.withAlpha (0.92f)); g.fillRoundedRectangle (key, 2);
                g.setColour (zoneCol (k).withAlpha (0.85f)); g.fillRect (key.removeFromBottom (8));
                ++wi;
            }
        wi = 0;
        for (int k = lo; k <= hi; ++k)
        {
            if (! juce::MidiMessage::isMidiNoteBlack (k)) { ++wi; continue; }
            auto key = juce::Rectangle<float> (kb.getX() + wi * ww - ww * 0.32f, kb.getY(), ww * 0.64f, kb.getHeight() * 0.6f);
            g.setColour (bg); g.fillRoundedRectangle (key, 2);
        }
        // etiquetas de zona
        auto zone = [&] (int a, int b, const juce::String& t, juce::Colour c)
        {
            int wa = 0, wb = 0; for (int k = lo; k < a; ++k) if (! juce::MidiMessage::isMidiNoteBlack (k)) ++wa;
            for (int k = lo; k <= b; ++k) if (! juce::MidiMessage::isMidiNoteBlack (k)) ++wb;
            auto z = juce::Rectangle<float> (kb.getX() + wa * ww, labels.getY() + 4, (wb - wa) * ww - 4, labels.getHeight() - 4);
            g.setColour (c.withAlpha (0.18f)); g.fillRoundedRectangle (z, 5);
            g.setColour (c); g.setFont (font (13.0f, true)); g.drawFittedText (t, z.toNearestInt(), juce::Justification::centred, 2);
        };
        zone (36, 47, "C1-B1  GOLPE SIMPLE x 12 ALTURAS", zoneCol (36));
        zone (48, 59, "C2-B2  ROLLS: 1/8 ... 1/64T, ACELERA, FRENA, RANDOM", zoneCol (48));
        zone (60, 84, "C3-C5  ROLLS AFINADOS (MAIN RATE)  -  TOCA MELODIAS DE ROLLS", zoneCol (60));
        // actividad
        if (flash || proc.activeKeys.load() > 0)
        {
            g.setColour (accent.withAlpha (0.8f));
            g.fillEllipse (top.getRight() - 300, top.getCentreY() - 6, 12, 12);
        }
    }
private:
    HatRollerProcessor& proc;
    juce::TextButton load { "CARGAR HAT (WAV)" }, clear { "KIT" };
    std::unique_ptr<juce::FileChooser> chooser;
    int lastHits = 0;
};

class HatRollerEditor : public zf::EditorBase
{
public:
    explicit HatRollerEditor (HatRollerProcessor& p)
        : EditorBase (p, "HATROLLER", "trap hi-hat rolls by midi",
            {
                { { "Sound", { "kit", "tune", "decay", "tone", "openDec" }, 4.6f, {}, "accent" },
                  { "Roll", { "mainRate", "pitchRamp", "rampBeats", "velRamp" }, 3.6f, { "pitchRamp", "velRamp" } } },
                { { "Variation", { "pitchRand", "velRand", "timeRand", "accent", "accEvery", "swing", "prob" }, 6.0f, {}, "black" } },
                { { "Space", { "pan", "panMode", "sync", "bendRange" }, 3.4f },
                  { "Color", { "drive", "crush", "hpf", "volume" }, 3.4f, { "volume" }, "accent" } }
            }, 1340, 940, 0.30f),
          display (p)
    {
        setDisplay (&display);
    }
    void tick() override { display.repaint(); }
private:
    HatRollerDisplay display;
};
