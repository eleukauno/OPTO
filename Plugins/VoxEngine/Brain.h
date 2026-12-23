#pragma once
#include <juce_core/juce_core.h>
#include <map>
#include <vector>

// =====================================================================================
//  ZF - VOX ENGINE: el "cerebro" que traduce una descripcion a valores de DSP.
//  Motor local por reglas (castellano e ingles): detecta estilo y rasgos, arma la cadena,
//  la escala por intensidad y la corrige con el analisis de la voz que entra.
//  No usa internet y nunca corre en el hilo de audio.
// =====================================================================================
namespace vxb
{
    struct Analysis
    {
        bool valid = false; float seconds = 0;
        float rmsDb = -100, peakDb = -100, noiseDb = -100, crestDb = 0;
        // energia relativa (dB respecto de 500 Hz - 2 kHz): graves, barro, presencia, eses, aire
        float low = 0, mud = 0, pres = 0, sib = 0, air = 0;
        // curva de referencia (si cargaron un audio de referencia)
        bool ref = false; float refLow = 0, refMud = 0, refPres = 0, refSib = 0, refAir = 0;
    };

    struct Result
    {
        std::map<juce::String, float> p;     // id de parametro -> valor real
        juce::StringArray report;            // explicacion en castellano
        juce::String style, traits;
    };

    namespace detail
    {
        inline bool has (const juce::String& t, std::initializer_list<const char*> words)
        {
            for (auto* w : words) if (t.contains (juce::String::fromUTF8 (w))) return true;
            return false;
        }
        // devuelve -1 si la palabra aparece negada ("sin reverb", "no tan oscuro", "menos aire"), 1.6 si esta reforzada
        inline float weight (const juce::String& t, std::initializer_list<const char*> words)
        {
            float best = 0.0f;
            for (auto* w : words)
            {
                const juce::String k = juce::String::fromUTF8 (w);
                int i = t.indexOf (k);
                while (i >= 0)
                {
                    const auto before = t.substring (juce::jmax (0, i - 14), i);
                    float v = 1.0f;
                    if (before.contains ("sin ") || before.contains ("no ") || before.contains ("menos ") || before.contains ("without ") || before.contains ("less ") || before.contains ("not ") || before.contains ("nada de ")) v = -1.0f;
                    else if (before.contains ("muy ") || before.contains ("very ") || before.contains ("super") || before.contains ("mucho") || before.contains ("mas ") || before.contains ("más ") || before.contains ("more ") || before.contains ("extra") || before.contains ("bien ")) v = 1.6f;
                    if (std::abs (v) > std::abs (best)) best = v;
                    i = t.indexOf (i + 1, k);
                }
            }
            return best;
        }
    }

    inline const juce::StringArray& styleNames()
    {
        static const juce::StringArray s { "TRAP", "DARK TRAP", "DRILL", "R&B", "BOOM BAP", "MELODIC RAP", "REGGAETON", "AFROBEAT", "POP", "AD-LIBS", "BACKGROUND VOCALS", "CLEAN VOCALS" };
        return s;
    }

    // plantilla de cada estilo (valores para intensidad BALANCED)
    inline std::map<juce::String, float> styleBase (int s)
    {
        std::map<juce::String, float> p {
            { "cOn", 1 }, { "cThr", -22 }, { "cRatio", 3.5f }, { "cAtk", 6 }, { "cRel", 90 }, { "cKnee", 6 }, { "cMakeup", 0 }, { "cAuto", 1 }, { "cMix", 100 },
            { "eOn", 1 }, { "eTilt", 0 }, { "eLow", 0 }, { "eLowF", 120 }, { "eMid", 0 }, { "eMidF", 1000 }, { "eMidQ", 1 }, { "eHigh", 0 }, { "eHighF", 8000 }, { "eHpf", 85 }, { "eMode", 0 }, { "eAuto", 30 },
            { "nOn", 1 }, { "nAmt", 50 }, { "nPres", 40 }, { "nClar", 40 }, { "nAir", 35 }, { "nDet", 25 }, { "nDess", 40 }, { "nDessF", 6500 }, { "nNoise", 0 },
            { "mOn", 1 }, { "mMode", 1 }, { "mMix", 20 }, { "mWidth", 120 }, { "mDepth", 35 }, { "mOct", 0 }, { "mOctMix", 0 },
            { "sOn", 1 }, { "sAmt", 25 }, { "rOn", 1 }, { "rAlgo", 0 }, { "rSize", 45 }, { "rDecay", 1.4f }, { "rPre", 25 }, { "rMix", 60 },
            { "dOn", 0 }, { "dMode", 1 }, { "dTime", 3 }, { "dFb", 30 }, { "dMix", 45 }, { "dTone", 55 },
            { "gOn", 1 }, { "gDrive", 2 }, { "gSat", 20 }, { "gLimit", 30 }, { "gMix", 100 } };
        auto set = [&p] (std::initializer_list<std::pair<const char*, float>> v) { for (auto& kv : v) p[kv.first] = kv.second; };
        switch (s)
        {
            case 0: set ({ { "cThr", -26 }, { "cRatio", 5 }, { "cAtk", 3 }, { "cRel", 70 }, { "eHigh", 3 }, { "eTilt", 1.5f }, { "nPres", 60 }, { "nAir", 55 }, { "nDet", 40 }, { "nDess", 55 },
                         { "mMix", 25 }, { "sAmt", 22 }, { "rDecay", 1.2f }, { "dOn", 1 }, { "dTime", 3 }, { "dFb", 28 }, { "dMix", 35 }, { "gDrive", 4 }, { "gSat", 30 }, { "gLimit", 45 } }); break;
            case 1: set ({ { "cThr", -26 }, { "cRatio", 5 }, { "eTilt", -2 }, { "eLow", 2 }, { "eHigh", -1 }, { "eHighF", 6000 }, { "nPres", 35 }, { "nAir", 20 }, { "nClar", 50 },
                         { "mMode", 1 }, { "mMix", 28 }, { "mOct", 1 }, { "mOctMix", 18 }, { "sAmt", 35 }, { "rAlgo", 1 }, { "rSize", 65 }, { "rDecay", 2.6f }, { "dOn", 1 }, { "dTime", 2 }, { "dMode", 0 }, { "dFb", 40 }, { "dTone", 35 },
                         { "gDrive", 6 }, { "gSat", 45 }, { "gLimit", 45 } }); break;
            case 2: set ({ { "cThr", -28 }, { "cRatio", 6 }, { "cAtk", 2 }, { "cRel", 60 }, { "eLow", -2 }, { "eMid", 2 }, { "eMidF", 1600 }, { "eHigh", 2 }, { "nPres", 65 }, { "nClar", 55 }, { "nDet", 45 },
                         { "mMix", 15 }, { "sAmt", 14 }, { "rAlgo", 2 }, { "rDecay", 0.8f }, { "gDrive", 7 }, { "gSat", 50 }, { "gLimit", 55 } }); break;
            case 3: set ({ { "cThr", -22 }, { "cRatio", 3 }, { "cAtk", 10 }, { "cRel", 140 }, { "eLow", 1.5f }, { "eHigh", 2.5f }, { "eHighF", 10000 }, { "nPres", 35 }, { "nAir", 65 }, { "nDess", 50 },
                         { "mMode", 0 }, { "mMix", 25 }, { "mWidth", 150 }, { "sAmt", 32 }, { "rAlgo", 0 }, { "rDecay", 1.9f }, { "rPre", 40 }, { "dOn", 1 }, { "dTime", 2 }, { "dFb", 30 }, { "dMix", 30 }, { "gSat", 15 }, { "gLimit", 25 } }); break;
            case 4: set ({ { "cThr", -24 }, { "cRatio", 4 }, { "cAtk", 8 }, { "cRel", 110 }, { "eLow", 2 }, { "eHigh", -1 }, { "eHpf", 100 }, { "nPres", 50 }, { "nAir", 15 }, { "nClar", 45 },
                         { "mMix", 10 }, { "sAmt", 14 }, { "rAlgo", 2 }, { "rSize", 35 }, { "rDecay", 0.9f }, { "gDrive", 5 }, { "gSat", 45 }, { "gLimit", 30 } }); break;
            case 5: set ({ { "cThr", -24 }, { "cRatio", 4 }, { "eHigh", 2 }, { "nPres", 50 }, { "nAir", 50 }, { "mMode", 1 }, { "mMix", 30 }, { "mWidth", 140 }, { "sAmt", 34 }, { "rAlgo", 1 }, { "rDecay", 2.2f },
                         { "dOn", 1 }, { "dTime", 4 }, { "dMode", 2 }, { "dFb", 35 }, { "dMix", 35 }, { "gSat", 25 }, { "gLimit", 35 } }); break;
            case 6: set ({ { "cThr", -25 }, { "cRatio", 4.5f }, { "cAtk", 4 }, { "eHigh", 3 }, { "eMid", 1.5f }, { "eMidF", 2500 }, { "nPres", 60 }, { "nAir", 50 }, { "nDess", 55 },
                         { "mMode", 1 }, { "mMix", 30 }, { "sAmt", 26 }, { "rAlgo", 0 }, { "dOn", 1 }, { "dTime", 4 }, { "dMode", 2 }, { "dFb", 25 }, { "gDrive", 3 }, { "gSat", 25 }, { "gLimit", 45 } }); break;
            case 7: set ({ { "cThr", -22 }, { "cRatio", 3.5f }, { "eLow", 1 }, { "eHigh", 2 }, { "nPres", 45 }, { "nAir", 55 }, { "mMode", 0 }, { "mMix", 22 }, { "mWidth", 145 }, { "sAmt", 30 }, { "rAlgo", 2 }, { "rDecay", 1.3f },
                         { "dOn", 1 }, { "dTime", 5 }, { "dMode", 2 }, { "dFb", 30 }, { "dMix", 30 }, { "gSat", 20 } }); break;
            case 8: set ({ { "cThr", -24 }, { "cRatio", 4 }, { "eHigh", 3 }, { "eHighF", 10000 }, { "nPres", 55 }, { "nAir", 60 }, { "nDess", 55 }, { "mMode", 1 }, { "mMix", 22 }, { "sAmt", 28 },
                         { "rAlgo", 0 }, { "rDecay", 1.6f }, { "dOn", 1 }, { "dTime", 2 }, { "dFb", 25 }, { "dMix", 30 }, { "gSat", 15 }, { "gLimit", 50 } }); break;
            case 9: set ({ { "cThr", -28 }, { "cRatio", 7 }, { "cAtk", 1.5f }, { "eMode", 1 }, { "eHpf", 250 }, { "eHigh", 3 }, { "nPres", 70 }, { "nDet", 50 }, { "mMode", 2 }, { "mMix", 40 }, { "mWidth", 180 },
                         { "sAmt", 38 }, { "rAlgo", 0 }, { "dOn", 1 }, { "dTime", 4 }, { "dMode", 2 }, { "dFb", 40 }, { "dMix", 50 }, { "gDrive", 6 }, { "gSat", 45 }, { "gLimit", 50 } }); break;
            case 10: set ({ { "cThr", -26 }, { "cRatio", 4 }, { "cAtk", 12 }, { "eHpf", 180 }, { "eLow", -3 }, { "eHigh", 2 }, { "eTilt", 1 }, { "nPres", 25 }, { "nAir", 55 }, { "nDess", 65 },
                          { "mMode", 0 }, { "mMix", 45 }, { "mWidth", 190 }, { "mDepth", 55 }, { "sAmt", 45 }, { "rAlgo", 1 }, { "rSize", 70 }, { "rDecay", 2.8f }, { "gSat", 10 }, { "gLimit", 20 } }); break;
            case -1: break;   // cadena neutra (sin estilo)
            default: set ({ { "cThr", -18 }, { "cRatio", 2.5f }, { "cAtk", 12 }, { "cRel", 140 }, { "nPres", 25 }, { "nAir", 25 }, { "nDet", 10 }, { "mOn", 0 }, { "mMix", 0 }, { "sAmt", 10 },
                           { "rAlgo", 2 }, { "rDecay", 0.8f }, { "gDrive", 0 }, { "gSat", 5 }, { "gLimit", 15 } }); break;
        }
        return p;
    }

    inline int detectStyle (const juce::String& t, bool& found)
    {
        using detail::has;
        found = true;
        if (has (t, { "dark trap", "trap oscuro", "trap dark" })) return 1;
        if (has (t, { "ad-lib", "adlib", "ad lib", "adlibs" })) return 9;
        if (has (t, { "background", "backing", "coros", "coro ", "armonia", "armonía", "harmon", "bgv" })) return 10;
        if (has (t, { "drill" })) return 2;
        if (has (t, { "r&b", "rnb", "r n b", "soul", "neo soul" })) return 3;
        if (has (t, { "boom bap", "boombap", "old school", "90s", "noventa" })) return 4;
        if (has (t, { "melodic", "melodico", "melódico", "melodica", "melódica", "autotune", "auto-tune" })) return 5;
        if (has (t, { "reggaeton", "reggaetón", "regueton", "perreo", "dembow", "latin" })) return 6;
        if (has (t, { "afro", "afrobeat", "amapiano", "afroswing" })) return 7;
        if (has (t, { "pop", "radio" })) return 8;
        if (has (t, { "clean", "limpi", "natural", "transparent", "sin efecto", "podcast", "locucion", "locución", "spoken" })) return 11;
        if (has (t, { "trap", "rap", "hip hop", "hiphop", "urbano" })) return 0;
        found = false;
        return 0;
    }

    inline void clampAll (std::map<juce::String, float>& p)
    {
        auto c = [&p] (const char* k, float lo, float hi) { if (p.count (k)) p[k] = juce::jlimit (lo, hi, p[k]); };
        c ("inGain", -24, 24); c ("cThr", -48, 0); c ("cRatio", 1, 20); c ("cAtk", 0.1f, 100); c ("cRel", 10, 1000); c ("cKnee", 0, 18); c ("cMakeup", -6, 24); c ("cMix", 0, 100);
        c ("eTilt", -6, 6); c ("eLow", -12, 12); c ("eMid", -12, 12); c ("eHigh", -12, 12); c ("eHpf", 20, 400); c ("eLowF", 40, 600); c ("eMidF", 200, 8000); c ("eHighF", 2000, 16000); c ("eAuto", 0, 100);
        for (auto* k : { "nAmt", "nPres", "nClar", "nAir", "nDet", "nDess", "nNoise", "mMix", "mDepth", "mOctMix", "sAmt", "rSize", "rMix", "dFb", "dMix", "dTone", "gSat", "gLimit", "gMix" }) c (k, 0, 100);
        c ("mWidth", 0, 200); c ("rDecay", 0.2f, 8); c ("rPre", 0, 200); c ("gDrive", 0, 18); c ("dFb", 0, 85);
    }

    // ---------------------------------------------------------------- generador
    inline Result generate (const juce::String& prompt, int intensity, const Analysis* an)
    {
        using detail::weight;
        Result r;
        const juce::String t = " " + prompt.toLowerCase().replace ("\n", " ") + " ";
        bool found = false;
        const int style = detectStyle (t, found);
        auto p = styleBase (found ? style : -1);
        r.style = found ? styleNames()[style] : juce::String ("VOCAL");
        r.report.add (found ? "Estilo detectado: " + r.style : juce::String ("No nombraste un estilo: arranco de una cadena de voz neutra y la llevo hacia lo que pediste."));

        juce::StringArray traits;
        auto add = [&p] (const char* k, float d) { p[k] += d; };
        const float warm  = weight (t, { "warm", "calid", "cálid", "suave", "smooth", "intim", "íntim", "analog", "analóg", "redond", "round", "dulce", "sweet" });
        const float brite = weight (t, { "bright", "brill", "crisp", "nitid", "nítid", "brillo", "shiny", "cristal" });
        const float aggr  = weight (t, { "aggress", "agresiv", "fuerte", "duro", "dura ", "punchy", "upfront", "al frente", "adelante", "en la cara", "in your face", "potente", "power" });
        const float dark  = weight (t, { "dark", "oscur", "sombr", "grave", "deep", "profund" });
        const float airy  = weight (t, { "air", "aire", "aired", "breath", "respir", "sedos", "silky", "seda" });
        const float wide  = weight (t, { "wide", "ancho", "ancha", "abiert", "stereo", "estereo", "estéreo", "amplio" });
        const float atmo  = weight (t, { "atmosph", "atmosf", "atmósf", "ambient", "espacial", "etere", "étere", "ethereal", "dream", "sueño", "nube", "cloud", "lejan", "distant" });
        const float verb  = weight (t, { "reverb", "sala", "hall", "plate", "room", "catedral", "cathedral", "espacio" });
        const float echo  = weight (t, { "delay", " eco", "echo", "ping pong", "ping-pong", "repetic", "slapback", "slap" });
        const float comp  = weight (t, { "compress", "comprim", "radio", "controlad", "parej", "consistent", "even", "aplast", "squash", "glued", "pegad" });
        const float natur = weight (t, { "natural", "transparent", "transparen", "clean", "limpi", "sin procesar", "honest", "real" });
        const float satur = weight (t, { "saturat", "saturad", "distor", "sucio", "sucia", "dirty", "gritty", "crunch", "lofi", "lo-fi", "telefono", "teléfono", "phone", "tape", "cinta", "analog" });
        const float dbl   = weight (t, { "double", "doble", "doblad", "grueso", "gruesa", "thick", "gordo", "gorda", "fat " });
        const float chor  = weight (t, { "chorus", "coro " });
        const float octv  = weight (t, { "octav", "octave", "sub " });
        const float dry   = weight (t, { " dry", "seco", "seca", "cerca", "close", "pegado a la cara", "sin reverb", "sin efectos" });
        const float pres  = weight (t, { "presen", "claro", "clara", "clear", "inteligib", "definid", "articul" });
        const float body  = weight (t, { "body", "cuerpo", "lleno", "llena", "full", "calor" });
        const float sib   = weight (t, { "eses", "sibil", "sss", "esse" });
        const float noise = weight (t, { "ruido", "noise", "hiss", "soplido", "room noise" });

        auto trait = [&traits] (float w, const char* name) { if (w > 0.1f) traits.add (name); };
        trait (warm, "calida"); trait (brite, "brillante"); trait (aggr, "agresiva"); trait (dark, "oscura"); trait (airy, "con aire"); trait (wide, "ancha");
        trait (atmo, "atmosferica"); trait (comp, "comprimida"); trait (natur, "natural"); trait (satur, "saturada"); trait (dbl, "doblada"); trait (dry, "seca");

        // ---- rasgos -> parametros reales
        add ("eTilt", -1.5f * warm + 2.0f * brite - 2.2f * dark); add ("eLow", 1.5f * warm + 1.5f * body + 1.0f * dark); add ("eHigh", 2.5f * brite - 2.0f * warm - 2.5f * dark + 1.0f * airy);
        add ("nAir", 25.0f * airy + 15.0f * brite - 20.0f * dark - 10.0f * warm); add ("nPres", 20.0f * aggr + 15.0f * pres - 10.0f * warm); add ("nDet", 15.0f * aggr + 10.0f * brite - 10.0f * warm);
        add ("nClar", 12.0f * pres + 8.0f * aggr); add ("nDess", 12.0f * brite + 10.0f * airy + 30.0f * sib);
        add ("cThr", -5.0f * aggr - 6.0f * comp + 5.0f * natur); add ("cRatio", 2.0f * aggr + 2.5f * comp - 1.2f * natur - 0.8f * warm); add ("cAtk", -1.5f * aggr + 4.0f * natur + 3.0f * warm);
        add ("gSat", 25.0f * satur + 10.0f * aggr + 8.0f * warm - 12.0f * natur); add ("gDrive", 3.0f * satur + 2.0f * aggr - 1.5f * natur); add ("gLimit", 15.0f * comp + 12.0f * aggr - 10.0f * natur);
        add ("mMix", 15.0f * wide + 18.0f * dbl + 10.0f * atmo - 12.0f * natur - 10.0f * dry); add ("mWidth", 40.0f * wide + 15.0f * atmo - 25.0f * dry);
        add ("sAmt", 18.0f * atmo + 12.0f * verb + 6.0f * echo - 12.0f * dry - 8.0f * natur - 6.0f * aggr); add ("rDecay", 1.0f * atmo + 0.5f * verb - 0.5f * dry); add ("rSize", 20.0f * atmo - 15.0f * dry);
        if (warm > 0.1f) { add ("nAmt", -5); p["dMode"] = p["dOn"] > 0.5f ? 0.0f : p["dMode"]; }
        if (dbl > 0.1f) p["mMode"] = 1;
        if (chor > 0.1f) p["mMode"] = 0;
        if (octv > 0.1f) { p["mOct"] = dark > 0.1f ? 1.0f : 3.0f; p["mOctMix"] = juce::jmax (p["mOctMix"], 22.0f); }
        if (echo > 0.1f) p["dOn"] = 1; else if (echo < -0.1f) p["dOn"] = 0;
        if (verb < -0.1f) p["rOn"] = 0;
        if (t.contains ("hall") || t.contains ("catedral") || t.contains ("cathedral")) p["rAlgo"] = 1;
        else if (t.contains ("plate") || t.contains ("placa")) p["rAlgo"] = 0;
        else if (t.contains ("room") || t.contains ("habitac") || t.contains ("cuarto")) p["rAlgo"] = 2;
        if (t.contains ("ping")) { p["dMode"] = 2; p["dOn"] = 1; }
        if (t.contains ("tape") || t.contains ("cinta")) p["dMode"] = 0;
        if (t.contains ("slap")) { p["dTime"] = 6; p["dFb"] = 8; p["dOn"] = 1; }
        if (t.contains ("radio") || t.contains ("telefon") || t.contains ("teléfon") || t.contains ("phone")) { p["eHpf"] = 320; p["eHigh"] = -6; p["eHighF"] = 4500; p["eMid"] = 5; p["eMidF"] = 1500; p["gSat"] += 20; }
        if (noise > 0.1f) p["nNoise"] = 45;
        if (natur > 0.1f) { p["mMix"] *= 0.4f; p["sAmt"] *= 0.6f; }
        if (dry > 0.1f) { p["sAmt"] *= 0.35f; p["dOn"] = 0; }

        // ---- intensidad: escala lo que se "procesa" alrededor del punto BALANCED
        static const float k[3] = { 0.55f, 1.0f, 1.5f };
        const float ki = k[juce::jlimit (0, 2, intensity)];
        p["cThr"] = -12.0f + (p["cThr"] + 12.0f) * ki;
        p["cRatio"] = 1.0f + (p["cRatio"] - 1.0f) * ki;
        p["nAmt"] = p["nAmt"] * (0.6f + 0.4f * ki);
        p["gSat"] *= ki; p["gDrive"] *= ki; p["gLimit"] *= ki;
        p["mMix"] *= (0.5f + 0.5f * ki); p["sAmt"] *= (0.6f + 0.4f * ki);
        p["eHigh"] *= (0.7f + 0.3f * ki); p["eLow"] *= (0.7f + 0.3f * ki);
        r.report.add (juce::String ("Intensidad ") + juce::StringArray { "SUBTLE", "BALANCED", "AGGRESSIVE" }[juce::jlimit (0, 2, intensity)] + ": compresion " + juce::String (p["cRatio"], 1) + ":1, saturacion " + juce::String ((int) p["gSat"]) + " %.");
        if (! traits.isEmpty()) r.report.add ("Rasgos que entendi: " + traits.joinIntoString (", ") + ".");
        r.traits = traits.joinIntoString (", ");

        // ---- analisis de la voz real
        if (an != nullptr && an->valid && an->rmsDb > -60.0f)
        {
            const float stage = juce::jlimit (-18.0f, 18.0f, -20.0f - an->rmsDb);
            p["inGain"] = std::round (stage * 2.0f) / 2.0f;
            r.report.add ("Analice " + juce::String (an->seconds, 1) + " s de tu voz: nivel " + juce::String (an->rmsDb, 1) + " dB RMS, pico " + juce::String (an->peakDb, 1) + " dB. Ajuste la entrada " + juce::String (p["inGain"], 1) + " dB para trabajar a -20 dB RMS.");
            // la compresion se apoya en el nivel real y en el rango dinamico
            if (an->crestDb > 18.0f) { p["cRatio"] += 1.0f; p["cAtk"] = juce::jmax (1.0f, p["cAtk"] - 2.0f); r.report.add ("Tu voz tiene mucho rango dinamico (" + juce::String (an->crestDb, 0) + " dB pico/RMS): mas ratio y ataque mas rapido."); }
            else if (an->crestDb < 10.0f) { p["cRatio"] = juce::jmax (1.5f, p["cRatio"] - 1.0f); r.report.add ("La voz ya viene controlada: bajo un poco el ratio."); }
            // eses
            if (an->sib > -14.0f) { p["nDess"] += 18.0f + (an->sib + 14.0f) * 2.0f; r.report.add ("Tiene bastantes eses: subo el de-esser."); }
            else if (an->sib < -22.0f) p["nDess"] -= 12.0f;
            // barro
            if (an->mud > 1.5f) { p["nClar"] += 15.0f + an->mud * 3.0f; p["eLow"] -= juce::jmin (3.0f, an->mud); r.report.add ("Se acumula barro en 250-500 Hz: mas CLARITY y menos graves."); }
            // aire y presencia que faltan
            if (an->air < -20.0f) { p["nAir"] += 15.0f; r.report.add ("Le falta aire arriba de 10 kHz: subo AIR."); }
            if (an->pres < -15.0f) { p["nPres"] += 12.0f; r.report.add ("Le falta presencia (2-5 kHz): subo PRESENCE."); }
            if (an->low > 2.0f) { p["eHpf"] += 30.0f; r.report.add ("Graves de mas: subo el corte de graves."); }
            // ruido de fondo
            if (an->noiseDb > -58.0f && an->noiseDb < an->rmsDb - 12.0f) { p["nNoise"] = juce::jmax (p["nNoise"], juce::jlimit (15.0f, 70.0f, (an->noiseDb + 62.0f) * 4.0f)); r.report.add ("Hay ruido de fondo (" + juce::String (an->noiseDb, 0) + " dB): activo la reduccion de ruido."); }
        }
        else
            r.report.add ("Todavia no escuche tu voz: dale play a la pista antes de GENERATE y ajusto niveles, eses y barro a tu grabacion.");
        // referencia: lleva el balance tonal hacia el audio cargado (contra tu voz, o contra una voz tipica si todavia no sono)
        if (an != nullptr && an->ref)
        {
            const bool live = an->valid && an->rmsDb > -60.0f;
            const float low = live ? an->low : -2.0f, pr = live ? an->pres : -6.0f, sb = live ? an->sib : -14.0f, ai = live ? an->air : -22.0f;
            p["eLow"] += juce::jlimit (-4.0f, 4.0f, (an->refLow - low) * 0.5f);
            p["eHigh"] += juce::jlimit (-4.0f, 4.0f, ((an->refSib + an->refAir) - (sb + ai)) * 0.25f);
            p["nPres"] += juce::jlimit (-15.0f, 15.0f, (an->refPres - pr) * 3.0f);
            r.report.add ("Lleve el balance tonal hacia el audio de referencia.");
        }

        p["sAmt"] = juce::jmin (p["sAmt"], 65.0f); p["mMix"] = juce::jmin (p["mMix"], 60.0f);
        clampAll (p);
        r.p = std::move (p);
        r.report.add ("Cadena lista. Podes tocar cualquier perilla: el punto marfil marca lo que eligio el asistente.");
        return r;
    }

    // ---------------------------------------------------------------- analisis de audio
    inline Analysis analyse (const std::vector<float>& buf, int writePos, int filled, double fs)
    {
        Analysis a;
        const int N = (int) buf.size(); if (filled < (int) (fs * 1.5) || N == 0) return a;
        const int len = juce::jmin (filled, N);
        std::vector<float> x ((size_t) len);
        for (int i = 0; i < len; ++i) { int j = writePos - len + i; while (j < 0) j += N; x[(size_t) i] = buf[(size_t) (j % N)]; }
        // cuadros de 46 ms: nivel por cuadro, se usan solo los cuadros con voz
        const int F = 2048; std::vector<float> lv;
        for (int s = 0; s + F <= len; s += F) { double e = 0; for (int k = 0; k < F; ++k) e += (double) x[(size_t) (s + k)] * x[(size_t) (s + k)]; lv.push_back ((float) (10 * std::log10 (e / F + 1e-12))); }
        if (lv.size() < 10) return a;
        auto srt = lv; std::sort (srt.begin(), srt.end());
        a.noiseDb = srt[(size_t) (srt.size() * 0.1)];
        const float gate = juce::jmax (a.noiseDb + 10.0f, srt[(size_t) (srt.size() * 0.4)]);
        double eAll = 0; int used = 0; float pk = 0;
        juce::dsp::FFT fft (11); std::vector<float> w ((size_t) F * 2); std::vector<double> spec ((size_t) F / 2, 0.0);
        for (size_t fi = 0; fi < lv.size(); ++fi)
        {
            if (lv[fi] < gate) continue;
            const int s = (int) fi * F;
            std::fill (w.begin(), w.end(), 0.0f);
            for (int k = 0; k < F; ++k) { const float v = x[(size_t) (s + k)]; pk = juce::jmax (pk, std::abs (v)); eAll += (double) v * v; w[(size_t) k] = v * (0.5f - 0.5f * std::cos (6.2831853f * k / F)); }
            fft.performFrequencyOnlyForwardTransform (w.data());
            for (int k = 0; k < F / 2; ++k) spec[(size_t) k] += (double) w[(size_t) k] * w[(size_t) k];
            ++used;
        }
        if (used < 4) return a;
        a.valid = true; a.seconds = (float) (used * F / fs);
        a.rmsDb = (float) (10 * std::log10 (eAll / (used * F) + 1e-12)); a.peakDb = 20.0f * std::log10 (pk + 1e-9f); a.crestDb = a.peakDb - a.rmsDb;
        const double bin = fs / F;
        auto band = [&] (double lo, double hi) { double e = 0; for (int k = juce::jmax (1, (int) (lo / bin)); k <= juce::jmin (F / 2 - 1, (int) (hi / bin)); ++k) e += spec[(size_t) k]; return e + 1e-18; };
        const double ref = band (500, 2000);
        auto rel = [&] (double lo, double hi) { return (float) (10 * std::log10 (band (lo, hi) / ref)); };
        a.low = rel (80, 250); a.mud = rel (250, 500); a.pres = rel (2000, 5000); a.sib = rel (5000, 10000); a.air = rel (10000, 16000);
        return a;
    }
}
