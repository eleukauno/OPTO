#include "PluginEditor.h"

OptoEditor::OptoEditor (OptoProcessor& p) : AudioProcessorEditor (&p), proc (p)
{
    optoui::cur = proc.invertedSkin ? &optoui::dark : &optoui::light;
    content.owner = this;
    addAndMakeVisible (content);

    auto& s = proc.apvts;
    auto bind = [&] (OptoKnob& k, const char* id) { content.addAndMakeVisible (k); attachments.add (new SA (s, id, k.slider)); };
    bind (peak, "peak"); bind (gain, "gain");
    bind (attack, "attack"); bind (release, "release"); bind (smooth, "smooth"); bind (presence, "emph"); bind (mix, "mix");
    bind (tube, "tube"); bind (hpf, "schpf"); bind (speed, "speed");

    auto choiceSel = [this] (OptoSelector& sel, const char* id)
    {
        auto* prm = proc.apvts.getParameter (id);
        sel.get = [prm] { return juce::roundToInt (prm->convertFrom0to1 (prm->getValue())); };
        sel.set = [prm] (int i) { prm->beginChangeGesture(); prm->setValueNotifyingHost (prm->convertTo0to1 ((float) i)); prm->endChangeGesture(); };
        content.addAndMakeVisible (sel);
    };
    choiceSel (mode, "mode");
    choiceSel (osSel, "os");
    choiceSel (limitSel, "limit");
    skinSel.get = [this] { return proc.invertedSkin ? 1 : 0; };
    skinSel.set = [this] (int i) { proc.invertedSkin = i == 1; applySkin(); };
    content.addAndMakeVisible (skinSel);
    content.addAndMakeVisible (vu);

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
    content.addAndMakeVisible (presetBox);
    prevBtn.onClick = [this] { proc.setCurrentProgram ((proc.getCurrentProgram() - 1 + numOptoPresets) % numOptoPresets); };
    nextBtn.onClick = [this] { proc.setCurrentProgram ((proc.getCurrentProgram() + 1) % numOptoPresets); };
    content.addAndMakeVisible (prevBtn);
    content.addAndMakeVisible (nextBtn);

    refreshPresetBox();
    setLookAndFeel (&look);
    applySkin();

    // ventana escalable: se arrastra la esquina, mantiene la proporcion (60 % a 200 %)
    const float startScale = juce::jlimit (0.6f, 2.0f, proc.uiScale);
    setResizable (true, true);
    setResizeLimits (juce::roundToInt (baseW * 0.6f), juce::roundToInt (baseH * 0.6f), baseW * 2, baseH * 2);
    if (auto* c = getConstrainer()) c->setFixedAspectRatio ((double) baseW / baseH);
    proc.uiScale = startScale;
    setSize (juce::roundToInt (baseW * startScale), juce::roundToInt (baseH * startScale));
    startTimerHz (30);
}

OptoEditor::~OptoEditor() { setLookAndFeel (nullptr); }

void OptoEditor::applySkin()
{
    optoui::cur = proc.invertedSkin ? &optoui::dark : &optoui::light;
    look.refresh();
    for (auto* k : { &peak, &gain, &attack, &release, &smooth, &presence, &mix, &tube, &hpf, &speed })
    {
        k->slider.setColour (juce::Slider::textBoxTextColourId, optoui::cur->ink);
        k->slider.sendLookAndFeelChange();
        k->repaint();
    }
    presetBox.sendLookAndFeelChange();
    for (auto* b : { &prevBtn, &nextBtn })
    {
        b->setColour (juce::TextButton::buttonColourId, optoui::cur->panel2);
        b->setColour (juce::TextButton::textColourOffId, optoui::cur->ink);
    }
    texture = {};
    repaint(); content.repaint();
}

void OptoEditor::refreshPresetBox()
{
    presetBox.setSelectedId (proc.getCurrentProgram() + 1, juce::dontSendNotification);
    lastPresetStamp = proc.presetChanged.load();
}

void OptoEditor::timerCallback()
{
    vu.setValues (proc.meterGR.load(), proc.meterOut.load());
    if (proc.presetChanged.load() != lastPresetStamp) refreshPresetBox();
    for (auto* s : { &mode, &osSel, &limitSel }) s->poke();
}

// textura de panel gastado (rayas, manchas, polvo) generada una vez por piel
void OptoEditor::buildTexture()
{
    using namespace optoui;
    texture = juce::Image (juce::Image::ARGB, baseW, baseH, true);
    juce::Graphics t (texture);
    juce::Random r (5);
    const bool isLight = cur == &light;
    const auto dirt = isLight ? juce::Colour (0xff5a4f40) : juce::Colours::white;
    for (int i = 0; i < 90; ++i)   // manchas suaves
    {
        const float x = r.nextFloat() * baseW, y = r.nextFloat() * baseH, s = 30 + r.nextFloat() * 160;
        t.setGradientFill (juce::ColourGradient (dirt.withAlpha (0.05f * r.nextFloat()), x, y, dirt.withAlpha (0.0f), x + s, y, true));
        t.fillEllipse (x - s, y - s, s * 2, s * 2);
    }
    for (int i = 0; i < 700; ++i)   // rayitas
    {
        const float x = r.nextFloat() * baseW, y = r.nextFloat() * baseH, l = 4 + r.nextFloat() * 40, a = (r.nextFloat() - 0.5f) * 0.6f;
        t.setColour (dirt.withAlpha (0.04f + 0.08f * r.nextFloat()));
        t.drawLine (x, y, x + std::cos (a) * l, y + std::sin (a) * l, 0.6f);
    }
    for (int i = 0; i < 5000; ++i)  // polvo
    {
        t.setColour (dirt.withAlpha (0.05f + 0.12f * r.nextFloat()));
        t.fillRect (r.nextFloat() * baseW, r.nextFloat() * baseH, 1.0f, 1.0f);
    }
    // bordes gastados
    t.setGradientFill (juce::ColourGradient (juce::Colours::transparentBlack, baseW * 0.5f, baseH * 0.5f, juce::Colours::black.withAlpha (isLight ? 0.18f : 0.5f), 0, 0, true));
    t.fillAll();
}

void OptoEditor::paint (juce::Graphics& g) { g.fillAll (juce::Colours::black); }

void OptoEditor::paintPanel (juce::Graphics& g)
{
    using namespace optoui;
    auto r = juce::Rectangle<float> (0, 0, (float) baseW, (float) baseH);
    g.setGradientFill (juce::ColourGradient (cur->panel, 0, 0, cur->panel2, 0, (float) baseH, false));
    g.fillRect (r);
    if (texture.isNull()) buildTexture();
    g.drawImageAt (texture, 0, 0);
    // bisel
    g.setColour (juce::Colours::white.withAlpha (cur == &light ? 0.5f : 0.08f)); g.drawLine (6, 3, baseW - 6.0f, 3, 1.5f);
    g.setColour (juce::Colours::black.withAlpha (0.5f)); g.drawRect (r, 2.0f);
    // tornillos
    for (auto p : { juce::Point<float> (22, 22), juce::Point<float> (baseW - 22.0f, 22), juce::Point<float> (22, baseH - 22.0f), juce::Point<float> (baseW - 22.0f, baseH - 22.0f) })
    {
        g.setColour (juce::Colours::black.withAlpha (0.35f)); g.fillEllipse (p.x - 7, p.y - 6, 15, 15);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xffd9d9d9), p.x - 4, p.y - 5, juce::Colour (0xff6a6a6a), p.x + 5, p.y + 6, true));
        g.fillEllipse (p.x - 7, p.y - 7, 14, 14);
        g.setColour (juce::Colour (0xff333333)); g.drawLine (p.x - 5, p.y + 2, p.x + 5, p.y - 2, 1.6f);
    }
    // marca
    g.setColour (cur->ink);
    g.setFont (font (16.0f, true, 0.5f)); g.drawText ("HUSTLE", juce::Rectangle<float> (48, 24, 300, 20), juce::Justification::centredLeft);
    g.setFont (font (48.0f, true, 0.12f)); g.drawText ("OPTO", juce::Rectangle<float> (46, 40, 300, 54), juce::Justification::centredLeft);
    g.setColour (cur->inkDim);
    g.setFont (font (13.0f, true, 0.35f)); g.drawText ("OPTICAL LEVELING AMPLIFIER", juce::Rectangle<float> (48, 92, 400, 18), juce::Justification::centredLeft);
    // linea divisoria y rotulos de seccion
    g.setColour (cur->ink.withAlpha (0.35f));
    g.drawHorizontalLine (468, 40, baseW - 40.0f);
    g.drawVerticalLine (722, 488, baseH - 40.0f);
    g.setColour (cur->inkDim); g.setFont (font (12.0f, true, 0.3f));
    g.drawText ("COLOR / SIDECHAIN", juce::Rectangle<float> (740, 480, 260, 16), juce::Justification::centred);
}

void OptoEditor::resized()
{
    const float s = (float) getWidth() / (float) baseW;
    proc.uiScale = s;
    content.setBounds (0, 0, baseW, baseH);
    content.setTransform (juce::AffineTransform::scale (s));
    layout();
}

void OptoEditor::layout()
{
    // cabecera: presets y piel
    nextBtn.setBounds (baseW - 76, 40, 34, 32);
    presetBox.setBounds (baseW - 76 - 6 - 280, 40, 280, 32);
    prevBtn.setBounds (presetBox.getX() - 40, 40, 34, 32);
    skinSel.setBounds (baseW - 76 - 6 - 280 - 40, 80, 320 + 34, 30);

    // fila principal: PEAK | VU | GAIN
    peak.setBounds (40, 128, 250, 296);
    vu.setBounds (300, 128, 440, 266);
    gain.setBounds (baseW - 290, 128, 250, 296);
    mode.setBounds (360, 402, 320, 58);
    limitSel.setBounds (60, 430, 210, 30);

    // fila de abajo: ATTACK RELEASE SMOOTH PRESENCE MIX | TUBE SC HPF SPEED + OVERSAMPLING
    const int y = 488, h = 150, w = 132;
    int x = 46;
    for (auto* k : { &attack, &release, &smooth, &presence, &mix }) { k->setBounds (x, y, w, h); x += w + 4; }
    x = 740;
    for (auto* k : { &tube, &hpf, &speed }) { k->setBounds (x, y + 14, 92, 96); x += 92; }
    osSel.setBounds (746, 600, 264, 58);
}
