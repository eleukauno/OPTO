#include "Processor.h"
#include "Editor.h"

using namespace zf;

// ------------------------------------------------------------------ tablas de onda
void vv::Wavetables::build()
{
    data.assign ((size_t) kTables * kFrames * kMips * N, 0.0f);
    juce::dsp::FFT fft (11);
    std::vector<float> buf ((size_t) N * 2);
    auto vowelAmp = [] (int frame, float hz)
    {
        static const float F[5][3] = { { 730, 1090, 2440 }, { 530, 1840, 2480 }, { 300, 2300, 3000 }, { 570, 840, 2410 }, { 330, 870, 2240 } };
        static const float G[3] = { 1.0f, 0.6f, 0.3f };
        const float pos = (float) frame / (kFrames - 1) * 4.0f; const int a = juce::jmin (3, (int) pos); const float t = pos - (float) a;
        float s = 0.02f;
        for (int k = 0; k < 3; ++k)
        {
            const float f = F[a][k] + (F[a + 1][k] - F[a][k]) * t, bw = 90.0f + f * 0.06f;
            s += G[k] * std::exp (-0.5f * std::pow ((hz - f) / bw, 2.0f));
        }
        return s;
    };
    for (int tb = 0; tb < kTables; ++tb)
        for (int fr = 0; fr < kFrames; ++fr)
        {
            const float x = (float) fr / (kFrames - 1);
            std::array<float, 513> amp {};
            juce::Random rnd (1000 + tb * 31 + fr);
            for (int h = 1; h <= 512; ++h)
            {
                float a = 0;
                switch (tb)
                {
                    case 0: // glass: casi seno que se abre a armonicos campanosos
                        a = std::pow ((float) h, -2.2f + 1.1f * x) * ((h == 3 || h == 5 || h == 8 || h == 12) ? 1.0f + 3.0f * x : 1.0f); break;
                    case 1: // vocal: envolvente de formantes que recorre a-e-i-o-u
                        a = vowelAmp (fr, (float) h * 220.0f) * std::pow ((float) h, -0.45f); break;
                    case 2: // metal: parciales altos que crecen
                        a = std::pow ((float) h, -1.0f) * (0.3f + rnd.nextFloat() * (0.4f + 1.4f * x)) * (h > 6 ? 0.4f + x : 1.0f); break;
                    case 3: // hollow: solo impares, se vuelve mas brillante
                        a = (h % 2 == 1) ? std::pow ((float) h, -1.9f + 0.9f * x) : 0.0f; break;
                    case 4: // digital: espectro tipo sync con pico movil
                    {
                        const float peak = 2.0f + x * 14.0f; const float d = ((float) h - peak) * juce::MathConstants<float>::pi * 0.5f;
                        a = (std::abs (d) < 1e-4f ? 1.0f : std::abs (std::sin (d) / d)) * std::pow ((float) h, -0.6f) + std::pow ((float) h, -1.0f) * 0.25f; break;
                    }
                    default: // organo aditivo: registros de drawbars
                    {
                        static const int harm[9] = { 1, 2, 3, 4, 6, 8, 10, 12, 16 };
                        static const float reg[8][9] = { { 8, 8, 8, 0, 0, 0, 0, 0, 0 }, { 8, 8, 0, 6, 0, 0, 0, 0, 0 }, { 6, 8, 4, 0, 3, 0, 0, 0, 0 }, { 8, 8, 8, 8, 0, 4, 0, 0, 0 },
                                                          { 8, 0, 8, 0, 0, 0, 6, 0, 0 }, { 8, 6, 8, 6, 5, 4, 3, 2, 1 }, { 4, 8, 4, 8, 4, 8, 0, 4, 0 }, { 8, 8, 8, 8, 8, 8, 8, 8, 8 } };
                        for (int k = 0; k < 9; ++k) if (harm[k] == h) a = reg[fr][k] / 8.0f / std::sqrt ((float) h);
                        break;
                    }
                }
                amp[(size_t) h] = a;
            }
            float peak0 = 1.0f;
            for (int m = 0; m < kMips; ++m)
            {
                const int maxH = 512 >> m;
                std::fill (buf.begin(), buf.end(), 0.0f);
                for (int h = 1; h <= maxH && h < N / 2; ++h) { buf[(size_t) h * 2] = 0.0f; buf[(size_t) h * 2 + 1] = -amp[(size_t) h]; }
                fft.performRealOnlyInverseTransform (buf.data());
                float* dst = data.data() + (size_t) (((tb * kFrames + fr) * kMips + m) * N);
                if (m == 0) { peak0 = 1e-9f; for (int i = 0; i < N; ++i) peak0 = juce::jmax (peak0, std::abs (buf[(size_t) i])); }
                for (int i = 0; i < N; ++i) dst[i] = buf[(size_t) i] / peak0 * 0.9f;
            }
        }
}

// ------------------------------------------------------------------ parametros
Layout VelvetProcessor::layout()
{
    Layout l;
    for (int e = 0; e < vv::kEng; ++e)
    {
        const juce::String id = vv::engId (e), nm = juce::String (vv::engName (e)).toLowerCase().replaceSection (0, 1, juce::String (vv::engName (e)).substring (0, 1)) + " ";
        l.add (pBool (id + "On", nm + "On", e == 0));
        l.add (pChoice (id + "Type", nm + "Model", vv::engTypes (e), 0));
        l.add (pFloat (id + "Tune", nm + "Tune", { -24.0f, 24.0f, 0.01f }, 0.0f, "st", 2));
        l.add (pFloat (id + "Det", nm + "Detune", { 0.0f, 100.0f, 0.1f }, 12.0f, "ct", 1));
        l.add (pFloat (id + "Uni", nm + "Unison", { 1.0f, 7.0f, 1.0f }, 1.0f, "", 0));
        l.add (pFloat (id + "Level", nm + "Level", { 0.0f, 100.0f, 0.1f }, 70.0f, "%", 0));
        l.add (pFloat (id + "Pan", nm + "Pan", { -100.0f, 100.0f, 0.1f }, 0.0f, "", 0));
        for (int k = 0; k < 3; ++k)
            l.add (pFloat (id + "X" + juce::String (k + 1), nm + juce::String (vv::extraName (e, k)).toLowerCase(), { 0.0f, 100.0f, 0.1f }, e == 1 ? (k == 0 ? 45.0f : k == 1 ? 40.0f : 20.0f) : (e == 2 && k == 0 ? 30.0f : 0.0f), "%", 0));
    }
    l.add (pChoice ("an2Wave", "Analog Osc 2", { "Off", "Saw", "Square", "Triangle", "Sine" }, 0));
    l.add (pFloat ("an2Semi", "Analog Osc 2 Semi", { -24.0f, 24.0f, 1.0f }, 12.0f, "st", 0));
    l.add (pFloat ("an2Mix", "Analog Osc 2 Mix", { 0.0f, 100.0f, 0.1f }, 40.0f, "%", 0));
    l.add (pFloat ("elNoise", "Electric Mech Noise", { 0.0f, 100.0f, 0.1f }, 20.0f, "%", 0));
    l.add (pFloat ("elVelT", "Electric Velocity Timbre", { 0.0f, 100.0f, 0.1f }, 60.0f, "%", 0));
    l.add (pChoice ("dgRatio", "Digital FM Ratio", { "0.5", "1", "1.5", "2", "3", "3.5", "4", "5", "7", "9" }, 4));
    l.add (pFloat ("ogStart", "Organic Sample Start", { 0.0f, 90.0f, 0.1f }, 0.0f, "%", 0));

    l.add (pFloat ("master", "Master", { -36.0f, 6.0f, 0.1f }, -6.0f, "dB", 1));
    l.add (pFloat ("trim", "Preset Level", { -24.0f, 24.0f, 0.1f }, 0.0f, "dB", 1));
    l.add (pFloat ("voices", "Voices", { 1.0f, 32.0f, 1.0f }, 16.0f, "", 0));
    l.add (pChoice ("mode", "Voice Mode", { "Poly", "Mono", "Legato" }, 0));
    l.add (pFloat ("glide", "Glide", rangeSkew (0.0f, 2000.0f, 200.0f), 0.0f, "ms", 0));
    l.add (pFloat ("bendRange", "Bend Range", { 1.0f, 24.0f, 1.0f }, 2.0f, "st", 0));
    l.add (pFloat ("velSens", "Velocity Sensitivity", { 0.0f, 100.0f, 0.1f }, 70.0f, "%", 0));
    l.add (pFloat ("morph", "Velvet Morph", { 0.0f, 100.0f, 0.1f }, 50.0f, "%", 0));
    l.add (pChoice ("morphPair", "Morph Pair", vv::morphPairs(), 0));
    l.add (pFloat ("hTime", "Humanize Timing", { 0.0f, 100.0f, 0.1f }, 0.0f, "%", 0));
    l.add (pFloat ("hVelo", "Humanize Velocity", { 0.0f, 100.0f, 0.1f }, 0.0f, "%", 0));
    l.add (pFloat ("hTune", "Humanize Tune", { 0.0f, 100.0f, 0.1f }, 0.0f, "%", 0));
    l.add (pFloat ("dark", "Dark Color", { 0.0f, 100.0f, 0.1f }, 0.0f, "%", 0));
    l.add (pFloat ("crRange", "Chord Resonance Range", { 0.0f, 100.0f, 0.1f }, 40.0f, "%", 0));
    l.add (pFloat ("crMix", "Chord Resonance Mix", { 0.0f, 100.0f, 0.1f }, 0.0f, "%", 0));
    l.add (pFloat ("texMix", "Infinite Texture Mix", { 0.0f, 100.0f, 0.1f }, 0.0f, "%", 0));
    l.add (pFloat ("texRate", "Infinite Texture Motion", { 0.0f, 100.0f, 0.1f }, 40.0f, "%", 0));

    l.add (pBool ("fOn", "Filter On", true));
    l.add (pChoice ("fType", "Filter Type", vv::filterTypes(), 1));
    l.add (pFloat ("fCut", "Cutoff", rangeSkew (20.0f, 20000.0f, 1200.0f), 8000.0f, "Hz", 0));
    l.add (pFloat ("fRes", "Resonance", { 0.0f, 100.0f, 0.1f }, 15.0f, "%", 0));
    l.add (pFloat ("fDrive", "Filter Drive", { 0.0f, 100.0f, 0.1f }, 0.0f, "%", 0));
    l.add (pFloat ("fKey", "Key Track", { 0.0f, 100.0f, 0.1f }, 30.0f, "%", 0));

    l.add (pFloat ("aA", "Attack", rangeSkew (0.0f, 10000.0f, 300.0f), 5.0f, "ms", 0));
    l.add (pFloat ("aD", "Decay", rangeSkew (1.0f, 10000.0f, 600.0f), 400.0f, "ms", 0));
    l.add (pFloat ("aS", "Sustain", { 0.0f, 100.0f, 0.1f }, 80.0f, "%", 0));
    l.add (pFloat ("aR", "Release", rangeSkew (1.0f, 12000.0f, 800.0f), 350.0f, "ms", 0));
    for (int k = 0; k < 2; ++k)
    {
        const juce::String s = juce::String (k + 1);
        l.add (pFloat ("e" + s + "A", "Env " + s + " Attack", rangeSkew (0.0f, 10000.0f, 300.0f), 2.0f, "ms", 0));
        l.add (pFloat ("e" + s + "D", "Env " + s + " Decay", rangeSkew (1.0f, 10000.0f, 600.0f), 600.0f, "ms", 0));
        l.add (pFloat ("e" + s + "S", "Env " + s + " Sustain", { 0.0f, 100.0f, 0.1f }, 20.0f, "%", 0));
        l.add (pFloat ("e" + s + "R", "Env " + s + " Release", rangeSkew (1.0f, 12000.0f, 800.0f), 400.0f, "ms", 0));
        l.add (pFloat ("e" + s + "Amt", "Env " + s + " Amount", { -100.0f, 100.0f, 0.1f }, k == 0 ? 20.0f : 0.0f, "%", 0));
        l.add (pChoice ("e" + s + "Dst", "Env " + s + " Destination", vv::dests(), k == 0 ? vv::dCut : vv::dPos));
        l.add (pChoice ("l" + s + "W", "LFO " + s + " Wave", vv::lfoWaves(), 0));
        l.add (pFloat ("l" + s + "Rate", "LFO " + s + " Rate", rangeSkew (0.01f, 30.0f, 2.0f), k == 0 ? 5.0f : 0.3f, "Hz", 2));
        l.add (pBool ("l" + s + "Sync", "LFO " + s + " Sync", false));
        l.add (pChoice ("l" + s + "Div", "LFO " + s + " Division", vv::divs(), 4));
        l.add (pFloat ("l" + s + "Depth", "LFO " + s + " Depth", { -100.0f, 100.0f, 0.1f }, 0.0f, "%", 1));
        l.add (pFloat ("l" + s + "Fade", "LFO " + s + " Fade", rangeSkew (0.0f, 5000.0f, 800.0f), 0.0f, "ms", 0));
        l.add (pChoice ("l" + s + "Dst", "LFO " + s + " Destination", vv::dests(), k == 0 ? vv::dPitch : vv::dCut));
        l.add (pBool ("l" + s + "Retrig", "LFO " + s + " Retrigger", k == 0));
    }
    l.add (pFloat ("velAmt", "Velocity Mod Amount", { -100.0f, 100.0f, 0.1f }, 25.0f, "%", 0));
    l.add (pChoice ("velDst", "Velocity Mod Destination", vv::dests(), vv::dCut));
    l.add (pFloat ("mwAmt", "Mod Wheel Amount", { -100.0f, 100.0f, 0.1f }, 60.0f, "%", 0));
    l.add (pChoice ("mwDst", "Mod Wheel Destination", vv::dests(), vv::dL1Depth));
    l.add (pFloat ("atAmt", "Aftertouch Amount", { -100.0f, 100.0f, 0.1f }, 30.0f, "%", 0));
    l.add (pChoice ("atDst", "Aftertouch Destination", vv::dests(), vv::dCut));
    for (int k = 0; k < 6; ++k)
    {
        const juce::String s = juce::String (k + 1);
        l.add (pChoice ("m" + s + "Src", "Matrix " + s + " Source", vv::sources(), 0));
        l.add (pChoice ("m" + s + "Dst", "Matrix " + s + " Destination", vv::dests(), 0));
        l.add (pFloat ("m" + s + "Amt", "Matrix " + s + " Amount", { -100.0f, 100.0f, 0.1f }, 0.0f, "%", 0));
    }
    l.add (pFloat ("fxCh", "Chorus", { 0.0f, 100.0f, 0.1f }, 20.0f, "%", 0));
    l.add (pFloat ("fxDly", "Delay", { 0.0f, 100.0f, 0.1f }, 0.0f, "%", 0));
    l.add (pFloat ("fxRev", "Reverb", { 0.0f, 100.0f, 0.1f }, 20.0f, "%", 0));
    l.add (pFloat ("fxSpace", "Space", { 0.0f, 100.0f, 0.1f }, 30.0f, "%", 0));
    l.add (pFloat ("chRate", "Chorus Rate", rangeSkew (0.05f, 8.0f, 0.8f), 0.5f, "Hz", 2));
    l.add (pFloat ("chDepth", "Chorus Depth", { 0.0f, 100.0f, 0.1f }, 45.0f, "%", 0));
    l.add (pChoice ("dlyDiv", "Delay Time", vv::divs(), 3));
    l.add (pFloat ("dlyFb", "Delay Feedback", { 0.0f, 95.0f, 0.1f }, 35.0f, "%", 0));
    l.add (pFloat ("dlyTone", "Delay Tone", rangeSkew (400.0f, 16000.0f, 3000.0f), 4000.0f, "Hz", 0));
    l.add (pFloat ("rvSize", "Reverb Size", { 0.0f, 100.0f, 0.1f }, 60.0f, "%", 0));
    l.add (pFloat ("rvDamp", "Reverb Damping", { 0.0f, 100.0f, 0.1f }, 50.0f, "%", 0));
    l.add (pFloat ("phMix", "Phaser", { 0.0f, 100.0f, 0.1f }, 0.0f, "%", 0));
    l.add (pFloat ("phRate", "Phaser Rate", rangeSkew (0.02f, 6.0f, 0.5f), 0.25f, "Hz", 2));
    l.add (pFloat ("phDepth", "Phaser Depth", { 0.0f, 100.0f, 0.1f }, 60.0f, "%", 0));
    l.add (pFloat ("satAmt", "Saturation", { 0.0f, 100.0f, 0.1f }, 0.0f, "%", 0));
    l.add (pFloat ("distAmt", "Distortion", { 0.0f, 100.0f, 0.1f }, 0.0f, "%", 0));
    l.add (pFloat ("compAmt", "Compression", { 0.0f, 100.0f, 0.1f }, 0.0f, "%", 0));
    l.add (pFloat ("eqLow", "EQ Low", { -12.0f, 12.0f, 0.1f }, 0.0f, "dB", 1));
    l.add (pFloat ("eqHigh", "EQ High", { -12.0f, 12.0f, 0.1f }, 0.0f, "dB", 1));
    l.add (pFloat ("width", "Stereo Width", { 0.0f, 200.0f, 0.1f }, 100.0f, "%", 0));
    return l;
}

namespace
{
    #include "Presets.inc"
}

VelvetProcessor::VelvetProcessor()
    : SynthBase (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true), layout(), "Velvet")
{
    uiScale = 0.8f;
    auto P = [this] (const juce::String& id) { auto* p = apvts.getRawParameterValue (id); jassert (p != nullptr); return p; };
    for (int e = 0; e < vv::kEng; ++e)
    {
        const juce::String id = vv::engId (e);
        ep[e].on = P (id + "On"); ep[e].type = P (id + "Type"); ep[e].tune = P (id + "Tune"); ep[e].det = P (id + "Det"); ep[e].uni = P (id + "Uni");
        ep[e].level = P (id + "Level"); ep[e].pan = P (id + "Pan");
        for (int k = 0; k < 3; ++k) ep[e].x[k] = P (id + "X" + juce::String (k + 1));
    }
    an2Wave = P ("an2Wave"); an2Semi = P ("an2Semi"); an2Mix = P ("an2Mix"); elNoise = P ("elNoise"); elVelT = P ("elVelT"); dgRatio = P ("dgRatio"); ogStart = P ("ogStart");
    master = P ("master"); trim = P ("trim"); voicesP = P ("voices"); modeP = P ("mode"); glide = P ("glide"); bendRange = P ("bendRange"); velSens = P ("velSens");
    morph = P ("morph"); morphPair = P ("morphPair"); hTime = P ("hTime"); hVelo = P ("hVelo"); hTune = P ("hTune"); dark = P ("dark");
    crRange = P ("crRange"); crMix = P ("crMix"); texMix = P ("texMix"); texRate = P ("texRate");
    fOn = P ("fOn"); fType = P ("fType"); fCut = P ("fCut"); fRes = P ("fRes"); fDrive = P ("fDrive"); fKey = P ("fKey");
    aA = P ("aA"); aD = P ("aD"); aS = P ("aS"); aR = P ("aR");
    for (int k = 0; k < 2; ++k)
    {
        const juce::String s = juce::String (k + 1);
        eA[k] = P ("e" + s + "A"); eD[k] = P ("e" + s + "D"); eS[k] = P ("e" + s + "S"); eR[k] = P ("e" + s + "R"); eAmt[k] = P ("e" + s + "Amt"); eDst[k] = P ("e" + s + "Dst");
        lW[k] = P ("l" + s + "W"); lRate[k] = P ("l" + s + "Rate"); lSync[k] = P ("l" + s + "Sync"); lDiv[k] = P ("l" + s + "Div"); lDepth[k] = P ("l" + s + "Depth");
        lFade[k] = P ("l" + s + "Fade"); lDst[k] = P ("l" + s + "Dst"); lRetrig[k] = P ("l" + s + "Retrig");
    }
    velAmt = P ("velAmt"); velDst = P ("velDst"); mwAmt = P ("mwAmt"); mwDst = P ("mwDst"); atAmt = P ("atAmt"); atDst = P ("atDst");
    for (int k = 0; k < 6; ++k) { const juce::String s = juce::String (k + 1); mSrc[k] = P ("m" + s + "Src"); mDst[k] = P ("m" + s + "Dst"); mAmt[k] = P ("m" + s + "Amt"); }
    fxCh = P ("fxCh"); fxDly = P ("fxDly"); fxRev = P ("fxRev"); fxSpace = P ("fxSpace"); chRate = P ("chRate"); chDepth = P ("chDepth"); dlyDiv = P ("dlyDiv");
    dlyFb = P ("dlyFb"); dlyTone = P ("dlyTone"); rvSize = P ("rvSize"); rvDamp = P ("rvDamp"); phMix = P ("phMix"); phRate = P ("phRate"); phDepth = P ("phDepth");
    satAmt = P ("satAmt"); distAmt = P ("distAmt"); compAmt = P ("compAmt"); eqLow = P ("eqLow"); eqHigh = P ("eqHigh"); width = P ("width");
    keepOnPreset = { "master", "bendRange", "voices" };

    for (auto* line : velvetPresetLines)
    {
        auto parts = juce::StringArray::fromTokens (line, "|", "");
        if (parts.size() < 4) continue;
        FactoryPreset f; f.category = parts[0]; f.name = parts[1];
        for (auto& kv : juce::StringArray::fromTokens (parts[3], ";", ""))
            if (kv.containsChar ('=')) f.values.push_back ({ kv.upToFirstOccurrenceOf ("=", false, false), kv.fromFirstOccurrenceOf ("=", false, false).getFloatValue() });
        factory.push_back (std::move (f));
        meta.push_back ({ parts[2] });
    }
    wt.build();
    // orden del rack: color -> dinamica -> modulacion -> tiempo -> ancho
    const int ord[] = { 1, 0, 12, 13, 5, 4, 7, 9, 11, 2, 3, 6, 8, 10, 14 };
    for (int i = 0; i < ab::numFx; ++i) rack.order[(size_t) i] = ord[i];
    for (int i = 0; i < vv::kVoices; ++i) voices[i].seed = 1234u + (juce::uint32) i * 7919u;
    if (! factory.empty()) { applyFactory (0); currentProgram = 0; }
}

juce::StringArray VelvetProcessor::categories() const
{
    juce::StringArray c; for (auto& f : factory) if (! c.contains (f.category)) c.add (f.category);
    return c;
}

void VelvetProcessor::requestSamples()
{
    if (B (ep[3].on)) bank.request (vv::organicInstrument (I (ep[3].type)));
}

void VelvetProcessor::loadPreset (int i)
{
    if (! juce::isPositiveAndBelow (i, (int) factory.size())) return;
    // fundido corto para cambiar sin clicks: el audio se apaga, se aplica y vuelve
    allOff (true);
    applyFactory (i); currentProgram = i;
    fadeGain = 0.0f; fadeState = 2;
    requestSamples();
}

void VelvetProcessor::prepareToPlay (double s, int block)
{
    fs = s; maxBlock = juce::jmax (16, block);
    bus.setSize (2, maxBlock);
    rack.prepare (fs, maxBlock);
    for (auto& v : voices) { v.amp.kill(); v.e1.kill(); v.e2.kill(); v.delaySamples = 0; v.note = -1; }
    for (auto& c : combs) { c.b.assign ((size_t) (fs / 25.0) + 8, 0.0f); c.w = 0; c.gain = c.target = 0; c.lp = 0; }
    for (auto& t : texBuf) t.assign ((size_t) (fs * 3.0), 0.0f);
    texW = 0; for (auto& g : grains) g.on = false;
    heldVel.fill (0);
    for (int i = 0; i < 8; ++i) bank.request (vv::organicInstrument (i));
    smMaster = -1;
}

void VelvetProcessor::allOff (bool hard)
{
    for (auto& v : voices)
    {
        v.gate = false; v.sustained = false;
        if (hard) { v.amp.kill(); v.e1.kill(); v.e2.kill(); v.delaySamples = 0; v.note = -1; }
        else { v.amp.off(); v.e1.off(); v.e2.off(); }
    }
    monoStack.clear(); heldVel.fill (0);
}

void VelvetProcessor::startVoice (vv::Voice& v, int note, float vel, bool retrig)
{
    const float hv = F (hVelo) / 100.0f, ht = F (hTune) / 100.0f, htime = F (hTime) / 100.0f;
    v.note = note; v.velRaw = vel;
    v.vel = juce::jlimit (0.05f, 1.0f, vel * (1.0f + (nextRand() - 0.5f) * hv * 0.45f));
    v.gate = true; v.sustained = false; v.age = ++ageCounter;
    v.pitchTarget = (float) note;
    const bool glideOn = F (glide) > 0.5f && (I (modeP) != 0 || activeVoices.load() > 0);
    v.pitch = glideOn ? lastPitch : (float) note;
    lastPitch = (float) note;
    v.humTune = (nextRand() - 0.5f) * ht * 0.3f;     // semitonos (hasta +-15 cents)
    v.randVal = nextRand() * 2.0f - 1.0f;
    v.delaySamples = retrig ? (int) (nextRand() * htime * 0.03 * fs) : 0;
    if (retrig || v.amp.stage == 0)
    {
        if (v.amp.stage == 0) { for (auto& s : v.svf) s.reset(); for (auto& z : v.lad) z = 0; }
        v.amp.on(); v.e1.on(); v.e2.on();
        for (int k = 0; k < 2; ++k) if (B (lRetrig[k])) { v.lph[k] = 0; }
        v.lfade = 0;
        // fases: analogico libre (como un sinte real), electrico y digital desde cero (ataque consistente)
        for (int u = 0; u < 7; ++u) { v.uniVar[u] = nextRand() * 2.0f - 1.0f; v.ph[u] = nextRand(); v.ph2[u] = nextRand(); }
        for (int k = 0; k < 3; ++k) { v.eph[k] = 0; v.emph[k] = 0; }
        for (int k = 0; k < 5; ++k) { v.dph[k] = k * 0.13f; v.dmph[k] = 0; }
        v.tineEnv = 1; v.bellEnv = 1; v.noiseEnv = 1; v.relThump = 0; v.elT = 0; v.dEnv = 1;
        // organic
        const auto* inst = bank.get (vv::organicInstrument (I (ep[3].type)));
        v.zone = inst ? inst->pick (note + (int) std::lround (F (ep[3].tune)), v.vel) : nullptr;
        v.sDone = v.zone == nullptr;
        if (v.zone)
        {
            const double len = (double) v.zone->data.size();
            for (int k = 0; k < 3; ++k) v.sPos[k] = juce::jmin (len * 0.9, len * F (ogStart) / 100.0 + k * 37.0);
        }
        v.mov = 0; v.movT = 0; v.movTimer = 0;
    }
}

void VelvetProcessor::noteOn (int note, float vel)
{
    heldVel[(size_t) note] = juce::jmax (1, (int) (vel * 127));
    const int mode = I (modeP);
    if (mode != 0)
    {
        monoStack.erase (std::remove (monoStack.begin(), monoStack.end(), note), monoStack.end());
        monoStack.push_back (note);
        auto& v = voices[0];
        const bool legato = mode == 2 && v.gate && v.amp.stage != 0;
        if (legato) { v.note = note; v.pitchTarget = (float) note; lastPitch = (float) note; v.gate = true; }
        else
        {
            if (F (glide) > 0.5f && v.amp.stage != 0) lastPitch = v.pitch;
            startVoice (v, note, vel, true);
            if (F (glide) > 0.5f && monoStack.size() > 1) v.pitch = lastPitch;
        }
        for (int i = 1; i < vv::kVoices; ++i) voices[i].amp.off();
        return;
    }
    const int maxV = juce::jlimit (1, vv::kVoices, I (voicesP));
    // misma nota sonando: se reutiliza la voz
    for (int i = 0; i < maxV; ++i) if (voices[i].note == note && voices[i].active()) { voices[i].amp.off(); }
    int best = -1;
    for (int i = 0; i < maxV; ++i) if (! voices[i].active()) { best = i; break; }
    if (best < 0)
    {
        // robo: la mas vieja que ya este soltada, si no la mas vieja
        juce::uint32 oldest = 0xffffffff;
        for (int i = 0; i < maxV; ++i) if (! voices[i].gate && voices[i].age < oldest) { oldest = voices[i].age; best = i; }
        if (best < 0) for (int i = 0; i < maxV; ++i) if (voices[i].age < oldest) { oldest = voices[i].age; best = i; }
    }
    startVoice (voices[best], note, vel, true);
}

void VelvetProcessor::noteOff (int note)
{
    heldVel[(size_t) note] = 0;
    const int mode = I (modeP);
    if (mode != 0)
    {
        monoStack.erase (std::remove (monoStack.begin(), monoStack.end(), note), monoStack.end());
        auto& v = voices[0];
        if (v.note != note) return;
        if (! monoStack.empty())
        {
            const int prev = monoStack.back();
            if (mode == 2) { v.note = prev; v.pitchTarget = (float) prev; lastPitch = (float) prev; }
            else startVoice (v, prev, v.velRaw, true);
            return;
        }
        if (sustainPedal) { v.sustained = true; v.gate = false; return; }
        v.gate = false; v.amp.off(); v.e1.off(); v.e2.off(); v.relThump = 1;
        return;
    }
    for (auto& v : voices)
        if (v.note == note && v.gate)
        {
            v.gate = false;
            if (sustainPedal) v.sustained = true;
            else { v.amp.off(); v.e1.off(); v.e2.off(); v.relThump = 1; }
        }
}

// ------------------------------------------------------------------ render
namespace
{
    inline float readTable (const float* t, float ph) noexcept
    {
        const float p = ph * vv::Wavetables::N; const int i = (int) p & (vv::Wavetables::N - 1); const float f = p - (float) (int) p;
        return t[i] + (t[(i + 1) & (vv::Wavetables::N - 1)] - t[i]) * f;
    }
    inline float lfoShape (int w, double ph, float rnd, float rndPrev) noexcept
    {
        const float p = (float) ph;
        switch (w)
        {
            case 1: return 1.0f - 4.0f * std::abs (p - 0.5f);
            case 2: return 2.0f * p - 1.0f;
            case 3: return p < 0.5f ? 1.0f : -1.0f;
            case 4: return rnd;
            case 5: { const float s = p * p * (3.0f - 2.0f * p); return rndPrev + (rnd - rndPrev) * s; }
            default: return std::sin (juce::MathConstants<float>::twoPi * p);
        }
    }
    inline float softClip (float x) noexcept { return x / (1.0f + std::abs (x)); }
    inline float readSmp (const ab::Zone& z, double pos) noexcept
    {
        const int n = (int) z.data.size(); if (n < 4) return 0;
        const int i = juce::jlimit (0, n - 2, (int) pos); const float f = (float) (pos - i);
        return z.data[(size_t) i] + (z.data[(size_t) i + 1] - z.data[(size_t) i]) * f;
    }
}

void VelvetProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd;
    const int n = buffer.getNumSamples();
    buffer.clear();
    host.update (getPlayHead(), n, fs);
    keyboard.processNextMidiBuffer (midi, 0, n, true);
    bendEff = juce::jlimit (-1.0f, 1.0f, bend + uiBend.load());
    mwEff = juce::jmax (modWheel, uiMod.load());

    int pos = 0;
    auto handle = [this] (const juce::MidiMessage& m)
    {
        if (m.isNoteOn()) noteOn (m.getNoteNumber(), m.getFloatVelocity());
        else if (m.isNoteOff()) noteOff (m.getNoteNumber());
        else if (m.isPitchWheel()) { bend = (m.getPitchWheelValue() - 8192) / 8192.0f; bendEff = juce::jlimit (-1.0f, 1.0f, bend + uiBend.load()); }
        else if (m.isController())
        {
            if (m.getControllerNumber() == 1) { modWheel = m.getControllerValue() / 127.0f; mwEff = juce::jmax (modWheel, uiMod.load()); }
            else if (m.getControllerNumber() == 64)
            {
                sustainPedal = m.getControllerValue() >= 64;
                if (! sustainPedal) for (auto& v : voices) if (v.sustained) { v.sustained = false; v.amp.off(); v.e1.off(); v.e2.off(); }
            }
            else if (m.getControllerNumber() == 123 || m.getControllerNumber() == 120) allOff (m.getControllerNumber() == 120);
        }
        else if (m.isChannelPressure()) aftertouch = m.getChannelPressureValue() / 127.0f;
        else if (m.isAftertouch()) aftertouch = juce::jmax (aftertouch * 0.5f, m.getAfterTouchValue() / 127.0f);
        else if (m.isAllNotesOff() || m.isAllSoundOff()) allOff (m.isAllSoundOff());
    };
    for (const auto meta : midi)
    {
        const int at = juce::jlimit (0, n, meta.samplePosition);
        if (at > pos) { render (pos, at - pos); pos = at; }
        handle (meta.getMessage());
    }
    if (pos < n) render (pos, n - pos);

    // firmas + efectos
    float* L = bus.getWritePointer (0); float* R = bus.getWritePointer (1);
    signatures (L, R, n);
    ab::FxParams fp;
    const float ch = F (fxCh) / 100.0f, dl = F (fxDly) / 100.0f, rv = F (fxRev) / 100.0f, sp = F (fxSpace) / 100.0f;
    fp.bpm = host.bpm;
    fp.on[1] = F (satAmt) > 0.5f; fp.mix[1] = 1.0f; fp.satAmount = F (satAmt) / 100.0f;
    fp.on[0] = F (distAmt) > 0.5f; fp.mix[0] = juce::jmin (1.0f, F (distAmt) / 50.0f); fp.distDrive = F (distAmt) / 100.0f * 0.6f; fp.distTone = 6000;
    fp.on[12] = std::abs (F (eqLow)) > 0.05f || std::abs (F (eqHigh)) > 0.05f; fp.mix[12] = 1; fp.eqLow = F (eqLow); fp.eqHigh = F (eqHigh); fp.eqMid = 0; fp.eqMidF = 900;
    fp.on[13] = F (compAmt) > 0.5f; fp.mix[13] = 1; fp.compThr = -6.0f - F (compAmt) * 0.22f; fp.compRatio = 1.5f + F (compAmt) * 0.05f;
    fp.on[5] = F (phMix) > 0.5f; fp.mix[5] = F (phMix) / 100.0f; fp.phRate = F (phRate); fp.phDepth = F (phDepth) / 100.0f; fp.phFb = 0.45f;
    fp.on[4] = ch > 0.005f; fp.mix[4] = juce::jmin (1.0f, ch * 1.2f); fp.chRate = F (chRate); fp.chDepth = F (chDepth) / 100.0f;
    fp.on[7] = dl > 0.005f; fp.mix[7] = dl * 0.7f; fp.dlyBeats = (float) vv::divBeats (I (dlyDiv)); fp.dlyFb = F (dlyFb) / 100.0f; fp.dlyTone = F (dlyTone);
    fp.on[9] = rv > 0.005f; fp.mix[9] = rv * 0.9f; fp.rvSize = juce::jlimit (0.0f, 1.0f, F (rvSize) / 100.0f * 0.75f + sp * 0.25f); fp.rvDamp = F (rvDamp) / 100.0f;
    fp.width = F (width) / 100.0f * (1.0f + sp * 0.6f); fp.on[11] = std::abs (fp.width - 1.0f) > 0.01f; fp.mix[11] = 1;
    for (int i = 0; i < ab::numFx; ++i) fp.out[i] = 0.0f;
    rack.process (bus, n, fp, nullptr, nullptr);

    // salida, fundido de presets, techo suave
    const float mT = juce::Decibels::decibelsToGain (F (master) + F (trim));
    if (smMaster < 0) smMaster = mT;
    const float sm = 1.0f - std::exp (-1.0f / (float) (0.02 * fs));
    float* oL = buffer.getWritePointer (0); float* oR = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : nullptr;
    for (int i = 0; i < n; ++i)
    {
        smMaster += (mT - smMaster) * sm;
        if (fadeState == 2) { fadeGain = juce::jmin (1.0f, fadeGain + (float) (1.0 / (0.03 * fs))); if (fadeGain >= 1.0f) fadeState = 0; }
        const float g = smMaster * fadeGain;
        float l = L[i] * g, r = R[i] * g;
        // techo suave a -0.3 dBFS: nunca clipea
        auto ceil = [] (float x) { const float a = std::abs (x); return a < 0.85f ? x : std::copysign (0.85f + 0.115f * std::tanh ((a - 0.85f) / 0.115f), x); };
        l = ceil (l); r = ceil (r);
        if (oR) { oL[i] = l; oR[i] = r; } else oL[i] = 0.5f * (l + r);
        const int sp2 = scopePos.load (std::memory_order_relaxed);
        if ((i & 3) == 0) { scope[(size_t) sp2].store (0.5f * (l + r), std::memory_order_relaxed); scopePos.store ((sp2 + 1) & 511, std::memory_order_relaxed); }
    }
    int act = 0; for (auto& v : voices) if (v.active()) ++act;
    activeVoices = act;
}

void VelvetProcessor::render (int start, int n)
{
    float* L = bus.getWritePointer (0, start); float* R = bus.getWritePointer (1, start);
    for (int i = 0; i < n; ++i) { L[i] = 0; R[i] = 0; }
    const float inv = 1.0f / (float) fs;
    auto msToInc = [this] (float ms) { return 1.0f / juce::jmax (1.0f, ms * 0.001f * (float) fs); };
    auto msToCoef = [this] (float ms) { return (float) std::exp (-1.0 / juce::jmax (1.0, ms * 0.001 * fs / 4.6)); };
    const float aInc = msToInc (F (aA)), aDc = msToCoef (F (aD)), aSu = F (aS) / 100.0f, aRc = msToCoef (F (aR));
    float eInc[2], eDc[2], eSu[2], eRc[2];
    for (int k = 0; k < 2; ++k) { eInc[k] = msToInc (F (eA[k])); eDc[k] = msToCoef (F (eD[k])); eSu[k] = F (eS[k]) / 100.0f; eRc[k] = msToCoef (F (eR[k])); }
    const float vs = F (velSens) / 100.0f;
    const float glideCoef = F (glide) > 0.5f ? (float) std::exp (-1.0 / (F (glide) * 0.001 * fs / 4.0)) : 0.0f;
    const float bendSt = bendEff * F (bendRange);
    // morph: pares de motores
    const float mo = F (morph) / 100.0f;
    int pairA[4] {}, pairB[4] {};
    switch (I (morphPair))
    {
        case 1: pairA[0] = 1; pairB[2] = 1; break;
        case 2: pairA[1] = 1; pairB[3] = 1; break;
        case 3: pairA[0] = 1; pairB[3] = 1; break;
        case 4: pairA[1] = 1; pairB[2] = 1; break;
        default: pairA[0] = pairA[1] = 1; pairB[2] = pairB[3] = 1; break;
    }
    // lfo
    double lInc[2]; int lWave[2]; float lDep[2]; int lDest[2]; float lFadeInc[2];
    for (int k = 0; k < 2; ++k)
    {
        lInc[k] = B (lSync[k]) ? host.bpm / 60.0 / vv::divBeats (I (lDiv[k])) / fs : F (lRate[k]) / fs;
        lWave[k] = I (lW[k]); lDep[k] = F (lDepth[k]) / 100.0f; lDest[k] = I (lDst[k]);
        lFadeInc[k] = F (lFade[k]) < 1.0f ? 1.0f : 1.0f / (F (lFade[k]) * 0.001f * (float) fs);
    }
    const int e1d = I (eDst[0]), e2d = I (eDst[1]); const float e1a = F (eAmt[0]) / 100.0f, e2a = F (eAmt[1]) / 100.0f;
    const int vd = I (velDst), mwd = I (mwDst), atd = I (atDst); const float va = F (velAmt) / 100.0f, mwa = F (mwAmt) / 100.0f, ata = F (atAmt) / 100.0f;
    int ms[6], mdd[6]; float ma[6]; for (int k = 0; k < 6; ++k) { ms[k] = I (mSrc[k]); mdd[k] = I (mDst[k]); ma[k] = F (mAmt[k]) / 100.0f; }
    // motores
    bool eOn[4]; int eType[4], eUni[4]; float eTune[4], eDet[4], eLvl[4], ePan[4], X[4][3];
    for (int e = 0; e < 4; ++e)
    {
        eOn[e] = B (ep[e].on); eType[e] = I (ep[e].type); eUni[e] = juce::jlimit (1, e == 0 ? 7 : (e == 2 ? 5 : 3), I (ep[e].uni));
        eTune[e] = F (ep[e].tune); eDet[e] = F (ep[e].det); eLvl[e] = F (ep[e].level) / 100.0f; ePan[e] = F (ep[e].pan) / 100.0f;
        for (int k = 0; k < 3; ++k) X[e][k] = F (ep[e].x[k]) / 100.0f;
    }
    const int a2w = I (an2Wave); const float a2s = F (an2Semi), a2m = F (an2Mix) / 100.0f;
    const float elN = F (elNoise) / 100.0f, elV = F (elVelT) / 100.0f;
    static const float ratios[10] = { 0.5f, 1, 1.5f, 2, 3, 3.5f, 4, 5, 7, 9 };
    const float fmRatio = ratios[juce::jlimit (0, 9, I (dgRatio))];
    const auto* orgInst = bank.get (vv::organicInstrument (eType[3]));
    const bool filtOn = B (fOn); const int ft = I (fType);
    const float baseCut = F (fCut), res = F (fRes) / 100.0f, drv = F (fDrive) / 100.0f, kt = F (fKey) / 100.0f;
    const int maxV = I (modeP) != 0 ? 1 : juce::jlimit (1, vv::kVoices, I (voicesP));

    // electrico: caracter de cada modelo { body index, ratio tine, ratio campana, decaimiento s, bark, brillo }
    struct EM { float body, tineR, bellR, decay, bark, bright; };
    static const EM em[8] = { { 1.1f, 14, 4.0f, 4.5f, 0.20f, 0.8f }, { 1.8f, 14, 7.0f, 3.8f, 0.35f, 1.0f }, { 2.6f, 1, 3.0f, 2.8f, 0.6f, 0.9f }, { 0.9f, 11, 3.5f, 4.0f, 0.15f, 1.0f },
                              { 0.7f, 14, 4.0f, 4.0f, 0.10f, 0.55f }, { 0.8f, 7, 5.6f, 1.6f, 0.05f, 1.1f }, { 3.2f, 3, 6.0f, 0.9f, 0.5f, 1.2f }, { 1.0f, 9, 5.0f, 3.5f, 0.1f, 1.0f } };
    const EM& M = em[juce::jlimit (0, 7, eType[1])];

    for (int vi = 0; vi < vv::kVoices; ++vi)
    {
        auto& v = voices[vi];
        if (! v.active()) continue;
        if (vi >= maxV && v.gate) { v.amp.off(); v.gate = false; }
        juce::uint32 seed = v.seed;
        auto rnd = [&seed] { seed = seed * 1664525u + 1013904223u; return (float) ((int) (seed >> 9) - 4194304) / 4194304.0f; };
        const float vel = v.vel;
        const float ampVel = 1.0f - vs * (1.0f - vel);
        float mods[vv::numDst];
        float cutL = 0, cutR = 0;
        for (int i0 = 0; i0 < n; i0 += 16)
        {
            const int cn = juce::jmin (16, n - i0);
            if (v.delaySamples > 0)
            {
                const int skip = juce::jmin (v.delaySamples, cn);
                v.delaySamples -= skip;
                if (v.delaySamples > 0 || skip == cn) continue;
            }
            // ---- modulacion (por bloque de 16)
            for (auto& m : mods) m = 0;
            auto add = [&mods] (int d, float x) { if (d > 0 && d < vv::numDst) mods[d] += x; };
            const float e1v = v.e1.v, e2v = v.e2.v;
            float srcVal[10] = { 0, 0, 0, e1v, e2v, vel, mwEff, aftertouch, (v.pitch - 60.0f) / 36.0f, v.randVal };
            // fuentes que modulan la profundidad / velocidad del LFO1 se calculan antes
            float l1DepMod = 0, l1RateMod = 0;
            auto pre = [&] (int d, float x) { if (d == vv::dL1Depth) l1DepMod += x; else if (d == vv::dL1Rate) l1RateMod += x; };
            pre (e1d, e1v * e1a); pre (e2d, e2v * e2a); pre (vd, vel * va); pre (mwd, mwEff * mwa); pre (atd, aftertouch * ata);
            for (int k = 0; k < 6; ++k) if (ms[k] != 1 && ms[k] != 2 && ms[k] > 0) pre (mdd[k], srcVal[ms[k]] * ma[k]);
            v.lfade = juce::jmin (1.0f, v.lfade + lFadeInc[0] * cn);
            for (int k = 0; k < 2; ++k)
            {
                const double inc = k == 0 ? lInc[0] * std::pow (2.0, (double) l1RateMod * 3.0) : lInc[1];
                v.lph[k] += inc * cn;
                if (v.lph[k] >= 1.0) { v.lph[k] -= std::floor (v.lph[k]); v.lrandPrev[k] = v.lrand[k]; v.lrand[k] = rnd(); }
                v.lval[k] = lfoShape (lWave[k], v.lph[k], v.lrand[k], v.lrandPrev[k]);
            }
            const float fadeK = v.lfade;
            const float l1 = v.lval[0] * fadeK, l2 = v.lval[1];
            srcVal[1] = l1; srcVal[2] = l2;
            add (lDest[0], l1 * juce::jlimit (-1.0f, 1.0f, lDep[0] + l1DepMod));
            add (lDest[1], l2 * lDep[1]);
            add (e1d, e1v * e1a); add (e2d, e2v * e2a); add (vd, vel * va); add (mwd, mwEff * mwa); add (atd, aftertouch * ata);
            for (int k = 0; k < 6; ++k) if (ms[k] > 0) add (mdd[k], srcVal[ms[k]] * ma[k]);
            if (vi == 0) { lfoOut[0] = l1; lfoOut[1] = l2; env1Out = e1v; env2Out = e2v; }

            // ---- tono
            if (glideCoef > 0) v.pitch = v.pitchTarget + (v.pitch - v.pitchTarget) * std::pow (glideCoef, (float) cn); else v.pitch = v.pitchTarget;
            // deriva analogica lenta
            if (--v.driftTimer <= 0) { v.driftTimer = (int) (fs / 16 * (0.25f + 0.5f * std::abs (rnd()))); v.driftT = rnd(); }
            v.drift += (v.driftT - v.drift) * 0.02f;
            const float basePitch = v.pitch + bendSt + mods[vv::dPitch] * 12.0f + v.humTune;
            // morph y niveles
            const float mm = juce::jlimit (0.0f, 1.0f, mo + mods[vv::dMorph]);
            const float gA = juce::jmin (1.0f, 2.0f * (1.0f - mm)), gB = juce::jmin (1.0f, 2.0f * mm);
            float lvl[4];
            for (int e = 0; e < 4; ++e)
            {
                float g = eOn[e] ? eLvl[e] : 0.0f;
                if (pairA[e]) g *= gA; if (pairB[e]) g *= gB;
                g *= juce::jmax (0.0f, 1.0f + mods[vv::dAn + e]);
                lvl[e] = g;
            }
            const float detMul = juce::jmax (0.0f, 1.0f + mods[vv::dDet]);
            // filtro
            const float cutOct = mods[vv::dCut] * 5.0f + kt * (v.pitch - 60.0f) / 12.0f;
            const float fc = juce::jlimit (20.0f, (float) (fs * 0.45), baseCut * std::pow (2.0f, cutOct));
            const float rr = juce::jlimit (0.0f, 1.0f, res + mods[vv::dRes]);
            const float dd = juce::jlimit (0.0f, 1.0f, drv + mods[vv::dDrive]);
            if (filtOn)
            {
                const float q = 0.5f + rr * rr * 14.0f;
                for (auto& s : v.svf) s.set (fs, fc, q);
                cutL = fc; cutR = rr;
            }
            const float volMod = juce::jlimit (0.0f, 2.0f, 1.0f + mods[vv::dVol]);
            const float panMod = juce::jlimit (-1.0f, 1.0f, mods[vv::dPan]);
            const float posMod = mods[vv::dPos], tineMod = mods[vv::dTine];

            // frecuencias por motor
            float hz[4];
            for (int e = 0; e < 4; ++e) hz[e] = zf::midiHz (basePitch + eTune[e]);
            const float driftSt = X[0][1] * v.drift * 0.25f;   // hasta +-25 cents
            float aF[7], eF[3], dF[5]; double oRate[3] {};
            const float a2Ratio = std::pow (2.0f, a2s / 12.0f);
            for (int u = 0; u < eUni[0]; ++u)
            {
                const float spread = eUni[0] == 1 ? 0.0f : ((float) u / (float) (eUni[0] - 1) * 2.0f - 1.0f);
                const float cents = spread * eDet[0] * detMul + v.uniVar[u] * X[0][1] * 6.0f;
                aF[u] = hz[0] * std::pow (2.0f, (cents / 100.0f + driftSt) / 12.0f);
            }
            for (int u = 0; u < eUni[1]; ++u) { const float spread = eUni[1] == 1 ? 0.0f : ((float) u / (float) (eUni[1] - 1) * 2.0f - 1.0f); eF[u] = hz[1] * std::pow (2.0f, spread * eDet[1] * detMul / 1200.0f); }
            for (int u = 0; u < eUni[2]; ++u) { const float spread = eUni[2] == 1 ? 0.0f : ((float) u / (float) (eUni[2] - 1) * 2.0f - 1.0f); dF[u] = hz[2] * std::pow (2.0f, spread * eDet[2] * detMul / 1200.0f); }
            if (v.zone != nullptr)
                for (int u = 0; u < eUni[3]; ++u)
                {
                    const float spread = eUni[3] == 1 ? 0.0f : ((float) u / (float) (eUni[3] - 1) * 2.0f - 1.0f);
                    const float cents = spread * eDet[3] * detMul + v.mov * X[3][1] * 12.0f;
                    oRate[u] = std::pow (2.0, (basePitch + eTune[3] - v.zone->root + cents / 100.0) / 12.0) * v.zone->rate / fs;
                }
            const float noteKc = std::pow (2.0f, -(v.pitch - 60.0f) / 24.0f);
            const float elNatural = std::exp (-v.elT / (M.decay * (0.4f + 0.6f * std::pow (2.0f, -(v.pitch - 60.0f) / 24.0f)) * (0.6f + 0.8f * X[1][1])));

            // ---- muestras
            for (int i = i0; i < i0 + cn; ++i)
            {
                float sl = 0, sr = 0;
                // ANALOG
                if (lvl[0] > 0.0005f)
                {
                    const int U = eUni[0]; float al = 0, ar = 0;
                    for (int u = 0; u < U; ++u)
                    {
                        const float spread = U == 1 ? 0.0f : ((float) u / (float) (U - 1) * 2.0f - 1.0f);
                        const float f = aF[u];
                        const float dt = juce::jmin (0.45f, f * inv);
                        float& p = v.ph[u]; float y;
                        switch (eType[0])
                        {
                            case 1: { y = (p < 0.5f ? 1.0f : -1.0f) + zf::polyBlep (p, dt) - zf::polyBlep (std::fmod (p + 0.5f, 1.0f), dt); break; }
                            case 2: y = 1.0f - 4.0f * std::abs (p - 0.5f); break;
                            case 3: y = std::sin (juce::MathConstants<float>::twoPi * p); break;
                            case 4: { y = (p < 0.25f ? 1.0f : -1.0f) + zf::polyBlep (p, dt) - zf::polyBlep (std::fmod (p + 0.75f, 1.0f), dt); y = y * 0.9f + 0.45f; break; }
                            case 5: { const float s1 = 2.0f * p - 1.0f - zf::polyBlep (p, dt); const float sq = (p < 0.5f ? 1.0f : -1.0f) + zf::polyBlep (p, dt) - zf::polyBlep (std::fmod (p + 0.5f, 1.0f), dt); y = 0.6f * s1 + 0.5f * sq; break; }
                            default: y = 2.0f * p - 1.0f - zf::polyBlep (p, dt); break;
                        }
                        p += dt; if (p >= 1.0f) p -= 1.0f;
                        if (a2w > 0)
                        {
                            const float f2 = f * a2Ratio; const float dt2 = juce::jmin (0.45f, f2 * inv); float& q2 = v.ph2[u]; float y2;
                            switch (a2w)
                            {
                                case 2: y2 = (q2 < 0.5f ? 1.0f : -1.0f) + zf::polyBlep (q2, dt2) - zf::polyBlep (std::fmod (q2 + 0.5f, 1.0f), dt2); break;
                                case 3: y2 = 1.0f - 4.0f * std::abs (q2 - 0.5f); break;
                                case 4: y2 = std::sin (juce::MathConstants<float>::twoPi * q2); break;
                                default: y2 = 2.0f * q2 - 1.0f - zf::polyBlep (q2, dt2); break;
                            }
                            q2 += dt2; if (q2 >= 1.0f) q2 -= 1.0f;
                            y = y * (1.0f - a2m * 0.5f) + y2 * a2m;
                        }
                        const float pan = 0.5f + spread * 0.45f;
                        al += y * (1.0f - pan) * 2.0f; ar += y * pan * 2.0f;
                    }
                    const float uniG = 1.0f / std::sqrt ((float) U);
                    al *= uniG * 0.5f; ar *= uniG * 0.5f;
                    // sub una octava abajo
                    if (X[0][0] > 0.001f) { v.subPh += hz[0] * 0.5f * inv; if (v.subPh >= 1.0f) v.subPh -= 1.0f; const float s = std::sin (juce::MathConstants<float>::twoPi * v.subPh) * X[0][0] * 0.7f; al += s; ar += s; }
                    // calor: saturacion suave con segundo armonico
                    if (X[0][2] > 0.001f) { const float g = 1.0f + X[0][2] * 3.0f; al = std::tanh (al * g + 0.1f * X[0][2] * al * al) / std::sqrt (g) * 1.15f; ar = std::tanh (ar * g + 0.1f * X[0][2] * ar * ar) / std::sqrt (g) * 1.15f; }
                    sl += al * lvl[0] * (1.0f - juce::jmax (0.0f, ePan[0])); sr += ar * lvl[0] * (1.0f + juce::jmin (0.0f, ePan[0]));
                }
                // ELECTRIC
                if (lvl[1] > 0.0005f)
                {
                    const int U = eUni[1]; float el = 0, er = 0;
                    const float velT = std::pow (vel, 1.0f + 2.0f * elV);
                    const float noteK = noteKc;
                    const float tine = juce::jlimit (0.0f, 1.5f, X[1][0] + tineMod);
                    for (int u = 0; u < U; ++u)
                    {
                        const float spread = U == 1 ? 0.0f : ((float) u / (float) (U - 1) * 2.0f - 1.0f);
                        const float f = eF[u];
                        const double w = f * inv;
                        v.eph[u] += w; if (v.eph[u] >= 1.0) v.eph[u] -= 1.0;
                        v.emph[u] += w * M.tineR; if (v.emph[u] >= 1.0) v.emph[u] -= std::floor (v.emph[u]);
                        const float ph = (float) v.eph[u];
                        const float bodyIdx = M.body * (0.25f + 0.95f * velT) * (0.35f + 0.65f * v.tineEnv);
                        const float tineIdx = tine * 2.2f * velT * v.tineEnv * v.tineEnv;
                        const float modBody = std::sin (juce::MathConstants<float>::twoPi * ph);
                        const float modTine = std::sin (juce::MathConstants<float>::twoPi * (float) v.emph[u]);
                        float y = std::sin (juce::MathConstants<float>::twoPi * ph + bodyIdx * modBody + tineIdx * modTine);
                        // campana
                        const float bell = std::sin (juce::MathConstants<float>::twoPi * std::fmod (ph * M.bellR, 1.0f)) * X[1][2] * v.bellEnv * (0.4f + 0.6f * vel) * 0.5f;
                        y += bell;
                        // pastilla: asimetria (bark) que crece con la velocidad
                        const float bark = M.bark * (0.3f + velT);
                        y = y + bark * 0.5f * y * y - bark * 0.25f;
                        const float pan = 0.5f + spread * 0.35f;
                        el += y * (1.0f - pan) * 2.0f; er += y * pan * 2.0f;
                    }
                    const float uniG = 0.5f / std::sqrt ((float) U);
                    // decaimiento natural de la tecla (las agudas mueren antes)
                    const float natural = elNatural;
                    v.elT += inv;
                    v.tineEnv *= 1.0f - inv / (0.02f + 0.6f * X[1][1] * X[1][1]) * (1.0f + (1.0f - noteK) * 0.5f);
                    v.bellEnv *= 1.0f - inv / (0.25f + 1.6f * X[1][1]);
                    // ruido mecanico: golpe del martillo + golpe al soltar
                    float mech = 0;
                    if (elN > 0.001f)
                    {
                        const float nz = rnd();
                        if (v.noiseEnv > 1e-4f) { mech += nz * v.noiseEnv * 0.25f * vel; v.noiseEnv *= 1.0f - inv / 0.006f; }
                        if (v.relThump > 1e-4f) { v.thumpLp += 0.05f * (nz - v.thumpLp); mech += v.thumpLp * v.relThump * 0.6f; v.relThump *= 1.0f - inv / 0.02f; }
                        mech *= elN;
                    }
                    const float g = lvl[1] * uniG * natural * M.bright;
                    sl += (el * g + mech * lvl[1]) * (1.0f - juce::jmax (0.0f, ePan[1])); sr += (er * g + mech * lvl[1]) * (1.0f + juce::jmin (0.0f, ePan[1]));
                }
                // DIGITAL
                if (lvl[2] > 0.0005f)
                {
                    const int U = eUni[2]; float dl = 0, dr = 0;
                    const int ty = eType[2];
                    const float motion = X[2][2] * 0.5f * std::sin (juce::MathConstants<float>::twoPi * (float) (v.lph[1] * 0.37 + vi * 0.11));
                    const float position = juce::jlimit (0.0f, 1.0f, X[2][0] + posMod + motion);
                    const float shape = X[2][1];
                    for (int u = 0; u < U; ++u)
                    {
                        const float spread = U == 1 ? 0.0f : ((float) u / (float) (U - 1) * 2.0f - 1.0f);
                        const float f = dF[u];
                        float y;
                        if (ty <= 5)
                        {
                            const int m = vv::Wavetables::mipFor (f, fs);
                            const float fp = position * (vv::Wavetables::kFrames - 1); const int f0 = juce::jmin (vv::Wavetables::kFrames - 2, (int) fp); const float ff = fp - (float) f0;
                            const float a = readTable (wt.get (ty, f0, m), v.dph[u]), b = readTable (wt.get (ty, f0 + 1, m), v.dph[u]);
                            y = a + (b - a) * ff;
                        }
                        else
                        {
                            // FM de 2 operadores: campana (indice que cae lento) o pluck (cae rapido)
                            const float idx = (0.5f + position * 7.0f) * (ty == 6 ? (0.35f + 0.65f * v.dEnv) : v.dEnv * v.dEnv) * (0.5f + 0.5f * vel);
                            v.dmph[u] += f * fmRatio * inv; if (v.dmph[u] >= 1.0f) v.dmph[u] -= std::floor (v.dmph[u]);
                            y = std::sin (juce::MathConstants<float>::twoPi * v.dph[u] + idx * std::sin (juce::MathConstants<float>::twoPi * v.dmph[u]));
                        }
                        v.dph[u] += f * inv; if (v.dph[u] >= 1.0f) v.dph[u] -= 1.0f;
                        // forma armonica: plegado suave que agrega armonicos
                        if (shape > 0.001f) { const float g = 1.0f + shape * 3.0f; y = std::sin (y * g * 1.5707963f) * (1.0f - shape * 0.2f); }
                        const float pan = 0.5f + spread * 0.42f;
                        dl += y * (1.0f - pan) * 2.0f; dr += y * pan * 2.0f;
                    }
                    if (ty == 6) v.dEnv *= 1.0f - inv / 1.8f; else if (ty == 7) v.dEnv *= 1.0f - inv / 0.18f; else v.dEnv = 1.0f;
                    float pl = 1.0f; if (ty == 7) pl = 0.25f + 0.75f * v.dEnv;   // el pluck tambien cae en volumen
                    const float g = lvl[2] * 0.5f / std::sqrt ((float) U) * pl;
                    sl += dl * g * (1.0f - juce::jmax (0.0f, ePan[2])); sr += dr * g * (1.0f + juce::jmin (0.0f, ePan[2]));
                }
                // ORGANIC
                if (lvl[3] > 0.0005f)
                {
                    float ol = 0, orr = 0;
                    if (--v.movTimer <= 0) { v.movTimer = (int) (fs * (0.15f + 0.3f * std::abs (rnd()))); v.movT = rnd(); }
                    v.mov += (v.movT - v.mov) * (float) (3.0 / fs);
                    const float movement = X[3][1];
                    if (v.zone != nullptr && ! v.sDone && orgInst != nullptr)
                    {
                        const auto& z = *v.zone; const double len = (double) z.data.size();
                        const int U = eUni[3];
                        for (int u = 0; u < U; ++u)
                        {
                            const float spread = U == 1 ? 0.0f : ((float) u / (float) (U - 1) * 2.0f - 1.0f);
                            const double rate = oRate[u];
                            const float y = readSmp (z, v.sPos[u]);
                            v.sPos[u] += rate;
                            const double ls = z.loopStart >= 0 ? z.loopStart : len * 0.35, le = z.loopEnd > 0 ? z.loopEnd : len - 2;
                            if (v.sPos[u] >= le) { if (orgInst->sustained || z.loopStart >= 0) v.sPos[u] -= (le - ls); else if (u == 0) v.sDone = true; }
                            const float pan = 0.5f + spread * 0.4f;
                            ol += y * (1.0f - pan) * 2.0f; orr += y * pan * 2.0f;
                        }
                        const float ug = 0.75f / std::sqrt ((float) U);
                        ol *= ug; orr *= ug;
                    }
                    // ruido organico: soplo afinado a la nota (dos bandas)
                    if (X[3][0] > 0.001f)
                    {
                        const float nz = rnd();
                        const float w1 = juce::jlimit (0.001f, 0.9f, juce::MathConstants<float>::twoPi * hz[3] * inv), w2 = juce::jmin (0.9f, w1 * 2.0f);
                        v.orgN += w1 * (nz - v.orgN - v.orgBp1 * 0.15f); v.orgBp1 += w1 * v.orgN;
                        const float breath = (v.orgN * 2.5f + (nz - v.orgBp1) * 0.08f * w2) * X[3][0];
                        ol += breath * 0.6f; orr += breath * 0.6f;
                    }
                    // movimiento de amplitud lento
                    const float am = 1.0f + v.mov * movement * 0.25f;
                    // aire: realce de agudos
                    float g = lvl[3] * am;
                    const float air = X[3][2];
                    if (air > 0.001f) { v.orgBp2 += 0.25f * ((ol + orr) * 0.5f - v.orgBp2); const float hi = (ol + orr) * 0.5f - v.orgBp2; ol += hi * air * 1.2f; orr += hi * air * 1.2f; }
                    sl += ol * g * (1.0f - juce::jmax (0.0f, ePan[3])); sr += orr * g * (1.0f + juce::jmin (0.0f, ePan[3]));
                }

                // filtro
                if (filtOn)
                {
                    if (dd > 0.001f) { const float g = 1.0f + dd * 5.0f; sl = std::tanh (sl * g) / std::sqrt (g) * 1.1f; sr = std::tanh (sr * g) / std::sqrt (g) * 1.1f; }
                    float lp, bp, hp;
                    switch (ft)
                    {
                        case 0: sl = v.svf[0].lp (sl); sr = v.svf[1].lp (sr); break;
                        case 1: { v.svf[0].process (sl, lp, bp, hp); sl = lp; v.svf[1].process (sr, lp, bp, hp); sr = lp;
                                  // segunda etapa (24 dB) con el mismo corte
                                  const float g2 = (float) std::tan (juce::MathConstants<double>::pi * cutL / fs) ; const float a = g2 / (1.0f + g2);
                                  v.lad[0] += a * (sl - v.lad[0]); v.lad[1] += a * (v.lad[0] - v.lad[1]); sl = v.lad[1];
                                  v.lad[2] += a * (sr - v.lad[2]); v.lad[3] += a * (v.lad[2] - v.lad[3]); sr = v.lad[3]; break; }
                        case 2: sl = v.svf[0].hp (sl); sr = v.svf[1].hp (sr); break;
                        case 3: sl = v.svf[0].bp (sl) * 1.4f; sr = v.svf[1].bp (sr) * 1.4f; break;
                        case 4: { v.svf[0].process (sl, lp, bp, hp); sl = lp + hp; v.svf[1].process (sr, lp, bp, hp); sr = lp + hp; break; }
                        default:
                        {
                            // ladder de 4 polos (mono) con realimentacion saturada
                            const float g2 = (float) std::tan (juce::MathConstants<double>::pi * cutL / fs); const float a = g2 / (1.0f + g2);
                            const float k = cutR * 3.6f;
                            const float x = 0.5f * (sl + sr), side = 0.5f * (sl - sr);
                            float in = std::tanh (x - k * v.lad[3]);
                            for (int s = 0; s < 4; ++s) { v.lad[s] += a * (in - v.lad[s]); in = v.lad[s]; }
                            const float y = v.lad[3] * (1.0f + k * 0.45f);
                            const float sideF = v.svf[1].lp (side);
                            sl = y + sideF; sr = y - sideF; break;
                        }
                    }
                }
                // envolventes
                const float a = v.amp.next (aInc, aDc, aSu, aRc);
                v.e1.next (eInc[0], eDc[0], eSu[0], eRc[0]); v.e2.next (eInc[1], eDc[1], eSu[1], eRc[1]);
                const float g = a * ampVel * volMod * 0.5f;
                const float pl = 1.0f - juce::jmax (0.0f, panMod), pr = 1.0f + juce::jmin (0.0f, panMod);
                L[i] += sl * g * pl; R[i] += sr * g * pr;
            }
            if (v.amp.stage == 0) { v.note = -1; break; }
        }
        v.seed = seed;
    }
}

// ------------------------------------------------------------------ firmas globales: dark color, chord resonance, infinite texture
void VelvetProcessor::signatures (float* L, float* R, int n)
{
    // fuentes globales (rueda / aftertouch) sobre DARK y TEXTURE
    float gDark = 0, gTex = 0;
    auto gm = [&] (int d, float x) { if (d == vv::dDark) gDark += x; else if (d == vv::dTex) gTex += x; };
    gm (I (mwDst), mwEff * F (mwAmt) / 100.0f); gm (I (atDst), aftertouch * F (atAmt) / 100.0f);
    for (int k = 0; k < 6; ++k) { const int s = I (mSrc[k]); if (s == 6) gm (I (mDst[k]), mwEff * F (mAmt[k]) / 100.0f); else if (s == 7) gm (I (mDst[k]), aftertouch * F (mAmt[k]) / 100.0f); }

    // ---- CHORD RESONANCE: peines afinados a las notas que se tocan
    const float crm = F (crMix) / 100.0f;
    if (crm > 0.001f || std::any_of (combs.begin(), combs.end(), [] (const Comb& c) { return c.gain > 1e-4f; }))
    {
        const float range = F (crRange) / 100.0f;
        std::vector<float> want;
        for (int nn = 0; nn < 128 && want.size() < 12; ++nn)
            if (heldVel[(size_t) nn] > 0 || std::any_of (std::begin (voices), std::end (voices), [nn] (const vv::Voice& v) { return v.note == nn && v.sustained; }))
            {
                want.push_back (zf::midiHz ((float) nn));
                if (range > 0.3f && want.size() < 12) want.push_back (zf::midiHz ((float) nn + 12.0f));
                if (range > 0.6f && want.size() < 12) want.push_back (zf::midiHz ((float) nn + 7.0f));
                if (range > 0.85f && want.size() < 12) want.push_back (zf::midiHz ((float) nn - 12.0f));
            }
        std::vector<bool> used (want.size(), false);
        for (auto& c : combs)
        {
            bool keep = false;
            if (c.target > 0)
                for (size_t k = 0; k < want.size(); ++k)
                    if (! used[k] && std::abs (fs / want[k] - c.len) < 0.5) { used[k] = true; keep = true; break; }
            c.target = keep ? 1.0f : 0.0f;
        }
        for (size_t k = 0; k < want.size(); ++k)
            if (! used[k])
                for (auto& c : combs)
                    if (c.target == 0 && c.gain < 1e-3f) { c.len = (float) juce::jlimit (8.0, (double) c.b.size() - 4, fs / want[k]); c.target = 1; std::fill (c.b.begin(), c.b.end(), 0.0f); c.lp = 0; break; }
        const float fb = 0.97f + 0.025f * range;
        const float gInc = (float) (1.0 / (0.05 * fs));
        for (int i = 0; i < n; ++i)
        {
            const float x = 0.5f * (L[i] + R[i]) * 0.25f;
            float yl = 0, yr = 0; int idx = 0;
            for (auto& c : combs)
            {
                if (c.target == 0 && c.gain < 1e-5f) { ++idx; continue; }
                c.gain += c.target > c.gain ? juce::jmin (gInc, c.target - c.gain) : -juce::jmin (gInc * 0.3f, c.gain);
                const int N = (int) c.b.size();
                float rp = (float) c.w - c.len; while (rp < 0) rp += (float) N;
                const int i0 = (int) rp; const float fr = rp - (float) i0;
                const float d = c.b[(size_t) i0] + (c.b[(size_t) ((i0 + 1) % N)] - c.b[(size_t) i0]) * fr;
                c.lp += 0.45f * (d - c.lp);
                c.b[(size_t) c.w] = x * c.gain + std::tanh (c.lp * fb);
                if (++c.w >= N) c.w = 0;
                const float pan = (idx % 2 == 0) ? 0.35f : 0.65f;
                yl += d * c.gain * (1.0f - pan) * 2.0f; yr += d * c.gain * pan * 2.0f; ++idx;
            }
            L[i] += yl * crm * 0.35f; R[i] += yr * crm * 0.35f;
        }
    }

    // ---- INFINITE TEXTURE: nube de granos que evoluciona (con realimentacion suave)
    const float tm = juce::jlimit (0.0f, 1.0f, F (texMix) / 100.0f + gTex);
    const float trate = F (texRate) / 100.0f;
    if (! texBuf[0].empty())
    {
        const int N = (int) texBuf[0].size();
        const float tlp = 0.18f;
        for (int i = 0; i < n; ++i)
        {
            float gl = 0, gr = 0;
            if (tm > 0.001f)
            {
                if (--grainTimer <= 0)
                {
                    grainTimer = (int) (fs * (0.16 - 0.1 * trate) * (0.6 + nextRand() * 0.8));
                    for (auto& g : grains)
                        if (! g.on)
                        {
                            const float r = nextRand();
                            g.inc = r < 0.45f ? 1.0 : (r < 0.7f ? 2.0 : (r < 0.88f ? 0.5 : 1.4983));
                            g.len = (int) (fs * (0.7 - 0.45 * trate) * (0.6 + nextRand() * 0.8));
                            const double back = fs * (0.25 + nextRand() * 2.2);
                            g.pos = texW - back - (g.inc > 1.0 ? g.len * (g.inc - 1.0) : 0.0); while (g.pos < 0) g.pos += N;
                            g.age = 0; g.pan = nextRand(); g.gain = 0.32f; g.on = true; break;
                        }
                }
                for (auto& g : grains)
                {
                    if (! g.on) continue;
                    const float w = 0.5f - 0.5f * std::cos (juce::MathConstants<float>::twoPi * (float) g.age / (float) g.len);
                    int i0 = (int) g.pos; const float fr = (float) (g.pos - i0); i0 %= N; const int i1 = (i0 + 1) % N;
                    const float sl = texBuf[0][(size_t) i0] + (texBuf[0][(size_t) i1] - texBuf[0][(size_t) i0]) * fr;
                    const float sr = texBuf[1][(size_t) i0] + (texBuf[1][(size_t) i1] - texBuf[1][(size_t) i0]) * fr;
                    gl += sl * w * g.gain * (1.0f - g.pan) * 2.0f; gr += sr * w * g.gain * g.pan * 2.0f;
                    g.pos += g.inc; if (g.pos >= N) g.pos -= N;
                    if (++g.age >= g.len) g.on = false;
                }
                texLp[0] += tlp * (gl - texLp[0]); texLp[1] += tlp * (gr - texLp[1]);
                gl = texLp[0]; gr = texLp[1];
            }
            // el buffer graba la mezcla + un poco de la textura (asi la nube se sostiene y evoluciona)
            texBuf[0][(size_t) texW] = L[i] + gl * 0.35f * tm; texBuf[1][(size_t) texW] = R[i] + gr * 0.35f * tm;
            if (++texW >= N) texW = 0;
            L[i] += gl * tm * 0.9f; R[i] += gr * tm * 0.9f;
        }
    }

    // ---- DARK COLOR: densidad armonica, calor y menos brillo
    const float dk = juce::jlimit (0.0f, 1.0f, F (dark) / 100.0f + gDark);
    darkSm += (dk - darkSm) * 0.2f;
    if (darkSm > 0.002f)
    {
        const float fc = 16000.0f * std::pow (0.16f, darkSm);
        const float a = 1.0f - std::exp (-juce::MathConstants<float>::twoPi * fc / (float) fs);
        const float aw = 1.0f - std::exp (-juce::MathConstants<float>::twoPi * 220.0f / (float) fs);
        const float drive = 1.0f + darkSm * 2.2f, comp = 1.0f / std::pow (drive, 0.55f);
        for (int i = 0; i < n; ++i)
        {
            float* ch[2] = { &L[i], &R[i] };
            for (int c = 0; c < 2; ++c)
            {
                float x = *ch[c];
                darkHs[c] += aw * (x - darkHs[c]);
                x += darkHs[c] * darkSm * 0.6f;                                    // cuerpo en graves
                x = std::tanh (x * drive + 0.12f * darkSm * x * x) * comp;         // armonicos pares + densidad
                darkLp[c] += a * (x - darkLp[c]);
                *ch[c] = darkLp[c];
            }
        }
    }
}

juce::AudioProcessorEditor* VelvetProcessor::createEditor() { return new VelvetEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new VelvetProcessor(); }
