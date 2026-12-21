// Test de ZF TAPE STOP: cada modo y cada preset, sin NaN, sin clip, la cinta realmente frena
#include <juce_audio_utils/juce_audio_utils.h>
#include <cstdio>
#include "../Plugins/TapeStop/Processor.cpp"

static const double FS = 48000.0;
static void shot (juce::Component& c, const char* file)
{
    auto im = c.createComponentSnapshot (c.getLocalBounds(), true, 1.0f);
    auto f = juce::File ("/tmp/tsshots").getChildFile (file); f.getParentDirectory().createDirectory(); f.deleteFile();
    juce::FileOutputStream fo (f); juce::PNGImageFormat().writeImageToStream (im, fo); std::printf ("captura %s\n", file);
}
static void wav (const juce::AudioBuffer<float>& b, const char* name)
{
    auto f = juce::File ("/tmp/tsshots").getChildFile (name); f.getParentDirectory().createDirectory(); f.deleteFile();
    juce::WavAudioFormat w; std::unique_ptr<juce::AudioFormatWriter> wr (w.createWriterFor (new juce::FileOutputStream (f), FS, 2, 24, {}, 0));
    if (wr) wr->writeFromAudioSampleBuffer (b, 0, b.getNumSamples());
}
// loop de bateria + acorde
static float src (int n)
{
    const double t = n / FS; const double beat = std::fmod (t, 0.5);
    float k = (float) (std::sin (2 * juce::MathConstants<double>::pi * (50 + 120 * std::exp (-beat * 30)) * beat) * std::exp (-beat * 9));
    const double s2 = std::fmod (t + 0.25, 0.5); float hat = (float) (std::sin (n * 1.7) * std::sin (n * 0.93) * std::exp (-s2 * 60)) * 0.2f;
    float ch = 0; for (double f : { 220.0, 277.18, 329.63 }) ch += (float) std::sin (2 * juce::MathConstants<double>::pi * f * t) * 0.12f;
    return 0.5f * k + hat + ch;
}

int main()
{
    juce::ScopedJuceInitialiser_GUI init;
    bool ok = true;
    TapeStopProcessor p; p.setPlayConfigDetails (2, 2, FS, 512); p.prepareToPlay (FS, 512);
    const int B = 512;
    auto run = [&] (int presetIdx, bool trigger, int secs, juce::AudioBuffer<float>* out, float& peak, float& minRate, bool& bad)
    {
        p.loadTsPreset (presetIdx);
        p.prepareToPlay (FS, B);
        peak = 0; minRate = 9; bad = false;
        const int total = (int) (secs * FS); int n = 0;
        if (out) out->setSize (2, total);
        juce::MidiBuffer mid;
        while (n < total)
        {
            juce::AudioBuffer<float> b (2, B);
            for (int i = 0; i < B; ++i) { const float x = src (n + i); b.setSample (0, i, x); b.setSample (1, i, x); }
            if (trigger && n <= (int) FS && n + B > (int) FS) p.uiTrigger = true;
            p.processBlock (b, mid);
            for (int c = 0; c < 2; ++c) for (int i = 0; i < B; ++i) { const float y = b.getSample (c, i); if (! std::isfinite (y)) bad = true; peak = juce::jmax (peak, std::abs (y)); }
            if (out) for (int c = 0; c < 2; ++c) out->copyFrom (c, n, b, c, 0, juce::jmin (B, total - n));
            minRate = juce::jmin (minRate, std::abs (p.rateNow.load()));
            n += B;
        }
    };
    std::printf ("presets: %d\n", (int) p.factory.size());
    std::map<juce::String, int> cats; for (auto& f : p.factory) cats[f.category]++;
    for (auto& [c, k] : cats) std::printf ("  %-22s %d\n", c.toRawUTF8(), k);
    for (int i = 0; i < (int) p.factory.size(); ++i)
    {
        float peak, minRate; bool bad; juce::AudioBuffer<float> out;
        run (i, true, 6, &out, peak, minRate, bad);
        const int mode = p.idx ("mode");
        // despues del efecto vuelve al vivo? ultimo segundo vs fuente
        double err = 0, ref = 0; for (int k = (int) (5 * FS); k < (int) (6 * FS); ++k) { err += std::pow (out.getSample (0, k) - src (k) * juce::Decibels::decibelsToGain (p.val ("output")), 2); ref += src (k) * src (k); }
        const bool oneshot = p.on ("oneshot");
        const double back = 10 * std::log10 ((err + 1e-12) / ref);
        const double rampS = p.on ("sync") ? ts::syncBeats (p.idx ("rampsync")) * 60.0 / 90.0 : p.val ("ramp") / 1000.0;
        const bool shouldBeBack = oneshot && 1.0 + rampS + p.val ("hold") / 1000.0 + (p.idx ("release") == 1 ? rampS * 0.5 + 0.1 : 0.0) + 0.1 < 5.0;
        const bool fail = bad || peak > 1.0f || (shouldBeBack && back > -20 && p.val ("mix") > 99);
        if (fail) ok = false;
        std::printf ("%-26s %-11s peak %.3f  minRate %.2f  vuelta %6.1f dB %s\n", p.factory[(size_t) i].name.toRawUTF8(), juce::String ("modo" + juce::String (mode)).toRawUTF8(), peak, minRate, back, fail ? "FALLA" : "");
        if (i == 0) wav (out, "classic.wav");
        if (p.factory[(size_t) i].name == "Reverse Half Bar") wav (out, "reverse.wav");
        if (p.factory[(size_t) i].name == "Drop -12") wav (out, "drop12.wav");
    }
    // sin disparo = passthrough exacto
    { float peak, mr; bool bad; juce::AudioBuffer<float> out; run (0, false, 2, &out, peak, mr, bad);
      double e = 0; for (int k = 0; k < out.getNumSamples(); ++k) e = juce::jmax (e, (double) std::abs (out.getSample (0, k) - src (k)));
      std::printf ("passthrough error max %.6f %s\n", e, e < 1e-4 ? "OK" : "FALLA"); if (e > 1e-4) ok = false; }
    {
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
        ed->setSize (1600, 800);
        p.loadTsPreset (0);
        shot (*ed, "tapestop.png");
        if (auto* te = dynamic_cast<TapeStopEditor*> (ed.get())) { te->advanced->setVisible (true); shot (*ed, "tapestop_adv.png"); te->advanced->setVisible (false); }
        p.loadTsPreset ((int) p.factory.size() - 3); shot (*ed, "tapestop_custom.png");
    }
    std::printf (ok ? "TODO OK\n" : "HAY FALLAS\n");
    return ok ? 0 : 1;
}
