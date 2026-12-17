#include "Processor.h"
#include "Editor.h"

using namespace zf;

const float FilterSweepProcessor::timeBars[8] = { 0.25f, 0.5f, 1.0f, 2.0f, 4.0f, 8.0f, 16.0f, 32.0f };
const int FilterSweepProcessor::repeatBars[5] = { 0, 4, 8, 16, 32 };

Layout FilterSweepProcessor::layout()
{
    Layout l;
    // filtro
    l.add (pChoice ("type",   "Filter",    { "LP", "HP", "BP", "NOTCH", "PEAK", "SHELF" }, 0));
    l.add (pChoice ("slope",  "Slope",     { "12 dB", "24 dB", "36 dB", "48 dB" }, 1));
    l.add (pFloat ("cutoff",  "Cutoff",    rangeSkew (20.0f, 20000.0f, 1000.0f), 2400.0f, "Hz", 0));
    l.add (pFloat ("res",     "Res",       { 0.0f, 100.0f, 1.0f }, 35.0f, "%", 0));
    l.add (pFloat ("gain",    "Gain",      { -18.0f, 18.0f, 0.1f }, 6.0f, "dB"));
    // automatizacion
    l.add (pChoice ("mode",   "Automation",{ "SWEEP", "LFO", "ENV", "SEQ" }, 0));
    l.add (pFloat ("from",    "Start",     rangeSkew (20.0f, 20000.0f, 600.0f), 200.0f, "Hz", 0));
    l.add (pFloat ("to",      "End",       rangeSkew (20.0f, 20000.0f, 600.0f), 8000.0f, "Hz", 0));
    l.add (pChoice ("time",   "Time",      { "1/4 Bar", "1/2 Bar", "1 Bar", "2 Bars", "4 Bars", "8 Bars", "16 Bars", "32 Bars" }, 2));
    l.add (pChoice ("dir",    "Direction", { "FORWARD", "PING-PONG", "REVERSE" }, 1));
    l.add (pFloat ("amount",  "Amount",    { 0.0f, 100.0f, 1.0f }, 100.0f, "%", 0));
    l.add (pFloat ("smooth",  "Smooth",    { 0.0f, 100.0f, 1.0f }, 50.0f, "%", 0));
    l.add (pChoice ("repeat", "Repeat",    { "OFF", "4 BARS", "8 BARS", "16 BARS", "32 BARS" }, 2));
    l.add (pBool  ("sync",    "Sync",      true));
    l.add (pBool  ("run",     "Run",       true));
    l.add (pBool  ("power",   "Power",     true));
    // curva (4 puntos)
    l.add (pFloat ("p0y", "Point 1", { 0.0f, 1.0f, 0.001f }, 0.0f, "", 2));
    l.add (pFloat ("p1x", "Point 2 X", { 0.0f, 1.0f, 0.001f }, 0.37f, "", 2));
    l.add (pFloat ("p1y", "Point 2 Y", { 0.0f, 1.0f, 0.001f }, 1.0f, "", 2));
    l.add (pFloat ("p2x", "Point 3 X", { 0.0f, 1.0f, 0.001f }, 0.63f, "", 2));
    l.add (pFloat ("p2y", "Point 3 Y", { 0.0f, 1.0f, 0.001f }, 1.0f, "", 2));
    l.add (pFloat ("p3y", "Point 4", { 0.0f, 1.0f, 0.001f }, 0.0f, "", 2));
    // color
    l.add (pFloat ("water",   "Underwater",{ 0.0f, 100.0f, 1.0f }, 0.0f, "%", 0));
    l.add (pFloat ("drive",   "Drive",     { 0.0f, 24.0f, 0.1f }, 0.0f, "dB"));
    l.add (pFloat ("mix",     "Mix",       { 0.0f, 100.0f, 1.0f }, 100.0f, "%", 0));
    l.add (pFloat ("output",  "Output",    { -24.0f, 12.0f, 0.1f }, 0.0f, "dB"));
    return l;
}

FilterSweepProcessor::FilterSweepProcessor()
    : ProcessorBase (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                      .withOutput ("Output", juce::AudioChannelSet::stereo(), true), layout(), "FilterSweep")
{
    keepOnPreset.add ("repeat"); keepOnPreset.add ("sync");
    // formas: campana, rampa, triangulo, cuadrada
    auto bell = std::vector<std::pair<juce::String, float>> { { "p0y", 0 }, { "p1x", 0.37f }, { "p1y", 1 }, { "p2x", 0.63f }, { "p2y", 1 }, { "p3y", 0 } };
    auto up   = std::vector<std::pair<juce::String, float>> { { "p0y", 0 }, { "p1x", 0.33f }, { "p1y", 0.33f }, { "p2x", 0.66f }, { "p2y", 0.66f }, { "p3y", 1 } };
    auto down = std::vector<std::pair<juce::String, float>> { { "p0y", 1 }, { "p1x", 0.33f }, { "p1y", 0.66f }, { "p2x", 0.66f }, { "p2y", 0.33f }, { "p3y", 0 } };
    auto tri  = std::vector<std::pair<juce::String, float>> { { "p0y", 0 }, { "p1x", 0.5f }, { "p1y", 1 }, { "p2x", 0.5f }, { "p2y", 1 }, { "p3y", 0 } };
    auto sq   = std::vector<std::pair<juce::String, float>> { { "p0y", 0 }, { "p1x", 0.02f }, { "p1y", 1 }, { "p2x", 0.98f }, { "p2y", 1 }, { "p3y", 0 } };
    auto late = std::vector<std::pair<juce::String, float>> { { "p0y", 0 }, { "p1x", 0.6f }, { "p1y", 0.1f }, { "p2x", 0.85f }, { "p2y", 0.4f }, { "p3y", 1 } };
    auto mk = [] (std::vector<std::pair<juce::String, float>> base, std::vector<std::pair<juce::String, float>> extra) { for (auto& e : extra) base.push_back (e); return base; };
    factory = {
        { "Intros", "Debajo Del Agua 8 Comp",   mk (up,   { { "dir", 0 }, { "time", 5 }, { "from", 250 }, { "to", 20000 }, { "water", 45 } }) },
        { "Intros", "Debajo Del Agua 16 Comp",  mk (up,   { { "dir", 0 }, { "time", 6 }, { "repeat", 3 }, { "from", 250 }, { "to", 20000 }, { "water", 45 } }) },
        { "Intros", "Debajo Del Agua 32 Comp",  mk (up,   { { "dir", 0 }, { "time", 7 }, { "repeat", 4 }, { "from", 250 }, { "to", 20000 }, { "water", 40 } }) },
        { "Intros", "Abre Al Final",            mk (late, { { "dir", 0 }, { "time", 5 }, { "from", 300 }, { "to", 20000 }, { "water", 25 } }) },
        { "Intros", "Abre Con Resonancia",      mk (up,   { { "dir", 0 }, { "time", 4 }, { "from", 300 }, { "to", 14000 }, { "res", 75 } }) },
        { "Intros", "Radio Que Se Abre",        mk (up,   { { "type", 2 }, { "dir", 0 }, { "time", 4 }, { "from", 800 }, { "to", 3500 }, { "res", 45 }, { "drive", 9 } , { "output", 9 }}) },
        { "Transiciones", "Respira 1 Compas",   mk (bell, { { "time", 2 } }) },
        { "Transiciones", "Respira 4 Compases", mk (bell, { { "time", 4 }, { "res", 50 } }) },
        { "Transiciones", "Cierra Al Final",    mk (down, { { "dir", 0 }, { "time", 4 }, { "from", 300 }, { "to", 20000 } }) },
        { "Transiciones", "Highpass Riser 4",   mk (up,   { { "type", 1 }, { "dir", 0 }, { "time", 4 }, { "from", 30 }, { "to", 2500 }, { "res", 55 } }) },
        { "Transiciones", "Highpass Riser 8",   mk (up,   { { "type", 1 }, { "dir", 0 }, { "time", 5 }, { "from", 30 }, { "to", 4000 }, { "res", 60 } }) },
        { "Transiciones", "Quita Graves Al Drop", mk (late, { { "type", 1 }, { "dir", 0 }, { "time", 4 }, { "from", 20 }, { "to", 350 } }) },
        { "LFO", "Wah Lento",                   mk (tri,  { { "mode", 1 }, { "type", 2 }, { "time", 2 }, { "from", 400 }, { "to", 2500 }, { "res", 60 } , { "output", 9 }}) },
        { "LFO", "Filtro Que Late 1/4",         mk (bell, { { "mode", 1 }, { "time", 0 }, { "from", 500 }, { "to", 5000 }, { "res", 40 } }) },
        { "LFO", "Muesca Que Gira",             mk (tri,  { { "mode", 1 }, { "type", 3 }, { "time", 3 }, { "from", 300 }, { "to", 6000 }, { "res", 55 } }) },
        { "LFO", "Phaser Oscuro",               mk (tri,  { { "mode", 1 }, { "type", 3 }, { "slope", 3 }, { "time", 4 }, { "from", 200 }, { "to", 3000 } }) },
        { "SEQ", "Escalones De Filtro",         mk (tri,  { { "mode", 3 }, { "time", 2 }, { "from", 400 }, { "to", 6000 }, { "res", 50 } }) },
        { "SEQ", "Gate De Filtro",              mk (sq,   { { "mode", 3 }, { "time", 0 }, { "from", 300 }, { "to", 12000 } }) },
        { "ENV", "Auto Wah (Sigue El Golpe)",   mk (bell, { { "mode", 2 }, { "type", 2 }, { "from", 400 }, { "to", 3000 }, { "res", 60 }, { "smooth", 35 } , { "output", 9 }}) },
        { "ENV", "Se Abre Con El Volumen",      mk (bell, { { "mode", 2 }, { "from", 500 }, { "to", 12000 }, { "smooth", 60 } }) },
        { "Fijos", "Pecera Fija",               mk (bell, { { "run", 0 }, { "cutoff", 450 }, { "water", 85 } }) },
        { "Fijos", "Telefono Fijo",             mk (bell, { { "run", 0 }, { "type", 2 }, { "cutoff", 1500 }, { "res", 50 }, { "drive", 12 } , { "output", 9 }}) },
        { "Fijos", "Lo-Fi Opaco",               mk (bell, { { "run", 0 }, { "cutoff", 3500 }, { "water", 30 }, { "drive", 6 } }) },
        { "Fijos", "Brillo Con Shelf",          mk (bell, { { "run", 0 }, { "type", 5 }, { "cutoff", 6000 }, { "gain", 6 } }) },
        { "Fijos", "Manual (Automatizar)",      mk (bell, { { "run", 0 }, { "cutoff", 20000 } }) },
    };
}

void FilterSweepProcessor::prepareToPlay (double sampleRate, int)
{
    fs = sampleRate;
    for (int c = 0; c < 2; ++c) { for (auto& f : svf[c]) f.reset(); peak[c].reset(); wob[c].assign ((size_t) (fs * 0.05), 0.0f); }
    wobW = 0; lfo = 0; smoothCut = -1; env = 0; freeBeats = 0;
}

float FilterSweepProcessor::shapeAt (float t) const
{
    const float xs[4] = { 0.0f, juce::jmin (val ("p1x"), val ("p2x")), juce::jmax (val ("p1x"), val ("p2x")), 1.0f };
    const float ys[4] = { val ("p0y"), val ("p1x") <= val ("p2x") ? val ("p1y") : val ("p2y"), val ("p1x") <= val ("p2x") ? val ("p2y") : val ("p1y"), val ("p3y") };
    const float sm = val ("smooth") * 0.01f;
    for (int k = 0; k < 3; ++k)
        if (t <= xs[k + 1] || k == 2)
        {
            const float w = juce::jmax (1e-4f, xs[k + 1] - xs[k]);
            float u = juce::jlimit (0.0f, 1.0f, (t - xs[k]) / w);
            const float e = u * u * (3.0f - 2.0f * u);          // suavizado
            u = u + (e - u) * sm;
            return ys[k] + (ys[k + 1] - ys[k]) * u;
        }
    return ys[3];
}

float FilterSweepProcessor::autoValue (float t) const
{
    const int dir = idx ("dir");
    if (dir == 1) t = t < 0.5f ? t * 2.0f : 2.0f - t * 2.0f;
    else if (dir == 2) t = 1.0f - t;
    if (idx ("mode") == 3) t = std::floor (t * 8.0f) / 8.0f + 1.0f / 16.0f;   // SEQ: 8 escalones
    return juce::jlimit (0.0f, 1.0f, shapeAt (juce::jlimit (0.0f, 1.0f, t)));
}

void FilterSweepProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals nd;
    const int nch = juce::jmin (2, buffer.getNumChannels()), n = buffer.getNumSamples();
    if (n == 0 || nch == 0) return;
    host.update (getPlayHead(), n, fs);
    if (! on ("power")) { tap.pushBlock (buffer, nch, n); return; }

    const int mode = idx ("mode"), type = idx ("type"), stages = idx ("slope") + 1;
    const double q = qFromRes (val ("res"));
    const float gainDb = val ("gain");
    const float from = val ("from"), to = val ("to"), amount = val ("amount") * 0.01f, manual = val ("cutoff");
    const bool run = on ("run");
    const double tBeats = timeBars[idx ("time")] * 4.0;
    const int rep = repeatBars[idx ("repeat")];
    const double cyc = rep > 0 ? rep * 4.0 : tBeats;
    const bool isLfo = mode == 1 || mode == 3;
    const float water = val ("water") * 0.01f, drive = dbToGain (val ("drive"));
    const float mix = val ("mix") * 0.01f, outG = dbToGain (val ("output"));
    const float envRel = coefMs (20.0 + val ("smooth") * 6.0, fs), envAtk = coefMs (3.0, fs);
    const int wl = (int) wob[0].size();
    const float sm = 1.0f - std::exp (-1.0f / ((0.004f + val ("smooth") * 0.0004f) * (float) fs));
    const double beat0 = on ("sync") ? juce::jmax (0.0, host.ppq) : freeBeats;
    freeBeats += n / host.samplesPerBeat (fs);
    const double spb = host.samplesPerBeat (fs);

    for (int s = 0; s < n; ++s)
    {
        // fase de la automatizacion
        const double beat = beat0 + s / spb;
        float phase;
        if (isLfo) phase = (float) (std::fmod (beat, tBeats) / tBeats);
        else
        {
            const double inCyc = std::fmod (beat, cyc);
            phase = (float) juce::jmin (1.0, inCyc / tBeats);   // SWEEP: dura TIME y espera hasta que se repita
        }
        const float xin = juce::jmax (std::abs (buffer.getSample (0, s)), std::abs (buffer.getSample (nch - 1, s)));
        env = xin > env ? xin + envAtk * (env - xin) : xin + envRel * (env - xin);
        float v = mode == 2 ? juce::jlimit (0.0f, 1.0f, env * 3.0f) : autoValue (phase);
        const float autoF = from * std::pow (to / from, v);
        const float target = run ? manual * std::pow (autoF / manual, amount) : manual;
        if (smoothCut < 0) smoothCut = target;
        smoothCut += (target - smoothCut) * sm;
        if ((s & 15) == 0)
        {
            const double fc = juce::jlimit (20.0, fs * 0.45, (double) smoothCut);
            for (int c = 0; c < 2; ++c)
            {
                for (int k = 0; k < stages; ++k) svf[c][k].set (fs, fc, (float) (k == stages - 1 ? q : 0.707));
                if (type == 4) peak[c].setPeak (fs, fc, gainDb, q);
                if (type == 5) peak[c].setHighShelf (fs, fc, gainDb, 0.7);
            }
        }
        if (s == n - 1) { phaseNow.store (mode == 2 ? v : phase); cutoffNow.store (smoothCut); envNow.store (v); }
        // debajo del agua: mono + vibrato, mas fuerte cuanto mas cerrado
        lfo += (float) (0.9 / fs); if (lfo >= 1.0f) lfo -= 1.0f;
        const float closed = 1.0f - juce::jlimit (0.0f, 1.0f, (float) (std::log (smoothCut / 20.0) / std::log (1000.0)));
        const float wobAmt = water * closed;
        const float wd = (0.5f + 0.5f * std::sin (lfo * juce::MathConstants<float>::twoPi)) * wobAmt * (float) (fs * 0.004);
        const float l = buffer.getSample (0, s), r = buffer.getSample (nch - 1, s);
        const float mono = (l + r) * 0.5f;
        float in[2] = { l + (mono - l) * wobAmt, r + (mono - r) * wobAmt };
        for (int c = 0; c < nch; ++c)
        {
            float x = in[c];
            wob[c][(size_t) wobW] = x;
            float rp = (float) wobW - 2.0f - wd; while (rp < 0) rp += (float) wl; if (rp >= (float) wl) rp -= (float) wl;
            const int i0 = (int) rp; const float fr = rp - (float) i0;
            const float wv = wob[c][(size_t) i0] * (1 - fr) + wob[c][(size_t) ((i0 + 1) % wl)] * fr;
            x = x + (wv - x) * juce::jmin (1.0f, wobAmt * 2.0f);
            if (drive > 1.01f) x = std::tanh (x * drive) / drive * 1.2f;
            float y = x;
            if (type <= 3)
                for (int k = 0; k < stages; ++k)
                {
                    float lp, bp, hp; svf[c][k].process (y, lp, bp, hp);
                    y = type == 0 ? lp : type == 1 ? hp : type == 2 ? bp * svf[c][k].k : lp + hp;   // BP normalizado
                }
            else y = peak[c].process (y);
            const float dry = buffer.getSample (c, s);
            buffer.setSample (c, s, (dry + (y - dry) * mix) * outG);
        }
        wobW = (wobW + 1) % wl;
    }
    tap.pushBlock (buffer, nch, n);
}

juce::AudioProcessorEditor* FilterSweepProcessor::createEditor()
{
    zfc::setTheme (zfc::steelTheme);
    zfc::bg = juce::Colour (0xff0b0a09); zfc::panel = juce::Colour (0xff12100e);
    zfc::accent = juce::Colour (0xffff7a1c);
    return new FilterSweepEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new FilterSweepProcessor(); }
