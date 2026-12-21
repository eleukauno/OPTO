#include "Processor.h"
#include "Editor.h"

using namespace zf;
using ve::coef;

// ------------------------------------------------------------------ presets generados
const std::vector<VEPresetInfo>& VocalEngineProcessor::presetInfo()
{
    static const std::vector<VEPresetInfo> p = {
#include "Presets.inc"
    };
    return p;
}

static const char* const kDtime[] = { "1/16", "1/8T", "1/8", "1/8D", "1/4T", "1/4", "1/4D", "1/2" };
static const int kDtimeToSync[] = { 2, 4, 5, 6, 7, 8, 9, 10 };

Layout VocalEngineProcessor::layout (std::shared_ptr<TypeRef> ref)
{
    Layout l;
    juce::StringArray types; types.add ("---");
    for (int t = 1; t < ve::T_COUNT; ++t) types.add (ve::kMods[t].name);
    for (int s = 0; s < ve::kSlots; ++s)
    {
        const juce::String px = "s" + juce::String (s) + "_";
        const juce::String nm = "Slot " + juce::String (s + 1) + " ";
        l.add (pChoice (px + "type", nm + "Module", types, 0));
        l.add (pBool (px + "on", nm + "On", true));
        l.add (pFloat (px + "mix", nm + "Mix", { 0.0f, 100.0f, 0.1f }, 100.0f, "%", 0));
        l.add (pFloat (px + "trim", nm + "Output", { -12.0f, 12.0f, 0.1f }, 0.0f, "dB", 1));
        for (int k = 0; k < ve::kParams; ++k)
        {
            l.add (std::make_unique<APF> (juce::ParameterID { px + "p" + juce::String (k + 1), 1 }, nm + "P" + juce::String (k + 1), juce::NormalisableRange<float> (0.0f, 1.0f), 0.5f,
                juce::AudioParameterFloatAttributes().withStringFromValueFunction ([ref, s, k] (float v, int)
                {
                    const auto& d = ve::def (ref->t[(size_t) s].load());
                    if (k >= d.n) return juce::String ("-");
                    return juce::String (d.p[k].label) + " " + ve::valueText (d.p[k], v);
                })));
        }
    }
    juce::StringArray keys { "C","C#","D","D#","E","F","F#","G","G#","A","A#","B" };
    juce::StringArray scales { "Chromatic","Major","Minor","Harm Minor","Penta Maj","Penta Min","Dorian","Phrygian" };
    juce::StringArray dt; for (auto* d : kDtime) dt.add (d);
    l.add (pBool ("fx_pon", "Pitch On", false));
    l.add (pFloat ("fx_pamt", "Pitch Amount", { 0.0f, 100.0f, 0.1f }, 60.0f, "%", 0));
    l.add (pChoice ("fx_key", "Pitch Key", keys, 0));
    l.add (pChoice ("fx_scale", "Pitch Scale", scales, 0));
    l.add (pFloat ("fx_form", "Formant", { -12.0f, 12.0f, 0.01f }, 0.0f, "st", 1));
    l.add (pBool ("fx_don", "Delay On", false));
    l.add (pChoice ("fx_dtime", "Delay Time", dt, 5));
    l.add (pFloat ("fx_dfb", "Delay Feedback", { 0.0f, 90.0f, 0.1f }, 25.0f, "%", 0));
    l.add (pFloat ("fx_dmix", "Delay Mix", { 0.0f, 60.0f, 0.1f }, 15.0f, "%", 0));
    l.add (pBool ("fx_ron", "Reverb On", false));
    l.add (pFloat ("fx_rsize", "Reverb Size", { 0.0f, 100.0f, 0.1f }, 40.0f, "%", 0));
    l.add (pFloat ("fx_rmix", "Reverb Mix", { 0.0f, 60.0f, 0.1f }, 15.0f, "%", 0));
    l.add (pBool ("fx_bon", "Doubler On", false));
    l.add (pFloat ("fx_bamt", "Doubler Amount", { 0.0f, 100.0f, 0.1f }, 40.0f, "%", 0));
    l.add (pFloat ("fx_width", "Stereo Width", { 0.0f, 200.0f, 0.1f }, 100.0f, "%", 0));
    l.add (pChoice ("fx_dtype", "Delay Type", { "Tape", "Ping Pong", "Duck", "Multi-Tap" }, 0));
    l.add (pChoice ("fx_rtype", "Reverb Type", { "Plate", "Hall", "Room", "Chamber", "Spring", "Shimmer" }, 0));
    l.add (pFloat ("fx_dtone", "Delay Tone", rangeSkew (800.0f, 12000.0f, 3000.0f), 4500.0f, "Hz", 0));
    l.add (pFloat ("fx_rpre", "Reverb Predelay", { 0.0f, 150.0f, 0.1f }, 20.0f, "ms", 0));
    l.add (pFloat ("fx_rdamp", "Reverb Damp", { 0.0f, 10.0f, 0.01f }, 4.0f, "", 1));
    l.add (pFloat ("input", "Input", { -24.0f, 24.0f, 0.1f }, 0.0f, "dB", 1));
    l.add (pBool ("autocal", "Auto Calibration", true));
    l.add (pFloat ("output", "Output", rangeSkew (-60.0f, 6.0f, -10.0f), 0.0f, "dB", 1));
    l.add (pFloat ("mix", "Dry/Wet", { 0.0f, 100.0f, 0.1f }, 100.0f, "%", 0));
    l.add (pBool ("power", "Power", true));
    l.add (pBool ("gm", "Gain Match", false));
    l.add (pChoice ("os", "Oversampling", { "Off", "2x", "4x" }, 1));
    l.add (pBool ("nguard", "Noise Guard", true));
    l.add (pFloat ("ceiling", "Safety Ceiling", { -3.0f, -0.1f, 0.1f }, -1.0f, "dBTP", 1));
    return l;
}

VocalEngineProcessor::VocalEngineProcessor (std::shared_ptr<TypeRef> ref)
    : ProcessorBase (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true).withOutput ("Output", juce::AudioChannelSet::stereo(), true), layout (ref), "VocalEngine"),
      typeRef (ref)
{
    uiScale = 0.8f;
    keepOnPreset = { "power", "os", "ceiling", "autocal", "gm", "nguard" };
    for (int s = 0; s < ve::kSlots; ++s)
    {
        pType[s] = apvts.getRawParameterValue (pid (s, "type")); pOn[s] = apvts.getRawParameterValue (pid (s, "on"));
        pMix[s] = apvts.getRawParameterValue (pid (s, "mix")); pTrim[s] = apvts.getRawParameterValue (pid (s, "trim"));
        for (int k = 0; k < ve::kParams; ++k) pP[s][k] = apvts.getRawParameterValue ("s" + juce::String (s) + "_p" + juce::String (k + 1));
    }
    auto P = [this] (const char* id) { return apvts.getRawParameterValue (id); };
    pIn = P ("input"); pAuto = P ("autocal"); pOut = P ("output"); pMixAll = P ("mix"); pPower = P ("power"); pGm = P ("gm"); pOs = P ("os"); pCeil = P ("ceiling"); pNg = P ("nguard");
    fPon = P ("fx_pon"); fPamt = P ("fx_pamt"); fKey = P ("fx_key"); fScale = P ("fx_scale"); fForm = P ("fx_form"); fDon = P ("fx_don"); fDtime = P ("fx_dtime");
    fDfb = P ("fx_dfb"); fDmix = P ("fx_dmix"); fRon = P ("fx_ron"); fRsize = P ("fx_rsize"); fRmix = P ("fx_rmix"); fBon = P ("fx_bon"); fBamt = P ("fx_bamt"); fWidth = P ("fx_width"); fDtype = P ("fx_dtype"); fRtype = P ("fx_rtype"); fDtone = P ("fx_dtone"); fRpre = P ("fx_rpre"); fRdamp = P ("fx_rdamp");

    for (auto& pr : presetInfo())
    {
        FactoryPreset f; f.category = pr.genre; f.name = pr.name;
        for (auto& [k, v] : pr.values) f.values.push_back ({ k, v });
        factory.push_back (std::move (f));
    }
    bottom[0].dropLatencyWhenOff = true; bottom[1].dropLatencyWhenOff = true;
    anRing.assign (1 << 15, 0.0f);
    const int start = findPreset ("Travis Scott - Psychedelic");
    loadPreset (start >= 0 ? start : 0);
    recent.clear();
    startTimer (40);
}

VocalEngineProcessor::~VocalEngineProcessor()
{
    stopTimer();
    for (auto& s : rack) { delete s.retired.exchange (nullptr); if (s.hasPending) delete s.pendMod; }
    for (auto& s : bottom) { delete s.retired.exchange (nullptr); if (s.hasPending) delete s.pendMod; }
}

// ------------------------------------------------------------------ presets
int VocalEngineProcessor::findPreset (const juce::String& name) const
{
    for (int i = 0; i < (int) factory.size(); ++i) if (factory[(size_t) i].name == name) return i;
    return -1;
}

void VocalEngineProcessor::loadPreset (int i)
{
    if (! juce::isPositiveAndBelow (i, (int) factory.size())) return;
    undo.beginNewTransaction();
    applyFactory (i);
    currentProgram = i;
    currentGenre = factory[(size_t) i].category;
    recent.removeString (factory[(size_t) i].name); recent.insert (0, factory[(size_t) i].name);
    while (recent.size() > 12) recent.remove (recent.size() - 1);
    syncTypeRef();
}

void VocalEngineProcessor::setStateInformation (const void* data, int size)
{
    ProcessorBase::setStateInformation (data, size);
    const int i = findPreset (currentName);
    currentGenre = i >= 0 ? factory[(size_t) i].category : juce::String ("USUARIO");
    syncTypeRef();
}

void VocalEngineProcessor::syncTypeRef()
{
    for (int s = 0; s < ve::kSlots; ++s) typeRef->t[(size_t) s] = (int) std::lround (pType[s]->load());
}

juce::File VocalEngineProcessor::chainDir() const
{
    auto d = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("zerofive").getChildFile ("VOCAL ENGINE").getChildFile ("Cadenas");
    d.createDirectory();
    return d;
}

juce::StringArray VocalEngineProcessor::chainNames() const
{
    juce::StringArray n;
    for (auto& f : chainDir().findChildFiles (juce::File::findFiles, false, "*.zfc")) n.add (f.getFileNameWithoutExtension());
    n.sort (true);
    return n;
}

bool VocalEngineProcessor::saveChain (const juce::String& name)
{
    const auto clean = juce::File::createLegalFileName (name.trim());
    if (clean.isEmpty()) return false;
    juce::XmlElement x ("ZFCHAIN");
    for (auto& s : readChain())
    {
        auto* e = x.createNewChildElement ("M");
        e->setAttribute ("type", ve::kMods[s.type].name); e->setAttribute ("on", s.on ? 1 : 0); e->setAttribute ("mix", s.mix); e->setAttribute ("trim", s.trim);
        for (int k = 0; k < ve::kParams; ++k) e->setAttribute ("p" + juce::String (k + 1), s.p[k]);
    }
    return x.writeTo (chainDir().getChildFile (clean + ".zfc"));
}

bool VocalEngineProcessor::loadChain (const juce::String& name)
{
    auto x = juce::XmlDocument::parse (chainDir().getChildFile (name + ".zfc"));
    if (x == nullptr) return false;
    std::vector<SlotState> c;
    for (auto* e : x->getChildIterator())
    {
        SlotState s; const auto tn = e->getStringAttribute ("type");
        for (int t = 1; t < ve::T_COUNT; ++t) if (tn == ve::kMods[t].name) s.type = t;
        if (s.type == 0) continue;
        s.on = e->getIntAttribute ("on", 1) != 0; s.mix = (float) e->getDoubleAttribute ("mix", 100); s.trim = (float) e->getDoubleAttribute ("trim", 0);
        for (int k = 0; k < ve::kParams; ++k) s.p[k] = (float) e->getDoubleAttribute ("p" + juce::String (k + 1), 0.5);
        c.push_back (s);
    }
    undo.beginNewTransaction();
    writeChain (c);
    return true;
}

// ------------------------------------------------------------------ rack: operaciones
VocalEngineProcessor::SlotState VocalEngineProcessor::defaultState (int type)
{
    SlotState s; s.type = type;
    const auto& d = ve::def (type);
    for (int k = 0; k < ve::kParams; ++k) s.p[k] = k < d.n ? d.p[k].def : 0.5f;
    return s;
}

std::vector<VocalEngineProcessor::SlotState> VocalEngineProcessor::readChain() const
{
    std::vector<SlotState> c;
    for (int s = 0; s < ve::kSlots; ++s)
    {
        const int t = (int) std::lround (pType[s]->load());
        if (t <= 0) continue;
        SlotState st; st.type = t; st.on = pOn[s]->load() > 0.5f; st.mix = pMix[s]->load(); st.trim = pTrim[s]->load();
        for (int k = 0; k < ve::kParams; ++k) st.p[k] = pP[s][k]->load();
        c.push_back (st);
    }
    return c;
}

void VocalEngineProcessor::writeChain (const std::vector<SlotState>& c)
{
    auto set = [this] (const juce::String& id, float real)
    {
        if (auto* p = apvts.getParameter (id))
        {
            const float n = p->convertTo0to1 (real);
            if (std::abs (p->getValue() - n) > 1.0e-6f) { p->beginChangeGesture(); p->setValueNotifyingHost (n); p->endChangeGesture(); }
        }
    };
    for (int s = 0; s < ve::kSlots; ++s)
    {
        const SlotState st = s < (int) c.size() ? c[(size_t) s] : SlotState {};
        typeRef->t[(size_t) s] = st.type;
        for (int k = 0; k < ve::kParams; ++k) set (pid (s, ("p" + juce::String (k + 1)).toRawUTF8()), st.type > 0 ? st.p[k] : 0.5f);
        set (pid (s, "on"), st.on ? 1.0f : 0.0f);
        set (pid (s, "mix"), st.mix); set (pid (s, "trim"), st.trim);
        set (pid (s, "type"), (float) st.type);
    }
    syncTypeRef();
}

int VocalEngineProcessor::slotIndexOf (int pos) const
{
    int v = 0;
    for (int s = 0; s < ve::kSlots; ++s) if (std::lround (pType[s]->load()) > 0) { if (v == pos) return s; ++v; }
    return -1;
}

float VocalEngineProcessor::moduleMeter (int pos) const
{
    const int s = slotIndexOf (pos);
    if (s < 0) return 0.0f;
    return rack[s].meterOut.load();
}

void VocalEngineProcessor::insertModule (int pos, int type)
{
    auto c = readChain(); if ((int) c.size() >= ve::kSlots) return;
    undo.beginNewTransaction();
    c.insert (c.begin() + juce::jlimit (0, (int) c.size(), pos), defaultState (type));
    writeChain (c);
}
void VocalEngineProcessor::removeModule (int pos)
{
    auto c = readChain(); if (! juce::isPositiveAndBelow (pos, (int) c.size())) return;
    undo.beginNewTransaction(); c.erase (c.begin() + pos); writeChain (c);
}
void VocalEngineProcessor::moveModule (int from, int to)
{
    auto c = readChain(); if (! juce::isPositiveAndBelow (from, (int) c.size())) return;
    to = juce::jlimit (0, (int) c.size() - 1, to); if (to == from) return;
    undo.beginNewTransaction();
    const auto s = c[(size_t) from]; c.erase (c.begin() + from); c.insert (c.begin() + to, s);
    writeChain (c);
}
void VocalEngineProcessor::duplicateModule (int pos)
{
    auto c = readChain(); if (! juce::isPositiveAndBelow (pos, (int) c.size()) || (int) c.size() >= ve::kSlots) return;
    undo.beginNewTransaction(); c.insert (c.begin() + pos + 1, c[(size_t) pos]); writeChain (c);
}
void VocalEngineProcessor::replaceModule (int pos, int type)
{
    auto c = readChain(); if (! juce::isPositiveAndBelow (pos, (int) c.size())) return;
    undo.beginNewTransaction(); c[(size_t) pos] = defaultState (type); writeChain (c);
}
void VocalEngineProcessor::resetModule (int pos)
{
    auto c = readChain(); if (! juce::isPositiveAndBelow (pos, (int) c.size())) return;
    undo.beginNewTransaction(); const bool on = c[(size_t) pos].on; c[(size_t) pos] = defaultState (c[(size_t) pos].type); c[(size_t) pos].on = on; writeChain (c);
}
void VocalEngineProcessor::randomizeModule (int pos)
{
    auto c = readChain(); if (! juce::isPositiveAndBelow (pos, (int) c.size())) return;
    undo.beginNewTransaction();
    auto& st = c[(size_t) pos]; const auto& d = ve::def (st.type);
    auto& r = juce::Random::getSystemRandom();
    for (int k = 0; k < d.n; ++k)
    {
        const auto& p = d.p[k]; const juce::String lab (p.label);
        if (p.kind == 2) { st.p[k] = p.b > 0 ? (float) r.nextInt ((int) p.b + 1) / p.b : 0.0f; continue; }
        const bool level = lab.contains ("GAIN") || lab.contains ("OUTPUT") || lab.contains ("INPUT") || lab.contains ("MAKEUP") || lab.contains ("CEILING") || lab == "LISTEN";
        const float spread = level ? 0.12f : 0.32f;
        st.p[k] = juce::jlimit (0.0f, 1.0f, p.def + (r.nextFloat() * 2.0f - 1.0f) * spread);
    }
    writeChain (c);
}

// ------------------------------------------------------------------ modulos (creacion fuera del audio)
int VocalEngineProcessor::bottomType (int i) const
{
    static const int dt[4] = { ve::T_ANALOG_TAPE_DELAY, ve::T_PING_PONG_DELAY, ve::T_DUCKING_DELAY, ve::T_MULTI_TAP_DELAY };
    static const int rt[6] = { ve::T_VINTAGE_PLATE_REVERB, ve::T_HALL_REVERB, ve::T_ROOM_REVERB, ve::T_CHAMBER_REVERB, ve::T_SPRING_REVERB, ve::T_SHIMMER_REVERB };
    switch (i)
    {
        case 0: return ve::T_PITCH_CORRECTION;
        case 1: return ve::T_FORMANT_SHIFTER;
        case 2: return ve::T_VOCAL_DOUBLER;
        case 3: return dt[juce::jlimit (0, 3, (int) std::lround (fDtype->load()))];
        case 4: return rt[juce::jlimit (0, 5, (int) std::lround (fRtype->load()))];
        default: return ve::T_STEREO_WIDTH;
    }
}

ve::Module* VocalEngineProcessor::makeModule (int type, int osIdx)
{
    auto m = ve::create (type);
    if (m == nullptr) return nullptr;
    const int f = 1 << osIdx;
    m->sh = &shared;
    m->prepare (fs * f, 32 * f);
    return m.release();
}

int VocalEngineProcessor::slotLatency (const Slot& s) const
{
    if (s.mod == nullptr) return 0;
    const int osIdx = s.curOs.load();
    double l = s.mod->latency() / (double) (1 << osIdx);
    if (osIdx > 0 && s.ovs[osIdx] != nullptr) l += s.ovs[osIdx]->getLatencyInSamples();
    return juce::roundToInt (l);
}

void VocalEngineProcessor::install (Slot& s, ve::Module* m, int type, int osIdx)
{
    s.mod.reset (m);
    s.curType = type; s.curOs = osIdx;
    if (osIdx > 0 && s.ovs[osIdx] != nullptr) s.ovs[osIdx]->reset();
    s.lat = slotLatency (s);
    for (auto& d : s.dry) d.clear();
    s.primed = false; s.swapWanted = false; s.eff = 0;
}

void VocalEngineProcessor::syncModules (bool immediate)
{
    if (! prepared) return;
    const int osSel = (int) std::lround (pOs->load());
    for (int i = 0; i < ve::kSlots; ++i)
    {
        auto& s = rack[i];
        delete s.retired.exchange (nullptr);
        const int t = (int) std::lround (pType[i]->load());
        const int o = t > 0 && ve::def (t).nl ? osSel : 0;
        typeRef->t[(size_t) i] = t;
        if (immediate)
        {
            if (s.hasPending) { delete s.pendMod; s.pendMod = nullptr; s.hasPending = false; }
            if (s.curType != t || s.curOs != o || (t > 0 && s.mod == nullptr)) install (s, makeModule (t, o), t, o);
            continue;
        }
        if (s.hasPending.load (std::memory_order_acquire)) continue;
        if (s.curType.load() == t && s.curOs.load() == o) continue;
        s.pendMod = makeModule (t, o); s.pendType = t; s.pendOs = o;
        s.hasPending.store (true, std::memory_order_release);
    }
    for (int i = 0; i < 6; ++i)
    {
        auto& s = bottom[i];
        delete s.retired.exchange (nullptr);
        const int t = bottomType (i);
        if (immediate || s.hasPending.load (std::memory_order_acquire) || s.curType.load() == t) continue;
        s.pendMod = makeModule (t, 0); s.pendType = t; s.pendOs = 0;
        s.hasPending.store (true, std::memory_order_release);
    }
}

void VocalEngineProcessor::timerCallback()
{
    syncModules (false);
    updateHostLatency();
}

int VocalEngineProcessor::totalChainLatency() const
{
    int l = 0;
    for (auto& s : rack) l += s.lat.load();
    for (auto& s : bottom) if (! s.dropLatencyWhenOff || s.eff > 0.0f) l += s.lat.load();
    return l;
}

void VocalEngineProcessor::updateHostLatency()
{
    const int l = latencyNow.load();
    if (l != lastReportedLatency) { lastReportedLatency = l; setLatencySamples (l); }
}

void VocalEngineProcessor::prepareToPlay (double s, int block)
{
    fs = s; blockMax = block; prepared = true;
    const int maxLat = (int) (fs * 0.06) + 64;
    for (auto* arr : { rack, bottom })
        for (int i = 0; i < (arr == rack ? ve::kSlots : 6); ++i)
        {
            auto& sl = arr[i];
            for (int o = 1; o <= 2; ++o)
            {
                sl.ovs[o] = std::make_unique<juce::dsp::Oversampling<float>> (2, (size_t) o, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, true);
                sl.ovs[o]->initProcessing (32);
            }
            for (auto& d : sl.dry) d.prepare (maxLat);
            delete sl.retired.exchange (nullptr);
            if (sl.hasPending) { delete sl.pendMod; sl.pendMod = nullptr; sl.hasPending = false; }
            sl.curType = -1; sl.mod.reset();
        }
    syncModules (true);
    for (int i = 0; i < 6; ++i) install (bottom[i], makeModule (bottomType (i), 0), bottomType (i), 0);
    for (int c = 0; c < 2; ++c) { rawRing[c].assign ((size_t) ringSize, 0.0f); dryRing[c].assign ((size_t) ringSize, 0.0f); lm::kWeighting (fs, kPreA[c], kRlbA[c]); lm::kWeighting (fs, kPreB[c], kRlbB[c]); kPreA[c].reset(); kRlbA[c].reset(); kPreB[c].reset(); kRlbB[c].reset(); tp[c].init(); }
    ringPos = 0;
    safety.prepare (fs, 2.0); safety.setRelease (fs, 60.0);
    inMeter.prepare (fs); outMeter.prepare (fs);
    work.setSize (2, juce::jmax (block, 32), false, true, true);
    inG = dbToGain (pIn->load()); outG = dbToGain (pOut->load()); mixG = pMixAll->load() / 100.0f; powerG = pPower->load() > 0.5f ? 1.0f : 0.0f;
    agcG = 1; gmG = 1; silentSamples = 0; idleG = 1.0f; agcLvl = preLvl = postLvl = 0; gmCorr = 0; vuState = 0;
    latencyNow = totalChainLatency() + safety.latency();
    updateHostLatency();
}

// ------------------------------------------------------------------ una ranura
void VocalEngineProcessor::runSlot (Slot& s, float* const* ch, int nch, int n, const float* targetNorm, bool on, float mix, float trimDb)
{
    if (s.hasPending.load (std::memory_order_acquire)) s.swapWanted = true;
    const float targetEff = (on && s.mod != nullptr && ! s.swapWanted) ? 1.0f : 0.0f;
    const float e0 = s.eff, step = (float) n / (float) (0.010 * fs);
    const float e1 = targetEff > e0 ? juce::jmin (targetEff, e0 + step) : juce::jmax (targetEff, e0 - step);
    const int lat = s.lat.load();
    const bool latPath = lat > 0 && ! (s.dropLatencyWhenOff && e0 == 0.0f && e1 == 0.0f);

    if (s.dropLatencyWhenOff && e0 == 0.0f && e1 > 0.0f && s.mod != nullptr) { for (auto& dl : s.dry) dl.clear(); s.mod->reset(); }
    if (e0 == 0.0f && e1 == 0.0f)
    {
        if (s.swapWanted && s.retired.load() == nullptr)
        {
            s.retired.store (s.mod.release());
            install (s, s.pendMod, s.pendType, s.pendOs);
            s.pendMod = nullptr;
            s.hasPending.store (false, std::memory_order_release);
        }
        if (latPath && s.mod != nullptr)
            for (int c = 0; c < nch; ++c) for (int i = 0; i < n; ++i) { s.dry[c].push (ch[c][i]); ch[c][i] = s.dry[c].tapInt (lat + 1); }
        s.eff = 0.0f;
        return;
    }

    for (int c = 0; c < nch; ++c)
        for (int i = 0; i < n; ++i)
        {
            if (lat > 0) { s.dry[c].push (ch[c][i]); s.dbuf[c][i] = s.dry[c].tapInt (lat + 1); }
            else s.dbuf[c][i] = ch[c][i];
        }

    const auto& d = ve::def (s.curType.load());
    const float a = s.primed ? 1.0f - std::exp (-(float) n / (float) (0.025 * fs)) : 1.0f;
    float v[ve::kParams] {};
    for (int k = 0; k < ve::kParams; ++k)
    {
        if (k < d.n && d.p[k].kind == 2) s.norm[k] = targetNorm[k];
        else s.norm[k] += (targetNorm[k] - s.norm[k]) * a;
        v[k] = k < d.n ? ve::toReal (d.p[k], s.norm[k]) : 0.0f;
    }
    const float mixT = mix / 100.0f, trimT = dbToGain (trimDb);
    if (! s.primed) { s.mixS = mixT; s.trimS = trimT; }
    s.primed = true;

    const int o = s.curOs.load();
    if (o > 0 && s.ovs[o] != nullptr)
    {
        juce::dsp::AudioBlock<float> blk (ch, (size_t) nch, (size_t) n);
        auto up = s.ovs[o]->processSamplesUp (blk);
        float* upc[2] = { up.getChannelPointer (0), up.getChannelPointer ((size_t) juce::jmin (1, nch - 1)) };
        s.mod->process (upc, nch, (int) up.getNumSamples(), v);
        s.ovs[o]->processSamplesDown (blk);
    }
    else s.mod->process (ch, nch, n, v);
    s.meterOut.store (s.mod->meter.load(), std::memory_order_relaxed);

    const float m0 = s.mixS, t0 = s.trimS;
    s.mixS += (mixT - s.mixS) * a; s.trimS += (trimT - s.trimS) * a;
    for (int i = 0; i < n; ++i)
    {
        const float f = (float) (i + 1) / (float) n;
        const float w = e0 + (e1 - e0) * f, mx = m0 + (s.mixS - m0) * f, tr = t0 + (s.trimS - t0) * f;
        for (int c = 0; c < nch; ++c)
        {
            const float dry = s.dbuf[c][i];
            float wet = ch[c][i];
            if (! std::isfinite (wet)) { wet = 0.0f; s.mod->reset(); }
            wet = (dry + (wet - dry) * mx) * tr;
            ch[c][i] = dry + (wet - dry) * w;
        }
    }
    s.eff = e1;
}

// ------------------------------------------------------------------ audio
void VocalEngineProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals nd;
    const int total = buffer.getNumSamples(), nch = juce::jmin (2, buffer.getNumChannels());
    for (int c = getTotalNumInputChannels(); c < buffer.getNumChannels(); ++c) buffer.clear (c, 0, total);
    if (nch == 0 || ! prepared) return;
    host.update (getPlayHead(), total, fs);
    shared.bpm = host.bpm;

    if (isNonRealtime())   // en render offline se permite crear modulos en el hilo de audio
        for (int i = 0; i < ve::kSlots; ++i)
        {
            const int t = (int) std::lround (pType[i]->load());
            const int o = t > 0 && ve::def (t).nl ? (int) std::lround (pOs->load()) : 0;
            auto& s = rack[i];
            if ((s.curType != t || s.curOs != o) && ! s.hasPending) install (s, makeModule (t, o), t, o);
        }
    if (isNonRealtime())
        for (int i = 3; i <= 4; ++i) if (bottom[i].curType != bottomType (i) && ! bottom[i].hasPending) install (bottom[i], makeModule (bottomType (i), 0), bottomType (i), 0);

    // valores por bloque
    float tgt[ve::kSlots][ve::kParams];
    bool onS[ve::kSlots]; float mixS[ve::kSlots], trimS[ve::kSlots];
    for (int s = 0; s < ve::kSlots; ++s)
    {
        for (int k = 0; k < ve::kParams; ++k) tgt[s][k] = pP[s][k]->load();
        onS[s] = pOn[s]->load() > 0.5f; mixS[s] = pMix[s]->load(); trimS[s] = pTrim[s]->load();
    }
    // efectos de abajo -> valores normalizados de cada modulo
    float bt[6][ve::kParams] {}; bool bon[6] {};
    {
        auto N = [] (int type, int k, float real) { return ve::toNorm (ve::def (type).p[k], real); };
        const float pa = fPamt->load() / 100.0f;
        bon[0] = fPon->load() > 0.5f;
        const float pv[6] = { 80.0f * std::pow (1.0f - pa, 1.3f), fKey->load(), fScale->load(), juce::jmin (100.0f, pa * 200.0f), 40.0f * (1.0f - pa), 1.0f };
        for (int k = 0; k < 6; ++k) bt[0][k] = N (ve::T_PITCH_CORRECTION, k, pv[k]);
        const float form = fForm->load(); bon[1] = std::abs (form) > 0.05f;
        bt[1][0] = N (ve::T_FORMANT_SHIFTER, 0, form); bt[1][1] = 1.0f; bt[1][2] = 0.5f;
        bon[2] = fBon->load() > 0.5f;
        const float dv[5] = { fBamt->load(), 10.0f, 18.0f, 100.0f, 0.0f };
        for (int k = 0; k < 5; ++k) bt[2][k] = N (ve::T_VOCAL_DOUBLER, k, dv[k]);
        // delay y reverb de abajo: se mapean por etiqueta al tipo elegido
        auto fill = [] (int type, float* out, std::initializer_list<std::pair<const char*, float>> vals)
        {
            const auto& d = ve::def (type);
            for (int k = 0; k < ve::kParams; ++k) out[k] = k < d.n ? d.p[k].def : 0.5f;
            for (auto& [lab, real] : vals)
                for (int k = 0; k < d.n; ++k) if (juce::String (d.p[k].label) == lab) out[k] = ve::toNorm (d.p[k], real);
        };
        bon[3] = fDon->load() > 0.5f;
        {
            const int t = bottom[3].curType.load();
            if (t > 0) fill (t, bt[3], { { "SYNC", (float) kDtimeToSync[juce::jlimit (0, 7, (int) std::lround (fDtime->load()))] }, { "FEEDBACK", fDfb->load() }, { "MIX", fDmix->load() },
                                        { "TONE", fDtone->load() }, { "WOW", 2.0f }, { "SAT", 3.0f }, { "DUCK", 70.0f }, { "PATTERN", 1.0f } });
        }
        bon[4] = fRon->load() > 0.5f;
        {
            const int t = bottom[4].curType.load();
            if (t > 0)
            {
                const auto& d = ve::def (t); float dec = 1.5f;
                for (int k = 0; k < d.n; ++k) if (juce::String (d.p[k].label) == "DECAY") dec = d.p[k].a * std::pow (d.p[k].b / d.p[k].a, fRsize->load() / 100.0f);
                fill (t, bt[4], { { "DECAY", dec }, { "SIZE", fRsize->load() * 0.1f }, { "MIX", fRmix->load() }, { "PREDELAY", fRpre->load() }, { "LOW CUT", 220.0f },
                                  { "DAMP", fRdamp->load() }, { "TONE", 8000.0f * std::pow (0.2f, fRdamp->load() / 10.0f) } });
            }
        }
        const float wv = fWidth->load(); bon[5] = std::abs (wv - 100.0f) > 0.5f;
        const float wv4[4] = { wv, wv > 100.0f ? 140.0f : 20.0f, 0.0f, 0.0f };
        for (int k = 0; k < 4; ++k) bt[5][k] = N (ve::T_STEREO_WIDTH, k, wv4[k]);
    }

    const float inT = dbToGain (pIn->load()), outT = dbToGain (pOut->load() <= -59.9f ? -150.0f : pOut->load()), mixT = pMixAll->load() / 100.0f;
    const float powT = pPower->load() > 0.5f ? 1.0f : 0.0f;
    const bool autoCal = pAuto->load() > 0.5f, gm = pGm->load() > 0.5f;
    const float ceil = dbToGain (pCeil->load());
    const float sm = 1.0f - std::exp (-1.0f / (float) (0.02 * fs));
    const bool ngOn = pNg->load() > 0.5f;
    const float ngA = coef (0.5, fs), ngR = coef (60.0, fs), ngOpen = coef (1.5, fs), ngClose = coef (180.0, fs), ngHoldS = (float) (0.12 * fs);
    auto lin2dbF = [] (float g) { return g > 1.0e-7f ? 20.0f * std::log10 (g) : -140.0f; };
    const float momC = coef (400.0, fs), agcC = coef (3000.0, fs), agcS = coef (2500.0, fs), gmC = coef (3000.0, fs), gmS = coef (800.0, fs);
    const float vuC = coef (300.0, fs), pkDecay = std::exp (-1.0f / (float) (0.35 * fs));

    float* io[2] = { buffer.getWritePointer (0), buffer.getWritePointer (nch > 1 ? 1 : 0) };
    float inPk = 0, inSq = 0, oPkL = 0, oPkR = 0, minLim = 1.0f; bool hit = false, clip = false;

    for (int start = 0; start < total; start += 32)
    {
        const int n = juce::jmin (32, total - start);
        float* ch[2] = { io[0] + start, io[1] + start };
        // anillos de seco (antes de la entrada) y analisis
        for (int i = 0; i < n; ++i)
        {
            float mono = 0;
            for (int c = 0; c < nch; ++c) { const float x = ch[c][i]; rawRing[c][(size_t) ((ringPos + i) & (ringSize - 1))] = x; mono += x; if (std::abs (x) >= 0.999f) clip = true; }
            int ap = anPos.load (std::memory_order_relaxed); anRing[(size_t) ap] = mono / (float) nch; anPos.store ((ap + 1) & ((int) anRing.size() - 1), std::memory_order_relaxed);
        }
        inMeter.process (ch[0], ch[nch > 1 ? 1 : 0], n, 0, -1.0f);
        {   // si la entrada queda en silencio digital mas de 12 s (transporte parado) la salida se apaga sola
            float a = 0; for (int c = 0; c < nch; ++c) for (int i = 0; i < n; ++i) a = juce::jmax (a, std::abs (ch[c][i]));
            silentSamples = a < 1.0e-5f ? silentSamples + n : 0.0;
            const float it = silentSamples > fs * 12.0 ? 0.0f : 1.0f;
            idleG = it > idleG ? 1.0f : juce::jmax (it, idleG - (float) n / (float) (0.25 * fs));
        }
        // entrada + calibracion automatica
        for (int i = 0; i < n; ++i)
        {
            inG += (inT - inG) * sm;
            float e = 0;
            for (int c = 0; c < nch; ++c) { ch[c][i] *= inG; const double k = kRlbA[c].p (kPreA[c].p (ch[c][i])); e += (float) (k * k); }
            if (nch == 1) e *= 2.0f;   // un canal mono se mide como si estuviera en los dos lados
            momLvl = e + momC * (momLvl - e);
            if (-0.691f + 10.0f * std::log10 (momLvl + 1e-12f) > -42.0f) agcLvl = e + agcC * (agcLvl - e);   // compuerta: los silencios no cuentan
            const float l = -0.691f + 10.0f * std::log10 (agcLvl + 1e-12f);   // ~LUFS short-term
            float tg = 1.0f;
            if (autoCal) { if (l > -50.0f) { const float t = dbToGain (juce::jlimit (-9.0f, 9.0f, -20.3f - l)); agcG = t + agcS * (agcG - t); } tg = agcG; }
            else { agcG = 1.0f + agcS * (agcG - 1.0f); tg = agcG; }
            // guardia de piso de ruido: el hiss de la interfaz (por debajo de -60 dBFS) no entra a la cadena,
            // asi los compresores y la saturacion no lo levantan cuando no se canta o el transporte esta parado
            float pk = 0; for (int c = 0; c < nch; ++c) pk = juce::jmax (pk, std::abs (ch[c][i] * tg));
            ngEnv = pk + (pk > ngEnv ? ngA : ngR) * (ngEnv - pk);
            float ngT = 1.0f;
            if (ngOn)
            {
                const float l2 = lin2dbF (ngEnv);
                if (l2 > -60.0f) ngHold = ngHoldS; else if (ngHold > 0) ngHold -= 1.0f;
                if (l2 < -60.0f && ngHold <= 0) ngT = dbToGain (-juce::jmin (72.0f, (-60.0f - l2) * 3.0f));
            }
            ngG = ngT + (ngT > ngG ? ngOpen : ngClose) * (ngG - ngT);
            for (int c = 0; c < nch; ++c)
            {
                ch[c][i] *= tg * ngG;
                dryRing[c][(size_t) ((ringPos + i) & (ringSize - 1))] = ch[c][i];
                inPk = juce::jmax (inPk, std::abs (ch[c][i])); inSq += ch[c][i] * ch[c][i];
            }
            preLvl = agcLvl * tg * tg;
        }
        // rack
        for (int s = 0; s < ve::kSlots; ++s)
            if (rack[s].mod != nullptr || rack[s].hasPending.load())
                runSlot (rack[s], ch, nch, n, tgt[s], onS[s], mixS[s], trimS[s]);
        // efectos de abajo
        for (int b = 0; b < 6; ++b) runSlot (bottom[b], ch, nch, n, bt[b], bon[b], 100.0f, 0.0f);

        const int chainLat = totalChainLatency();
        latencyNow = chainLat + safety.latency();
        for (int i = 0; i < n; ++i)
        {
            mixG += (mixT - mixG) * sm; outG += (outT - outG) * sm; powerG += (powT - powerG) * sm;
            float post = 0;
            float smp[2] {};
            for (int c = 0; c < nch; ++c)
            {
                const float dry = dryRing[c][(size_t) ((ringPos + i - chainLat + ringSize * 4) & (ringSize - 1))];
                float y = ch[c][i];
                if (! std::isfinite (y)) y = 0.0f;
                y = dry + (y - dry) * mixG;
                const double k = kRlbB[c].p (kPreB[c].p (y)); post += (float) (k * k);
                smp[c] = y;
            }
            if (nch == 1) post *= 2.0f;
            postLvl = post + gmC * (postLvl - post);
            if (-0.691f + 10.0f * std::log10 (preLvl + 1e-12f) > -50.0f)
            {
                const float corr = juce::jlimit (-18.0f, 18.0f, 10.0f * std::log10 ((preLvl + 1e-12f) / (postLvl + 1e-12f)));
                gmCorr = corr + gmS * (gmCorr - corr);
            }
            const float gmT = gm ? dbToGain (gmCorr) : 1.0f;
            gmG += (gmT - gmG) * sm;
            float l = smp[0] * gmG * outG, r = (nch > 1 ? smp[1] : smp[0]) * gmG * outG;
            // limitador de seguridad: detecta el pico real (entre muestras) y nunca deja pasar el techo
            const float pk = juce::jmax ((float) tp[0].process (l), (float) tp[1].process (r), std::abs (l), std::abs (r));
            minLim = juce::jmin (minLim, safety.process (l, r, pk * 1.045f, ceil));
            l = juce::jlimit (-ceil, ceil, l); r = juce::jlimit (-ceil, ceil, r);
            // encendido / bypass: cruza con la senal original alineada
            const int rp = (ringPos + i - chainLat - safety.latency() + ringSize * 4) & (ringSize - 1);
            const float rl = rawRing[0][(size_t) rp], rr = rawRing[nch > 1 ? 1 : 0][(size_t) rp];
            l = rl + (l - rl) * powerG; r = rr + (r - rr) * powerG;
            l *= idleG; r *= idleG;
            ch[0][i] = l; if (nch > 1) ch[1][i] = r;
            oPkL = juce::jmax (oPkL, std::abs (l)); oPkR = juce::jmax (oPkR, std::abs (r));
            if (std::abs (l) >= ceil * 0.989f || std::abs (r) >= ceil * 0.989f) hit = true;
            const float m2 = 0.5f * (l * l + r * r); vuState = m2 + vuC * (vuState - m2);
        }
        outMeter.process (ch[0], ch[nch > 1 ? 1 : 0], n, 0, pCeil->load());
        ringPos = (ringPos + n) & (ringSize - 1);
    }

    pkL = juce::jmax (oPkL, pkL * std::pow (pkDecay, (float) total)); pkR = juce::jmax (oPkR, pkR * std::pow (pkDecay, (float) total));
    inPeak = gainToDb (inPk); inRms = 10.0f * std::log10 (inSq / (float) juce::jmax (1, total * nch) + 1e-12f);
    outPeakL = gainToDb (pkL); outPeakR = gainToDb (pkR); vu = 10.0f * std::log10 (vuState + 1e-12f);
    limGr = -gainToDb (minLim); gmDb = gainToDb (gmG); agcDb = gainToDb (agcG);
    if (hit) outHit = true;
    if (clip) inClip = true;
}

// ------------------------------------------------------------------ analisis de la voz de entrada (hilo de mensajes)
void VocalEngineProcessor::analyse()
{
    constexpr int order = 12, N = 1 << order;
    static juce::dsp::FFT fft (order);
    std::vector<float> buf ((size_t) N * 2, 0.0f);
    const int sz = (int) anRing.size(), p = anPos.load();
    float pk = 0;
    for (int i = 0; i < N; ++i)
    {
        const float x = anRing[(size_t) ((p - N + i + sz * 2) % sz)];
        pk = juce::jmax (pk, std::abs (x));
        buf[(size_t) i] = x * (0.5f - 0.5f * std::cos (ve::kTwoPi * (float) i / (float) N));
    }
    const float lufs = inMeter.shortTerm.load();
    an.lufs = lufs; an.peak = juce::jmax (an.peak - 0.05f, gainToDb (pk)); an.corr = inMeter.correlation.load();
    if (lufs < -55.0f || pk < 1.0e-4f) return;   // silencio: se mantiene lo ultimo
    fft.performFrequencyOnlyForwardTransform (buf.data());
    const float binHz = (float) (fs / N);
    auto band = [&] (float lo, float hi) { double e = 0; for (int k = juce::jmax (1, (int) (lo / binHz)); k <= juce::jmin (N / 2 - 1, (int) (hi / binHz)); ++k) e += (double) buf[(size_t) k] * buf[(size_t) k]; return e; };
    const double tot = band (80, 16000) + 1e-12;
    auto rel = [&] (float lo, float hi) { return (float) (10.0 * std::log10 (band (lo, hi) / tot + 1e-12)); };
    auto ema = [] (float& v, float x) { v = v == 0.0f ? x : v * 0.85f + x * 0.15f; };
    ema (an.low, rel (40, 150)); ema (an.mud, rel (200, 500)); ema (an.harsh, rel (2000, 5000)); ema (an.sib, rel (5000, 10000)); ema (an.air, rel (10000, 16000));
    for (int b = 0; b < 24; ++b)
    {
        const float lo = 60.0f * std::pow (2.0f, b * 0.37f), hi = lo * std::pow (2.0f, 0.37f);
        const float v = (float) (10.0 * std::log10 (band (lo, hi) / tot + 1e-12));
        an.bands[b] = an.bands[b] == 0.0f ? v : an.bands[b] * 0.7f + v * 0.3f;
    }
    an.stHist.push_back (lufs); if (an.stHist.size() > 150) an.stHist.erase (an.stHist.begin());
    { auto h = an.stHist; std::sort (h.begin(), h.end()); if (h.size() > 5) an.dr = h[(size_t) (h.size() * 0.95)] - h[(size_t) (h.size() * 0.10)]; }
    an.valid = true;
    an.suggestIn = juce::jlimit (-24.0f, 24.0f, -18.0f - lufs);
    an.notes.clear();
    if (an.peak > -1.0f) an.notes.add ("Picos cerca de 0 dBFS: baja la ganancia del preamp al grabar.");
    if (lufs < -30.0f) an.notes.add ("Entrada muy baja: usa CALIBRAR para subirla.");
    else if (lufs > -10.0f) an.notes.add ("Entrada muy fuerte: usa CALIBRAR para bajarla.");
    if (an.low > -9.0f) an.notes.add ("Exceso de graves (efecto proximidad): subi el HPF del preamp.");
    if (an.mud > -2.5f) an.notes.add ("Medios graves embarrados (200-500 Hz): proba un corte en el EQ.");
    if (an.harsh > -9.0f) an.notes.add ("Zona aspera (2-5 kHz) marcada: suma un DYN EQ o baja HMF.");
    if (an.sib > -13.0f) an.notes.add ("Eses fuertes: agrega un DE-ESSER.");
    if (an.dr > 14.0f) an.notes.add ("Mucho rango dinamico: suma LEVELER u OPTO antes del compresor.");
    if (an.corr > 0.98f) an.notes.add ("Voz mono: compatible al 100% con mono.");
    else if (an.corr < 0.3f) an.notes.add ("Fase estereo dudosa: revisa la compatibilidad con mono.");
    if (an.notes.isEmpty()) an.notes.add ("La toma esta equilibrada.");
}

void VocalEngineProcessor::calibrateInput()
{
    const float lufs = inMeter.shortTerm.load();
    if (lufs < -60.0f) return;
    undo.beginNewTransaction();
    setParam ("input", juce::jlimit (-24.0f, 24.0f, -18.0f - lufs));
}

juce::AudioProcessorEditor* VocalEngineProcessor::createEditor() { return new VocalEngineEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new VocalEngineProcessor(); }
