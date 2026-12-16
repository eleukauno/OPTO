#include "Processor.h"
#include "Editor.h"

using namespace zf;

const juce::StringArray TurntablistProcessor::patterns {
    "BABY", "FORWARD", "BACKWARD", "CHIRP", "TRANSFORM", "FLARE 1-CLICK", "FLARE 2-CLICK", "ORBIT",
    "CRAB", "TEAR", "SCRIBBLE", "STAB", "DRAG", "RELEASE", "COMBO RANDOM", "MANUAL" };
const juce::StringArray TurntablistProcessor::rates { "1/2", "1/4", "1/8", "1/8T", "1/16", "1/16T" };
static const double rateBeats[] = { 2.0, 1.0, 0.5, 1.0 / 3.0, 0.25, 1.0 / 6.0 };

static inline double smooth01 (double x) { x = juce::jlimit (0.0, 1.0, x); return x * x * (3.0 - 2.0 * x); }
// ventana cerrada del fader (un "click") centrada en c con ancho w dentro de una fase
static inline bool click (double ph, double c, double w) { return std::abs (ph - c) < w * 0.5; }

// Cada tecnica: posicion del vinilo (0..1 = largo del golpe) y crossfader (1 abierto, 0 cerrado)
// en funcion de la fase del ciclo (0..1). Primera mitad = golpe hacia adelante, segunda = hacia atras.
void TurntablistProcessor::shape (int p, double ph, double& pos, float& fader) noexcept
{
    const double baby = 0.5 - 0.5 * std::cos (juce::MathConstants<double>::twoPi * ph);
    const double half = ph < 0.5 ? ph * 2.0 : (ph - 0.5) * 2.0;   // fase dentro de cada golpe
    pos = baby; fader = 1.0f;
    switch (p)
    {
        case 0: break;                                                        // BABY: adelante y atras, fader abierto
        case 1: fader = ph < 0.5 ? 1.0f : 0.0f; break;                        // FORWARD: solo se escucha la ida
        case 2: fader = ph < 0.5 ? 0.0f : 1.0f; break;                        // BACKWARD: solo la vuelta
        case 3: fader = half < 0.62 ? 1.0f : 0.0f; break;                     // CHIRP: el fader cierra mientras el disco llega
        case 4: fader = std::fmod (ph * 8.0, 1.0) < 0.42 ? 1.0f : 0.0f;       // TRANSFORM: cortes ritmicos con el disco lento
                pos = 0.5 - 0.5 * std::cos (juce::MathConstants<double>::twoPi * ph); break;
        case 5: fader = click (half, 0.5, 0.14) ? 0.0f : 1.0f; break;         // FLARE 1-CLICK: un corte en cada golpe
        case 6: fader = (click (half, 0.33, 0.11) || click (half, 0.66, 0.11)) ? 0.0f : 1.0f; break;   // FLARE 2-CLICK
        case 7: fader = ph < 0.5 ? ((click (half, 0.33, 0.11) || click (half, 0.66, 0.11)) ? 0.0f : 1.0f)
                                 : (click (half, 0.5, 0.14) ? 0.0f : 1.0f); break;                    // ORBIT: 2 clicks ida, 1 vuelta
        case 8: // CRAB: 4 dedos rapidos al principio de la ida, la vuelta cerrada
            fader = ph < 0.5 && ! (click (half, 0.10, 0.06) || click (half, 0.22, 0.06) || click (half, 0.34, 0.06) || click (half, 0.46, 0.06)) && half < 0.6 ? 1.0f : 0.0f;
            break;
        case 9: // TEAR: la ida en dos tirones con una pausa
            if (ph < 0.5)
            {
                const double h = ph * 2.0;
                pos = h < 0.45 ? 0.5 * smooth01 (h / 0.45) : (h < 0.6 ? 0.5 : 0.5 + 0.5 * smooth01 ((h - 0.6) / 0.4));
            }
            else pos = 1.0 - smooth01 ((ph - 0.5) * 2.0);
            break;
        case 10: // SCRIBBLE: brazo tenso, vibracion rapida y chica
            pos = 0.35 + 0.25 * ph + 0.07 * std::sin (juce::MathConstants<double>::twoPi * ph * 10.0);
            break;
        case 11: // STAB: golpe corto y rapido, vuelve con el fader cerrado
            pos = ph < 0.22 ? smooth01 (ph / 0.22) : 1.0 - smooth01 ((ph - 0.22) / 0.6);
            fader = ph < 0.22 ? 1.0f : 0.0f;
            break;
        case 12: // DRAG: arrastre lento (pitch grave) y vuelta cerrada
            pos = ph < 0.8 ? 0.6 * smooth01 (ph / 0.8) : 0.6 * (1.0 - smooth01 ((ph - 0.8) / 0.2));
            fader = ph < 0.8 ? 1.0f : 0.0f;
            break;
        case 13: // RELEASE: el disco sostenido arranca y acelera hasta la velocidad normal
            pos = ph < 0.25 ? 0.0 : std::pow ((ph - 0.25) / 0.75, 2.0) * 1.0;
            fader = ph < 0.25 ? 0.0f : 1.0f;
            break;
        default: break;
    }
}

Layout TurntablistProcessor::layout()
{
    Layout l;
    l.add (pBool  ("on",       "Scratch On",  true));
    l.add (pChoice ("pattern", "Technique",   patterns, 0));
    l.add (pChoice ("rate",    "Rate",        rates, 2));
    l.add (pFloat ("stroke",   "Stroke",      rangeSkew (30.0f, 900.0f, 200.0f), 220.0f, "ms", 0));
    l.add (pFloat ("cue",      "Cue Offset",  rangeSkew (0.0f, 2000.0f, 400.0f), 300.0f, "ms", 0));
    l.add (pChoice ("capture", "Capture",     { "HOLD", "1 BAR", "2 BARS", "4 BARS" }, 1));
    l.add (pBool  ("capNow",   "Capture Now", false));
    l.add (pChoice ("when",    "When",        { "ALWAYS", "BEAT 4", "BAR 2", "BAR 4" }, 0));
    // manos y fader
    l.add (pFloat ("human",    "Humanize",    { 0.0f, 100.0f, 1.0f }, 25.0f, "%", 0));
    l.add (pFloat ("inertia",  "Platter Mass",{ 0.0f, 100.0f, 1.0f }, 35.0f, "%", 0));
    l.add (pFloat ("cutIn",    "Fader Cut-In",{ 0.1f, 6.0f, 0.01f }, 0.6f, "ms", 2));
    l.add (pBool  ("hamster",  "Hamster",     false));
    l.add (pFloat ("xfader",   "Crossfader",  { 0.0f, 1.0f, 0.001f }, 1.0f, "", 2));
    // vinilo
    l.add (pFloat ("needle",   "Needle Tone", { 0.0f, 100.0f, 1.0f }, 60.0f, "%", 0));
    l.add (pFloat ("noise",    "Vinyl Noise", { 0.0f, 100.0f, 1.0f }, 20.0f, "%", 0));
    l.add (pFloat ("crackle",  "Crackle",     { 0.0f, 100.0f, 1.0f }, 25.0f, "%", 0));
    l.add (pFloat ("drive",    "Mixer Drive", { 0.0f, 100.0f, 1.0f }, 20.0f, "%", 0));
    l.add (pFloat ("tone",     "Tone",        { -100.0f, 100.0f, 1.0f }, 0.0f, "", 0));
    // salida
    l.add (pFloat ("scratch",  "Scratch Lvl", { 0.0f, 150.0f, 1.0f }, 100.0f, "%", 0));
    l.add (pFloat ("dry",      "Dry Level",   { 0.0f, 100.0f, 1.0f }, 0.0f, "%", 0));
    l.add (pBool  ("duck",     "Duck Dry",    true));
    l.add (pFloat ("output",   "Output",      { -24.0f, 12.0f, 0.1f }, 0.0f, "dB"));
    return l;
}

TurntablistProcessor::TurntablistProcessor()
    : ProcessorBase (BusesProperties()
                        .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true),
                     layout(), "Turntablist")
{
    using V = std::vector<std::pair<juce::String, float>>;
    auto add = [this] (const char* cat, const char* name, V v) { factory.push_back ({ cat, name, std::move (v) }); };
    // ---- tecnicas basicas
    add ("Tecnicas", "Baby Scratch",          { { "pattern", 0 }, { "rate", 2 }, { "stroke", 200 } });
    add ("Tecnicas", "Forward Cuts",          { { "pattern", 1 }, { "rate", 2 }, { "stroke", 180 } });
    add ("Tecnicas", "Backward Cuts",         { { "pattern", 2 }, { "rate", 2 }, { "stroke", 180 } });
    add ("Tecnicas", "Chirp",                 { { "pattern", 3 }, { "rate", 2 }, { "stroke", 160 } });
    add ("Tecnicas", "Transformer",           { { "pattern", 4 }, { "rate", 1 }, { "stroke", 260 } });
    add ("Tecnicas", "Flare 1 Click",         { { "pattern", 5 }, { "rate", 2 }, { "stroke", 220 } });
    add ("Tecnicas", "Flare 2 Clicks",        { { "pattern", 6 }, { "rate", 2 }, { "stroke", 240 } });
    add ("Tecnicas", "Orbit",                 { { "pattern", 7 }, { "rate", 2 }, { "stroke", 240 } });
    add ("Tecnicas", "Crab",                  { { "pattern", 8 }, { "rate", 1 }, { "stroke", 260 } });
    add ("Tecnicas", "Tear",                  { { "pattern", 9 }, { "rate", 2 }, { "stroke", 220 } });
    add ("Tecnicas", "Scribble",              { { "pattern", 10 }, { "rate", 1 }, { "stroke", 300 }, { "inertia", 10 } });
    add ("Tecnicas", "Stab",                  { { "pattern", 11 }, { "rate", 2 }, { "stroke", 150 } });
    add ("Tecnicas", "Drag",                  { { "pattern", 12 }, { "rate", 1 }, { "stroke", 260 } });
    add ("Tecnicas", "Release",               { { "pattern", 13 }, { "rate", 1 }, { "stroke", 350 } });
    // ---- en contexto
    add ("Produccion", "Boom Bap Hook Cuts",  { { "pattern", 3 }, { "rate", 2 }, { "stroke", 170 }, { "when", 1 }, { "dry", 100 }, { "crackle", 40 }, { "needle", 70 } });
    add ("Produccion", "Cortes Fin De Compas",{ { "pattern", 14 }, { "rate", 4 }, { "when", 1 }, { "dry", 100 }, { "human", 40 } });
    add ("Produccion", "Scratch Cada 2 Barras", { { "pattern", 5 }, { "rate", 2 }, { "when", 2 }, { "dry", 100 } });
    add ("Produccion", "Fill Ultimo Compas",  { { "pattern", 14 }, { "rate", 4 }, { "when", 3 }, { "dry", 100 }, { "human", 45 } });
    add ("Produccion", "Trap Stabs",          { { "pattern", 11 }, { "rate", 4 }, { "stroke", 110 }, { "when", 1 }, { "dry", 100 }, { "drive", 40 } });
    add ("Produccion", "Vocal Chops Rayados", { { "pattern", 1 }, { "rate", 4 }, { "stroke", 120 }, { "cue", 150 } });
    add ("Produccion", "Lo-Fi Chirps",        { { "pattern", 3 }, { "rate", 2 }, { "noise", 45 }, { "crackle", 60 }, { "tone", -40 }, { "needle", 80 } });
    // ---- turntablism
    add ("Turntablism", "Combo Random 1/8",   { { "pattern", 14 }, { "rate", 2 }, { "human", 50 } });
    add ("Turntablism", "Combo Rapido 1/16",  { { "pattern", 14 }, { "rate", 4 }, { "human", 55 }, { "stroke", 140 } });
    add ("Turntablism", "Crab Rapido",        { { "pattern", 8 }, { "rate", 2 }, { "stroke", 200 }, { "cutIn", 0.3f } });
    add ("Turntablism", "Orbit Tresillo",     { { "pattern", 7 }, { "rate", 3 }, { "stroke", 200 } });
    add ("Turntablism", "Transformer Tresillo", { { "pattern", 4 }, { "rate", 3 }, { "stroke", 220 } });
    add ("Turntablism", "Hamster Flares",     { { "pattern", 6 }, { "rate", 2 }, { "hamster", 1 } });
    add ("Turntablism", "Tear Lento Pesado",  { { "pattern", 9 }, { "rate", 1 }, { "stroke", 450 }, { "inertia", 60 } });
    // ---- manual
    add ("Manual", "Manual (Plato + Fader)",  { { "pattern", 15 }, { "capture", 0 }, { "dry", 100 } });
    add ("Manual", "Manual Lo-Fi",            { { "pattern", 15 }, { "capture", 0 }, { "dry", 100 }, { "noise", 50 }, { "crackle", 60 }, { "tone", -35 } });
}

void TurntablistProcessor::prepareToPlay (double sampleRate, int)
{
    fs = sampleRate;
    rSize = (int) (fs * 8.0); vSize = (int) (fs * vinylSeconds);
    for (int c = 0; c < 2; ++c)
    {
        ring[c].assign ((size_t) rSize, 0.0f); vinyl[c].assign ((size_t) vSize, 0.0f);
        needle[c].reset(); hissHp[c].reset(); hissLp[c] = 0;
    }
    rW = 0; hasVinyl = false; lastCapBar = -1; smPos = lastPos = 0; gate = 1; lastCut = -1; cycleIndex = -1;
}

// copia los ultimos segundos al "vinilo"; el punto de cue queda cueSamples antes del final
void TurntablistProcessor::capture (int cueSamples)
{
    juce::ignoreUnused (cueSamples);
    for (int c = 0; c < 2; ++c)
        for (int i = 0; i < vSize; ++i)
        {
            int idx = rW - vSize + i; while (idx < 0) idx += rSize;
            vinyl[c][(size_t) i] = ring[c][(size_t) (idx % rSize)];
        }
    hasVinyl = true;
    for (size_t i = 0; i < wave.size(); ++i)
    {
        const int a = (int) (i * vSize / wave.size()), b = (int) ((i + 1) * vSize / wave.size());
        float m = 0;
        for (int k = a; k < b; k += 8) m = juce::jmax (m, std::abs (vinyl[0][(size_t) k]));
        wave[i] = m;
    }
    ++waveVersion;
}

static inline float cubic (const std::vector<float>& b, double pos) noexcept
{
    const int n = (int) b.size();
    pos = juce::jlimit (1.0, (double) n - 3.0, pos);
    const int i = (int) pos; const float t = (float) (pos - i);
    const float y0 = b[(size_t) i - 1], y1 = b[(size_t) i], y2 = b[(size_t) i + 1], y3 = b[(size_t) i + 2];
    const float a0 = -0.5f * y0 + 1.5f * y1 - 1.5f * y2 + 0.5f * y3, a1 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3;
    const float a2 = -0.5f * y0 + 0.5f * y2;
    return ((a0 * t + a1) * t + a2) * t + y1;
}

void TurntablistProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals nd;
    const int n = buffer.getNumSamples();
    const int nch = juce::jmin (2, getTotalNumInputChannels(), buffer.getNumChannels());
    if (nch == 0 || n == 0) return;

    double bpm = 120.0, ppq = -1; bool playing = false;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            if (auto b = pos->getBpm()) bpm = juce::jlimit (40.0, 300.0, *b);
            if (auto q = pos->getPpqPosition()) ppq = *q;
            playing = pos->getIsPlaying();
        }
    if (! playing || ppq < 0) ppq = internalPpq;
    const double ppqPerSample = bpm / 60.0 / fs;
    internalPpq = ppq + n * ppqPerSample;

    const bool on = this->on ("on");
    const int pattern = idx ("pattern");
    const double cycleBeats = rateBeats[idx ("rate")];
    const double stroke = val ("stroke") * 0.001 * fs;
    const int cueS = (int) (val ("cue") * 0.001 * fs);
    const int capMode = idx ("capture"), when = idx ("when");
    const float human = val ("human") * 0.01f;
    const double cInertia = coefMs (0.3 + val ("inertia") * 0.12, fs);
    const float cGate = coefMs (val ("cutIn"), fs);
    const bool hamster = this->on ("hamster");
    const float needleAmt = val ("needle") * 0.01f, noise = val ("noise") * 0.01f, crk = val ("crackle") * 0.01f;
    const float drive = val ("drive") * 0.01f, tone = val ("tone") * 0.01f;
    const float scrLvl = val ("scratch") * 0.01f, dryLvl = val ("dry") * 0.01f, outG = dbToGain (val ("output"));
    const bool duck = this->on ("duck");
    const float xf = val ("xfader");
    for (int c = 0; c < 2; ++c) hissHp[c].setHighPass (fs, 800.0);

    float inPk = 0, outPk = 0;
    float* ch[2] = { buffer.getWritePointer (0), buffer.getWritePointer (nch > 1 ? 1 : 0) };
    const bool capBtn = this->on ("capNow");
    bool active = false;

    for (int s = 0; s < n; ++s)
    {
        const float in[2] = { ch[0][s], nch > 1 ? ch[1][s] : ch[0][s] };
        inPk = juce::jmax (inPk, std::abs (in[0]), std::abs (in[1]));
        ring[0][(size_t) rW] = in[0]; ring[1][(size_t) rW] = in[1];
        if (++rW >= rSize) rW = 0;

        const double q = ppq + s * ppqPerSample;
        const double bar = std::floor (q / 4.0);
        // ---- captura del vinilo
        if (capBtn && ! lastCapBtn) capture (cueS);
        if (! hasVinyl && q > 0.0 && (playing || internalPpq > 2.0)) capture (cueS);
        if (capMode > 0)
        {
            const int every = 1 << (capMode - 1);
            const double capBar = std::floor (bar / every) * every;
            if (capBar != lastCapBar && std::fmod (q, 4.0 * every) < 0.05) { capture (cueS); lastCapBar = capBar; }
        }

        // ---- cuando suena el scratch
        const double inBar = std::fmod (q, 4.0);
        bool when_ok = true;
        switch (when)
        {
            case 1: when_ok = inBar >= 3.0; break;                                            // ultimo tiempo del compas
            case 2: when_ok = std::fmod (bar, 2.0) >= 1.0; break;                             // compas por medio
            case 3: when_ok = std::fmod (bar, 4.0) >= 3.0; break;                             // ultimo compas de 4
            default: break;
        }
        active = on && hasVinyl && (when_ok || pattern == 15);

        // ---- posicion del disco y fader
        double pos = 0; float fader = 0;
        if (pattern == 15)
        {
            pos = manualPos.load() * fs / stroke;    // en "golpes"
            fader = xf;
        }
        else
        {
            const double cyc = q / cycleBeats;
            const int ci = (int) std::floor (cyc);
            if (ci != cycleIndex)
            {
                cycleIndex = ci;
                cycleAmp = 1.0f + (rnd.nextFloat() - 0.5f) * human * 0.6f;
                cycleJit = (rnd.nextFloat() - 0.5f) * human * 0.08f;
                comboPattern = rnd.nextInt (14);
            }
            const double ph = juce::jlimit (0.0, 0.9999, cyc - ci + cycleJit);
            shape (pattern == 14 ? comboPattern : pattern, ph, pos, fader);
            pos *= cycleAmp;
            fader *= xf;
        }
        if (hamster) fader = 1.0f - fader;
        if (! active) fader = 0.0f;

        // masa del plato: la mano no mueve el disco instantaneamente
        const double target = pos * stroke;
        smPos = target + cInertia * (smPos - target);
        const double vel = smPos - lastPos;   // muestras por muestra (1 = velocidad normal)
        lastPos = smPos;
        gate = fader + cGate * (gate - fader);

        // ---- lectura del vinilo
        float y[2] = { 0, 0 };
        if (hasVinyl)
        {
            const double readPos = (double) (vSize - cueS - 1) + smPos;
            const float spd = (float) std::abs (vel);
            // la puaa: lenta = opaca y con menos nivel, rapida = brillante
            const float cut = 250.0f + 16000.0f * juce::jlimit (0.0f, 1.0f, std::pow (spd / 1.5f, 0.7f));
            const float useCut = 20000.0f + (cut - 20000.0f) * needleAmt;
            if (std::abs (useCut - lastCut) > 30.0f) { for (auto& f : needle) f.setLowPass (fs, useCut, 0.75); lastCut = useCut; }
            const float lvl = juce::jlimit (0.0f, 1.0f, 0.15f + spd * 0.9f);
            for (int c = 0; c < 2; ++c)
            {
                float v = cubic (vinyl[c], readPos);
                v = needle[c].process (v) * (1.0f - needleAmt * (1.0f - lvl));
                // ruido de vinilo (se mueve con el disco)
                if (noise > 0.001f) { const float w = rnd.nextFloat() * 2 - 1; hissLp[c] += 0.3f * (w - hissLp[c]); v += hissHp[c].process (hissLp[c]) * noise * 0.03f * juce::jmin (1.0f, 0.3f + spd); }
                y[c] = v;
            }
            if (crk > 0.001f && rnd.nextFloat() < 0.0006f * crk * (0.3f + spd)) crackle = (rnd.nextFloat() * 2 - 1) * 0.4f * crk;
            y[0] += crackle; y[1] += crackle * 0.9f; crackle *= 0.8f;
            // mixer: un poco de saturacion y tono
            for (auto& v : y)
            {
                if (drive > 0.001f) { const float k = 1.0f + drive * 4.0f; v = std::tanh (v * k) / k * (1.0f + drive); }
                v *= gate;
            }
            if (std::abs (tone) > 0.01f)
            {
                // inclinacion simple: tone < 0 oscurece, > 0 suma brillo
                for (int c = 0; c < 2; ++c) { toneLp[c] += 0.15f * (y[c] - toneLp[c]); y[c] = tone < 0 ? y[c] + (toneLp[c] - y[c]) * -tone : y[c] + (y[c] - toneLp[c]) * tone; }
            }
        }

        const float dg = dryLvl * (duck && active && gate > 0.05f ? 0.35f : 1.0f);
        for (int c = 0; c < nch; ++c)
        {
            float o = (in[c] * dg + y[c] * scrLvl) * outG;
            const float a = std::abs (o);
            if (a > 0.9f) o = (o < 0 ? -1.0f : 1.0f) * (0.9f + 0.1f * std::tanh ((a - 0.9f) / 0.1f));
            ch[c][s] = o;
            outPk = juce::jmax (outPk, std::abs (o));
        }
        if (s == n - 1) { speedNow = (float) vel; faderNow = gate; }
    }
    lastCapBtn = capBtn;
    if (nch == 1 && buffer.getNumChannels() > 1) buffer.copyFrom (1, 0, buffer, 0, 0, n);
    platterPos = (float) (smPos / fs);
    patternNow = pattern; activeNow = active;
    mIn.pushMax (gainToDb (inPk));
    mOut.pushMax (gainToDb (outPk));
}

juce::AudioProcessorEditor* TurntablistProcessor::createEditor()
{
    zfc::setTheme (zfc::bordoTheme);
    zfc::tagTitles = true;
    zfc::grime = true;
    return new TurntablistEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new TurntablistProcessor(); }
