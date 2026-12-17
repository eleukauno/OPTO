#pragma once
#include "ZFEditor.h"
#include "Processor.h"

class DrumlessBoxEditor : public zf::EditorBase
{
public:
    explicit DrumlessBoxEditor (DrumlessBoxProcessor& p)
        : EditorBase (p, "DRUMLESSBOX", "ghost drums for drumless tracks",
            {
                { { "Pump", { "pRate", "pump", "pShape", "swing" }, 3.4f, {}, "accent" },
                  { "Transients", { "follow", "atkSat", "punch" }, 2.4f, {}, "black" } },
                { { "Ghost Sub", { "subPat", "subNote", "sub", "subDec" }, 3.4f, {}, "accent" },
                  { "Output", { "mix", "output" }, 1.6f, { "output" }, "black" } }
            }, 1180, 660, 0.0f) {}
};
