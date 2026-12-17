#include "Processor.h"
#include "Editor.h"

using namespace zf;

const juce::StringArray HustlersDistorsionProcessor::styleNames { "TAPE", "CONSOLE", "IRON", "TUBE", "SCREAM" };

static std::unique_ptr<APF> pCut (const juce::String& pid, const juce::String& name, float lo, float hi, float centre,
                                  float def, bool offAtLow)
{
    return std::make_unique<APF> (juce::ParameterID { pid, 1 }, name, rangeSkew (lo, hi, centre), def,
        juce::AudioParameterFloatAttributes().withLabel ("Hz").withStringFromValueFunction ([lo, hi, offAtLow] (float v, int)
        {
            if ((offAtLow && v <= lo + 0.5f) || (! offAtLow && v >= hi - 10.0f)) return juce::String ("OFF");
            return v >= 1000.0f ? juce::String (v / 1000.0f, v >= 10000.0f ? 1 : 2) + " kHz" : juce::String (juce::roundToInt (v)) + " Hz";
        }));
}

Layout HustlersDistorsionProcessor::layout()
{
    Layout l;
    l.add (pFloat ("drive",   "Drive",     { 0.0f, 10.0f, 0.01f }, 3.0f, "", 2));
    l.add (pChoice ("style",  "Style",     styleNames, 0));
    l.add (pCut ("lowCut",    "Low Cut",   10.0f, 1000.0f, 120.0f, 10.0f, true));
    l.add (pBool ("thump",    "Thump",     false));
    l.add (pCut ("highCut",   "High Cut",  1000.0f, 22000.0f, 7000.0f, 22000.0f, false));
    l.add (pBool ("steep",    "Steep",     false));
    l.add (pFloat ("tone",    "Tone",      { -100.0f, 100.0f, 1.0f }, 0.0f, "", 0));
    l.add (pBool ("punish",   "Punish",    false));
    l.add (pBool ("auto",     "Auto",      true));
    l.add (pFloat ("mix",     "Mix",       { 0.0f, 100.0f, 1.0f }, 100.0f, "%", 0));
    l.add (pFloat ("output",  "Output",    { -24.0f, 12.0f, 0.1f }, 0.0f, "dB"));
    l.add (pFloat ("bias",    "Bias",      { -100.0f, 100.0f, 1.0f }, 0.0f, "", 0));
    l.add (pChoice ("os",     "Oversample",{ "OFF", "2X", "4X", "8X" }, 1));
    return l;
}

HustlersDistorsionProcessor::HustlersDistorsionProcessor()
    : ProcessorBase (BusesProperties()
                        .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true),
                     layout(), "HustlersDistorsion")
{
    factory = {
        { "Voces", "Voz Con Pelo", { { "drive", 2.5f }, { "style", 0 }, { "lowCut", 90 }, { "mix", 55 } } },
        { "Voces", "Voz Valvular Calida", { { "drive", 3 }, { "style", 3 }, { "lowCut", 100 }, { "highCut", 14000 }, { "mix", 50 } } },
        { "Voces", "Rap Con Mordida", { { "drive", 4 }, { "style", 1 }, { "lowCut", 120 }, { "tone", 10 }, { "mix", 45 } } },
        { "Voces", "Hook Saturado", { { "drive", 3.5f }, { "style", 0 }, { "lowCut", 110 }, { "mix", 60 }, { "tone", 15 } } },
        { "Voces", "Voz Radio", { { "drive", 5 }, { "style", 1 }, { "lowCut", 450 }, { "highCut", 4000 }, { "steep", 1 }, { "mix", 100 } } },
        { "Voces", "Adlibs Sucios", { { "drive", 6 }, { "style", 4 }, { "lowCut", 250 }, { "highCut", 9000 }, { "mix", 40 } } },
        { "Voces", "Grito Controlado", { { "drive", 6.5f }, { "style", 4 }, { "lowCut", 200 }, { "highCut", 8000 }, { "steep", 1 }, { "mix", 50 } } },
        { "Bateria", "Kick Gordo", { { "drive", 4 }, { "style", 2 }, { "thump", 1 }, { "lowCut", 30 }, { "highCut", 9000 } } },
        { "Bateria", "Kick Con Punch", { { "drive", 3 }, { "style", 1 }, { "lowCut", 25 }, { "tone", 20 }, { "mix", 70 } } },
        { "Bateria", "Snare Crunch", { { "drive", 5 }, { "style", 1 }, { "lowCut", 120 }, { "tone", 20 }, { "mix", 65 } } },
        { "Bateria", "Snare Calido", { { "drive", 3.5f }, { "style", 3 }, { "lowCut", 100 }, { "mix", 60 } } },
        { "Bateria", "Hats Suaves", { { "drive", 2 }, { "style", 0 }, { "lowCut", 300 }, { "tone", -20 }, { "mix", 50 } } },
        { "Bateria", "Drum Bus Pegado", { { "drive", 3 }, { "style", 0 }, { "mix", 45 }, { "os", 2 } } },
        { "Bateria", "Drum Bus Sucio", { { "drive", 6 }, { "style", 3 }, { "punish", 0 }, { "mix", 35 } } },
        { "Bateria", "Loop Lo-Fi", { { "drive", 4.5f }, { "style", 0 }, { "lowCut", 150 }, { "highCut", 6000 }, { "steep", 1 }, { "tone", -25 } } },
        { "Bateria", "Room Aplastado", { { "drive", 7 }, { "style", 1 }, { "mix", 30 } } },
        { "Bajo", "808 Que Se Escucha", { { "drive", 4.5f }, { "style", 2 }, { "bias", 25 }, { "mix", 65 } } },
        { "Bajo", "808 Distorsionado", { { "drive", 6 }, { "style", 1 }, { "lowCut", 25 }, { "mix", 55 } } },
        { "Bajo", "Bajo Valvular", { { "drive", 3.5f }, { "style", 3 }, { "highCut", 7000 } } },
        { "Bajo", "Bajo Electrico Gordo", { { "drive", 3 }, { "style", 2 }, { "thump", 1 }, { "lowCut", 35 }, { "mix", 70 } } },
        { "Bajo", "Reese Sucio", { { "drive", 5.5f }, { "style", 4 }, { "highCut", 9000 }, { "mix", 50 } } },
        { "Bajo", "Sub Con Armonicos", { { "drive", 5 }, { "style", 3 }, { "bias", 40 }, { "mix", 40 } } },
        { "Instrumentos", "Piano De Cinta", { { "drive", 2.5f }, { "style", 0 }, { "tone", -15 }, { "mix", 70 } } },
        { "Instrumentos", "Rhodes Crunch", { { "drive", 3.5f }, { "style", 3 }, { "tone", -10 }, { "mix", 65 } } },
        { "Instrumentos", "Guitarra Crunch", { { "drive", 5 }, { "style", 1 }, { "lowCut", 90 }, { "highCut", 9000 }, { "mix", 80 } } },
        { "Instrumentos", "Guitarra Fuzz", { { "drive", 7.5f }, { "style", 4 }, { "lowCut", 100 }, { "highCut", 7000 }, { "steep", 1 }, { "mix", 80 } } },
        { "Instrumentos", "Synth Agresivo", { { "drive", 6 }, { "style", 1 }, { "tone", 15 }, { "mix", 55 } } },
        { "Instrumentos", "Pad Calido", { { "drive", 2.5f }, { "style", 3 }, { "tone", -20 }, { "mix", 50 } } },
        { "Instrumentos", "Sample Soul Sucio", { { "drive", 4 }, { "style", 0 }, { "lowCut", 80 }, { "highCut", 8000 }, { "tone", -15 } } },
        { "Buses", "Mix Bus Cinta", { { "drive", 1.5f }, { "style", 0 }, { "mix", 45 }, { "os", 2 } } },
        { "Buses", "Mix Bus Consola", { { "drive", 1.8f }, { "style", 1 }, { "mix", 40 }, { "os", 2 } } },
        { "Buses", "Bus De Voces Calido", { { "drive", 2 }, { "style", 3 }, { "lowCut", 80 }, { "mix", 40 }, { "os", 2 } } },
        { "Creativos", "Telefono Roto", { { "drive", 6 }, { "style", 1 }, { "lowCut", 600 }, { "highCut", 3200 }, { "steep", 1 }, { "thump", 1 } } },
        { "Creativos", "Radio Vieja", { { "drive", 5 }, { "style", 0 }, { "lowCut", 400 }, { "highCut", 5000 }, { "steep", 1 }, { "tone", -10 } } },
        { "Creativos", "Destruccion En Paralelo", { { "drive", 9 }, { "style", 4 }, { "punish", 1 }, { "mix", 25 } } },
    };
}

// Curvas de saturacion. x ya viene con la ganancia de drive aplicada.
float HustlersDistorsionProcessor::shape (int style, float x, float bias) noexcept
{
    x += bias;
    switch (style)
    {
        case 0: // TAPE: compresion suave y redonda
            return std::tanh (x * 0.9f) * 1.05f;
        case 1: // CONSOLE: mas "dura" cerca del techo, brillo en los medios agudos
        {
            const float a = std::abs (x);
            return x / std::pow (1.0f + std::pow (a, 2.5f), 0.4f);
        }
        case 2: // IRON: transformador, armonicos pares en los graves
            return std::tanh (x + 0.35f * x * x / (1.0f + x * x));
        case 3: // TUBE: triodo asimetrico
            return x >= 0 ? 1.0f - std::exp (-x) : -(1.0f - std::exp (x * 1.5f)) / 1.5f;
        default: // SCREAM: pentodo, recorte agresivo de impares
        {
            const float h = juce::jlimit (-1.0f, 1.0f, x * 1.4f);
            return 0.55f * h + 0.45f * std::tanh (x * 2.5f);
        }
    }
}

void HustlersDistorsionProcessor::prepareToPlay (double sampleRate, int block)
{
    fs = sampleRate;
    maxBlock = juce::jmax (16, block);
    for (int i = 1; i <= 3; ++i)
    {
        os[i] = std::make_unique<juce::dsp::Oversampling<float>> (2, (size_t) i,
                    juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, true);
        os[i]->initProcessing ((size_t) maxBlock);
    }
    for (int c = 0; c < 2; ++c)
    {
        lowCut[c].reset(); tiltLo[c].reset(); tiltHi[c].reset(); dc[c].prepare (fs);
        for (int k = 0; k < 2; ++k) { pre[c][k].reset(); post[c][k].reset(); hiCut[c][k].reset(); }
    }
    dry.setSize (2, maxBlock);
    osIndex = -1;
    rmsIn = rmsOut = 0; agDb = 0;
    driveS.prepare (fs, 30, val ("drive"));
}

void HustlersDistorsionProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals nd;
    const int n = buffer.getNumSamples();
    const int nch = juce::jmin (2, getTotalNumInputChannels(), buffer.getNumChannels());
    if (nch == 0 || n == 0) return;
    if (n > maxBlock) prepareToPlay (fs, n);

    const int style = juce::jlimit (0, 4, idx ("style"));
    const int osi = idx ("os");
    if (osi != osIndex)
    {
        osIndex = osi;
        if (osi > 0) os[osi]->reset();
        setLatencySamples (osi > 0 ? juce::roundToInt (os[osi]->getLatencyInSamples()) : 0);
    }

    // ---- filtros
    const float lc = val ("lowCut"), hc = val ("highCut"), tone = val ("tone") * 0.01f;
    // pre/de-enfasis de cada estilo (el estilo "elige" que parte del espectro satura mas)
    struct E { float loF, loG, pkF, pkG, pkQ, hiF, hiG; };
    static const E emph[] = { { 100, 2.0f, 3000, 0.0f, 0.7f, 9000, -2.0f },    // TAPE
                              { 120, 0.0f, 2800, 3.0f, 0.8f, 9000, 1.0f },     // CONSOLE
                              { 80,  4.5f, 1200, 0.0f, 0.7f, 8000, -1.5f },    // IRON
                              { 150, 1.0f, 900,  2.0f, 0.6f, 7000, -1.0f },    // TUBE
                              { 200, -2.0f, 1100, 6.0f, 0.9f, 6000, -3.0f } }; // SCREAM
    const E& e = emph[style];
    for (int c = 0; c < 2; ++c)
    {
        if (lc > 10.5f) lowCut[c].setHighPass (fs, lc, on ("thump") ? 1.6 : 0.707);   // THUMP: resonancia en el corte
        else lowCut[c].setPassthrough();
        pre[c][0].setLowShelf (fs, e.loF, e.loG);
        pre[c][1].setPeak (fs, e.pkF, e.pkG, e.pkQ);
        post[c][0].setLowShelf (fs, e.loF, -e.loG * 0.7f);
        post[c][1].setHighShelf (fs, e.hiF, e.hiG);
        tiltLo[c].setLowShelf (fs, 700.0, -tone * 6.0);
        tiltHi[c].setHighShelf (fs, 1400.0, tone * 6.0);
        if (hc < 21990.0f)
        {
            if (on ("steep")) { hiCut[c][0].setLowPass (fs, hc, 0.54); hiCut[c][1].setLowPass (fs, hc, 1.31); }  // 24 dB/oct
            else { hiCut[c][0].setLowPass (fs, hc, 0.707); hiCut[c][1].setPassthrough(); }                      // 12 dB/oct
        }
        else { hiCut[c][0].setPassthrough(); hiCut[c][1].setPassthrough(); }
    }

    float* ch[2] = { buffer.getWritePointer (0), buffer.getWritePointer (nch > 1 ? 1 : 0) };
    float inPk = 0, outPk = 0;
    const float cRms = coefMs (300.0, fs);

    // ---- antes de saturar (frecuencia base)
    for (int c = 0; c < nch; ++c)
    {
        dry.copyFrom (c, 0, buffer, c, 0, n);
        for (int s = 0; s < n; ++s)
        {
            float x = ch[c][s];
            inPk = juce::jmax (inPk, std::abs (x));
            x = lowCut[c].process (x);
            ch[c][s] = pre[c][1].process (pre[c][0].process (x));
        }
    }
    for (int s = 0; s < n; ++s) { const float q = dry.getSample (0, s); rmsIn = q * q + cRms * (rmsIn - q * q); }

    // ---- saturacion (con oversampling)
    const float driveDb = driveS.next (val ("drive")) * 4.2f + (on ("punish") ? 20.0f : 0.0f);
    // el smooth avanza por bloque: suficiente para un knob, evita saltos
    for (int i = 1; i < n; ++i) driveS.next (val ("drive"));
    const float dg = driveGain (driveDb);
    const float bias = val ("bias") * 0.004f;
    juce::dsp::AudioBlock<float> block (buffer.getArrayOfWritePointers(), (size_t) nch, (size_t) n);
    auto up = osIndex > 0 ? os[osIndex]->processSamplesUp (block) : block;
    for (int c = 0; c < nch; ++c)
    {
        float* d = up.getChannelPointer ((size_t) c);
        const float off = shape (style, 0.0f, bias);
        for (size_t s = 0; s < up.getNumSamples(); ++s)
            d[s] = shape (style, d[s] * dg, bias) - off;   // el drive sube el nivel; AUTO lo compensa
    }
    if (osIndex > 0) os[osIndex]->processSamplesDown (block);

    // ---- despues de saturar
    const float mix = val ("mix") * 0.01f;
    const float outG = dbToGain (val ("output"));
    const bool autoOn = on ("auto");
    const float cAg = coefMs (200.0, fs);
    for (int s = 0; s < n; ++s)
    {
        float y[2] = { 0, 0 };
        for (int c = 0; c < nch; ++c)
        {
            float v = dc[c].process (ch[c][s]);
            v = post[c][1].process (post[c][0].process (v));
            v = tiltHi[c].process (tiltLo[c].process (v));
            y[c] = hiCut[c][1].process (hiCut[c][0].process (v));
        }
        // AUTO: iguala el volumen percibido (RMS) entre entrada y salida
        rmsOut = y[0] * y[0] + cRms * (rmsOut - y[0] * y[0]);
        if (autoOn && rmsIn > 1.0e-8f)
        {
            const float want = juce::jlimit (-60.0f, 12.0f, 10.0f * std::log10 ((rmsIn + 1e-12f) / (rmsOut + 1e-12f)));
            agDb = want + cAg * (agDb - want);
        }
        else if (! autoOn) agDb = cAg * agDb;
        const float ag = dbToGain (agDb);
        for (int c = 0; c < nch; ++c)
        {
            const float d = dry.getSample (c, s);
            const float o = (d + (y[c] * ag - d) * mix) * outG;
            ch[c][s] = o;
            outPk = juce::jmax (outPk, std::abs (o));
        }
    }
    if (nch == 1 && buffer.getNumChannels() > 1) buffer.copyFrom (1, 0, buffer, 0, 0, n);
    autoComp = agDb;
    mIn.pushMax (gainToDb (inPk));
    mOut.pushMax (gainToDb (outPk));
}

juce::AudioProcessorEditor* HustlersDistorsionProcessor::createEditor() { return new HustlersDistorsionEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new HustlersDistorsionProcessor(); }
