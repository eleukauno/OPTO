#pragma once
#include "ZFEditor.h"
#include "Processor.h"

class DarkVerbEditor : public zf::EditorBase
{
public:
    explicit DarkVerbEditor (DarkVerbProcessor& p)
        : EditorBase (p, "DARKVERB", "dark reverb",
            {
                { { "Space", { "predelay", "size", "decay", "freeze" }, 3.2f, {}, "accent" },
                  { "Color", { "dark", "lowcut", "mod" }, 2.4f, {}, "black" } },
                { { "Character", { "drive", "duck", "width" }, 2.4f },
                  { "Output", { "mix", "output" }, 1.6f, { "output" }, "accent" } }
            }, 1100, 620, 0.0f) {}
};
