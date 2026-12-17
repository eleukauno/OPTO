#include "Processor.h"
#include "Editor.h"

using namespace zf;

const float HustleGraphicProcessor::freqs[numBands] = { 31.0f, 63.0f, 125.0f, 250.0f, 500.0f, 1000.0f, 2000.0f, 4000.0f, 8000.0f, 16000.0f };

Layout HustleGraphicProcessor::layout()
{
    Layout l;
    const char* names[numBands] = { "31 Hz", "63 Hz", "125 Hz", "250 Hz", "500 Hz", "1 kHz", "2 kHz", "4 kHz", "8 kHz", "16 kHz" };
    for (int i = 0; i < numBands; ++i)
        l.add (pFloat (bandId (i), names[i], { -12.0f, 12.0f, 0.1f }, 0.0f, "dB"));
    l.add (pBool  ("loShelf", "Low Shelf",  false));
    l.add (pBool  ("hiShelf", "High Shelf", false));
    l.add (pFloat ("hpf",     "HPF",        rangeSkew (10.0f, 500.0f, 60.0f), 10.0f, "Hz", 0));
    l.add (pFloat ("lpf",     "LPF",        rangeSkew (1500.0f, 22000.0f, 9000.0f), 22000.0f, "Hz", 0));
    l.add (pFloat ("input",   "Input",      { -18.0f, 18.0f, 0.1f }, 0.0f, "dB"));
    l.add (pFloat ("color",   "Color",      { 0.0f, 24.0f, 0.1f }, 6.0f, "dB"));
    l.add (pBool  ("analog",  "Analog",     true));
    l.add (pBool  ("pol",     "Polarity",   false));
    l.add (pBool  ("eqIn",    "EQ In",      true));
    l.add (pFloat ("output",  "Output",     { -18.0f, 18.0f, 0.1f }, 0.0f, "dB"));
    l.add (pChoice ("os",     "Oversample", { "OFF", "2X", "4X" }, 1));
    return l;
}

HustleGraphicProcessor::HustleGraphicProcessor()
    : ProcessorBase (BusesProperties()
                        .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true),
                     layout(), "HustleQualizer2")
{
    // g0..g9 = 31, 63, 125, 250, 500, 1k, 2k, 4k, 8k, 16k
    factory = {
        { "Voces", "Rap Al Frente",          { { "hpf", 90 }, { "g3", -2 }, { "g4", -1.5f }, { "g6", 1.5f }, { "g7", 3 }, { "g8", 2 }, { "g9", 2 }, { "hiShelf", 1 }, { "color", 8 } } },
        { "Voces", "Rap Grueso",             { { "hpf", 70 }, { "g2", 2 }, { "g3", 1 }, { "g5", -1.5f }, { "g7", 2 }, { "color", 10 } } },
        { "Voces", "Trap Melodico Aire",     { { "hpf", 100 }, { "g3", -2.5f }, { "g6", 1 }, { "g8", 3 }, { "g9", 4 }, { "hiShelf", 1 }, { "color", 5 } } },
        { "Voces", "R&B Suave",              { { "hpf", 80 }, { "g3", -1.5f }, { "g5", -1 }, { "g7", -1 }, { "g9", 2.5f }, { "hiShelf", 1 }, { "color", 4 } } },
        { "Voces", "Voz Nasal Arreglada",    { { "hpf", 90 }, { "g5", -3.5f }, { "g6", -2 }, { "g8", 1.5f }, { "color", 6 } } },
        { "Voces", "Voz Oscura A Clara",     { { "hpf", 90 }, { "g2", -2 }, { "g3", -2 }, { "g7", 3.5f }, { "g8", 3 }, { "g9", 3 }, { "hiShelf", 1 }, { "color", 6 } } },
        { "Voces", "Adlibs Telefono",        { { "hpf", 400 }, { "lpf", 4500 }, { "g5", 4 }, { "g6", 3 }, { "color", 18 } } },
        { "Voces", "Coros Atras",            { { "hpf", 150 }, { "g4", -2 }, { "g6", -2 }, { "g9", 3 }, { "hiShelf", 1 }, { "color", 4 } } },
        { "Voces", "Podcast Limpio",         { { "hpf", 80 }, { "g3", -1.5f }, { "g6", 1 }, { "g7", 1.5f }, { "color", 3 } } },
        { "Bateria", "Kick Gordo",           { { "g1", 4 }, { "g3", -3 }, { "g4", -2 }, { "g7", 2.5f }, { "color", 10 } } },
        { "Bateria", "Kick Boom Bap",        { { "g0", 2 }, { "g1", 3 }, { "g4", -2.5f }, { "g6", 2 }, { "lpf", 9000 }, { "color", 12 } } },
        { "Bateria", "Snare Cuerpo",         { { "hpf", 80 }, { "g2", 1 }, { "g3", 3 }, { "g5", -2 }, { "g7", 2 }, { "color", 10 } } },
        { "Bateria", "Snare Crack",          { { "hpf", 120 }, { "g4", -2 }, { "g6", 2 }, { "g7", 3.5f }, { "g8", 2 }, { "color", 9 } } },
        { "Bateria", "Hats Sedosos",         { { "hpf", 300 }, { "g7", -2 }, { "g8", 1 }, { "g9", 3 }, { "hiShelf", 1 }, { "color", 4 } } },
        { "Bateria", "Loop Sucio",           { { "hpf", 40 }, { "g1", 2 }, { "g5", 1.5f }, { "g8", -2 }, { "lpf", 10000 }, { "color", 16 } } },
        { "Bateria", "Room Con Pegada",      { { "g2", 2 }, { "g4", -3 }, { "g6", 2 }, { "color", 14 } } },
        { "Bajo", "808 Que Se Escucha",      { { "g0", 1 }, { "g1", 2 }, { "g4", -2 }, { "g5", 3 }, { "g6", 2 }, { "color", 12 } } },
        { "Bajo", "Bajo Redondo",            { { "g1", 3 }, { "g3", -2 }, { "g7", -2 }, { "lpf", 7000 }, { "color", 8 } } },
        { "Bajo", "Bajo Con Definicion",     { { "g1", 1.5f }, { "g3", -1.5f }, { "g5", 2.5f }, { "g6", 2 }, { "color", 9 } } },
        { "Bajo", "Sub Limpio",              { { "hpf", 25 }, { "g0", 2.5f }, { "g2", -2 }, { "g4", -3 }, { "lpf", 3000 }, { "color", 3 } } },
        { "Instrumentos", "Sample Soul Calido", { { "hpf", 40 }, { "g2", 1.5f }, { "g4", 1 }, { "g8", -2 }, { "g9", -3 }, { "hiShelf", 1 }, { "color", 12 } } },
        { "Instrumentos", "Sample Mas Abierto", { { "hpf", 60 }, { "g3", -2 }, { "g7", 2 }, { "g9", 3 }, { "hiShelf", 1 }, { "color", 6 } } },
        { "Instrumentos", "Piano Brillante",    { { "hpf", 60 }, { "g3", -1.5f }, { "g6", 1 }, { "g8", 2.5f }, { "color", 5 } } },
        { "Instrumentos", "Guitarra Presente",  { { "hpf", 90 }, { "g3", -2 }, { "g6", 2.5f }, { "g7", 2 }, { "color", 8 } } },
        { "Instrumentos", "Pad Fuera Del Medio",{ { "hpf", 120 }, { "g4", -2.5f }, { "g5", -2.5f }, { "g6", -1.5f }, { "color", 5 } } },
        { "Instrumentos", "Radio Vieja",        { { "hpf", 350 }, { "lpf", 3800 }, { "g5", 5 }, { "color", 20 } } },
        { "Buses", "Mix Bus Sonrisa",        { { "g0", 1.5f }, { "g1", 1 }, { "g5", -0.5f }, { "g8", 1 }, { "g9", 1.5f }, { "loShelf", 1 }, { "hiShelf", 1 }, { "color", 4 } } },
        { "Buses", "Bus Drums Punch",        { { "g1", 2 }, { "g4", -2 }, { "g7", 1.5f }, { "color", 10 } } },
        { "Buses", "Bus Voces Aire",         { { "hpf", 80 }, { "g3", -1 }, { "g9", 2 }, { "hiShelf", 1 }, { "color", 5 } } },
        { "Buses", "Master Color",           { { "g0", 0.8f }, { "g9", 0.8f }, { "loShelf", 1 }, { "hiShelf", 1 }, { "color", 6 } } },
        { "Buses", "Limpio (Solo Color)",    { { "color", 8 } } },
    };
}

void HustleGraphicProcessor::prepareToPlay (double sampleRate, int block)
{
    fs = sampleRate;
    os.prepare (block, 2);
    lastOs = -1;
    for (auto& v : last) v = -999.0f;
    for (int c = 0; c < 2; ++c) { for (auto& b : band[c]) b.reset(); hp[c][0].reset(); hp[c][1].reset(); lp[c][0].reset(); lp[c][1].reset(); ironLo[c].reset(); ironHi[c].reset(); }
}

void HustleGraphicProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals nd;
    const int nch = juce::jmin (2, buffer.getNumChannels()), n = buffer.getNumSamples();
    if (n == 0 || nch == 0) return;
    if (n > os.maxBlock) prepareToPlay (fs, n);
    const bool osChanged = os.select (idx ("os"));
    if (osChanged) setLatencySamples (os.latency());
    const double ofs = fs * OS::factor (os.current);

    // recalcular filtros solo si algo cambio
    float now[numBands + 8];
    for (int i = 0; i < numBands; ++i) now[i] = val (bandId (i));
    now[numBands] = val ("hpf"); now[numBands + 1] = val ("lpf");
    now[numBands + 2] = val ("loShelf"); now[numBands + 3] = val ("hiShelf");
    now[numBands + 4] = (float) os.current;
    bool dirty = osChanged;
    for (int i = 0; i < numBands + 5; ++i) if (now[i] != last[i]) { dirty = true; last[i] = now[i]; }
    if (dirty)
        for (int c = 0; c < 2; ++c)
        {
            for (int i = 0; i < numBands; ++i)
            {
                const double f = juce::jmin ((double) freqs[i], ofs * 0.45);
                if (i == 0 && on ("loShelf")) band[c][i].setLowShelf (ofs, 45.0, now[i], 0.7);
                else if (i == numBands - 1 && on ("hiShelf")) band[c][i].setHighShelf (ofs, juce::jmin (11000.0, ofs * 0.4), now[i], 0.7);
                else if (std::abs (now[i]) < 0.05f) band[c][i].setPassthrough();
                else band[c][i].setPeak (ofs, f, now[i], bandQ (now[i]));
            }
            const float h = now[numBands], l = now[numBands + 1];
            for (auto& f : hp[c]) { if (h <= 10.5f) f.setPassthrough(); else f.setHighPass (ofs, h, 0.7071); }
            for (auto& f : lp[c]) { if (l >= 21500.0f) f.setPassthrough(); else f.setLowPass (ofs, juce::jmin ((double) l, ofs * 0.45), 0.7071); }
            ironLo[c].setLowShelf (ofs, 70.0, 0.8, 0.7);       // el transformador suma un poco de peso
            ironHi[c].setHighShelf (ofs, 16000.0, -1.0, 0.7);   // y redondea el aire
            if (osChanged) dc[c].prepare (ofs);
        }

    const float inG = dbToGain (val ("input")) * (on ("pol") ? -1.0f : 1.0f);
    const float outG = dbToGain (val ("output"));
    const bool eq = on ("eqIn"), analog = on ("analog");
    const float drive = dbToGain (val ("color"));
    const float comp = 1.0f / std::pow (drive, 0.85f);   // el color no sube el volumen

    float pin = 0;
    for (int c = 0; c < nch; ++c) pin = juce::jmax (pin, buffer.getMagnitude (c, 0, n));
    mIn.pushMax (gainToDb (pin));

    os.process (buffer, nch, n, [&] (float** ch, int nc, int un)
    {
        for (int c = 0; c < nc; ++c)
        {
            float* d = ch[c];
            for (int s = 0; s < un; ++s)
            {
                float x = d[s] * inG;
                if (eq)
                {
                    x = hp[c][1].process (hp[c][0].process (x));
                    for (auto& b : band[c]) x = b.process (x);
                    x = lp[c][1].process (lp[c][0].process (x));
                }
                if (analog)
                {
                    // etapa de salida con transformador: asimetrica (pares) y suave
                    float y = x * drive * 0.5f;
                    y = std::tanh (y + 0.12f * y * std::abs (y)) * 2.0f;
                    y = dc[c].process (y) * comp;
                    x = ironHi[c].process (ironLo[c].process (y));
                }
                d[s] = x * outG;
            }
        }
    });

    for (int c = nch; c < buffer.getNumChannels(); ++c) buffer.clear (c, 0, n);
    float pout = 0;
    for (int c = 0; c < nch; ++c) pout = juce::jmax (pout, buffer.getMagnitude (c, 0, n));
    mOut.pushMax (gainToDb (pout));
}

juce::AudioProcessorEditor* HustleGraphicProcessor::createEditor()
{
    zfc::setTheme (zfc::blueTheme);
    zfc::realStyle = true;
    zfc::plate = juce::Colour (0xff1d3570);      // azul anodizado
    zfc::engrave = juce::Colour (0xfff3f5fb);
    zfc::led = juce::Colour (0xffffffff);
    return new HustleGraphicEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new HustleGraphicProcessor(); }
