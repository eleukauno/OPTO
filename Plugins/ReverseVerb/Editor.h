#pragma once
#include "ZFEditor.h"
#include "Processor.h"

class ReverseVerbEditor : public zf::EditorBase
{
public:
    explicit ReverseVerbEditor (ReverseVerbProcessor& p)
        : EditorBase (p, "REVERSEVERB", "reverse reverb swell",
            {
                { { "Time", { "length", "freeMs", "align" }, 2.2f, {}, "accent" },
                  { "Space", { "size", "damp", "width" }, 2.2f },
                  { "Tone", { "hpf", "lpf" }, 1.5f, {}, "black" } },
                { { "Suck", { "curve" }, 1.0f, {}, "accent" },
                  { "Levels", { "wet", "dry", "killDry" }, 2.2f, { "wet", "dry" } } }
            }, 1120, 640, 0.0f) {}
};
