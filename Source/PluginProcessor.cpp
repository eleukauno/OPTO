#include "PluginProcessor.h"
#include "PluginEditor.h"

using APVTS = juce::AudioProcessorValueTreeState;

OptoProcessor::OptoProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "OPTO", createLayout())
{
    pPeak  = apvts.getRawParameterValue ("peak");
    pGain  = apvts.getRawParameterValue ("gain");
    pLimit = apvts.getRawParameterValue ("limit");
    pEmph  = apvts.getRawParameterValue ("emph");
    pSpeed = apvts.getRawParameterValue ("speed");
    pHpf   = apvts.getRawParameterValue ("schpf");
    pTube  = apvts.getRawParameterValue ("tube");
    pMix   = apvts.getRawParameterValue ("mix");
    pMode    = apvts.getRawParameterValue ("mode");
    pAttack  = apvts.getRawParameterValue ("attack");
    pRelease = apvts.getRawParameterValue ("release");
    pSmooth  = apvts.getRawParameterValue ("smooth");
    pOs      = apvts.getRawParameterValue ("os");
}

APVTS::ParameterLayout OptoProcessor::createLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;
    auto pct = [] (float v, int) { return juce::String (juce::roundToInt (v)); };

    p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "peak", 1 }, "Peak Reduction",
        juce::NormalisableRange<float> (0.f, 100.f, 0.1f), 40.f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction (pct)));

    p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "gain", 1 }, "Gain",
        juce::NormalisableRange<float> (-12.f, 24.f, 0.1f), 3.f,
        juce::AudioParameterFloatAttributes().withLabel ("dB")
            .withStringFromValueFunction ([] (float v, int) { return juce::String (v, 1) + " dB"; })));

    p.push_back (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "limit", 1 }, "Limit", false));

    p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "emph", 1 }, "Emphasis",
        juce::NormalisableRange<float> (0.f, 100.f, 0.1f), 0.f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction (pct)));

    p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "speed", 1 }, "Velocidad",
        juce::NormalisableRange<float> (0.f, 100.f, 0.1f), 50.f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int)
        {
            if (std::abs (v - 50.f) < 2.f) return juce::String ("Clasico");
            return v < 50.f ? "Rapida " + juce::String (juce::roundToInt ((50.f - v) * 2.f))
                            : "Lenta "  + juce::String (juce::roundToInt ((v - 50.f) * 2.f));
        })));

    p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "schpf", 1 }, "SC HPF",
        juce::NormalisableRange<float> (20.f, 400.f, 1.f, 0.5f), 20.f,
        juce::AudioParameterFloatAttributes().withLabel ("Hz")
            .withStringFromValueFunction ([] (float v, int) { return v <= 21.f ? juce::String ("OFF") : juce::String (juce::roundToInt (v)) + " Hz"; })));

    p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "tube", 1 }, "Tubo",
        juce::NormalisableRange<float> (0.f, 100.f, 0.1f), 20.f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction (pct)));

    p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "mix", 1 }, "Mix",
        juce::NormalisableRange<float> (0.f, 100.f, 0.1f), 100.f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return juce::String (juce::roundToInt (v)) + " %"; })));

    // ---- v2: modo, tiempos, suavizado y oversampling (IDs nuevos: los proyectos viejos abren igual)
    p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "mode", 2 }, "Mode",
        juce::StringArray { "PURE", "CLASSIC", "FAST" }, 1));
    auto rel = [] (float v, int) { return v == 50.f ? juce::String ("x1.0") : "x" + juce::String (std::pow (2.0f, (v - 50.f) / 25.f), 2); };
    p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "attack", 2 }, "Attack",
        juce::NormalisableRange<float> (0.f, 100.f, 0.1f), 50.f, juce::AudioParameterFloatAttributes().withStringFromValueFunction (rel)));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "release", 2 }, "Release",
        juce::NormalisableRange<float> (0.f, 100.f, 0.1f), 50.f, juce::AudioParameterFloatAttributes().withStringFromValueFunction (rel)));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "smooth", 2 }, "Smooth",
        juce::NormalisableRange<float> (0.f, 100.f, 0.1f), 0.f, juce::AudioParameterFloatAttributes().withStringFromValueFunction (pct)));
    p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "os", 2 }, "Oversampling",
        juce::StringArray { "OFF", "2x", "4x" }, 1));

    return { p.begin(), p.end() };
}

bool OptoProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto out = l.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo()) return false;
    return out == l.getMainInputChannelSet();
}

void OptoProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    baseRate = sampleRate;
    maxBlock = juce::jmax (16, samplesPerBlock);
    os2.reset(); os2.initProcessing ((size_t) maxBlock);
    os4.reset(); os4.initProcessing ((size_t) maxBlock);
    osIndex = -1;
    selectOversampling ((int) pOs->load());

    for (int c = 0; c < 2; ++c) { scHpf[c].reset(); scEmph[c].reset(); dc[c].prepare (osRate); }
    lastHpf = lastEmph = -1.0f;
    updateFilters();

    detEnv = 0.0f; grState = 0.0f; memory = 0.0f;

    gainSm.reset (sampleRate, 0.05);  gainSm.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (pGain->load()));
    mixSm.reset (sampleRate, 0.05);   mixSm.setCurrentAndTargetValue (pMix->load() * 0.01f);
    threshSm.reset (sampleRate, 0.05); threshSm.setCurrentAndTargetValue (6.0f - pPeak->load() * 0.48f);
}

void OptoProcessor::selectOversampling (int index)
{
    index = juce::jlimit (0, 2, index);
    if (index == osIndex) return;
    osIndex = index;
    osRate = baseRate * (index == 0 ? 1.0 : index == 1 ? 2.0 : 4.0);
    os2.reset(); os4.reset();
    setLatencySamples (index == 0 ? 0 : juce::roundToInt ((index == 1 ? os2 : os4).getLatencyInSamples()));
    for (int c = 0; c < 2; ++c) { scHpf[c].reset(); scEmph[c].reset(); dc[c].prepare (osRate); }
    lastHpf = lastEmph = -1.0f;
}

void OptoProcessor::updateFilters()
{
    const float hpf = pHpf->load(), emph = pEmph->load();
    if (hpf != lastHpf)
    {
        for (auto& f : scHpf) { if (hpf <= 21.f) f.setPassthrough(); else f.setHighPass (osRate, hpf); }
        lastHpf = hpf;
    }
    if (emph != lastEmph)
    {
        // Enfasis: el detector "escucha" mas los agudos -> controla eses y platillos
        for (auto& f : scEmph) { if (emph < 0.5f) f.setPassthrough(); else f.setHighShelf (osRate, 3500.0, emph * 0.14); }
        lastEmph = emph;
    }
}

void OptoProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int numCh = juce::jmin (2, getTotalNumInputChannels());
    const int n = buffer.getNumSamples();
    for (int c = numCh; c < getTotalNumOutputChannels(); ++c) buffer.clear (c, 0, n);
    if (numCh == 0 || n == 0) return;
    if (n > maxBlock) prepareToPlay (baseRate, n);

    selectOversampling ((int) pOs->load());
    updateFilters();
    const int factor = osIndex == 0 ? 1 : osIndex == 1 ? 2 : 4;

    // medidor de entrada
    float inPk = 0.0f;
    for (int c = 0; c < numCh; ++c) inPk = juce::jmax (inPk, buffer.getMagnitude (c, 0, n));

    gainSm.setTargetValue (juce::Decibels::decibelsToGain (pGain->load()));
    mixSm.setTargetValue (pMix->load() * 0.01f);
    threshSm.setTargetValue (6.0f - pPeak->load() * 0.48f);  // 0 -> +6 dBFS (nada), 100 -> -42 dBFS

    const bool limit = pLimit->load() > 0.5f;
    const int mode = (int) pMode->load();              // 0 PURE, 1 CLASSIC, 2 FAST
    const float smooth = pSmooth->load() * 0.01f;
    const float ratio = limit ? 12.0f : (mode == 2 ? 4.0f : 3.0f);
    const float slope = 1.0f - 1.0f / ratio;
    // la celda optica es muy suave; SMOOTH abre todavia mas la rodilla
    const float knee = (limit ? 6.0f : 10.0f) + smooth * 12.0f + (mode == 0 ? 4.0f : 0.0f);
    // PURE: sin valvula (limpio); FAST: un poco mas de color
    const float tubeAmt = pTube->load() * 0.01f * (mode == 0 ? 0.0f : mode == 2 ? 1.15f : 1.0f);

    const float speedMul = std::pow (2.0f, (pSpeed->load() - 50.0f) / 25.0f);   // 0.25x .. 4x
    const float atkMul = std::pow (2.0f, (pAttack->load() - 50.0f) / 25.0f) * (mode == 2 ? 0.3f : mode == 0 ? 1.4f : 1.0f);
    const float relMul = std::pow (2.0f, (pRelease->load() - 50.0f) / 25.0f) * (mode == 2 ? 0.4f : mode == 0 ? 1.3f : 1.0f);
    const float memAmt = mode == 2 ? 0.35f : 1.0f;      // FAST casi no tiene "memoria"
    const float dt = (float) (1.0 / osRate);
    const float atkTau = juce::jmax (0.0002f, 0.010f * speedMul * atkMul);
    const float atkCoef = std::exp (-dt / atkTau);
    const float detAtk = dsp111::coefFromMs (0.4 + smooth * 4.0, osRate);
    const float detRel = dsp111::coefFromMs (25.0 + smooth * 120.0, osRate);
    const float memUp = dt / 2.5f, memDown = dt / 5.0f;

    juce::dsp::AudioBlock<float> block (buffer.getArrayOfWritePointers(), (size_t) numCh, (size_t) n);
    juce::dsp::AudioBlock<float> up = block;
    if (osIndex == 1) up = os2.processSamplesUp (block);
    if (osIndex == 2) up = os4.processSamplesUp (block);
    const int un = (int) up.getNumSamples();

    float* L = up.getChannelPointer (0);
    float* R = numCh > 1 ? up.getChannelPointer (1) : nullptr;

    float maxGR = 0.0f;

    for (int i = 0; i < un; ++i)
    {
        // los suavizados avanzan a la tasa original
        float gain = 1.0f, mix = 1.0f, thr = 0.0f;
        if (i % factor == 0) { gain = gainSm.getNextValue(); mix = mixSm.getNextValue(); thr = threshSm.getNextValue(); }
        else              { gain = gainSm.getCurrentValue(); mix = mixSm.getCurrentValue(); thr = threshSm.getCurrentValue(); }

        const float xl = L[i];
        const float xr = R ? R[i] : xl;

        // ---- detector (estereo enlazado) ----
        const float sl = std::abs (scHpf[0].process (scEmph[0].process (xl)));
        const float sr = R ? std::abs (scHpf[1].process (scEmph[1].process (xr))) : sl;
        const float sc = juce::jmax (sl, sr);
        detEnv = sc > detEnv ? sc + detAtk * (detEnv - sc) : sc + detRel * (detEnv - sc);

        const float lvl = 20.0f * std::log10 (detEnv + 1.0e-9f);
        const float over = lvl - thr;
        float target;
        if (over <= -knee * 0.5f)      target = 0.0f;
        else if (over < knee * 0.5f)   { const float k = over + knee * 0.5f; target = slope * k * k / (2.0f * knee); }
        else                           target = slope * over;

        // ---- celda optica: ataque ~10 ms, release en dos etapas segun cuanto comprimio ----
        if (target > grState)
            grState = target + atkCoef * (grState - target);
        else
        {
            const float relTau = (0.06f + memory * memory * 1.6f * memAmt) * speedMul * relMul;
            grState = target + std::exp (-dt / relTau) * (grState - target);
        }

        if (grState > 1.0f) memory += (1.0f - memory) * memUp * juce::jmin (1.0f, grState * 0.1f);
        else                memory -= memory * memDown;

        maxGR = juce::jmax (maxGR, grState);

        const float g = std::pow (10.0f, -grState * 0.05f) * gain;

        // ---- etapa de valvula + paralelo ----
        float yl = dc[0].process (dsp111::tube (xl * g, tubeAmt));
        L[i] = xl + (yl - xl) * mix;
        if (R)
        {
            float yr = dc[1].process (dsp111::tube (xr * g, tubeAmt));
            R[i] = xr + (yr - xr) * mix;
        }
    }

    if (osIndex == 1) os2.processSamplesDown (block);
    if (osIndex == 2) os4.processSamplesDown (block);

    float outPk = 0.0f;
    for (int c = 0; c < numCh; ++c) outPk = juce::jmax (outPk, buffer.getMagnitude (c, 0, n));

    meterGR.store (maxGR);
    meterIn.store (inPk);
    meterOut.store (outPk);
}

void OptoProcessor::setCurrentProgram (int index)
{
    if (index < 0 || index >= numOptoPresets) return;
    currentPreset = index;
    const auto& pr = optoPresets[index];

    auto set = [this] (const char* id, float v)
    {
        if (auto* prm = apvts.getParameter (id))
            prm->setValueNotifyingHost (prm->convertTo0to1 (v));
    };
    set ("peak", pr.peak);   set ("gain", pr.gain);   set ("limit", pr.limit ? 1.f : 0.f);
    set ("emph", pr.emph);   set ("speed", pr.speed); set ("schpf", pr.scHpf);
    set ("tube", pr.tube);   set ("mix", pr.mix);
    // los presets viejos no tocaban estos: vuelven al sonido clasico
    set ("mode", 1.f); set ("attack", 50.f); set ("release", 50.f); set ("smooth", 0.f);
    presetChanged.fetch_add (1);
}

const juce::String OptoProcessor::getProgramName (int index)
{
    if (index < 0 || index >= numOptoPresets) return {};
    return juce::String (optoPresets[index].category) + " - " + optoPresets[index].name;
}

void OptoProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = apvts.copyState();
    state.setProperty ("preset", currentPreset, nullptr);
    state.setProperty ("uiScale", uiScale, nullptr);
    state.setProperty ("skin", invertedSkin ? 1 : 0, nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, dest);
}

void OptoProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto vt = juce::ValueTree::fromXml (*xml);
            currentPreset = juce::jlimit (0, numOptoPresets - 1, (int) vt.getProperty ("preset", 0));
            uiScale = juce::jlimit (0.6f, 2.0f, (float) vt.getProperty ("uiScale", 1.0f));
            invertedSkin = (int) vt.getProperty ("skin", 0) != 0;
            apvts.replaceState (vt);
            presetChanged.fetch_add (1);
        }
}

juce::AudioProcessorEditor* OptoProcessor::createEditor() { return new OptoEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new OptoProcessor(); }
