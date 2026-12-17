#pragma once
#include "ZFEditor.h"
#include "Processor.h"

class DustPadEditor : public zf::EditorBase
{
public:
    explicit DustPadEditor (DustPadProcessor& p)
        : EditorBase (p, "DUSTPAD", "dusty vintage pad",
            {
                { { "Oscillators", { "wave", "detune", "sub", "octave" }, 3.4f, {}, "accent" },
                  { "Envelope", { "attack", "release" }, 1.8f } },
                { { "Filter", { "cutoff", "reso", "breath" }, 2.6f, {}, "accent" },
                  { "Tape", { "wow", "flutter", "hiss", "tape" }, 3.2f, {}, "black" } },
                { { "Space", { "width", "reverb" }, 1.8f },
                  { "Output", { "volume" }, 1.0f, { "volume" }, "black" } }
            }, 1240, 860, 0.0f) {}
};
