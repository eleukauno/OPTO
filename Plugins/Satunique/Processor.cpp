#include "Processor.h"
#include "Editor.h"

using namespace zf;

const juce::StringArray SatuniqueProcessor::models { "CONSOLE", "VALVE", "TAPE", "IRON" };

Layout SatuniqueProcessor::layout()
{
    Layout l;
    l.add (pFloat ("drive",    "Drive",       { 0.0f, 30.0f, 0.1f }, 9.0f, "dB"));
    l.add (pChoice ("model",   "Model",       models, 0));
    l.add (pFloat ("char",     "Character",   { -100.0f, 100.0f, 1.0f }, 20.0f, "", 0));   // - impares / + pares
    // bandas
    l.add (pFloat ("xLow",     "Low / Mid",   rangeSkew (60.0f, 800.0f, 220.0f), 220.0f, "Hz", 0));
    l.add (pFloat ("xHigh",    "Mid / High",  rangeSkew (1000.0f, 12000.0f, 3500.0f), 3500.0f, "Hz", 0));
    l.add (pFloat ("lowDrive", "Low Drive",   { -18.0f, 18.0f, 0.1f }, 0.0f, "dB"));
    l.add (pFloat ("midDrive", "Mid Drive",   { -18.0f, 18.0f, 0.1f }, 0.0f, "dB"));
    l.add (pFloat ("highDrive","High Drive",  { -18.0f, 18.0f, 0.1f }, 0.0f, "dB"));
    l.add (pFloat ("lowLvl",   "Low Level",   { -12.0f, 12.0f, 0.1f }, 0.0f, "dB"));
    l.add (pFloat ("midLvl",   "Mid Level",   { -12.0f, 12.0f, 0.1f }, 0.0f, "dB"));
    l.add (pFloat ("highLvl",  "High Level",  { -12.0f, 12.0f, 0.1f }, 0.0f, "dB"));
    // focus
    l.add (pFloat ("fFreq",    "Focus Freq",  rangeSkew (40.0f, 16000.0f, 1200.0f), 1200.0f, "Hz", 0));
    l.add (pFloat ("fWidth",   "Focus Width", rangeSkew (0.3f, 4.0f, 1.0f), 1.0f, "", 2));
    l.add (pFloat ("fDrive",   "Focus Drive", { 0.0f, 24.0f, 0.1f }, 0.0f, "dB"));
    // tono y salida
    l.add (pFloat ("lows",     "Lows",        { -12.0f, 12.0f, 0.1f }, 0.0f, "dB"));
    l.add (pFloat ("highs",    "Highs",       { -12.0f, 12.0f, 0.1f }, 0.0f, "dB"));
    l.add (pFloat ("mix",      "Mix",         { 0.0f, 100.0f, 1.0f }, 100.0f, "%", 0));
    l.add (pFloat ("output",   "Output",      { -24.0f, 12.0f, 0.1f }, 0.0f, "dB"));
    l.add (pBool ("autoGain",  "Auto Gain",   true));
    l.add (pChoice ("os",      "Oversample",  { "OFF", "2X", "4X", "8X" }, 1));
    return l;
}

SatuniqueProcessor::SatuniqueProcessor()
    : ProcessorBase (BusesProperties()
                        .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true),
                     layout(), "Satunique")
{
    factory = {
        { "Voces", "Voz Al Frente Calida", { { "drive", 9 }, { "model", 0 }, { "char", 30 }, { "midDrive", 3 }, { "fFreq", 2800 }, { "fWidth", 1.2f }, { "fDrive", 6 }, { "highs", 1 } } },
        { "Voces", "Voz Valvular Suave", { { "drive", 8 }, { "model", 1 }, { "char", 55 }, { "lowDrive", -6 }, { "highs", 1.5f }, { "mix", 80 } } },
        { "Voces", "Rap Con Presencia", { { "drive", 12 }, { "model", 0 }, { "char", 20 }, { "fFreq", 3200 }, { "fWidth", 1.4f }, { "fDrive", 10 }, { "lowDrive", -8 } } },
        { "Voces", "Rap Grueso", { { "drive", 14 }, { "model", 3 }, { "char", 40 }, { "lowDrive", 4 }, { "xLow", 180 }, { "fFreq", 900 }, { "fDrive", 6 } } },
        { "Voces", "Trap Melodico Brillo", { { "drive", 7 }, { "model", 2 }, { "char", 10 }, { "highDrive", 6 }, { "xHigh", 4500 }, { "highs", 2 }, { "mix", 75 } } },
        { "Voces", "R&B Sedoso", { { "drive", 6 }, { "model", 1 }, { "char", 60 }, { "highs", -1 }, { "lows", 1 }, { "mix", 70 } } },
        { "Voces", "Voz Radio Saturada", { { "drive", 18 }, { "model", 0 }, { "char", -20 }, { "lowLvl", -12 }, { "highLvl", -8 }, { "fFreq", 1500 }, { "fDrive", 12 } } },
        { "Voces", "Coros Pegados", { { "drive", 10 }, { "model", 2 }, { "char", 20 }, { "lowDrive", -10 }, { "xLow", 250 }, { "mix", 85 } } },
        { "Voces", "Adlibs Sucios", { { "drive", 20 }, { "model", 0 }, { "char", -40 }, { "fFreq", 2000 }, { "fDrive", 14 }, { "lowLvl", -6 }, { "mix", 70 } } },
        { "Voces", "Voz Lo-Fi Cinta", { { "drive", 15 }, { "model", 2 }, { "char", 30 }, { "highs", -4 }, { "highDrive", 4 }, { "mix", 85 } } },
        { "Piano y Guitarra", "Piano Calido", { { "drive", 8 }, { "model", 1 }, { "char", 50 }, { "highs", -1.5f }, { "mix", 75 } } },
        { "Piano y Guitarra", "Piano De Cinta", { { "drive", 12 }, { "model", 2 }, { "char", 25 }, { "highs", -3 }, { "lows", 1 }, { "mix", 85 } } },
        { "Piano y Guitarra", "Piano Lo-Fi Opaco", { { "drive", 16 }, { "model", 2 }, { "char", 30 }, { "highLvl", -6 }, { "highs", -4 } } },
        { "Piano y Guitarra", "Rhodes Con Pelo", { { "drive", 12 }, { "model", 1 }, { "char", 45 }, { "fFreq", 1200 }, { "fDrive", 8 }, { "mix", 80 } } },
        { "Piano y Guitarra", "Keys Consola", { { "drive", 10 }, { "model", 0 }, { "char", 20 }, { "midDrive", 4 } } },
        { "Piano y Guitarra", "Guitarra Limpia Gorda", { { "drive", 8 }, { "model", 3 }, { "char", 35 }, { "lowDrive", 4 }, { "xLow", 220 }, { "mix", 75 } } },
        { "Piano y Guitarra", "Guitarra Crunch", { { "drive", 20 }, { "model", 0 }, { "char", -10 }, { "midDrive", 6 }, { "lowDrive", -8 }, { "mix", 85 } } },
        { "Piano y Guitarra", "Guitarra Acustica Brillo", { { "drive", 6 }, { "model", 1 }, { "char", 40 }, { "highDrive", 6 }, { "xHigh", 5000 }, { "highs", 1.5f }, { "mix", 65 } } },
        { "Piano y Guitarra", "Guitarra Fuzz Controlado", { { "drive", 26 }, { "model", 0 }, { "char", -50 }, { "fFreq", 1500 }, { "fDrive", 10 }, { "lowLvl", -6 }, { "mix", 70 } } },
        { "Piano y Guitarra", "Sample De Soul", { { "drive", 14 }, { "model", 2 }, { "char", 40 }, { "highs", -2 }, { "lows", 2 } } },
        { "Bajo", "808 Que Se Escucha", { { "drive", 10 }, { "model", 3 }, { "xLow", 120 }, { "midDrive", 12 }, { "fFreq", 700 }, { "fDrive", 10 } } },
        { "Bajo", "808 Distorsionado", { { "drive", 18 }, { "model", 0 }, { "char", -30 }, { "xLow", 110 }, { "lowDrive", -6 }, { "midDrive", 10 }, { "mix", 80 } } },
        { "Bajo", "Bajo Valvular", { { "drive", 12 }, { "model", 1 }, { "char", 50 }, { "highs", -2 } } },
        { "Bajo", "Bajo De Cinta", { { "drive", 12 }, { "model", 2 }, { "char", 30 }, { "highs", -2 }, { "lows", 1 } } },
        { "Bajo", "Sub Limpio + Armonicos", { { "drive", 8 }, { "model", 3 }, { "xLow", 100 }, { "lowDrive", -18 }, { "midDrive", 10 }, { "mix", 60 } } },
        { "Bajo", "Bajo Funk Gordo", { { "drive", 10 }, { "model", 3 }, { "char", 40 }, { "xLow", 200 }, { "midDrive", 5 }, { "fFreq", 900 }, { "fDrive", 6 } } },
        { "Bajo", "Reese Agresivo", { { "drive", 20 }, { "model", 0 }, { "char", -40 }, { "midDrive", 6 }, { "highDrive", 4 }, { "mix", 75 } } },
        { "Bajo", "Bajo Electrico Calido", { { "drive", 8 }, { "model", 1 }, { "char", 55 }, { "mix", 70 } } },
        { "Bajo", "Bajo Lo-Fi", { { "drive", 14 }, { "model", 2 }, { "char", 20 }, { "highLvl", -8 }, { "highs", -5 } } },
        { "Bajo", "Sintetizador De Bajo", { { "drive", 14 }, { "model", 0 }, { "char", 10 }, { "fFreq", 1100 }, { "fWidth", 1.5f }, { "fDrive", 8 } } },
        { "Bateria", "Kick Con Pecho", { { "drive", 12 }, { "model", 3 }, { "lowDrive", 10 }, { "xLow", 160 }, { "highDrive", -10 } } },
        { "Bateria", "Kick Con Click", { { "drive", 10 }, { "model", 0 }, { "fFreq", 3500 }, { "fWidth", 1.5f }, { "fDrive", 12 }, { "lowDrive", 4 } } },
        { "Bateria", "Snare Gordo", { { "drive", 14 }, { "model", 1 }, { "char", 40 }, { "midDrive", 6 }, { "xLow", 150 }, { "xHigh", 3500 } } },
        { "Bateria", "Snare Fritado", { { "drive", 18 }, { "model", 0 }, { "char", -40 }, { "fFreq", 1800 }, { "fDrive", 12 } } },
        { "Bateria", "Hats Brillo Sucio", { { "drive", 8 }, { "model", 1 }, { "highDrive", 10 }, { "lowDrive", -18 }, { "midDrive", -10 } } },
        { "Bateria", "Hats Suaves De Cinta", { { "drive", 10 }, { "model", 2 }, { "highs", -3 }, { "mix", 70 } } },
        { "Bateria", "Loop Boom Bap", { { "drive", 14 }, { "model", 2 }, { "char", 30 }, { "highs", -2 }, { "lows", 1.5f } } },
        { "Bateria", "Drums Paralelo Destruido", { { "drive", 28 }, { "model", 0 }, { "char", -60 }, { "mix", 35 } } },
        { "Bateria", "Percusiones Con Pelo", { { "drive", 10 }, { "model", 1 }, { "char", 40 }, { "midDrive", 4 }, { "mix", 75 } } },
        { "Bateria", "Room Saturado", { { "drive", 22 }, { "model", 2 }, { "char", 20 }, { "lowLvl", -6 }, { "mix", 50 } } },
        { "Buses", "Mix Bus Pegamento", { { "drive", 6 }, { "model", 0 }, { "char", 20 }, { "mix", 70 }, { "os", 2 } } },
        { "Buses", "Bus De Drums", { { "drive", 10 }, { "model", 2 }, { "char", 25 }, { "lowDrive", 2 }, { "mix", 65 }, { "os", 2 } } },
        { "Buses", "Bus De Voces", { { "drive", 6 }, { "model", 1 }, { "char", 40 }, { "lowDrive", -6 }, { "mix", 60 }, { "os", 2 } } },
        { "Buses", "Bus De Instrumentos", { { "drive", 7 }, { "model", 2 }, { "char", 20 }, { "mix", 60 }, { "os", 2 } } },
        { "Buses", "Master Color Suave", { { "drive", 4 }, { "model", 2 }, { "char", 10 }, { "mix", 45 }, { "os", 2 } } },
    };
}

// x ya trae el drive. character: -1 (impares, mas duro) .. +1 (pares, mas calido)
float SatuniqueProcessor::shape (int model, float x, float c) noexcept
{
    const float even = juce::jmax (0.0f, c), odd = juce::jmax (0.0f, -c);
    x += 0.30f * even * x * x / (1.0f + x * x);        // asimetria -> armonicos pares
    x *= 1.0f + odd * 0.8f;                            // mas empuje -> mas impares
    float y;
    switch (model)
    {
        case 1:  y = x >= 0 ? 1.0f - std::exp (-x) : -(1.0f - std::exp (x * 1.3f)) / 1.3f; break;   // VALVE
        case 2:  y = (2.0f / juce::MathConstants<float>::pi) * std::atan (x * 1.2f); break;            // TAPE
        case 3:  y = std::tanh (x + 0.2f * x * std::abs (x)); break;                                   // IRON
        default: y = x / std::sqrt (1.0f + x * x); break;                                              // CONSOLE
    }
    return y / (1.0f + odd * 0.4f);
}

void SatuniqueProcessor::prepareToPlay (double sampleRate, int block)
{
    fs = sampleRate;
    os.prepare (block, 3);
    for (int c = 0; c < 2; ++c)
    {
        for (int k = 0; k < 2; ++k) { lp1[c][k].reset(); hp2[c][k].reset(); }
        focusBp[c].reset(); toneLo[c].reset(); toneHi[c].reset(); tapeHf[c].reset();
    }
    rIn = rOut = 0; agDb = 0;
}

void SatuniqueProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals nd;
    const int n = buffer.getNumSamples();
    const int nch = juce::jmin (2, getTotalNumInputChannels(), buffer.getNumChannels());
    if (nch == 0 || n == 0) return;
    if (n > os.maxBlock) prepareToPlay (fs, n);
    if (os.select (idx ("os"))) setLatencySamples (os.latency());
    tapIn.pushBlock (buffer, nch, n);
    const double ofs = fs * OS::factor (os.current);

    const int model = idx ("model");
    const float chr = val ("char") * 0.01f;
    const float xl = val ("xLow"), xh = juce::jmax (val ("xHigh"), xl * 1.5f);
    const float fFreq = val ("fFreq"), fWidth = val ("fWidth");
    for (int c = 0; c < 2; ++c)
    {
        // cruces Linkwitz-Riley de 4to orden (dos Butterworth en serie)
        for (int k = 0; k < 2; ++k) { lp1[c][k].setLowPass (ofs, xl, 0.7071); hp2[c][k].setHighPass (ofs, xh, 0.7071); }
        focusBp[c].setPeak (ofs, fFreq, 0.0, 1.0);   // se reemplaza abajo por un pasa-banda
        {
            // pasa-banda RBJ (ganancia 0 dB en el centro)
            const double w = 2 * kPi * juce::jlimit (20.0, ofs * 0.45, (double) fFreq) / ofs;
            const double q = 1.0 / fWidth * 1.2, al = std::sin (w) / (2 * q), a0 = 1 + al;
            focusBp[c].b0 = al / a0; focusBp[c].b1 = 0; focusBp[c].b2 = -al / a0;
            focusBp[c].a1 = -2 * std::cos (w) / a0; focusBp[c].a2 = (1 - al) / a0;
        }
        toneLo[c].setLowShelf (ofs, 110.0, val ("lows"));
        toneHi[c].setHighShelf (ofs, 9000.0, val ("highs"));
        tapeHf[c].setHighShelf (ofs, 7000.0, model == 2 ? -2.5 : 0.0);   // la cinta redondea los agudos
        for (int k = 0; k < 4; ++k) dc[c][k].prepare (ofs);
    }

    const float drive = val ("drive");
    const float gb[3] = { dbToGain (drive + val ("lowDrive")), dbToGain (drive + val ("midDrive")), dbToGain (drive + val ("highDrive")) };
    const float lvl[3] = { dbToGain (val ("lowLvl")), dbToGain (val ("midLvl")), dbToGain (val ("highLvl")) };
    const float fd = val ("fDrive"), fg = dbToGain (fd + drive * 0.5f);
    const float mix = val ("mix") * 0.01f, outG = dbToGain (val ("output"));
    const bool autoGain = on ("autoGain");

    float inPk = 0;
    for (int c = 0; c < nch; ++c) inPk = juce::jmax (inPk, buffer.getMagnitude (c, 0, n));
    float bandMax[3] = { 0, 0, 0 }, focMax = 0;

    os.process (buffer, nch, n, [&] (float** ch, int nc, int un)
    {
        const float cR = coefMs (300.0, ofs), cA = coefMs (250.0, ofs);
        for (int s = 0; s < un; ++s)
        {
            float si = 0, so = 0;
            for (int c = 0; c < nc; ++c)
            {
                const float x = ch[c][s];
                si += x * x;
                // dividir en 3 bandas (reconstruccion perfecta: mid = x - low - high)
                const float low = lp1[c][1].process (lp1[c][0].process (x));
                const float high = hp2[c][1].process (hp2[c][0].process (x));
                const float mid = x - low - high;
                const float b[3] = { low, mid, high };
                float y = 0;
                for (int k = 0; k < 3; ++k)
                {
                    // saturacion por banda; el drive suma color, no volumen
                    const float sat = shape (model, b[k] * gb[k], chr) / gb[k];
                    y += dc[c][k].process (sat) * lvl[k];
                    bandMax[k] = juce::jmax (bandMax[k], std::abs (b[k] * gb[k]));
                }
                // FOCUS: solo las frecuencias elegidas se ensucian extra (se suman sus armonicos)
                if (fd > 0.05f)
                {
                    const float f = focusBp[c].process (x);
                    const float sat = shape (model, f * fg, chr) / fg;
                    y += dc[c][3].process (sat - f) * 1.6f;
                    focMax = juce::jmax (focMax, std::abs (f * fg));
                }
                y = tapeHf[c].process (y);
                y = toneHi[c].process (toneLo[c].process (y));
                ch[c][s] = x + (y - x) * mix;
                so += ch[c][s] * ch[c][s];
            }
            rIn = si / nc + cR * (rIn - si / nc);
            rOut = so / nc + cR * (rOut - so / nc);
            if (autoGain && rIn > 1e-9f)
            {
                const float want = juce::jlimit (-18.0f, 12.0f, 10.0f * std::log10 ((rIn + 1e-12f) / (rOut + 1e-12f)));
                agDb = want + cA * (agDb - want);
            }
            else if (! autoGain) agDb = cA * agDb;
            const float g = dbToGain (agDb) * outG;
            for (int c = 0; c < nc; ++c) ch[c][s] *= g;
        }
    });

    if (nch == 1 && buffer.getNumChannels() > 1) buffer.copyFrom (1, 0, buffer, 0, 0, n);
    float outPk = 0;
    for (int c = 0; c < nch; ++c) outPk = juce::jmax (outPk, buffer.getMagnitude (c, 0, n));
    for (int k = 0; k < 3; ++k) bandLvl[k] = bandMax[k];
    focusLvl = focMax; autoNow = agDb;
    mIn.pushMax (gainToDb (inPk));
    mOut.pushMax (gainToDb (outPk));
    tapOut.pushBlock (buffer, nch, n);
}

juce::AudioProcessorEditor* SatuniqueProcessor::createEditor()
{
    zfc::setTheme (zfc::redTheme);
    return new SatuniqueEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new SatuniqueProcessor(); }
