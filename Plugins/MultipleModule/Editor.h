#pragma once
#include "ZFEditor.h"
#include "Processor.h"

// Pantalla: la cadena de modulos en orden, con un selector debajo de cada slot
class ChainDisplay : public juce::Component
{
public:
    explicit ChainDisplay (MultipleModuleProcessor& p) : proc (p)
    {
        for (auto* sid : { "slot1", "slot2", "slot3", "slot4" })
        {
            auto* ch = dynamic_cast<juce::AudioParameterChoice*> (p.apvts.getParameter (sid));
            auto* c = slots.add (new zf::Choice (p.apvts, *ch));
            c->label.setText ("", juce::dontSendNotification);
            addAndMakeVisible (c);
        }
    }

    void push()
    {
        gg = juce::jmax (proc.grGate.load(), gg * 0.85f);
        gc = juce::jmax (proc.grComp.load(), gc * 0.85f);
        repaint();
    }

    void resized() override
    {
        layoutBlocks();
        for (int i = 0; i < 4; ++i)
            slots[i]->setBounds (blocks[i + 1].withTop (blocks[i + 1].getBottom() + 6).withHeight (44).toNearestInt());
    }

    void paint (juce::Graphics& g) override
    {
        using namespace zfc;
        auto r = getLocalBounds().toFloat();
        g.setColour (panel); g.fillRoundedRectangle (r, 10.0f);
        g.setColour (line); g.drawRoundedRectangle (r.reduced (0.5f), 10.0f, 1.0f);
        layoutBlocks();

        juce::String names[6] { "PRE" };
        bool active[6] { true };
        juce::String sub[6];
        sub[0] = "+" + juce::String (proc.val ("preGain"), 1) + " dB";
        for (int i = 0; i < 4; ++i)
        {
            const int m = proc.idx (juce::String ("slot") + juce::String (i + 1));
            names[i + 1] = MultipleModuleProcessor::moduleNames[m];
            const char* onIds[4] = { "gOn", "cOn", "eOn", "sOn" };
            active[i + 1] = proc.on (onIds[m]);
            if (m == 0) sub[i + 1] = "-" + juce::String (gg, 1) + " dB";
            if (m == 1) sub[i + 1] = "-" + juce::String (gc, 1) + " dB";
            if (m == 2) sub[i + 1] = "4 BANDAS";
            if (m == 3) sub[i + 1] = proc.apvts.getParameter ("sType")->getCurrentValueAsText();
        }
        names[5] = "OUT"; active[5] = true;
        sub[5] = juce::String (proc.val ("output"), 1) + " dB";

        for (int i = 0; i < 6; ++i)
        {
            auto b = blocks[i];
            if (i < 5)
            {
                const float y = b.getCentreY();
                g.setColour (lineHi);
                g.drawArrow (juce::Line<float> (b.getRight() + 2, y, blocks[i + 1].getX() - 2, y), 1.5f, 7.0f, 7.0f);
            }
            g.setColour (active[i] ? accent : bg);
            g.fillRoundedRectangle (b, 8.0f);
            g.setColour (active[i] ? accent.brighter (0.3f) : line);
            g.drawRoundedRectangle (b, 8.0f, 1.2f);
            g.setColour (active[i] ? onText : faint);
            g.setFont (font (15.0f, true, 0.18f));
            g.drawText (names[i], b.withTrimmedBottom (b.getHeight() * 0.35f), juce::Justification::centredBottom);
            g.setFont (mono (11.0f));
            g.setColour (active[i] ? onText.withAlpha (0.8f) : faint);
            g.drawText (active[i] ? sub[i] : juce::String ("OFF"), b.withTrimmedTop (b.getHeight() * 0.62f), juce::Justification::centredTop);
        }
        g.setColour (dim); g.setFont (font (9.0f, true, 0.3f));
        g.drawText ("ORDEN DE LOS MODULOS", r.reduced (16, 10).removeFromTop (14), juce::Justification::centredLeft);
    }

private:
    MultipleModuleProcessor& proc;
    juce::OwnedArray<zf::Choice> slots;
    juce::Rectangle<float> blocks[6];
    float gg = 0, gc = 0;

    void layoutBlocks()
    {
        auto r = getLocalBounds().toFloat().reduced (18, 30);
        r.removeFromBottom (44);
        const float gap = 26.0f, w = (r.getWidth() - gap * 5) / 6.0f;
        for (int i = 0; i < 6; ++i)
            blocks[i] = juce::Rectangle<float> (r.getX() + i * (w + gap), r.getY(), w, juce::jmin (r.getHeight(), 70.0f));
    }
};

class MultipleModuleEditor : public zf::EditorBase
{
public:
    explicit MultipleModuleEditor (MultipleModuleProcessor& p)
        : EditorBase (p, "MULTIPLEMODULE", "channel strip",
            {
                { { "Pre", { "preGain", "preHpf", "preIron", "prePhase" }, 1.4f },
                  { "Gate", { "gThr", "gRange", "gRel", "gOn" }, 1.4f },
                  { "Comp", { "cThr", "cRatio", "cAtk", "cRel", "cMakeup", "cMix", "cStyle", "cOn" }, 2.9f } },
                { { "EQ", { "eLowG", "eLowF", "eLmG", "eLmF", "eHmG", "eHmF", "eHighG", "eHighF", "eOn" }, 3.0f, { "eLowG", "eLmG", "eHmG", "eHighG" } },
                  { "Sat", { "sDrive", "sMix", "sType", "sOn" }, 1.4f },
                  { "Out", { "width", "output", "os" }, 1.3f, { "output" } } }
            }, 1280, 880, 0.22f),
          proc (p), display (p)
    {
        setDisplay (&display);
        for (auto* m : { &mIn, &mOut }) content.addAndMakeVisible (m);
    }

    void tick() override
    {
        display.push();
        mIn.push (proc.mIn.take());
        mOut.push (proc.mOut.take());
        auto dimIf = [this] (std::initializer_list<const char*> ids, bool a)
        { for (auto* id : ids) if (auto* c = control (id)) c->setAlpha (a ? 1.0f : 0.45f); };
        dimIf ({ "gThr", "gRange", "gRel" }, proc.on ("gOn"));
        dimIf ({ "cThr", "cRatio", "cAtk", "cRel", "cMakeup", "cMix", "cStyle" }, proc.on ("cOn"));
        dimIf ({ "eLowG", "eLowF", "eLmG", "eLmF", "eHmG", "eHmF", "eHighG", "eHighF" }, proc.on ("eOn"));
        dimIf ({ "sDrive", "sMix", "sType" }, proc.on ("sOn"));
    }

    void layoutContent() override
    {
        EditorBase::layoutContent();
        auto d = display.getBounds();
        auto m = d.removeFromRight (70);
        display.setBounds (d.withTrimmedRight (8));
        mIn.setBounds (m.removeFromLeft (35).reduced (2, 6));
        mOut.setBounds (m.reduced (2, 6));
    }

private:
    MultipleModuleProcessor& proc;
    ChainDisplay display;
    zf::Meter mIn { "IN" }, mOut { "OUT" };
};
