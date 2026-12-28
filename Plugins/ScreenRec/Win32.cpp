#include "Win32.h"

#if JUCE_WINDOWS
 #ifndef NOMINMAX
  #define NOMINMAX
 #endif
 #ifndef WIN32_LEAN_AND_MEAN
  #define WIN32_LEAN_AND_MEAN
 #endif
 #include <windows.h>
 #include <string>
 #include <vector>
 #include <cstring>

namespace zfr
{
    struct ProcHandle
    {
        HANDLE process = nullptr, thread = nullptr, stdinWrite = nullptr, log = nullptr;
    };

    static juce::String quoteArg (const juce::String& a)
    {
        if (a.isNotEmpty() && ! a.containsAnyOf (" \t\"")) return a;
        juce::String r ("\"");
        int backslashes = 0;
        for (auto c : a)
        {
            if (c == '\\') { ++backslashes; continue; }
            if (c == '"') { r << juce::String::repeatedString ("\\", backslashes * 2 + 1) << "\""; backslashes = 0; continue; }
            r << juce::String::repeatedString ("\\", backslashes); backslashes = 0;
            r << juce::String::charToString (c);
        }
        r << juce::String::repeatedString ("\\", backslashes * 2) << "\"";
        return r;
    }

    ProcHandle* procStart (const juce::StringArray& args, const juce::File& logFile)
    {
        SECURITY_ATTRIBUTES sa {}; sa.nLength = sizeof (sa); sa.bInheritHandle = TRUE;
        HANDLE inRead = nullptr, inWrite = nullptr;
        if (! CreatePipe (&inRead, &inWrite, &sa, 0)) return nullptr;
        SetHandleInformation (inWrite, HANDLE_FLAG_INHERIT, 0);

        logFile.deleteFile();
        HANDLE log = CreateFileW (logFile.getFullPathName().toWideCharPointer(), GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, &sa,
                                  CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);

        juce::String cmd;
        for (auto& a : args) cmd << (cmd.isEmpty() ? "" : " ") << quoteArg (a);

        STARTUPINFOW si {}; si.cb = sizeof (si);
        si.dwFlags = STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW; si.wShowWindow = SW_HIDE;
        si.hStdInput = inRead; si.hStdOutput = log != INVALID_HANDLE_VALUE ? log : nullptr; si.hStdError = si.hStdOutput;
        PROCESS_INFORMATION pi {};

        std::wstring wcmd (cmd.toWideCharPointer());
        std::vector<wchar_t> buf (wcmd.begin(), wcmd.end()); buf.push_back (0);

        const BOOL ok = CreateProcessW (nullptr, buf.data(), nullptr, nullptr, TRUE, CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi);
        CloseHandle (inRead);
        if (! ok)
        {
            CloseHandle (inWrite);
            if (log != INVALID_HANDLE_VALUE) CloseHandle (log);
            return nullptr;
        }
        // la captura de pantalla va con prioridad alta para no perder cuadros
        SetPriorityClass (pi.hProcess, ABOVE_NORMAL_PRIORITY_CLASS);
        auto* h = new ProcHandle();
        h->process = pi.hProcess; h->thread = pi.hThread; h->stdinWrite = inWrite; h->log = log != INVALID_HANDLE_VALUE ? log : nullptr;
        return h;
    }

    bool procRunning (ProcHandle* h) { return h != nullptr && WaitForSingleObject (h->process, 0) == WAIT_TIMEOUT; }

    void procWrite (ProcHandle* h, const char* text)
    {
        if (h == nullptr || h->stdinWrite == nullptr) return;
        DWORD written = 0;
        WriteFile (h->stdinWrite, text, (DWORD) strlen (text), &written, nullptr);
        FlushFileBuffers (h->stdinWrite);
    }

    bool procWait (ProcHandle* h, int ms) { return h == nullptr || WaitForSingleObject (h->process, (DWORD) ms) != WAIT_TIMEOUT; }

    void procKill (ProcHandle* h) { if (procRunning (h)) TerminateProcess (h->process, 1); }

    void procFree (ProcHandle* h)
    {
        if (h == nullptr) return;
        if (h->stdinWrite) CloseHandle (h->stdinWrite);
        if (h->thread) CloseHandle (h->thread);
        if (h->process) CloseHandle (h->process);
        if (h->log) CloseHandle (h->log);
        delete h;
    }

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
// ---------------------------------------------------------------- otros sistemas (solo para probar)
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
    juce::String findFLWindowTitle() { return {}; }
}
#endif
