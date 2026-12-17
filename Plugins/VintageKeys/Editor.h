#pragma once
#include "ZFEditor.h"
#include "Processor.h"

class VintageKeysEditor : public zf::EditorBase
{
public:
    explicit VintageKeysEditor (VintageKeysProcessor& p)
        : EditorBase (p, "VINTAGEKEYS", "70s electric piano, organ & clav",
            {
                { { "Engine", { "engine", "octave" }, 2.2f },
                  { "Voice", { "tone", "bell", "decay", "release", "velSens" }, 4.0f, {}, "bakelite" } },
                { { "Organ", { "dLow", "dMid", "dHigh", "perc" }, 3.2f, {}, "bakelite" },
                  { "Tremolo", { "tremRate", "trem", "panTrem" }, 2.0f, {}, "bakelite" } },
                { { "Dirt", { "chorus", "drive", "dirt", "wow" }, 3.2f, {}, "bakelite" },
                  { "Output", { "reverb", "volume" }, 1.8f, { "volume" }, "bakelite" } }
            }, 1340, 900, 0.0f)
    {
        rackEars = 40;
        resized();
    }
};
