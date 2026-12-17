#pragma once
#include "ZFEditor.h"
#include "Processor.h"

class SnareBuildEditor : public zf::EditorBase
{
public:
    explicit SnareBuildEditor (SnareBuildProcessor& p)
        : EditorBase (p, "SNAREBUILD", "snare & clap layer designer",
            {
                { { "Trigger", { "thresh", "retrig", "velFollow" }, 2.0f, {}, "black" },
                  { "Body", { "body", "tune", "bodyDec" }, 2.4f, {}, "accent" },
                  { "Wires", { "noise", "nTone", "nDec" }, 2.4f, {}, "accent" } },
                { { "Clap", { "clap", "spread" }, 1.6f, {}, "accent" },
                  { "Room", { "room", "roomSize" }, 1.6f },
                  { "Output", { "punch", "sat", "orig", "output" }, 3.0f, { "output" }, "black" } }
            }, 1180, 660, 0.0f) {}
};
