// Test interno de zerofive: pasa senales sinteticas por cada preset de cada plugin,
// chequea que la salida sea sana y guarda capturas de las interfaces.
#define createPluginFilter createPluginFilter_FVC
#include "../Plugins/FastVocalControl/Processor.cpp"
#undef createPluginFilter
#define createPluginFilter createPluginFilter_RVC
#include "../Plugins/RealVocalComp/Processor.cpp"
#undef createPluginFilter
#define createPluginFilter createPluginFilter_CVE
#include "../Plugins/CleanVocalEq/Processor.cpp"
#undef createPluginFilter
#define createPluginFilter createPluginFilter_SSC
#include "../Plugins/SouthsideComp/Processor.cpp"
#undef createPluginFilter
#define createPluginFilter createPluginFilter_HDS
#include "../Plugins/HustlersDistorsion/Processor.cpp"
#undef createPluginFilter
#define createPluginFilter createPluginFilter_HQZ
#include "../Plugins/HustleQualizer/Processor.cpp"
#undef createPluginFilter
#define createPluginFilter createPluginFilter_STQ
#include "../Plugins/Satunique/Processor.cpp"
#undef createPluginFilter
#define createPluginFilter createPluginFilter_MMD
#include "../Plugins/MultipleModule/Processor.cpp"
#undef createPluginFilter
#define createPluginFilter createPluginFilter_JCH
#include "../Plugins/JadeChoir/Processor.cpp"
#undef createPluginFilter
#define createPluginFilter createPluginFilter_NBL
#include "../Plugins/Nebula/Processor.cpp"
#undef createPluginFilter
#define createPluginFilter createPluginFilter_DSM
#include "../Plugins/DustMachine/Processor.cpp"
#undef createPluginFilter
#define createPluginFilter createPluginFilter_TTB
#include "../Plugins/Turntablist/Processor.cpp"
#undef createPluginFilter
#define createPluginFilter createPluginFilter_HQ2
#include "../Plugins/HustleGraphic/Processor.cpp"
#undef createPluginFilter
#define createPluginFilter createPluginFilter_RVV
#include "../Plugins/ReverseVerb/Processor.cpp"
#undef createPluginFilter
#define createPluginFilter createPluginFilter_SNB
#include "../Plugins/SnareBuild/Processor.cpp"
#undef createPluginFilter
#define createPluginFilter createPluginFilter_FSW
#include "../Plugins/FilterSweep/Processor.cpp"
#undef createPluginFilter
#define createPluginFilter createPluginFilter_DKV
#include "../Plugins/DarkVerb/Processor.cpp"
#undef createPluginFilter
#define createPluginFilter createPluginFilter_HRL
#include "../Plugins/HatRoller/Processor.cpp"
#undef createPluginFilter
#define createPluginFilter createPluginFilter_DKY
#include "../Plugins/DustKeys/Processor.cpp"
#undef createPluginFilter
#define createPluginFilter createPluginFilter_DLB
#include "../Plugins/DrumlessBox/Processor.cpp"
#undef createPluginFilter
#define createPluginFilter createPluginFilter_CHS
#include "../Plugins/ChopShop/Processor.cpp"
#undef createPluginFilter
#define createPluginFilter createPluginFilter_CDG
#include "../Plugins/CrateDigger/Processor.cpp"
#undef createPluginFilter
#define createPluginFilter createPluginFilter_VKS
#include "../Plugins/VintageKeys/Processor.cpp"
#undef createPluginFilter
#define createPluginFilter createPluginFilter_DPD
#include "../Plugins/DustPad/Processor.cpp"
#undef createPluginFilter
#define createPluginFilter createPluginFilter_RSB
#include "../Plugins/ReeseBass/Processor.cpp"
#undef createPluginFilter
#define createPluginFilter createPluginFilter_CHM
#include "../Plugins/ChordMachine/Processor.cpp"
#undef createPluginFilter
#define createPluginFilter createPluginFilter_VEQ2
#include "../Plugins/VocalEq2/Processor.cpp"
#undef createPluginFilter
#include <cstdio>

// "voz" sintetica: silabas con tono + ruido de eses, con volumen que varia mucho (-30 a -6 dBFS)
static void makeVoice (juce::AudioBuffer<float>& b, double fs)
{
    juce::Random rnd (7);
    double ph = 0;
    for (int s = 0; s < b.getNumSamples(); ++s)
    {
        const double t = s / fs;
        const int syl = (int) (t / 0.25);
        const double ts = std::fmod (t, 0.25);
        const float lvlDb = (syl % 4 == 0) ? -6.0f : (syl % 4 == 1 ? -24.0f : (syl % 4 == 2 ? -14.0f : -60.0f));
        const float env = (float) (std::sin (juce::MathConstants<double>::pi * juce::jlimit (0.0, 1.0, ts / 0.22)));
        const double f0 = 180.0 + 40.0 * std::sin (t * 3.0);
        ph += 2 * juce::MathConstants<double>::pi * f0 / fs;
        float v = 0;
        for (int h = 1; h <= 8; ++h) v += (float) (std::sin (ph * h) / h);
        v *= 0.45f;
        if (syl % 3 == 2 && ts > 0.15) v += (rnd.nextFloat() * 2 - 1) * 0.5f;   // "eses"
        float x = v * env * juce::Decibels::decibelsToGain (lvlDb);
        if (std::getenv ("ZF_TONE") != nullptr) x = v * 0.5f;   // tono continuo (para probar el scratch)
        b.setSample (0, s, x);
        b.setSample (1, s, x * 0.97f);
    }
}

static const juce::AudioBuffer<float>* gRef = nullptr;   // senal original: marca que ventanas tienen voz

static float rangeOfShortTermDb (const juce::AudioBuffer<float>& b, int from, int len, double fs)
{
    // diferencia entre el tramo mas fuerte y el mas suave, solo en ventanas de 100 ms donde hay voz (> -40 dBFS)
    const int w = (int) (0.25 * fs);   // una ventana por silaba
    float lo = 100, hi = -200;
    for (int p = from; p + w <= from + len; p += w)
    {
        if (gRef != nullptr && gRef->getRMSLevel (0, p, w) < 0.01f) continue;
        const float r = b.getRMSLevel (0, p, w);
        if (r < 1e-6f) continue;
        const float db = juce::Decibels::gainToDecibels (r);
        lo = juce::jmin (lo, db); hi = juce::jmax (hi, db);
    }
    return hi - lo;
}

template <typename Proc>
static bool runPlugin (const char* name, const char* shot)
{
    const double fs = 48000.0;
    const int block = 480, len = (int) (fs * 4);
    Proc p;
    p.enableAllBuses();
    p.setPlayConfigDetails (2, 2, fs, block);
    p.prepareToPlay (fs, block);
    juce::AudioBuffer<float> src (2, len), buf;
    makeVoice (src, fs);
    gRef = &src;
    const float inRange = rangeOfShortTermDb (src, 0, len, fs);
    std::printf ("\n=== %s  (%d presets, %d parametros)\n", name, p.getNumPrograms(), (int) p.getParameters().size());
    bool ok = true;
    for (int pr = 0; pr < p.getNumPrograms(); ++pr)
    {
        p.setCurrentProgram (pr);
        p.prepareToPlay (fs, block);
        // buffer con canales de sidechain (si el plugin los tiene) en silencio
        const int totalIn = juce::jmax (2, p.getTotalNumInputChannels());
        buf.setSize (totalIn, len);
        buf.clear();
        for (int c = 0; c < 2; ++c) buf.copyFrom (c, 0, src, c, 0, len);
        juce::MidiBuffer m;
        for (int pos = 0; pos < len; pos += block)
        {
            const int n = juce::jmin (block, len - pos);
            m.clear();
            if (p.acceptsMidi())
            {
                const int sec = (int) fs, on1 = (pos / sec) * sec;
                if (on1 >= pos && on1 < pos + n)
                    for (int note : { 45, 57, 60, 64 }) m.addEvent (juce::MidiMessage::noteOn (1, note, (juce::uint8) 100), on1 - pos);
                const int off1 = on1 + (int) (0.8 * fs);
                if (off1 >= pos && off1 < pos + n)
                    for (int note : { 45, 57, 60, 64 }) m.addEvent (juce::MidiMessage::noteOff (1, note), off1 - pos);
            }
            juce::AudioBuffer<float> sub (buf.getArrayOfWritePointers(), totalIn, pos, n);
            p.processBlock (sub, m);
        }
        bool finite = true;
        for (int c = 0; c < 2; ++c) for (int s = 0; s < len; ++s) if (! std::isfinite (buf.getSample (c, s))) finite = false;
        const float pk = juce::Decibels::gainToDecibels (buf.getMagnitude (0, len / 4, len * 3 / 4));
        const float rms = juce::Decibels::gainToDecibels (buf.getRMSLevel (0, len / 4, len * 3 / 4));
        const float outRange = rangeOfShortTermDb (buf, len / 4, len * 3 / 4, fs);
        if (std::getenv ("ZF_SYL") != nullptr && pr == 0)
        {
            const int w = (int) (0.25 * fs);
            for (int q = 4; q < 16; ++q)
                std::printf ("    silaba %2d  in %6.1f  out %6.1f\n", q,
                             juce::Decibels::gainToDecibels (src.getRMSLevel (0, q * w, w)),
                             juce::Decibels::gainToDecibels (buf.getRMSLevel (0, q * w, w)));
        }
        const bool good = finite && pk < 12.0f && rms > -70.0f;
        ok &= good;
        std::printf ("  %-26s pico %6.1f dBFS | RMS %6.1f | rango dinamico %4.1f -> %4.1f dB | lat %d %s\n",
                     p.getProgramName (pr).toRawUTF8(), pk, rms, inRange, outRange, p.getLatencySamples(), good ? "OK" : "<<< FALLA");
    }

    // estado: guardar y recargar
    juce::MemoryBlock mb;
    p.getStateInformation (mb);
    p.setStateInformation (mb.getData(), (int) mb.getSize());

    // captura de la interfaz (con el preset 0 y medidores andando)
    p.setCurrentProgram (0);
    std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
    auto* zfEd = dynamic_cast<zf::EditorBase*> (ed.get());
    buf.setSize (juce::jmax (2, p.getTotalNumInputChannels()), len); buf.clear();
    for (int c = 0; c < 2; ++c) buf.copyFrom (c, 0, src, c, 0, len);
    juce::MidiBuffer m;
    for (int pos = 0; pos + block <= len; pos += block)
    {
        juce::AudioBuffer<float> sub (buf.getArrayOfWritePointers(), buf.getNumChannels(), pos, block);
        p.processBlock (sub, m);
        if ((pos / block) % 3 == 0 && zfEd) zfEd->tick();
    }
    auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
    juce::File out = juce::File::getCurrentWorkingDirectory().getChildFile (shot);
    out.deleteFile();
    juce::FileOutputStream fos (out);
    juce::PNGImageFormat().writeImageToStream (img, fos);
    std::printf ("  captura: %s (%dx%d)\n", shot, img.getWidth(), img.getHeight());
    if (zfEd != nullptr)
        for (int pg = 1; pg < zfEd->numPages(); ++pg)
        {
            zfEd->showPage (pg);
            auto im = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
            auto f = juce::File::getCurrentWorkingDirectory().getChildFile (juce::String (shot).replace (".png", "_p" + juce::String (pg + 1) + ".png"));
            f.deleteFile();
            juce::FileOutputStream fo (f);
            juce::PNGImageFormat().writeImageToStream (im, fo);
        }
    return ok;
}

int main()
{
    juce::ScopedJuceInitialiser_GUI init;
    bool ok = true;
    ok &= runPlugin<FastVocalControlProcessor>   ("ZF - FASTVOCALCONTROL",  "shot_fastvocalcontrol.png");
    ok &= runPlugin<RealVocalCompProcessor>      ("ZF - REALVOCALCOMP",     "shot_realvocalcomp.png");
    ok &= runPlugin<CleanVocalEqProcessor>       ("ZF - CLEANVOCALEQ",      "shot_cleanvocaleq.png");
    ok &= runPlugin<SouthsideCompProcessor>      ("ZF - SOUTHSIDECOMP",     "shot_southsidecomp.png");
    ok &= runPlugin<HustlersDistorsionProcessor> ("ZF - HUSTLERSDISTORSION","shot_hustlersdistorsion.png");
    zfc::setTheme (zfc::blueTheme);
    ok &= runPlugin<HustleQualizerProcessor>     ("ZF - HUSTLEQUALIZER",    "shot_hustlequalizer.png");
    ok &= runPlugin<SatuniqueProcessor>          ("ZF - SATUNIQUE",         "shot_satunique.png");
    ok &= runPlugin<MultipleModuleProcessor>     ("ZF - MULTIPLEMODULE",    "shot_multiplemodule.png");
    ok &= runPlugin<JadeChoirProcessor>          ("ZF - JADECHOIR",         "shot_jadechoir.png");
    ok &= runPlugin<NebulaProcessor>             ("ZF - NEBULA",            "shot_nebula.png");
    ok &= runPlugin<DustMachineProcessor>        ("ZF - DUSTMACHINE",       "shot_dustmachine.png");
    ok &= runPlugin<TurntablistProcessor>        ("ZF - TURNTABLIST",       "shot_turntablist.png");
    ok &= runPlugin<HustleGraphicProcessor>      ("ZF - HUSTLEQUALIZER",    "shot_hustlegraphic.png");
    ok &= runPlugin<ReverseVerbProcessor>       ("ZF - REVERSEVERB", "shot_reverseverb.png");
    ok &= runPlugin<SnareBuildProcessor>        ("ZF - SNAREBUILD", "shot_snarebuild.png");
    ok &= runPlugin<FilterSweepProcessor>       ("ZF - FILTERSWEEP", "shot_filtersweep.png");
    ok &= runPlugin<DarkVerbProcessor>          ("ZF - DARKVERB", "shot_darkverb.png");
    ok &= runPlugin<HatRollerProcessor>         ("ZF - HATROLLER", "shot_hatroller.png");
    ok &= runPlugin<DustKeysProcessor>          ("ZF - DUSTKEYS", "shot_dustkeys.png");
    ok &= runPlugin<DrumlessBoxProcessor>       ("ZF - DRUMLESSBOX", "shot_drumlessbox.png");
    ok &= runPlugin<ChopShopProcessor>          ("ZFIVECHOPPER", "shot_chopshop.png");
    ok &= runPlugin<CrateDiggerProcessor>       ("ZF - CRATEDIGGER", "shot_cratedigger.png");
    ok &= runPlugin<VintageKeysProcessor>       ("ZF - VINTAGEKEYS", "shot_vintagekeys.png");
    ok &= runPlugin<DustPadProcessor>           ("ZF - DUSTPAD", "shot_dustpad.png");
    ok &= runPlugin<ReeseBassProcessor>         ("ZF - REESEBASS", "shot_reesebass.png");
    ok &= runPlugin<ChordMachineProcessor>      ("ZF - CHORDMACHINE", "shot_chordmachine.png");
    ok &= runPlugin<VocalEqProcessor>            ("ZF - CLEANVOCALEQ v2", "shot_vocaleq2.png");
    // REVERSEVERB: exportar la succion a WAV
    {
        ReverseVerbProcessor rv; rv.enableAllBuses(); rv.setPlayConfigDetails (2, 2, 48000.0, 480); rv.prepareToPlay (48000.0, 480);
        juce::AudioBuffer<float> v (2, 48000 * 8); makeVoice (v, 48000.0);
        juce::MidiBuffer mm;
        for (int pos = 0; pos + 480 <= v.getNumSamples(); pos += 480) { juce::AudioBuffer<float> sub (v.getArrayOfWritePointers(), 2, pos, 480); rv.processBlock (sub, mm); }
        juce::String err;
        for (int wetOnly = 0; wetOnly < 2; ++wetOnly)
        {
            auto f = rv.renderSelection (wetOnly == 1, err);
            std::printf ("REVERSEVERB export %s: %s %s (%lld bytes)\n", wetOnly ? "solo reverb" : "con voz", f.existsAsFile() ? "OK" : "FALLA", err.toRawUTF8(), (long long) f.getSize());
            ok &= f.existsAsFile();
            if (f.existsAsFile()) f.copyFileTo (juce::File::getCurrentWorkingDirectory().getChildFile (wetOnly ? "rv_export_wet.wav" : "rv_export.wav"));
        }
    }
    std::printf ("\n%s\n", ok ? "TODO OK" : "HAY FALLAS");
    return ok ? 0 : 1;
}
