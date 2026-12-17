#pragma once
#include "ZFSynth.h"

// =====================================================================================
//  HUSTLE ABYSS — parametros (todos automatizables desde el DAW)
// =====================================================================================
namespace ab
{
    inline const juce::StringArray& waves1() { static const juce::StringArray s { "Saw", "Square", "Triangle", "Sine", "Pulse", "Supersaw", "Noise" }; return s; }
    inline const juce::StringArray& waves2() { static const juce::StringArray s { "Off", "Saw", "Square", "Triangle", "Sine", "Pulse", "Supersaw", "Noise" }; return s; }
    inline const juce::StringArray& sources() { static const juce::StringArray s { "Analog", "Sample", "Hybrid" }; return s; }
    inline const juce::StringArray& filterTypes() { static const juce::StringArray s { "LP12", "LP24", "LP36", "HP", "BP", "Notch", "Ladder" }; return s; }
    inline const juce::StringArray& lfoWaves() { static const juce::StringArray s { "Sine", "Triangle", "Saw", "Reverse Saw", "Square", "Random Steps", "Sample & Hold" }; return s; }
    inline const juce::StringArray& lfoDests() { static const juce::StringArray s { "Pitch", "Osc Mix", "Cutoff", "Resonance", "Pan", "Volume", "Pulse Width", "Sample Start", "Reverb Send" }; return s; }
    inline const juce::StringArray& divisions() { static const juce::StringArray s { "1/32", "1/16T", "1/16", "1/8T", "1/16.", "1/8", "1/4T", "1/8.", "1/4", "1/2", "1 Bar", "2 Bars", "4 Bars" }; return s; }
    inline double divBeats (int i) { static const double d[] = { 0.125, 1.0 / 6.0, 0.25, 1.0 / 3.0, 0.375, 0.5, 2.0 / 3.0, 0.75, 1, 2, 4, 8, 16 }; return d[juce::jlimit (0, 12, i)]; }
    inline const juce::StringArray& instruments()
    {
        static const juce::StringArray s { "Rhodes", "Dark EP", "Felt Piano", "Grand Piano", "Music Box", "Celesta Glass", "Tubular Bell", "Wood Mallet", "Cathedral Organ",
                                           "String Ensemble", "Choir Aah", "Ghost Vox", "Cinematic Drone", "Air Texture", "Bowed Metal", "Reverse Swell", "Deep Sub", "808 Tone",
                                           "Dark Harp", "Glass Pad", "User WAV" };
        return s;
    }
    constexpr int numInstruments = 20;   // generados; el 20 es el WAV del usuario
    constexpr int userInstrument = 20;

    inline const juce::StringArray& fxNames() { static const juce::StringArray s { "Distortion", "Saturation", "Tape", "Bitcrusher", "Chorus", "Phaser", "Flanger", "Stereo Delay", "Ping-Pong", "Reverb", "Convolution", "Width", "EQ", "Compressor", "Transient" }; return s; }
    inline const juce::StringArray& fxIds() { static const juce::StringArray s { "dist", "sat", "tape", "crush", "chorus", "phaser", "flanger", "delay", "pingpong", "reverb", "conv", "width", "eq", "comp", "trans" }; return s; }
    constexpr int numFx = 15;
    inline const juce::StringArray& irNames() { static const juce::StringArray s { "Black Cathedral", "Iron Plate", "Small Room", "Haunted Hall", "Rusted Spring", "Reverse Bloom" }; return s; }

    inline const juce::StringArray& macroTargets()
    {
        static const juce::StringArray s { "None", "Cutoff (All)", "Cutoff A", "Cutoff B", "Cutoff C", "Resonance (All)", "Filter Drive", "Osc Mix", "Detune", "Noise Level",
                                           "Drift", "LFO Depth", "LFO Rate", "Attack", "Release", "Sample Start", "Layer B Volume", "Layer C Volume", "Distortion Drive",
                                           "Saturation", "Tape", "Bitcrush Mix", "Chorus Mix", "Phaser Mix", "Delay Mix", "Reverb Mix", "Width", "Glide", "Pitch Wobble", "Sub Level" };
        return s;
    }
    constexpr int numMacroTargets = 30;
    inline const juce::StringArray& seqDests() { static const juce::StringArray s { "Cutoff", "Pitch", "Volume", "Pan", "Osc Mix", "Reverb Send" }; return s; }
    inline const juce::StringArray& arpModes() { static const juce::StringArray s { "Up", "Down", "Up/Down", "Random", "Chord", "As Played" }; return s; }
    inline const juce::StringArray& arpVel() { static const juce::StringArray s { "As Played", "Fixed", "Accent 1-3", "Accent 1-4", "Ramp Up", "Ramp Down" }; return s; }

    inline juce::String L (int layer, const char* id) { return juce::String::charToString ((juce::juce_wchar) ('a' + layer)) + "_" + id; }

    inline void addLayer (zf::Layout& l, int i)
    {
        using namespace zf;
        const juce::String n = juce::String::charToString ((juce::juce_wchar) ('A' + i)) + " ";
        auto pct = [&] (const char* id, const char* name, float def) { l.add (pFloat (L (i, id), n + name, { 0.0f, 100.0f, 0.1f }, def, "%", 0)); };
        l.add (pBool (L (i, "on"), n + "On", i == 0));
        l.add (pBool (L (i, "solo"), n + "Solo", false));
        l.add (pBool (L (i, "mute"), n + "Mute", false));
        l.add (pFloat (L (i, "vol"), n + "Volume", { -60.0f, 6.0f, 0.1f }, -6.0f, "dB"));
        l.add (pFloat (L (i, "pan"), n + "Pan", { -100.0f, 100.0f, 1.0f }, 0.0f, "", 0));
        l.add (pChoice (L (i, "oct"), n + "Octave", { "-3", "-2", "-1", "0", "+1", "+2", "+3" }, 3));
        l.add (pFloat (L (i, "semi"), n + "Semitone", { -12.0f, 12.0f, 1.0f }, 0.0f, "st", 0));
        l.add (pFloat (L (i, "fine"), n + "Fine", { -100.0f, 100.0f, 1.0f }, 0.0f, "ct", 0));
        l.add (pChoice (L (i, "src"), n + "Source", sources(), 0));
        l.add (pChoice (L (i, "w1"), n + "Osc 1 Wave", waves1(), 0));
        l.add (pChoice (L (i, "w2"), n + "Osc 2 Wave", waves2(), 0));
        l.add (pFloat (L (i, "o2semi"), n + "Osc 2 Semi", { -24.0f, 24.0f, 1.0f }, 0.0f, "st", 0));
        l.add (pFloat (L (i, "o2fine"), n + "Osc 2 Fine", { -50.0f, 50.0f, 1.0f }, 7.0f, "ct", 0));
        pct ("omix", "Osc Mix", 50);
        pct ("pw", "Pulse Width", 50);
        l.add (pChoice (L (i, "uni"), n + "Unison", { "1", "2", "3", "4", "5", "6", "7" }, 0));
        pct ("det", "Detune", 20);
        pct ("spread", "Stereo Spread", 50);
        pct ("sub", "Sub Osc", 0);
        pct ("noise", "Noise", 0);
        pct ("drift", "Analog Drift", 15);
        l.add (pChoice (L (i, "phase"), n + "Osc Phase", { "Free", "Reset", "Random" }, 0));
        l.add (pChoice (L (i, "smp"), n + "Sample", instruments(), 0));
        pct ("smpStart", "Sample Start", 0);
        pct ("smpEnd", "Sample End", 100);
        l.add (pBool (L (i, "smpRev"), n + "Sample Reverse", false));
        l.add (pBool (L (i, "smpLoop"), n + "Sample Loop", true));
        pct ("smpMix", "Sample Level", 70);
        l.add (pChoice (L (i, "smpRoot"), n + "User Root", { "C1", "C2", "C3", "C4", "C5", "C6" }, 3));
        l.add (pChoice (L (i, "ftype"), n + "Filter Type", filterTypes(), 1));
        l.add (pFloat (L (i, "cut"), n + "Cutoff", rangeSkew (20.0f, 20000.0f, 1000.0f), 12000.0f, "Hz", 0));
        pct ("res", "Resonance", 15);
        pct ("drive", "Filter Drive", 0);
        pct ("kt", "Key Tracking", 50);
        l.add (pFloat (L (i, "fenv"), n + "Filter Env", { -100.0f, 100.0f, 0.1f }, 0.0f, "%", 0));
        pct ("fvel", "Filter Velocity", 20);
        l.add (pFloat (L (i, "aA"), n + "Attack", rangeSkew (0.0f, 10000.0f, 400.0f), 4.0f, "ms", 0));
        l.add (pFloat (L (i, "aD"), n + "Decay", rangeSkew (1.0f, 10000.0f, 600.0f), 400.0f, "ms", 0));
        pct ("aS", "Sustain", 80);
        l.add (pFloat (L (i, "aR"), n + "Release", rangeSkew (1.0f, 12000.0f, 800.0f), 350.0f, "ms", 0));
        l.add (pFloat (L (i, "fA"), n + "Filter Attack", rangeSkew (0.0f, 10000.0f, 400.0f), 4.0f, "ms", 0));
        l.add (pFloat (L (i, "fD"), n + "Filter Decay", rangeSkew (1.0f, 10000.0f, 600.0f), 500.0f, "ms", 0));
        pct ("fS", "Filter Sustain", 40);
        l.add (pFloat (L (i, "fR"), n + "Filter Release", rangeSkew (1.0f, 12000.0f, 800.0f), 400.0f, "ms", 0));
        for (int k = 1; k <= 2; ++k)
        {
            const juce::String p = "l" + juce::String (k), nm = n + "LFO " + juce::String (k) + " ";
            l.add (pChoice (L (i, (p + "W").toRawUTF8()), nm + "Wave", lfoWaves(), 0));
            l.add (pFloat (L (i, (p + "Rate").toRawUTF8()), nm + "Rate", rangeSkew (0.02f, 30.0f, 2.0f), k == 1 ? 3.0f : 0.25f, "Hz", 2));
            l.add (pBool (L (i, (p + "Sync").toRawUTF8()), nm + "Sync", false));
            l.add (pChoice (L (i, (p + "Div").toRawUTF8()), nm + "Division", divisions(), 8));
            l.add (pFloat (L (i, (p + "Depth").toRawUTF8()), nm + "Depth", { 0.0f, 100.0f, 0.1f }, 0.0f, "%", 0));
            l.add (pChoice (L (i, (p + "Dest").toRawUTF8()), nm + "Destination", lfoDests(), k == 1 ? 0 : 2));
            l.add (pFloat (L (i, (p + "Fade").toRawUTF8()), nm + "Fade", { 0.0f, 5000.0f, 1.0f }, 0.0f, "ms", 0));
            l.add (pBool (L (i, (p + "Retrig").toRawUTF8()), nm + "Retrigger", true));
            l.add (pFloat (L (i, (p + "Phase").toRawUTF8()), nm + "Phase", { 0.0f, 360.0f, 1.0f }, 0.0f, "deg", 0));
        }
        pct ("sendD", "Delay Send", 0);
        pct ("sendR", "Reverb Send", 0);
    }

    inline zf::Layout makeLayout()
    {
        using namespace zf;
        Layout l;
        for (int i = 0; i < 3; ++i) addLayer (l, i);
        // voz / interpretacion
        l.add (pFloat ("master", "Master Volume", { -40.0f, 6.0f, 0.1f }, -4.0f, "dB"));
        l.add (pChoice ("voices", "Voices", { "8", "16", "32", "64" }, 1));
        l.add (pChoice ("polyMode", "Voice Mode", { "Poly", "Mono", "Legato" }, 0));
        l.add (pFloat ("glide", "Glide", rangeSkew (0.0f, 2000.0f, 200.0f), 0.0f, "ms", 0));
        l.add (pChoice ("bend", "Bend Range", { "1", "2", "3", "5", "7", "12", "24" }, 1));
        l.add (pFloat ("velSens", "Velocity Sens", { 0.0f, 100.0f, 1.0f }, 70.0f, "%", 0));
        l.add (pChoice ("mwDest", "Mod Wheel", { "Vibrato", "Movement Macro", "Cutoff", "Texture Macro" }, 0));
        l.add (pFloat ("pitchWheel", "Pitch Wheel", { -1.0f, 1.0f, 0.001f }, 0.0f, "", 2));
        l.add (pFloat ("modWheel", "Mod Wheel Value", { 0.0f, 1.0f, 0.001f }, 0.0f, "", 2));
        // efectos
        auto fxp = [&] (const char* id, const char* name, juce::NormalisableRange<float> r, float def, const char* unit, int dec = 0) { l.add (pFloat (id, name, r, def, unit, dec)); };
        for (int f = 0; f < numFx; ++f)
        {
            const auto id = fxIds()[f]; const auto nm = fxNames()[f];
            l.add (pBool (id + "_on", nm + " On", false));
            l.add (pFloat (id + "_mix", nm + " Mix", { 0.0f, 100.0f, 0.1f }, (f == 7 || f == 8 || f == 9 || f == 10) ? 25.0f : 100.0f, "%", 0));
            l.add (pFloat (id + "_out", nm + " Output", { -18.0f, 12.0f, 0.1f }, 0.0f, "dB"));
        }
        fxp ("dist_drive", "Distortion Drive", { 0.0f, 100.0f, 0.1f }, 35, "%"); fxp ("dist_tone", "Distortion Tone", rangeSkew (400.0f, 16000.0f, 3000.0f), 5000, "Hz");
        fxp ("sat_amount", "Saturation Amount", { 0.0f, 100.0f, 0.1f }, 30, "%");
        fxp ("tape_drive", "Tape Drive", { 0.0f, 100.0f, 0.1f }, 30, "%"); fxp ("tape_wow", "Tape Wow", { 0.0f, 100.0f, 0.1f }, 25, "%");
        fxp ("crush_bits", "Bitcrush Bits", { 2.0f, 16.0f, 0.1f }, 10, "bit", 1); fxp ("crush_rate", "Bitcrush Downsample", { 1.0f, 40.0f, 0.1f }, 4, "x", 1);
        fxp ("chorus_rate", "Chorus Rate", rangeSkew (0.05f, 8.0f, 0.8f), 0.6f, "Hz", 2); fxp ("chorus_depth", "Chorus Depth", { 0.0f, 100.0f, 0.1f }, 40, "%");
        fxp ("phaser_rate", "Phaser Rate", rangeSkew (0.02f, 6.0f, 0.5f), 0.3f, "Hz", 2); fxp ("phaser_depth", "Phaser Depth", { 0.0f, 100.0f, 0.1f }, 60, "%"); fxp ("phaser_fb", "Phaser Feedback", { 0.0f, 95.0f, 0.1f }, 40, "%");
        fxp ("flanger_rate", "Flanger Rate", rangeSkew (0.02f, 6.0f, 0.4f), 0.2f, "Hz", 2); fxp ("flanger_depth", "Flanger Depth", { 0.0f, 100.0f, 0.1f }, 50, "%"); fxp ("flanger_fb", "Flanger Feedback", { -95.0f, 95.0f, 0.1f }, 45, "%");
        l.add (pChoice ("delay_div", "Delay Time", divisions(), 7)); fxp ("delay_fb", "Delay Feedback", { 0.0f, 95.0f, 0.1f }, 35, "%"); fxp ("delay_tone", "Delay Tone", rangeSkew (500.0f, 16000.0f, 3500.0f), 4500, "Hz");
        l.add (pChoice ("pingpong_div", "Ping-Pong Time", divisions(), 5)); fxp ("pingpong_fb", "Ping-Pong Feedback", { 0.0f, 95.0f, 0.1f }, 40, "%");
        fxp ("reverb_size", "Reverb Size", { 0.0f, 100.0f, 0.1f }, 70, "%"); fxp ("reverb_damp", "Reverb Damping", { 0.0f, 100.0f, 0.1f }, 45, "%");
        l.add (pChoice ("conv_ir", "Convolution Space", irNames(), 0));
        fxp ("width_amount", "Stereo Width", { 0.0f, 200.0f, 0.1f }, 130, "%");
        fxp ("eq_low", "EQ Low", { -15.0f, 15.0f, 0.1f }, 0, "dB", 1); fxp ("eq_mid", "EQ Mid", { -15.0f, 15.0f, 0.1f }, 0, "dB", 1);
        fxp ("eq_midf", "EQ Mid Freq", rangeSkew (150.0f, 8000.0f, 1000.0f), 900, "Hz"); fxp ("eq_high", "EQ High", { -15.0f, 15.0f, 0.1f }, 0, "dB", 1);
        fxp ("comp_thr", "Comp Threshold", { -40.0f, 0.0f, 0.1f }, -14, "dB", 1); fxp ("comp_ratio", "Comp Ratio", { 1.0f, 20.0f, 0.1f }, 3, ":1", 1);
        fxp ("trans_attack", "Transient Attack", { -100.0f, 100.0f, 0.1f }, 20, "%"); fxp ("trans_sustain", "Transient Sustain", { -100.0f, 100.0f, 0.1f }, 0, "%");
        // macros
        const char* mn[] = { "Tone", "Movement", "Space", "Texture" };
        for (int m = 0; m < 4; ++m)
        {
            l.add (pFloat ("m" + juce::String (m + 1), juce::String ("Macro ") + mn[m], { 0.0f, 100.0f, 0.1f }, 0.0f, "%", 0));
            for (int s = 0; s < 3; ++s)
            {
                l.add (pChoice ("m" + juce::String (m + 1) + "t" + juce::String (s + 1), juce::String (mn[m]) + " Target " + juce::String (s + 1), macroTargets(), 0));
                l.add (pFloat ("m" + juce::String (m + 1) + "a" + juce::String (s + 1), juce::String (mn[m]) + " Amount " + juce::String (s + 1), { -100.0f, 100.0f, 0.1f }, 50.0f, "%", 0));
            }
        }
        // arpegiador
        l.add (pBool ("arp_on", "Arp On", false));
        l.add (pChoice ("arp_mode", "Arp Mode", arpModes(), 0));
        l.add (pChoice ("arp_oct", "Arp Octaves", { "1", "2", "3", "4" }, 0));
        l.add (pChoice ("arp_rate", "Arp Rate", divisions(), 2));
        fxp ("arp_gate", "Arp Gate", { 5.0f, 100.0f, 0.1f }, 60, "%");
        fxp ("arp_swing", "Arp Swing", { 0.0f, 75.0f, 0.1f }, 0, "%");
        l.add (pChoice ("arp_vel", "Arp Velocity", arpVel(), 0));
        l.add (pBool ("arp_latch", "Arp Latch", false));
        // secuenciador de modulacion
        l.add (pBool ("seq_on", "Seq On", false));
        l.add (pChoice ("seq_dest", "Seq Destination", seqDests(), 0));
        l.add (pChoice ("seq_rate", "Seq Rate", divisions(), 2));
        fxp ("seq_swing", "Seq Swing", { 0.0f, 75.0f, 0.1f }, 0, "%");
        fxp ("seq_depth", "Seq Depth", { 0.0f, 100.0f, 0.1f }, 50, "%");
        fxp ("seq_accent", "Seq Step Velocity", { 0.0f, 100.0f, 0.1f }, 0, "%");
        l.add (pChoice ("seq_len", "Seq Length", { "1","2","3","4","5","6","7","8","9","10","11","12","13","14","15","16" }, 15));
        fxp ("seq_glide", "Seq Smooth", { 0.0f, 100.0f, 0.1f }, 10, "%");
        for (int s = 0; s < 16; ++s)
        {
            l.add (pFloat ("seq_v" + juce::String (s), "Seq Step " + juce::String (s + 1), { -100.0f, 100.0f, 0.1f }, (s % 4 == 0) ? 80.0f : (s % 2 == 0 ? 30.0f : -20.0f), "%", 0));
            l.add (pBool ("seq_g" + juce::String (s), "Seq Gate " + juce::String (s + 1), true));
            l.add (pFloat ("seq_a" + juce::String (s), "Seq Velocity " + juce::String (s + 1), { 0.0f, 100.0f, 0.1f }, (s % 4 == 0) ? 100.0f : 70.0f, "%", 0));
        }
        return l;
    }
}
