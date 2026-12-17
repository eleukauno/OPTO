#pragma once
#include "ZFEditor.h"
#include "Processor.h"

class HatRollerEditor : public zf::EditorBase
{
public:
    explicit HatRollerEditor (HatRollerProcessor& p)
        : EditorBase (p, "HATROLLER", "trap hi-hat roll generator",
            {
                { { "Rate", { "rate" }, 2.4f, {}, "grid" },
                  { "When", { "when", "prob" }, 2.6f, {}, "grid" } },
                { { "Roll", { "rLen", "pitch", "velRamp", "gate", "pan" }, 4.0f, { "pitch", "velRamp" }, "accent" },
                  { "Detect / Output", { "thresh", "rollLvl", "output", "duck" }, 3.0f, { "output" }, "black" } }
            }, 1220, 660, 0.0f) {}
};
