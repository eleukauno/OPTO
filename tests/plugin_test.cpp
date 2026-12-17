// Test interno de OPTO: procesa senales sinteticas con cada preset y chequea que todo este sano.
#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"
#include <cstdio>

static void makeDrumHits (juce::AudioBuffer<float>& b, double fs, float peakDb)
{
    b.clear();
    const float amp = juce::Decibels::decibelsToGain (peakDb);
    juce::Random rnd (1);
    for (int s = 0; s < b.getNumSamples(); ++s)
    {
        const double t = std::fmod (s / fs, 0.5);          // un golpe cada 500 ms
        const float env = (float) std::exp (-t * 18.0);
        const float body = (float) std::sin (2 * juce::MathConstants<double>::pi * 60.0 * t * (1.0 + 2.0 * std::exp (-t * 40)));
        const float noise = (rnd.nextFloat() * 2 - 1) * (float) std::exp (-t * 60.0) * 0.4f;
        const float v = amp * env * (body * 0.85f + noise);
        b.setSample (0, s, v);
        b.setSample (1, s, v * 0.95f);
    }
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    const double fs = 48000.0;
    const int block = 512;
    const int len = (int) (fs * 4);

    OptoProcessor p;
    p.setPlayConfigDetails (2, 2, fs, block);
    p.prepareToPlay (fs, block);
    std::printf ("Latencia: %d muestras\n", p.getLatencySamples());

    bool ok = true;
    juce::AudioBuffer<float> src (2, len), buf (2, len);
    makeDrumHits (src, fs, -6.0f);
    const float inRms = src.getRMSLevel (0, 0, len);

    for (int pr = 0; pr < p.getNumPrograms(); ++pr)
    {
        p.setCurrentProgram (pr);
        p.prepareToPlay (fs, block);
        buf.makeCopyOf (src);
        float maxGR = 0;
        juce::MidiBuffer m;
        for (int pos = 0; pos < len; pos += block)
        {
            const int n = juce::jmin (block, len - pos);
            juce::AudioBuffer<float> sub (buf.getArrayOfWritePointers(), 2, pos, n);
            p.processBlock (sub, m);
            maxGR = juce::jmax (maxGR, p.meterGR.load());
        }
        bool finite = true;
        for (int c = 0; c < 2; ++c)
            for (int s = 0; s < len; ++s)
                if (! std::isfinite (buf.getSample (c, s))) finite = false;
        const float outRms = buf.getRMSLevel (0, len / 2, len / 2);
        const float outPk = buf.getMagnitude (0, len / 2, len / 2);
        std::printf ("%-40s GRmax %5.1f dB | pico out %6.1f dBFS | RMS in %6.1f -> out %6.1f %s\n",
                     p.getProgramName (pr).toRawUTF8(), maxGR,
                     juce::Decibels::gainToDecibels (outPk), juce::Decibels::gainToDecibels (inRms),
                     juce::Decibels::gainToDecibels (outRms), finite ? "" : "  <-- NaN!");
        if (! finite || outPk > 4.0f) ok = false;
    }

    // la reduccion debe crecer con Peak Reduction
    float prev = -1;
    for (float pk : { 0.f, 25.f, 50.f, 75.f, 100.f })
    {
        p.setCurrentProgram (0);
        p.apvts.getParameter ("peak")->setValueNotifyingHost (p.apvts.getParameter ("peak")->convertTo0to1 (pk));
        p.prepareToPlay (fs, block);
        buf.makeCopyOf (src);
        float g = 0; juce::MidiBuffer m;
        for (int pos = 0; pos < len; pos += block)
        {
            juce::AudioBuffer<float> sub (buf.getArrayOfWritePointers(), 2, pos, juce::jmin (block, len - pos));
            p.processBlock (sub, m);
            g = juce::jmax (g, p.meterGR.load());
        }
        std::printf ("Peak %3.0f -> GR %5.1f dB\n", pk, g);
        if (g + 0.01f < prev) ok = false;
        prev = g;
    }

    // captura de la interfaz
    if (argc > 1)
    {
        p.setCurrentProgram (15);
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
        for (int i = 0; i < 20; ++i) { p.meterGR.store (7.5f); p.meterIn.store (0.5f); p.meterOut.store (0.7f);
                                       dynamic_cast<OptoEditor*> (ed.get())->timerCallback(); }
        const char* names[6] = { "", "_invertido", "_azul", "_bordo", "_naranja", "_jade" };
        for (int skin = 0; skin < 6; ++skin)
        {
            if (skin >= 1)
            {
                p.skin = skin;
                ed.reset (p.createEditor());
                for (int i = 0; i < 20; ++i) dynamic_cast<OptoEditor*> (ed.get())->timerCallback();
            }
            auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
            juce::File f (juce::String (argv[1]).replace (".png", juce::String (names[skin]) + ".png"));
            f.deleteFile();
            juce::FileOutputStream os (f);
            juce::PNGImageFormat().writeImageToStream (img, os);
            std::printf ("UI guardada en %s\n", f.getFullPathName().toRawUTF8());
        }
    }

    std::printf (ok ? "TODO OK\n" : "FALLO\n");
    return ok ? 0 : 1;
}
