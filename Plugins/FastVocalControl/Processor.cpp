#include "Processor.h"
#include "Editor.h"

using namespace zf;

Layout FastVocalControlProcessor::layout()
{
    Layout l;
    l.add (pFloat ("target",  "Target",       { -40.0f, 0.0f, 0.1f }, -18.0f, "dB"));
    l.add (pFloat ("rangeLo", "Range Low",    { -18.0f, 0.0f, 0.1f }, -6.0f, "dB"));
    l.add (pFloat ("rangeHi", "Range High",   { 0.0f, 18.0f, 0.1f }, 6.0f, "dB"));
    l.add (pFloat ("vocSens", "Vocal Sens",   { -80.0f, -10.0f, 0.1f }, -45.0f, "dB"));
    l.add (pFloat ("musSens", "Music Sens",   { 0.0f, 100.0f, 1.0f }, 0.0f, "%", 0));
    l.add (pFloat ("attack",  "Attack",       rangeSkew (1.0f, 500.0f, 40.0f), 30.0f, "ms", 0));
    l.add (pFloat ("release", "Release",      rangeSkew (10.0f, 2000.0f, 200.0f), 180.0f, "ms", 0));
    l.add (pFloat ("hold",    "Hold",         rangeSkew (0.0f, 500.0f, 80.0f), 40.0f, "ms", 0));
    l.add (pFloat ("detHpf",  "Detector HPF", rangeSkew (20.0f, 600.0f, 150.0f), 120.0f, "Hz", 0));
    l.add (pFloat ("detLpf",  "Detector LPF", rangeSkew (2000.0f, 20000.0f, 8000.0f), 12000.0f, "Hz", 0));
    l.add (pFloat ("look",    "Lookahead",    { 0.0f, 20.0f, 0.1f }, 10.0f, "ms"));
    l.add (pFloat ("breath",  "Breath Duck",  { 0.0f, 18.0f, 0.1f }, 0.0f, "dB"));
    l.add (pFloat ("output",  "Output",       { -18.0f, 18.0f, 0.1f }, 0.0f, "dB"));
    l.add (pChoice ("detect", "Detector",     { "RMS", "PEAK", "LUFS" }, 0));
    l.add (pChoice ("speed",  "Speed",        { "SLOW", "MID", "FAST", "CUSTOM" }, 3));
    l.add (pBool ("riderOn",  "Ride",         true));
    return l;
}

FastVocalControlProcessor::FastVocalControlProcessor()
    : ProcessorBase (BusesProperties()
                        .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)
                        .withInput ("Music (Sidechain)", juce::AudioChannelSet::stereo(), false),
                     layout(), "FastVocalControl")
{
    factory = {
        { "Voces", "Lead Natural",      { { "target", -18 }, { "rangeLo", -6 }, { "rangeHi", 6 }, { "speed", 1 } } },
        { "Voces", "Lead Al Frente",    { { "target", -14 }, { "rangeLo", -4 }, { "rangeHi", 9 }, { "speed", 2 }, { "vocSens", -42 } } },
        { "Voces", "Rap Parejo",        { { "target", -16 }, { "rangeLo", -8 }, { "rangeHi", 8 }, { "speed", 2 }, { "breath", 4 } } },
        { "Voces", "Trap Melodico",     { { "target", -17 }, { "rangeLo", -6 }, { "rangeHi", 7 }, { "speed", 1 }, { "look", 8 } } },
        { "Voces", "Balada Suave",      { { "target", -20 }, { "rangeLo", -4 }, { "rangeHi", 5 }, { "speed", 0 } } },
        { "Voces", "Coros Pegados",     { { "target", -22 }, { "rangeLo", -5 }, { "rangeHi", 5 }, { "speed", 0 }, { "detect", 2 } } },
        { "Voces", "Adlibs Controlados",{ { "target", -20 }, { "rangeLo", -10 }, { "rangeHi", 4 }, { "speed", 2 }, { "look", 3 } } },
        { "Voces", "Respiros Abajo",    { { "target", -18 }, { "rangeLo", -6 }, { "rangeHi", 6 }, { "speed", 1 }, { "breath", 8 }, { "vocSens", -40 } } },
        { "Voces", "Sigue La Musica",   { { "target", -18 }, { "rangeLo", -6 }, { "rangeHi", 8 }, { "speed", 1 }, { "musSens", 60 } } },
        { "Habla", "Podcast",           { { "target", -16 }, { "rangeLo", -10 }, { "rangeHi", 10 }, { "speed", 1 }, { "detect", 2 }, { "breath", 6 } } },
        { "Habla", "Locucion / Voz Off",{ { "target", -15 }, { "rangeLo", -8 }, { "rangeHi", 8 }, { "speed", 2 }, { "breath", 3 } } },
        { "Instrumentos", "Bajo Parejo",{ { "target", -16 }, { "rangeLo", -6 }, { "rangeHi", 6 }, { "speed", 0 }, { "detHpf", 30 }, { "detLpf", 3000 } } },
        { "Instrumentos", "Guitarra / Keys", { { "target", -20 }, { "rangeLo", -5 }, { "rangeHi", 5 }, { "speed", 0 }, { "detHpf", 80 } } },
    };
    currentName = "Default";
}

void FastVocalControlProcessor::prepareToPlay (double sampleRate, int)
{
    fs = sampleRate;
    const int maxLa = (int) std::ceil (0.020 * fs);
    for (int c = 0; c < 2; ++c) { delay[c].prepare (maxLa); hpf[c].reset(); lpfDet[c].reset(); }
    lookaheadNow = -1;
    rmsSq = scSq = 0; rideDb = 0; phraseDb = -100;
    outSmooth.prepare (fs, 30, val ("output"));
}

void FastVocalControlProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals nd;
    auto main = getBusBuffer (buffer, true, 0);
    const int n = main.getNumSamples();
    const int nch = juce::jmin (2, main.getNumChannels());
    if (nch == 0) return;

    // sidechain (musica)
    const bool hasSc = getBusCount (true) > 1 && getBus (true, 1)->isEnabled();
    juce::AudioBuffer<float> sc;
    if (hasSc) sc = getBusBuffer (buffer, true, 1);

    // velocidad: SLOW / MID / FAST pisan attack y release
    float atkMs = val ("attack"), relMs = val ("release");
    switch (idx ("speed"))
    {
        case 0: atkMs = 80;  relMs = 350; break;
        case 1: atkMs = 25;  relMs = 110; break;
        case 2: atkMs = 8;   relMs = 40;  break;
        default: break;
    }
    const float cAtk = coefMs (atkMs, fs), cRel = coefMs (relMs, fs);
    const int detect = idx ("detect");
    // detector rapido + seguidor de "nivel de frase": sube rapido, baja lento,
    // asi el rider no persigue el principio y el final de cada silaba
    const float winMs = detect == 1 ? 5.0f : (detect == 2 ? 80.0f : 25.0f);
    const float cWin = coefMs (winMs, fs), cSc = coefMs (300.0, fs);
    const float cRise = coefMs (5.0, fs), cFall = coefMs (detect == 2 ? 120.0 : 45.0, fs);
    const float target = val ("target"), lo = val ("rangeLo"), hi = val ("rangeHi");
    const float sens = val ("vocSens"), musK = val ("musSens") * 0.01f, breath = val ("breath");
    const int holdSamples = (int) (val ("hold") * 0.001 * fs);
    const bool ride = on ("riderOn");

    const int la = (int) std::round (val ("look") * 0.001 * fs);
    if (la != lookaheadNow)
    {
        lookaheadNow = la;
        for (auto& d : delay) d.setDelay (la);
        setLatencySamples (la);
    }
    for (int c = 0; c < 2; ++c)
    {
        hpf[c].setHighPass (fs, val ("detHpf"));
        // en modo LUFS el detector se acerca a la ponderacion K (agudos un poco arriba)
        if (detect == 2) lpfDet[c].setHighShelf (fs, 1500.0, 4.0);
        else lpfDet[c].setLowPass (fs, val ("detLpf"));
    }

    float inPk = 0, outPk = 0, scPk = 0;
    float* ch[2] = { main.getWritePointer (0), main.getWritePointer (nch > 1 ? 1 : 0) };

    for (int s = 0; s < n; ++s)
    {
        // detector
        float sq = 0;
        for (int c = 0; c < nch; ++c)
        {
            const float x = ch[c][s];
            inPk = juce::jmax (inPk, std::abs (x));
            const float d = lpfDet[c].process (hpf[c].process (x));
            sq += d * d;
        }
        sq /= (float) nch;
        if (detect == 1) rmsSq = juce::jmax (sq, rmsSq * cWin);        // pico con caida
        else rmsSq = sq + cWin * (rmsSq - sq);
        const float rawDb = 10.0f * std::log10 (rmsSq + 1.0e-12f) + (detect == 1 ? -3.0f : 0.0f);
        phraseDb = rawDb + (rawDb > phraseDb ? cRise : cFall) * (phraseDb - rawDb);
        const float levelDb = phraseDb;

        // musica: sube el target cuando la pista de musica viene mas fuerte
        float tgt = target;
        if (hasSc)
        {
            float q = 0;
            for (int c = 0; c < sc.getNumChannels(); ++c) { const float y = sc.getSample (c, s); q += y * y; scPk = juce::jmax (scPk, std::abs (y)); }
            q /= (float) juce::jmax (1, sc.getNumChannels());
            scSq = q + cSc * (scSq - q);
            if (musK > 0)
            {
                const float scDb = 10.0f * std::log10 (scSq + 1.0e-12f);
                tgt = target + juce::jlimit (-8.0f, 8.0f, (scDb - target) * 0.5f * musK);
            }
        }

        // decision del rider
        float desired = rideDb;
        const bool voice = levelDb > sens;
        if (voice)
        {
            desired = juce::jlimit (lo, hi, tgt - levelDb);
            holdCount = holdSamples;
        }
        else if (holdCount > 0) --holdCount;                         // mantiene la posicion
        else if (breath > 0) desired = juce::jmax (lo - breath, -breath); // respiros / ruido abajo

        if (ride)
        {
            const float c = desired < rideDb ? cAtk : cRel;
            rideDb = desired + c * (rideDb - desired);
        }
        else rideDb = 0;

        const float g = dbToGain (rideDb + outSmooth.next (val ("output")));
        for (int c = 0; c < nch; ++c)
        {
            const float y = delay[c].process (ch[c][s]) * g;
            ch[c][s] = y;
            outPk = juce::jmax (outPk, std::abs (y));
        }
        if (s == n - 1) { levelNow = levelDb; voiceActive = voice; targetNow = tgt; }
    }

    if (nch == 1 && main.getNumChannels() > 1) main.copyFrom (1, 0, main, 0, 0, n);
    rideNow = rideDb;
    mIn.pushMax (gainToDb (inPk));
    mOut.pushMax (gainToDb (outPk));
    mSc.pushMax (gainToDb (scPk));
}

juce::AudioProcessorEditor* FastVocalControlProcessor::createEditor() { return new FastVocalControlEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new FastVocalControlProcessor(); }
