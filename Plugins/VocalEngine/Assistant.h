#pragma once
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_dsp/juce_dsp.h>
#include "Processor.h"
#include <map>

// =====================================================================================
//  ZF- VOCAL ENGINE: asistente de voz
//   - ESCUCHAR Y ANALIZAR: mide la voz que entra (espectro, afinacion, dinamica, eses,
//     resonancias) y arma un preset a medida para el estilo elegido.
//   - Chat de ajustes: interpreta pedidos en castellano ("mas brillo", "menos reverb"...)
//     y los aplica a la cadena. Funciona por palabras clave (no es una IA conversacional).
// =====================================================================================
namespace veai
{
    using SlotState = VocalEngineProcessor::SlotState;

    // ------------------------------------------------------------------ perfil de la voz
    static constexpr int kBands = 22;   // tercios de octava de 125 Hz a 16 kHz
    inline float bandHz (int b) { return 125.0f * std::pow (2.0f, b / 3.0f); }
    // curva objetivo de una voz mainstream procesada (dB relativos a 1 kHz)
    inline float defaultTargetDb (int b)
    {
        static const float t[kBands] = { -3, -2, 0, 1, 1, 0.5f, 0, 0, 0, 0, -1, -2, -3, -3.5f, -4, -5, -6.5f, -8, -9.5f, -11, -13, -16 };
        return t[juce::jlimit (0, kBands - 1, b)];
    }
    // curva de referencia cargada desde una cancion (si hay, el asistente lleva la voz hacia ella)
    struct Reference { bool on = false; juce::String name; std::array<float, kBands> curve {}; float rmsDb = -100; };
    inline Reference& reference() { static Reference r; return r; }
    inline float targetDb (int b)
    {
        const auto& r = reference();
        return r.on ? r.curve[(size_t) juce::jlimit (0, kBands - 1, b)] : defaultTargetDb (b);
    }
    // mide la curva de frecuencias de un WAV / MP3 (voz sola o tema completo). Solo mide: no guarda ni copia audio.
    inline juce::String loadReference (const juce::File& f)
    {
        juce::AudioFormatManager fm; fm.registerBasicFormats();
        std::unique_ptr<juce::AudioFormatReader> rd (fm.createReaderFor (f));
        if (rd == nullptr) return "No pude abrir " + f.getFileName() + ".";
        const double sr = rd->sampleRate; const int n = (int) std::min<juce::int64> (rd->lengthInSamples, (juce::int64) (sr * 600.0));
        juce::AudioBuffer<float> b ((int) juce::jmax (1u, rd->numChannels), n); rd->read (&b, 0, n, 0, true, true);
        const int N = 4096; juce::dsp::FFT fft (12); std::vector<float> buf ((size_t) N * 2); std::vector<double> acc ((size_t) N / 2, 0.0);
        std::vector<std::pair<float, std::vector<float>>> frames;
        // primero se buscan los cuadros fuertes (la voz / el estribillo), despues se promedian
        std::vector<float> lv; for (int s = 0; s + N < n; s += N / 2) { double e = 0; for (int k = 0; k < N; k += 4) { float m = 0; for (int c = 0; c < b.getNumChannels(); ++c) m += b.getSample (c, s + k); e += m * m; } lv.push_back ((float) (10 * std::log10 (e / (N / 4) + 1e-12))); }
        if (lv.size() < 8) return "El audio es muy corto.";
        auto sorted = lv; std::sort (sorted.begin(), sorted.end()); const float gate = sorted[(size_t) (sorted.size() * 0.35)];
        double rmsAcc = 0; int used = 0; size_t fi = 0;
        for (int s = 0; s + N < n; s += N / 2, ++fi)
        {
            if (lv[fi] < gate) continue;
            std::fill (buf.begin(), buf.end(), 0.0f);
            for (int k = 0; k < N; ++k) { float m = 0; for (int c = 0; c < b.getNumChannels(); ++c) m += b.getSample (c, s + k); m /= (float) b.getNumChannels(); buf[(size_t) k] = m * (0.5f - 0.5f * std::cos (6.2831853f * k / N)); rmsAcc += (double) m * m; }
            fft.performFrequencyOnlyForwardTransform (buf.data());
            for (int k = 0; k < N / 2; ++k) acc[(size_t) k] += (double) buf[(size_t) k] * buf[(size_t) k];
            ++used;
        }
        const double binHz = sr / N;
        auto bandE = [&] (float lo, float hi) { double e = 0; for (int k = juce::jmax (1, (int) (lo / binHz)); k <= juce::jmin (N / 2 - 1, (int) (hi / binHz)); ++k) e += acc[(size_t) k]; return e; };
        const double ref = bandE (1000.0f / 1.122f, 1000.0f * 1.122f) + 1e-20;
        std::array<float, kBands> raw {};
        for (int bb = 0; bb < kBands; ++bb) { const float fc = bandHz (bb); raw[(size_t) bb] = (float) (10.0 * std::log10 (bandE (fc / 1.122f, fc * 1.122f) / ref + 1e-12)); }
        auto& r = reference();
        for (int bb = 0; bb < kBands; ++bb)
        {
            // suavizado de una banda a cada lado y limite razonable
            const float a = raw[(size_t) juce::jmax (0, bb - 1)], c0 = raw[(size_t) bb], d = raw[(size_t) juce::jmin (kBands - 1, bb + 1)];
            float v = juce::jlimit (-24.0f, 8.0f, 0.25f * a + 0.5f * c0 + 0.25f * d);
            // debajo de 250 Hz un tema completo trae el bajo y el bombo: ahi se mezcla con la curva de voz por defecto
            if (bandHz (bb) < 250.0f) v = 0.35f * v + 0.65f * defaultTargetDb (bb);
            r.curve[(size_t) bb] = v;
        }
        r.on = used > 0; r.name = f.getFileNameWithoutExtension(); r.rmsDb = (float) (10 * std::log10 (rmsAcc / juce::jmax (1, used * N) + 1e-12));
        const float body = (r.curve[2] + r.curve[3]) * 0.5f, pres = (r.curve[13] + r.curve[14]) * 0.5f, airv = (r.curve[19] + r.curve[20]) * 0.5f;
        return "Referencia cargada: " + r.name + ". Cuerpo " + juce::String (body - (defaultTargetDb (2) + defaultTargetDb (3)) * 0.5f, 1) + " dB, presencia " + juce::String (pres - (defaultTargetDb (13) + defaultTargetDb (14)) * 0.5f, 1)
               + " dB y aire " + juce::String (airv - (defaultTargetDb (19) + defaultTargetDb (20)) * 0.5f, 1) + " dB frente a una voz estandar. Toca CREAR PRESET PARA MI VOZ y la llevo hacia ese sonido.";
    }

    struct Profile
    {
        bool valid = false;
        double voicedSec = 0, totalSec = 0;
        float lufs = -100, peak = -100, dr = 0, crest = 0, noise = -100;
        float f0med = 0, f0lo = 0, f0hi = 0;
        float bands[kBands] {};                     // dB relativos a la banda de 1 kHz
        float sibFreq = 7000, sibP95 = -60, sibExcess = 0;
        std::vector<std::pair<float, float>> res;   // (frecuencia, exceso dB)
    };

    class Listener
    {
    public:
        explicit Listener (VocalEngineProcessor& p) : proc (p) {}
        bool active = false;
        void start()
        {
            active = true; fs = proc.sampleRate(); lastPos = -1; fill = 0;
            tracker.prepare (fs); tracker.setRange (1);
            spec.assign (N / 2, 0.0); frames = 0; voiced = 0; total = 0; f0s.clear(); frameDb.clear(); sib.clear(); blockE = 0; blockN = 0; blockDb.clear(); peak = 0;
            prof = {};
        }
        void stop() { active = false; finish(); }
        void pull()   // hilo de mensajes, ~20 veces por segundo
        {
            if (! active) return;
            std::vector<float> tmp ((size_t) 32768);
            const int n = proc.readAnalysis (tmp.data(), (int) tmp.size(), lastPos);
            for (int i = 0; i < n; ++i)
            {
                const float x = tmp[(size_t) i];
                peak = juce::jmax (peak, std::abs (x));
                if (tracker.push (x) && tracker.voiced && lastFrameLoud) f0s.push_back (tracker.freq);
                buf[(size_t) fill++] = x;
                blockE += (double) x * x; ++blockN;
                if (blockN >= (int) (fs * 0.4)) { blockDb.push_back ((float) (10.0 * std::log10 (blockE / blockN + 1e-12))); blockE = 0; blockN = 0; }
                if (fill == N) { frame(); std::copy (buf.begin() + N / 2, buf.end(), buf.begin()); fill = N / 2; }
            }
            total += n / fs;
            if (total > 40.0) stop();
        }
        double listened() const { return total; }
        double voicedSeconds() const { return voiced * (N / 2) / fs; }
        Profile prof;
    private:
        static constexpr int order = 12, N = 1 << order;
        void frame()
        {
            double e = 0; for (int i = 0; i < N; ++i) e += (double) buf[(size_t) i] * buf[(size_t) i];
            const float db = (float) (10.0 * std::log10 (e / N + 1e-12));
            frameDb.push_back (db);
            ++frames;
            lastFrameLoud = db > -48.0f;
            if (! lastFrameLoud) return;
            std::vector<float> w ((size_t) N * 2, 0.0f);
            for (int i = 0; i < N; ++i) w[(size_t) i] = buf[(size_t) i] * (0.5f - 0.5f * std::cos (6.2831853f * i / N));
            fft.performFrequencyOnlyForwardTransform (w.data());
            double se = 0, s5 = 0;
            for (int k = 1; k < N / 2; ++k) { const double p = (double) w[(size_t) k] * w[(size_t) k]; spec[(size_t) k] += p; se += p; if (k * fs / N > 5000 && k * fs / N < 10000) s5 += p; }
            sib.push_back ((float) (10.0 * std::log10 (s5 / (se + 1e-12) + 1e-12)));
            ++voiced;
        }
        void finish()
        {
            Profile p;
            p.totalSec = total; p.voicedSec = voicedSeconds();
            if (voiced < 30 || spec.empty()) { prof = p; return; }   // menos de ~1.3 s de voz: no alcanza
            auto pct = [] (std::vector<float> v, float q) { if (v.empty()) return -100.0f; std::sort (v.begin(), v.end()); return v[(size_t) juce::jlimit (0, (int) v.size() - 1, (int) (q * (float) (v.size() - 1)))]; };
            p.lufs = proc.inMeter.integrated.load();
            if (p.lufs < -70.0f) p.lufs = pct (blockDb, 0.7f) + 1.0f;
            p.peak = juce::Decibels::gainToDecibels (peak, -100.0f);
            p.noise = pct (frameDb, 0.05f);
            std::vector<float> loud; for (float d : blockDb) if (d > -50.0f) loud.push_back (d);
            p.dr = pct (loud, 0.95f) - pct (loud, 0.10f);
            p.crest = p.peak - pct (loud, 0.7f);
            p.f0med = f0s.empty() ? 0.0f : pct (f0s, 0.5f); p.f0lo = f0s.empty() ? 0.0f : pct (f0s, 0.1f); p.f0hi = f0s.empty() ? 0.0f : pct (f0s, 0.9f);
            // bandas de tercio de octava relativas a 1 kHz
            const double binHz = fs / N;
            auto bandE = [&] (float lo, float hi) { double s = 0; for (int k = juce::jmax (1, (int) (lo / binHz)); k <= juce::jmin (N / 2 - 1, (int) (hi / binHz)); ++k) s += spec[(size_t) k]; return s; };
            double ref = bandE (1000.0f / 1.122f, 1000.0f * 1.122f) + 1e-20;
            for (int b = 0; b < kBands; ++b) { const float f = bandHz (b); p.bands[b] = (float) (10.0 * std::log10 (bandE (f / 1.122f, f * 1.122f) / ref + 1e-12)); }
            // eses
            int bestK = (int) (7000 / binHz); double bestV = 0;
            for (int k = (int) (5000 / binHz); k < (int) (9500 / binHz); ++k) if (spec[(size_t) k] > bestV) { bestV = spec[(size_t) k]; bestK = k; }
            p.sibFreq = (float) (bestK * binHz);
            p.sibP95 = pct (sib, 0.95f);
            p.sibExcess = p.sibP95 - pct (sib, 0.5f);
            // resonancias: picos angostos (1/12 de octava) por encima del promedio de tercio de octava
            std::vector<std::pair<float, float>> cand;
            for (float f = 180.0f; f < 6000.0f; f *= std::pow (2.0f, 1.0f / 24.0f))
            {
                const double narrow = bandE (f / 1.03f, f * 1.03f) / ((f * 1.03f - f / 1.03f) / binHz + 1);
                const double wide = bandE (f / 1.26f, f * 1.26f) / ((f * 1.26f - f / 1.26f) / binHz + 1);
                const float ex = (float) (10.0 * std::log10 ((narrow + 1e-20) / (wide + 1e-20)));
                if (ex > 4.0f) cand.push_back ({ f, ex });
            }
            // los armonicos de las notas mas cantadas no son resonancias: se descartan
            std::map<int, int> hist; for (float f : f0s) ++hist[juce::roundToInt (12.0f * std::log2 (f / 440.0f))];
            std::vector<std::pair<int, int>> common (hist.begin(), hist.end());
            std::sort (common.begin(), common.end(), [] (auto& a, auto& b) { return a.second > b.second; });
            auto isHarmonic = [&] (float f)
            {
                for (size_t i = 0; i < juce::jmin<size_t> (8, common.size()); ++i)
                {
                    const float f0 = 440.0f * std::pow (2.0f, common[i].first / 12.0f);
                    for (int h = 1; h <= 10; ++h) if (std::abs (f / (f0 * h) - 1.0f) < 0.04f) return true;
                }
                return false;
            };
            cand.erase (std::remove_if (cand.begin(), cand.end(), [&] (auto& c) { return c.second < 5.0f || isHarmonic (c.first); }), cand.end());
            std::sort (cand.begin(), cand.end(), [] (auto& a, auto& b) { return a.second > b.second; });
            for (auto& c : cand)
            {
                bool near = false; for (auto& r : p.res) near |= std::abs (std::log2 (c.first / r.first)) < 0.3f;
                if (! near) p.res.push_back (c);
                if (p.res.size() >= 2) break;
            }
            p.valid = true;
            prof = p;
        }
        VocalEngineProcessor& proc; double fs = 48000; int lastPos = -1;
        ve::PitchTracker tracker; bool lastFrameLoud = false;
        std::array<float, N> buf {}; int fill = 0;
        std::vector<double> spec; int frames = 0, voiced = 0; double total = 0;
        std::vector<float> f0s, frameDb, sib, blockDb; double blockE = 0; int blockN = 0; float peak = 0;
        juce::dsp::FFT fft { order };
    };

    // ------------------------------------------------------------------ edicion de la cadena
    struct ChainEdit
    {
        VocalEngineProcessor& p; std::vector<SlotState> c;
        explicit ChainEdit (VocalEngineProcessor& pr) : p (pr), c (pr.readChain()) {}
        int find (std::initializer_list<int> types) const { for (size_t i = 0; i < c.size(); ++i) for (int t : types) if (c[i].type == t) return (int) i; return -1; }
        int findLast (std::initializer_list<int> types) const { int r = -1; for (size_t i = 0; i < c.size(); ++i) for (int t : types) if (c[i].type == t) r = (int) i; return r; }
        int insertPos() const   // antes del primer efecto de espacio o de la etapa final
        {
            for (size_t i = 0; i < c.size(); ++i) { const int cat = ve::kMods[c[i].type].cat; if (cat == 5 || cat == 6) return (int) i; }
            return (int) c.size();
        }
        int ensure (int type, int pos = -1)
        {
            const int f = find ({ type }); if (f >= 0) { c[(size_t) f].on = true; return f; }
            if ((int) c.size() >= ve::kSlots) return -1;
            if (pos < 0) pos = insertPos();
            if (type == ve::T_FINAL_TONE || type == ve::T_VOCAL_LIMITER) { pos = (int) c.size(); const int l = find ({ ve::T_VOCAL_LIMITER, ve::T_PEAK_CONTROLLER }); if (l >= 0 && type == ve::T_FINAL_TONE) pos = l; }
            c.insert (c.begin() + juce::jlimit (0, (int) c.size(), pos), VocalEngineProcessor::defaultState (type));
            return juce::jlimit (0, (int) c.size() - 1, pos);
        }
        int idxOf (int i, const char* label) const { const auto& d = ve::def (c[(size_t) i].type); for (int k = 0; k < d.n; ++k) if (juce::String (d.p[k].label) == label) return k; return -1; }
        float get (int i, const char* label) const { const int k = idxOf (i, label); return k < 0 ? 0.0f : ve::toReal (ve::def (c[(size_t) i].type).p[k], c[(size_t) i].p[k]); }
        void set (int i, const char* label, float real) { const int k = idxOf (i, label); if (k >= 0) c[(size_t) i].p[k] = ve::toNorm (ve::def (c[(size_t) i].type).p[k], real); }
        float add (int i, const char* label, float delta, float lo, float hi) { const float v = juce::jlimit (lo, hi, get (i, label) + delta); set (i, label, v); return v; }
        void commit() { p.writeChain (c); }
    };

    inline SlotState mod (int type, std::initializer_list<std::pair<const char*, float>> vals)
    {
        auto s = VocalEngineProcessor::defaultState (type);
        const auto& d = ve::def (type);
        for (auto& [lab, v] : vals) for (int k = 0; k < d.n; ++k) if (juce::String (d.p[k].label) == lab) s.p[k] = ve::toNorm (d.p[k], v);
        return s;
    }

    inline const juce::StringArray& styles() { static juce::StringArray s { "RAP", "TRAP", "RNB", "POP", "REGGAETON", "HYPERPOP / JERK / RAGETRAP" }; return s; }

    // ------------------------------------------------------------------ crear preset para la voz analizada
    inline juce::String buildPreset (VocalEngineProcessor& p, const Profile& v, int style)
    {
        if (! v.valid) return "No hubo suficiente voz para analizar. Canta o reproduci la voz al menos 5 segundos y volve a probar.";
        const juce::String st = styles()[juce::jlimit (0, styles().size() - 1, style)];
        const bool urban = st == "TRAP" || st == "RAP" || st == "REGGAETON" || st == "HYPERPOP / JERK / RAGETRAP", soft = st == "RNB", sparkle = st == "POP" || st == "HYPERPOP / JERK / RAGETRAP" || st == "REGGAETON" || st == "TRAP";
        std::vector<SlotState> c;
        juce::StringArray rep;
        // 1) entrada y filtro de graves segun la afinacion de la voz
        const float hp = v.f0lo > 40.0f ? juce::jlimit (60.0f, 160.0f, v.f0lo * 0.7f) : 90.0f;
        const float darkness = (v.bands[18] + v.bands[19]) * 0.5f - (targetDb (18) + targetDb (19)) * 0.5f;   // 8-10 kHz frente al objetivo
        if (soft) c.push_back (mod (ve::T_TUBE_PREAMP, { { "GAIN", 0 }, { "DRIVE", 1.1f }, { "HPF", hp }, { "WARMTH", 3 }, { "AIR", darkness < -3 ? 1.5f : 0.5f } }));
        else if (st == "POP") c.push_back (mod (ve::T_CLEAN_PREAMP, { { "GAIN", 0 }, { "HPF", hp } }));
        else c.push_back (mod (ve::T_ANALOG_PREAMP, { { "GAIN", 0 }, { "TYPE", darkness < -2 ? 2.0f : 0.0f }, { "HPF", hp }, { "DRIVE", 1.0f } }));
        rep.add ("Filtro de graves en " + juce::String (juce::roundToInt (hp)) + " Hz" + (v.f0med > 0 ? " (tu nota media esta en " + juce::String (juce::roundToInt (v.f0med)) + " Hz)" : juce::String()));
        // 2) resonancias puntuales
        if (! v.res.empty())
        {
            const float f1 = v.res[0].first, d1 = juce::jmin (6.0f, v.res[0].second * 0.8f);
            const float f2 = v.res.size() > 1 ? v.res[1].first : 3000.0f, d2 = v.res.size() > 1 ? juce::jmin (6.0f, v.res[1].second * 0.8f) : 0.0f;
            c.push_back (mod (ve::T_SURGICAL_EQ, { { "DEPTH 1", d1 }, { "FREQ 1", f1 }, { "Q 1", 5 }, { "DEPTH 2", d2 }, { "FREQ 2", f2 }, { "Q 2", 5 } }));
            rep.add ("Resonancia en " + juce::String (juce::roundToInt (f1)) + " Hz: corte fino de " + juce::String (d1, 1) + " dB" + (d2 > 0 ? " y otro en " + juce::String (juce::roundToInt (f2)) + " Hz" : juce::String()));
        }
        // 3) dinamica: nivelador si la voz sube y baja mucho, control de picos si tiene picos muy salidos
        if (v.dr > 12.0f) { c.push_back (mod (ve::T_VOCAL_LEVELER, { { "TARGET", -18 }, { "RANGE", juce::jlimit (4.0f, 8.0f, v.dr * 0.4f) }, { "SPEED", 1 } })); rep.add ("Mucho rango dinamico (" + juce::String (v.dr, 1) + " dB): nivelador antes de los compresores"); }
        if (v.crest > 17.0f) { c.push_back (mod (ve::T_FAST_PEAK_COMPRESSOR, { { "THRESH", -12 }, { "RATIO", 8 } })); rep.add ("Picos muy salidos: control de picos rapido"); }
        // 4) compresion en dos etapas segun el estilo
        if (urban) { c.push_back (mod (ve::T_FET_COMPRESSOR, { { "INPUT", 7 }, { "RATIO", 0 }, { "ATTACK", 4 }, { "RELEASE", 6 } })); c.push_back (mod (ve::T_VCA_COMPRESSOR, { { "THRESH", -23 }, { "RATIO", 3.5f }, { "ATTACK", 5 }, { "RELEASE", 130 }, { "AUTO", 1 }, { "KNEE", 8 } })); rep.add ("Compresion: FET para los picos + VCA para dejarla pareja"); }
        else if (soft) { c.push_back (mod (ve::T_OPTO_COMPRESSOR, { { "PEAK RED", 46 } })); c.push_back (mod (ve::T_VINTAGE_BUS_COMPRESSOR, { { "THRESH", -16 }, { "RATIO", 1 }, { "ATTACK", 4 }, { "RELEASE", 4 } })); rep.add ("Compresion: optico suave + bus comp para pegarla"); }
        else { c.push_back (mod (ve::T_OPTO_COMPRESSOR, { { "PEAK RED", 50 } })); c.push_back (mod (ve::T_VCA_COMPRESSOR, { { "THRESH", -22 }, { "RATIO", 3 }, { "ATTACK", 6 }, { "RELEASE", 150 }, { "AUTO", 1 }, { "KNEE", 9 } })); rep.add ("Compresion: optico + VCA suave, sonido pop moderno"); }
        // 5) EQ tonal hacia la curva objetivo
        auto excess = [&] (int b0, int b1) { float m = -99; int at = b0; for (int b = b0; b <= b1; ++b) { const float e = v.bands[b] - targetDb (b); if (e > m) { m = e; at = b; } } return std::make_pair (m, at); };
        auto avgDelta = [&] (int b0, int b1) { float s = 0; for (int b = b0; b <= b1; ++b) s += targetDb (b) - v.bands[b]; return s / (float) (b1 - b0 + 1); };
        const auto mud = excess (2, 6);                       // 200-500 Hz
        // voces agudas o con filtro alto: no se suman graves (solo se recortan si sobran)
        const float lf = juce::jlimit (-4.0f, (v.f0med > 0 && v.f0med < 170.0f && hp < 110.0f) ? 2.0f : 0.0f, avgDelta (0, 1) * 0.6f);
        const float lmf = mud.first > 1.5f ? -juce::jmin (5.0f, mud.first * 0.7f) : 0.0f;
        const float pres = juce::jlimit (-3.0f, 4.0f, avgDelta (13, 15) * 0.6f);   // 2.5-4 kHz
        const float airDb = juce::jlimit (0.0f, 5.0f, avgDelta (19, 20) * 0.6f + (sparkle ? 1.0f : 0.0f));
        c.push_back (mod (ve::T_4_BAND_PARAMETRIC_EQ, { { "HF", airDb }, { "HF FREQ", 11000 }, { "HMF", pres }, { "HMF FREQ", 3200 }, { "LMF", lmf }, { "LMF FREQ", bandHz (mud.second) }, { "LF", lf }, { "LF FREQ", 120 } }));
        rep.add ("EQ: graves " + juce::String (lf, 1) + " dB, barro " + juce::String (lmf, 1) + " dB en " + juce::String (juce::roundToInt (bandHz (mud.second))) + " Hz, presencia " + juce::String (pres, 1) + " dB, aire " + juce::String (airDb, 1) + " dB");
        const auto harsh = excess (12, 15);                   // 2-4 kHz
        if (harsh.first > 2.5f) { c.push_back (mod (ve::T_DYNAMIC_EQ, { { "RANGE", -juce::jmin (6.0f, harsh.first) }, { "FREQ", bandHz (harsh.second) }, { "THRESH", -32 }, { "Q", 2 } })); rep.add ("Zona aspera en " + juce::String (juce::roundToInt (bandHz (harsh.second))) + " Hz: EQ dinamico que solo baja cuando molesta"); }
        // 6) color sutil y brillo
        if (soft) c.push_back (mod (ve::T_TAPE_SATURATION, { { "AMOUNT", 1.2f }, { "SPEED", 1 }, { "WOW", 2 }, { "FLUTTER", 2 } }));
        else if (! urban) c.push_back (mod (ve::T_TUBE_SATURATION, { { "DRIVE", 1.0f }, { "BIAS", 3 }, { "MIX", 30 } }));
        if (darkness < -3.0f || sparkle) { c.push_back (mod (ve::T_AIR_GENERATOR, { { "AIR", sparkle ? 4.5f : 3.5f }, { "FREQ", 12000 }, { "SHINE", 1 }, { "SMOOTH", 5 } })); rep.add ("Voz con poco aire: generador de aire suave"); }
        // 7) eses segun lo medido
        const float dsRange = juce::jlimit (5.0f, 10.0f, 5.0f + v.sibExcess * 0.5f);
        c.push_back (mod (ve::T_DE_ESSER, { { "THRESH", juce::jlimit (-40.0f, -18.0f, -27.0f - v.sibExcess * 0.4f) }, { "RANGE", dsRange }, { "FREQ", juce::jlimit (4500.0f, 9500.0f, v.sibFreq * 0.9f) } }));
        rep.add ("De-esser en " + juce::String (juce::roundToInt (v.sibFreq * 0.9f)) + " Hz con hasta " + juce::String (dsRange, 1) + " dB");
        // 8) pegado y espacio por estilo
        if (st == "HYPERPOP / JERK / RAGETRAP" || st == "RNB") c.push_back (mod (ve::T_VOCAL_DOUBLER, { { "AMOUNT", 20 }, { "DETUNE", 9 }, { "DELAY", 18 }, { "VOICES", 1 } }));
        // 9) etapa final de mix + master: cuerpo, presencia y aire, pareja, densa y a volumen de tema terminado
        c.push_back (mod (ve::T_FINAL_TONE, { { "TILT", 0.4f }, { "LOW", 1.5f }, { "HIGH", sparkle ? 2.0f : 1.5f }, { "AIR", 4.5f }, { "WARMTH", 3 } }));
        c.push_back (mod (ve::T_MULTIBAND_COMPRESSOR, { { "THRESH", -26 }, { "RATIO", 3.0f }, { "LOW TRIM", 0.5f }, { "HIGH TRIM", sparkle ? 1.2f : 1.0f } }));
        c.push_back (mod (ve::T_PARALLEL_COMPRESSOR, { { "THRESH", -36 }, { "BLEND", 24 }, { "DRIVE", 0.4f }, { "TONE", 1 } }));
        c.push_back (mod (ve::T_VOCAL_LIMITER, { { "GAIN", 7 }, { "CEILING", -1 }, { "RELEASE", 120 } }));
        rep.add ("Etapa final de mix y master: tono final (cuerpo, presencia, aire), multibanda, paralela y limitador a volumen de tema terminado");
        p.undo.beginNewTransaction();
        p.writeChain (c);
        p.setParam ("input", juce::jlimit (-24.0f, 24.0f, -18.0f - v.lufs));
        p.setParam ("output", 0.0f); p.setParam ("mix", 100.0f); p.setParam ("fx_pon", 0.0f); p.setParam ("fx_form", 0.0f); p.setParam ("fx_bon", 0.0f);
        struct Sp { int rtype; float rsize, rmix; bool dly; int dtype, dtime; float dmix; float width; };
        const Sp sp = st == "TRAP" ? Sp { 1, 50, 11, true, 2, 5, 12, 110 } : st == "RAP" ? Sp { 2, 30, 8, false, 0, 2, 0, 100 } : st == "REGGAETON" ? Sp { 0, 40, 11, true, 1, 3, 10, 110 }
                    : st == "RNB" ? Sp { 0, 60, 13, true, 2, 5, 11, 120 } : st == "HYPERPOP / JERK / RAGETRAP" ? Sp { 5, 55, 11, true, 1, 2, 11, 125 } : Sp { 1, 50, 12, true, 2, 5, 11, 115 };
        p.setParam ("fx_ron", 1); p.setParam ("fx_rtype", (float) sp.rtype); p.setParam ("fx_rsize", sp.rsize); p.setParam ("fx_rmix", sp.rmix); p.setParam ("fx_rpre", 25); p.setParam ("fx_rdamp", soft ? 6.0f : 4.0f);
        p.setParam ("fx_don", sp.dly ? 1.0f : 0.0f); p.setParam ("fx_dtype", (float) sp.dtype); p.setParam ("fx_dtime", (float) sp.dtime); p.setParam ("fx_dmix", sp.dmix); p.setParam ("fx_dfb", 28);
        p.setParam ("fx_width", sp.width);
        p.currentName = "Mi voz - " + st.substring (0, 1) + st.substring (1).toLowerCase();
        p.currentGenre = "MI VOZ";
        p.syncTypeRef();
        juce::String out;
        out << "Listo: arme \"" << p.currentName << "\" para tu voz.\n";
        out << "Entrada medida: " << juce::String (v.lufs, 1) << " LUFS, pico " << juce::String (v.peak, 1) << " dBFS -> ganancia de entrada " << juce::String (-18.0f - v.lufs, 1) << " dB.\n";
        for (auto& r : rep) out << "- " << r << "\n";
        out << "Guardalo con el boton de guardar si te gusta, o pedime cambios abajo.";
        return out;
    }

    // ------------------------------------------------------------------ chat de ajustes
    inline juce::String normalize (juce::String s)
    {
        s = s.toLowerCase();
        const char* from[] = { "\xc3\xa1", "\xc3\xa9", "\xc3\xad", "\xc3\xb3", "\xc3\xba", "\xc3\xb1", "\xc3\xbc" };
        const char* to[] = { "a", "e", "i", "o", "u", "n", "u" };
        for (int i = 0; i < 7; ++i) s = s.replace (juce::String (juce::CharPointer_UTF8 (from[i])), to[i]);
        return s;
    }

    inline juce::String applyCommand (VocalEngineProcessor& p, const juce::String& raw)
    {
        const juce::String s = " " + normalize (raw) + " ";
        auto has = [&] (std::initializer_list<const char*> ws) { for (auto* w : ws) if (s.contains (w)) return true; return false; };
        if (has ({ "deshac", "undo", "volve atras", "volver atras" })) { p.undo.undo(); p.syncTypeRef(); return "Deshice el ultimo cambio."; }
        if (has ({ "volver al preset", "reset", "como estaba" })) { const int i = p.findPreset (p.currentName); if (i >= 0) { p.loadPreset (i); return "Volvi al preset original."; } return "Este preset no es de fabrica; usa deshacer."; }
        float k = 1.0f;
        if (has ({ "un poco", "poquito", "apenas", "un toque", "levemente", "sutil" })) k = 0.5f;
        if (has ({ "mucho", "bastante", " re ", "muchisimo", "demasiado" })) k = 2.0f;
        int dir = 0;
        if (has ({ " mas ", "subi", "sube", "subir", "agrega", "aumenta", "pone", "poner", "quiero", "+", "falta", "le falta" })) dir = 1;
        if (has ({ " menos ", "baja", "bajar", "saca", "sacar", "quita", "quitar", "reduci", "reduce", " sin ", "elimina", "-", "sobra", "le sobra" })) dir = -1;
        // adjetivos que ya implican la direccion
        if (has ({ "oscura", "opaca", "apagada", "sin brillo" })) { dir = 1; }
        ChainEdit e (p);
        juce::StringArray done;
        auto pct = [] (float v) { return juce::String (juce::roundToInt (v)); };

        if (has ({ "brill", "agud", "aire", "oscura", "opaca", "apagada", "chispa" }) && ! has ({ "eses", "sibil" }))
        {
            if (dir == 0) dir = 1;
            const int ft = e.ensure (ve::T_FINAL_TONE);
            if (ft >= 0) { const float h = e.add (ft, "HIGH", 1.5f * k * dir, -6, 6); const float a = e.add (ft, "AIR", 1.5f * k * dir, 0, 10); done.add ((dir > 0 ? "Subi" : "Baje") + juce::String (" el brillo: agudos ") + juce::String (h, 1) + " dB y aire " + juce::String (a, 1) + " en FINAL TONE"); }
        }
        if (has ({ "grave", "cuerpo", "peso", "gorda", "flaca", "finita", "delgada" }))
        {
            if (has ({ "flaca", "finita", "delgada" })) dir = 1;
            if (dir == 0) dir = 1;
            const int ft = e.ensure (ve::T_FINAL_TONE);
            if (ft >= 0) { const float l = e.add (ft, "LOW", 1.5f * k * dir, -6, 6); done.add ((dir > 0 ? "Sume" : "Saque") + juce::String (" cuerpo: graves ") + juce::String (l, 1) + " dB"); }
        }
        if (has ({ "barro", "embarr", "turbi", "bola", "caja", "boxy" }))
        {
            const int q = e.ensure (ve::T_4_BAND_PARAMETRIC_EQ, juce::jmax (0, e.find ({ ve::T_FET_COMPRESSOR, ve::T_VCA_COMPRESSOR, ve::T_OPTO_COMPRESSOR, ve::T_VINTAGE_BUS_COMPRESSOR }) + 1));
            if (q >= 0) { if (e.get (q, "LMF FREQ") > 600) e.set (q, "LMF FREQ", 320); const float g = e.add (q, "LMF", (dir > 0 && ! has ({ "barro", "embarr" }) ? 1.5f : -1.5f) * k, -12, 12); done.add ("Medios graves (" + pct (e.get (q, "LMF FREQ")) + " Hz) en " + juce::String (g, 1) + " dB"); }
        }
        if (has ({ "nasal", "nariz", "telefon" }))
        {
            const int q = e.ensure (ve::T_SURGICAL_EQ, juce::jmax (0, e.find ({ ve::T_4_BAND_PARAMETRIC_EQ })));
            if (q >= 0) { e.set (q, "FREQ 2", 1000); e.set (q, "Q 2", 2.5f); const float d = e.add (q, "DEPTH 2", 2.0f * k * (dir < 0 ? -1.0f : 1.0f), 0, 12); done.add ("Corte en 1 kHz (nasal): " + juce::String (d, 1) + " dB"); }
        }
        if (has ({ "asper", "dura", "chill", "metal", "estridente", "pincha", "harsh" }))
        {
            const int q = e.ensure (ve::T_DYNAMIC_EQ);
            if (q >= 0) { e.set (q, "FREQ", 3200); const float r = e.add (q, "RANGE", -2.0f * k * (dir < 0 ? -1.0f : 1.0f), -12, 0); done.add ("EQ dinamico en 3.2 kHz para la aspereza: hasta " + juce::String (r, 1) + " dB"); }
        }
        if (has ({ "eses", " ese ", "sibil", "silb", "las s " }))
        {
            const int q = e.ensure (ve::T_DE_ESSER);
            if (q >= 0) { const float sign = dir > 0 ? 1.0f : -1.0f;   // "mas eses" = de-esser mas suave
                          const float t = e.add (q, "THRESH", 3.0f * k * sign, -50, 0); const float r = e.add (q, "RANGE", -2.0f * k * sign, 0, 24);
                          done.add (juce::String (sign < 0 ? "De-esser mas fuerte" : "De-esser mas suave") + ": umbral " + juce::String (t, 1) + " dB, rango " + juce::String (r, 1) + " dB"); }
        }
        if (has ({ "compr", "aplast", "control", "parej", "pegad", "dinamic", "natural", "respir", "punch" }))
        {
            float sign = dir >= 0 ? 1.0f : -1.0f;
            if (has ({ "dinamic", "natural", "respir", "aplastada" }) && dir >= 0) sign = -1.0f;
            int touched = 0;
            for (size_t i = 0; i < e.c.size(); ++i)
            {
                const int t = e.c[i].type;
                if (t == ve::T_VCA_COMPRESSOR) { e.add ((int) i, "THRESH", -2.0f * k * sign, -40, 0); ++touched; }
                else if (t == ve::T_OPTO_COMPRESSOR) { e.add ((int) i, "PEAK RED", 7.0f * k * sign, 0, 90); ++touched; }
                else if (t == ve::T_FET_COMPRESSOR) { e.add ((int) i, "INPUT", 3.0f * k * sign, 0, 30); ++touched; }
                else if (t == ve::T_VINTAGE_BUS_COMPRESSOR || t == ve::T_MULTIBAND_COMPRESSOR) { e.add ((int) i, "THRESH", -2.0f * k * sign, -40, 0); ++touched; }
                else if (t == ve::T_VOCAL_LEVELER) { e.add ((int) i, "RANGE", 1.5f * k * sign, 0, 12); ++touched; }
            }
            if (touched == 0 && sign > 0) { const int q = e.ensure (ve::T_VCA_COMPRESSOR); if (q >= 0) { e.set (q, "THRESH", -24); e.set (q, "RATIO", 3.5f); ++touched; } }
            done.add (juce::String (sign > 0 ? "Mas" : "Menos") + " compresion en " + juce::String (touched) + " modulo" + (touched == 1 ? "" : "s"));
        }
        if (has ({ "satur", "calid", "color", "sucia", "distors", "rompe", "rota", "limpia", "crunch" }))
        {
            float sign = dir >= 0 ? 1.0f : -1.0f;
            if (has ({ "distors", "rompe", "rota", "limpia" })) sign = has ({ "limpia" }) && dir < 0 ? 1.0f : -1.0f;
            int touched = 0;
            for (size_t i = 0; i < e.c.size(); ++i)
            {
                const int t = e.c[i].type;
                if (t == ve::T_ANALOG_SATURATION || t == ve::T_TUBE_SATURATION || t == ve::T_TRANSFORMER_SATURATION || t == ve::T_ANALOG_PREAMP || t == ve::T_TUBE_PREAMP || t == ve::T_VINTAGE_CONSOLE_PREAMP || t == ve::T_PARALLEL_COMPRESSOR)
                { e.add ((int) i, "DRIVE", 0.8f * k * sign, 0, 10); ++touched; }
                else if (t == ve::T_TAPE_SATURATION || t == ve::T_HARMONIC_GENERATOR) { e.add ((int) i, "AMOUNT", 0.8f * k * sign, 0, 10); ++touched; }
                else if (t == ve::T_TRANSFORMER_COLOR) { e.add ((int) i, "COLOR", 0.8f * k * sign, 0, 10); ++touched; }
                else if (t == ve::T_SOFT_CLIPPER || t == ve::T_HARD_CLIPPER) { if (sign < 0) e.c[i].on = false; ++touched; }
            }
            if (sign > 0 && touched == 0) { const int q = e.ensure (ve::T_TUBE_SATURATION); if (q >= 0) { e.set (q, "DRIVE", 1.2f); e.set (q, "MIX", 35); ++touched; } }
            done.add (juce::String (sign > 0 ? "Mas" : "Menos") + " saturacion en " + juce::String (touched) + " modulo" + (touched == 1 ? "" : "s"));
        }
        if (has ({ "volumen", "mas fuerte", "mas baja", "mas bajo", "nivel" }))
        {
            const float o = juce::jlimit (-24.0f, 6.0f, p.apvts.getRawParameterValue ("output")->load() + 1.5f * k * (dir < 0 ? -1.0f : 1.0f));
            p.setParam ("output", o); done.add ("Salida en " + juce::String (o, 1) + " dB");
        }
        bool fxDone = false;
        if (has ({ "reverb", "espacio", "sala", "lejos", "hall", "plate", "ambiente", "profund" }))
        {
            const float r = juce::jlimit (0.0f, 60.0f, p.apvts.getRawParameterValue ("fx_rmix")->load() + 4.0f * k * (dir < 0 ? -1.0f : 1.0f));
            p.setParam ("fx_ron", r > 0.5f ? 1.0f : 0.0f); p.setParam ("fx_rmix", r);
            if (dir < 0) for (size_t i = 0; i < e.c.size(); ++i) if (ve::kMods[e.c[i].type].cat == 5 && e.idxOf ((int) i, "MIX") >= 0 && e.c[i].type != ve::T_STEREO_WIDTH) e.add ((int) i, "MIX", -4.0f * k, 0, 100);
            done.add ("Reverb de abajo en " + pct (r) + "%" + (dir < 0 ? " y bajé los espacios del rack" : "")); fxDone = true;
        }
        if (has ({ "delay", "eco", "repetic" }))
        {
            const float d = juce::jlimit (0.0f, 60.0f, p.apvts.getRawParameterValue ("fx_dmix")->load() + 4.0f * k * (dir < 0 ? -1.0f : 1.0f));
            p.setParam ("fx_don", d > 0.5f ? 1.0f : 0.0f); p.setParam ("fx_dmix", d); done.add ("Delay de abajo en " + pct (d) + "%"); fxDone = true;
        }
        if (has ({ " seca", "cerca", "adelante", "al frente", "en la cara" }) && ! fxDone)
        {
            p.setParam ("fx_rmix", juce::jmax (0.0f, p.apvts.getRawParameterValue ("fx_rmix")->load() - 5.0f * k));
            p.setParam ("fx_dmix", juce::jmax (0.0f, p.apvts.getRawParameterValue ("fx_dmix")->load() - 5.0f * k));
            for (size_t i = 0; i < e.c.size(); ++i) if (ve::kMods[e.c[i].type].cat == 5 && e.idxOf ((int) i, "MIX") >= 0 && e.c[i].type != ve::T_STEREO_WIDTH) e.add ((int) i, "MIX", -5.0f * k, 0, 100);
            done.add ("Voz mas seca y adelante: menos reverb y delay");
        }
        if (has ({ "ancho", "estereo", "abiert", "amplia" }))
        {
            const float w = juce::jlimit (0.0f, 200.0f, p.apvts.getRawParameterValue ("fx_width")->load() + 15.0f * k * (dir < 0 ? -1.0f : 1.0f));
            p.setParam ("fx_width", w); done.add ("Ancho estereo en " + pct (w) + "%");
        }
        if (has ({ "dobl", "doble", "dobles" }))
        {
            const float a = juce::jlimit (0.0f, 100.0f, p.apvts.getRawParameterValue ("fx_bamt")->load() + 15.0f * k * (dir < 0 ? -1.0f : 1.0f));
            p.setParam ("fx_bon", dir < 0 && a < 1 ? 0.0f : 1.0f); p.setParam ("fx_bamt", a); done.add ("Doblador en " + pct (a) + "%");
        }
        if (has ({ "autotune", "afin", "tune", "pitch" }))
        {
            const bool on = dir >= 0 && ! has ({ " sin ", "apaga", "saca" });
            p.setParam ("fx_pon", on ? 1.0f : 0.0f);
            if (on) p.setParam ("fx_pamt", juce::jlimit (0.0f, 100.0f, p.apvts.getRawParameterValue ("fx_pamt")->load() + (has ({ "duro", "robot", "mucho" }) ? 30.0f : 0.0f)));
            done.add (on ? "Afinacion encendida (tonalidad y escala en el boton de PITCH)" : "Afinacion apagada");
        }
        if (done.isEmpty())
            return "No entendi el pedido. Proba con: \"mas brillo\", \"menos reverb\", \"mas comprimida\", \"saca las eses\", \"menos barro\", \"mas cuerpo\", \"mas seca\", \"menos saturacion\", \"mas delay\", \"mas ancho\" o \"deshacer\". Podes sumar \"un poco\" o \"mucho\".";
        p.undo.beginNewTransaction();
        e.commit();
        p.syncTypeRef();
        return done.joinIntoString (". ") + ".";
    }
}
