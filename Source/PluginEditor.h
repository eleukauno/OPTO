#pragma once
#include "PluginProcessor.h"

// VU de reduccion de ganancia con aguja (balistica tipo VU, ~300 ms)
class GRMeter : public juce::Component
{
public:
    void setGR (float db)
    {
        // balistica: sube y baja con la misma inercia, como un VU real
        needle += (db - needle) * 0.28f;
        peakHold = juce::jmax (peakHold * 0.985f, db);
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        using namespace colours111;
        auto b = getLocalBounds().toFloat().reduced (2.0f);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff1e1a27), b.getCentreX(), b.getY(),
                                                 juce::Colour (0xff0f0d14), b.getCentreX(), b.getBottom(), false));
        g.fillRoundedRectangle (b, 10.0f);
        g.setColour (accent.withAlpha (0.35f));
        g.drawRoundedRectangle (b, 10.0f, 1.2f);

        const float cx = b.getCentreX();
        const float cy = b.getBottom() - 30.0f;
        const float rad = juce::jmin (b.getWidth() * 0.47f, b.getHeight() - 52.0f);
        // angulo: 0 dB a la derecha (+a1), -20 dB a la izquierda (-a1)
        const float a1 = juce::MathConstants<float>::pi * 0.29f;

        // escala
        const float marks[] = { 0, 1, 2, 3, 5, 7, 10, 15, 20 };
        g.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
        for (float m : marks)
        {
            const float t = std::sqrt (m / 20.0f);   // escala expandida cerca de 0 dB
            const float aa = juce::jmap (t, a1, -a1);
            const float sx = std::sin (aa), sy = -std::cos (aa);
            const float r1 = rad * 0.86f, r2 = rad * 0.97f;
            g.setColour (m >= 10 ? warn.withAlpha (0.9f) : text.withAlpha (0.8f));
            g.drawLine (cx + sx * r1, cy + sy * r1, cx + sx * r2, cy + sy * r2, 1.5f);
            g.drawText (m == 0 ? "0" : "-" + juce::String ((int) m),
                        juce::Rectangle<float> (cx + sx * rad * 0.74f - 14, cy + sy * rad * 0.74f - 7, 28, 14),
                        juce::Justification::centred);
        }

        // aguja
        const float t = std::sqrt (juce::jlimit (0.0f, 1.0f, needle / 20.0f));
        const float aa = juce::jmap (t, a1, -a1);
        g.setColour (accentHi);
        g.drawLine (cx, cy, cx + std::sin (aa) * rad * 0.98f, cy - std::cos (aa) * rad * 0.98f, 2.2f);
        g.setColour (accent);
        g.fillEllipse (cx - 6, cy - 6, 12, 12);

        g.setColour (textDim);
        g.setFont (juce::Font (juce::FontOptions (12.0f, juce::Font::bold)));
        g.drawText ("GAIN REDUCTION", b.removeFromBottom (18).translated (0, -2), juce::Justification::centred);
        g.setColour (text);
        g.drawText (juce::String (needle, 1) + " dB  |  max " + juce::String (peakHold, 1),
                    juce::Rectangle<float> (b.getX(), b.getY() + 6, b.getWidth(), 16), juce::Justification::centred);
    }

private:
    float needle = 0.0f, peakHold = 0.0f;
};

// Barrita vertical de nivel
class LevelBar : public juce::Component
{
public:
    explicit LevelBar (juce::String n) : name (std::move (n)) {}
    void setLevel (float lin)
    {
        const float db = juce::Decibels::gainToDecibels (lin, -60.0f);
        level = db > level ? db : level - 1.5f;
        repaint();
    }
    void paint (juce::Graphics& g) override
    {
        using namespace colours111;
        auto b = getLocalBounds().toFloat();
        auto txt = b.removeFromBottom (16);
        g.setColour (panelHi);
        g.fillRoundedRectangle (b, 3.0f);
        const float t = juce::jlimit (0.0f, 1.0f, (level + 60.0f) / 60.0f);
        auto f = b.withTop (b.getBottom() - b.getHeight() * t);
        g.setColour (level > -1.0f ? warn : accent);
        g.fillRoundedRectangle (f, 3.0f);
        g.setColour (textDim);
        g.setFont (juce::Font (juce::FontOptions (10.0f, juce::Font::bold)));
        g.drawText (name, txt, juce::Justification::centred);
    }
private:
    juce::String name;
    float level = -60.0f;
};

class OptoEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit OptoEditor (OptoProcessor&);
    ~OptoEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void timerCallback() override;

private:
    void refreshPresetBox();

    OptoProcessor& proc;
    Look111 look;

    juce::ComboBox presetBox;
    juce::TextButton prevBtn { "<" }, nextBtn { ">" };
    juce::TextButton limitBtn { "LIMIT" };

    Knob111 peak { "Peak Reduction" }, gain { "Gain" };
    Knob111 emph { "Emphasis" }, speed { "Velocidad", true }, hpf { "SC HPF" }, tube { "Tubo" }, mix { "Mix" };

    GRMeter vu;
    LevelBar inBar { "IN" }, outBar { "OUT" };

    using SA = juce::AudioProcessorValueTreeState::SliderAttachment;
    using BA = juce::AudioProcessorValueTreeState::ButtonAttachment;
    std::unique_ptr<SA> aPeak, aGain, aEmph, aSpeed, aHpf, aTube, aMix;
    std::unique_ptr<BA> aLimit;

    int lastPresetStamp = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (OptoEditor)
};
