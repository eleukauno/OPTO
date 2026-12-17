#pragma once
#include "ZFEditor.h"
#include "Processor.h"

// pantalla: teclado con las notas del ultimo acorde
class ChordDisplay : public juce::Component
{
public:
    explicit ChordDisplay (ChordMachineProcessor& p) : proc (p) {}
    void paint (juce::Graphics& g) override
    {
        using namespace zfc;
        auto r = getLocalBounds().toFloat();
        g.setColour (panel); g.fillRoundedRectangle (r, 10);
        g.setColour (line); g.drawRoundedRectangle (r.reduced (0.5f), 10, 1);
        auto kb = r.reduced (16, 14);
        const int lo = 24, hi = 96;
        int whites = 0; for (int k = lo; k <= hi; ++k) if (! juce::MidiMessage::isMidiNoteBlack (k)) ++whites;
        const float ww = kb.getWidth() / whites;
        bool lit[128] {};
        for (int i = 0; i < proc.lastCount.load(); ++i) { const int nn = proc.lastNotes[i].load(); if (nn >= 0 && nn < 128) lit[nn] = true; }
        int wi = 0;
        for (int k = lo; k <= hi; ++k)
            if (! juce::MidiMessage::isMidiNoteBlack (k))
            {
                auto key = juce::Rectangle<float> (kb.getX() + wi * ww, kb.getY(), ww - 1, kb.getHeight());
                g.setColour (lit[k] ? accent : text.withAlpha (0.9f)); g.fillRoundedRectangle (key, 2);
                ++wi;
            }
        wi = 0;
        for (int k = lo; k <= hi; ++k)
        {
            if (! juce::MidiMessage::isMidiNoteBlack (k)) { ++wi; continue; }
            auto key = juce::Rectangle<float> (kb.getX() + wi * ww - ww * 0.32f, kb.getY(), ww * 0.64f, kb.getHeight() * 0.6f);
            g.setColour (lit[k] ? accent.darker (0.2f) : bg); g.fillRoundedRectangle (key, 2);
        }
    }
private:
    ChordMachineProcessor& proc;
};

class ChordMachineEditor : public zf::EditorBase
{
public:
    explicit ChordMachineEditor (ChordMachineProcessor& p)
        : EditorBase (p, "CHORDMACHINE", "one finger chords",
            {
                { { "Harmony", { "mode", "type", "key", "scale", "ext" }, 4.6f },
                  { "Voicing", { "voicing", "inv", "oct", "bassNote" }, 3.4f } },
                { { "Feel", { "strum", "sDir", "human" }, 2.6f, {}, "accent" },
                  { "Sound", { "sound", "tone", "release", "reverb", "volume" }, 4.0f, { "volume" }, "accent" } }
            }, 1340, 800, 0.22f),
          display (p)
    {
        setDisplay (&display);
    }
    void tick() override { display.repaint(); }
private:
    ChordDisplay display;
};
