// Test de ZF VELVET: cada preset con acordes y melodia, sin NaN, sin clip, con sonido, CPU y capturas
#include <juce_audio_utils/juce_audio_utils.h>
#include <cstdio>
#include <chrono>
#include "../Plugins/Velvet/Processor.cpp"

static const double FS = 48000.0;
static void shot (juce::Component& c, const char* file)
{
    auto im = c.createComponentSnapshot (c.getLocalBounds(), true, 1.0f);
    auto f = juce::File ("/tmp/vvshots").getChildFile (file); f.getParentDirectory().createDirectory(); f.deleteFile();
    juce::FileOutputStream fo (f); juce::PNGImageFormat().writeImageToStream (im, fo); std::printf ("captura %s\n", file);
}
static void wav (const juce::AudioBuffer<float>& b, const juce::String& name)
{
    auto f = juce::File ("/tmp/vvshots/wav").getChildFile (name + ".wav"); f.getParentDirectory().createDirectory(); f.deleteFile();
    juce::WavAudioFormat w; std::unique_ptr<juce::AudioFormatWriter> wr (w.createWriterFor (new juce::FileOutputStream (f), FS, 2, 24, {}, 0));
    if (wr) wr->writeFromAudioSampleBuffer (b, 0, b.getNumSamples());
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    bool ok = true;
    VelvetProcessor p; p.setPlayConfigDetails (0, 2, FS, 512); p.setNonRealtime (true);
    p.bank.buildAllNow();
    p.prepareToPlay (FS, 512);
    const bool saveWav = juce::SystemStats::getEnvironmentVariable ("VV_WAV", "").isNotEmpty();
    const juce::String only = juce::SystemStats::getEnvironmentVariable ("VV_ONLY", "");
    std::printf ("presets: %d\n", (int) p.factory.size());
    std::map<juce::String, int> cats; for (auto& f : p.factory) cats[f.category]++;
    for (auto& [c, k] : cats) std::printf ("  %-18s %d\n", c.toRawUTF8(), k);
    juce::String levels; std::vector<double> stList;
    double worstMs = 0; float worstPk = 0; int quiet = 0;
    std::map<juce::String, std::vector<float>> centroids;
    for (int i = 0; i < (int) p.factory.size(); ++i)
    {
        if (only.isNotEmpty() && ! p.factory[(size_t) i].name.containsIgnoreCase (only)) continue;
        p.loadPreset (i);
        p.prepareToPlay (FS, 512);
        const bool mono = p.idx ("mode") != 0;
        const bool bass = p.factory[(size_t) i].category == "Deep Bass";
        // 6 s: acorde (o linea en mono) + mod wheel a mitad
        const int total = (int) (6 * FS); juce::AudioBuffer<float> out (2, total); int n = 0;
        auto t0 = std::chrono::high_resolution_clock::now();
        const int root = bass ? 36 : 60;
        while (n < total)
        {
            juce::AudioBuffer<float> b (2, 512); juce::MidiBuffer m;
            auto at = [&] (double s) { return (int) (s * FS) - n; };
            auto ev = [&] (double s, juce::MidiMessage msg) { const int k = at (s); if (k >= 0 && k < 512) m.addEvent (msg, k); };
            if (mono) { const int seq[] = { 0, 3, 7, 5, 3, 0 }; for (int k = 0; k < 6; ++k) { ev (0.1 + k * 0.6, juce::MidiMessage::noteOn (1, root + seq[k], (juce::uint8) 100)); ev (0.1 + k * 0.6 + 0.55, juce::MidiMessage::noteOff (1, root + seq[k])); } }
            else { for (int nt : { 0, 3, 7, 10, 14 }) { ev (0.1, juce::MidiMessage::noteOn (1, root + nt, (juce::uint8) (80 + nt))); ev (2.6, juce::MidiMessage::noteOff (1, root + nt)); }
                   for (int nt : { 5, 8, 12 }) { ev (3.0, juce::MidiMessage::noteOn (1, root + nt, (juce::uint8) 110)); ev (4.2, juce::MidiMessage::noteOff (1, root + nt)); } }
            ev (1.5, juce::MidiMessage::controllerEvent (1, 1, 90));
            ev (2.5, juce::MidiMessage::controllerEvent (1, 1, 0));
            p.processBlock (b, m);
            for (int c = 0; c < 2; ++c) out.copyFrom (c, n, b, c, 0, juce::jmin (512, total - n));
            n += 512;
        }
        const double ms = std::chrono::duration<double, std::milli> (std::chrono::high_resolution_clock::now() - t0).count();
        float pk = 0; double ss = 0; bool bad = false;
        for (int c = 0; c < 2; ++c) for (int k = 0; k < total; ++k) { const float y = out.getSample (c, k); if (! std::isfinite (y)) bad = true; pk = juce::jmax (pk, std::abs (y)); ss += (double) y * y; }
        const double rms = 10 * std::log10 (ss / (2.0 * total) + 1e-20);
        // loudness corta: maximo de ventanas de 400 ms
        double st = -200; for (int w0 = 0; w0 + 19200 <= total; w0 += 4800) { double a = 0; for (int k = w0; k < w0 + 19200; ++k) a += 0.5 * ((double) out.getSample (0, k) * out.getSample (0, k) + (double) out.getSample (1, k) * out.getSample (1, k)); st = juce::jmax (st, 10 * std::log10 (a / 19200 + 1e-20)); }
        levels << p.factory[(size_t) i].name << "=" << juce::String (juce::jlimit (-24.0, 24.0, (double) p.val ("trim") + (-18.0 - st)), 2) << "\n";
        stList.push_back (st);
        // centroide espectral de 1-2 s
        juce::dsp::FFT fft (13); std::vector<float> fb (16384, 0.0f);
        for (int k = 0; k < 8192; ++k) fb[(size_t) k] = out.getSample (0, (int) (0.8 * FS) + k) * (0.5f - 0.5f * std::cos (6.2832f * k / 8192.0f));
        fft.performFrequencyOnlyForwardTransform (fb.data());
        double num = 0, den = 0; for (int k = 1; k < 4096; ++k) { num += k * FS / 8192.0 * fb[(size_t) k]; den += fb[(size_t) k]; }
        const float cen = (float) (num / (den + 1e-9));
        centroids[p.factory[(size_t) i].category].push_back (cen);
        const bool silent = rms < -48.0;
        if (silent) ++quiet;
        const bool fail = bad || pk > 0.99f || silent;
        if (fail) ok = false;
        worstMs = juce::jmax (worstMs, ms); worstPk = juce::jmax (worstPk, pk);
        std::printf ("%-17s %-24s pico %.2f  rms %6.1f dB  centroide %5.0f Hz  %5.0f ms %s\n", p.factory[(size_t) i].category.substring (0, 17).toRawUTF8(), p.factory[(size_t) i].name.toRawUTF8(), pk, rms, cen, ms, fail ? "FALLA" : "");
        if (saveWav) wav (out, p.factory[(size_t) i].name.replaceCharacter (' ', '_'));
    }
    if (! stList.empty()) { std::sort (stList.begin(), stList.end()); std::printf ("loudness corta: min %.1f  mediana %.1f  max %.1f dBFS\n", stList.front(), stList[stList.size() / 2], stList.back()); }
    { const auto lp = juce::SystemStats::getEnvironmentVariable ("VV_LEVELS", ""); if (lp.isNotEmpty() && only.isEmpty()) juce::File (lp).replaceWithText (levels); }
    std::printf ("peor pico %.3f, peor CPU %.0f ms por 6 s, silenciosos %d\n", worstPk, worstMs, quiet);
    for (auto& [c, v] : centroids) { if (v.empty()) continue; auto mm = std::minmax_element (v.begin(), v.end()); std::printf ("  %-18s centroide %5.0f .. %5.0f Hz\n", c.toRawUTF8(), *mm.first, *mm.second); }
    if (only.isEmpty())
    {
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
        ed->setSize (1600, 900);
        p.loadPreset (0);
        shot (*ed, "velvet.png");
        if (auto* ve = dynamic_cast<VelvetEditor*> (ed.get()))
        {
            ve->openEngine (1); shot (*ed, "velvet_engine.png"); ve->engOv.setVisible (false);
            ve->openMatrix(); shot (*ed, "velvet_matrix.png"); ve->mxOv.setVisible (false);
            ve->openFx(); shot (*ed, "velvet_fx.png"); ve->fxOv.setVisible (false);
            ve->setModTab (2); shot (*ed, "velvet_env.png");
        }
    }
    std::printf (ok ? "TODO OK\n" : "HAY FALLAS\n");
    return ok ? 0 : 1;
}
