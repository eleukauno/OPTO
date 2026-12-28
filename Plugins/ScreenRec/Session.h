#pragma once
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_events/juce_events.h>
#include "Win32.h"

// =====================================================================================
//  ZF SCREEN RECORDER — sesion de grabacion compartida por todas las instancias del plugin
//
//  Cada instancia del plugin es un "tap" en un canal de la mixer de FL:
//    BEAT  -> en el Master: graba el beat completo una sola vez
//    MIC   -> en el canal del microfono, despues de su cadena de efectos
//    AUX   -> cualquier otro canal (opcional)
//  El video lo graba ffmpeg en un proceso aparte (ZF Capture Engine).
//  Al parar, todo se alinea con la hora real de cada bloque y se arma la mezcla
//  sin sumar nunca dos veces la misma senal.
// =====================================================================================
namespace zfr
{
    enum Role { roleBeat = 0, roleMic, roleAux1, roleAux2, numRoles };
    inline juce::String roleName (int r) { static const char* n[] = { "BEAT (MASTER)", "MIC (VOICE)", "AUX 1", "AUX 2" }; return n[juce::jlimit (0, 3, r)]; }
    inline juce::String roleFile (int r) { static const char* n[] = { "Beat", "Voice", "Aux1", "Aux2" }; return n[juce::jlimit (0, 3, r)]; }
    inline double wallNow() { return juce::Time::getMillisecondCounterHiRes() * 0.001; }

    // ------------------------------------------------------------------ ajustes (compartidos, se guardan en disco)
    struct Settings
    {
        int capture = 2;          // 0 pantalla completa, 1 ventana de FL Studio, 2 area personalizada
        int monitor = 0;          // pantalla para captura completa
        int api = 0;              // 0 Desktop Duplication (rapida), 1 GDI (compatible)
        int resolution = 1;       // 720p 1080p 1440p 4K
        int fps = 3;              // 24 30 50 60 120
        int format = 0;           // MP4 MOV MKV
        int codec = 0;            // H.264 H.265
        int encoder = 0;          // CPU, NVIDIA, AMD, Intel
        int quality = 2;          // baja media alta custom
        int customMbps = 40;
        int aspect = 0;           // 16:9 9:16 1:1
        int audioMode = 0;        // 0 mezcla + pistas separadas, 1 solo mezcla
        juce::String nameTemplate { "{project}_{date}_{time}" };
        juce::String folder;
        bool expReels = false, expSquare = false, expYoutube = false;
        float cropX = 0.5f;
        juce::Rectangle<int> region { 0, 0, 1920, 1080 };
        juce::String ffmpegPath;

        static int fpsValue (int i) { static const int v[] = { 24, 30, 50, 60, 120 }; return v[juce::jlimit (0, 4, i)]; }
        static int shortSide (int i) { static const int v[] = { 720, 1080, 1440, 2160 }; return v[juce::jlimit (0, 3, i)]; }
        static double aspectValue (int a) { return a == 0 ? 16.0 / 9.0 : a == 1 ? 9.0 / 16.0 : 1.0; }
        int mbps() const { static const int v[] = { 8, 16, 40 }; return quality < 3 ? v[juce::jlimit (0, 2, quality)] : juce::jlimit (2, 200, customMbps); }
        juce::Point<int> outSize() const
        {
            const int s = shortSide (resolution);
            const int l = (s * 16 / 9 + 1) & ~1;
            return aspect == 0 ? juce::Point<int> (l, s) : aspect == 1 ? juce::Point<int> (s, l) : juce::Point<int> (s, s);
        }
        juce::String ext() const { static const char* e[] = { "mp4", "mov", "mkv" }; return e[juce::jlimit (0, 2, format)]; }

        juce::var toVar() const
        {
            auto* o = new juce::DynamicObject();
            o->setProperty ("capture", capture); o->setProperty ("monitor", monitor); o->setProperty ("api", api); o->setProperty ("resolution", resolution);
            o->setProperty ("fps", fps); o->setProperty ("format", format); o->setProperty ("codec", codec); o->setProperty ("encoder", encoder);
            o->setProperty ("quality", quality); o->setProperty ("customMbps", customMbps); o->setProperty ("aspect", aspect); o->setProperty ("audioMode", audioMode);
            o->setProperty ("nameTemplate", nameTemplate); o->setProperty ("folder", folder); o->setProperty ("expReels", expReels); o->setProperty ("expSquare", expSquare);
            o->setProperty ("expYoutube", expYoutube); o->setProperty ("cropX", cropX); o->setProperty ("ffmpegPath", ffmpegPath);
            o->setProperty ("rx", region.getX()); o->setProperty ("ry", region.getY()); o->setProperty ("rw", region.getWidth()); o->setProperty ("rh", region.getHeight());
            return juce::var (o);
        }
        void fromVar (const juce::var& v)
        {
            if (! v.isObject()) return;
            auto gi = [&] (const char* k, int d) { return v.hasProperty (k) ? (int) v[k] : d; };
            capture = gi ("capture", capture); monitor = gi ("monitor", monitor); api = gi ("api", api); resolution = gi ("resolution", resolution);
            fps = gi ("fps", fps); format = gi ("format", format); codec = gi ("codec", codec); encoder = gi ("encoder", encoder);
            quality = gi ("quality", quality); customMbps = gi ("customMbps", customMbps); aspect = gi ("aspect", aspect); audioMode = gi ("audioMode", audioMode);
            if (v.hasProperty ("nameTemplate")) nameTemplate = v["nameTemplate"].toString();
            if (v.hasProperty ("folder")) folder = v["folder"].toString();
            if (v.hasProperty ("ffmpegPath")) ffmpegPath = v["ffmpegPath"].toString();
            expReels = (bool) v.getProperty ("expReels", expReels); expSquare = (bool) v.getProperty ("expSquare", expSquare); expYoutube = (bool) v.getProperty ("expYoutube", expYoutube);
            cropX = (float) (double) v.getProperty ("cropX", cropX);
            region = { gi ("rx", region.getX()), gi ("ry", region.getY()), juce::jmax (64, gi ("rw", region.getWidth())), juce::jmax (64, gi ("rh", region.getHeight())) };
        }
    };

    // ------------------------------------------------------------------ medicion de loudness (BS.1770, ponderacion K)
    struct Loudness
    {
        struct BQ { double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1[2] {}, z2[2] {};
                    float run (float x, int c) { const double y = b0 * x + z1[c]; z1[c] = b1 * x - a1 * y + z2[c]; z2[c] = b2 * x - a2 * y; return (float) y; } };
        BQ shelf, hp;
        double fs = 48000;
        double acc = 0; int accN = 0, blockLen = 4800;
        std::array<float, 40> blocks {};   // energia por bloques de 100 ms
        int bpos = 0;
        std::atomic<float> momentary { -70 }, shortTerm { -70 };
        // integrado (con compuerta): histograma de bloques de 400 ms durante la grabacion
        std::array<std::atomic<juce::uint32>, 800> hist;   // -70 .. +10 LUFS en pasos de 0.1
        std::atomic<bool> integrating { false };

        Loudness() { for (auto& h : hist) h = 0; }
        void prepare (double sampleRate)
        {
            fs = sampleRate; blockLen = juce::jmax (64, (int) (fs * 0.1));
            const double pi = juce::MathConstants<double>::pi;
            { const double f0 = 1681.974450955533, G = 3.999843853973347, Q = 0.7071752369554196;
              const double A = std::pow (10.0, G / 40.0), w0 = 2 * pi * f0 / fs, al = std::sin (w0) / (2 * Q), c = std::cos (w0), sA = std::sqrt (A);
              const double a0 = (A + 1) - (A - 1) * c + 2 * sA * al;
              shelf.b0 = A * ((A + 1) + (A - 1) * c + 2 * sA * al) / a0; shelf.b1 = -2 * A * ((A - 1) + (A + 1) * c) / a0; shelf.b2 = A * ((A + 1) + (A - 1) * c - 2 * sA * al) / a0;
              shelf.a1 = 2 * ((A - 1) - (A + 1) * c) / a0; shelf.a2 = ((A + 1) - (A - 1) * c - 2 * sA * al) / a0; }
            { const double f0 = 38.13547087602444, Q = 0.5003270373238773;
              const double w0 = 2 * pi * f0 / fs, al = std::sin (w0) / (2 * Q), c = std::cos (w0), a0 = 1 + al;
              hp.b0 = (1 + c) / 2 / a0; hp.b1 = -(1 + c) / a0; hp.b2 = (1 + c) / 2 / a0; hp.a1 = -2 * c / a0; hp.a2 = (1 - al) / a0; }
        }
        static float lufsOf (double ms) { return ms <= 1e-12 ? -70.0f : (float) (-0.691 + 10.0 * std::log10 (ms)); }
        void process (const float* const* ch, int nch, int n)
        {
            for (int i = 0; i < n; ++i)
            {
                double e = 0;
                for (int c = 0; c < juce::jmin (2, nch); ++c) { const float y = hp.run (shelf.run (ch[c][i], c), c); e += (double) y * y; }
                if (nch == 1) e *= 2.0;
                acc += e;
                if (++accN >= blockLen)
                {
                    blocks[(size_t) bpos] = (float) (acc / accN); bpos = (bpos + 1) % (int) blocks.size(); acc = 0; accN = 0;
                    double m = 0; for (int k = 1; k <= 4; ++k) m += blocks[(size_t) ((bpos - k + 40) % 40)];
                    double st = 0; for (int k = 1; k <= 30; ++k) st += blocks[(size_t) ((bpos - k + 40) % 40)];
                    momentary = lufsOf (m / 4); shortTerm = lufsOf (st / 30);
                    if (integrating.load())
                    {
                        const float l = momentary.load();
                        if (l > -70.0f) { const int b = juce::jlimit (0, 799, (int) ((l + 70.0f) * 10.0f)); hist[(size_t) b].fetch_add (1); }
                    }
                }
            }
        }
        void resetIntegrated() { for (auto& h : hist) h = 0; }
        float integrated() const
        {
            double sum = 0; juce::uint64 cnt = 0;
            for (int b = 0; b < 800; ++b) { const auto c = hist[(size_t) b].load(); if (! c) continue; sum += c * std::pow (10.0, ((b * 0.1 - 70.0) + 0.691) / 10.0); cnt += c; }
            if (cnt == 0) return -70.0f;
            const double rel = lufsOf (sum / (double) cnt) - 10.0;
            sum = 0; cnt = 0;
            for (int b = 0; b < 800; ++b) { const auto c = hist[(size_t) b].load(); if (! c || b * 0.1 - 70.0 < rel) continue; sum += c * std::pow (10.0, ((b * 0.1 - 70.0) + 0.691) / 10.0); cnt += c; }
            return cnt ? lufsOf (sum / (double) cnt) : -70.0f;
        }
    };

    // ------------------------------------------------------------------ un tap (una instancia del plugin)
    struct Tap
    {
        std::atomic<int> role { roleBeat };
        std::atomic<bool> capture { true }, toMaster { true };
        std::atomic<float> gain { 1.0f }, peakL { 0 }, peakR { 0 }, rms { 0 };
        std::atomic<double> bpm { 0 };
        double sampleRate = 48000;
        Loudness loud;

        // grabacion
        juce::SpinLock lock;
        juce::AudioFormatWriter::ThreadedWriter* writer = nullptr;
        double t0 = 0; bool started = false;
        juce::AudioBuffer<float> scratch { 2, 8192 };

        // envolvente para detectar senales duplicadas entre taps
        std::array<float, 256> env {}; std::atomic<int> envPos { 0 }; double envAcc = 0; int envN = 0;

        // analisis para la interfaz (mono)
        juce::AbstractFifo fifo { 1 << 15 };
        std::vector<float> fifoBuf = std::vector<float> (1 << 15, 0.0f);
        std::atomic<bool> wantAnalysis { false };

        void prepare (double sr, int block)
        {
            sampleRate = sr; loud.prepare (sr);
            scratch.setSize (2, juce::jmax (8192, block), false, true, false);
        }

        void process (const float* const* ch, int nch, int n)
        {
            if (n <= 0 || nch <= 0) return;
            const float* L = ch[0]; const float* R = nch > 1 ? ch[1] : ch[0];
            // medidores
            float pl = 0, pr = 0; double sq = 0;
            for (int i = 0; i < n; ++i)
            {
                pl = juce::jmax (pl, std::abs (L[i])); pr = juce::jmax (pr, std::abs (R[i]));
                const double m = 0.5 * ((double) L[i] + R[i]); sq += m * m;
                envAcc += m * m;
                if (++envN >= 256) { const int p = envPos.load(); env[(size_t) p] = (float) std::sqrt (envAcc / 256.0); envPos = (p + 1) % (int) env.size(); envAcc = 0; envN = 0; }
            }
            const float g = gain.load();
            peakL = juce::jmax (pl * g, peakL.load() * 0.92f); peakR = juce::jmax (pr * g, peakR.load() * 0.92f);
            rms = (float) std::sqrt (sq / n) * g;
            loud.process (ch, nch, n);

            if (wantAnalysis.load())
            {
                int s1, n1, s2, n2; fifo.prepareToWrite (n, s1, n1, s2, n2);
                for (int i = 0; i < n1; ++i) fifoBuf[(size_t) (s1 + i)] = 0.5f * (L[i] + R[i]);
                for (int i = 0; i < n2; ++i) fifoBuf[(size_t) (s2 + i)] = 0.5f * (L[n1 + i] + R[n1 + i]);
                fifo.finishedWrite (n1 + n2);
            }

            // grabacion: la senal ya procesada por la cadena de efectos del canal
            const juce::SpinLock::ScopedTryLockType tl (lock);
            if (! tl.isLocked() || writer == nullptr) return;
            if (! started) { t0 = wallNow(); started = true; }
            for (int pos = 0; pos < n; pos += scratch.getNumSamples())
            {
                const int m = juce::jmin (scratch.getNumSamples(), n - pos);
                for (int i = 0; i < m; ++i) { scratch.setSample (0, i, L[pos + i] * g); scratch.setSample (1, i, R[pos + i] * g); }
                const float* w[2] = { scratch.getReadPointer (0), scratch.getReadPointer (1) };
                writer->write (w, m);
            }
        }

        // ultimos N valores de la envolvente (del mas viejo al mas nuevo)
        void lastEnv (float* out, int N) const
        {
            const int p = envPos.load();
            for (int i = 0; i < N; ++i) out[i] = env[(size_t) ((p - N + i + (int) env.size() * 2) % (int) env.size())];
        }
    };

    inline float envCorrelation (const Tap& a, const Tap& b, float& meanA)
    {
        constexpr int N = 160;
        float x[N], y[N]; a.lastEnv (x, N); b.lastEnv (y, N);
        double mx = 0, my = 0; for (int i = 0; i < N; ++i) { mx += x[i]; my += y[i]; } mx /= N; my /= N; meanA = (float) mx;
        double sxy = 0, sxx = 0, syy = 0;
        for (int i = 0; i < N; ++i) { sxy += (x[i] - mx) * (y[i] - my); sxx += (x[i] - mx) * (x[i] - mx); syy += (y[i] - my) * (y[i] - my); }
        return (sxx < 1e-12 || syy < 1e-12) ? 0.0f : (float) (sxy / std::sqrt (sxx * syy));
    }

    // ------------------------------------------------------------------ la sesion
    class Session : private juce::Thread
    {
    public:
        static Session& get() { static Session s; return s; }

        enum State { idle, recording, paused, processing };
        std::atomic<int> state { idle };
        std::atomic<float> progress { 0 };

        // ---------------- ajustes
        Settings getSettings() const { const juce::ScopedLock sl (setLock); return settings; }
        void setSettings (const Settings& s) { { const juce::ScopedLock sl (setLock); settings = s; } settingsFile().replaceWithText (juce::JSON::toString (s.toVar())); ++settingsSerial; }
        std::atomic<int> settingsSerial { 0 };

        static juce::File appDir() { return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("ZEROFIVE").getChildFile ("ScreenRecorder"); }
        static juce::File settingsFile() { return appDir().getChildFile ("settings.json"); }
        juce::File outFolder() const
        {
            const auto s = getSettings();
            if (s.folder.isNotEmpty() && juce::File::isAbsolutePath (s.folder)) return juce::File (s.folder);
            return juce::File::getSpecialLocation (juce::File::userMoviesDirectory).getChildFile ("ZF Screen Recorder");
        }

        juce::File ffmpeg() const
        {
            const auto s = getSettings();
            if (s.ffmpegPath.isNotEmpty() && juce::File::isAbsolutePath (s.ffmpegPath) && juce::File (s.ffmpegPath).existsAsFile()) return juce::File (s.ffmpegPath);
           #if JUCE_WINDOWS
            auto f = appDir().getChildFile ("ffmpeg.exe");
           #else
            auto f = juce::File ("/usr/bin/ffmpeg");
           #endif
            return f;
        }
        bool hasFfmpeg() const { return ffmpeg().existsAsFile(); }

        // ---------------- taps
        void addTap (Tap* t) { const juce::ScopedLock sl (tapLock); taps.push_back (t); }
        void removeTap (Tap* t)
        {
            { const juce::SpinLock::ScopedLockType l (t->lock); t->writer = nullptr; }
            const juce::ScopedLock sl (tapLock);
            taps.erase (std::remove (taps.begin(), taps.end(), t), taps.end());
        }
        std::vector<Tap*> allTaps() const { const juce::ScopedLock sl (tapLock); return taps; }
        // el tap que de verdad se graba para cada rol (si hay dos con el mismo rol, solo el primero: nunca duplicado)
        std::array<Tap*, numRoles> activeTaps() const
        {
            std::array<Tap*, numRoles> r {}; const juce::ScopedLock sl (tapLock);
            for (auto* t : taps) { const int ro = t->role.load(); if (t->capture.load() && r[(size_t) ro] == nullptr) r[(size_t) ro] = t; }
            return r;
        }

        // ---------------- estado
        juce::String getStatus() const { const juce::ScopedLock sl (statusLock); return status; }
        void setStatus (const juce::String& s) { const juce::ScopedLock sl (statusLock); status = s; }
        double elapsed() const { return accumulated + (state.load() == recording ? wallNow() - segStart : 0.0); }
        juce::File lastTake() const { const juce::ScopedLock sl (statusLock); return lastFile; }
        juce::String currentName() const { return takeName; }

        // nombre de archivo a partir de la plantilla
        juce::String makeName() const
        {
            auto t = getSettings().nameTemplate.trim(); if (t.isEmpty()) t = "{project}_{date}_{time}";
            auto title = findFLWindowTitle();
            juce::String project = title.upToFirstOccurrenceOf (" - FL Studio", false, false).trim();
            if (project.isEmpty() || project.contains ("FL Studio")) project = "FL";
            project = project.upToLastOccurrenceOf (".flp", false, true).trim();
            const auto now = juce::Time::getCurrentTime();
            t = t.replace ("{project}", project).replace ("{date}", now.formatted ("%Y-%m-%d")).replace ("{time}", now.formatted ("%H-%M-%S"));
            auto n = juce::File::createLegalFileName (t); if (n.isEmpty()) n = "ZF_" + now.formatted ("%Y-%m-%d_%H-%M-%S");
            return n;
        }

        // ---------------- REC / PAUSA / STOP
        bool start (juce::String& err)
        {
            if (state.load() != idle) { err = "Already recording"; return false; }
            if (! hasFfmpeg()) { err = "Capture engine missing: install it from the gear menu"; return false; }
            const auto act = activeTaps();
            bool any = false; for (auto* t : act) any |= t != nullptr;
            if (! any) { err = "No audio tap: put ZF SCREEN RECORDER on the Master (BEAT) and on your mic channel (MIC)"; return false; }
            takeName = makeName();
            takeDir = outFolder().getChildFile (takeName);
            if (takeDir.exists()) takeDir = outFolder().getNonexistentChildFile (takeName, "", false);
            takeName = takeDir.getFileName();
            if (! takeDir.createDirectory()) { err = "Cannot create folder " + takeDir.getFullPathName(); return false; }
            segs.clear(); markers.clear(); accumulated = 0;
            for (auto* t : act) if (t) { t->loud.resetIntegrated(); t->loud.integrating = true; }
            flTitle = findFLWindowTitle();
            recSettings = getSettings();
            // el area elegida nunca puede salirse del escritorio (si no, el grabador no arranca)
            {
                juce::Rectangle<int> d; { const juce::ScopedLock sl (setLock); d = knownDesktop; }
                if (d.isEmpty() && recSettings.capture == 2) { auto tmp = appDir().getChildFile ("probe.jpg"); grabPreview (tmp, d); tmp.deleteFile(); }
                if (! d.isEmpty() && recSettings.capture == 2)
                {
                    auto r = recSettings.region.getIntersection (d);
                    if (r.getWidth() < 64 || r.getHeight() < 64) r = d;
                    recSettings.region = r.withWidth (r.getWidth() & ~1).withHeight (r.getHeight() & ~1);
                }
            }
            if (! startSegment (err)) { state = idle; return false; }
            state = recording; setStatus ("REC");
            return true;
        }
        void pause()
        {
            if (state.load() != recording) return;
            endSegment(); state = paused; setStatus ("PAUSED");
        }
        void resume()
        {
            if (state.load() != paused) return;
            juce::String err;
            if (startSegment (err)) { state = recording; setStatus ("REC"); }
            else setStatus ("Error: " + err);
        }
        void stop()
        {
            const int s = state.load();
            if (s == recording) endSegment();
            if (s != recording && s != paused) return;
            for (auto* t : allTaps()) t->loud.integrating = false;
            state = processing; progress = 0; setStatus ("Processing...");
            startThread();
        }
        void addMarker() { if (state.load() == recording) markers.push_back (elapsed()); }
        int numMarkers() const { return (int) markers.size(); }

        // ---------------- historial
        juce::Array<juce::File> history (int max = 12) const
        {
            juce::Array<juce::File> dirs = outFolder().findChildFiles (juce::File::findDirectories, false);
            std::sort (dirs.begin(), dirs.end(), [] (const juce::File& a, const juce::File& b) { return a.getCreationTime() > b.getCreationTime(); });
            juce::Array<juce::File> r;
            for (auto& d : dirs) { if (r.size() >= max) break; r.add (d); }
            return r;
        }
        static juce::File mainVideoIn (const juce::File& dir)
        {
            for (auto e : { "mp4", "mov", "mkv" }) { auto f = dir.getChildFile (dir.getFileName() + "." + e); if (f.existsAsFile()) return f; }
            return {};
        }

        // ---------------- chequeo de ruteo (sin duplicados)
        juce::StringArray routingReport (bool& ok) const
        {
            juce::StringArray r; ok = true;
            const auto all = allTaps();
            int count[numRoles] {};
            for (auto* t : all) if (t->capture.load()) ++count[t->role.load()];
            const auto act = activeTaps();
            if (count[roleBeat] == 0) { r.add ("! No BEAT tap: put ZF SCREEN RECORDER on the Master track"); ok = false; }
            for (int ro = 0; ro < numRoles; ++ro) if (count[ro] > 1) { r.add ("! " + juce::String (count[ro]) + " taps as " + roleName (ro) + ": only the first one records"); ok = false; }
            for (int ro = roleMic; ro < numRoles; ++ro)
            {
                auto* t = act[(size_t) ro]; if (t == nullptr) continue;
                if (t->toMaster.load()) r.add (roleFile (ro) + " goes to the Master: the mix uses the Master, the voice is not added twice");
                else if (auto* b = act[roleBeat])
                {
                    float mean = 0; const float c = envCorrelation (*t, *b, mean);
                    if (mean > 0.004f && c > 0.85f) { r.add ("! " + roleFile (ro) + " also reaches the Master another way (doubled). Turn on TO MASTER or cut that route"); ok = false; }
                    else r.add (roleFile (ro) + " recorded apart (not in the Master): clean separate tracks");
                }
            }
            if (ok) r.insert (0, "Routing OK: beat once, voice once");
            return r;
        }

        // ---------------- vista previa (una captura del escritorio)
        bool grabPreview (const juce::File& out, juce::Rectangle<int>& desktop)
        {
            if (! hasFfmpeg()) return false;
            juce::ChildProcess p;
            juce::StringArray a { ffmpeg().getFullPathName(), "-hide_banner", "-f", "gdigrab", "-framerate", "5", "-i", "desktop", "-frames:v", "1", "-vf", "scale=1280:-2", "-q:v", "4", "-y", out.getFullPathName() };
            if (! p.start (a, juce::ChildProcess::wantStdErr | juce::ChildProcess::wantStdOut)) return false;
            const auto txt = p.readAllProcessOutput();
            p.waitForProcessToFinish (5000);
            // "Capturing whole desktop as 3840x1080x32 at (0,0)"
            const auto line = txt.fromFirstOccurrenceOf ("Capturing whole desktop as ", false, false).upToFirstOccurrenceOf ("\n", false, false);
            if (line.isNotEmpty())
            {
                const int w = line.upToFirstOccurrenceOf ("x", false, false).getIntValue();
                const int h = line.fromFirstOccurrenceOf ("x", false, false).upToFirstOccurrenceOf ("x", false, false).getIntValue();
                const auto at = line.fromFirstOccurrenceOf ("(", false, false);
                const int x = at.upToFirstOccurrenceOf (",", false, false).getIntValue(), y = at.fromFirstOccurrenceOf (",", false, false).getIntValue();
                if (w > 0 && h > 0) { desktop = { x, y, w, h }; const juce::ScopedLock sl (setLock); knownDesktop = desktop; }
            }
            return out.existsAsFile();
        }

        // ---------------- linea de comando del motor de captura
        static juce::StringArray videoArgs (const Settings& s, const juce::File& ff, const juce::File& out, const juce::String& flTitle)
        {
            const int fps = Settings::fpsValue (s.fps);
            const auto sz = s.outSize();
            juce::StringArray a { ff.getFullPathName(), "-hide_banner", "-loglevel", "info", "-y" };
            juce::String pre;
            const bool useDDA = s.capture == 0 && s.api == 0;
           #if ! JUCE_WINDOWS
            if (true) { a.addArray ({ "-f", "x11grab", "-framerate", juce::String (fps), "-i", juce::SystemStats::getEnvironmentVariable ("DISPLAY", ":0") }); }   // solo para pruebas fuera de Windows
            else
           #endif
            if (useDDA)
            {
                a.addArray ({ "-f", "lavfi", "-i", "ddagrab=output_idx=" + juce::String (s.monitor) + ":framerate=" + juce::String (fps) + ":draw_mouse=1" });
                pre = "hwdownload,format=bgra,";
            }
            else if (s.capture == 1 && flTitle.isNotEmpty())
                a.addArray ({ "-f", "gdigrab", "-framerate", juce::String (fps), "-draw_mouse", "1", "-i", "title=" + flTitle });
            else if (s.capture == 2)
            {
                auto r = s.region; const int w = juce::jmax (64, r.getWidth()) & ~1, h = juce::jmax (64, r.getHeight()) & ~1;
                a.addArray ({ "-f", "gdigrab", "-framerate", juce::String (fps), "-draw_mouse", "1", "-offset_x", juce::String (r.getX()), "-offset_y", juce::String (r.getY()),
                              "-video_size", juce::String (w) + "x" + juce::String (h), "-i", "desktop" });
            }
            else a.addArray ({ "-f", "gdigrab", "-framerate", juce::String (fps), "-draw_mouse", "1", "-i", "desktop" });

            const double A = Settings::aspectValue (s.aspect);
            const juce::String As (A, 6), cx (juce::jlimit (0.0f, 1.0f, s.cropX), 4);
            juce::String vf = pre + "crop='min(iw,ih*" + As + ")':'min(ih,iw/" + As + ")':'(iw-ow)*" + cx + "':'(ih-oh)/2',"
                              "scale=" + juce::String (sz.x) + ":" + juce::String (sz.y) + ":flags=lanczos:force_original_aspect_ratio=decrease,"
                              "pad=" + juce::String (sz.x) + ":" + juce::String (sz.y) + ":(ow-iw)/2:(oh-ih)/2,format=yuv420p";
            a.addArray ({ "-vf", vf, "-fps_mode", "cfr", "-r", juce::String (fps), "-g", juce::String (fps * 2) });
            const int b = s.mbps();
            const juce::String B = juce::String (b) + "M", MX = juce::String (b * 3 / 2) + "M", BS = juce::String (b * 2) + "M";
            const bool hevc = s.codec == 1;
            switch (s.encoder)
            {
                case 1: a.addArray ({ "-c:v", hevc ? "hevc_nvenc" : "h264_nvenc", "-preset", "p4", "-rc", "vbr", "-b:v", B, "-maxrate", MX, "-bufsize", BS }); break;
                case 2: a.addArray ({ "-c:v", hevc ? "hevc_amf" : "h264_amf", "-quality", "speed", "-rc", "vbr_peak", "-b:v", B, "-maxrate", MX }); break;
                case 3: a.addArray ({ "-c:v", hevc ? "hevc_qsv" : "h264_qsv", "-preset", "veryfast", "-b:v", B, "-maxrate", MX }); break;
                default:
                    if (hevc) a.addArray ({ "-c:v", "libx265", "-preset", "ultrafast", "-b:v", B, "-maxrate", MX, "-bufsize", BS, "-x265-params", "log-level=error" });
                    else a.addArray ({ "-c:v", "libx264", "-preset", "veryfast", "-tune", "zerolatency", "-b:v", B, "-maxrate", MX, "-bufsize", BS });
                    break;
            }
            a.addArray ({ "-an", "-flush_packets", "1", "-f", "mpegts", out.getFullPathName() });
            return a;
        }

    private:
        Session() : juce::Thread ("ZF Screen Recorder post")
        {
            appDir().createDirectory();
            settings.fromVar (juce::JSON::parse (settingsFile()));
            writerThread.startThread();
        }
        ~Session() override
        {
            stopThread (20000);
            for (auto& s : segs) if (s.proc) { procKill (s.proc); procFree (s.proc); s.proc = nullptr; }
            writerThread.stopThread (2000);
        }

        struct Stem { int role = 0; juce::File file; double t0 = 0; bool hasAudio = false; bool toMaster = false; };
        struct Segment { juce::File video, log; ProcHandle* proc = nullptr; double startWall = 0, stopWall = 0; std::vector<Stem> stems; };

        Settings settings, recSettings; juce::CriticalSection setLock; juce::Rectangle<int> knownDesktop;
        std::vector<Tap*> taps; juce::CriticalSection tapLock;
        juce::String status { "READY" }; juce::File lastFile; juce::CriticalSection statusLock;
        juce::TimeSliceThread writerThread { "ZF Screen Recorder writer" };
        std::vector<std::unique_ptr<juce::AudioFormatWriter::ThreadedWriter>> writers;
        std::vector<Tap*> writingTaps;
        std::vector<Segment> segs;
        std::vector<double> markers;
        juce::File takeDir; juce::String takeName, flTitle;
        double segStart = 0, accumulated = 0;

        static juce::String lastError (const juce::File& log)
        {
            auto lines = juce::StringArray::fromLines (log.loadFileAsString());
            // primero la linea especifica del dispositivo de captura ([gdigrab ...], [lavfi ...], [in#0 ...])
            for (auto& l : lines)
            {
                const auto t = l.trim();
                if (t.startsWith ("[") && ! t.startsWith ("[libx26") && (t.containsIgnoreCase ("error") || t.containsIgnoreCase ("fail") || t.containsIgnoreCase ("invalid") || t.containsIgnoreCase ("cannot") || t.containsIgnoreCase ("could not") || t.containsIgnoreCase ("not")))
                    return t.substring (0, 200);
            }
            for (int i = lines.size(); --i >= 0;)
            {
                const auto l = lines[i].trim();
                if (l.containsIgnoreCase ("error") || l.containsIgnoreCase ("invalid") || l.containsIgnoreCase ("could not") || l.containsIgnoreCase ("failed") || l.containsIgnoreCase ("not found") || l.containsIgnoreCase ("unknown"))
                    return l.substring (0, 160);
            }
            return lines.isEmpty() ? juce::String ("engine closed") : lines[lines.size() - 1].trim().substring (0, 160);
        }

        bool startSegment (juce::String& err)
        {
            Segment sg;
            const int idx = (int) segs.size();
            sg.video = takeDir.getChildFile ("seg" + juce::String (idx) + "_video.ts");   // MPEG-TS: aguanta un corte en seco
            sg.log = takeDir.getChildFile ("seg" + juce::String (idx) + "_engine.log");
            // audio: un archivo por rol, desde el tap activo
            const auto act = activeTaps();
            writers.clear(); writingTaps.clear();
            for (int ro = 0; ro < numRoles; ++ro)
            {
                auto* t = act[(size_t) ro]; if (t == nullptr) continue;
                Stem st; st.role = ro; st.file = takeDir.getChildFile ("seg" + juce::String (idx) + "_" + roleFile (ro) + ".wav"); st.toMaster = ro != roleBeat && t->toMaster.load();
                auto os = std::make_unique<juce::FileOutputStream> (st.file);
                if (! os->openedOk()) continue;
                juce::WavAudioFormat wav;
                std::unique_ptr<juce::AudioFormatWriter> w (wav.createWriterFor (os.get(), t->sampleRate, 2, 32, {}, 0));
                if (w == nullptr) continue;
                os.release();
                auto tw = std::make_unique<juce::AudioFormatWriter::ThreadedWriter> (w.release(), writerThread, (int) (t->sampleRate * 8));
                { const juce::SpinLock::ScopedLockType l (t->lock); t->started = false; t->t0 = 0; t->writer = tw.get(); }
                writers.push_back (std::move (tw)); writingTaps.push_back (t);
                sg.stems.push_back (st);
            }
            // video: el motor de captura en su propio proceso
            // motor de captura con respaldo: si la opcion elegida no arranca en esta PC,
            // se prueba con el encoder por CPU y despues con la captura GDI de todo el escritorio
            std::vector<Settings> tries { recSettings };
            { auto t = recSettings; if (t.encoder != 0 || t.codec != 0) { t.encoder = 0; t.codec = 0; tries.push_back (t); } }
            { auto t = recSettings; t.encoder = 0; t.codec = 0; t.api = 1; if (t.capture != 2) t.capture = 0; tries.push_back (t); }
            { auto t = recSettings; t.encoder = 0; t.codec = 0; t.api = 1; t.capture = 0; tries.push_back (t); }
            juce::String why;
            for (size_t k = 0; k < tries.size() && sg.proc == nullptr; ++k)
            {
                auto* p = procStart (videoArgs (tries[k], ffmpeg(), sg.video, flTitle), sg.log);
                if (p == nullptr) { why = "cannot run " + ffmpeg().getFullPathName(); continue; }
                // si muere en los primeros 1.5 s, no sirve
                bool alive = true;
                for (int i = 0; i < 15 && alive; ++i) { juce::Thread::sleep (100); alive = procRunning (p); }
                if (alive) { sg.proc = p; if (k > 0) recSettings = tries[k]; break; }
                procWait (p, 1000); procFree (p);
                why = lastError (sg.log);
                sg.log.copyFileTo (takeDir.getChildFile ("seg" + juce::String (idx) + "_try" + juce::String ((int) k) + ".log"));
            }
            if (sg.proc == nullptr)
            {
                err = "Video capture failed: " + why;
                for (auto* t : writingTaps) { const juce::SpinLock::ScopedLockType l (t->lock); t->writer = nullptr; }
                writers.clear(); writingTaps.clear();
                return false;
            }
            sg.startWall = wallNow(); segStart = sg.startWall;
            segs.push_back (sg);
            return true;
        }

        void endSegment()
        {
            if (segs.empty()) return;
            auto& sg = segs.back();
            sg.stopWall = wallNow();
            procWrite (sg.proc, "q\n");                       // ffmpeg cierra el archivo ordenadamente
           #if JUCE_WINDOWS || ZFR_CHILDPROC
            procKill (sg.proc);                                // en Windows se corta en el momento (el MKV queda valido y se repara despues)
           #endif
            for (auto* t : writingTaps) { const juce::SpinLock::ScopedLockType l (t->lock); t->writer = nullptr; }
            // tiempos reales del primer bloque de cada tap
            for (size_t i = 0; i < writingTaps.size() && i < sg.stems.size(); ++i) { sg.stems[i].t0 = writingTaps[i]->t0; sg.stems[i].hasAudio = writingTaps[i]->started; }
            writers.clear();                                   // vacia los buffers y cierra los WAV
            writingTaps.clear();
            accumulated += sg.stopWall - segStart;
        }

        // ---------------- post: alinear, mezclar, unir y exportar
        static double parseDuration (const juce::String& txt)
        {
            auto parseHMS = [] (const juce::String& t) { auto p = juce::StringArray::fromTokens (t, ":", ""); if (p.size() < 3) return -1.0; return p[0].getDoubleValue() * 3600 + p[1].getDoubleValue() * 60 + p[2].getDoubleValue(); };
            const auto d = txt.fromFirstOccurrenceOf ("Duration: ", false, false).upToFirstOccurrenceOf (",", false, false).trim();
            if (d.isNotEmpty() && d != "N/A") { const double v = parseHMS (d); if (v > 0) return v; }
            const auto t = txt.fromLastOccurrenceOf ("time=", false, false).upToFirstOccurrenceOf (" ", false, false).trim();
            return t.isNotEmpty() ? parseHMS (t) : -1.0;
        }
        double probeDuration (const juce::File& f, const juce::File& log)
        {
            juce::ChildProcess p;
            if (p.start (juce::StringArray { ffmpeg().getFullPathName(), "-hide_banner", "-i", f.getFullPathName() }, juce::ChildProcess::wantStdErr | juce::ChildProcess::wantStdOut))
            {
                const auto txt = p.readAllProcessOutput(); p.waitForProcessToFinish (10000);
                const double d = parseDuration (txt); if (d > 0) return d;
            }
            return parseDuration (log.loadFileAsString());
        }
        bool runFfmpeg (const juce::StringArray& args, const juce::File& log, int timeoutMs = 3600000)
        {
            juce::ChildProcess p;
            juce::StringArray a (args); a.insert (0, ffmpeg().getFullPathName());
            if (! p.start (a, juce::ChildProcess::wantStdErr | juce::ChildProcess::wantStdOut)) return false;
            juce::String out;
            const auto t0 = juce::Time::getMillisecondCounter();
            while (p.isRunning())
            {
                char buf[4096]; const int n = p.readProcessOutput (buf, sizeof (buf) - 1);
                if (n > 0) { buf[n] = 0; out += juce::String::fromUTF8 (buf, n); }
                else juce::Thread::sleep (20);
                if (threadShouldExit() || juce::Time::getMillisecondCounter() - t0 > (juce::uint32) timeoutMs) { p.kill(); break; }
            }
            out += p.readAllProcessOutput();
            log.appendText ("\n$ " + a.joinIntoString (" ") + "\n" + out);
            return p.getExitCode() == 0;
        }

        void run() override
        {
            const auto s = recSettings;
            const auto log = takeDir.getChildFile ("process.log");
            juce::WavAudioFormat wav;
            // 1. esperar que cada segmento de video cierre
            std::vector<double> vdur;
            for (auto& sg : segs)
            {
                if (sg.proc) { if (! procWait (sg.proc, 15000)) procKill (sg.proc); procWait (sg.proc, 3000); procFree (sg.proc); sg.proc = nullptr; }
                if (sg.video.existsAsFile())
                {
                    // repara el contenedor (cortado en seco) antes de medirlo
                    auto fixed = sg.video.withFileExtension ("mkv");
                    if (runFfmpeg ({ "-hide_banner", "-y", "-fflags", "+genpts+discardcorrupt", "-i", sg.video.getFullPathName(), "-c", "copy", fixed.getFullPathName() }, log) && fixed.getSize() > 1024)
                    { sg.video.deleteFile(); sg.video = fixed; }
                }
                vdur.push_back (sg.video.existsAsFile() ? probeDuration (sg.video, sg.log) : -1.0);
            }
            progress = 0.15f;
            // 2. audio alineado al video, segmento por segmento, por rol
            double sr = 48000; for (auto& sg : segs) for (auto& st : sg.stems) if (st.hasAudio) { if (auto r = std::unique_ptr<juce::AudioFormatReader> (wav.createReaderFor (new juce::FileInputStream (st.file), true))) { sr = r->sampleRate; break; } }
            bool roleUsed[numRoles] {}; bool toMaster[numRoles] {};
            for (auto& sg : segs) for (auto& st : sg.stems) if (st.hasAudio) { roleUsed[st.role] = true; toMaster[st.role] = toMaster[st.role] || st.toMaster; }
            const bool haveBeat = roleUsed[roleBeat];
            bool inMix[numRoles]; for (int ro = 0; ro < numRoles; ++ro) inMix[ro] = roleUsed[ro] && (ro == roleBeat || ! haveBeat || ! toMaster[ro]);

            std::unique_ptr<juce::AudioFormatWriter> outW[numRoles], mixW;
            auto makeWriter = [&] (const juce::File& f) -> std::unique_ptr<juce::AudioFormatWriter> {
                f.deleteFile(); auto os = std::make_unique<juce::FileOutputStream> (f); if (! os->openedOk()) return nullptr;
                std::unique_ptr<juce::AudioFormatWriter> w (wav.createWriterFor (os.get(), sr, 2, 24, {}, 0)); if (w) os.release(); return w; };
            for (int ro = 0; ro < numRoles; ++ro) if (roleUsed[ro]) outW[ro] = makeWriter (takeDir.getChildFile (roleFile (ro) + ".wav"));
            const auto mixFile = takeDir.getChildFile ("Mix.wav");
            mixW = makeWriter (mixFile);

            // primero el pico de la mezcla (para no saturar al sumar)
            double totalSec = 0;
            struct SegPlan { double startWall = 0, len = 0; };
            std::vector<SegPlan> plan;
            for (size_t i = 0; i < segs.size(); ++i)
            {
                auto& sg = segs[i];
                double len = vdur[i];
                if (len <= 0) len = sg.stopWall - sg.startWall;   // sin video: el audio igual se guarda
                // el video termina cuando se pidio parar: empieza "len" segundos antes
                plan.push_back ({ sg.stopWall - len, len });
                totalSec += len;
            }
            const int chunk = 65536;
            juce::AudioBuffer<float> buf (2, chunk), mix (2, chunk);
            float mixPeak = 0;
            for (int pass = 0; pass < 2 && ! threadShouldExit(); ++pass)
            {
                const float mixGain = pass == 1 && mixPeak > 0.995f ? 0.989f / mixPeak : 1.0f;
                double done = 0;
                for (size_t i = 0; i < segs.size(); ++i)
                {
                    auto& sg = segs[i];
                    const juce::int64 lenS = (juce::int64) std::llround (plan[i].len * sr);
                    std::unique_ptr<juce::AudioFormatReader> rd[numRoles]; juce::int64 off[numRoles] {};
                    for (auto& st : sg.stems)
                    {
                        if (! st.hasAudio) continue;
                        rd[st.role].reset (wav.createReaderFor (new juce::FileInputStream (st.file), true));
                        off[st.role] = (juce::int64) std::llround ((st.t0 - plan[i].startWall) * sr);   // muestras de silencio antes del audio
                    }
                    for (juce::int64 pos = 0; pos < lenS && ! threadShouldExit(); pos += chunk)
                    {
                        const int n = (int) juce::jmin ((juce::int64) chunk, lenS - pos);
                        mix.clear();
                        for (int ro = 0; ro < numRoles; ++ro)
                        {
                            if (! roleUsed[ro]) continue;
                            buf.clear();
                            if (rd[ro]) rd[ro]->read (&buf, 0, n, pos - off[ro], true, true);
                            if (pass == 1 && outW[ro]) outW[ro]->writeFromAudioSampleBuffer (buf, 0, n);
                            if (inMix[ro]) for (int c = 0; c < 2; ++c) mix.addFrom (c, 0, buf, c, 0, n);
                        }
                        if (pass == 0) mixPeak = juce::jmax (mixPeak, mix.getMagnitude (0, n));
                        else { mix.applyGain (0, n, mixGain); if (mixW) mixW->writeFromAudioSampleBuffer (mix, 0, n); }
                        done += n / sr;
                        progress = 0.15f + 0.4f * (float) ((pass + done / juce::jmax (1.0, totalSec)) / 2.0);
                    }
                }
            }
            for (auto& w : outW) w.reset();
            mixW.reset();
            progress = 0.6f;

            // 3. unir los segmentos de video
            juce::File video;
            juce::Array<juce::File> vids; for (auto& sg : segs) if (sg.video.existsAsFile() && sg.video.getSize() > 1024) vids.add (sg.video);
            if (vids.size() == 1) video = vids[0];
            else if (vids.size() > 1)
            {
                auto list = takeDir.getChildFile ("segments.txt"); juce::String t;
                for (auto& v : vids) t << "file '" << v.getFullPathName().replace ("\\", "/").replace ("'", "'\\''") << "'\n";
                list.replaceWithText (t);
                video = takeDir.getChildFile ("video_all.mkv");
                if (! runFfmpeg ({ "-hide_banner", "-y", "-f", "concat", "-safe", "0", "-i", list.getFullPathName(), "-c", "copy", video.getFullPathName() }, log)) video = vids[0];
            }
            // 4. marcadores como capitulos
            juce::File chapters;
            if (! markers.empty())
            {
                chapters = takeDir.getChildFile ("chapters.txt"); juce::String t (";FFMETADATA1\n"), txt;
                for (size_t i = 0; i < markers.size(); ++i)
                {
                    const auto a = (juce::int64) (markers[i] * 1000), b = (juce::int64) ((i + 1 < markers.size() ? markers[i + 1] : totalSec) * 1000);
                    t << "[CHAPTER]\nTIMEBASE=1/1000\nSTART=" << a << "\nEND=" << juce::jmax (a + 1, b) << "\ntitle=Marker " << (int) (i + 1) << "\n";
                    txt << "Marker " << (int) (i + 1) << "  " << juce::String ((int) markers[i] / 60) << ":" << juce::String ((int) markers[i] % 60).paddedLeft ('0', 2) << "\n";
                }
                chapters.replaceWithText (t);
                takeDir.getChildFile ("markers.txt").replaceWithText (txt);
            }
            // 5. archivo final: video + mezcla (+ pistas separadas)
            auto final = takeDir.getChildFile (takeName + "." + s.ext());
            bool ok = false;
            if (video.existsAsFile())
            {
                juce::StringArray a { "-hide_banner", "-y", "-i", video.getFullPathName(), "-i", mixFile.getFullPathName() };
                juce::StringArray stems; juce::StringArray stemNames;
                if (s.audioMode == 0) for (int ro = 0; ro < numRoles; ++ro) if (roleUsed[ro]) { stems.add (takeDir.getChildFile (roleFile (ro) + ".wav").getFullPathName()); stemNames.add (roleFile (ro)); }
                for (auto& f : stems) a.addArray ({ "-i", f });
                const int chIdx = 2 + stems.size();
                if (chapters.existsAsFile()) a.addArray ({ "-i", chapters.getFullPathName(), "-map_metadata", juce::String (chIdx), "-map_chapters", juce::String (chIdx) });
                a.addArray ({ "-map", "0:v:0", "-map", "1:a:0" });
                for (int k = 0; k < stems.size(); ++k) a.addArray ({ "-map", juce::String (2 + k) + ":a:0" });
                a.addArray ({ "-c:v", "copy", "-c:a", "aac", "-b:a", "320k", "-ar", "48000", "-metadata:s:a:0", "title=Mix", "-disposition:a:0", "default" });
                for (int k = 0; k < stems.size(); ++k) a.addArray ({ "-metadata:s:a:" + juce::String (k + 1), "title=" + stemNames[k], "-disposition:a:" + juce::String (k + 1), "0" });
                if (s.codec == 1 && s.format != 2) a.addArray ({ "-tag:v", "hvc1" });
                if (s.format != 2) a.addArray ({ "-movflags", "+faststart" });
                a.addArray ({ "-shortest", final.getFullPathName() });
                ok = runFfmpeg (a, log);
            }
            progress = 0.8f;
            // 6. exportaciones para redes
            if (ok)
            {
                struct Ex { bool on; const char* suffix; double aspect; int w, h, fps; };
                const Ex ex[] = { { s.expReels, "_REELS_TIKTOK", 9.0 / 16.0, 1080, 1920, 30 }, { s.expSquare, "_SQUARE", 1.0, 1080, 1080, 30 }, { s.expYoutube, "_YOUTUBE", 16.0 / 9.0, 1920, 1080, juce::jmin (60, Settings::fpsValue (s.fps)) } };
                for (auto& e : ex)
                {
                    if (! e.on || threadShouldExit()) continue;
                    setStatus (juce::String ("Exporting ") + juce::String (e.suffix).substring (1) + "...");
                    const juce::String As (e.aspect, 6), cx (juce::jlimit (0.0f, 1.0f, s.cropX), 4);
                    const juce::String vf = "crop='min(iw,ih*" + As + ")':'min(ih,iw/" + As + ")':'(iw-ow)*" + cx + "':'(ih-oh)/2',scale=" + juce::String (e.w) + ":" + juce::String (e.h) + ":flags=lanczos,setsar=1,format=yuv420p";
                    runFfmpeg ({ "-hide_banner", "-y", "-i", final.getFullPathName(), "-map", "0:v:0", "-map", "0:a:0", "-vf", vf, "-r", juce::String (e.fps),
                                 "-c:v", "libx264", "-preset", "medium", "-b:v", e.w >= 1920 || e.h >= 1920 ? "16M" : "12M", "-maxrate", "20M", "-bufsize", "32M",
                                 "-c:a", "aac", "-b:a", "320k", "-ar", "48000", "-movflags", "+faststart", takeDir.getChildFile (takeName + e.suffix + ".mp4").getFullPathName() }, log);
                }
            }
            progress = 0.95f;
            // 7. limpieza de temporales
            if (ok)
            {
                for (auto& sg : segs) { sg.video.deleteFile(); for (auto& st : sg.stems) st.file.deleteFile(); }
                takeDir.getChildFile ("video_all.mkv").deleteFile(); takeDir.getChildFile ("segments.txt").deleteFile(); takeDir.getChildFile ("chapters.txt").deleteFile();
                if (s.audioMode == 1) for (int ro = 0; ro < numRoles; ++ro) takeDir.getChildFile (roleFile (ro) + ".wav").deleteFile();
                { const juce::ScopedLock sl (statusLock); lastFile = final; }
                setStatus ("Saved: " + final.getFileName());
            }
            else
            {
                { const juce::ScopedLock sl (statusLock); lastFile = takeDir; }
                setStatus (video.existsAsFile() ? "Saved audio; video mux failed (see process.log)" : "Video capture failed (see seg0_engine.log). Audio saved.");
            }
            segs.clear();
            progress = 1.0f;
            state = idle;
        }
    };

    // ------------------------------------------------------------------ descarga del motor de captura (ffmpeg)
    class EngineInstaller : private juce::Thread
    {
    public:
        EngineInstaller() : juce::Thread ("ZF engine installer") {}
        ~EngineInstaller() override { stopThread (4000); }
        std::atomic<float> progress { 0 };
        std::atomic<bool> busy { false };
        juce::String message() const { const juce::ScopedLock sl (lock); return msg; }
        void install() { if (busy.load()) return; busy = true; progress = 0; startThread(); }
    private:
        juce::CriticalSection lock; juce::String msg;
        void say (const juce::String& m) { const juce::ScopedLock sl (lock); msg = m; }
        void run() override
        {
            const char* urls[] = { "https://github.com/BtbN/FFmpeg-Builds/releases/download/latest/ffmpeg-master-latest-win64-gpl.zip",
                                   "https://www.gyan.dev/ffmpeg/builds/ffmpeg-release-essentials.zip" };
            auto dir = Session::appDir(); dir.createDirectory();
            auto zip = dir.getChildFile ("engine_download.zip");
            bool done = false;
            for (auto* u : urls)
            {
                if (threadShouldExit()) break;
                say ("Downloading capture engine...");
                zip.deleteFile();
                juce::URL url (u);
                std::unique_ptr<juce::InputStream> in (url.createInputStream (juce::URL::InputStreamOptions (juce::URL::ParameterHandling::inAddress).withConnectionTimeoutMs (20000).withNumRedirectsToFollow (10)));
                if (in == nullptr) continue;
                const auto total = in->getTotalLength();
                {
                    juce::FileOutputStream os (zip);
                    if (! os.openedOk()) break;
                    juce::HeapBlock<char> b (1 << 16); juce::int64 got = 0;
                    while (! in->isExhausted() && ! threadShouldExit())
                    {
                        const int n = in->read (b, 1 << 16); if (n <= 0) break;
                        os.write (b, (size_t) n); got += n;
                        if (total > 0) progress = 0.9f * (float) got / (float) total;
                    }
                }
                say ("Installing...");
                juce::ZipFile zf (zip);
                for (int i = 0; i < zf.getNumEntries(); ++i)
                {
                    auto* e = zf.getEntry (i);
                    if (e == nullptr || ! e->filename.endsWithIgnoreCase ("bin/ffmpeg.exe")) continue;
                    std::unique_ptr<juce::InputStream> s (zf.createStreamForEntry (i));
                    auto target = dir.getChildFile ("ffmpeg.exe"); target.deleteFile();
                    juce::FileOutputStream os (target);
                    if (s && os.openedOk()) { os.writeFromInputStream (*s, -1); os.flush(); done = os.getStatus().wasOk(); }
                    break;
                }
                zip.deleteFile();
                if (done) break;
            }
            progress = 1.0f;
            say (done ? "Capture engine installed" : "Download failed: download ffmpeg (gpl, win64) and choose ffmpeg.exe with LOCATE");
            busy = false;
        }
    };
}
