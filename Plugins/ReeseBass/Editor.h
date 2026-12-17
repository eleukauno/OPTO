#pragma once
#include "ZFEditor.h"
#include "Processor.h"

class ReeseBassEditor : public zf::EditorBase
{
public:
    explicit ReeseBassEditor (ReeseBassProcessor& p)
        : EditorBase (p, "REESEBASS", "detuned reese bass",
            {
                { { "Stack", { "voices", "detune", "move", "moveRate", "width" }, 4.4f, {}, "accent" },
                  { "Sub", { "sub", "subOct" }, 1.6f } },
                { { "Filter", { "cutoff", "reso", "envAmt", "fDecay" }, 3.4f, {}, "accent" },
                  { "Distortion", { "drive", "dType" }, 2.0f, {}, "black" } },
                { { "Play", { "glide", "attack", "release", "octave" }, 3.4f },
                  { "Output", { "volume" }, 1.0f, { "volume" }, "black" } }
            }, 1260, 860, 0.0f) {}
};
