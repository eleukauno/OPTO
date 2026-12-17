#pragma once
#include "ZFEditor.h"
#include "Processor.h"

class CrateDiggerEditor : public zf::EditorBase
{
public:
    explicit CrateDiggerEditor (CrateDiggerProcessor& p)
        : EditorBase (p, "CRATEDIGGER", "vintage record sampler",
            {
                { { "Era", { "era", "age" }, 2.4f, {}, "bakelite" },
                  { "Bandwidth", { "lowcut", "hicut", "mono" }, 2.6f, {}, "bakelite" } },
                { { "Motion", { "wow", "flutter" }, 1.8f, {}, "bakelite" },
                  { "Dust", { "crackle", "hiss" }, 1.8f, {}, "bakelite" },
                  { "Sampler", { "bits", "rate", "drive" }, 2.6f, {}, "bakelite" },
                  { "Output", { "mix", "output" }, 1.8f, { "output" }, "bakelite" } }
            }, 1300, 720, 0.0f)
    {
        rackEars = 40;
        resized();
    }
};
