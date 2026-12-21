#include "Processor.h"
#include "Editor.h"

using namespace zf;

static const char* const kSyncNames[] = { "1/16", "1/8", "1/4", "1/2", "1 BAR", "2 BARS", "4 BARS" };

Layout TapeStopProcessor::layout()
{
    Layout l;
    juce::StringArray sy; for (auto* n : kSyncNames) sy.add (n);
    l.add (pChoice ("mode", "Mode", { "Slow Down", "Reverse", "Pitch Ramp", "Stop" }, 3));
    l.add (pBool ("engage", "Engage", false));
    l.add (pBool ("oneshot", "One Shot", true));
    l.add (pFloat ("hold", "Hold", { 0.0f, 4000.0f, 1.0f }, 400.0f, "ms", 0));
    l.add (pFloat ("speed", "Speed", { 0.0f, 2.0f, 0.001f }, 0.5f, "x", 2));
    l.add (pFloat ("pitch", "Pitch", { -24.0f, 24.0f, 0.01f }, 0.0f, "st", 2));
    l.add (pFloat ("startspd", "Start Speed", { 0.0f, 2.0f, 0.001f }, 1.0f, "x", 2));
    l.add (pFloat ("startpitch", "Start Pitch", { -24.0f, 24.0f, 0.01f }, 0.0f, "st", 2));
    l.add (pFloat ("ramp", "Ramp", rangeSkew (0.0f, 5000.0f, 800.0f), 780.0f, "ms", 0));
    l.add (pChoice ("rampsync", "Ramp Sync", sy, 2));
    l.add (pBool ("sync", "Tempo Sync", false));
    l.add (pBool ("link", "Link Speed/Pitch", true));
    l.add (pChoice ("curve", "Curve", { "Smooth", "Linear", "Exponential", "S-Curve", "Mechanical", "Custom" }, 0));
    l.add (pChoice ("dir", "Direction", { "Forward", "Backward", "Ping-Pong" }, 0));
    l.add (pChoice ("pitchmode", "Pitch Mode", { "Tape", "Digital" }, 1));
    l.add (pChoice ("release", "Release", { "Jump", "Spin Up" }, 0));
    l.add (pFloat ("mix", "Mix", { 0.0f, 100.0f, 0.1f }, 100.0f, "%", 0));
    l.add (pFloat ("output", "Output", rangeSkew (-60.0f, 12.0f, -6.0f), 0.0f, "dB", 1));
    l.add (pFloat ("input", "Input", { -24.0f, 24.0f, 0.1f }, 0.0f, "dB", 1));
    l.add (pBool ("midi", "MIDI Trigger", true));
    return l;
}

namespace
{
    struct TP { const char* cat; const char* name; int mode; float speed, pitch, startspd, startpitch, ramp; bool sync; int rs; bool link; int curve, dir; bool oneshot; float hold; int rel, pm; float mix; std::vector<ts::Pt> pts; };
    const std::vector<TP>& tsPresets()
    {
        using P = std::vector<ts::Pt>;
        static const std::vector<TP> p = {
            // cat, nombre, modo, speed, pitch, startspd, startpitch, ramp ms, sync, rampsync, link, curva, dir, oneshot, hold, release, pitchmode, mix
            { "Classic Tape Stops", "Tape Stop - Classic", 3, 0, 0, 1, 0, 780, false, 2, true, 0, 0, true, 400, 0, 0, 100, {} },
            { "Classic Tape Stops", "Quick Stop 1/8", 3, 0, 0, 1, 0, 300, true, 1, true, 2, 0, true, 250, 0, 0, 100, {} },
            { "Classic Tape Stops", "Half Bar Stop", 3, 0, 0, 1, 0, 1000, true, 3, true, 0, 0, true, 300, 0, 0, 100, {} },
            { "Classic Tape Stops", "Full Bar Stop", 3, 0, 0, 1, 0, 2000, true, 4, true, 4, 0, true, 300, 0, 0, 100, {} },
            { "Classic Tape Stops", "Power Cut", 3, 0, 0, 1, 0, 350, false, 2, true, 4, 0, true, 600, 0, 0, 100, {} },
            { "Classic Tape Stops", "Turntable Brake", 3, 0, 0, 1, 0, 600, false, 2, true, 1, 0, true, 400, 0, 0, 100, {} },
            { "Classic Tape Stops", "Lazy Stop 2 Bars", 3, 0, 0, 1, 0, 4000, true, 5, true, 3, 0, true, 200, 0, 0, 100, {} },
            { "Classic Tape Stops", "Stop & Spin Up", 3, 0, 0, 1, 0, 500, true, 2, true, 0, 0, true, 250, 1, 0, 100, {} },
            { "Slow Motion", "Half Speed", 0, 0.5f, 0, 1, 0, 400, false, 2, true, 0, 0, false, 0, 1, 0, 100, {} },
            { "Slow Motion", "Slow Mo Drift", 0, 0.7f, 0, 1, 0, 1200, false, 2, true, 3, 0, false, 0, 1, 0, 100, {} },
            { "Slow Motion", "Quarter Speed", 0, 0.25f, 0, 1, 0, 800, false, 2, true, 2, 0, false, 0, 1, 0, 100, {} },
            { "Slow Motion", "Slow Mo Sin Pitch", 0, 0.5f, 0, 1, 0, 600, false, 2, false, 0, 0, false, 0, 0, 0, 100, {} },
            { "Slow Motion", "Syrup", 0, 0.4f, 0, 1, 0, 1000, true, 3, true, 4, 0, false, 0, 1, 0, 100, {} },
            { "Slow Motion", "Drag 0.8x", 0, 0.8f, 0, 1, 0, 300, false, 2, true, 1, 0, false, 0, 1, 0, 100, {} },
            { "Slow Motion", "Underwater Slow", 0, 0.35f, 0, 1, 0, 1500, false, 2, true, 0, 0, false, 0, 1, 0, 85, {} },
            { "Slow Motion", "Slow Then Snap", 0, 0.5f, 0, 1, 0, 500, false, 2, true, 3, 0, true, 1000, 0, 0, 100, {} },
            { "Reverse Transitions", "Reverse 1 Beat", 1, 1, 0, 1, 0, 500, true, 2, true, 1, 0, true, 500, 0, 0, 100, {} },
            { "Reverse Transitions", "Reverse Half Bar", 1, 1, 0, 1, 0, 1000, true, 3, true, 1, 0, true, 1000, 0, 0, 100, {} },
            { "Reverse Transitions", "Reverse Swell", 1, 1, 0, 0.3f, 0, 1000, true, 3, true, 3, 0, true, 600, 0, 0, 100, {} },
            { "Reverse Transitions", "Reverse Slowdown", 1, 0.3f, 0, 1, 0, 1000, true, 3, true, 0, 0, true, 300, 0, 0, 100, {} },
            { "Reverse Transitions", "Rewind", 1, 2.0f, 0, 1.2f, 0, 500, false, 2, true, 1, 0, true, 300, 0, 0, 100, {} },
            { "Reverse Transitions", "Reverse Pitch Down", 1, 1, -5, 1, -5, 800, true, 2, false, 0, 0, true, 600, 0, 0, 100, {} },
            { "Reverse Transitions", "Backspin", 1, 0, 0, 2.0f, 0, 900, false, 2, true, 2, 0, true, 200, 0, 0, 100, {} },
            { "Reverse Transitions", "Reverse Blend 50", 1, 1, 0, 1, 0, 1000, true, 3, true, 1, 0, true, 800, 0, 0, 50, {} },
            { "Pitch Drops", "Drop -12", 2, 1, -12, 1, 0, 600, false, 2, true, 0, 0, true, 500, 0, 1, 100, {} },
            { "Pitch Drops", "Drop -5 Smooth", 2, 1, -5, 1, 0, 500, true, 2, true, 0, 0, true, 600, 0, 1, 100, {} },
            { "Pitch Drops", "Drop -24 Tape", 2, 1, -24, 1, 0, 1000, true, 3, true, 3, 0, true, 300, 0, 0, 100, {} },
            { "Pitch Drops", "Dive Bomb", 2, 1, -24, 1, 0, 300, false, 2, true, 2, 0, true, 400, 0, 1, 100, {} },
            { "Pitch Drops", "Octave Fall Bar", 2, 1, -12, 1, 0, 2000, true, 4, true, 1, 0, true, 300, 0, 1, 100, {} },
            { "Pitch Drops", "Minor Third Drop", 2, 1, -3, 1, 0, 200, false, 2, true, 1, 0, true, 800, 0, 1, 100, {} },
            { "Pitch Drops", "Slow Sink", 2, 1, -7, 1, 0, 4000, true, 5, true, 3, 0, true, 200, 0, 1, 100, {} },
            { "Pitch Drops", "Drop & Return", 2, 1, -12, 1, 0, 1000, true, 3, true, 0, 2, true, 0, 0, 1, 100, {} },
            { "Pitch Rises", "Rise +12", 2, 1, 12, 1, 0, 2000, true, 4, true, 0, 0, true, 300, 0, 1, 100, {} },
            { "Pitch Rises", "Rise +7", 2, 1, 7, 1, 0, 600, false, 2, true, 0, 0, true, 500, 0, 1, 100, {} },
            { "Pitch Rises", "Riser 2 Bars", 2, 1, 12, 1, 0, 4000, true, 5, true, 2, 0, true, 200, 0, 1, 100, {} },
            { "Pitch Rises", "Up Up +24", 2, 1, 24, 1, 0, 8000, true, 6, true, 3, 0, true, 100, 0, 1, 100, {} },
            { "Pitch Rises", "Fifth Lift", 2, 1, 7, 1, 0, 500, true, 2, true, 1, 0, true, 700, 0, 1, 100, {} },
            { "Pitch Rises", "Tension Rise", 2, 1, 5, 1, 0, 4000, true, 5, true, 4, 0, true, 300, 0, 1, 100, {} },
            { "Pitch Rises", "Rise From -12", 2, 1, 0, 1, -12, 1000, true, 3, true, 0, 0, true, 0, 0, 1, 100, {} },
            { "Pitch Rises", "Up & Down", 2, 1, 12, 1, 0, 2000, true, 4, true, 0, 2, true, 0, 0, 1, 100, {} },
            { "Cinematic Effects", "Trailer Stop", 3, 0, 0, 1, 0, 8000, true, 6, true, 3, 0, true, 800, 0, 0, 100, {} },
            { "Cinematic Effects", "Time Freeze", 0, 0.05f, 0, 1, 0, 2000, false, 2, false, 0, 0, false, 0, 1, 0, 100, {} },
            { "Cinematic Effects", "Vinyl Power Down", 3, 0, 0, 1, 0, 1500, false, 2, true, 4, 0, true, 600, 0, 0, 100, {} },
            { "Cinematic Effects", "Slow Reverse Hit", 1, 0.5f, 0, 0.5f, 0, 2000, true, 4, true, 1, 0, true, 800, 0, 0, 100, {} },
            { "Cinematic Effects", "Doom Drop", 2, 1, -24, 1, 0, 3000, false, 2, true, 3, 0, true, 400, 0, 0, 100, {} },
            { "Cinematic Effects", "Dream Slow", 0, 0.6f, 0, 1, 0, 3000, false, 2, true, 3, 0, false, 0, 1, 0, 80, {} },
            { "Cinematic Effects", "Backwards Rise", 1, 1, 0, 0.2f, 0, 2000, true, 4, true, 3, 1, true, 400, 0, 0, 100, {} },
            { "Cinematic Effects", "Hit Pause", 3, 0, 0, 1, 0, 120, false, 2, true, 1, 0, true, 700, 0, 0, 100, {} },
            { "Trap Transitions", "808 Stop 1/4", 3, 0, 0, 1, 0, 500, true, 2, true, 2, 0, true, 300, 0, 0, 100, {} },
            { "Trap Transitions", "Hi-Hat Brake 1/8", 3, 0, 0, 1, 0, 250, true, 1, true, 1, 0, true, 250, 0, 0, 100, {} },
            { "Trap Transitions", "Trap Rewind", 1, 2.0f, 0, 1, 0, 1000, true, 3, true, 2, 0, true, 300, 0, 0, 100, {} },
            { "Trap Transitions", "Pitch Down Bar", 2, 1, -12, 1, 0, 2000, true, 4, true, 4, 0, true, 300, 0, 0, 100, {} },
            { "Trap Transitions", "Drop Stop 1/2", 3, 0, 0, 1, 0, 1000, true, 3, true, 0, 0, true, 500, 0, 0, 100, {} },
            { "Trap Transitions", "Reverse Into Drop", 1, 1, 0, 1, 0, 2000, true, 4, true, 3, 0, true, 1000, 0, 0, 100, {} },
            { "Trap Transitions", "Slowed Section", 0, 0.8f, 0, 1, 0, 500, true, 2, true, 0, 0, false, 0, 1, 0, 100, {} },
            { "Trap Transitions", "Stop Spin Up 1/4", 3, 0, 0, 1, 0, 500, true, 2, true, 2, 0, true, 150, 1, 0, 100, {} },
            { "Boom Bap Effects", "Dusty Stop", 3, 0, 0, 1, 0, 900, false, 2, true, 4, 0, true, 500, 0, 0, 100, {} },
            { "Boom Bap Effects", "Record Drag", 0, 0.85f, 0, 1, 0, 250, false, 2, true, 1, 0, true, 600, 1, 0, 100, {} },
            { "Boom Bap Effects", "Scratch Back", 1, 1.5f, 0, 1.5f, 0, 200, false, 2, true, 1, 0, true, 150, 0, 0, 100, {} },
            { "Boom Bap Effects", "Wobble Down", 2, 1, -2, 1, 0, 500, true, 2, true, 0, 2, true, 0, 0, 0, 100, {} },
            { "Boom Bap Effects", "Tape Warble Slow", 0, 0.9f, 0, 1, 0, 2000, true, 4, true, 3, 2, false, 0, 1, 0, 100, {} },
            { "Boom Bap Effects", "Chop Reverse 1/8", 1, 1, 0, 1, 0, 250, true, 1, true, 1, 0, true, 250, 0, 0, 100, {} },
            { "Boom Bap Effects", "Bar Brake", 3, 0, 0, 1, 0, 2000, true, 4, true, 1, 0, true, 300, 0, 0, 100, {} },
            { "Boom Bap Effects", "Slow Pitch Fall", 2, 1, -7, 1, 0, 4000, true, 5, true, 0, 0, true, 300, 0, 0, 100, {} },
            { "Experimental", "Ping Pong Speed", 0, 0.3f, 0, 1, 0, 1000, true, 3, true, 0, 2, false, 0, 1, 0, 100, {} },
            { "Experimental", "Spin Up From Zero", 3, 0, 0, 1, 0, 800, false, 2, true, 0, 1, true, 400, 0, 0, 100, {} },
            { "Experimental", "Reverse Up +7", 1, 1, 7, 1, 7, 1000, true, 3, false, 0, 0, true, 600, 0, 0, 100, {} },
            { "Experimental", "Glitch Brake", 3, 0, 0, 1, 0, 60, false, 2, true, 1, 0, true, 90, 0, 0, 100, {} },
            { "Experimental", "Elastic", 0, 0.5f, 0, 1, 0, 1000, true, 3, true, 3, 2, false, 0, 1, 0, 100, {} },
            { "Experimental", "Anti Gravity", 2, 1, 24, 1, 0, 200, false, 2, true, 2, 0, true, 600, 0, 1, 100, {} },
            { "Experimental", "Half Reverse No Pitch", 1, 0.5f, 0, 0.5f, 0, 1000, true, 3, false, 1, 0, true, 800, 0, 0, 100, {} },
            { "Experimental", "Melt", 0, 0.15f, 0, 1, 0, 8000, true, 6, false, 4, 0, false, 0, 1, 0, 100, {} },
            { "Custom Ramps", "Stutter Stop", 3, 0, 0, 1, 0, 1000, true, 3, true, 5, 0, true, 300, 0, 0, 100, P { { 0, 0 }, { 0.2f, 0.1f }, { 0.25f, 0.4f }, { 0.45f, 0.45f }, { 0.5f, 0.8f }, { 1, 1 } } },
            { "Custom Ramps", "Double Dip", 0, 0.3f, 0, 1, 0, 2000, true, 4, true, 5, 0, true, 300, 1, 0, 100, P { { 0, 0 }, { 0.3f, 0.75f }, { 0.55f, 0.35f }, { 1, 1 } } },
            { "Custom Ramps", "Late Drop", 3, 0, 0, 1, 0, 2000, true, 4, true, 5, 0, true, 300, 0, 0, 100, P { { 0, 0 }, { 0.7f, 0.1f }, { 1, 1 } } },
            { "Custom Ramps", "Early Drop", 2, 1, -12, 1, 0, 1000, true, 3, true, 5, 0, true, 400, 0, 1, 100, P { { 0, 0 }, { 0.15f, 0.8f }, { 1, 1 } } },
            { "Custom Ramps", "Staircase Down", 2, 1, -12, 1, 0, 2000, true, 4, true, 5, 0, true, 200, 0, 1, 100, P { { 0, 0 }, { 0.24f, 0 }, { 0.26f, 0.33f }, { 0.49f, 0.33f }, { 0.51f, 0.66f }, { 0.74f, 0.66f }, { 0.76f, 1 }, { 1, 1 } } },
            { "Custom Ramps", "Bounce Brake", 3, 0, 0, 1, 0, 1500, false, 2, true, 5, 0, true, 300, 0, 0, 100, P { { 0, 0 }, { 0.4f, 1 }, { 0.6f, 0.6f }, { 0.8f, 1 }, { 1, 1 } } },
            { "Custom Ramps", "Hold & Fall", 0, 0.2f, 0, 1, 0, 2000, true, 4, true, 5, 0, true, 400, 1, 0, 100, P { { 0, 0 }, { 0.6f, 0 }, { 1, 1 } } },
            { "Custom Ramps", "Wave Pitch", 2, 1, -7, 1, 0, 4000, true, 5, true, 5, 0, true, 0, 0, 1, 100, P { { 0, 0 }, { 0.25f, 1 }, { 0.5f, 0 }, { 0.75f, 1 }, { 1, 0.5f } } },
        };
        return p;
    }
}

TapeStopProcessor::TapeStopProcessor()
    : ProcessorBase (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true).withOutput ("Output", juce::AudioChannelSet::stereo(), true), layout(), "TapeStop")
{
    uiScale = 0.8f;
    auto P = [this] (const char* id) { return apvts.getRawParameterValue (id); };
    pMode = P ("mode"); pEngage = P ("engage"); pOneshot = P ("oneshot"); pHold = P ("hold"); pSpeed = P ("speed"); pPitch = P ("pitch");
    pStartSpd = P ("startspd"); pStartPitch = P ("startpitch"); pRamp = P ("ramp"); pRampSync = P ("rampsync"); pSync = P ("sync"); pLink = P ("link");
    pCurve = P ("curve"); pDir = P ("dir"); pPitchMode = P ("pitchmode"); pRelease = P ("release"); pMix = P ("mix"); pOut = P ("output"); pIn = P ("input"); pMidi = P ("midi");
    keepOnPreset = { "engage", "output", "input", "midi" };
    for (auto& tp : tsPresets())
    {
        FactoryPreset f; f.category = tp.cat; f.name = tp.name;
        f.values = { { "mode", (float) tp.mode }, { "speed", tp.speed }, { "pitch", tp.pitch }, { "startspd", tp.startspd }, { "startpitch", tp.startpitch }, { "ramp", tp.ramp },
                     { "sync", tp.sync ? 1.0f : 0.0f }, { "rampsync", (float) tp.rs }, { "link", tp.link ? 1.0f : 0.0f }, { "curve", (float) tp.curve }, { "dir", (float) tp.dir },
                     { "oneshot", tp.oneshot ? 1.0f : 0.0f }, { "hold", tp.hold }, { "release", (float) tp.rel }, { "pitchmode", (float) tp.pm }, { "mix", tp.mix } };
        factory.push_back (std::move (f));
    }
    points = { { 0, 0 }, { 0.5f, 0.5f }, { 1, 1 } };
    loadTsPreset (0);
}

void TapeStopProcessor::loadTsPreset (int i)
{
    if (! juce::isPositiveAndBelow (i, (int) factory.size())) return;
    applyFactory (i); currentProgram = i;
    const auto& tp = tsPresets()[(size_t) i];
    if (! tp.pts.empty()) setPoints (tp.pts);
    else rebuildTable();
}

void TapeStopProcessor::setPoints (const std::vector<ts::Pt>& p)
{
    points = p;
    std::sort (points.begin(), points.end(), [] (auto& a, auto& b) { return a.x < b.x; });
    auto c = apvts.state.getOrCreateChildWithName ("CURVE", nullptr);
    c.removeAllChildren (nullptr);
    for (auto& q : points) { juce::ValueTree v ("P"); v.setProperty ("x", q.x, nullptr); v.setProperty ("y", q.y, nullptr); c.appendChild (v, nullptr); }
    rebuildTable();
}

void TapeStopProcessor::setStateInformation (const void* data, int size)
{
    ProcessorBase::setStateInformation (data, size);
    pointsFromState();
}

void TapeStopProcessor::pointsFromState()
{
    auto c = apvts.state.getChildWithName ("CURVE");
    std::vector<ts::Pt> p;
    for (auto v : c) p.push_back ({ (float) v.getProperty ("x"), (float) v.getProperty ("y") });
    if (p.size() >= 2) points = p;
    rebuildTable();
}

float TapeStopProcessor::curveAt (float x) const
{
    const int c = (int) std::lround (pCurve->load());
    if (c != ts::cCustom || points.size() < 2) return ts::shapeCurve (c, x);
    if (x <= points.front().x) return points.front().y;
    for (size_t i = 1; i < points.size(); ++i)
        if (x <= points[i].x)
        {
            const float d = juce::jmax (1.0e-6f, points[i].x - points[i - 1].x);
            const float f = (x - points[i - 1].x) / d;
            const float s = f * f * (3.0f - 2.0f * f);   // tramo suave entre puntos
            return points[i - 1].y + (points[i].y - points[i - 1].y) * s;
        }
    return points.back().y;
}

void TapeStopProcessor::rebuildTable()
{
    const int next = 1 - tableIdx.load();
    for (int i = 0; i <= 512; ++i) table[next][(size_t) i] = curveAt ((float) i / 512.0f);
    tableIdx.store (next);
}

float TapeStopProcessor::evalTable (float x) const noexcept
{
    const auto& tb = table[tableIdx.load (std::memory_order_relaxed)];
    const float p = juce::jlimit (0.0f, 1.0f, x) * 512.0f;
    const int i = juce::jmin (511, (int) p); const float f = p - (float) i;
    return tb[(size_t) i] + (tb[(size_t) i + 1] - tb[(size_t) i]) * f;
}

void TapeStopProcessor::prepareToPlay (double s, int)
{
    fs = s;
    ringSize = (int) (fs * 40.0);
    for (auto& r : ring) r.assign ((size_t) ringSize, 0.0f);
    wpos = 0; rpos = 0; state = 0; xf = 0; curRate = 1; curSemis = 0;
    for (auto& sh : shifter) sh.prepare (fs);
    for (int c = 0; c < 2; ++c) lp1[c] = lp2[c] = 0;
    render.setSize (2, (int) (fs * 30.0), false, true, true); renderLen = 0; recording = false;
    inG = dbToGain (pIn->load()); outG = dbToGain (pOut->load()); mixG = pMix->load() / 100.0f;
    rebuildTable();
}

void TapeStopProcessor::startEffect()
{
    const bool sync = pSync->load() > 0.5f;
    const double ms = sync ? ts::syncBeats ((int) std::lround (pRampSync->load())) * 60000.0 / juce::jmax (40.0, host.bpm) : (double) pRamp->load();
    tStep = 1.0 / juce::jmax (1.0, ms * 0.001 * fs);
    t = 0; state = 1;
    holdLeft = pHold->load() * 0.001 * fs;
    rpos = (double) wpos - 1.0;
    startRate = 1.0f;
    for (auto& sh : shifter) sh.clear();
    renderPos = 0; recording = true; renderReady = false;
}

void TapeStopProcessor::beginRelease()
{
    state = 3; relT = 0; relStartRate = curRate;
}

void TapeStopProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd;
    const int n = buffer.getNumSamples(), nch = juce::jmin (2, buffer.getNumChannels());
    for (int c = getTotalNumInputChannels(); c < buffer.getNumChannels(); ++c) buffer.clear (c, 0, n);
    if (nch == 0 || ringSize < 2) return;
    host.update (getPlayHead(), n, fs);

    // disparos: parametro ENGAGE, boton de la UI y notas MIDI
    bool engage = pEngage->load() > 0.5f;
    int trigAt = -1, relAt = -1;
    if (pMidi->load() > 0.5f)
        for (const auto m : midi)
        {
            const auto msg = m.getMessage();
            if (msg.isNoteOn())
            {
                const int note = msg.getNoteNumber();
                if (note >= 60 && note <= 63) setParam ("mode", (float) (note - 60));   // C3..D#3 eligen el modo
                midiDown = true; trigAt = m.samplePosition;
            }
            else if (msg.isNoteOff()) { midiDown = false; relAt = m.samplePosition; }
        }
    if (uiTrigger.exchange (false)) { trigAt = 0; uiHeld = true; }
    if (uiRelease.exchange (false)) { relAt = 0; uiHeld = false; }

    const int mode = (int) std::lround (pMode->load()), dir = (int) std::lround (pDir->load());
    const bool link = pLink->load() > 0.5f, oneshot = pOneshot->load() > 0.5f, spinUp = pRelease->load() > 0.5f, tapePitch = pPitchMode->load() < 0.5f;
    const float speedT = mode == ts::kStop ? 0.0f : pSpeed->load(), startS = pStartSpd->load();
    const float pitchT = pPitch->load(), startP = pStartPitch->load();
    const float inT = dbToGain (pIn->load()), outT = dbToGain (pOut->load() <= -59.9f ? -150.0f : pOut->load()), mixT = pMix->load() / 100.0f;
    const float sm = 1.0f - std::exp (-1.0f / (float) (0.02 * fs)), xfStep = (float) (1.0 / (0.012 * fs));
    float* io[2] = { buffer.getWritePointer (0), buffer.getWritePointer (nch > 1 ? 1 : 0) };

    for (int i = 0; i < n; ++i)
    {
        // eventos
        const bool paramEdge = engage && ! engagedPrev;
        const bool paramFall = ! engage && engagedPrev;
        if (i == 0) engagedPrev = engage;
        if (i == trigAt || (i == 0 && paramEdge)) startEffect();
        if ((i == relAt || (i == 0 && paramFall)) && (state == 1 || state == 2) && ! oneshot) beginRelease();

        inG += (inT - inG) * sm; outG += (outT - outG) * sm; mixG += (mixT - mixG) * sm;
        float in[2]; for (int c = 0; c < 2; ++c) in[c] = io[c < nch ? c : 0][i] * inG;
        for (int c = 0; c < 2; ++c) ring[c][(size_t) wpos] = in[c];

        // valor de la curva
        float prog = 0.0f;
        if (state == 1)
        {
            t += tStep;
            float tt = (float) juce::jmin (1.0, t);
            if (dir == 1) tt = 1.0f - tt;
            else if (dir == 2) tt = tt < 0.5f ? tt * 2.0f : 2.0f - tt * 2.0f;
            prog = evalTable (tt);
            if (t >= 1.0) { state = 2; if (dir == 2 && mode == ts::kPitch) holdLeft = 0; }
        }
        else if (state == 2) { prog = dir == 1 ? evalTable (0.0f) : (dir == 2 ? evalTable (0.0f) : evalTable (1.0f)); if (oneshot && (holdLeft -= 1.0) <= 0) beginRelease(); else if (! oneshot && ! engage && ! midiDown && ! uiHeld) beginRelease(); }

        float targetRate = 1.0f, semis = 0.0f; bool reverse = false;
        if (state == 1 || state == 2)
        {
            if (mode == ts::kPitch) { semis = startP + (pitchT - startP) * prog; targetRate = tapePitch && semis < 0 ? std::pow (2.0f, semis / 12.0f) : 1.0f; }
            else
            {
                targetRate = startS + (speedT - startS) * prog;
                reverse = mode == ts::kReverse;
                semis = link ? 0.0f : pitchT;
            }
            curRate = targetRate; curSemis = semis;
        }
        else if (state == 3)
        {
            // volver: salto (cruce) o arranque de cinta (spin up) y despues cruce al vivo
            const double relDur = spinUp && mode != ts::kPitch ? juce::jmax (0.08, (1.0 / juce::jmax (1e-9, tStep)) / fs * 0.5) : 0.0;
            relT += 1.0 / fs;
            if (relDur > 0 && relT < relDur) { const float f = ts::shapeCurve (ts::cSmooth, (float) (relT / relDur)); curRate = relStartRate + (1.0f - relStartRate) * f; reverse = false; }
            else { curRate = 1.0f; reverse = false; }
            curSemis *= 0.999f;
            targetRate = curRate; semis = curSemis;
        }
        const bool effectOn = state == 1 || state == 2 || (state == 3 && relT < (spinUp && mode != ts::kPitch ? juce::jmax (0.08, (1.0 / juce::jmax (1e-9, tStep)) / fs * 0.5) : 0.0));
        xf = effectOn ? juce::jmin (1.0f, xf + xfStep) : juce::jmax (0.0f, xf - xfStep);
        if (state == 3 && xf <= 0.0f) { state = 0; curRate = 1; curSemis = 0; if (recording) { recording = false; renderLen = renderPos; renderReady = renderPos > 0; } }

        float wet[2] = { in[0], in[1] };
        if (state != 0 || xf > 0.0f)
        {
            // cabezal de lectura de velocidad variable
            const bool pitchDigital = mode == ts::kPitch && ! (tapePitch && semis < 0);
            if (! pitchDigital)
            {
                const float r = reverse ? -curRate : curRate;
                if (mode == ts::kPitch && state != 3) rpos += r; else rpos += r;
                if (rpos > (double) wpos) rpos = (double) wpos;           // nunca adelante del vivo
                double back = (double) wpos - rpos; if (back > ringSize - 8) rpos = (double) wpos - (ringSize - 8);
                double pos = rpos; while (pos < 0) pos += ringSize;
                const int i1 = (int) pos; const float fr = (float) (pos - i1);
                for (int c = 0; c < 2; ++c)
                {
                    auto at = [&] (int k) { return ring[c][(size_t) ((k % ringSize + ringSize) % ringSize)]; };
                    const float y0 = at (i1 - 1), y1 = at (i1), y2 = at (i1 + 1), y3 = at (i1 + 2);
                    const float c1 = 0.5f * (y2 - y0), c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3, c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
                    wet[c] = ((c3 * fr + c2) * fr + c1) * fr + y1;
                }
                // la cinta lenta pierde agudos y se apaga al llegar a cero
                const float ar = std::abs (curRate);
                const float cut = (float) std::exp (-2.0 * juce::MathConstants<double>::pi * juce::jlimit (60.0, fs * 0.45, 18000.0 * std::pow ((double) juce::jlimit (0.0f, 1.0f, ar), 0.8)) / fs);
                const float g = juce::jlimit (0.0f, 1.0f, ar / 0.035f);
                for (int c = 0; c < 2; ++c) { lp1[c] = wet[c] + cut * (lp1[c] - wet[c]); lp2[c] = lp1[c] + cut * (lp2[c] - lp1[c]); wet[c] = (ar < 0.98f ? lp2[c] : wet[c]) * (g * g * (3.0f - 2.0f * g)); }
                if (! link && mode != ts::kPitch)   // sin LINK: la afinacion se corrige y se aplica la perilla PITCH
                {
                    const float ratio = juce::jlimit (0.25f, 4.0f, (1.0f / juce::jmax (0.25f, ar)) * std::pow (2.0f, semis / 12.0f));
                    for (int c = 0; c < 2; ++c) wet[c] = shifter[c].process (wet[c], ratio);
                }
            }
            else
            {
                rpos = (double) wpos;
                const float ratio = std::pow (2.0f, semis / 12.0f);
                for (int c = 0; c < 2; ++c) wet[c] = shifter[c].process (in[c], ratio);
            }
            for (int c = 0; c < 2; ++c) wet[c] = in[c] + (wet[c] - in[c]) * xf;
        }
        else { rpos = (double) wpos; for (int c = 0; c < 2; ++c) shifter[c].process (in[c], 1.0f); }

        for (int c = 0; c < nch; ++c)
        {
            float y = (in[c] + (wet[c] - in[c]) * mixG) * outG;
            if (std::abs (y) > 0.9f) y = std::copysign (0.9f + 0.1f * std::tanh ((std::abs (y) - 0.9f) / 0.1f), y);   // sin clip
            io[c][i] = y;
        }
        if (recording && renderPos < render.getNumSamples()) { for (int c = 0; c < 2; ++c) render.setSample (c, renderPos, io[c < nch ? c : 0][i]); ++renderPos; }
        if (++wpos >= ringSize) wpos = 0;
        // vista de la forma de onda
        ovAcc = juce::jmax (ovAcc, std::abs (in[0]) + std::abs (in[1]));
        if (++ovCnt >= 96) { const int op = ovPos.load (std::memory_order_relaxed); overview[(size_t) op].store (ovAcc * 0.5f, std::memory_order_relaxed); ovPos.store ((op + 1) % ovSize); ovAcc = 0; ovCnt = 0; }
    }
    rateNow = state == 0 ? 1.0f : (mode == ts::kReverse && state != 3 ? -curRate : curRate);
    valueNow = mode == ts::kPitch ? curSemis : curRate;
    stage = state; active = state != 0;
    progress = state == 1 ? (float) juce::jmin (1.0, t) : (state == 0 ? 0.0f : 1.0f);
}

juce::File TapeStopProcessor::writeRender()
{
    const int len = renderLen.load();
    if (len <= 0) return {};
    auto dir = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("zerofive").getChildFile ("TAPE STOP Renders");
    dir.createDirectory();
    auto f = dir.getChildFile ("TapeStop_" + juce::Time::getCurrentTime().formatted ("%Y%m%d_%H%M%S") + ".wav");
    juce::WavAudioFormat wav;
    std::unique_ptr<juce::AudioFormatWriter> w (wav.createWriterFor (new juce::FileOutputStream (f), fs, 2, 24, {}, 0));
    if (w == nullptr) return {};
    w->writeFromAudioSampleBuffer (render, 0, len);
    return f;
}

juce::AudioProcessorEditor* TapeStopProcessor::createEditor() { return new TapeStopEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new TapeStopProcessor(); }
