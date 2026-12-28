#include "Win32.h"

// ---------------------------------------------------------------- proceso del motor de captura
// Se lanza igual que la vista previa (juce::ChildProcess), que en Windows funciona.
// Un hilo vacia la salida de ffmpeg al .log para que nunca se trabe.
#if JUCE_WINDOWS || ZFR_CHILDPROC
namespace zfr
{
    struct ProcHandle : public juce::Thread
    {
        juce::ChildProcess p; juce::File log; std::atomic<bool> finished { false };
        ProcHandle() : juce::Thread ("ZF engine log") {}
        ~ProcHandle() override { stopThread (3000); }
        void run() override
        {
            juce::FileOutputStream os (log);
            char buf[4096];
            while (! threadShouldExit())
            {
                const int n = p.readProcessOutput (buf, sizeof (buf));
                if (n > 0) { os.write (buf, (size_t) n); os.flush(); }
                else if (! p.isRunning()) break;
                else juce::Thread::sleep (20);
            }
            finished = true;
        }
    };

    ProcHandle* procStart (const juce::StringArray& args, const juce::File& logFile)
    {
        auto* h = new ProcHandle(); h->log = logFile; logFile.deleteFile();
        if (! h->p.start (args, juce::ChildProcess::wantStdErr | juce::ChildProcess::wantStdOut)) { delete h; return nullptr; }
        h->startThread();
        return h;
    }
    bool procRunning (ProcHandle* h) { return h != nullptr && h->p.isRunning(); }
    void procWrite (ProcHandle*, const char*) {}
    bool procWait (ProcHandle* h, int ms) { return h == nullptr || h->p.waitForProcessToFinish (ms); }
    void procKill (ProcHandle* h) { if (h != nullptr && h->p.isRunning()) h->p.kill(); }
    void procFree (ProcHandle* h) { if (h == nullptr) return; procKill (h); h->stopThread (3000); delete h; }
}
#else
// otros sistemas (solo para probar): popen con stdin para mandar "q"
#include <cstdio>
#include <thread>
namespace zfr
{
    struct ProcHandle { FILE* f = nullptr; std::atomic<bool> done { false }; std::thread waiter; bool closing = false; };
    ProcHandle* procStart (const juce::StringArray& args, const juce::File& logFile)
    {
        juce::String cmd;
        for (auto& a : args) cmd << "'" << a.replace ("'", "'\\''") << "' ";
        cmd << "> '" << logFile.getFullPathName() << "' 2>&1";
        FILE* f = popen (cmd.toRawUTF8(), "w");
        if (f == nullptr) return nullptr;
        auto* h = new ProcHandle(); h->f = f;
        return h;
    }
    static void ensureWaiter (ProcHandle* h) { if (! h->closing) { h->closing = true; h->waiter = std::thread ([h] { pclose (h->f); h->done = true; }); } }
    bool procRunning (ProcHandle* h) { return h != nullptr && ! h->done.load(); }
    void procWrite (ProcHandle* h, const char* t) { if (h && h->f && ! h->closing) { fputs (t, h->f); fflush (h->f); } }
    bool procWait (ProcHandle* h, int ms) { if (h == nullptr) return true; ensureWaiter (h); for (int i = 0; i < ms / 10 && ! h->done.load(); ++i) juce::Thread::sleep (10); return h->done.load(); }
    void procKill (ProcHandle*) {}
    void procFree (ProcHandle* h) { if (h == nullptr) return; ensureWaiter (h); if (h->waiter.joinable()) h->waiter.join(); delete h; }
}
#endif

// ---------------------------------------------------------------- ventana de FL Studio
#if JUCE_WINDOWS
 #ifndef NOMINMAX
  #define NOMINMAX
 #endif
 #ifndef WIN32_LEAN_AND_MEAN
  #define WIN32_LEAN_AND_MEAN
 #endif
 #include <windows.h>
namespace zfr
{
    static BOOL CALLBACK enumProc (HWND w, LPARAM lp)
    {
        if (! IsWindowVisible (w) || GetWindow (w, GW_OWNER) != nullptr) return TRUE;
        wchar_t t[512] = { 0 };
        GetWindowTextW (w, t, 511);
        juce::String s (t);
        if (s.contains ("FL Studio")) { *reinterpret_cast<juce::String*> (lp) = s; return FALSE; }
        return TRUE;
    }
    juce::String findFLWindowTitle()
    {
        juce::String r;
        EnumWindows (enumProc, reinterpret_cast<LPARAM> (&r));
        return r;
    }
}
#else
namespace zfr { juce::String findFLWindowTitle() { return {}; } }
#endif
