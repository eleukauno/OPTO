#include "Processor.h"
#include "Editor.h"

using namespace zf;

Layout LoudMeterProcessor::layout()
{
    Layout l;
    juce::StringArray tn; for (auto& t : lm::targets()) tn.add (t.name);
    l.add (pChoice ("target", "Target", tn, 0));
    l.add (pFloat ("custom", "Custom Target", { -36.0f, -4.0f, 0.1f }, -14.0f, "LUFS", 1));
    l.add (pFloat ("ceiling", "True Peak Ceiling", { -6.0f, 0.0f, 0.1f }, -1.0f, "dBTP", 1));
    l.add (pChoice ("mode", "Channels", { "Stereo", "Mid", "Side", "Left", "Right" }, 0));
    l.add (pChoice ("measure", "Measure", { "Siempre", "Solo con Play" }, 0));
    l.add (pBool ("autoReset", "Reset al dar Play", true));
    l.add (pBool ("pause", "Pause", false));
    l.add (pChoice ("view", "History", { "10 s", "30 s", "1 min", "3 min", "10 min", "Todo" }, 2));
    l.add (pChoice ("range", "Graph Range", { "12 LU", "24 LU", "48 LU" }, 1));
    l.add (pChoice ("unit", "Units", { "LUFS", "LU (vs target)" }, 0));
    l.add (pChoice ("theme", "Color", { "Cian", "Verde", "Ambar", "Rojo", "Blanco" }, 0));
    return l;
}

LoudMeterProcessor::LoudMeterProcessor()
    : ProcessorBase (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true).withOutput ("Output", juce::AudioChannelSet::stereo(), true), layout(), "LoudMeter")
{
    uiScale = 0.8f;
    pMode = apvts.getRawParameterValue ("mode"); pMeasure = apvts.getRawParameterValue ("measure"); pAutoReset = apvts.getRawParameterValue ("autoReset");
    pPause = apvts.getRawParameterValue ("pause"); pCeil = apvts.getRawParameterValue ("ceiling"); pTarget = apvts.getRawParameterValue ("target"); pCustom = apvts.getRawParameterValue ("custom");
    factory = {
        { "Streaming", "Spotify / YouTube -14", { { "target", 0 } } },
        { "Streaming", "Apple Music -16", { { "target", 1 } } },
        { "Streaming", "Amazon -14 / -2 dBTP", { { "target", 4 }, { "ceiling", -2 } } },
        { "Master", "Trap / Club -7", { { "target", 7 }, { "ceiling", -0.3f }, { "range", 1 } } },
        { "Master", "Mezcla (antes del master) -18", { { "target", 12 }, { "custom", -18 }, { "ceiling", -6 } } },
        { "Broadcast", "EBU R128 -23", { { "target", 8 }, { "range", 2 } } },
        { "Broadcast", "ATSC A/85 -24", { { "target", 9 }, { "ceiling", -2 } } },
        { "Voz", "Podcast -16", { { "target", 10 } } },
        { "Analisis", "Solo Mid (centro)", { { "mode", 1 } } },
        { "Analisis", "Solo Side (laterales)", { { "mode", 2 } } },
    };
    currentName = "Spotify / YouTube -14";
}

void LoudMeterProcessor::prepareToPlay (double s, int)
{
    fs = s;
    meter.prepare (fs);
}

float LoudMeterProcessor::targetLufs() const { const int t = (int) std::lround (pTarget->load()); return t == 12 ? pCustom->load() : lm::targets()[(size_t) juce::jlimit (0, 12, t)].lufs; }
float LoudMeterProcessor::targetTp() const { return pCeil->load(); }
juce::String LoudMeterProcessor::targetName() const { return lm::targets()[(size_t) juce::jlimit (0, 12, (int) std::lround (pTarget->load()))].name; }

void LoudMeterProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals nd;
    const int n = buffer.getNumSamples();
    host.update (getPlayHead(), n, fs);
    hostPlaying = host.playing;
    const int mode = (int) std::lround (pMode->load());
    if (mode != lastMode) { if (lastMode >= 0) meter.reset(); lastMode = mode; }
    if (host.playing && ! wasPlaying && pAutoReset->load() > 0.5f) meter.reset();
    wasPlaying = host.playing;
    if (resetRequest.exchange (false)) meter.reset();
    const bool measure = pPause->load() < 0.5f && (pMeasure->load() < 0.5f || host.playing);
    if (measure && buffer.getNumChannels() > 0)
        meter.process (buffer.getReadPointer (0), buffer.getNumChannels() > 1 ? buffer.getReadPointer (1) : nullptr, n, mode, pCeil->load());
    // el audio pasa sin tocar
}

juce::File LoudMeterProcessor::exportReport (juce::Component* snap)
{
    auto dir = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("zerofive").getChildFile ("LOUDMETER Reports");
    dir.createDirectory();
    const auto stamp = juce::Time::getCurrentTime().formatted ("%Y-%m-%d %H%M%S");
    auto f = dir.getChildFile ("Loudness " + stamp + ".txt");
    auto fmt = [] (float v, const char* u) { return v < -150 ? juce::String ("--") : juce::String (v, 1) + " " + u; };
    auto& m = meter;
    const float I = m.integrated.load(), tp = m.tpMax.load();
    juce::String r;
    r << "ZF - LOUDMETER  |  reporte " << stamp << "\n";
    r << "Duracion medida: " << juce::String (m.seconds.load(), 1) << " s   Canales: " << apvts.getParameter ("mode")->getCurrentValueAsText() << "\n\n";
    r << "Integrado (I):        " << fmt (I, "LUFS") << "\n";
    r << "Rango (LRA):          " << juce::String (m.lra.load(), 1) << " LU  (" << fmt (m.lraLow, "") << " a " << fmt (m.lraHigh, "") << ")\n";
    r << "Max momentaneo:       " << fmt (m.maxMomentary.load(), "LUFS") << "\n";
    r << "Max short-term:       " << fmt (m.maxShort.load(), "LUFS") << "\n";
    r << "True peak max:        " << fmt (tp, "dBTP") << "   (pasadas del techo " << juce::String (pCeil->load(), 1) << " dBTP: " << m.overCount.load() << ")\n";
    r << "Sample peak max:      " << fmt (m.samplePeak.load(), "dBFS") << "\n";
    r << "PLR (pico - integrado): " << (I > -150 && tp > -150 ? juce::String (tp - I, 1) + " LU" : juce::String ("--")) << "\n\n";
    r << "Objetivo: " << targetName() << "  " << juce::String (targetLufs(), 1) << " LUFS / " << juce::String (targetTp(), 1) << " dBTP\n";
    if (I > -150) r << "Diferencia con el objetivo: " << juce::String (I - targetLufs(), 1) << " LU\n";
    r << "\nQue haria cada plataforma con este tema:\n";
    for (int i = 0; i < 12; ++i)
    {
        const auto& t = lm::targets()[(size_t) i];
        const double g = lm::Loudness::platformGain (I, tp, t.lufs, t.tp, t.raises);
        r << "  " << juce::String (t.name).paddedRight (' ', 20) << juce::String (t.lufs, 0) << " LUFS  ->  "
          << (std::abs (g) < 0.05 ? juce::String ("sin cambio") : (g < 0 ? "baja " + juce::String (-g, 1) + " dB" : "sube " + juce::String (g, 1) + " dB"));
        if (tp > t.tp) r << "   (pico por encima de " << juce::String (t.tp, 1) << " dBTP)";
        r << "\n";
    }
    r << "\nHistoria (cada 1 s): segundo, momentaneo, short-term, true peak\n";
    const int hc = juce::jmin (m.historyCount.load(), lm::Loudness::historyLen);
    const int start = m.historyCount.load() - hc;
    for (int k = 0; k < hc; k += 10)
    {
        const int idx = (start + k) % lm::Loudness::historyLen;
        r << juce::String ((start + k) / 10.0, 1) << ", " << juce::String (m.histM[idx], 1) << ", " << juce::String (m.histS[idx], 1) << ", " << juce::String (m.histTP[idx], 1) << "\n";
    }
    f.replaceWithText (r);
    if (snap != nullptr)
    {
        auto im = snap->createComponentSnapshot (snap->getLocalBounds(), true, 1.0f);
        juce::FileOutputStream os (f.withFileExtension ("png"));
        if (os.openedOk()) juce::PNGImageFormat().writeImageToStream (im, os);
    }
    return f;
}

juce::AudioProcessorEditor* LoudMeterProcessor::createEditor() { return new LoudMeterEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new LoudMeterProcessor(); }
