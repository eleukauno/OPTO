#include "Processor.h"
#include "Editor.h"

using namespace ab;

#include "presets.inc"

namespace ab
{
    struct LayerSnap
    {
        float v[numLP] {};
        bool enabled = false;
        float gainL = 0, gainR = 0;   // volumen + paneo de la capa (suavizados)
        float sendD = 0, sendR = 0;
        const Instrument* inst = nullptr;
        int root = 60;
    };
    struct Snap
    {
        LayerSnap L[3];
        float moff[numMacroTargets] {};
        int polyMode = 0; float glideMs = 0, bendRange = 2, velSens = 0.7f;
        float wobble = 0;     // semitonos de vibrato global (macro / rueda)
        float cutAdd = 0;     // octavas extra de cutoff (rueda / aftertouch)
        FxParams fx;
        bool seqOn = false; int seqDest = 0; float seqDepth = 0;
        double bpm = 120;
    };

    inline float fsin (float t)
    {
        const float x = t * 2.0f - 1.0f;
        float y = 4.0f * x * (1.0f - std::abs (x));
        y = 0.225f * (y * std::abs (y) - y) + y;
        return -y;
    }
    inline float osc (int wave, float& ph, float dt, float pw, juce::uint32& seed)
    {
        const float t = ph; float y;
        switch (wave)
        {
            case 1: case 4: { const float w = wave == 1 ? 0.5f : pw; y = (t < w ? 1.0f : -1.0f) + zf::polyBlep (t, dt); float t2 = t + 1.0f - w; if (t2 >= 1.0f) t2 -= 1.0f; y -= zf::polyBlep (t2, dt); break; }
            case 2: y = 4.0f * std::abs (t - 0.5f) - 1.0f; break;
            case 3: y = fsin (t); break;
            case 6: seed = seed * 1664525u + 1013904223u; y = (float) ((int) (seed >> 9) - 4194304) / 4194304.0f; break;
            default: y = 2.0f * t - 1.0f - zf::polyBlep (t, dt); break;   // saw / supersaw
        }
        ph += dt; if (ph >= 1.0f) ph -= 1.0f;
        return y;
    }
    inline float readSmp (const std::vector<float>& d, double pos)
    {
        const int N = (int) d.size(); const int i = (int) pos; const float f = (float) (pos - i);
        auto at = [&] (int k) { return d[(size_t) juce::jlimit (0, N - 1, k)]; };
        const float xm1 = at (i - 1), x0 = at (i), x1 = at (i + 1), x2 = at (i + 2);
        const float c1 = 0.5f * (x1 - xm1), c2 = xm1 - 2.5f * x0 + 2.0f * x1 - 0.5f * x2, c3 = 0.5f * (x2 - xm1) + 1.5f * (x0 - x1);
        return ((c3 * f + c2) * f + c1) * f + x0;
    }
    inline float lfoWave (int w, double ph, float rnd, float rndNext)
    {
        switch (w)
        {
            case 1: return (float) (ph < 0.5 ? 4 * ph - 1 : 3 - 4 * ph);
            case 2: return (float) (2 * ph - 1);
            case 3: return (float) (1 - 2 * ph);
            case 4: return ph < 0.5 ? 1.0f : -1.0f;
            case 5: return std::round (rnd * 4.0f) / 4.0f;
            case 6: return rnd + (rndNext - rnd) * 0.0f;
            default: return (float) std::sin (juce::MathConstants<double>::twoPi * ph);
        }
    }
    inline float msToCoef (float ms, double fs) { return (float) std::exp (-6.9 / (juce::jmax (1.0, (double) ms) * 0.001 * fs)); }
}

zf::Layout AbyssProcessor::layout() { return ab::makeLayout(); }

AbyssProcessor::AbyssProcessor()
    : SynthBase (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true), layout(), "HustleAbyss")
{
    uiScale = 0.8f;
    for (int l = 0; l < 3; ++l) for (int k = 0; k < numLP; ++k) { lp[(size_t) l][(size_t) k] = apvts.getRawParameterValue (L (l, lpName (k))); jassert (lp[(size_t) l][(size_t) k] != nullptr); }
    auto P = [this] (const juce::String& id) { auto* r = apvts.getRawParameterValue (id); jassert (r != nullptr); return r; };
    gp.master = P ("master"); gp.voices = P ("voices"); gp.polyMode = P ("polyMode"); gp.glide = P ("glide"); gp.bend = P ("bend"); gp.velSens = P ("velSens");
    gp.mwDest = P ("mwDest"); gp.pitchWheel = P ("pitchWheel"); gp.modWheel = P ("modWheel");
    for (int f = 0; f < numFx; ++f) { gp.fxOn[f] = P (fxIds()[f] + "_on"); gp.fxMix[f] = P (fxIds()[f] + "_mix"); gp.fxOut[f] = P (fxIds()[f] + "_out"); }
    gp.distDrive = P ("dist_drive"); gp.distTone = P ("dist_tone"); gp.satAmount = P ("sat_amount"); gp.tapeDrive = P ("tape_drive"); gp.tapeWow = P ("tape_wow");
    gp.crushBits = P ("crush_bits"); gp.crushRate = P ("crush_rate"); gp.chRate = P ("chorus_rate"); gp.chDepth = P ("chorus_depth");
    gp.phRate = P ("phaser_rate"); gp.phDepth = P ("phaser_depth"); gp.phFb = P ("phaser_fb"); gp.flRate = P ("flanger_rate"); gp.flDepth = P ("flanger_depth"); gp.flFb = P ("flanger_fb");
    gp.dlyDiv = P ("delay_div"); gp.dlyFb = P ("delay_fb"); gp.dlyTone = P ("delay_tone"); gp.ppDiv = P ("pingpong_div"); gp.ppFb = P ("pingpong_fb");
    gp.rvSize = P ("reverb_size"); gp.rvDamp = P ("reverb_damp"); gp.widthAmt = P ("width_amount"); gp.eqLow = P ("eq_low"); gp.eqMid = P ("eq_mid"); gp.eqMidF = P ("eq_midf"); gp.eqHigh = P ("eq_high");
    gp.compThr = P ("comp_thr"); gp.compRatio = P ("comp_ratio"); gp.trAtk = P ("trans_attack"); gp.trSus = P ("trans_sustain");
    for (int m = 0; m < 4; ++m)
    {
        gp.mVal[m] = P ("m" + juce::String (m + 1));
        for (int k = 0; k < 3; ++k) { gp.mT[m][k] = P ("m" + juce::String (m + 1) + "t" + juce::String (k + 1)); gp.mA[m][k] = P ("m" + juce::String (m + 1) + "a" + juce::String (k + 1)); }
    }
    gp.arpOn = P ("arp_on"); gp.arpMode = P ("arp_mode"); gp.arpOct = P ("arp_oct"); gp.arpRate = P ("arp_rate"); gp.arpGate = P ("arp_gate"); gp.arpSwing = P ("arp_swing"); gp.arpVel = P ("arp_vel"); gp.arpLatch = P ("arp_latch");
    gp.seqOn = P ("seq_on"); gp.seqDest = P ("seq_dest"); gp.seqRate = P ("seq_rate"); gp.seqSwing = P ("seq_swing"); gp.seqDepth = P ("seq_depth"); gp.seqAccent = P ("seq_accent"); gp.seqLen = P ("seq_len"); gp.seqGlide = P ("seq_glide");
    for (int i = 0; i < 16; ++i) { gp.seqV[i] = P ("seq_v" + juce::String (i)); gp.seqG[i] = P ("seq_g" + juce::String (i)); gp.seqA[i] = P ("seq_a" + juce::String (i)); }
    for (int i = 0; i < numFx; ++i) fxOrder[(size_t) i] = i;
    for (auto& m : macroCC) m = -1;
    for (auto& m : macroCCValue) m = 0.0f;
    keepOnPreset.addArray ({ "voices", "pitchWheel", "modWheel", "bend" });   // el master es el nivel de cada preset (nivelado)
    // presets de fabrica (texto compacto: categoria|nombre|tags|descripcion|id=valor;...)
    for (auto* line : abyssPresetLines)
    {
        auto parts = juce::StringArray::fromTokens (line, "|", "");
        if (parts.size() < 5) continue;
        zf::FactoryPreset fp; fp.category = parts[0]; fp.name = parts[1];
        for (auto& kv : juce::StringArray::fromTokens (parts[4], ";", ""))
        {
            const auto id = kv.upToFirstOccurrenceOf ("=", false, false);
            if (id.isNotEmpty() && apvts.getParameter (id) != nullptr) fp.values.push_back ({ id, kv.fromFirstOccurrenceOf ("=", false, false).getFloatValue() });
        }
        factory.push_back (fp);
        meta.push_back ({ parts[2], parts[3] });
    }
    if (! factory.empty()) { applyFactory (0); }
    requestSamplesForCurrent();
    startTimerHz (5);
}

void AbyssProcessor::prepareToPlay (double s, int block)
{
    fs = s; maxBlock = juce::jmax (64, block);
    bus.setSize (2, maxBlock); sendDBus.setSize (2, maxBlock); sendRBus.setSize (2, maxBlock);
    arpOut.ensureSize (4096);
    held.reserve (128); heldOrder.reserve (128); monoStack.reserve (128); arpOff.reserve (128); arpSounding.reserve (128); physDown.reserve (128);
    rack.prepare (fs, maxBlock);
    rack.loadIR (idx ("conv_ir"), true); lastConvIr = idx ("conv_ir");
    for (auto& v : voices) { v = Voice(); }
    keyboard.reset();
}

juce::StringArray AbyssProcessor::categories() const
{
    juce::StringArray c; for (auto& f : factory) c.addIfNotAlreadyThere (f.category); return c;
}

void AbyssProcessor::requestSamplesForCurrent()
{
    for (int l = 0; l < 3; ++l)
    {
        const int src = idx (L (l, "src"));
        if (src >= 1) bank.request (idx (L (l, "smp")));
    }
}

void AbyssProcessor::loadPreset (int i)
{
    if (! juce::isPositiveAndBelow (i, (int) factory.size())) return;
    fadeRequest = true;
    applyFactory (i);
    // los samples que use: a generar ya mismo (en el hilo del banco)
    requestSamplesForCurrent();
    addRecent (factory[(size_t) i].name);
}

void AbyssProcessor::addRecent (const juce::String& name)
{
    juce::StringArray r; r.addLines (recentFile().loadFileAsString()); r.removeEmptyStrings();
    r.removeString (name); r.insert (0, name); while (r.size() > 20) r.remove (r.size() - 1);
    recentFile().replaceWithText (r.joinIntoString ("\n"));
}

void AbyssProcessor::loadUserSample (int layer, const juce::File& f)
{
    bank.requestUser (layer, f);
    setParam (L (layer, "smp"), (float) userInstrument);
    if (idx (L (layer, "src")) == 0) setParam (L (layer, "src"), 1.0f);
}

void AbyssProcessor::setFxOrder (const std::array<int, numFx>& o) { for (int i = 0; i < numFx; ++i) fxOrder[(size_t) i] = o[(size_t) i]; }

void AbyssProcessor::timerCallback()
{
    // cosas que no pueden pasar en el hilo de audio: respuesta de impulso nueva y samples a generar
    const int ir = idx ("conv_ir");
    if (ir != lastConvIr) { rack.loadIR (ir); lastConvIr = ir; }
    requestSamplesForCurrent();
    // las macros con CC aprendido se reflejan en el parametro (para verlo y automatizarlo)
    for (int m = 0; m < 4; ++m)
        if (macroCC[(size_t) m].load() >= 0)
        {
            const float v = macroCCValue[(size_t) m].load() * 100.0f;
            if (std::abs (v - val ("m" + juce::String (m + 1))) > 0.5f) setParam ("m" + juce::String (m + 1), v);
        }
}

void AbyssProcessor::getStateInformation (juce::MemoryBlock& d)
{
    auto& st = apvts.state;
    juce::StringArray o; for (auto& x : fxOrder) o.add (juce::String (x.load()));
    st.setProperty ("fxOrder", o.joinIntoString (","), nullptr);
    for (int l = 0; l < 3; ++l) st.setProperty ("userSample" + juce::String (l), bank.userPath (l).getFullPathName(), nullptr);
    for (int m = 0; m < 4; ++m) st.setProperty ("macroCC" + juce::String (m), macroCC[(size_t) m].load(), nullptr);
    ProcessorBase::getStateInformation (d);
}

void AbyssProcessor::setStateInformation (const void* data, int size)
{
    ProcessorBase::setStateInformation (data, size);
    auto& st = apvts.state;
    auto o = juce::StringArray::fromTokens (st.getProperty ("fxOrder").toString(), ",", "");
    if (o.size() == numFx)
    {
        std::array<int, numFx> ord; std::array<bool, numFx> seen {}; bool ok = true;
        for (int i = 0; i < numFx; ++i) { ord[(size_t) i] = juce::jlimit (0, numFx - 1, o[i].getIntValue()); ok &= ! seen[(size_t) ord[(size_t) i]]; seen[(size_t) ord[(size_t) i]] = true; }
        if (ok) setFxOrder (ord);
    }
    for (int l = 0; l < 3; ++l)
    {
        const juce::String path = st.getProperty ("userSample" + juce::String (l)).toString();
        if (path.isNotEmpty()) bank.requestUser (l, juce::File (path));   // si falta, el banco deja un mensaje de error (no se cuelga)
    }
    for (int m = 0; m < 4; ++m) macroCC[(size_t) m] = (int) st.getProperty ("macroCC" + juce::String (m), -1);
    fadeRequest = true;
    requestSamplesForCurrent();
}

// ------------------------------------------------------------------ voces
void AbyssProcessor::startVoice (Voice& v, int note, float vel, bool retrig)
{
    v.note = note; v.vel = vel; v.gate = true; v.sustained = false; v.age = ++ageCounter;
    const float glide = F (gp.glide);
    if (! retrig) { v.pitchTarget = (float) note; return; }
    v.pitchTarget = (float) note;
    v.pitch = glide > 0.5f ? lastPitch : (float) note;
    for (int l = 0; l < 3; ++l)
    {
        auto& lv = v.lv[(size_t) l];
        const auto& P = lp[(size_t) l];
        const int phaseMode = (int) P[pPhase]->load();
        juce::Random r ((juce::int64) (ageCounter * 31 + l * 7 + note));
        for (int u = 0; u < 7; ++u)
        {
            if (phaseMode == 1) { lv.ph1[u] = 0; lv.ph2[u] = 0; }
            else if (phaseMode == 2) { lv.ph1[u] = r.nextFloat(); lv.ph2[u] = r.nextFloat(); }
            lv.uniVar[u] = (r.nextFloat() - 0.5f) * 2.0f;
        }
        if (phaseMode == 1) lv.subPh = 0;
        lv.seed = (juce::uint32) (12345 + ageCounter * 977 + l);
        lv.amp.on(); lv.fenv.on();
        if (lv.amp.v > 0.0f && lv.amp.stage == 1) {}   // re-disparo suave desde el nivel actual
        for (int k = 0; k < 2; ++k)
        {
            const bool rt = P[k == 0 ? pL1Retrig : pL2Retrig]->load() > 0.5f;
            const double phase = P[k == 0 ? pL1Phase : pL2Phase]->load() / 360.0;
            lv.lph[k] = rt ? phase : std::fmod (globalLfo[l][k] + phase, 1.0);
            lv.lrand[k] = r.nextFloat() * 2 - 1; lv.lrandNext[k] = r.nextFloat() * 2 - 1;
        }
        lv.lfade = 0;
        // sample
        const int smp = (int) P[pSmp]->load();
        lv.inst = smp == userInstrument ? bank.user (l) : bank.get (smp);
        lv.zone = lv.inst ? lv.inst->pick (note + ((int) P[pOct]->load() - 3) * 12, vel) : nullptr;
        if (lv.zone)
        {
            const double len = (double) lv.zone->data.size();
            float st = P[pSmpStart]->load() / 100.0f;
            const int d1 = (int) P[pL1Dest]->load(), d2 = (int) P[pL2Dest]->load();
            if (d1 == 7) st += P[pL1Depth]->load() / 100.0f * 0.5f * (0.5f + 0.5f * lfoWave ((int) P[pL1W]->load(), lv.lph[0], lv.lrand[0], lv.lrandNext[0]));
            if (d2 == 7) st += P[pL2Depth]->load() / 100.0f * 0.5f * (0.5f + 0.5f * lfoWave ((int) P[pL2W]->load(), lv.lph[1], lv.lrand[1], lv.lrandNext[1]));
            st = juce::jlimit (0.0f, 0.95f, st);
            const double en = juce::jmax (st * len + 64, P[pSmpEnd]->load() / 100.0 * len);
            lv.smpPos = (P[pSmpRev]->load() > 0.5f) ? en - 1 : st * len;
            lv.smpDone = false;
        }
        else lv.smpDone = true;
        for (auto& f : lv.svf) f.reset();
        for (auto& z : lv.lad) z = 0;
        lv.ladFb = 0;
    }
    lastPitch = (float) note;
}

void AbyssProcessor::noteOn (int note, float vel)
{
    const int mode = I (gp.polyMode);
    if (mode > 0)
    {
        auto& v = voices[0];
        monoStack.erase (std::remove (monoStack.begin(), monoStack.end(), note), monoStack.end());
        monoStack.push_back (note);
        const bool legato = mode == 2 && v.gate && v.active();
        if (legato) { v.note = note; v.pitchTarget = (float) note; v.vel = vel; lastPitch = (float) note; }
        else
        {
            if (v.active() && v.killing == 0 && ! v.gate) { lastPitch = v.pitch; }
            const float keep = v.pitch;
            startVoice (v, note, vel, true);
            if (F (gp.glide) > 0.5f && v.active()) v.pitch = keep;
        }
        return;
    }
    static const int vmax[] = { 8, 16, 32, 64 };
    const int nv = vmax[juce::jlimit (0, 3, I (gp.voices))];
    // la misma nota otra vez: reusa la voz
    for (int i = 0; i < nv; ++i) if (voices[i].note == note && voices[i].active() && voices[i].killing == 0) { startVoice (voices[i], note, vel, true); return; }
    for (int i = 0; i < nv; ++i) if (! voices[i].active() && voices[i].killing == 0) { startVoice (voices[i], note, vel, true); return; }
    // robo: primero las soltadas mas viejas, si no la mas vieja (con fundido corto para no hacer click)
    Voice* best = nullptr;
    for (int i = 0; i < nv; ++i) if (! voices[i].gate && voices[i].killing == 0 && (! best || voices[i].age < best->age)) best = &voices[i];
    if (! best) for (int i = 0; i < nv; ++i) if (voices[i].killing == 0 && (! best || voices[i].age < best->age)) best = &voices[i];
    if (! best) return;
    best->killing = 96; best->pendNote = note; best->pendVel = vel; best->pendRetrig = true;
}

void AbyssProcessor::noteOff (int note)
{
    const int mode = I (gp.polyMode);
    if (mode > 0)
    {
        auto& v = voices[0];
        monoStack.erase (std::remove (monoStack.begin(), monoStack.end(), note), monoStack.end());
        if (v.note != note) return;
        if (! monoStack.empty()) { const int back = monoStack.back(); v.note = back; v.pitchTarget = (float) back; lastPitch = (float) back; return; }
        if (sustainPedal) { v.sustained = true; return; }
        v.gate = false; for (auto& lv : v.lv) { lv.amp.off(); lv.fenv.off(); }
        return;
    }
    for (auto& v : voices)
    {
        if (v.pendNote == note) v.pendNote = -1;
        if (v.note == note && v.gate)
        {
            if (sustainPedal) { v.sustained = true; continue; }
            v.gate = false; for (auto& lv : v.lv) { lv.amp.off(); lv.fenv.off(); }
        }
    }
}

void AbyssProcessor::allOff (bool hard)
{
    for (auto& v : voices)
    {
        v.gate = false; v.pendNote = -1;
        for (auto& lv : v.lv) { if (hard) { lv.amp.kill(); lv.fenv.kill(); } else { lv.amp.off(); lv.fenv.off(); } }
        if (hard) { v.killing = 0; v.note = -1; }
    }
    monoStack.clear();
}

// ------------------------------------------------------------------ arpegiador
void AbyssProcessor::handleArp (juce::MidiBuffer& in, int n, double beat0, double bps, bool running)
{
    arpOut.clear();
    const bool latch = B (gp.arpLatch);
    for (const auto m : in)
    {
        const auto msg = m.getMessage();
        if (msg.isNoteOn())
        {
            const int nt = msg.getNoteNumber();
            if (latch && latchedRelease) { held.clear(); heldOrder.clear(); latchedRelease = false; }
            if (std::find (held.begin(), held.end(), nt) == held.end()) { held.push_back (nt); heldOrder.push_back (nt); }
            physDown.push_back (nt);
            heldVel[(size_t) nt] = msg.getFloatVelocity();
            std::sort (held.begin(), held.end());
        }
        else if (msg.isNoteOff())
        {
            const int nt = msg.getNoteNumber();
            physDown.erase (std::remove (physDown.begin(), physDown.end(), nt), physDown.end());
            if (! latch) { held.erase (std::remove (held.begin(), held.end(), nt), held.end()); heldOrder.erase (std::remove (heldOrder.begin(), heldOrder.end(), nt), heldOrder.end()); }
            else if (physDown.empty()) latchedRelease = true;
        }
        else arpOut.addEvent (msg, m.samplePosition);   // CC, bend, etc. pasan
    }
    const double len = divBeats (I (gp.arpRate));
    const double beat1 = beat0 + n * bps;
    // apagar notas cuyo gate termino
    for (size_t i = 0; i < arpOff.size();)
    {
        if (arpOff[i].second < beat1)
        {
            const int t = juce::jlimit (0, n - 1, (int) ((arpOff[i].second - beat0) / bps));
            arpOut.addEvent (juce::MidiMessage::noteOff (1, arpOff[i].first), t);
            arpSounding.erase (std::remove (arpSounding.begin(), arpSounding.end(), arpOff[i].first), arpSounding.end());
            arpOff.erase (arpOff.begin() + (long) i);
        }
        else ++i;
    }
    if (held.empty())
    {
        for (int s : arpSounding) arpOut.addEvent (juce::MidiMessage::noteOff (1, s), 0);
        arpSounding.clear(); arpOff.clear(); arpIndex = 0; arpDir = 1; arpNextBeat = -1;
        return;
    }
    juce::ignoreUnused (running);
    if (arpNextBeat < 0) arpNextBeat = std::ceil (beat0 / len - 1e-9) * len;   // arranca en el proximo paso de la grilla
    const int octs = I (gp.arpOct) + 1, mode = I (gp.arpMode);
    const float swing = F (gp.arpSwing) / 100.0f, gate = F (gp.arpGate) / 100.0f;
    std::vector<int> pattern;
    const auto& src = mode == 5 ? heldOrder : held;
    for (int o = 0; o < octs; ++o) for (int nt : src) pattern.push_back (nt + 12 * o);
    int guard = 0;
    while (guard++ < 64)
    {
        const long stepNo = (long) std::llround (arpNextBeat / len);
        const double at = arpNextBeat + ((stepNo % 2) ? swing * len * 0.5 : 0.0);
        if (at >= beat1) break;
        if (at >= beat0 - 1e-9)
        {
            const int t = juce::jlimit (0, n - 1, (int) ((at - beat0) / bps));
            std::vector<int> notesNow;
            const int P = (int) pattern.size();
            if (mode == 4) notesNow = src;   // acorde
            else
            {
                int idxp = 0;
                switch (mode)
                {
                    case 1: idxp = P - 1 - (arpIndex % P); break;
                    case 2: { const int cyc = juce::jmax (1, 2 * P - 2); const int k = arpIndex % cyc; idxp = k < P ? k : cyc - k; break; }
                    case 3: { juce::Random r ((juce::int64) (stepNo * 7919)); idxp = r.nextInt (P); break; }
                    default: idxp = arpIndex % P; break;
                }
                notesNow.push_back (pattern[(size_t) juce::jlimit (0, P - 1, idxp)]);
            }
            const int vmode = I (gp.arpVel);
            for (int nt : notesNow)
            {
                int base = juce::jlimit (0, 127, nt); while (base >= 12 && heldVel[(size_t) base] <= 0.0f) base -= 12;
                float v = heldVel[(size_t) base];
                if (v <= 0) v = 0.8f;
                switch (vmode)
                {
                    case 1: v = 0.8f; break;
                    case 2: v = (arpIndex % 3 == 0) ? 1.0f : 0.62f; break;
                    case 3: v = (arpIndex % 4 == 0) ? 1.0f : 0.62f; break;
                    case 4: v = 0.45f + 0.55f * (float) (arpIndex % 8) / 7.0f; break;
                    case 5: v = 1.0f - 0.55f * (float) (arpIndex % 8) / 7.0f; break;
                    default: break;
                }
                if (std::find (arpSounding.begin(), arpSounding.end(), nt) != arpSounding.end())
                {
                    arpOut.addEvent (juce::MidiMessage::noteOff (1, nt), t);
                    arpOff.erase (std::remove_if (arpOff.begin(), arpOff.end(), [nt] (const std::pair<int, double>& p) { return p.first == nt; }), arpOff.end());
                }
                else arpSounding.push_back (nt);
                arpOut.addEvent (juce::MidiMessage::noteOn (1, juce::jlimit (0, 127, nt), juce::jlimit (0.05f, 1.0f, v)), t);
                arpOff.push_back ({ nt, at + len * gate });
            }
            ++arpIndex;
        }
        arpNextBeat += len;
    }
}

// ------------------------------------------------------------------ render de las voces
void AbyssProcessor::render (int start, int n, const Snap& s)
{
    float* bl = bus.getWritePointer (0, start); float* br = bus.getWritePointer (1, start);
    float* dl = sendDBus.getWritePointer (0, start); float* dr = sendDBus.getWritePointer (1, start);
    float* rl = sendRBus.getWritePointer (0, start); float* rr = sendRBus.getWritePointer (1, start);
    const float glideK = s.glideMs > 0.5f ? (float) std::exp (-n / (s.glideMs * 0.001 * fs * 0.35)) : 0.0f;
    // LFOs globales (para los que no se re-disparan) y vibrato
    for (int l = 0; l < 3; ++l) for (int k = 0; k < 2; ++k)
    {
        const auto& v = s.L[l].v;
        const bool sync = v[k == 0 ? pL1Sync : pL2Sync] > 0.5f;
        const double rate = sync ? s.bpm / 60.0 / divBeats ((int) v[k == 0 ? pL1Div : pL2Div]) : v[k == 0 ? pL1Rate : pL2Rate] * std::pow (2.0, s.moff[12] * 3.0);
        globalLfo[l][k] = std::fmod (globalLfo[l][k] + rate * n / fs, 1.0);
    }
    wobblePh += (float) (5.3 * n / fs); if (wobblePh > 1) wobblePh -= 1;
    const float wob = s.wobble * fsin (wobblePh);
    float seqPitch = 0, seqCut = 0, seqVol = 1, seqPan = 0, seqMix = 0, seqRev = 0;
    if (s.seqOn)
    {
        switch (s.seqDest)
        {
            case 0: seqCut = seqValue * s.seqDepth * 4.0f; break;
            case 1: seqPitch = std::round (seqValue * s.seqDepth * 12.0f); break;
            case 2: seqVol = juce::jlimit (0.0f, 1.0f, 1.0f - s.seqDepth * (1.0f - (seqValue + 1.0f) * 0.5f)); break;
            case 3: seqPan = seqValue * s.seqDepth; break;
            case 4: seqMix = seqValue * s.seqDepth * 0.5f; break;
            case 5: seqRev = seqValue * s.seqDepth; break;
        }
        seqVol *= seqAccent;
    }
    int act = 0;
    for (auto& v : voices)
    {
        if (! v.active() && v.killing == 0) continue;
        ++act;
        v.pitch = v.pitchTarget + (v.pitch - v.pitchTarget) * glideK;
        float killGain = 1.0f, killStep = 0.0f;
        if (v.killing > 0) { killGain = v.killing / 96.0f; killStep = juce::jmin (killGain, n / 96.0f); }
        for (int l = 0; l < 3; ++l)
        {
            const auto& ls = s.L[l];
            auto& lv = v.lv[(size_t) l];
            if (! ls.enabled || ! lv.active()) continue;
            const float* P = ls.v;
            // LFOs de la voz
            float lfoOut[2];
            for (int k = 0; k < 2; ++k)
            {
                const int b = k == 0 ? pL1W : pL2W;
                const bool sync = P[b + 2] > 0.5f;
                const double rate = sync ? s.bpm / 60.0 / divBeats ((int) P[b + 3]) : P[b + 1] * std::pow (2.0, s.moff[12] * 3.0);
                const double old = lv.lph[k];
                lv.lph[k] += rate * n / fs;
                if (lv.lph[k] >= 1.0) { lv.lph[k] -= std::floor (lv.lph[k]); lv.lrand[k] = lv.lrandNext[k]; lv.seed = lv.seed * 1664525u + 1013904223u; lv.lrandNext[k] = (float) ((int) (lv.seed >> 9) - 4194304) / 4194304.0f; }
                juce::ignoreUnused (old);
                const float fadeMs = P[b + 6];
                const float fade = fadeMs > 1.0f ? juce::jmin (1.0f, lv.lfade / (fadeMs * 0.001f)) : 1.0f;
                float depth = P[b + 4] / 100.0f * (1.0f + s.moff[11]);
                depth = juce::jlimit (0.0f, 1.0f, depth);
                lfoOut[k] = lfoWave ((int) P[b], lv.lph[k], lv.lrand[k], lv.lrandNext[k]) * depth * fade;
            }
            lv.lfade += (float) (n / fs);
            float mPitch = 0, mMix = 0, mCut = 0, mRes = 0, mPan = 0, mVol = 1, mPW = 0, mRev = 0;
            for (int k = 0; k < 2; ++k)
            {
                const float x = lfoOut[k];
                const float depth = P[(k == 0 ? pL1Depth : pL2Depth)] / 100.0f;
                switch ((int) P[k == 0 ? pL1Dest : pL2Dest])
                {
                    case 0: mPitch += x * depth * 12.0f; break;                  // x ya trae depth: depth^2 * 12
                    case 1: mMix += x * 0.5f; break;
                    case 2: mCut += x * 4.0f; break;
                    case 3: mRes += x * 0.5f; break;
                    case 4: mPan += x; break;
                    case 5: mVol *= 1.0f - (0.5f - 0.5f * x / juce::jmax (0.001f, depth)) * depth; break;
                    case 6: mPW += x * 0.45f; break;
                    case 8: mRev += x; break;
                    default: break;
                }
            }
            // deriva analogica
            if (--lv.driftTimer <= 0) { lv.seed = lv.seed * 1664525u + 1013904223u; lv.driftTarget = (float) ((int) (lv.seed >> 9) - 4194304) / 4194304.0f; lv.driftTimer = 200 + (int) (lv.seed % 400); }
            lv.drift += (lv.driftTarget - lv.drift) * 0.004f;
            const float driftAmt = juce::jlimit (0.0f, 1.0f, P[pDrift] / 100.0f + s.moff[10]);
            const float pitch = v.pitch + (P[pOct] - 3) * 12.0f + P[pSemi] + P[pFine] * 0.01f + s.bendRange * bend + mPitch + wob + seqPitch + driftAmt * lv.drift * 0.1f;
            const float baseHz = 440.0f * std::pow (2.0f, (pitch - 69.0f) / 12.0f);
            // filtro
            const int ftype = (int) P[pFType];
            const float fenvNow = lv.fenv.v;
            float cutOct = P[pFEnv] / 100.0f * fenvNow * 7.0f + P[pKt] / 100.0f * (v.note - 60) / 12.0f + (v.vel - 0.5f) * P[pFVel] / 100.0f * 3.0f + mCut + seqCut + s.cutAdd
                           + s.moff[1] * 5.0f + s.moff[2 + l] * 5.0f;
            const float cutHz = juce::jlimit (25.0f, (float) (fs * 0.45), P[pCut] * std::pow (2.0f, cutOct));
            const float res = juce::jlimit (0.0f, 0.98f, P[pRes] / 100.0f + mRes + s.moff[5] * 0.6f);
            const float q = 0.55f + res * res * 16.0f;
            if (ftype <= 2) { lv.svf[0].set (fs, cutHz, q); lv.svf[1].set (fs, cutHz, ftype == 1 ? 0.6f : 0.55f); lv.svf[2].set (fs, cutHz, 0.55f); }
            else if (ftype == 3) { lv.svf[0].set (fs, cutHz, q); lv.svf[1].set (fs, cutHz, 0.6f); }
            else lv.svf[0].set (fs, cutHz, ftype == 4 ? juce::jmax (0.7f, q * 0.7f) : q);
            const float ladG = (float) std::tan (juce::MathConstants<double>::pi * cutHz / fs), ladGG = ladG / (1.0f + ladG), ladK = res * 3.9f;
            const float drive = juce::jlimit (0.0f, 1.0f, P[pDrive] / 100.0f + s.moff[6]);
            const float dg = 1.0f + drive * 7.0f, dcomp = 1.0f / (1.0f + drive * 2.5f);
            // osciladores
            const int src = (int) P[pSrc];
            const bool useOsc = src != 1, useSmp = src != 0 && lv.zone != nullptr && ! lv.smpDone;
            int w1 = (int) P[pW1], w2 = (int) P[pW2] - 1;
            int uni = (int) P[pUni] + 1;
            const float detAmt = juce::jlimit (0.0f, 1.0f, P[pDet] / 100.0f + s.moff[8]);
            const bool supersaw = w1 == 5 || w2 == 5;
            if (supersaw) uni = juce::jmax (uni, 5);
            const float omix = juce::jlimit (0.0f, 1.0f, P[pOMix] / 100.0f + mMix + seqMix + s.moff[7] * 0.5f);
            const float g1 = w2 < 0 ? 1.0f : std::cos (omix * juce::MathConstants<float>::halfPi), g2 = w2 < 0 ? 0.0f : std::sin (omix * juce::MathConstants<float>::halfPi);
            const float pw = juce::jlimit (0.05f, 0.95f, P[pPW] / 100.0f + mPW);
            const float o2ratio = std::pow (2.0f, (P[pO2Semi] + P[pO2Fine] * 0.01f) / 12.0f);
            const float spread = P[pSpread] / 100.0f;
            float dt1[7], dt2[7], panL[7], panR[7];
            for (int u = 0; u < uni; ++u)
            {
                const float pos = uni > 1 ? (u - (uni - 1) * 0.5f) / ((uni - 1) * 0.5f) : 0.0f;
                const float cents = pos * detAmt * (supersaw ? 55.0f : 35.0f) + lv.uniVar[u] * driftAmt * 3.0f;
                const float r = std::pow (2.0f, cents / 1200.0f);
                dt1[u] = juce::jmin (0.45f, baseHz * r / (float) fs);
                dt2[u] = juce::jmin (0.45f, baseHz * o2ratio * r / (float) fs);
                const float pp = 0.5f + 0.5f * pos * spread;
                panL[u] = std::cos (pp * juce::MathConstants<float>::halfPi); panR[u] = std::sin (pp * juce::MathConstants<float>::halfPi);
            }
            const float uniNorm = 1.0f / std::sqrt ((float) uni);
            const float subLvl = juce::jlimit (0.0f, 1.0f, P[pSub] / 100.0f + s.moff[29]), noiseLvl = juce::jlimit (0.0f, 1.0f, P[pNoise] / 100.0f + s.moff[9] * 0.5f);
            const float subDt = juce::jmin (0.45f, baseHz * 0.5f / (float) fs);
            // sample
            double rate = 0, sStart = 0, sEnd = 0, ls0 = -1, le0 = -1; bool rev = false, loop = false;
            const std::vector<float>* sd = nullptr;
            float smpLvl = src == 1 ? 1.0f : P[pSmpMix] / 100.0f;
            if (useSmp)
            {
                const auto& z = *lv.zone;
                sd = &z.data;
                const int root = lv.inst == ls.inst && (int) P[pSmp] == userInstrument ? ls.root : z.root;
                const float smpPitch = pitch;
                rate = std::pow (2.0, (smpPitch - root) / 12.0) * z.rate / fs;
                const double len = (double) z.data.size();
                sStart = juce::jlimit (0.0, len - 4, (double) (P[pSmpStart] / 100.0f + s.moff[15] * 0.5f) * len);
                sEnd = juce::jlimit (sStart + 64, len - 2, P[pSmpEnd] / 100.0 * len);
                rev = P[pSmpRev] > 0.5f; loop = P[pSmpLoop] > 0.5f;
                if (z.loopStart >= 0) { ls0 = juce::jmax ((double) z.loopStart, sStart); le0 = juce::jmin ((double) z.loopEnd, sEnd); if (le0 - ls0 < 256) { ls0 = -1; } }
            }
            // envolventes
            const float atkMul = std::pow (2.0f, s.moff[13] * 3.0f), relMul = std::pow (2.0f, s.moff[14] * 3.0f);
            const float aInc = 1.0f / (float) juce::jmax (1.0, P[pAA] * atkMul * 0.001 * fs), dC = msToCoef (P[pAD], fs), sL = P[pAS] / 100.0f, rC = msToCoef (P[pAR] * relMul, fs);
            const float faInc = 1.0f / (float) juce::jmax (1.0, P[pFA] * 0.001 * fs), fdC = msToCoef (P[pFD], fs), fsL = P[pFS] / 100.0f, frC = msToCoef (P[pFR], fs);
            const float velG = 1.0f - s.velSens * (1.0f - std::pow (v.vel, 0.8f));
            const float vg = velG * mVol * seqVol * 0.32f;
            const float pan = juce::jlimit (-1.0f, 1.0f, mPan + seqPan);
            const float pl = pan > 0 ? 1.0f - pan : 1.0f, pr = pan < 0 ? 1.0f + pan : 1.0f;
            const float gL = ls.gainL * pl * vg, gR = ls.gainR * pr * vg;
            const float sD = juce::jlimit (0.0f, 1.0f, ls.sendD), sR = juce::jlimit (0.0f, 1.0f, ls.sendR + mRev + seqRev);
            float kg = killGain;
            const float kgStep = v.killing > 0 ? killStep / n : 0.0f;
            for (int i = 0; i < n; ++i)
            {
                float xl = 0, xr = 0;
                if (useOsc)
                {
                    for (int u = 0; u < uni; ++u)
                    {
                        float o = osc (w1, lv.ph1[u], dt1[u], pw, lv.seed) * g1;
                        if (w2 >= 0) o += osc (w2, lv.ph2[u], dt2[u], pw, lv.seed) * g2;
                        xl += o * panL[u]; xr += o * panR[u];
                    }
                    xl *= uniNorm * 1.41f; xr *= uniNorm * 1.41f;
                    if (subLvl > 0) { const float sb = fsin (lv.subPh) * subLvl; lv.subPh += subDt; if (lv.subPh >= 1.0f) lv.subPh -= 1.0f; xl += sb; xr += sb; }
                    if (noiseLvl > 0) { lv.seed = lv.seed * 1664525u + 1013904223u; const float nz = (float) ((int) (lv.seed >> 9) - 4194304) / 4194304.0f * noiseLvl * 0.6f; xl += nz; xr += nz; }
                    if (src == 2) { xl *= 0.8f; xr *= 0.8f; }
                }
                if (useSmp && ! lv.smpDone)
                {
                    const float smp = readSmp (*sd, lv.smpPos) * smpLvl * 1.3f;
                    xl += smp; xr += smp;
                    if (! rev)
                    {
                        lv.smpPos += rate;
                        if (loop && ls0 >= 0) { if (lv.smpPos >= le0) lv.smpPos -= (le0 - ls0); }
                        else if (loop) { if (lv.smpPos >= sEnd) lv.smpPos = sStart + (lv.smpPos - sEnd); }
                        else if (lv.smpPos >= sEnd) lv.smpDone = true;
                    }
                    else
                    {
                        lv.smpPos -= rate;
                        if (lv.smpPos <= sStart) { if (loop) lv.smpPos = sEnd - (sStart - lv.smpPos); else lv.smpDone = true; }
                    }
                }
                // filtro (mono en el cuerpo, el estereo del unison se conserva con un segundo pase barato)
                float m = (xl + xr) * 0.5f, side = (xl - xr) * 0.5f;
                if (drive > 0.001f) m = std::tanh (m * dg) * dcomp * (1.0f + drive);
                float y;
                float l0, b0, h0;
                switch (ftype)
                {
                    case 0: lv.svf[0].process (m, l0, b0, h0); y = l0; break;
                    case 1: lv.svf[0].process (m, l0, b0, h0); lv.svf[1].process (l0, l0, b0, h0); y = l0; break;
                    case 2: lv.svf[0].process (m, l0, b0, h0); lv.svf[1].process (l0, l0, b0, h0); lv.svf[2].process (l0, l0, b0, h0); y = l0; break;
                    case 3: lv.svf[0].process (m, l0, b0, h0); lv.svf[1].process (h0, l0, b0, h0); y = h0; break;
                    case 4: lv.svf[0].process (m, l0, b0, h0); y = b0 * lv.svf[0].k * 1.4f; break;
                    case 5: lv.svf[0].process (m, l0, b0, h0); y = m - lv.svf[0].k * b0; break;
                    default:
                    {
                        float in = std::tanh (m - lv.ladFb * ladK);
                        for (int k = 0; k < 4; ++k) { lv.lad[k] += ladGG * (in - lv.lad[k]); in = lv.lad[k]; }
                        lv.ladFb = lv.lad[3];
                        y = lv.lad[3] * (1.0f + ladK * 0.4f);
                        break;
                    }
                }
                // el lado estereo pasa por un filtro de un polo con el mismo corte (sin resonancia)
                const float sideF = ftype == 3 || ftype == 5 ? side : side * juce::jmin (1.0f, cutHz / 4000.0f);
                const float e = lv.amp.next (aInc, dC, sL, rC);
                lv.fenv.next (faInc, fdC, fsL, frC);
                const float outL = (y + sideF) * e * kg, outR = (y - sideF) * e * kg;
                kg = juce::jmax (0.0f, kg - kgStep);
                bl[i] += outL * gL; br[i] += outR * gR;
                if (sD > 0) { dl[i] += outL * gL * sD; dr[i] += outR * gR * sD; }
                if (sR > 0) { rl[i] += outL * gL * sR; rr[i] += outR * gR * sR; }
            }
        }
        if (v.killing > 0)
        {
            v.killing -= n;
            if (v.killing <= 0)
            {
                v.killing = 0;
                for (auto& lv : v.lv) { lv.amp.kill(); lv.fenv.kill(); }
                if (v.pendNote >= 0) { const int pn = v.pendNote; v.pendNote = -1; for (auto& lv : v.lv) lv.amp.v = 0; startVoice (v, pn, v.pendVel, true); }
                else v.note = -1;
            }
        }
    }
    activeVoices = act;
}

// ------------------------------------------------------------------ bloque
void AbyssProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd;
    const int total = buffer.getNumSamples();
    keyboard.processNextMidiBuffer (midi, 0, total, true);
    buffer.clear();
    host.update (getPlayHead(), total, fs);
    const double bpm = host.bpm;
    const double bps = bpm / 60.0 / fs;
    const bool hostRun = host.playing && host.hasPpq;
    const double beat0 = hostRun ? host.ppq : freeBeat;
    freeBeat = beat0 + total * bps;

    // ---------------- foto de los parametros
    Snap s;
    bool anySolo = false;
    for (int l = 0; l < 3; ++l) anySolo |= lp[(size_t) l][pSolo]->load() > 0.5f && lp[(size_t) l][pOn]->load() > 0.5f;
    // macros
    float mv[4];
    for (int m = 0; m < 4; ++m) mv[m] = F (gp.mVal[m]) / 100.0f;
    const int mw = I (gp.mwDest);
    const float wheel = juce::jmax (modWheel, F (gp.modWheel));
    if (mw == 1) mv[1] = juce::jmin (1.0f, mv[1] + wheel);
    if (mw == 3) mv[3] = juce::jmin (1.0f, mv[3] + wheel);
    for (int m = 0; m < 4; ++m)
        for (int k = 0; k < 3; ++k)
        {
            const int t = I (gp.mT[m][k]);
            if (t > 0 && t < numMacroTargets) s.moff[t] += mv[m] * F (gp.mA[m][k]) / 100.0f;
        }
    for (int l = 0; l < 3; ++l)
    {
        auto& ls = s.L[l];
        for (int k = 0; k < numLP; ++k) ls.v[k] = lp[(size_t) l][(size_t) k]->load();
        ls.enabled = ls.v[pOn] > 0.5f && ls.v[pMute] < 0.5f && (! anySolo || ls.v[pSolo] > 0.5f);
        float volDb = ls.v[pVol] + (l == 1 ? s.moff[16] * 24.0f : 0.0f) + (l == 2 ? s.moff[17] * 24.0f : 0.0f);
        const float g = volDb <= -59.9f ? 0.0f : juce::Decibels::decibelsToGain (volDb);
        smVol[l] = smVol[l] < 0 ? g : smVol[l] + (g - smVol[l]) * 0.25f;
        smPan[l] += (ls.v[pPan] / 100.0f - smPan[l]) * 0.25f;
        const float pp = 0.5f + 0.5f * smPan[l];
        ls.gainL = smVol[l] * std::cos (pp * juce::MathConstants<float>::halfPi) * 1.41f;
        ls.gainR = smVol[l] * std::sin (pp * juce::MathConstants<float>::halfPi) * 1.41f;
        ls.sendD = ls.v[pSendD] / 100.0f; ls.sendR = ls.v[pSendR] / 100.0f;
        ls.inst = bank.user (l);
        static const int roots[] = { 24, 36, 48, 60, 72, 84 };
        ls.root = roots[juce::jlimit (0, 5, (int) ls.v[pSmpRoot])];
    }
    s.polyMode = I (gp.polyMode);
    s.glideMs = juce::jmax (0.0f, F (gp.glide) + s.moff[27] * 500.0f);
    static const float bends[] = { 1, 2, 3, 5, 7, 12, 24 };
    s.bendRange = bends[juce::jlimit (0, 6, I (gp.bend))];
    bend = juce::jlimit (-1.0f, 1.0f, midiBend + F (gp.pitchWheel));
    s.velSens = F (gp.velSens) / 100.0f;
    s.wobble = juce::jmax (0.0f, s.moff[28]) * 0.5f + (mw == 0 ? wheel * 0.45f : 0.0f);
    s.cutAdd = (mw == 2 ? wheel * 3.0f : 0.0f) + aftertouch * 2.0f;
    s.bpm = bpm;
    // efectos (las macros pueden "traer" un efecto apagado)
    auto& fx = s.fx;
    for (int f = 0; f < numFx; ++f) { fx.on[f] = B (gp.fxOn[f]); fx.mix[f] = F (gp.fxMix[f]) / 100.0f; fx.out[f] = F (gp.fxOut[f]); }
    const bool widthWasOn = fx.on[11];
    auto force = [&] (int f, float off) { if (off > 0.01f && ! fx.on[f]) { fx.on[f] = true; fx.mix[f] = 0.0f; } };
    fx.distDrive = juce::jlimit (0.0f, 1.0f, F (gp.distDrive) / 100.0f + s.moff[18]); force (0, s.moff[18]); if (s.moff[18] > 0.01f && fx.mix[0] < 0.01f) fx.mix[0] = juce::jmin (1.0f, s.moff[18]);
    fx.distTone = F (gp.distTone);
    fx.satAmount = juce::jlimit (0.0f, 1.0f, F (gp.satAmount) / 100.0f + s.moff[19]); force (1, s.moff[19]); if (s.moff[19] > 0.01f && fx.mix[1] < 0.01f) fx.mix[1] = juce::jmin (1.0f, s.moff[19] * 1.5f);
    fx.tapeDrive = juce::jlimit (0.0f, 1.0f, F (gp.tapeDrive) / 100.0f + s.moff[20]); fx.tapeWow = juce::jlimit (0.0f, 1.0f, F (gp.tapeWow) / 100.0f + s.moff[20] * 0.6f);
    force (2, s.moff[20]); if (s.moff[20] > 0.01f && fx.mix[2] < 0.01f) fx.mix[2] = juce::jmin (1.0f, s.moff[20] * 1.5f);
    fx.bits = F (gp.crushBits); fx.down = F (gp.crushRate);
    force (3, s.moff[21]); fx.mix[3] = juce::jlimit (0.0f, 1.0f, fx.mix[3] + s.moff[21]);
    fx.chRate = F (gp.chRate); fx.chDepth = F (gp.chDepth) / 100.0f; force (4, s.moff[22]); fx.mix[4] = juce::jlimit (0.0f, 1.0f, fx.mix[4] + s.moff[22]);
    fx.phRate = F (gp.phRate); fx.phDepth = F (gp.phDepth) / 100.0f; fx.phFb = F (gp.phFb) / 100.0f; force (5, s.moff[23]); fx.mix[5] = juce::jlimit (0.0f, 1.0f, fx.mix[5] + s.moff[23]);
    fx.flRate = F (gp.flRate); fx.flDepth = F (gp.flDepth) / 100.0f; fx.flFb = F (gp.flFb) / 100.0f;
    fx.dlyBeats = (float) divBeats (I (gp.dlyDiv)); fx.dlyFb = F (gp.dlyFb) / 100.0f; fx.dlyTone = F (gp.dlyTone); force (7, s.moff[24]); fx.mix[7] = juce::jlimit (0.0f, 1.0f, fx.mix[7] + s.moff[24]);
    fx.ppBeats = (float) divBeats (I (gp.ppDiv)); fx.ppFb = F (gp.ppFb) / 100.0f;
    fx.rvSize = F (gp.rvSize) / 100.0f; fx.rvDamp = F (gp.rvDamp) / 100.0f; force (9, s.moff[25]); fx.mix[9] = juce::jlimit (0.0f, 1.0f, fx.mix[9] + s.moff[25]);
    fx.width = juce::jlimit (0.0f, 2.0f, F (gp.widthAmt) / 100.0f + s.moff[26]); force (11, s.moff[26]); if (s.moff[26] > 0.01f && ! widthWasOn) fx.mix[11] = 1.0f;
    fx.eqLow = F (gp.eqLow); fx.eqMid = F (gp.eqMid); fx.eqMidF = F (gp.eqMidF); fx.eqHigh = F (gp.eqHigh);
    fx.compThr = F (gp.compThr); fx.compRatio = F (gp.compRatio);
    fx.trAtk = F (gp.trAtk) / 100.0f; fx.trSus = F (gp.trSus) / 100.0f;
    fx.bpm = bpm;
    for (int i = 0; i < numFx; ++i) rack.order[(size_t) i] = fxOrder[(size_t) i].load();
    // secuenciador
    s.seqOn = B (gp.seqOn); s.seqDest = I (gp.seqDest); s.seqDepth = F (gp.seqDepth) / 100.0f;

    // ---------------- arpegiador
    juce::MidiBuffer* events = &midi;
    const bool arpOn = B (gp.arpOn);
    if (arpOn) { handleArp (midi, total, beat0, bps, hostRun); events = &arpOut; }
    else if (! held.empty() || ! arpSounding.empty())
    {
        for (int sn : arpSounding) noteOff (sn);
        arpSounding.clear(); held.clear(); heldOrder.clear(); arpOff.clear(); arpNextBeat = -1;
    }

    // ---------------- render por sub-bloques de 16 muestras, entre eventos MIDI
    for (int off = 0; off < total; off += maxBlock)
    {
        const int len = juce::jmin (maxBlock, total - off);
        bus.clear(); sendDBus.clear(); sendRBus.clear();
        auto it = events->findNextSamplePosition (off);
        int pos = 0;
        while (pos < len)
        {
            while (it != events->cend() && (*it).samplePosition < off + pos + 1)
            {
                const auto msg = (*it).getMessage();
                if (msg.isNoteOn()) noteOn (msg.getNoteNumber(), msg.getFloatVelocity());
                else if (msg.isNoteOff()) noteOff (msg.getNoteNumber());
                else if (msg.isPitchWheel()) { midiBend = (msg.getPitchWheelValue() - 8192) / 8192.0f; bend = juce::jlimit (-1.0f, 1.0f, midiBend + F (gp.pitchWheel)); }
                else if (msg.isChannelPressure()) aftertouch = msg.getChannelPressureValue() / 127.0f;
                else if (msg.isAftertouch()) aftertouch = msg.getAfterTouchValue() / 127.0f;
                else if (msg.isAllNotesOff() || msg.isAllSoundOff()) allOff (msg.isAllSoundOff());
                else if (msg.isController())
                {
                    const int cc = msg.getControllerNumber(); const float v = msg.getControllerValue() / 127.0f;
                    if (cc == 1) modWheel = v;
                    else if (cc == 64)
                    {
                        sustainPedal = v >= 0.5f;
                        if (! sustainPedal) for (auto& vc : voices) if (vc.sustained) { vc.sustained = false; vc.gate = false; for (auto& lv : vc.lv) { lv.amp.off(); lv.fenv.off(); } }
                    }
                    else
                    {
                        if (learnMacro.load() >= 0) { macroCC[(size_t) learnMacro.load()] = cc; learnMacro = -1; }
                        for (int m = 0; m < 4; ++m) if (macroCC[(size_t) m].load() == cc) macroCCValue[(size_t) m] = v;
                    }
                }
                ++it;
            }
            int next = len;
            if (it != events->cend()) next = juce::jmin (len, juce::jmax (pos + 1, (*it).samplePosition - off));
            int n = juce::jmin (16, next - pos);
            // secuenciador: paso actual
            if (s.seqOn)
            {
                const double b = beat0 + (off + pos) * bps;
                const double sl = divBeats (I (gp.seqRate));
                const int length = I (gp.seqLen) + 1;
                const double swing = F (gp.seqSwing) / 100.0;
                const double pairPos = std::fmod (b / (sl * 2.0), 1.0);
                const long pairNo = (long) std::floor (b / (sl * 2.0));
                const int inPair = pairPos < 0.5 * (1.0 + swing * 0.5) ? 0 : 1;
                const int step = (int) (((pairNo * 2 + inPair) % length + length) % length);
                seqStep = step;
                const bool g = B (gp.seqG[step]);
                const float target = g ? F (gp.seqV[step]) / 100.0f : (s.seqDest == 2 ? -1.0f : 0.0f);
                const float smooth = F (gp.seqGlide) / 100.0f;
                const float k = smooth <= 0.001f ? 1.0f : (float) (1.0 - std::exp (-n / (smooth * 0.08 * fs)));
                seqValue += (target - seqValue) * k;
                const float acc = F (gp.seqAccent) / 100.0f;
                seqAccent = 1.0f - acc * (1.0f - F (gp.seqA[step]) / 100.0f);
            }
            else seqStep = -1;
            render (pos, n, s);
            pos += n;
        }
        // efectos
        const float* sD[2] = { sendDBus.getReadPointer (0), sendDBus.getReadPointer (1) };
        const float* sR[2] = { sendRBus.getReadPointer (0), sendRBus.getReadPointer (1) };
        rack.process (bus, len, fx, sD, sR);
        // master + fundido de presets + limitador suave
        const float mg = juce::Decibels::decibelsToGain (F (gp.master));
        if (smMaster < 0) smMaster = mg;
        if (fadeRequest.exchange (false)) fadeState = 1;
        auto* oL = buffer.getWritePointer (0, off);
        auto* oR = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1, off) : nullptr;
        const float* bL = bus.getReadPointer (0); const float* bR = bus.getReadPointer (1);
        for (int i = 0; i < len; ++i)
        {
            smMaster += (mg - smMaster) * 0.002f;
            if (fadeState == 1) { fadeGain -= 1.0f / (float) (0.012 * fs); if (fadeGain <= 0) { fadeGain = 0; fadeState = 3; } }
            else if (fadeState == 2) { fadeGain += 1.0f / (float) (0.02 * fs); if (fadeGain >= 1) { fadeGain = 1; fadeState = 0; } }
            auto clip = [] (float x) { x = juce::jlimit (-1.5f, 1.5f, x); return x - x * x * x / 6.75f; };
            const float g = smMaster * fadeGain;
            const float l = clip (bL[i] * g), r = clip (bR[i] * g);
            if (oR) { oL[i] = l; oR[i] = r; } else oL[i] = (l + r) * 0.5f;
        }
        if (fadeState == 3) { allOff (true); rack.reset(); fadeState = 2; }
        // osciloscopio
        int sp = scopePos.load();
        for (int i = 0; i < len; i += 2) { scope[(size_t) sp] = oR ? (oL[i] + oR[i]) * 0.5f : oL[i]; sp = (sp + 1) % (int) scope.size(); }
        scopePos = sp;
    }
    level = juce::jmax (level.load() * 0.9f, buffer.getMagnitude (0, total));
    midi.clear();
}

juce::AudioProcessorEditor* AbyssProcessor::createEditor() { return new AbyssEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new AbyssProcessor(); }
