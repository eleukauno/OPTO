#include "Processor.h"
#include "Editor.h"

using namespace zf;

const juce::StringArray HustleQualizerProcessor::lfF  { "30", "40", "50", "100", "200", "300", "400" };
const juce::StringArray HustleQualizerProcessor::lmfF { "75", "150", "180", "240", "500", "700", "1K" };
const juce::StringArray HustleQualizerProcessor::hmfF { "800", "1.5K", "3K", "5K", "8K", "10K", "12.5K" };
const juce::StringArray HustleQualizerProcessor::hfF  { "2.5K", "5K", "7K", "10K", "12.5K", "15K", "20K" };

static double hz (const juce::String& s) { return s.endsWithIgnoreCase ("K") ? s.dropLastCharacters (1).getDoubleValue() * 1000.0 : s.getDoubleValue(); }

Layout HustleQualizerProcessor::layout()
{
    Layout l;
    l.add (pFloat ("lfGain",  "LF",         { -12.0f, 12.0f, 0.1f }, 0.0f, "dB"));
    l.add (pChoice ("lfFreq", "LF Freq",    lfF, 3));
    l.add (pBool ("lfPeak",   "LF Peak",    false));
    l.add (pFloat ("lmfGain", "LMF",        { -12.0f, 12.0f, 0.1f }, 0.0f, "dB"));
    l.add (pChoice ("lmfFreq","LMF Freq",   lmfF, 4));
    l.add (pFloat ("hmfGain", "HMF",        { -12.0f, 12.0f, 0.1f }, 0.0f, "dB"));
    l.add (pChoice ("hmfFreq","HMF Freq",   hmfF, 2));
    l.add (pFloat ("hfGain",  "HF",         { -12.0f, 12.0f, 0.1f }, 0.0f, "dB"));
    l.add (pChoice ("hfFreq", "HF Freq",    hfF, 3));
    l.add (pBool ("hfPeak",   "HF Peak",    false));
    l.add (pBool ("filter",   "Filter",     false));
    l.add (pBool ("stepped",  "Steps 2dB",  false));
    l.add (pBool ("eqIn",     "EQ In",      true));
    // color
    l.add (pFloat ("drive",   "Drive",      { 0.0f, 24.0f, 0.1f }, 6.0f, "dB"));
    l.add (pChoice ("opamp",  "Op-Amp",     { "DISCRETE", "CLEAN", "HOT" }, 0));
    l.add (pFloat ("boostSat","Boost Color",{ 0.0f, 100.0f, 1.0f }, 40.0f, "%", 0));
    l.add (pFloat ("iron",    "Iron",       { 0.0f, 100.0f, 1.0f }, 35.0f, "%", 0));
    l.add (pFloat ("mix",     "Mix",        { 0.0f, 100.0f, 1.0f }, 100.0f, "%", 0));
    l.add (pFloat ("output",  "Output",     { -18.0f, 18.0f, 0.1f }, 0.0f, "dB"));
    l.add (pBool ("autoGain", "Auto Gain",  true));
    l.add (pChoice ("os",     "Oversample", { "OFF", "2X", "4X" }, 1));
    return l;
}

HustleQualizerProcessor::HustleQualizerProcessor()
    : ProcessorBase (BusesProperties()
                        .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true),
                     layout(), "HustleQualizer")
{
    factory = {
        { "Voces", "Voz Al Frente",       { { "lfGain", -2 }, { "lfFreq", 4 }, { "lmfGain", -3 }, { "lmfFreq", 3 }, { "hmfGain", 4 }, { "hmfFreq", 2 }, { "hfGain", 4 }, { "hfFreq", 4 }, { "drive", 10 }, { "boostSat", 55 } } },
        { "Voces", "Rap Con Pecho",       { { "lfGain", 3 }, { "lfFreq", 4 }, { "lfPeak", 1 }, { "lmfGain", -4 }, { "lmfFreq", 4 }, { "hmfGain", 5 }, { "hmfFreq", 2 }, { "drive", 14 }, { "iron", 55 } } },
        { "Voces", "Aire Brillante",      { { "hfGain", 6 }, { "hfFreq", 5 }, { "hmfGain", 2 }, { "hmfFreq", 3 }, { "drive", 8 }, { "boostSat", 70 } } },
        { "Voces", "Voz Sucia",           { { "lmfGain", 5 }, { "lmfFreq", 6 }, { "hmfGain", 6 }, { "hmfFreq", 1 }, { "filter", 1 }, { "drive", 22 }, { "opamp", 2 }, { "iron", 80 }, { "boostSat", 90 } } },
        { "Drums", "Kick Golpe API",      { { "lfGain", 6 }, { "lfFreq", 2 }, { "lfPeak", 1 }, { "lmfGain", -6 }, { "lmfFreq", 3 }, { "hmfGain", 6 }, { "hmfFreq", 2 }, { "drive", 12 }, { "iron", 50 } } },
        { "Drums", "Snare Crack",         { { "lfGain", 3 }, { "lfFreq", 4 }, { "lfPeak", 1 }, { "hmfGain", 6 }, { "hmfFreq", 3 }, { "hfGain", 3 }, { "hfFreq", 3 }, { "drive", 16 }, { "opamp", 2 } } },
        { "Drums", "Drum Bus Color",      { { "lfGain", 2 }, { "lfFreq", 3 }, { "hmfGain", 2 }, { "hmfFreq", 2 }, { "hfGain", 3 }, { "hfFreq", 4 }, { "drive", 14 }, { "iron", 60 }, { "boostSat", 60 } } },
        { "Drums", "Hats Seda",           { { "lfGain", -6 }, { "lfFreq", 5 }, { "hfGain", 4 }, { "hfFreq", 5 }, { "drive", 6 } } },
        { "Bajo", "808 Gordo",            { { "lfGain", 5 }, { "lfFreq", 1 }, { "lfPeak", 1 }, { "lmfGain", 3 }, { "lmfFreq", 3 }, { "drive", 16 }, { "iron", 75 } } },
        { "Bajo", "Bajo Que Se Escucha",  { { "lmfGain", 6 }, { "lmfFreq", 6 }, { "hmfGain", 3 }, { "hmfFreq", 0 }, { "drive", 18 }, { "opamp", 2 }, { "boostSat", 80 } } },
        { "Instrumentos", "Guitarra Mordida", { { "lfGain", -4 }, { "lfFreq", 3 }, { "hmfGain", 5 }, { "hmfFreq", 2 }, { "drive", 15 }, { "boostSat", 70 } } },
        { "Instrumentos", "Keys Calidos", { { "lmfGain", 3 }, { "lmfFreq", 3 }, { "hfGain", -3 }, { "hfFreq", 4 }, { "iron", 60 } } },
        { "Bus", "Mix Bus Color",         { { "lfGain", 2 }, { "lfFreq", 3 }, { "hfGain", 2 }, { "hfFreq", 4 }, { "drive", 8 }, { "iron", 40 }, { "boostSat", 30 }, { "os", 2 } } },
        { "Bus", "Solo Color (Plano)",    { { "drive", 16 }, { "iron", 70 }, { "opamp", 0 } } },
    };
}

void HustleQualizerProcessor::configure (const ProcessorBase& p, double fs, Biquad* f)
{
    auto g = [&p] (const char* id)
    {
        const float v = p.val (id);
        return p.on ("stepped") ? std::round (v / 2.0f) * 2.0f : v;   // pasos de 2 dB como un selector
    };
    // Q proporcional: ancho con poca ganancia, angosto con mucha
    auto qOf = [] (float gain) { return 0.45f + std::abs (gain) / 12.0f * 1.55f; };

    if (p.on ("filter")) { f[0].setHighPass (fs, 50.0, 0.707); f[5].setLowPass (fs, 15000.0, 0.707); }
    else { f[0].setPassthrough(); f[5].setPassthrough(); }

    if (! p.on ("eqIn")) { for (int i = 1; i <= 4; ++i) f[i].setPassthrough(); return; }

    const float lf = g ("lfGain"), lm = g ("lmfGain"), hm = g ("hmfGain"), hf = g ("hfGain");
    const double flf = hz (lfF[p.idx ("lfFreq")]), flm = hz (lmfF[p.idx ("lmfFreq")]);
    const double fhm = hz (hmfF[p.idx ("hmfFreq")]), fhf = hz (hfF[p.idx ("hfFreq")]);
    if (std::abs (lf) < 0.05f) f[1].setPassthrough();
    else if (p.on ("lfPeak")) f[1].setPeak (fs, flf, lf, qOf (lf));
    else f[1].setLowShelf (fs, flf, lf, 0.85);          // shelf con un pequeno rebote
    if (std::abs (lm) < 0.05f) f[2].setPassthrough(); else f[2].setPeak (fs, flm, lm, qOf (lm));
    if (std::abs (hm) < 0.05f) f[3].setPassthrough(); else f[3].setPeak (fs, fhm, hm, qOf (hm));
    if (std::abs (hf) < 0.05f) f[4].setPassthrough();
    else if (p.on ("hfPeak")) f[4].setPeak (fs, fhf, hf, qOf (hf));
    else f[4].setHighShelf (fs, fhf, hf, 0.85);
}

void HustleQualizerProcessor::prepareToPlay (double sampleRate, int block)
{
    fs = sampleRate;
    os.prepare (block, 2);
    dry.setSize (2, juce::jmax (16, block) * 4);
    for (int c = 0; c < 2; ++c) { for (auto& b : eq[c]) b.reset(); ironLp[c].reset(); }
    rIn = rOut = 0; agDb = 0;
}

void HustleQualizerProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals nd;
    const int n = buffer.getNumSamples();
    const int nch = juce::jmin (2, getTotalNumInputChannels(), buffer.getNumChannels());
    if (nch == 0 || n == 0) return;
    if (n > os.maxBlock) prepareToPlay (fs, n);

    if (os.select (idx ("os"))) setLatencySamples (os.latency());
    const double ofs = fs * OS::factor (os.current);
    configure (*this, ofs, eq[0]);
    for (int i = 0; i < 6; ++i) eq[1][i].copyCoefs (eq[0][i]);
    for (int c = 0; c < 2; ++c) { ironLp[c].setLowPass (ofs, 220.0, 0.6); dc[c].prepare (ofs); }

    const float driveDb = val ("drive");
    const float dg = dbToGain (driveDb);
    const int opamp = idx ("opamp");
    const float boost = val ("boostSat") * 0.01f, iron = val ("iron") * 0.01f;
    const float mix = val ("mix") * 0.01f, outG = dbToGain (val ("output"));
    const bool autoGain = on ("autoGain");

    float inPk = 0;
    for (int c = 0; c < nch; ++c) inPk = juce::jmax (inPk, buffer.getMagnitude (c, 0, n));

    // op-amp discreto: lineal con poco drive, asimetrico y con pares al empujarlo
    auto opAmp = [opamp] (float x)
    {
        switch (opamp)
        {
            case 1:  return std::tanh (x * 0.8f) / 0.8f * 0.98f;                                   // CLEAN
            case 2:  { const float y = x + 0.2f * x * x; return std::tanh (y * 1.6f) / 1.6f * 1.25f; } // HOT
            default: { const float y = x + 0.12f * x * x; return std::tanh (y); }                  // DISCRETE
        }
    };

    float colorAcc = 0;
    os.process (buffer, nch, n, [&] (float** ch, int nc, int un)
    {
        const float cR = coefMs (300.0, ofs), cA = coefMs (250.0, ofs);
        for (int s = 0; s < un; ++s)
        {
            float rmsInS = 0, rmsOutS = 0;
            for (int c = 0; c < nc; ++c)
            {
                const float x = ch[c][s];
                rmsInS += x * x;
                // 1) entrada: op-amp con drive (compensado: el drive suma color, no volumen)
                float y = opAmp (x * dg) / dg;
                // 2) EQ + color de los realces: solo lo que el EQ agrega se satura
                const float pre = y;
                float e = eq[c][0].process (y);
                e = eq[c][4].process (eq[c][3].process (eq[c][2].process (eq[c][1].process (e))));
                e = eq[c][5].process (e);
                const float diff = e - pre;
                const float k = 1.0f + boost * 6.0f;
                y = pre + diff + boost * (std::tanh (diff * k) / k - diff) + boost * 0.35f * diff * std::abs (diff);
                // 3) transformador: los graves saturan mas y suman pares
                if (iron > 0.001f)
                {
                    const float lo = ironLp[c].process (y);
                    const float kk = 1.0f + iron * 4.0f;
                    const float sat = std::tanh ((lo + 0.25f * iron * lo * lo) * kk) / kk;
                    y += (sat - lo) * juce::jmin (1.0f, iron * 1.4f);
                    y = 0.995f * y + 0.005f * std::tanh (y * 3.0f) / 3.0f * iron;
                }
                y = dc[c].process (y);
                ch[c][s] = x + (y - x) * mix;
                rmsOutS += ch[c][s] * ch[c][s];
            }
            rIn = rmsInS / nc + cR * (rIn - rmsInS / nc);
            rOut = rmsOutS / nc + cR * (rOut - rmsOutS / nc);
            if (autoGain && rIn > 1e-9f)
            {
                // solo compensa el cambio de nivel del color, no el del EQ (asi el EQ se escucha)
                const float want = juce::jlimit (-12.0f, 12.0f, 10.0f * std::log10 ((rIn + 1e-12f) / (rOut + 1e-12f))) * 0.5f;
                agDb = want + cA * (agDb - want);
            }
            else if (! autoGain) agDb = cA * agDb;
            const float g = dbToGain (agDb) * outG;
            for (int c = 0; c < nc; ++c) ch[c][s] *= g;
            colorAcc = juce::jmax (colorAcc, std::abs (agDb));
        }
    });

    if (nch == 1 && buffer.getNumChannels() > 1) buffer.copyFrom (1, 0, buffer, 0, 0, n);
    float outPk = 0;
    for (int c = 0; c < nch; ++c) outPk = juce::jmax (outPk, buffer.getMagnitude (c, 0, n));
    colorNow = driveDb * 0.5f + boost * 6.0f + iron * 6.0f;
    mIn.pushMax (gainToDb (inPk));
    mOut.pushMax (gainToDb (outPk));
}

juce::AudioProcessorEditor* HustleQualizerProcessor::createEditor()
{
    zfc::setTheme (zfc::blueTheme);
    return new HustleQualizerEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new HustleQualizerProcessor(); }
