#include "PluginEditor.h"

OptoEditor::OptoEditor (OptoProcessor& p) : AudioProcessorEditor (&p), proc (p)
{
    for (auto* k : { &peak, &gain, &emph, &speed, &hpf, &tube, &mix })
        addAndMakeVisible (*k);
    addAndMakeVisible (vu);
    addAndMakeVisible (inBar);
    addAndMakeVisible (outBar);

    peak.label.setFont (juce::Font (juce::FontOptions (13.0f, juce::Font::bold)));
    gain.label.setFont (juce::Font (juce::FontOptions (13.0f, juce::Font::bold)));

    auto& s = proc.apvts;
    aPeak  = std::make_unique<SA> (s, "peak",  peak.slider);
    aGain  = std::make_unique<SA> (s, "gain",  gain.slider);
    aEmph  = std::make_unique<SA> (s, "emph",  emph.slider);
    aSpeed = std::make_unique<SA> (s, "speed", speed.slider);
    aHpf   = std::make_unique<SA> (s, "schpf", hpf.slider);
    aTube  = std::make_unique<SA> (s, "tube",  tube.slider);
    aMix   = std::make_unique<SA> (s, "mix",   mix.slider);

    limitBtn.setClickingTogglesState (true);
    addAndMakeVisible (limitBtn);
    aLimit = std::make_unique<BA> (s, "limit", limitBtn);
    limitBtn.onStateChange = [this] { limitBtn.setButtonText (limitBtn.getToggleState() ? "LIMIT" : "COMPRESS"); };
    limitBtn.setButtonText (limitBtn.getToggleState() ? "LIMIT" : "COMPRESS");

    // presets agrupados por categoria
    juce::String lastCat;
    for (int i = 0; i < numOptoPresets; ++i)
    {
        const juce::String cat (optoPresets[i].category);
        if (cat != lastCat) { presetBox.addSectionHeading (cat.toUpperCase()); lastCat = cat; }
        presetBox.addItem (optoPresets[i].name, i + 1);
    }
    presetBox.setTextWhenNothingSelected ("Elegir preset...");
    presetBox.onChange = [this]
    {
        const int idx = presetBox.getSelectedId() - 1;
        if (idx >= 0 && idx != proc.getCurrentProgram()) proc.setCurrentProgram (idx);
    };
    addAndMakeVisible (presetBox);

    prevBtn.onClick = [this] { proc.setCurrentProgram ((proc.getCurrentProgram() - 1 + numOptoPresets) % numOptoPresets); };
    nextBtn.onClick = [this] { proc.setCurrentProgram ((proc.getCurrentProgram() + 1) % numOptoPresets); };
    addAndMakeVisible (prevBtn);
    addAndMakeVisible (nextBtn);

    refreshPresetBox();
    setLookAndFeel (&look);   // despues de agregar los hijos, asi todos toman el estilo
    setSize (780, 450);
    startTimerHz (30);
}

OptoEditor::~OptoEditor() { setLookAndFeel (nullptr); }

void OptoEditor::refreshPresetBox()
{
    presetBox.setSelectedId (proc.getCurrentProgram() + 1, juce::dontSendNotification);
    lastPresetStamp = proc.presetChanged.load();
}

void OptoEditor::timerCallback()
{
    vu.setGR (proc.meterGR.load());
    inBar.setLevel (proc.meterIn.load());
    outBar.setLevel (proc.meterOut.load());
    if (proc.presetChanged.load() != lastPresetStamp) refreshPresetBox();
}

void OptoEditor::paint (juce::Graphics& g)
{
    using namespace colours111;
    g.fillAll (bg);

    // barra superior
    auto top = getLocalBounds().removeFromTop (56).toFloat();
    g.setColour (panel);
    g.fillRect (top);
    g.setColour (accent.withAlpha (0.5f));
    g.fillRect (top.removeFromBottom (1.5f));

    g.setColour (text);
    g.setFont (juce::Font (juce::FontOptions (30.0f, juce::Font::bold)));
    g.drawText ("OPTO", 20, 8, 120, 40, juce::Justification::centredLeft);
    g.setColour (textDim);
    g.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
    g.drawText ("COMPRESOR OPTICO  /  111", 112, 22, 200, 16, juce::Justification::centredLeft);

    // panel de controles finos
    auto bottom = getLocalBounds().removeFromBottom (150).reduced (14, 10).toFloat();
    g.setColour (panel);
    g.fillRoundedRectangle (bottom, 10.0f);

    // tornillos decorativos
    g.setColour (panelHi);
    for (auto pt : { juce::Point<float> (10, 66), juce::Point<float> ((float) getWidth() - 10, 66) })
        g.fillEllipse (pt.x - 4, pt.y - 4, 8, 8);
}

void OptoEditor::resized()
{
    auto r = getLocalBounds();

    auto top = r.removeFromTop (56).reduced (14, 12);
    nextBtn.setBounds (top.removeFromRight (32));
    top.removeFromRight (6);
    presetBox.setBounds (top.removeFromRight (260));
    top.removeFromRight (6);
    prevBtn.setBounds (top.removeFromRight (32));

    auto bottom = r.removeFromBottom (150).reduced (24, 18);
    const int w = bottom.getWidth() / 5;
    for (auto* k : { &emph, &speed, &hpf, &tube, &mix })
        k->setBounds (bottom.removeFromLeft (w).reduced (8, 0));

    auto mid = r.reduced (14, 12);
    auto bars = mid.removeFromRight (56);
    inBar.setBounds (bars.removeFromLeft (24).reduced (0, 6));
    bars.removeFromLeft (8);
    outBar.setBounds (bars.removeFromLeft (24).reduced (0, 6));

    vu.setBounds (mid.removeFromLeft (310));
    mid.removeFromLeft (10);

    auto btnRow = mid.removeFromBottom (34);
    limitBtn.setBounds (btnRow.withSizeKeepingCentre (130, 30));

    const int kw = mid.getWidth() / 2;
    peak.setBounds (mid.removeFromLeft (kw).reduced (6, 0));
    gain.setBounds (mid.reduced (6, 0));
}
