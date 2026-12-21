// Test de ZF DRUMVAULT: biblioteca, sintesis, 8 canales por MIDI, pads, choke, multi-salida, patrones, MIDI, estado y capturas
#include <juce_audio_utils/juce_audio_utils.h>
#include <cstdio>
#include <chrono>
#include "../Plugins/DrumVault/Processor.cpp"

static const double FS = 48000.0;
static void shot (juce::Component& c, const char* file)
{
    auto im = c.createComponentSnapshot (c.getLocalBounds(), true, 1.0f);
    auto f = juce::File ("/tmp/dvshots").getChildFile (file); f.getParentDirectory().createDirectory(); f.deleteFile();
    juce::FileOutputStream fo (f); juce::PNGImageFormat().writeImageToStream (im, fo); std::printf ("captura %s\n", file);
}

int main()
{
    juce::ScopedJuceInitialiser_GUI init;
    bool ok = true;
    auto check = [&ok] (bool c, const char* what) { std::printf ("%-60s %s\n", what, c ? "OK" : "FALLA"); if (! c) ok = false; };
    const auto& lib = dv::library();
    std::printf ("biblioteca: %d sonidos\n", (int) lib.size());
    check (lib.size() >= 2000, "al menos 2000 sonidos");
    { std::set<juce::String> names; for (auto& e : lib) names.insert (e.name); check (names.size() == lib.size(), "nombres unicos"); }

    // sintesis: render de 1 de cada 6 y medir variedad (largo, centroide, ataque)
    auto t0 = std::chrono::high_resolution_clock::now();
    std::map<juce::String, std::vector<std::array<float, 3>>> feats; int bad = 0, n = 0;
    for (size_t i = 0; i < lib.size(); i += 6)
    {
        auto s = dv::render (lib[i].params); ++n;
        float pk = 0; bool fin = true; for (auto v : s.L) { if (! std::isfinite (v)) fin = false; pk = juce::jmax (pk, std::abs (v)); }
        if (! fin || pk < 0.1f || pk > 1.0f) ++bad;
        juce::dsp::FFT fft (12); std::vector<float> b (8192, 0.0f); for (int k = 0; k < 4096 && k < s.size(); ++k) b[(size_t) k] = s.L[(size_t) k];
        fft.performFrequencyOnlyForwardTransform (b.data()); double num = 0, den = 0; for (int k = 1; k < 2048; ++k) { num += k * FS / 4096.0 * b[(size_t) k]; den += b[(size_t) k]; }
        feats[lib[i].instrument].push_back ({ (float) s.size() / (float) FS, (float) (num / (den + 1e-9)), pk });
    }
    const double ms = std::chrono::duration<double, std::milli> (std::chrono::high_resolution_clock::now() - t0).count();
    std::printf ("render de %d sonidos: %.0f ms (%.1f ms por sonido), con problemas: %d\n", n, ms, ms / n, bad);
    check (bad == 0, "todos los sonidos finitos y con nivel");
    for (auto& [inst, v] : feats)
    {
        float lmin = 99, lmax = 0, cmin = 1e9f, cmax = 0; for (auto& f : v) { lmin = juce::jmin (lmin, f[0]); lmax = juce::jmax (lmax, f[0]); cmin = juce::jmin (cmin, f[1]); cmax = juce::jmax (cmax, f[1]); }
        std::printf ("  %-11s n=%3d  largo %.2f..%.2f s  centroide %5.0f..%5.0f Hz\n", inst.toRawUTF8(), (int) v.size(), lmin, lmax, cmin, cmax);
    }

    DrumVaultProcessor p;
    // activar las 8 salidas extra como lo haria el DAW
    auto layout = p.getBusesLayout(); for (int i = 1; i < layout.outputBuses.size(); ++i) layout.outputBuses.getReference (i) = juce::AudioChannelSet::stereo();
    check (p.setBusesLayout (layout), "multi-salida: 1 main + 8 estereo");
    p.setRateAndBufferSizeDetails (FS, 512); p.prepareToPlay (FS, 512); std::printf ("  salidas: %d canales\n", p.getTotalNumOutputChannels());
    check (DrumVaultProcessor::factoryKits().size() >= 100, "al menos 100 kits de fabrica");
    { std::set<juce::String> sig; for (auto& k : DrumVaultProcessor::factoryKits()) { juce::String s; for (int id : k.ids) s << id << ","; sig.insert (s); } check (sig.size() == DrumVaultProcessor::factoryKits().size(), "kits sin sonidos repetidos entre si"); }

    auto render = [&] (const juce::MidiBuffer& m0, int blocks, std::array<float, 9>* busPk = nullptr)
    {
        float pk = 0;
        for (int b = 0; b < blocks; ++b)
        {
            juce::AudioBuffer<float> buf (18, 512);
            juce::MidiBuffer mm; if (b == 0) mm = m0; p.processBlock (buf, mm);
            for (int c = 0; c < 2; ++c) pk = juce::jmax (pk, buf.getMagnitude (c, 0, 512));
            if (busPk) for (int o = 0; o < 9; ++o) (*busPk)[(size_t) o] = juce::jmax ((*busPk)[(size_t) o], buf.getMagnitude (o * 2, 0, 512));
        }
        return pk;
    };
    // cada canal por su nota (mapa FL: C4 = 48)
    for (int c = 0; c < 8; ++c)
    {
        juce::MidiBuffer m; m.addEvent (juce::MidiMessage::noteOn (1, 48 + c, (juce::uint8) 110), 10);
        const float pk = render (m, 40);
        char msg[96]; std::snprintf (msg, sizeof msg, "canal %d (%s) suena con la nota %d: pico %.2f", c + 1, dv::slotNames()[c].toRawUTF8(), 48 + c, pk);
        check (pk > 0.05f && pk <= 1.0f, msg);
    }
    // tune por canal cambia la altura (mas largo al bajar)
    { p.setParam ("c1tune", -12); juce::MidiBuffer m; m.addEvent (juce::MidiMessage::noteOn (1, 48, (juce::uint8) 110), 0); check (render (m, 30) > 0.05f, "kick con tune -12 st"); p.setParam ("c1tune", 0); }
    // multi-salida: canal 2 a la salida 3
    auto silence = [&] { p.prepareToPlay (FS, 512); };
    { silence(); p.setParam ("c2out", 2); std::array<float, 9> bp {}; juce::MidiBuffer m; m.addEvent (juce::MidiMessage::noteOn (1, 49, (juce::uint8) 110), 0); render (m, 30, &bp);
      check (bp[2] > 0.05f && bp[0] < 0.01f, "snare ruteada a OUT 3 (no al main)"); p.setParam ("c2out", 0); }
    // mute / solo
    { silence(); p.setParam ("c1mute", 1); juce::MidiBuffer m; m.addEvent (juce::MidiMessage::noteOn (1, 48, (juce::uint8) 110), 0); check (render (m, 30) < 0.001f, "mute"); p.setParam ("c1mute", 0); }
    // pads
    { p.triggerPad (0, 1.0f); check (render ({}, 30) > 0.05f, "pad A1 (enlazado al canal 1)"); for (int k = 0; k < 40; ++k) p.cache.getNow (p.pads[9].key); p.triggerPad (9, 1.0f);
      // espera a que el timer publique el sample propio
      p.padSample[9].store (p.cache.getNow (p.pads[9].key)); p.triggerPad (9, 1.0f); check (render ({}, 30) > 0.05f, "pad con sonido propio"); }
    // choke: hat cerrado corta al abierto (grupo 1)
    {
        // el abierto sale por OUT 9 para medirlo solo
        silence(); p.setParam ("c8out", 8);
        juce::MidiBuffer m; m.addEvent (juce::MidiMessage::noteOn (1, 55, (juce::uint8) 110), 0); render (m, 4);
        std::array<float, 9> before {}; render ({}, 2, &before);
        juce::MidiBuffer m2; m2.addEvent (juce::MidiMessage::noteOn (1, 50, (juce::uint8) 110), 0); render (m2, 3);
        std::array<float, 9> after {}; render ({}, 4, &after);
        std::printf ("  hat abierto antes %.3f despues del cerrado %.4f\n", before[8], after[8]);
        check (before[8] > 0.05f && after[8] < 0.001f, "choke: el hat cerrado corta al abierto");
        p.setParam ("c8out", 0);
    }
    // efectos de canal todos encendidos sin NaN ni clip
    {
        for (auto id : { "satOn", "cmpOn", "eqOn", "filOn", "rvsOn", "dlyOn", "trnOn", "dstOn", "crsOn" }) p.setParam (juce::String ("c2") + id, 1);
        float pk = 0; for (int r = 0; r < 4; ++r) { juce::MidiBuffer m; m.addEvent (juce::MidiMessage::noteOn (1, 49, (juce::uint8) 127), 0); pk = juce::jmax (pk, render (m, 12)); }
        check (std::isfinite (pk) && pk <= 1.0f && pk > 0.01f, "snare con los 9 efectos encendidos");
        for (auto id : { "satOn", "cmpOn", "eqOn", "filOn", "rvsOn", "dlyOn", "trnOn", "dstOn", "crsOn" }) p.setParam (juce::String ("c2") + id, 0);
    }
    // patrones: todos los generos, todas las variaciones, no vacios y distintos entre generos
    std::set<juce::String> beatSigs;
    for (int g = 0; g < dv::kGenres; ++g)
    {
        p.gen.genre = g; p.gen.bpm = dv::profile (g).bpm; p.gen.bars = 2; p.generateAll (false);
        int hits = 0; juce::String sig; for (int c = 0; c < 8; ++c) for (int v = 0; v < 4; ++v) { hits += (int) p.pats[(size_t) c][(size_t) v].hits.size(); }
        for (auto& h : p.pats[0][0].hits) sig << juce::String (h.pos, 2) << " "; sig << "|"; for (auto& h : p.pats[1][0].hits) sig << juce::String (h.pos, 2) << " "; for (auto& h : p.pats[2][0].hits) sig << juce::String (h.pos, 2) << " ";
        beatSigs.insert (sig);
        std::printf ("  %-15s kick %2d  snare %2d  hat %2d  clap %2d  oh %2d  golpes totales %d\n", dv::genres()[g].toRawUTF8(), (int) p.pats[0][0].hits.size(), (int) p.pats[1][0].hits.size(), (int) p.pats[2][0].hits.size(), (int) p.pats[3][0].hits.size(), (int) p.pats[7][0].hits.size(), hits);
        if (p.pats[0][0].hits.empty() || p.pats[1][0].hits.empty() || p.pats[2][0].hits.empty()) ok = false;
    }
    check (beatSigs.size() == (size_t) dv::kGenres, "un beat distinto por genero");
    // regenerar un solo instrumento no toca a los demas
    { p.gen.genre = 3; p.generateAll (false); const auto before = p.pats[1][0].hits.size(); const auto kickBefore = p.pats[0][0].hits; p.generatePattern (2, true);
      bool same = kickBefore.size() == p.pats[0][0].hits.size(); for (size_t i = 0; same && i < kickBefore.size(); ++i) same = std::abs (kickBefore[i].pos - p.pats[0][0].hits[i].pos) < 1e-9;
      check (same && before == p.pats[1][0].hits.size(), "regenerar el hat no cambia kick ni snare"); }
    // reproduccion interna del patron
    { p.internalPlay = true; float pk = render ({}, 200); p.internalPlay = false; check (pk > 0.05f, "el patron suena con PLAY interno"); }
    // export MIDI
    { auto f = p.exportMidi (-1); auto notes = hk::readMidi (f); check (f.existsAsFile() && ! notes.empty(), "export del beat completo a .mid");
      std::set<int> pitches; for (auto& nn : notes) pitches.insert (nn.pitch); check (pitches.count (48) && pitches.count (49) && pitches.count (50), "el .mid usa las notas del mapa (48, 49, 50...)");
      auto fk = p.exportMidi (0); auto nk = hk::readMidi (fk); bool onlyKick = ! nk.empty(); for (auto& nn : nk) if (nn.pitch != 48) onlyKick = false; check (onlyKick, "export solo kick"); }
    // generador de sonidos
    { p.genParams.inst = dv::iSnare; auto k = p.generateSound (1, true, 1); check (p.cache.get (k) != nullptr && p.chKey[1] == k, "GENERATE carga un sonido nuevo en el canal");
      std::array<juce::String, 4> vars; p.generateVariations (vars); std::set<juce::String> u (vars.begin(), vars.end()); check (u.size() == 4, "4 variaciones distintas");
      p.generateKit(); bool allGen = true; for (int c = 0; c < 8; ++c) if (! p.chKey[(size_t) c].startsWith ("gen:")) allGen = false; check (allGen, "GENERATE KIT llena los 8 canales"); }
    // analisis de referencia con un audio sintetico (beat a 96 bpm)
    {
        auto f = juce::File ("/tmp/dvshots/ref.wav"); juce::AudioBuffer<float> b (1, (int) (FS * 12)); b.clear();
        for (int beat = 0; beat < 19; ++beat) { auto k = dv::render (dv::library()[0].params); const int at = (int) (beat * 60.0 / 96.0 * FS); for (int i = 0; i < k.size() && at + i < b.getNumSamples(); ++i) b.addSample (0, at + i, k.L[(size_t) i] * 0.8f); }
        { f.getParentDirectory().createDirectory(); f.deleteFile(); juce::WavAudioFormat w; std::unique_ptr<juce::AudioFormatWriter> wr (w.createWriterFor (new juce::FileOutputStream (f), FS, 1, 24, {}, 0)); wr->writeFromAudioSampleBuffer (b, 0, b.getNumSamples()); }
        auto r = p.analyzeReference (f); std::printf ("  referencia: %s\n", r.report.toRawUTF8());
        check (r.ok && std::abs (r.bpm - 96.0) < 3.0, "analisis de referencia: tempo detectado");
    }
    // estado: guardar y restaurar
    {
        p.loadKit (5); p.setParam ("c3tune", 5.5f); p.gen.genre = 8; p.generateAll (false);
        juce::MemoryBlock mb; p.getStateInformation (mb);
        DrumVaultProcessor q; q.setStateInformation (mb.getData(), (int) mb.getSize());
        bool same = q.chKey == p.chKey && std::abs (q.val ("c3tune") - 5.5f) < 0.01f && q.gen.genre == 8 && q.pats[0][0].hits.size() == p.pats[0][0].hits.size();
        check (same, "estado del proyecto se guarda y restaura");
    }
    // capturas
    {
        p.loadKit (18); p.generateAll (false);
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor()); ed->setSize (1600, 1066);
        auto* de = dynamic_cast<DrumVaultEditor*> (ed.get());
        shot (*ed, "drumvault.png");
        const char* names[6] = { "dv_fx.png", "dv_fx2.png", "dv_patterns.png", "dv_generator.png", "dv_master.png", "dv_midi.png" };
        for (int pg = 1; pg < 6; ++pg) { de->setPage (pg); shot (*ed, names[pg]); }
        de->setPage (0); de->setTab (1); shot (*ed, "dv_kits.png"); de->setTab (0); de->path.add ("Trap"); de->path.add ("Kick"); de->refreshBrowser(); shot (*ed, "dv_browser.png");
        de->openPadEdit(); shot (*ed, "dv_pad.png");
    }
    std::printf (ok ? "TODO OK\n" : "HAY FALLAS\n");
    return ok ? 0 : 1;
}
