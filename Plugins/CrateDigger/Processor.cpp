#include "Processor.h"
#include "Editor.h"

using namespace zf;

Layout CrateDiggerProcessor::layout()
{
    Layout l;
    l.add (pChoice ("era",   "Era",        { "40s SHELLAC", "60s SOUL", "70s FUNK", "80s CASSETTE", "12-BIT SAMPLER" }, 2));
    l.add (pFloat ("age",    "Age",        { 0.0f, 100.0f, 1.0f }, 50.0f, "%", 0));
    l.add (pFloat ("lowcut", "Low Cut",    rangeSkew (20.0f, 600.0f, 100.0f), 60.0f, "Hz", 0));
    l.add (pFloat ("hicut",  "High Cut",   rangeSkew (2000.0f, 20000.0f, 8000.0f), 11000.0f, "Hz", 0));
    l.add (pFloat ("wow",    "Wow",        { 0.0f, 100.0f, 1.0f }, 25.0f, "%", 0));
    l.add (pFloat ("flutter","Flutter",    { 0.0f, 100.0f, 1.0f }, 15.0f, "%", 0));
    l.add (pFloat ("crackle","Crackle",    { 0.0f, 100.0f, 1.0f }, 30.0f, "%", 0));
    l.add (pFloat ("hiss",   "Hiss",       { 0.0f, 100.0f, 1.0f }, 15.0f, "%", 0));
    l.add (pFloat ("bits",   "Bits",       { 6.0f, 24.0f, 1.0f }, 24.0f, "", 0));
    l.add (pFloat ("rate",   "Sample Rate",rangeSkew (6000.0f, 48000.0f, 22000.0f), 48000.0f, "Hz", 0));
    l.add (pFloat ("mono",   "Mono",       { 0.0f, 100.0f, 1.0f }, 30.0f, "%", 0));
    l.add (pFloat ("drive",  "Drive",      { 0.0f, 24.0f, 0.1f }, 4.0f, "dB"));
    l.add (pFloat ("mix",    "Mix",        { 0.0f, 100.0f, 1.0f }, 100.0f, "%", 0));
    l.add (pFloat ("output", "Output",     { -24.0f, 12.0f, 0.1f }, 0.0f, "dB"));
    return l;
}

CrateDiggerProcessor::CrateDiggerProcessor()
    : ProcessorBase (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                      .withOutput ("Output", juce::AudioChannelSet::stereo(), true), layout(), "CrateDigger")
{
    factory = {
        { "Discos", "Funk Del 72",              { } },
        { "Discos", "Soul Del 65",              { { "era", 1 }, { "hicut", 8000 }, { "mono", 60 }, { "crackle", 40 } } },
        { "Discos", "Disco Gastado",            { { "age", 85 }, { "crackle", 70 }, { "wow", 40 }, { "hicut", 7000 } } },
        { "Discos", "Pulcro Pero Viejo",        { { "age", 25 }, { "crackle", 12 }, { "hiss", 5 }, { "hicut", 15000 } } },
        { "Discos", "Shellac 78 rpm",           { { "era", 0 }, { "lowcut", 250 }, { "hicut", 4500 }, { "mono", 100 }, { "crackle", 80 }, { "hiss", 40 } } },
        { "Discos", "Jazz De Sotano",           { { "era", 1 }, { "age", 60 }, { "hicut", 6500 }, { "mono", 80 }, { "drive", 6 } } },
        { "Discos", "Gospel Lejano",            { { "era", 0 }, { "age", 70 }, { "lowcut", 180 }, { "hicut", 5500 }, { "mono", 100 } } },
        { "Discos", "Bossa Calida",             { { "era", 1 }, { "age", 35 }, { "wow", 35 }, { "hicut", 9000 } } },
        { "Cinta", "Cassette Del 85",           { { "era", 3 }, { "wow", 45 }, { "flutter", 35 }, { "hiss", 40 }, { "crackle", 0 } } },
        { "Cinta", "Cassette Muy Usado",        { { "era", 3 }, { "age", 90 }, { "wow", 70 }, { "flutter", 55 }, { "hiss", 60 }, { "hicut", 6000 } } },
        { "Cinta", "Walkman",                   { { "era", 3 }, { "wow", 55 }, { "hiss", 30 }, { "mono", 0 }, { "crackle", 0 } } },
        { "Sampler", "Sampler 12 Bits",         { { "era", 4 }, { "bits", 12 }, { "rate", 26000 }, { "crackle", 15 }, { "wow", 0 }, { "flutter", 0 } } },
        { "Sampler", "Sampler Bajado De Pitch", { { "era", 4 }, { "bits", 12 }, { "rate", 18000 }, { "drive", 8 } } },
        { "Sampler", "Crunch 8 Bits",           { { "era", 4 }, { "bits", 8 }, { "rate", 12000 }, { "drive", 10 }, { "mix", 85 } } },
        { "Sampler", "Sampler + Vinilo",        { { "era", 4 }, { "bits", 12 }, { "rate", 26000 }, { "crackle", 45 }, { "wow", 20 } } },
        { "Buses", "Bus Lo-Fi Sutil",           { { "age", 20 }, { "crackle", 10 }, { "hiss", 5 }, { "wow", 10 }, { "flutter", 5 }, { "mix", 60 } } },
        { "Buses", "Master De Mixtape",         { { "era", 3 }, { "age", 30 }, { "wow", 15 }, { "hiss", 15 }, { "mix", 70 } } },
        { "Buses", "Solo Polvo",                { { "wow", 0 }, { "flutter", 0 }, { "crackle", 60 }, { "hiss", 20 }, { "hicut", 20000 }, { "lowcut", 20 }, { "drive", 0 }, { "mono", 0 } } },
        { "Buses", "Solo Wow",                  { { "wow", 70 }, { "flutter", 30 }, { "crackle", 0 }, { "hiss", 0 }, { "hicut", 20000 }, { "lowcut", 20 }, { "drive", 0 }, { "mono", 0 } } },
        { "Buses", "Radio AM",                  { { "era", 0 }, { "lowcut", 400 }, { "hicut", 3500 }, { "mono", 100 }, { "drive", 14 }, { "hiss", 50 } } },
    };
}

void CrateDiggerProcessor::prepareToPlay (double sampleRate, int)
{
    fs = sampleRate;
    for (int c = 0; c < 2; ++c) { dl[c].assign ((size_t) (fs * 0.06), 0.0f); for (int k = 0; k < 2; ++k) { hp[c][k].reset(); lp[c][k].reset(); } mid[c].reset(); }
    dw = 0; wowPh = flutPh = 0; holdCnt = 0; crackleLp = 0;
}

void CrateDiggerProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals nd;
    const int nch = juce::jmin (2, buffer.getNumChannels()), n = buffer.getNumSamples();
    if (n == 0 || nch == 0) return;
    const int era = idx ("era");
    const float age = val ("age") * 0.01f;
    // cada epoca suma su caracter encima de los controles
    const float eraLo[5] = { 1.6f, 1.2f, 1.0f, 1.1f, 1.0f }, eraHi[5] = { 0.5f, 0.75f, 1.0f, 0.8f, 0.9f };
    const float eraMid[5] = { 4.0f, 2.5f, 1.5f, 0.5f, 1.0f };
    for (int c = 0; c < 2; ++c)
    {
        for (int k = 0; k < 2; ++k) { hp[c][k].set (fs, val ("lowcut") * eraLo[era], 0.7f); lp[c][k].set (fs, val ("hicut") * eraHi[era] * (1.0f - 0.35f * age), 0.7f); }
        mid[c].set (fs, 1500.0, 0.6f);
    }
    const float wow = val ("wow") * 0.01f * (0.6f + 0.8f * age), flut = val ("flutter") * 0.01f;
    const float crackle = val ("crackle") * 0.01f * (0.5f + age), hiss = val ("hiss") * 0.01f;
    const float bits = val ("bits"), q = std::pow (2.0f, bits - 1.0f);
    const float holdN = (float) (fs / juce::jmin ((double) val ("rate"), fs));
    const float monoAmt = val ("mono") * 0.01f;
    const float drive = dbToGain (val ("drive") + age * 4.0f);
    const float midBoost = eraMid[era] * 0.06f;
    const float mix = val ("mix") * 0.01f, outG = dbToGain (val ("output"));
    const int dlen = (int) dl[0].size();

    float pin = 0;
    for (int c = 0; c < nch; ++c) pin = juce::jmax (pin, buffer.getMagnitude (c, 0, n));
    mIn.pushMax (gainToDb (pin));

    for (int s = 0; s < n; ++s)
    {
        wowPh += (float) ((0.45 + 0.1 * age) / fs); if (wowPh >= 1) wowPh -= 1;
        flutPh += (float) (7.3 / fs); if (flutPh >= 1) flutPh -= 1;
        const float mod = (std::sin (wowPh * juce::MathConstants<float>::twoPi) * wow * 0.0035f
                           + std::sin (flutPh * juce::MathConstants<float>::twoPi) * flut * 0.0004f) * (float) fs;
        const float dry0 = buffer.getSample (0, s), dry1 = buffer.getSample (juce::jmin (1, nch - 1), s);
        const float m = (dry0 + dry1) * 0.5f;
        float in[2] = { dry0 + (m - dry0) * monoAmt, dry1 + (m - dry1) * monoAmt };
        // crackle: clicks esparcidos + ruido de superficie
        float ck = 0;
        if (rnd.nextFloat() < crackle * 0.0008f) ck = (rnd.nextFloat() - 0.5f) * (0.2f + 0.8f * rnd.nextFloat()) * crackle;
        crackleLp += (nz.next() * 0.02f * crackle - crackleLp) * 0.05f;
        const float hs = nz.next() * hiss * 0.012f;
        // reduccion de frecuencia de muestreo (sample and hold)
        holdCnt += 1.0f;
        const bool take = holdCnt >= holdN;
        if (take) holdCnt -= holdN;
        float out[2];
        for (int c = 0; c < 2; ++c)
        {
            dl[c][(size_t) dw] = in[c];
            float rp = (float) dw - 10.0f - (float) (0.004 * fs) - mod; while (rp < 0) rp += (float) dlen; if (rp >= (float) dlen) rp -= (float) dlen;
            const int i0 = (int) rp; const float fr = rp - (float) i0;
            float y = dl[c][(size_t) i0] * (1 - fr) + dl[c][(size_t) ((i0 + 1) % dlen)] * fr;
            y += mid[c].bp (y) * midBoost;
            y = std::tanh (y * drive) / std::sqrt (drive);
            y = lp[c][1].lp (lp[c][0].lp (hp[c][1].hp (hp[c][0].hp (y))));
            if (bits < 23.5f) y = std::round (y * q) / q;
            if (holdN > 1.01f) { float& h = c == 0 ? holdL : holdR; if (take) h = y; y = h; }
            y += ck + crackleLp + hs;
            out[c] = y;
        }
        dw = (dw + 1) % dlen;
        for (int c = 0; c < nch; ++c)
        {
            const float d = buffer.getSample (c, s);
            buffer.setSample (c, s, (d + (out[c] - d) * mix) * outG);
        }
    }
    float pout = 0;
    for (int c = 0; c < nch; ++c) pout = juce::jmax (pout, buffer.getMagnitude (c, 0, n));
    mOut.pushMax (gainToDb (pout));
}

juce::AudioProcessorEditor* CrateDiggerProcessor::createEditor()
{
    zfc::setTheme (zfc::vintageTheme);
    zfc::realStyle = true;
    zfc::serifUI = true;
    zfc::plate = juce::Colour (0xff2a1f17);      // madera oscura / cuero
    zfc::engrave = juce::Colour (0xffe9dcc0);
    zfc::led = juce::Colour (0xffffb347);
    return new CrateDiggerEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new CrateDiggerProcessor(); }
