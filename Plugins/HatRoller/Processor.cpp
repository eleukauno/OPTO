#include "Processor.h"
#include "Editor.h"

using namespace zf;

const float HatRollerProcessor::rates[6] = { 4.0f, 6.0f, 8.0f, 12.0f, 16.0f, 24.0f };   // golpes por negra

Layout HatRollerProcessor::layout()
{
    Layout l;
    l.add (pChoice ("rate",   "Rate",      { "1/16", "1/16T", "1/32", "1/32T", "1/64", "1/64T" }, 2));
    l.add (pChoice ("when",   "When",      { "BEAT 4", "BEAT 2+4", "END BAR 2", "END BAR 4", "RANDOM", "ALWAYS" }, 0));
    l.add (pChoice ("rLen",   "Roll Length", { "1/8 NOTE", "1 BEAT", "2 BEATS", "1.5 BEATS" }, 1));
    l.add (pFloat ("prob",    "Probability", { 0.0f, 100.0f, 1.0f }, 100.0f, "%", 0));
    l.add (pFloat ("pitch",   "Pitch Ramp", { -12.0f, 12.0f, 0.1f }, 0.0f, "st"));
    l.add (pFloat ("velRamp", "Velocity Ramp", { -100.0f, 100.0f, 1.0f }, 40.0f, "%", 0));
    l.add (pFloat ("gate",    "Gate",      { 10.0f, 100.0f, 1.0f }, 70.0f, "%", 0));
    l.add (pFloat ("pan",     "Pan Spread",{ 0.0f, 100.0f, 1.0f }, 20.0f, "%", 0));
    l.add (pFloat ("thresh",  "Detect",    { -48.0f, 0.0f, 0.1f }, -30.0f, "dB"));
    l.add (pFloat ("rollLvl", "Roll Level",{ -24.0f, 6.0f, 0.1f }, 0.0f, "dB"));
    l.add (pBool  ("duck",    "Mute Orig During Roll", true));
    l.add (pFloat ("output",  "Output",    { -24.0f, 12.0f, 0.1f }, 0.0f, "dB"));
    return l;
}

HatRollerProcessor::HatRollerProcessor()
    : ProcessorBase (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                      .withOutput ("Output", juce::AudioChannelSet::stereo(), true), layout(), "HatRoller")
{
    factory = {
        { "Trap", "Roll 1/32 En El 4",       { } },
        { "Trap", "Roll Triple En El 4",     { { "rate", 3 } } },
        { "Trap", "Roll 1/64 Rapido",        { { "rate", 4 }, { "rLen", 0 } } },
        { "Trap", "Roll Que Sube",           { { "rate", 2 }, { "pitch", 7 }, { "velRamp", 60 } } },
        { "Trap", "Roll Que Baja",           { { "rate", 2 }, { "pitch", -7 }, { "velRamp", -30 } } },
        { "Trap", "Fin De 2 Compases",       { { "when", 2 }, { "rate", 2 }, { "rLen", 2 } } },
        { "Trap", "Fin De 4 Compases",       { { "when", 3 }, { "rate", 3 }, { "rLen", 3 }, { "pitch", 5 } } },
        { "Trap", "En El 2 Y El 4",          { { "when", 1 }, { "rate", 2 }, { "rLen", 0 } } },
        { "Trap", "Random 50%",              { { "when", 4 }, { "prob", 50 }, { "rate", 2 } } },
        { "Trap", "Random Triples",          { { "when", 4 }, { "prob", 40 }, { "rate", 1 } } },
        { "Drill", "Drill Triples",          { { "rate", 1 }, { "when", 1 }, { "rLen", 1 }, { "pan", 40 } } },
        { "Drill", "Drill 1/32T Paneado",    { { "rate", 3 }, { "pan", 70 }, { "velRamp", 20 } } },
        { "Drill", "Drill Random Paneado",   { { "when", 4 }, { "prob", 60 }, { "rate", 3 }, { "pan", 60 } } },
        { "Efectos", "Buzz Constante",       { { "when", 5 }, { "rate", 4 }, { "gate", 40 } } },
        { "Efectos", "Ametralladora",        { { "when", 5 }, { "rate", 5 }, { "gate", 30 }, { "velRamp", 0 } } },
        { "Efectos", "Rampa De Afinacion",   { { "rate", 4 }, { "rLen", 2 }, { "pitch", 12 }, { "velRamp", 80 } } },
        { "Efectos", "Caida Al Grave",       { { "rate", 4 }, { "rLen", 2 }, { "pitch", -12 } } },
        { "Efectos", "Paneo Ping Pong",      { { "rate", 2 }, { "pan", 100 }, { "when", 1 } } },
        { "Sutil", "Roll Suave Atras",       { { "rate", 0 }, { "rollLvl", -8 }, { "duck", 0 }, { "velRamp", 20 } } },
        { "Sutil", "Fill Corto",             { { "rate", 1 }, { "rLen", 0 }, { "rollLvl", -4 } } },
    };
}

void HatRollerProcessor::prepareToPlay (double sampleRate, int)
{
    fs = sampleRate;
    for (int c = 0; c < 2; ++c) { cap[c].assign ((size_t) (fs * 0.4), 0.0f); hit[c].assign ((size_t) (fs * 0.2), 0.0f); }
    capW = 0; hitLen = 0; env = envSlow = hold = 0; playPos = -1; lastStep = -1; rollActive = false; duckG = 1;
}

void HatRollerProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals nd;
    const int nch = juce::jmin (2, buffer.getNumChannels()), n = buffer.getNumSamples();
    if (n == 0 || nch == 0) return;
    host.update (getPlayHead(), n, fs);
    const double spb = host.samplesPerBeat (fs);
    const float rate = rates[idx ("rate")];
    const int when = idx ("when");
    const float rLenBeats[4] = { 0.5f, 1.0f, 2.0f, 1.5f };
    const float rollBeats = rLenBeats[idx ("rLen")];
    const float prob = val ("prob") * 0.01f;
    const float pitch = val ("pitch"), velRamp = val ("velRamp") * 0.01f, gate = val ("gate") * 0.01f, pan = val ("pan") * 0.01f;
    const float thr = dbToGain (val ("thresh")), rollG = dbToGain (val ("rollLvl")), outG = dbToGain (val ("output"));
    const bool duck = on ("duck");
    const int cl = (int) cap[0].size();
    const float atk = coefMs (0.2, fs), rel = coefMs (20.0, fs), slow = coefMs (50.0, fs);

    float pin = 0;
    for (int c = 0; c < nch; ++c) pin = juce::jmax (pin, buffer.getMagnitude (c, 0, n));
    mIn.pushMax (gainToDb (pin));

    for (int s = 0; s < n; ++s)
    {
        const double beat = host.ppq + s / spb;
        // ---- capturar el ultimo golpe
        float x = 0;
        for (int c = 0; c < 2; ++c) { const float v = buffer.getSample (juce::jmin (c, nch - 1), s); cap[c][(size_t) capW] = v; x = juce::jmax (x, std::abs (v)); }
        env = x > env ? x + atk * (env - x) : x + rel * (env - x);
        envSlow = x + slow * (envSlow - x);
        if (hold > 0) hold -= 1;
        if (hold <= 0 && env > thr && env > envSlow * 1.6f && ! rollActive)
        {
            // guardar desde 2 ms antes del golpe
            const int len = (int) hit[0].size();
            const int start = capW - (int) (0.002 * fs);
            for (int c = 0; c < 2; ++c)
                for (int k = 0; k < len; ++k)
                {
                    const int ri = ((start + k) % cl + cl) % cl;
                    // el golpe se termina de grabar despues: se copia lo que haya y se completa abajo
                    hit[c][(size_t) k] = k < (int) (0.002 * fs) ? cap[c][(size_t) ri] : hit[c][(size_t) k];
                }
            hitLen = (int) (0.002 * fs);
            hold = (float) (0.06 * fs);
        }
        if (hitLen > 0 && hitLen < (int) hit[0].size()) { for (int c = 0; c < 2; ++c) hit[c][(size_t) hitLen] = cap[c][(size_t) capW]; ++hitLen; }
        capW = (capW + 1) % cl;

        // ---- decidir si arranca un roll
        const int beatIdx = (int) std::floor (beat);
        if (beatIdx != lastStep)
        {
            lastStep = beatIdx;
            // se evalua el tiempo donde TERMINA el roll, para que arranque antes si dura mas de un tiempo
            const int target = beatIdx + (int) std::ceil (rollBeats) - 1;
            const int inBar = ((target % 4) + 4) % 4, bar = (int) std::floor (target / 4.0);
            bool trig = false;
            switch (when)
            {
                case 0: trig = inBar == 3; break;
                case 1: trig = inBar == 1 || inBar == 3; break;
                case 2: trig = inBar == 3 && (bar % 2) == 1; break;
                case 3: trig = inBar == 3 && (bar % 4) == 3; break;
                case 4: trig = true; break;
                default: trig = true; break;
            }
            if (trig && (when == 5 || rnd.nextFloat() < prob) && hitLen > 0)
            {
                rollActive = true;
                rollStart = (double) target + 1.0 - rollBeats;
            }
        }
        float outL = buffer.getSample (0, s), outR = buffer.getSample (juce::jmin (1, nch - 1), s);
        float rl = 0, rr = 0;
        if (rollActive)
        {
            const double rp = beat - rollStart;
            if (rp >= 0)
            {
                if (rp >= rollBeats) { rollActive = false; playPos = -1; }
                else
                {
                    const double k = rp * rate;
                    const int hitN = (int) std::floor (k);
                    const double frac = k - hitN;
                    const float prog = (float) (rp / rollBeats);
                    const float stepLen = (float) (spb / rate);
                    const float sp = (float) (frac * stepLen) * std::pow (2.0f, pitch * prog / 12.0f);
                    const float gVel = juce::jlimit (0.05f, 1.6f, 1.0f + velRamp * (prog - 0.5f) * 1.6f);
                    const float panPos = pan * ((hitN & 1) ? 1.0f : -1.0f) * (0.5f + 0.5f * prog);
                    if ((float) frac < gate && sp < (float) hitLen - 1)
                    {
                        const int i0 = (int) sp; const float fr = sp - (float) i0;
                        const float fade = juce::jmin (1.0f, ((float) gate - (float) frac) * 40.0f);
                        const float a = (hit[0][(size_t) i0] * (1 - fr) + hit[0][(size_t) i0 + 1] * fr) * gVel * fade;
                        const float b = (hit[1][(size_t) i0] * (1 - fr) + hit[1][(size_t) i0 + 1] * fr) * gVel * fade;
                        rl = a * (1.0f - juce::jmax (0.0f, panPos)); rr = b * (1.0f + juce::jmin (0.0f, panPos));
                    }
                }
            }
        }
        const float targetDuck = rollActive && duck && beat >= rollStart ? 0.0f : 1.0f;
        duckG += (targetDuck - duckG) * 0.01f;
        outL = (outL * duckG + rl * rollG) * outG;
        outR = (outR * duckG + rr * rollG) * outG;
        buffer.setSample (0, s, nch > 1 ? outL : (outL + outR) * 0.5f);
        if (nch > 1) buffer.setSample (1, s, outR);
    }
    rolling.store (rollActive);
    float pout = 0;
    for (int c = 0; c < nch; ++c) pout = juce::jmax (pout, buffer.getMagnitude (c, 0, n));
    mOut.pushMax (gainToDb (pout));
}

juce::AudioProcessorEditor* HatRollerProcessor::createEditor()
{
    zfc::setTheme (zfc::bordoTheme);
    zfc::tagTitles = true;
    zfc::grime = true;
    return new HatRollerEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new HatRollerProcessor(); }
