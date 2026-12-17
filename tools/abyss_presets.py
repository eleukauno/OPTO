#!/usr/bin/env python3
"""HUSTLE ABYSS - diseno de los 400 presets de fabrica.

Cada categoria tiene arquetipos de sonido distintos (fuente, configuracion de osciladores, sample,
envolventes, filtro, modulacion, efectos, capas, estereo y caracter). Los parametros se eligen dentro
de rangos musicales de cada arquetipo y se controla que ningun preset quede demasiado cerca de otro.
Salida: presets.inc (C++) y el manifiesto JSON.
"""
import json, math, random, sys, os

OUT_INC = sys.argv[1] if len(sys.argv) > 1 else "presets.inc"
OUT_JSON = sys.argv[2] if len(sys.argv) > 2 else "manifest.json"

INSTR = ["Rhodes", "Dark EP", "Felt Piano", "Grand Piano", "Music Box", "Celesta Glass", "Tubular Bell", "Wood Mallet", "Cathedral Organ",
         "String Ensemble", "Choir Aah", "Ghost Vox", "Cinematic Drone", "Air Texture", "Bowed Metal", "Reverse Swell", "Deep Sub", "808 Tone",
         "Dark Harp", "Glass Pad"]
I = {n: i for i, n in enumerate(INSTR)}
W1 = ["Saw", "Square", "Triangle", "Sine", "Pulse", "Supersaw", "Noise"]
W2 = ["Off"] + W1
FT = ["LP12", "LP24", "LP36", "HP", "BP", "Notch", "Ladder"]
LFOW = ["Sine", "Triangle", "Saw", "Reverse Saw", "Square", "Random Steps", "Sample & Hold"]
LFOD = ["Pitch", "Osc Mix", "Cutoff", "Resonance", "Pan", "Volume", "Pulse Width", "Sample Start", "Reverb Send"]
DIV = ["1/32", "1/16T", "1/16", "1/8T", "1/16.", "1/8", "1/4T", "1/8.", "1/4", "1/2", "1 Bar", "2 Bars", "4 Bars"]
MT = ["None", "Cutoff (All)", "Cutoff A", "Cutoff B", "Cutoff C", "Resonance (All)", "Filter Drive", "Osc Mix", "Detune", "Noise Level",
      "Drift", "LFO Depth", "LFO Rate", "Attack", "Release", "Sample Start", "Layer B Volume", "Layer C Volume", "Distortion Drive",
      "Saturation", "Tape", "Bitcrush Mix", "Chorus Mix", "Phaser Mix", "Delay Mix", "Reverb Mix", "Width", "Glide", "Pitch Wobble", "Sub Level"]
FX = ["dist", "sat", "tape", "crush", "chorus", "phaser", "flanger", "delay", "pingpong", "reverb", "conv", "width", "eq", "comp", "trans"]
IR = ["Black Cathedral", "Iron Plate", "Small Room", "Haunted Hall", "Rusted Spring", "Reverse Bloom"]

# valores por defecto (los mismos que Params.h): solo se escribe lo que cambia
DEF = {}
for L in "abc":
    d = dict(on=1 if L == "a" else 0, solo=0, mute=0, vol=-6, pan=0, oct=3, semi=0, fine=0, src=0, w1=0, w2=0, o2semi=0, o2fine=7, omix=50, pw=50,
             uni=0, det=20, spread=50, sub=0, noise=0, drift=15, phase=0, smp=0, smpStart=0, smpEnd=100, smpRev=0, smpLoop=1, smpMix=70, smpRoot=3,
             ftype=1, cut=12000, res=15, drive=0, kt=50, fenv=0, fvel=20, aA=4, aD=400, aS=80, aR=350, fA=4, fD=500, fS=40, fR=400,
             l1W=0, l1Rate=3, l1Sync=0, l1Div=8, l1Depth=0, l1Dest=0, l1Fade=0, l1Retrig=1, l1Phase=0,
             l2W=0, l2Rate=0.25, l2Sync=0, l2Div=8, l2Depth=0, l2Dest=2, l2Fade=0, l2Retrig=1, l2Phase=0, sendD=0, sendR=0)
    for k, v in d.items():
        DEF[f"{L}_{k}"] = v
DEF.update(master=-4, voices=1, polyMode=0, glide=0, bend=1, velSens=70, mwDest=0, pitchWheel=0, modWheel=0)
for i, f in enumerate(FX):
    DEF[f + "_on"] = 0; DEF[f + "_mix"] = 25 if f in ("delay", "pingpong", "reverb", "conv") else 100; DEF[f + "_out"] = 0
DEF.update(dist_drive=35, dist_tone=5000, sat_amount=30, tape_drive=30, tape_wow=25, crush_bits=10, crush_rate=4, chorus_rate=0.6, chorus_depth=40,
           phaser_rate=0.3, phaser_depth=60, phaser_fb=40, flanger_rate=0.2, flanger_depth=50, flanger_fb=45, delay_div=7, delay_fb=35, delay_tone=4500,
           pingpong_div=5, pingpong_fb=40, reverb_size=70, reverb_damp=45, conv_ir=0, width_amount=130, eq_low=0, eq_mid=0, eq_midf=900, eq_high=0,
           comp_thr=-14, comp_ratio=3, trans_attack=20, trans_sustain=0)
for m in range(1, 5):
    DEF[f"m{m}"] = 0
    for s in range(1, 4):
        DEF[f"m{m}t{s}"] = 0; DEF[f"m{m}a{s}"] = 50
DEF.update(arp_on=0, arp_mode=0, arp_oct=0, arp_rate=2, arp_gate=60, arp_swing=0, arp_vel=0, arp_latch=0,
           seq_on=0, seq_dest=0, seq_rate=2, seq_swing=0, seq_depth=50, seq_accent=0, seq_len=15, seq_glide=10)
for s in range(16):
    DEF[f"seq_v{s}"] = 80 if s % 4 == 0 else (30 if s % 2 == 0 else -20)
    DEF[f"seq_g{s}"] = 1
    DEF[f"seq_a{s}"] = 100 if s % 4 == 0 else 70

R = random.Random(1111)
def rr(a, b): return R.uniform(a, b)
def ri(a, b): return R.randint(a, b)
def pick(lst): return R.choice(lst)
def chance(p): return R.random() < p

class P:
    def __init__(self):
        self.v = {}
        self.layers_desc = []
        self.tags = {}
    def L(self, l, **kw):
        for k, x in kw.items():
            self.v[f"{l}_{k}"] = x
    def G(self, **kw):
        self.v.update(kw)
    def fx(self, name, **kw):
        self.v[name + "_on"] = 1
        for k, x in kw.items():
            self.v[f"{name}_{k}"] = x
    def macros(self, m):
        # m: lista de 4 listas de (target, amount)
        for i, slots in enumerate(m):
            for j, (t, a) in enumerate(slots[:3]):
                self.v[f"m{i+1}t{j+1}"] = MT.index(t)
                self.v[f"m{i+1}a{j+1}"] = a

def env(p, l, a, d, s, r): p.L(l, aA=round(a, 1), aD=round(d, 1), aS=round(s, 1), aR=round(r, 1))
def fenv(p, l, a, d, s, r, amt): p.L(l, fA=round(a, 1), fD=round(d, 1), fS=round(s, 1), fR=round(r, 1), fenv=round(amt, 1))

def lfo(p, l, k, wave, rate, depth, dest, sync=None, fade=0, retrig=1):
    pre = f"l{k}"
    d = {pre + "W": LFOW.index(wave), pre + "Depth": round(depth, 1), pre + "Dest": LFOD.index(dest), pre + "Retrig": retrig}
    if sync is not None: d[pre + "Sync"] = 1; d[pre + "Div"] = DIV.index(sync)
    else: d[pre + "Rate"] = round(rate, 3)
    if fade: d[pre + "Fade"] = round(fade)
    p.L(l, **d)

def space(p, size, amount, kind="reverb"):
    if kind == "conv":
        p.fx("conv", ir=pick([0, 3, 5, 1]), mix=round(amount))
    else:
        p.fx("reverb", size=round(size), damp=round(rr(30, 75)), mix=round(amount))

# ------------------------------------------------------------------ capas reutilizables
def atmo_layer(p, l, vol=(-16, -9), dark=True):
    kind = pick(["air", "drone", "vox", "strings", "glass", "noise", "metal"])
    if kind == "noise":
        p.L(l, on=1, src=0, w1=W1.index("Noise"), ftype=FT.index("BP"), cut=round(rr(500, 3000)), res=round(rr(30, 70)), vol=round(rr(*vol), 1))
        desc = "filtered noise breath"
    else:
        inst = {"air": "Air Texture", "drone": "Cinematic Drone", "vox": "Ghost Vox", "strings": "String Ensemble", "glass": "Glass Pad", "metal": "Bowed Metal"}[kind]
        p.L(l, on=1, src=1, smp=I[inst], vol=round(rr(*vol), 1), cut=round(rr(1500, 7000) if dark else rr(5000, 14000)), ftype=FT.index("LP12"))
        desc = inst.lower()
    env(p, l, rr(300, 1800), rr(800, 3000), rr(60, 100), rr(1500, 4500))
    p.L(l, pan=round(rr(-30, 30)), sendR=round(rr(30, 70)))
    if chance(0.6): lfo(p, l, 2, pick(["Sine", "Triangle", "Random Steps"]), rr(0.05, 0.4), rr(15, 45), pick(["Cutoff", "Pan", "Volume"]))
    return desc

def sub_layer(p, l, vol=(-12, -7), kind=None):
    kind = kind or pick(["sine", "tri", "deep", "808"])
    if kind == "deep": p.L(l, on=1, src=1, smp=I["Deep Sub"], oct=2, vol=round(rr(*vol), 1), ftype=FT.index("LP12"), cut=round(rr(300, 900)))
    elif kind == "808": p.L(l, on=1, src=1, smp=I["808 Tone"], oct=2, vol=round(rr(*vol), 1), smpLoop=0, ftype=FT.index("LP24"), cut=round(rr(500, 1500)))
    else: p.L(l, on=1, src=0, w1=W1.index("Sine" if kind == "sine" else "Triangle"), oct=2, vol=round(rr(*vol), 1), ftype=FT.index("LP12"), cut=round(rr(300, 1200)), drift=5)
    env(p, l, rr(2, 30), rr(400, 1500), rr(70, 100), rr(150, 700))
    return {"sine": "sine sub", "tri": "triangle sub", "deep": "deep sub", "808": "808 tone"}[kind]

# ------------------------------------------------------------------ arquetipos por categoria
def analog_synth(p):
    w1 = pick(["Saw", "Square", "Pulse", "Supersaw", "Saw", "Triangle"])
    w2 = pick(["Saw", "Square", "Triangle", "Off", "Pulse", "Sine"])
    semi2 = pick([0, 0, -12, 7, 12, -5, 5, 0])
    p.L("a", src=0, w1=W1.index(w1), w2=W2.index(w2), o2semi=semi2, o2fine=round(rr(3, 18)), omix=round(rr(30, 70)), pw=round(rr(20, 50)),
        uni=ri(1, 5), det=round(rr(12, 48)), spread=round(rr(40, 95)), drift=round(rr(15, 50)), ftype=pick([1, 1, 0, 6, 2]),
        cut=round(rr(500, 4500)), res=round(rr(8, 45)), kt=round(rr(30, 80)), vol=round(rr(-9, -6), 1), sub=round(pick([0, 0, rr(10, 35)])))
    fenv(p, "a", rr(2, 50), rr(300, 2000), rr(10, 60), rr(300, 1500), rr(10, 55))
    env(p, "a", pick([rr(2, 20), rr(30, 400)]), rr(400, 2000), rr(45, 90), rr(300, 1800))
    lfo(p, "a", 1, "Sine", rr(4.5, 6.0), rr(4, 10), "Pitch", fade=rr(300, 1200))
    lfo(p, "a", 2, pick(["Triangle", "Sine", "Random Steps"]), rr(0.08, 0.6), rr(10, 40), pick(["Cutoff", "Osc Mix", "Pulse Width", "Pan"]))
    d = [f"{w1.lower()}{' + ' + w2.lower() if w2 != 'Off' else ''} analog voice"]
    if chance(0.5): d.append(atmo_layer(p, "b"))
    if chance(0.45): d.append(sub_layer(p, "c"))
    if chance(0.6): p.fx("chorus", rate=round(rr(0.2, 1.2), 2), depth=round(rr(25, 60)), mix=round(rr(30, 60)))
    if chance(0.5): p.fx("tape", drive=round(rr(15, 55)), wow=round(rr(10, 45)), mix=round(rr(50, 100)))
    if chance(0.4): p.fx("delay", div=pick([5, 7, 3, 8]), fb=round(rr(20, 45)), mix=round(rr(10, 25)))
    space(p, rr(55, 85), rr(18, 35), pick(["reverb", "reverb", "conv"]))
    p.macros([[("Cutoff (All)", 70), ("Resonance (All)", 20)], [("LFO Depth", 80), ("Pitch Wobble", 30)], [("Reverb Mix", 60), ("Width", 40)], [("Tape", 70), ("Drift", 50)]])
    p.tags.update(type="synth", src="analog" if p.v.get("b_src", 0) != 1 else "hybrid")
    return d

def bell_pluck(p):
    mode = pick(["bellSample", "bellSample", "pluckAnalog", "fmish", "hollow", "harp"])
    d = []
    if mode == "bellSample":
        inst = pick(["Tubular Bell", "Celesta Glass", "Music Box", "Wood Mallet"])
        p.L("a", src=pick([1, 1, 2]), smp=I[inst], smpLoop=0, ftype=pick([0, 1]), cut=round(rr(3000, 14000)), res=round(rr(5, 30)), w1=W1.index(pick(["Sine", "Triangle"])), smpMix=round(rr(60, 90)))
        env(p, "a", rr(0, 4), rr(900, 3500), rr(0, 25), rr(800, 3000)); d.append(inst.lower())
        if chance(0.5): p.L("a", fine=pick([-14, 12, -8, 10]))
    elif mode == "pluckAnalog":
        w = pick(["Saw", "Square", "Pulse", "Triangle"])
        p.L("a", src=0, w1=W1.index(w), w2=W2.index(pick(["Off", "Sine", "Square"])), o2semi=pick([12, 19, 7, 0]), uni=ri(0, 2), det=round(rr(8, 25)), ftype=pick([1, 6, 2]), cut=round(rr(300, 1500)), res=round(rr(20, 50)))
        fenv(p, "a", rr(0, 5), rr(150, 600), rr(0, 10), rr(200, 600), rr(40, 75))
        env(p, "a", rr(0, 3), rr(250, 900), rr(0, 15), rr(250, 900)); d.append(f"{w.lower()} pluck")
    elif mode == "fmish":
        p.L("a", src=0, w1=W1.index("Sine"), w2=W2.index(pick(["Triangle", "Sine"])), o2semi=pick([19, 24, 28, 31]), o2fine=round(rr(10, 40)), omix=round(rr(25, 50)), ftype=0, cut=round(rr(5000, 15000)))
        env(p, "a", rr(0, 3), rr(800, 2500), rr(0, 20), rr(800, 2500)); d.append("detuned metallic sine bell")
    elif mode == "hollow":
        p.L("a", src=0, w1=W1.index(pick(["Square", "Pulse"])), pw=round(rr(10, 30)), ftype=FT.index(pick(["BP", "Notch"])), cut=round(rr(600, 2500)), res=round(rr(35, 70)))
        env(p, "a", rr(0, 5), rr(400, 1400), rr(0, 30), rr(500, 1500)); d.append("hollow band-passed tone")
    else:
        p.L("a", src=1, smp=I["Dark Harp"], smpLoop=0, ftype=1, cut=round(rr(2000, 9000)))
        env(p, "a", 0, rr(1200, 3000), 0, rr(600, 2000)); d.append("dark harp")
    p.L("a", vol=round(rr(-8, -5), 1))
    if chance(0.35): lfo(p, "a", 1, "Sine", rr(4, 7), rr(3, 8), "Pitch")
    if chance(0.45): d.append(atmo_layer(p, "b", vol=(-20, -13)))
    if chance(0.3): d.append(sub_layer(p, "c", vol=(-16, -10)))
    if chance(0.5): p.fx("pingpong", div=pick([5, 3, 7, 2]), fb=round(rr(25, 55)), mix=round(rr(15, 30)))
    else: p.fx("delay", div=pick([7, 5, 8]), fb=round(rr(25, 50)), mix=round(rr(12, 25)))
    if chance(0.3): p.fx("crush", bits=round(rr(6, 11), 1), rate=round(rr(1, 6), 1), mix=round(rr(20, 50)))
    space(p, rr(60, 92), rr(22, 42), pick(["reverb", "conv"]))
    p.macros([[("Cutoff A", 60), ("Release", 40)], [("LFO Depth", 70), ("Delay Mix", 40)], [("Reverb Mix", 70), ("Delay Mix", 30)], [("Bitcrush Mix", 60), ("Sample Start", 30)]])
    p.tags.update(type="bell" if mode in ("bellSample", "fmish", "hollow") else "pluck", src="sample" if mode in ("bellSample", "harp") else "analog")
    return d

def keys(p):
    inst = pick(["Rhodes", "Rhodes", "Dark EP", "Felt Piano", "Grand Piano", "Dark EP", "Cathedral Organ"])
    hybrid = chance(0.4)
    p.L("a", src=2 if hybrid else 1, smp=I[inst], smpLoop=1 if inst == "Cathedral Organ" else 0, ftype=pick([0, 1]), cut=round(rr(1800, 9000)), res=round(rr(5, 25)),
        w1=W1.index(pick(["Sine", "Triangle", "Saw"])), w2=0, smpMix=round(rr(65, 90)), vol=round(rr(-8, -5), 1), drift=round(rr(5, 25)))
    if inst == "Cathedral Organ": env(p, "a", rr(10, 60), 800, rr(85, 100), rr(300, 900))
    else: env(p, "a", rr(0, 6), rr(1200, 4000), rr(10, 45), rr(400, 1400))
    d = [inst.lower() + (" with analog body" if hybrid else "")]
    proc = pick(["tape", "chorus", "phaser", "crush", "clean", "tape"])
    if proc == "tape": p.fx("tape", drive=round(rr(25, 70)), wow=round(rr(20, 60)), mix=100); d.append("worn tape")
    elif proc == "chorus": p.fx("chorus", rate=round(rr(0.3, 1.5), 2), depth=round(rr(30, 70)), mix=round(rr(35, 70))); d.append("chorus")
    elif proc == "phaser": p.fx("phaser", rate=round(rr(0.1, 0.8), 2), depth=round(rr(40, 80)), fb=round(rr(20, 60)), mix=round(rr(40, 70))); d.append("slow phaser")
    elif proc == "crush": p.fx("crush", bits=round(rr(7, 12), 1), rate=round(rr(1.5, 5), 1), mix=round(rr(30, 60))); d.append("bit-reduced")
    if chance(0.5): lfo(p, "a", 2, "Sine", rr(3.5, 6.0), rr(10, 30), pick(["Volume", "Pan"]))   # tremolo / auto-pan
    if chance(0.4): d.append(atmo_layer(p, "b", vol=(-22, -14)))
    if chance(0.35): d.append(sub_layer(p, "c", vol=(-16, -10)))
    if chance(0.4): p.fx("eq", low=round(rr(-2, 4), 1), mid=round(rr(-5, 1), 1), midf=round(rr(400, 1500)), high=round(rr(-8, -1), 1))
    space(p, rr(45, 80), rr(15, 30), pick(["reverb", "conv"]))
    p.macros([[("Cutoff A", 70), ("Saturation", 30)], [("LFO Depth", 80), ("Chorus Mix", 40)], [("Reverb Mix", 60), ("Delay Mix", 30)], [("Tape", 80), ("Bitcrush Mix", 30)]])
    p.tags.update(type="keys", src="hybrid" if hybrid else "sample")
    return d

def pad(p):
    mode = pick(["superpad", "strpad", "glass", "drone", "pwm", "superpad"])
    d = []
    if mode == "superpad":
        p.L("a", src=0, w1=W1.index("Supersaw"), w2=W2.index(pick(["Saw", "Triangle", "Off"])), o2semi=pick([12, 7, -12]), uni=ri(4, 6), det=round(rr(25, 60)), spread=round(rr(70, 100)), ftype=1, cut=round(rr(800, 3500)), res=round(rr(10, 30)))
        d.append("wide supersaw pad")
    elif mode == "strpad":
        p.L("a", src=2, smp=I["String Ensemble"], w1=W1.index("Saw"), uni=ri(2, 4), det=round(rr(15, 35)), ftype=1, cut=round(rr(1200, 5000)), smpMix=round(rr(60, 85))); d.append("string-synth pad")
    elif mode == "glass":
        p.L("a", src=2, smp=I["Glass Pad"], w1=W1.index("Triangle"), w2=W2.index("Sine"), o2semi=12, ftype=0, cut=round(rr(3000, 9000)), smpMix=round(rr(60, 85))); d.append("glass FM pad")
    elif mode == "drone":
        p.L("a", src=1, smp=I["Cinematic Drone"], ftype=1, cut=round(rr(900, 4000)), res=round(rr(10, 35))); d.append("cinematic drone pad")
    else:
        p.L("a", src=0, w1=W1.index("Pulse"), w2=W2.index("Pulse"), o2fine=round(rr(8, 20)), pw=round(rr(25, 45)), ftype=pick([1, 6]), cut=round(rr(900, 3000)))
        lfo(p, "a", 1, "Triangle", rr(0.2, 0.9), rr(30, 60), "Pulse Width"); d.append("PWM pad")
    p.L("a", vol=round(rr(-9, -6), 1), drift=round(rr(15, 40)))
    env(p, "a", rr(400, 2600), rr(1500, 4000), rr(70, 100), rr(1800, 6000))
    fenv(p, "a", rr(600, 3000), rr(1500, 5000), rr(40, 80), rr(1500, 5000), rr(10, 35))
    if "l1Dest" not in str(p.v): lfo(p, "a", 1, pick(["Sine", "Triangle"]), rr(0.05, 0.3), rr(15, 40), "Cutoff")
    lfo(p, "a", 2, pick(["Sine", "Random Steps", "Triangle"]), rr(0.05, 0.25), rr(20, 55), pick(["Pan", "Osc Mix", "Cutoff"]))
    d.append(atmo_layer(p, "b", vol=(-15, -9)))
    if chance(0.5): d.append(sub_layer(p, "c", vol=(-17, -11), kind=pick(["sine", "deep"])))
    if chance(0.5): p.fx("chorus", rate=round(rr(0.1, 0.5), 2), depth=round(rr(40, 80)), mix=round(rr(30, 60)))
    if chance(0.3): p.fx("phaser", rate=round(rr(0.05, 0.3), 2), depth=round(rr(40, 80)), mix=round(rr(30, 60)))
    p.fx("width", amount=round(rr(120, 170)))
    space(p, rr(75, 98), rr(30, 50), pick(["reverb", "conv", "conv"]))
    p.macros([[("Cutoff (All)", 60), ("Attack", -40)], [("LFO Rate", 50), ("LFO Depth", 60)], [("Reverb Mix", 60), ("Width", 50)], [("Layer B Volume", 50), ("Noise Level", 40)]])
    p.tags.update(type="pad", src="hybrid" if p.v.get("a_src") == 2 or p.v.get("b_src") == 1 else "analog")
    return d

def haunted(p):
    inst = pick(["Air Texture", "Ghost Vox", "Bowed Metal", "Reverse Swell", "Cinematic Drone", "Choir Aah", "Ghost Vox"])
    rev = chance(0.4) or inst == "Reverse Swell"
    p.L("a", src=1, smp=I[inst], smpRev=1 if rev and inst != "Reverse Swell" else 0, smpLoop=1, smpStart=round(rr(0, 30)), ftype=pick([0, 1, 4]), cut=round(rr(800, 6000)), res=round(rr(15, 55)), vol=round(rr(-9, -6), 1))
    env(p, "a", rr(600, 3500), rr(2000, 5000), rr(70, 100), rr(2500, 8000))
    lfo(p, "a", 1, pick(["Random Steps", "Sample & Hold", "Sine"]), rr(0.1, 2.5), rr(15, 45), pick(["Cutoff", "Pan", "Pitch" if chance(0.3) else "Volume"]))
    lfo(p, "a", 2, "Sine", rr(0.03, 0.15), rr(20, 50), pick(["Sample Start", "Cutoff", "Pan"]))
    d = [("reversed " if rev else "") + inst.lower()]
    d.append(atmo_layer(p, "b", vol=(-14, -8)))
    if chance(0.55): d.append(sub_layer(p, "c", vol=(-18, -11), kind=pick(["deep", "sine"])))
    if chance(0.5): p.fx("flanger", rate=round(rr(0.05, 0.3), 2), depth=round(rr(30, 80)), fb=round(rr(-60, 60)), mix=round(rr(25, 55)))
    if chance(0.4): p.fx("crush", bits=round(rr(5, 10), 1), rate=round(rr(2, 12), 1), mix=round(rr(15, 40)))
    if chance(0.5): p.fx("delay", div=pick([9, 10, 8]), fb=round(rr(45, 70)), tone=round(rr(1200, 3000)), mix=round(rr(15, 30)))
    space(p, rr(85, 100), rr(35, 60), pick(["conv", "reverb"]))
    if chance(0.5): p.fx("conv", ir=pick([3, 5, 0]), mix=round(rr(25, 45)))
    p.macros([[("Cutoff (All)", 60), ("Resonance (All)", 30)], [("LFO Depth", 80), ("LFO Rate", 40)], [("Reverb Mix", 50), ("Delay Mix", 50)], [("Bitcrush Mix", 50), ("Sample Start", 50)]])
    p.tags.update(type="texture", src="sample")
    return d

def lead(p):
    w = pick(["Saw", "Square", "Pulse", "Supersaw", "Saw", "Triangle"])
    p.G(polyMode=pick([1, 2, 2]), glide=round(rr(25, 180)), mwDest=0)
    p.L("a", src=0, w1=W1.index(w), w2=W2.index(pick(["Saw", "Square", "Off", "Sine"])), o2semi=pick([0, 12, -12, 7]), o2fine=round(rr(4, 14)), uni=ri(0, 3), det=round(rr(10, 35)),
        ftype=pick([1, 6, 0]), cut=round(rr(1200, 6000)), res=round(rr(15, 45)), drive=round(rr(10, 55)), vol=round(rr(-9, -6), 1), sub=round(pick([0, rr(10, 30)])))
    env(p, "a", rr(1, 25), rr(300, 1500), rr(60, 95), rr(150, 600))
    fenv(p, "a", rr(1, 30), rr(200, 900), rr(30, 70), rr(200, 600), rr(15, 45))
    lfo(p, "a", 1, "Sine", rr(4.8, 6.2), rr(8, 14), "Pitch", fade=rr(250, 900))
    d = [f"mono {w.lower()} lead with glide"]
    if chance(0.6):
        if chance(0.5): p.fx("dist", drive=round(rr(20, 60)), tone=round(rr(2500, 8000)), mix=round(rr(40, 80)))
        else: p.fx("sat", amount=round(rr(25, 60)), mix=round(rr(50, 100)))
    if chance(0.4): p.L("b", on=1, src=0, w1=W1.index(pick(["Square", "Saw", "Triangle"])), oct=4, vol=round(rr(-20, -14), 1), ftype=1, cut=round(rr(1500, 5000))); env(p, "b", 5, 800, 80, 300); d.append("octave-up shadow")
    if chance(0.35): d.append(sub_layer(p, "c", vol=(-16, -10)))
    p.fx("delay", div=pick([5, 7, 3]), fb=round(rr(25, 50)), mix=round(rr(15, 28)))
    space(p, rr(50, 80), rr(15, 30))
    p.macros([[("Cutoff A", 70), ("Filter Drive", 40)], [("Pitch Wobble", 60), ("LFO Rate", 30)], [("Delay Mix", 60), ("Reverb Mix", 40)], [("Distortion Drive", 70), ("Saturation", 40)]])
    p.tags.update(type="lead", src="analog")
    return d

def bass(p):
    mode = pick(["reese", "sub", "808", "dist", "analog", "reese"])
    p.G(polyMode=pick([1, 2, 0]), glide=round(pick([0, rr(30, 120)])))
    d = []
    if mode == "reese":
        p.L("a", src=0, w1=0, w2=W2.index("Saw"), o2fine=round(rr(15, 35)), uni=ri(1, 3), det=round(rr(30, 60)), spread=round(rr(20, 60)), ftype=1, cut=round(rr(300, 1200)), res=round(rr(10, 35)), oct=2)
        lfo(p, "a", 2, "Sine", rr(0.2, 1.2), rr(15, 40), "Cutoff"); d.append("detuned reese")
    elif mode == "sub":
        p.L("a", src=0, w1=W1.index(pick(["Sine", "Triangle"])), oct=2, ftype=0, cut=round(rr(500, 2000)), drift=5); d.append("deep sine bass")
    elif mode == "808":
        p.L("a", src=1, smp=I["808 Tone"], smpLoop=0, oct=2, ftype=1, cut=round(rr(800, 4000))); d.append("tonal 808")
        if chance(0.6): p.fx("dist", drive=round(rr(15, 45)), tone=round(rr(1500, 5000)), mix=round(rr(30, 70)))
    elif mode == "dist":
        p.L("a", src=0, w1=W1.index(pick(["Square", "Saw", "Pulse"])), sub=round(rr(30, 60)), oct=2, ftype=6, cut=round(rr(400, 1800)), res=round(rr(20, 50)), drive=round(rr(40, 80)))
        p.fx("dist", drive=round(rr(30, 70)), tone=round(rr(1500, 4000)), mix=round(rr(50, 90))); d.append("driven analog bass")
    else:
        p.L("a", src=0, w1=W1.index(pick(["Saw", "Square"])), w2=W2.index("Sine"), o2semi=-12, omix=round(rr(40, 70)), oct=2, ftype=pick([1, 6]), cut=round(rr(300, 1100)), res=round(rr(15, 40)))
        fenv(p, "a", rr(0, 5), rr(150, 600), rr(10, 40), rr(150, 400), rr(25, 55)); d.append("plucked analog bass")
    p.L("a", vol=round(rr(-8, -5), 1))
    env(p, "a", rr(0, 8), rr(300, 2500), rr(50, 100), rr(80, 450))
    if chance(0.4) and mode not in ("sub",): d.append(sub_layer(p, "c", vol=(-12, -8), kind="sine"))
    if chance(0.25): p.L("b", on=1, src=1, smp=I[pick(["Air Texture", "Cinematic Drone"])], vol=round(rr(-24, -17), 1), ftype=1, cut=2500); env(p, "b", 400, 2000, 80, 1500); d.append("dark air")
    if chance(0.5): p.fx("comp", thr=round(rr(-24, -12), 1), ratio=round(rr(3, 6), 1))
    if chance(0.4): p.fx("sat", amount=round(rr(20, 50)), mix=round(rr(60, 100)))
    p.fx("reverb", size=round(rr(30, 55)), damp=60, mix=round(rr(3, 10)))
    p.macros([[("Cutoff A", 70), ("Resonance (All)", 30)], [("LFO Depth", 70), ("Glide", 40)], [("Reverb Mix", 30), ("Width", 30)], [("Distortion Drive", 70), ("Sub Level", 40)]])
    p.tags.update(type="bass", src="sample" if mode == "808" else "analog")
    return d

def strings_choirs(p):
    inst = pick(["String Ensemble", "Choir Aah", "Ghost Vox", "String Ensemble", "Choir Aah"])
    p.L("a", src=pick([1, 1, 2]), smp=I[inst], w1=W1.index("Saw"), uni=ri(1, 3), det=round(rr(10, 30)), smpMix=round(rr(70, 90)), ftype=pick([0, 1]), cut=round(rr(1800, 8000)), res=round(rr(5, 20)), vol=round(rr(-8, -5), 1))
    env(p, "a", rr(150, 1200), rr(1500, 4000), rr(75, 100), rr(1200, 4000))
    lfo(p, "a", 1, "Sine", rr(4.5, 5.8), rr(4, 9), "Pitch", fade=rr(400, 1500))
    d = [inst.lower()]
    other = pick(["Choir Aah", "String Ensemble", "Ghost Vox", "Cathedral Organ", "Bowed Metal"])
    if other != inst:
        p.L("b", on=1, src=1, smp=I[other], oct=pick([3, 4, 2]), vol=round(rr(-16, -10), 1), ftype=1, cut=round(rr(1500, 6000)))
        env(p, "b", rr(300, 1500), 2500, rr(70, 100), rr(1500, 4000)); d.append(other.lower() + " octave layer")
    if chance(0.5): p.L("c", on=1, src=1, smp=I[pick(["String Ensemble", "Cinematic Drone"])], oct=2, vol=round(rr(-16, -10), 1), ftype=1, cut=round(rr(800, 2500))); env(p, "c", rr(300, 1200), 3000, 90, 2500); d.append("low ensemble")
    p.fx("width", amount=round(rr(115, 160)))
    space(p, rr(80, 98), rr(30, 50), pick(["conv", "reverb", "conv"]))
    if chance(0.35): p.fx("chorus", rate=round(rr(0.1, 0.4), 2), depth=round(rr(20, 50)), mix=round(rr(25, 50)))
    p.macros([[("Cutoff (All)", 60), ("Attack", -40)], [("LFO Depth", 70), ("Pitch Wobble", 30)], [("Reverb Mix", 60), ("Width", 50)], [("Layer B Volume", 60), ("Tape", 40)]])
    p.tags.update(type="choir" if "Choir" in inst or "Vox" in inst else "strings", src="sample" if p.v.get("a_src") == 1 else "hybrid")
    return d

def arp_seq(p):
    usearp = chance(0.65)
    d = []
    w = pick(["Saw", "Square", "Pulse", "Triangle", "Supersaw"])
    if chance(0.35):
        inst = pick(["Tubular Bell", "Celesta Glass", "Dark Harp", "Rhodes", "Wood Mallet", "Music Box"])
        p.L("a", src=pick([1, 2]), smp=I[inst], smpLoop=0, w1=W1.index(w), ftype=1, cut=round(rr(2000, 8000))); d.append(inst.lower())
    else:
        p.L("a", src=0, w1=W1.index(w), w2=W2.index(pick(["Off", "Square", "Saw"])), o2semi=pick([12, 0, 7]), uni=ri(0, 2), det=round(rr(10, 25)), ftype=pick([1, 6]), cut=round(rr(500, 2500)), res=round(rr(25, 55)))
        fenv(p, "a", rr(0, 4), rr(120, 450), rr(0, 15), rr(150, 400), rr(35, 70)); d.append(f"{w.lower()} sequence voice")
    p.L("a", vol=round(rr(-9, -6), 1))
    if usearp:
        env(p, "a", rr(0, 4), rr(150, 700), rr(0, 30), rr(150, 600))
        p.G(arp_on=1, arp_mode=ri(0, 5), arp_oct=ri(0, 2), arp_rate=pick([2, 2, 1, 3, 5]), arp_gate=round(rr(30, 80)), arp_swing=round(pick([0, rr(10, 35)])), arp_vel=ri(0, 5))
        d.append(f"{['up', 'down', 'up/down', 'random', 'chord', 'as-played'][p.v['arp_mode']]} arpeggio")
    else:
        env(p, "a", rr(5, 200), rr(800, 2000), rr(70, 100), rr(400, 1500))
        p.G(seq_on=1, seq_dest=pick([0, 2, 0, 4]), seq_rate=pick([2, 2, 1, 5]), seq_depth=round(rr(45, 85)), seq_glide=round(rr(0, 30)), seq_len=pick([15, 15, 7, 11]), seq_accent=round(pick([0, rr(20, 60)])))
        pat = [round(rr(-100, 100)) for _ in range(16)]
        gates = [1 if chance(0.75) else 0 for _ in range(16)]
        for s in range(16): p.v[f"seq_v{s}"] = pat[s]; p.v[f"seq_g{s}"] = gates[s]; p.v[f"seq_a{s}"] = round(rr(40, 100))
        d.append(["filter", "pitch", "gated", "pan", "osc-morph", "reverb"][p.v["seq_dest"]] + " step sequence")
    if chance(0.5): d.append(atmo_layer(p, "b", vol=(-20, -13)))
    if chance(0.4): d.append(sub_layer(p, "c", vol=(-15, -9)))
    p.fx("pingpong", div=pick([5, 3, 7]), fb=round(rr(30, 55)), mix=round(rr(15, 30)))
    space(p, rr(60, 85), rr(18, 35))
    p.macros([[("Cutoff A", 70), ("Resonance (All)", 30)], [("LFO Depth", 60), ("Delay Mix", 40)], [("Reverb Mix", 60), ("Delay Mix", 40)], [("Distortion Drive", 50), ("Bitcrush Mix", 40)]])
    p.tags.update(type="arp", src="analog" if p.v.get("a_src", 0) == 0 else "hybrid")
    return d

def hybrid(p):
    d = []
    inst = pick(["Rhodes", "Dark EP", "Felt Piano", "Tubular Bell", "Celesta Glass", "Music Box", "Dark Harp", "Grand Piano", "Wood Mallet", "Choir Aah", "Glass Pad"])
    p.L("a", src=2, smp=I[inst], w1=W1.index(pick(["Saw", "Square", "Triangle", "Sine", "Supersaw"])), w2=W2.index(pick(["Off", "Sine", "Saw"])), uni=ri(0, 3), det=round(rr(10, 35)),
        smpMix=round(rr(55, 85)), smpLoop=0 if inst not in ("Choir Aah", "Glass Pad") else 1, ftype=pick([0, 1, 6]), cut=round(rr(1500, 8000)), res=round(rr(8, 35)), vol=round(rr(-8, -5), 1), drift=round(rr(10, 35)))
    if inst in ("Choir Aah", "Glass Pad"): env(p, "a", rr(100, 800), 2000, rr(70, 100), rr(1200, 3000))
    else: env(p, "a", rr(0, 10), rr(900, 3500), rr(5, 40), rr(500, 2000))
    d.append(f"{inst.lower()} fused with analog oscillators")
    d.append(atmo_layer(p, "b", vol=(-15, -9)))
    d.append(sub_layer(p, "c", vol=(-15, -9)))
    chain = R.sample(["tape", "crush", "chorus", "phaser", "sat", "dist", "flanger"], k=ri(2, 3))
    for c in chain:
        if c == "tape": p.fx("tape", drive=round(rr(20, 60)), wow=round(rr(15, 55)), mix=100)
        elif c == "crush": p.fx("crush", bits=round(rr(6, 12), 1), rate=round(rr(1, 6), 1), mix=round(rr(20, 50)))
        elif c == "chorus": p.fx("chorus", rate=round(rr(0.2, 1.2), 2), depth=round(rr(30, 70)), mix=round(rr(30, 60)))
        elif c == "phaser": p.fx("phaser", rate=round(rr(0.05, 0.6), 2), depth=round(rr(30, 80)), fb=round(rr(20, 60)), mix=round(rr(30, 60)))
        elif c == "sat": p.fx("sat", amount=round(rr(20, 60)), mix=round(rr(50, 100)))
        elif c == "dist": p.fx("dist", drive=round(rr(15, 45)), tone=round(rr(2000, 6000)), mix=round(rr(25, 55)))
        else: p.fx("flanger", rate=round(rr(0.05, 0.4), 2), depth=round(rr(30, 70)), fb=round(rr(-50, 50)), mix=round(rr(20, 45)))
    d.append(" + ".join(chain) + " processing")
    if chance(0.4): lfo(p, "a", 2, pick(["Sine", "Triangle", "Random Steps"]), rr(0.1, 1.0), rr(15, 40), pick(["Cutoff", "Osc Mix", "Pan"]))
    if chance(0.5): p.fx("delay", div=pick([5, 7, 8, 3]), fb=round(rr(20, 50)), mix=round(rr(10, 25)))
    space(p, rr(60, 92), rr(20, 40), pick(["reverb", "conv"]))
    p.macros([[("Cutoff (All)", 60), ("Saturation", 30)], [("LFO Depth", 70), ("Pitch Wobble", 30)], [("Reverb Mix", 60), ("Delay Mix", 40)], [("Bitcrush Mix", 50), ("Tape", 60)]])
    p.tags.update(type="hybrid", src="hybrid")
    return d

CATS = [("Dark Analog Synths", 50, analog_synth), ("Evil Bells & Plucks", 45, bell_pluck), ("Dark Keys & Pianos", 40, keys), ("Cinematic Pads", 45, pad),
        ("Haunted Atmospheres", 40, haunted), ("Dark Leads", 35, lead), ("Analog Basses", 35, bass), ("Dark Strings & Choirs", 30, strings_choirs),
        ("Arpeggios & Sequences", 30, arp_seq), ("Hybrid Trap Sounds", 50, hybrid)]

# ------------------------------------------------------------------ nombres
FIXED = {"Dark Keys & Pianos": ["Obsidian Rhodes", "Nocturnal Keys", "Hollow Memories"], "Evil Bells & Plucks": ["Funeral Bells", "Broken Halo"],
         "Cinematic Pads": ["Black Cathedral", "Cold Empire"], "Haunted Atmospheres": ["Ashes", "Silent Ritual"], "Arpeggios & Sequences": ["Abyssal Motion"],
         "Dark Leads": ["Blood Moon"], "Analog Basses": ["Midnight Pressure"]}
ADJ = ["Obsidian", "Funeral", "Hollow", "Nocturnal", "Cold", "Silent", "Broken", "Black", "Ashen", "Crimson", "Velvet", "Rusted", "Sunken", "Iron", "Pale",
       "Burning", "Frozen", "Cursed", "Forgotten", "Faded", "Haunted", "Shattered", "Bitter", "Wicked", "Lunar", "Abyssal", "Grim", "Ancient", "Feral", "Midnight",
       "Smoked", "Gilded", "Wretched", "Phantom", "Veiled", "Drowned", "Scarred", "Holy", "Unholy", "Static", "Lost", "Dead", "Low", "Grey", "Charred",
       "Sacred", "Toxic", "Vacant", "Restless", "Sleepless", "Lonely", "Distant", "Fallen", "Exiled", "Mourning", "Ruined", "Marble", "Onyx", "Ivory", "Smoke"]
NOUNS = {
    "Dark Analog Synths": ["Circuit", "Voltage", "Empire", "Machine", "Signal", "Engine", "Hymn", "Motive", "Current", "Pressure", "Mirage", "Oath", "Throne", "Grid", "Panel", "Prophet", "Relic", "Monolith", "Frequency", "Siren"],
    "Evil Bells & Plucks": ["Bells", "Chimes", "Halo", "Lullaby", "Music Box", "Mallets", "Toll", "Omen", "Spell", "Charm", "Needles", "Teeth", "Candle", "Pendulum", "Shards", "Rosary", "Clock", "Doll", "Glass", "Strings"],
    "Dark Keys & Pianos": ["Rhodes", "Keys", "Piano", "Memories", "Lounge", "Parlor", "Ballad", "Tines", "Hammers", "Letters", "Confession", "Velvet", "Ivories", "Waltz", "Room", "Sermon", "Prelude", "Hymnal", "Tape", "Reverie"],
    "Cinematic Pads": ["Cathedral", "Horizon", "Empire", "Nebula", "Requiem", "Aurora", "Expanse", "Vigil", "Tide", "Firmament", "Dominion", "Heaven", "Ocean", "Dusk", "Monument", "Eclipse", "Sanctum", "Atlas", "Veil", "Kingdom"],
    "Haunted Atmospheres": ["Ritual", "Ashes", "Whispers", "Corridor", "Asylum", "Seance", "Apparition", "Fog", "Catacomb", "Echoes", "Wraith", "Crypt", "Hallway", "Attic", "Mist", "Grave", "Lament", "Breath", "Void", "Shadows"],
    "Dark Leads": ["Moon", "Blade", "Serpent", "Viper", "Razor", "Fang", "Scream", "Spirit", "Wire", "Flame", "Prayer", "Venom", "Raven", "Lancer", "Comet", "Siren", "Specter", "Vow", "Hex", "Call"],
    "Analog Basses": ["Pressure", "Rumble", "Weight", "Gravity", "Undertow", "Abyss", "Mud", "Tremor", "Concrete", "Asphalt", "Bunker", "Basement", "Sludge", "Reese", "Boom", "Quake", "Foundation", "Pulse", "Vault", "Depth"],
    "Dark Strings & Choirs": ["Choir", "Strings", "Requiem", "Chapel", "Psalm", "Vespers", "Elegy", "Chorus", "Monks", "Orchestra", "Mass", "Hymn", "Procession", "Anthem", "Cello", "Voices", "Sisters", "Novena", "Liturgy", "Canticle"],
    "Arpeggios & Sequences": ["Motion", "Sequence", "Steps", "Loop", "Clockwork", "Spiral", "Pattern", "Runner", "Chase", "Cascade", "Ladder", "Orbit", "Circuit", "Ticks", "Machine", "Engine", "Maze", "Pulse", "Gears", "Stairs"],
    "Hybrid Trap Sounds": ["Halo", "Throne", "Dynasty", "Kingdom", "Omen", "Crown", "Gospel", "Martyr", "Saint", "Cult", "Legacy", "Prophecy", "Riches", "Altar", "Shrine", "Blessing", "Curse", "Paradise", "Hustle", "Sacrifice"],
}
used = set(n for lst in FIXED.values() for n in lst)
def make_name(cat, idx):
    fixed = FIXED.get(cat, [])
    if idx < len(fixed): return fixed[idx]
    for _ in range(500):
        n = f"{pick(ADJ)} {pick(NOUNS[cat])}"
        if n not in used and n.split()[0] != n.split()[-1]:
            used.add(n); return n
    raise RuntimeError("sin nombres")

# ------------------------------------------------------------------ caracter / descripcion / tags
CHAR_WORDS = {"Dark Analog Synths": ["dark", "vintage", "cinematic"], "Evil Bells & Plucks": ["evil", "haunted", "cold"], "Dark Keys & Pianos": ["emotional", "dark", "vintage"],
              "Cinematic Pads": ["cinematic", "emotional", "cold"], "Haunted Atmospheres": ["haunted", "evil", "cinematic"], "Dark Leads": ["aggressive", "dark", "evil"],
              "Analog Basses": ["aggressive", "dark", "warm"], "Dark Strings & Choirs": ["cinematic", "haunted", "emotional"], "Arpeggios & Sequences": ["hypnotic", "dark", "cold"],
              "Hybrid Trap Sounds": ["dark", "emotional", "aggressive"]}

def finish(p, cat, parts):
    v = p.v
    cutoffs = [v.get(f"{l}_cut", 12000) for l in "abc" if v.get(f"{l}_on", 1 if l == "a" else 0)]
    avgcut = sum(cutoffs) / len(cutoffs)
    bright = "dark" if avgcut < 2200 else ("mellow" if avgcut < 6000 else "bright")
    rev = max(v.get("reverb_mix", 0) if v.get("reverb_on") else 0, v.get("conv_mix", 0) if v.get("conv_on") else 0)
    atm = "dry" if rev < 12 else ("roomy" if rev < 28 else "huge")
    if cat == "Haunted Atmospheres": atm = "haunted"
    move = "rhythmic" if v.get("arp_on") or v.get("seq_on") else ("evolving" if v.get("a_l2Depth", 0) > 20 or v.get("b_l2Depth", 0) > 20 else ("pulsing" if v.get("a_l2Dest") == 5 else ("slow" if v.get("a_aA", 4) > 300 else "static")))
    p.tags.update(char=pick(CHAR_WORDS[cat]), atm=atm, bright=bright, move=move)
    tags = ",".join(f"{k}:{p.tags[k]}" for k in ["type", "char", "atm", "bright", "move", "src"])
    body = "; ".join(x for x in parts if x)
    desc = (p.tags["char"].capitalize() + " " + body) if body else p.tags["char"].capitalize()
    extra = []
    if v.get("polyMode", 0) == 1: extra.append("mono")
    if v.get("polyMode", 0) == 2: extra.append("legato")
    if v.get("glide", 0) > 0: extra.append("glide")
    if extra: desc += " (" + ", ".join(extra) + ")"
    return tags, desc + ". Macros: tone, movement, space, texture."

def vec(v):
    keys = ["a_src", "a_w1", "a_w2", "a_smp", "a_ftype", "a_cut", "a_res", "a_aA", "a_aD", "a_aS", "a_aR", "a_uni", "a_det", "b_on", "b_smp", "c_on", "c_smp",
            "polyMode", "arp_on", "seq_on", "reverb_mix", "delay_on", "pingpong_on", "tape_on", "chorus_on", "crush_on", "dist_on", "a_l2Dest", "a_oct"]
    out = []
    for k in keys:
        x = v.get(k, DEF.get(k, 0))
        if k.endswith("cut"): x = math.log2(max(20, x)) / 14 * 10
        elif k.endswith(("aA", "aD", "aR")): x = math.log2(1 + x) / 13 * 6
        elif k.endswith(("res", "det", "aS")) or k == "reverb_mix": x = x / 25
        out.append(x)
    return out

def dist(a, b): return sum(abs(x - y) for x, y in zip(a, b))

presets = []
for cat, count, fn in CATS:
    vecs = []
    i = 0
    tries = 0
    while i < count:
        tries += 1
        p = P()
        parts = fn(p)
        v = p.v
        vv = vec(v)
        if vecs and min(dist(vv, w) for w in vecs) < 1.6 and tries < count * 60: continue
        vecs.append(vv)
        name = make_name(cat, i)
        tags, desc = finish(p, cat, parts)
        # solo lo que cambia respecto del default
        vals = {k: x for k, x in v.items() if k in DEF and (abs(float(x) - float(DEF[k])) > 1e-6)}
        bad = [k for k in v if k not in DEF]
        assert not bad, bad
        presets.append(dict(category=cat, name=name, tags=tags, description=desc, values=vals,
                            samples=sorted({INSTR[int(vals[l + "smp"])] for l in ("a_", "b_", "c_") if vals.get(l + "on", 1 if l == "a_" else 0) and vals.get(l + "src", 0) in (1, 2) and (l + "smp") in vals}
                                           | ({INSTR[0]} if vals.get("a_src", 0) in (1, 2) and "a_smp" not in vals else set()))))
        i += 1

assert len(presets) == 400, len(presets)

# nivelacion: con las medidas del render (tests/hustle_test.cpp -> ABYSS_LEVELS) se ajusta el master de cada preset
LEVELS = os.path.join(os.path.dirname(os.path.abspath(__file__)), "abyss_levels.txt")
if os.path.exists(LEVELS):
    lv = {}
    for line in open(LEVELS):
        i, rms, peak = line.split(); lv[int(i)] = (float(rms), float(peak))
    for i, p in enumerate(presets):
        if i not in lv: continue
        rms, peak = lv[i]
        target = -27.0 if p["category"] in ("Evil Bells & Plucks", "Arpeggios & Sequences", "Dark Keys & Pianos", "Haunted Atmospheres") else -24.5
        off = max(-8.0, min(9.0, target - rms))
        if peak > 0: off = min(off, 20 * math.log10(0.9 / peak))
        master = round((-4.0 + off) * 2) / 2
        if abs(master + 4.0) > 0.25: p["values"]["master"] = master
        else: p["values"].pop("master", None)
assert len({p["name"] for p in presets}) == 400

def fmt(x):
    if abs(x - round(x)) < 1e-6: return str(int(round(x)))
    return f"{x:.3f}".rstrip("0").rstrip(".")

with open(OUT_INC, "w") as f:
    f.write("// HUSTLE ABYSS - 400 presets de fabrica (generado por gen/abyss_presets.py: arquetipos por categoria).\n")
    f.write("// Formato: categoria|nombre|tags|descripcion|id=valor;id=valor... (solo lo que difiere del default)\n")
    f.write("static const char* const abyssPresetLines[] = {\n")
    for p in presets:
        body = ";".join(f"{k}={fmt(float(x))}" for k, x in p["values"].items())
        line = f'{p["category"]}|{p["name"]}|{p["tags"]}|{p["description"]}|{body}'
        assert len(line) < 15000
        f.write("    \"" + line.replace("\\", "\\\\").replace("\"", "\\\"") + "\",\n")
    f.write("};\n")

manifest = [dict(index=i, name=p["name"], category=p["category"], description=p["description"], tags=dict(t.split(":") for t in p["tags"].split(",")),
                 engine={l: ("off" if not p["values"].get(l + "_on", 1 if l == "a" else 0) else ["analog", "sample", "hybrid"][int(p["values"].get(l + "_src", 0))]) for l in "abc"},
                 samples=p["samples"], parameters=p["values"]) for i, p in enumerate(presets)]
with open(OUT_JSON, "w") as f:
    json.dump({"product": "HUSTLE ABYSS", "presetCount": len(manifest), "presets": manifest}, f, indent=1)
from collections import Counter
print("presets:", len(presets), dict(Counter(p["category"] for p in presets)))
print("lineas:", max(len(json.dumps(p["values"])) for p in presets), "chars max")
