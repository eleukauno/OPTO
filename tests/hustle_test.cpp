// Test de la linea HUSTLE: genera, procesa audio/MIDI, valida presets y saca capturas de las interfaces
#include <juce_audio_utils/juce_audio_utils.h>
#include <cstdio>
#include <set>
#include <map>

#define createPluginFilter createPluginFilter_HHZ
#include "../Plugins/HustleHarmonizer/Processor.cpp"
#undef createPluginFilter
#ifdef HUSTLE_A2M
#define createPluginFilter createPluginFilter_A2M
#include "../Plugins/HustleAudioToMidi/Processor.cpp"
#undef createPluginFilter
#endif
#ifdef HUSTLE_LOUD
#define createPluginFilter createPluginFilter_LDM
#include "../Plugins/LoudMeter/Processor.cpp"
#undef createPluginFilter
#endif
#ifdef HUSTLE_ABYSS
#define createPluginFilter createPluginFilter_ABY
#include "../Plugins/HustleAbyss/Processor.cpp"
#undef createPluginFilter
#endif

static void shot (juce::AudioProcessor& p, const char* file, float scale = 1.0f)
{
    std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
    ed->setSize (juce::roundToInt (1600 * scale), juce::roundToInt (900 * scale));
    auto im = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
    auto f = juce::File ("/tmp/hustleshots").getChildFile (file);
    f.getParentDirectory().createDirectory(); f.deleteFile();
    juce::FileOutputStream fo (f); juce::PNGImageFormat().writeImageToStream (im, fo);
    std::printf ("captura %s (%dx%d)\n", file, ed->getWidth(), ed->getHeight());
}

static bool testHarmonizer()
{
    bool ok = true;
    HarmonizerProcessor h; h.setPlayConfigDetails (0, 2, 48000.0, 512); h.prepareToPlay (48000.0, 512);
    // todas las combinaciones de estilo x escala generan algo valido
    int total = 0;
    for (int st = 0; st < hh::numStyles; ++st)
        for (int sc = 0; sc < 9; ++sc)
            for (int cnt = 0; cnt < 7; cnt += 3)
            {
                h.setParam ("style", (float) st); h.setParam ("scale", (float) sc); h.setParam ("key", (float) ((st * 5 + sc) % 12)); h.setParam ("count", (float) cnt);
                h.generate (true);
                ++total;
                if ((int) h.prog.size() != cnt + 2) { std::printf ("FALLA cantidad estilo %d escala %d\n", st, sc); ok = false; }
                for (auto& c : h.prog) if (c.pitches.size() < 2) { std::printf ("FALLA acorde vacio estilo %d\n", st); ok = false; }
                if (h.notes.empty()) { std::printf ("FALLA sin notas\n"); ok = false; }
            }
    std::printf ("HARMONIZER: %d progresiones generadas\n", total);
    // ejemplos legibles
    for (int st = 0; st < hh::numStyles; ++st)
    {
        h.setParam ("style", (float) st); h.setParam ("count", 2); h.setParam ("scale", (float) hh::styles()[(size_t) st].scales[0]); h.setParam ("key", 0);
        h.generate (true);
        std::printf ("  %-20s %s %-14s : %s\n", hh::styleNames()[st].toRawUTF8(), hk::noteName (h.resolvedKey, h.flats()).toRawUTF8(), hk::scaleNames()[h.resolvedScale].toRawUTF8(), h.presetLabel().toRawUTF8());
    }
    // lock: regenerar no toca el acorde bloqueado
    h.prog[1].locked = true; auto keep = h.prog[1];
    for (int i = 0; i < 5; ++i) h.generate (false);
    if (! (h.prog[1] == keep)) { std::printf ("FALLA lock\n"); ok = false; } else std::printf ("  lock OK\n");
    h.prog[1].locked = false;
    h.makeVariations (10); std::printf ("  variaciones: %d\n", (int) h.variations.size()); ok &= h.variations.size() >= 5;
    // MIDI: export y lectura
    auto f = h.writeMidiFile ("hh_test");
    auto back = hk::readMidi (f);
    std::printf ("  MIDI %s: %d notas escritas, %d leidas\n", f.getFileName().toRawUTF8(), (int) h.notes.size(), (int) back.size());
    ok &= back.size() == h.notes.size();
    // salida MIDI en reproduccion interna
    h.previewPlaying = true; int ons = 0; float peak = 0;
    juce::AudioBuffer<float> buf (2, 512); juce::MidiBuffer mb;
    for (int b = 0; b < 400; ++b) { h.processBlock (buf, mb); for (const auto m : mb) if (m.getMessage().isNoteOn()) ++ons; peak = juce::jmax (peak, buf.getMagnitude (0, 512)); }
    std::printf ("  reproduccion: %d note-on, pico %.2f\n", ons, peak);
    ok &= ons > 4 && peak > 0.01f && peak < 1.0f;
    auto wav = h.renderAudioFile(); std::printf ("  audio WAV: %s\n", wav.existsAsFile() ? "OK" : "FALLA"); ok &= wav.existsAsFile();
    // estado
    juce::MemoryBlock mbk; h.getStateInformation (mbk);
    HarmonizerProcessor h2; h2.setStateInformation (mbk.getData(), (int) mbk.getSize());
    std::printf ("  estado: %s\n", h2.presetLabel() == h.presetLabel() ? "OK" : "FALLA"); ok &= h2.presetLabel() == h.presetLabel();
    h.setParam ("style", 0); h.setParam ("count", 2); h.generate (true);
    shot (h, "harmonizer.png"); shot (h, "harmonizer_80.png", 0.8f);
    return ok;
}

#ifdef HUSTLE_A2M
// sintetiza una nota (armonicos + vibrato opcional)
static void addTone (std::vector<float>& b, double fs, double t0, double dur, int midi, float amp, float vibCents = 0, int harmonics = 6)
{
    const double f = 440.0 * std::pow (2.0, (midi - 69) / 12.0);
    double ph = 0;
    for (int i = (int) (t0 * fs); i < (int) ((t0 + dur) * fs) && i < (int) b.size(); ++i)
    {
        const double t = i / fs - t0;
        const double fi = f * std::pow (2.0, vibCents / 1200.0 * std::sin (2 * juce::MathConstants<double>::pi * 5.5 * t));
        ph += fi / fs;
        const double env = juce::jmin (1.0, t / 0.01) * juce::jmin (1.0, (dur - t) / 0.03) * std::exp (-t * 0.8);
        double s = 0; for (int h = 1; h <= harmonics; ++h) s += std::sin (2 * juce::MathConstants<double>::pi * ph * h) / h;
        b[(size_t) i] += (float) (s * env * amp);
    }
}

static bool runA2M (AudioToMidiProcessor& a, const std::vector<float>& audio, double fs)
{
    a.startRecording();
    juce::AudioBuffer<float> buf (2, 512); juce::MidiBuffer mb;
    for (size_t pos = 0; pos + 512 <= audio.size(); pos += 512)
    {
        for (int i = 0; i < 512; ++i) { buf.setSample (0, i, audio[pos + (size_t) i]); buf.setSample (1, i, audio[pos + (size_t) i]); }
        a.processBlock (buf, mb);
    }
    a.stopAll();
    for (int k = 0; k < 600 && (a.progress.load() >= 0 || a.resultVersion.load() == a.pulledVersion); ++k) juce::Thread::sleep (20);
    juce::Thread::sleep (200);
    return a.pullResults();
}

static bool testA2M()
{
    bool ok = true;
    const double fs = 48000;
    AudioToMidiProcessor a; a.setPlayConfigDetails (2, 2, fs, 512); a.prepareToPlay (fs, 512);
    a.setParam ("quant", 0); a.setParam ("humanize", 0); a.setParam ("scaleMode", 0);
    // 1) melodia con vibrato fuerte (35 cents) y una nota repetida
    std::vector<float> mel ((size_t) (fs * 6.0), 0.0f);
    const int melody[] = { 60, 62, 64, 64, 67, 65, 64, 62 };
    for (int i = 0; i < 8; ++i) addTone (mel, fs, 0.2 + i * 0.6, 0.52, melody[i], 0.3f, i == 4 ? 35.0f : 12.0f);
    runA2M (a, mel, fs);
    juce::String got; for (auto& n : a.notes) got << hk::midiName (n.pitch) << " ";
    std::printf ("AUDIO TO MIDI (una nota): %d notas -> %s\n", (int) a.notes.size(), got.toRawUTF8());
    int hits = 0; for (int i = 0; i < 8 && i < (int) a.notes.size(); ++i) hits += a.notes[(size_t) i].pitch == melody[i];
    std::printf ("  aciertos %d/8, vibrato detectado en %d nota(s)\n", hits, a.vibratoCount);
    ok &= a.notes.size() == 8 && hits >= 7;
    std::printf ("  tonalidad estimada: %s %s (%.0f%%)\n", hk::noteName (a.keyRes.key).toRawUTF8(), hk::scaleNames()[a.keyRes.scale].toRawUTF8(), a.keyRes.conf * 100);
    // 2) acordes
    a.setParam ("mode", 1); a.setParam ("chordSens", 75);
    std::vector<float> ch ((size_t) (fs * 9.0), 0.0f);
    const std::vector<std::vector<int>> prog { { 48, 55, 63, 70, 74 }, { 53, 60, 63, 68, 72 }, { 44, 60, 63, 67, 70 }, { 55, 62, 65, 70, 74 } };   // Cm9, Fm11, Abmaj7, Gm7(b?)
    for (int c = 0; c < 4; ++c) for (int p : prog[(size_t) c]) addTone (ch, fs, 0.3 + c * 2.0, 1.85, p, 0.12f, 0.0f, 8);
    runA2M (a, ch, fs);
    juce::String cn; for (auto& c : a.chords) cn << c.name << " ";
    std::printf ("AUDIO TO MIDI (acordes): %d notas, acordes: %s\n", (int) a.notes.size(), cn.toRawUTF8());
    int found = 0, total = 0;
    for (int c = 0; c < 4; ++c) for (int p : prog[(size_t) c])
    {
        ++total; const double tb = a.secToBeats (0.3 + c * 2.0 + 0.5);
        for (auto& n : a.notes) if (n.pitch == p && n.start <= tb && n.start + n.len >= tb) { ++found; break; }
    }
    std::printf ("  notas de los acordes encontradas: %d/%d\n", found, total);
    if (getenv ("A2M_DEBUG")) for (auto& n : a.notes) std::printf ("    %s  %.2f s  len %.2f  vel %d\n", hk::midiName (n.pitch).toRawUTF8(), a.beatsToSec (n.start), n.len * 60 / a.bpm(), n.vel);
    ok &= found >= total * 0.75 && a.chords.size() >= 3;
    auto f = a.writeMidiFile(); std::printf ("  MIDI: %s (%d notas leidas)\n", f.getFileName().toRawUTF8(), (int) hk::readMidi (f).size());
    ok &= f.existsAsFile();
    // edicion: cuantizar en vivo y deshacer
    const auto before = a.notes; a.setParam ("quant", 5); a.beginTransform();
    bool onGrid = true; for (auto& n : a.notes) onGrid &= std::abs (n.start / 0.25 - std::round (n.start / 0.25)) < 1e-6;
    a.undo(); std::printf ("  cuantizar 1/16: %s, deshacer: %s\n", onGrid ? "OK" : "FALLA", a.notes.size() == before.size() ? "OK" : "FALLA"); ok &= onGrid;
    a.setParam ("quant", 0);
    a.setParam ("mode", 0); runA2M (a, mel, fs);
    a.setParam ("scaleMode", 1);
    shot (a, "audiotomidi.png"); shot (a, "audiotomidi_80.png", 0.8f);
    return ok;
}
#endif

#ifdef HUSTLE_ABYSS
static void allNotesOffHard (AbyssProcessor& a) { juce::MidiBuffer m; m.addEvent (juce::MidiMessage::allSoundOff (1), 0); juce::AudioBuffer<float> b (2, 512); a.processBlock (b, m); }
static bool testAbyss()
{
    bool ok = true;
    const double fs = 48000;
    AbyssProcessor a; a.setPlayConfigDetails (0, 2, fs, 512); a.prepareToPlay (fs, 512);
    const auto t0 = juce::Time::getMillisecondCounterHiRes();
    a.bank.buildAllNow();
    std::printf ("ABYSS: 20 instrumentos generados en %.1f s\n", (juce::Time::getMillisecondCounterHiRes() - t0) / 1000.0);
    // ---- validacion de la libreria
    const int n = (int) a.factory.size();
    std::set<juce::String> names; std::set<juce::String> configs; int missing = 0;
    for (int i = 0; i < n; ++i)
    {
        names.insert (a.factory[(size_t) i].name);
        juce::String sig; for (auto& [id, v] : a.factory[(size_t) i].values) sig << id << "=" << juce::String (v, 3) << ";";
        configs.insert (sig);
        for (auto& [id, v] : a.factory[(size_t) i].values) if (id.endsWith ("_smp") && ((int) v < 0 || (int) v >= ab::numInstruments)) ++missing;
    }
    std::printf ("  presets: %d | nombres unicos: %d | configuraciones distintas: %d | samples faltantes: %d\n", n, (int) names.size(), (int) configs.size(), missing);
    ok &= n == 400 && (int) names.size() == 400 && (int) configs.size() == 400 && missing == 0;
    // ---- render de todos los presets
    int silent = 0, hot = 0, bad = 0; double worstMs = 0; juce::String worstName;
    juce::AudioBuffer<float> buf (2, 512); juce::MidiBuffer mb;
    std::map<juce::String, std::pair<int, float>> perCat;
    for (int i = 0; i < n; ++i)
    {
        a.loadPreset (i);
        for (int b = 0; b < 6; ++b) { mb.clear(); a.processBlock (buf, mb); }   // fundido del cambio de preset
        float peak = 0; double rms = 0; long cnt = 0;
        const bool isBass = a.factory[(size_t) i].category.contains ("Bass");
        const int notes[] = { isBass ? 36 : 57, isBass ? 43 : 60, isBass ? 48 : 64 };
        const auto tStart = juce::Time::getMillisecondCounterHiRes();
        for (int b = 0; b < 150; ++b)
        {
            mb.clear();
            if (b == 0) for (int nt : notes) mb.addEvent (juce::MidiMessage::noteOn (1, nt, (juce::uint8) 100), 0);
            if (b == 120) for (int nt : notes) mb.addEvent (juce::MidiMessage::noteOff (1, nt), 0);
            a.processBlock (buf, mb);
            for (int c = 0; c < 2; ++c) for (int s = 0; s < 512; ++s) { const float x = buf.getSample (c, s); if (! std::isfinite (x)) ++bad; peak = juce::jmax (peak, std::abs (x)); rms += x * x; ++cnt; }
        }
        const double ms = juce::Time::getMillisecondCounterHiRes() - tStart;
        if (ms > worstMs) { worstMs = ms; worstName = a.factory[(size_t) i].name; }
        const float rdb = (float) juce::Decibels::gainToDecibels (std::sqrt (rms / juce::jmax (1L, cnt)), -120.0);
        if (rdb < -50.0f) { ++silent; std::printf ("  SILENCIO? %s (%s) rms %.1f dB\n", a.factory[(size_t) i].name.toRawUTF8(), a.factory[(size_t) i].category.toRawUTF8(), rdb); }
        if (peak > 0.999f) ++hot;
        auto& pc = perCat[a.factory[(size_t) i].category]; pc.first++; pc.second += rdb;
        if (auto* lvl = getenv ("ABYSS_LEVELS")) { juce::File f (lvl); f.appendText (juce::String (i) + " " + juce::String (rdb, 2) + " " + juce::String (peak, 4) + "\n"); }
        allNotesOffHard (a);
    }
    for (auto& [c, v] : perCat) std::printf ("  %-24s %2d presets  RMS medio %.1f dB\n", c.toRawUTF8(), v.first, v.second / v.first);
    std::printf ("  silenciosos: %d | al limite (>0 dBFS): %d | NaN: %d | el mas pesado: %s (%.0f ms para 1.6 s de audio)\n", silent, hot, bad, worstName.toRawUTF8(), worstMs);
    ok &= silent == 0 && bad == 0;
    // ---- demo para escuchar: 2 presets por categoria tocando algo tipico
    if (auto* demo = getenv ("ABYSS_DEMO"))
    {
        AbyssProcessor d; const double dfs = 44100; d.setPlayConfigDetails (0, 2, dfs, 441); d.prepareToPlay (dfs, 441); d.bank.buildAllNow();
        juce::AudioBuffer<float> out (2, (int) (dfs * 200)); out.clear(); int pos = 0;
        std::map<juce::String, int> taken; juce::String listTxt;
        for (int i = 0; i < (int) d.factory.size() && pos < out.getNumSamples() - dfs * 6; ++i)
        {
            const auto cat = d.factory[(size_t) i].category;
            if (taken[cat] >= 2 || (i % 7) != 3) continue;
            taken[cat]++;
            d.loadPreset (i);
            juce::AudioBuffer<float> blk (2, 441); juce::MidiBuffer m;
            for (int b = 0; b < 8; ++b) { m.clear(); d.processBlock (blk, m); }
            listTxt << juce::String (pos / dfs, 1) << " s  " << cat << " - " << d.factory[(size_t) i].name << "\n";
            struct E { double t; int n; bool on; };
            std::vector<E> ev;
            auto chord = [&] (double t0, double t1, std::initializer_list<int> ns) { for (int n : ns) { ev.push_back ({ t0, n, true }); ev.push_back ({ t1, n, false }); } };
            if (cat.contains ("Lead")) { const int mel[] = { 72, 70, 67, 63, 65, 67, 70, 72 }; for (int k = 0; k < 8; ++k) ev.push_back ({ k * 0.45, mel[k], true }), ev.push_back ({ k * 0.45 + (k == 7 ? 0.9 : 0.47), mel[k], false }); }
            else if (cat.contains ("Bass")) { const double tt[] = { 0, 0.75, 1.5, 2.25, 2.6 }; const int nn[] = { 36, 36, 39, 41, 43 }; for (int k = 0; k < 5; ++k) { ev.push_back ({ tt[k], nn[k], true }); ev.push_back ({ tt[k] + 0.6, nn[k], false }); } }
            else if (cat.contains ("Bells")) { const int mel[] = { 72, 75, 79, 77, 75, 70, 72 }; for (int k = 0; k < 7; ++k) ev.push_back ({ k * 0.5, mel[k], true }), ev.push_back ({ k * 0.5 + 0.4, mel[k], false }); }
            else { chord (0.0, 1.9, { 48, 55, 63, 70, 74 }); chord (2.0, 3.8, { 44, 60, 63, 67, 70 }); }
            std::sort (ev.begin(), ev.end(), [] (const E& x, const E& y) { return x.t < y.t; });
            const int len = (int) (dfs * 5.2);
            size_t k = 0;
            for (int s0 = 0; s0 < len; s0 += 441)
            {
                m.clear();
                while (k < ev.size() && ev[k].t * dfs < s0 + 441) { const int off = juce::jlimit (0, 440, (int) (ev[k].t * dfs) - s0); m.addEvent (ev[k].on ? juce::MidiMessage::noteOn (1, ev[k].n, (juce::uint8) 100) : juce::MidiMessage::noteOff (1, ev[k].n), off); ++k; }
                d.processBlock (blk, m);
                for (int c = 0; c < 2; ++c) out.copyFrom (c, pos + s0, blk, c, 0, 441);
            }
            pos += len;
            allNotesOffHard (d);
        }
        juce::File f (demo); f.deleteFile();
        juce::WavAudioFormat wav;
        if (auto os = std::unique_ptr<juce::OutputStream> (f.createOutputStream()))
            if (auto w = std::unique_ptr<juce::AudioFormatWriter> (wav.createWriterFor (os.get(), dfs, 2, 16, {}, 0))) { os.release(); w->writeFromAudioSampleBuffer (out, 0, pos); }
        f.withFileExtension ("txt").replaceWithText (listTxt);
        std::printf ("  demo: %s (%.0f s)\n", f.getFullPathName().toRawUTF8(), pos / dfs);
    }
    // ---- estado
    a.loadPreset (5); juce::MemoryBlock st; a.getStateInformation (st);
    AbyssProcessor b2; b2.setStateInformation (st.getData(), (int) st.getSize());
    std::printf ("  estado: %s\n", b2.currentName == a.currentName ? "OK" : "FALLA"); ok &= b2.currentName == a.currentName;
    // ---- manifiesto/validacion escrita
    a.loadPreset (0);
    for (int b = 0; b < 40; ++b) { mb.clear(); if (b == 6) { mb.addEvent (juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100), 0); mb.addEvent (juce::MidiMessage::noteOn (1, 67, (juce::uint8) 100), 0); } a.processBlock (buf, mb); }
    shot (a, "abyss.png"); shot (a, "abyss_80.png", 0.8f);
    {
        a.loadPreset (120);   // un preset con samples
        std::unique_ptr<juce::AudioProcessorEditor> ed (a.createEditor());
        ed->setSize (1600, 900);
        auto* ae = dynamic_cast<AbyssEditor*> (ed.get());
        for (int pg = 1; pg < 10; ++pg)
        {
            ae->showPage (pg);
            auto im = ed->createComponentSnapshot (juce::Rectangle<int> (318, 192, 828, 228), true, 1.0f);
            auto f = juce::File ("/tmp/hustleshots").getChildFile ("abyss_page" + juce::String (pg) + ".png"); f.deleteFile();
            juce::FileOutputStream fo (f); juce::PNGImageFormat().writeImageToStream (im, fo);
        }
    }
    return ok;
}
#endif

#ifdef HUSTLE_LOUD
static bool testLoud()
{
    bool ok = true;
    const double fs = 48000;
    LoudMeterProcessor p; p.setPlayConfigDetails (2, 2, fs, 512); p.prepareToPlay (fs, 512);
    p.setParam ("autoReset", 0);
    auto run = [&] (std::function<float (int, int)> gen, double secs)
    {
        juce::AudioBuffer<float> b (2, 512); juce::MidiBuffer mb; static long t = 0;
        for (long n = 0; n < (long) (secs * fs); n += 512)
        {
            for (int c = 0; c < 2; ++c) for (int i = 0; i < 512; ++i) b.setSample (c, i, gen (c, (int) (t + i)));
            t += 512; p.processBlock (b, mb);
        }
    };
    auto sine = [&] (double db, double f, double ph = 0) { const float a = juce::Decibels::decibelsToGain ((float) db); return [=] (int, int n) { return a * (float) std::sin (2 * juce::MathConstants<double>::pi * f * n / fs + ph); }; };
    // EBU Tech 3341 caso 1: seno de 1 kHz a -23 dBFS en ambos canales = -23.0 LUFS
    p.meter.reset(); run (sine (-23, 1000), 20);
    std::printf ("LOUDMETER: seno 1 kHz -23 dBFS -> I %.2f LUFS  M %.2f  S %.2f\n", p.meter.integrated.load(), p.meter.momentary.load(), p.meter.shortTerm.load());
    ok &= std::abs (p.meter.integrated.load() + 23.0f) < 0.1f;
    // EBU Tech 3341 caso: -33 dBFS
    p.meter.reset(); run (sine (-33, 1000), 20);
    std::printf ("  seno 1 kHz -33 dBFS -> I %.2f LUFS\n", p.meter.integrated.load()); ok &= std::abs (p.meter.integrated.load() + 33.0f) < 0.1f;
    // EBU Tech 3342 caso 1: 20 s a -20 y 20 s a -30 -> LRA 10 LU
    p.meter.reset(); run (sine (-20, 1000), 20); run (sine (-30, 1000), 20);
    std::printf ("  LRA (-20 / -30 dBFS, 20 s cada uno) -> %.2f LU (esperado 10)\n", p.meter.lra.load()); ok &= std::abs (p.meter.lra.load() - 10.0f) < 1.0f;
    // compuerta: 20 s a -23 + 20 s de silencio -> sigue -23
    p.meter.reset(); run (sine (-23, 1000), 20); run ([] (int, int) { return 0.0f; }, 20);
    std::printf ("  con 20 s de silencio -> I %.2f LUFS (compuerta)\n", p.meter.integrated.load()); ok &= std::abs (p.meter.integrated.load() + 23.0f) < 0.15f;
    // true peak: 12 kHz con fase de 45 grados a 0 dBFS (los samples marcan -3 dB)
    p.meter.reset(); run (sine (0, 12000, juce::MathConstants<double>::pi / 4), 3);
    std::printf ("  true peak 12 kHz desfasado: TP %.2f dBTP, sample peak %.2f dBFS\n", p.meter.tpMax.load(), p.meter.samplePeak.load());
    ok &= p.meter.tpMax.load() > -0.6f && p.meter.samplePeak.load() < -2.5f;
    // material tipo tema: ruido rosado modulado para las capturas
    p.meter.reset();
    juce::Random rnd (3); float b0 = 0, b1 = 0, b2 = 0;
    run ([&] (int c, int n) { const float w = rnd.nextFloat() * 2 - 1; if (c == 0) { b0 = 0.99765f * b0 + w * 0.099f; b1 = 0.963f * b1 + w * 0.2965f; b2 = 0.57f * b2 + w * 1.0527f; }
         const float env = 0.55f + 0.45f * (float) std::sin (n / fs * 0.9) * ((n / 24000) % 2 ? 1.0f : 0.7f);
         return (b0 + b1 + b2 + w * 0.1848f) * 0.11f * env * (c ? 0.92f : 1.0f); }, 75);
    std::printf ("  material de prueba: I %.1f  LRA %.1f  TP %.1f  correlacion %.2f\n", p.meter.integrated.load(), p.meter.lra.load(), p.meter.tpMax.load(), p.meter.correlation.load());
    auto f = p.exportReport (nullptr); std::printf ("  reporte: %s\n", f.existsAsFile() ? "OK" : "FALLA"); ok &= f.existsAsFile();
    shot (p, "loudmeter.png"); shot (p, "loudmeter_80.png", 0.8f);
    return ok;
}
#endif

int main()
{
    juce::ScopedJuceInitialiser_GUI init;
    bool ok = true;
#ifdef HUSTLE_LOUD
    ok &= testLoud();
    if (getenv ("ONLY_LOUD")) { std::printf ("\n%s\n", ok ? "TODO OK" : "HAY FALLAS"); return ok ? 0 : 1; }
#endif
    ok &= testHarmonizer();
#ifdef HUSTLE_A2M
    ok &= testA2M();
#endif
#ifdef HUSTLE_ABYSS
    ok &= testAbyss();
#endif
    std::printf ("\n%s\n", ok ? "TODO OK" : "HAY FALLAS");
    return ok ? 0 : 1;
}
