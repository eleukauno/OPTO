#pragma once
#include <juce_core/juce_core.h>

// Funciones de sistema (Windows) aisladas en Win32.cpp para no mezclar windows.h con JUCE.
namespace zfr
{
    // proceso hijo con stdin propio (para mandarle "q" a ffmpeg y que cierre el archivo bien)
    struct ProcHandle;
    ProcHandle* procStart (const juce::StringArray& args, const juce::File& logFile);
    bool procRunning (ProcHandle*);
    void procWrite (ProcHandle*, const char* text);
    bool procWait (ProcHandle*, int ms);     // true si termino
    void procKill (ProcHandle*);
    void procFree (ProcHandle*);

    // titulo exacto de la ventana principal de FL Studio (vacio si no la encuentra)
    juce::String findFLWindowTitle();
}
