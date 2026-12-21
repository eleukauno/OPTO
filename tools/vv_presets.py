#!/usr/bin/env python3
# Genera Plugins/Velvet/Presets.inc: 312 presets en 12 categorias (26 cada una).
# Cada categoria tiene una receta propia (motores, filtro, envolventes, modulacion, firmas y efectos)
# y cada preset recorre combinaciones distintas de modelos, registros y caracter: no son copias con
# una perilla movida.
import random, os, unicodedata

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, '..', 'Plugins', 'Velvet', 'Presets.inc')

D = dict(dCut=2, dPitch=1, dRes=3, dDrive=4, dVol=5, dPan=6, dMorph=7, dAn=8, dEl=9, dDg=10, dOg=11, dPos=12, dTine=13, dDet=14, dL1Depth=15, dL1Rate=16, dTex=17, dDark=18)

NAMES = {
 "Velvet Keys": ["Velvet Hour", "Silk Sheets", "Late Night Call", "Candle Glow", "Slow Burn Keys", "Satin Room", "Lavender Haze", "After Midnight", "Soft Focus", "Quiet Storm",
                 "Purple Rain Room", "Honey Drip", "Smooth Operator", "Dim Lights", "Champagne Keys", "Bedroom Ballad", "Rose Petal EP", "Pillow Talk", "Velvet Curtain", "Mellow Gold",
                 "Moonlit Suite", "Cashmere", "Slow Jam Keys", "Twilight Lounge", "Body Language", "Golden Hour Keys"],
 "Dark Rhodes": ["Shadow Tine", "Black Suitcase", "Haunted Stage", "Murky Waters", "Cold Tine", "Under The Floor", "Ghost Rhodes", "Smoke Room", "Bruised Keys", "Dark Mode",
                 "Basement Session", "Obsidian EP", "Lost Tape Rhodes", "Night Shift", "Blackout Tine", "Moody Suitcase", "Grey Skies", "Low Light", "Toxic Love", "Cellar Keys",
                 "Dead Roses", "Abyss Tine", "Withered", "Faded Memory", "Eclipse Keys", "Venom Rhodes"],
 "Soul Plucks": ["Soul Pluck", "Finger Snap Pluck", "Neo Pluck", "Glass Drop", "Rubber Pluck", "Warm Nylon", "Velvet Pick", "Kalimba Soul", "Muted Bell Pluck", "Silk Pluck",
                 "Pluggnb Drop", "Plinky Love", "Dew Drops", "Short Story", "Pizzicato Heart", "Sugar Pluck", "Pocket Pluck", "Marimba Glow", "Twinkle Soul", "Dusty Pluck",
                 "Bounce Pluck", "Lo Pluck", "Crystal Tap", "Wood Soul", "FM Pop Pluck", "Neon Pluck"],
 "Ethereal Pads": ["Heaven Sent", "Cloud Nine", "Angel Breath", "Endless Sky", "Dream State", "Halo", "Floating", "Celestial", "Soft Horizon", "Aurora",
                   "Glass Cathedral", "Silver Lining", "Nebula Pad", "Weightless", "Starlight Choir", "Morning Mist", "Paradise", "Eternal", "Ascend", "Divine Light",
                   "Opal Pad", "Snow Globe", "Air Kiss", "Sunset Haze", "Infinite Love", "Spirit Pad"],
 "Warm Bells": ["Warm Bell", "Music Box Love", "Glass Bell", "Church Of Soul", "Celesta Night", "Golden Chime", "Vibes Bell", "Toy Box", "Bell Tower", "Crystal Bell",
                "Tubular Glow", "Wind Chime", "Sweet Bell", "Holiday Glow", "Bell Pad", "Digital Bell", "Mallet Bell", "Bowl Bell", "Silver Bell", "Pearl Bell",
                "Lullaby Bell", "Gamelan Soul", "FM Bell Classic", "Ringing Heart", "Twin Bells", "Frozen Bell"],
 "Midnight Leads": ["Midnight Lead", "Silk Lead", "Whistle Lead", "Saw Lead Soul", "Synth Vox Lead", "Glide Lead", "Sine Whistle", "Talkbox Feel", "Pluggnb Lead", "Nocturne Lead",
                    "Neon Lead", "Square Soul", "Retro Lead", "Laser Love", "Mono Glide", "Hollow Lead", "Velvet Flute", "Ghost Lead", "Fifth Lead", "Dark Lead",
                    "G-Funk Whine", "Soft Saw Lead", "Bendy Lead", "Wavy Lead", "Crystal Lead", "Metal Lead"],
 "Deep Bass": ["Deep Velvet Bass", "Sub Soul", "Round Bass", "Moog-ish Bass", "Rubber Bass", "808 Sine", "Funk Bass", "Neo Soul Bass", "Dark Sub", "Reese Velvet",
               "Mono Saw Bass", "Pluck Bass", "Wobble Soul", "Warm Sub", "Fat Square Bass", "Bass Guitar Synth", "Slide Bass", "Growl Bass", "Low Rider", "Floor Shaker",
               "Glide Sub", "Soft Square Bass", "Thump Bass", "Plugg Bass", "Velvet 808", "Analog Sub"],
 "Ambient Textures": ["Drift Away", "Ocean Floor", "Dust In Light", "Rain Window", "Frozen Lake", "Slow Motion", "Haze", "Vapor", "Distant City", "Static Dreams",
                      "Breathing Walls", "Glass Field", "Soft Noise", "Endless Hall", "Smoke Rings", "Fog Bank", "Night Forest", "Underwater", "Hollow Wind", "Shimmer Field",
                      "Deep Space", "Tape Memory", "Silent Film", "Granular Bloom", "Moss", "Wander"],
 "Analog Strings": ["Analog Strings", "String Machine", "Velvet Strings", "Solina Soul", "Warm Ensemble", "Cinema Strings", "Slow Strings", "Brass Strings", "Silk Section", "Retro Ensemble",
                    "Chamber Synth", "Dark Strings", "Bowed Pad", "Soft Violins", "Tape Strings", "Wide Strings", "Pizz Strings", "Lush Section", "Orchestra Dream", "Low Strings",
                    "Strings And Keys", "Swell Strings", "Vintage Poly", "Prophet-ish Strings", "Juno-ish Strings", "Heartstrings"],
 "Vocal Textures": ["Ooh Pad", "Aah Choir", "Ghost Voices", "Vocal Formant", "Breath Vox", "Choir Of Angels", "Whisper Pad", "Vox Morph", "Hum Pad", "Soul Choir",
                    "Digital Vox", "Vowel Lead", "Formant Pluck", "Dark Choir", "Gospel Pad", "Vocal Chop Feel", "Airy Vox", "Talk Pad", "Hollow Choir", "Vox Bells",
                    "Siren Vox", "Haunted Choir", "Robot Soul", "Velvet Vox", "Breathy Lead", "Distant Choir"],
 "Neo Soul Keys": ["Neo Soul Rhodes", "Jazz Tine", "Gospel Keys", "Dilla Keys", "Erykah Room", "Wurli Groove", "Chord Stab Soul", "Ninth Chord Keys", "Live Room EP", "Soulquarian",
                   "Brown Sugar Keys", "Voodoo Keys", "Tremolo Wurli", "Phaser Rhodes", "Clav Funk", "Sunday Keys", "Organ Soul", "Bark Rhodes", "Lofi Neo Keys", "Smooth Jazz EP",
                   "Glass Neo Keys", "Warm Wurli", "Chorus Tine", "Dusty Neo", "Electric Church", "Groove Keys"],
 "Dreamy Arps": ["Dream Arp", "Twinkle Arp", "Glass Steps", "Echo Arp", "Pluggnb Arp", "Ripple", "Bell Steps", "Soft Sequence", "Star Dust", "Night Drive Arp",
                 "Delay Rain", "Tape Arp", "Bubble Arp", "Cascade", "Ping Pong Love", "Water Drops", "Neon Arp", "Clockwork Soul", "Spiral", "Firefly",
                 "Dotted Dream", "Crystal Steps", "Lofi Arp", "Fade Arp", "Moon Arp", "Velvet Arp"],
}

DESC = {
 "Velvet Keys": "Teclas suaves de R&B, cálidas y redondas",
 "Dark Rhodes": "Rhodes oscuro y filtrado para dark R&B",
 "Soul Plucks": "Plucks cortos con cuerpo para melodías",
 "Ethereal Pads": "Pads amplios y aireados que evolucionan",
 "Warm Bells": "Campanas cálidas FM y de tine",
 "Midnight Leads": "Leads para melodías, con glide y vibrato",
 "Deep Bass": "Bajos con sub firme, mono y glide",
 "Ambient Textures": "Texturas que se mueven solas en el tiempo",
 "Analog Strings": "Cuerdas analógicas y de máquina de cuerdas",
 "Vocal Textures": "Voces, coros y formantes",
 "Neo Soul Keys": "Teclas de neo soul con trémolo, chorus y bark",
 "Dreamy Arps": "Sonidos para arpegiar con delay en tempo",
}

def base():
    return {}

def eng(p, e, on=1, typ=0, tune=0, det=12, uni=1, lvl=70, pan=0, x=(None, None, None)):
    p[e+"On"] = on; p[e+"Type"] = typ; p[e+"Tune"] = tune; p[e+"Det"] = det; p[e+"Uni"] = uni; p[e+"Level"] = lvl; p[e+"Pan"] = pan
    for k, v in enumerate(x):
        if v is not None: p[e+"X"+str(k+1)] = v

def off(p, *es):
    for e in es: p[e+"On"] = 0

def amp(p, a, d, s, r): p.update(aA=a, aD=d, aS=s, aR=r)
def env(p, k, a, d, s, r, amt, dst): p.update({f"e{k}A": a, f"e{k}D": d, f"e{k}S": s, f"e{k}R": r, f"e{k}Amt": amt, f"e{k}Dst": dst})
def lfo(p, k, w, rate, depth, dst, fade=0, sync=0, div=4, retrig=None):
    p.update({f"l{k}W": w, f"l{k}Rate": rate, f"l{k}Depth": depth, f"l{k}Dst": dst, f"l{k}Fade": fade, f"l{k}Sync": sync, f"l{k}Div": div})
    if retrig is not None: p[f"l{k}Retrig"] = retrig
def filt(p, typ, cut, res=10, drive=0, key=30, on=1): p.update(fOn=on, fType=typ, fCut=cut, fRes=res, fDrive=drive, fKey=key)
def fx(p, ch=0, dly=0, rev=0, space=0, **k): p.update(fxCh=ch, fxDly=dly, fxRev=rev, fxSpace=space); p.update(k)
def sig(p, morph=50, pair=0, ht=0, hv=0, htu=0, dark=0, crr=40, crm=0, tex=0, texr=40): p.update(morph=morph, morphPair=pair, hTime=ht, hVelo=hv, hTune=htu, dark=dark, crRange=crr, crMix=crm, texMix=tex, texRate=texr)

# todos los presets parten de un estado neutro completo (asi cambiar de preset nunca arrastra nada)
def neutral():
    p = {}
    for e in ("an", "el", "dg", "og"):
        eng(p, e, on=0, typ=0, tune=0, det=12, uni=1, lvl=70, pan=0, x=(0, 0, 0))
    p.update(elX1=45, elX2=40, elX3=20, dgX1=30)
    p.update(an2Wave=0, an2Semi=12, an2Mix=40, elNoise=20, elVelT=60, dgRatio=4, ogStart=0)
    p.update(voices=16, mode=0, glide=0, velSens=70)
    sig(p)
    filt(p, 1, 8000, 10, 0, 30)
    amp(p, 5, 400, 80, 350)
    env(p, 1, 2, 600, 20, 400, 0, D['dCut']); env(p, 2, 2, 600, 20, 400, 0, D['dPos'])
    lfo(p, 1, 0, 5, 0, D['dPitch'], retrig=1); lfo(p, 2, 0, 0.3, 0, D['dCut'], retrig=0)
    p.update(velAmt=20, velDst=D['dCut'], mwAmt=60, mwDst=D['dL1Depth'], atAmt=30, atDst=D['dCut'])
    for k in range(1, 7): p.update({f"m{k}Src": 0, f"m{k}Dst": 0, f"m{k}Amt": 0})
    fx(p, 0, 0, 0, 0)
    p.update(chRate=0.5, chDepth=45, dlyDiv=3, dlyFb=35, dlyTone=4000, rvSize=60, rvDamp=50, phMix=0, phRate=0.25, phDepth=60,
             satAmt=0, distAmt=0, compAmt=0, eqLow=0, eqHigh=0, width=100)
    return p

def mat(p, slot, src, dst, amt): p.update({f"m{slot}Src": src, f"m{slot}Dst": dst, f"m{slot}Amt": amt})

def recipe(cat, i, r):
    p = neutral()
    c = i % 26
    if cat == "Velvet Keys":
        eng(p, "el", typ=[0, 1, 3, 4, 7, 0, 2][c % 7], lvl=75, uni=1 + (c % 3 == 2), det=6, x=(30 + (c * 7) % 40, 35 + (c * 5) % 40, 10 + (c * 3) % 30))
        if c % 3 != 1: eng(p, "an", typ=[3, 2, 0][c % 3], lvl=18 + (c * 3) % 20, uni=2 if c % 4 == 0 else 1, det=8, x=(0, 20, 30))
        if c % 4 == 3: eng(p, "og", typ=[0, 5][c % 2], lvl=20, x=(0, 30, 10))
        filt(p, 1, 2600 + (c * 380) % 4500, 8, 0, 40)
        amp(p, 2, 2200, 55, 650 + (c * 70) % 600)
        env(p, 1, 2, 900, 30, 500, 18 + (c * 3) % 20, D['dCut'])
        lfo(p, 2, 0, 3.5 + (c % 5) * 0.6, 12 if c % 5 == 0 else 0, D['dVol'])
        fx(p, ch=25 + (c * 5) % 30, rev=22 + (c * 3) % 18, space=30, chRate=0.4 + (c % 4) * 0.15, rvSize=55)
        sig(p, ht=12, hv=15, htu=10, dark=10 + (c * 4) % 25, crm=10 if c % 6 == 0 else 0)
        p["elNoise"] = 15 + (c * 4) % 25
    elif cat == "Dark Rhodes":
        eng(p, "el", typ=[4, 0, 1, 4, 2][c % 5], lvl=80, x=(20 + (c * 6) % 35, 45 + (c * 4) % 35, 5 + (c * 2) % 15))
        if c % 3 == 0: eng(p, "og", typ=[3, 4, 1][c % 3], lvl=22, x=(15, 40, 0))
        if c % 4 == 1: eng(p, "an", typ=3, tune=-12, lvl=25, x=(0, 10, 50))
        filt(p, [1, 5, 1, 0][c % 4], 900 + (c * 170) % 1600, 18 + (c * 5) % 25, 15 + (c * 3) % 20, 35)
        amp(p, 3, 3000, 50, 900)
        env(p, 1, 5, 1200, 20, 700, 22, D['dCut'])
        lfo(p, 2, [5, 0][c % 2], 0.15 + (c % 5) * 0.05, 18, D['dCut'])
        fx(p, ch=15, rev=30 + (c * 3) % 20, dly=12 if c % 3 == 2 else 0, space=40, rvSize=70, rvDamp=65, dlyDiv=4, satAmt=15 + (c * 3) % 20)
        sig(p, dark=45 + (c * 5) % 45, ht=10, hv=15, htu=15, crm=18 if c % 4 == 0 else 0, tex=12 if c % 5 == 3 else 0)
    elif cat == "Soul Plucks":
        kind = c % 4
        if kind == 0: eng(p, "dg", typ=7, lvl=80, x=(35 + (c * 5) % 40, 0, 0)); p["dgRatio"] = [1, 3, 4, 5][c % 4]
        elif kind == 1: eng(p, "el", typ=6, lvl=75, x=(60, 10, 30))
        elif kind == 2: eng(p, "an", typ=[0, 1, 4][c % 3], lvl=70, uni=2, det=10, x=(25, 10, 20))
        else: eng(p, "og", typ=7, lvl=80, x=(0, 10, 30)); eng(p, "dg", typ=6, lvl=30, x=(25, 0, 0))
        filt(p, 1, 1200 + (c * 300) % 3500, 25 + (c * 3) % 25, 10, 50)
        amp(p, 1, 280 + (c * 40) % 500, 0, 260 + (c * 30) % 300)
        env(p, 1, 1, 180 + (c * 20) % 250, 0, 200, 45 + (c * 3) % 30, D['dCut'])
        fx(p, ch=15, dly=18 + (c * 4) % 20, rev=18, space=30, dlyDiv=[2, 3, 1][c % 3], dlyFb=30)
        sig(p, ht=15, hv=20, htu=8, dark=(c * 7) % 30)
        if c % 5 == 4: lfo(p, 1, 0, 6, 1.5, D['dPitch'], fade=300)
    elif cat == "Ethereal Pads":
        eng(p, "og", typ=[5, 1, 3, 0, 2][c % 5], lvl=60, uni=2, det=8, x=(15 + (c * 3) % 20, 40 + (c * 5) % 40, 30 + (c * 4) % 30))
        eng(p, "dg", typ=[0, 1, 3, 5][c % 4], lvl=40, uni=3, det=14, x=(20 + (c * 6) % 50, (c * 4) % 25, 40 + (c * 3) % 40))
        if c % 3 == 0: eng(p, "an", typ=[0, 2][c % 2], lvl=30, uni=5, det=18, x=(0, 30, 20))
        filt(p, 0, 3500 + (c * 400) % 5000, 10, 0, 20)
        amp(p, 900 + (c * 150) % 1800, 2000, 85, 2500 + (c * 200) % 2500)
        env(p, 2, 1500, 4000, 60, 3000, 35 + (c * 3) % 30, D['dPos'])
        lfo(p, 2, 5, 0.12 + (c % 4) * 0.04, 15, D['dCut'])
        fx(p, ch=35, dly=15 if c % 2 else 0, rev=45 + (c * 3) % 30, space=65, rvSize=85, rvDamp=40, dlyDiv=6)
        sig(p, morph=[50, 60, 40][c % 3], tex=25 + (c * 4) % 35, texr=30 + (c * 3) % 40, crm=12 if c % 4 == 1 else 0, dark=(c * 3) % 20)
    elif cat == "Warm Bells":
        kind = c % 3
        if kind == 0: eng(p, "dg", typ=6, lvl=75, x=(30 + (c * 5) % 40, 0, 10)); p["dgRatio"] = [4, 5, 6, 8, 9][c % 5]
        elif kind == 1: eng(p, "el", typ=[3, 7, 5][c % 3], lvl=75, x=(60, 55, 60 + (c * 3) % 30))
        else: eng(p, "dg", typ=0, lvl=60, uni=2, det=6, x=(60, 15, 20)); eng(p, "el", typ=3, lvl=40, x=(50, 60, 70))
        if c % 4 == 2: eng(p, "og", typ=5, lvl=20, x=(0, 30, 30))
        filt(p, 0, 6000 + (c * 300) % 6000, 8, 0, 20)
        amp(p, 1, 3500, 0, 2200)
        fx(p, ch=20, dly=15 + (c * 3) % 15, rev=35, space=50, dlyDiv=[3, 4, 2][c % 3], rvSize=75)
        sig(p, crm=20 if c % 3 == 0 else 0, crr=60, ht=8, hv=10, tex=10 if c % 6 == 5 else 0)
    elif cat == "Midnight Leads":
        kind = c % 4
        if kind == 0: eng(p, "an", typ=[0, 1, 5][c % 3], lvl=70, uni=3, det=10, x=(20, 20, 35)); p.update(an2Wave=[1, 2, 4][c % 3], an2Semi=[12, 7, -12][c % 3], an2Mix=30)
        elif kind == 1: eng(p, "an", typ=3, lvl=75, x=(0, 15, 25)); eng(p, "dg", typ=3, lvl=30, x=(30, 10, 20))
        elif kind == 2: eng(p, "dg", typ=[1, 4, 2][c % 3], lvl=70, uni=2, det=8, x=(40 + (c * 5) % 40, 10, 30))
        else: eng(p, "an", typ=2, lvl=60, x=(0, 20, 30)); eng(p, "og", typ=2, lvl=30, x=(25, 30, 30))
        p.update(mode=[1, 2][c % 2], glide=60 + (c * 15) % 180, voices=1)
        filt(p, [1, 5][c % 2], 2500 + (c * 300) % 5000, 20, 10, 50)
        amp(p, 10, 600, 80, 400)
        lfo(p, 1, 0, 5.0 + (c % 4) * 0.4, 2.5, D['dPitch'], fade=400 + (c * 50) % 600)
        fx(p, ch=15, dly=25, rev=25, space=35, dlyDiv=[2, 3][c % 2], dlyFb=40)
        sig(p, dark=(c * 6) % 35, htu=10)
        p["mwAmt"] = 80
    elif cat == "Deep Bass":
        kind = c % 4
        if kind == 0: eng(p, "an", typ=[0, 1][c % 2], lvl=70, x=(55, 5, 35))
        elif kind == 1: eng(p, "an", typ=3, lvl=85, x=(30, 5, 45 + (c * 3) % 30))
        elif kind == 2: eng(p, "an", typ=0, lvl=60, uni=3, det=18, x=(65, 10, 30))
        else: eng(p, "an", typ=1, lvl=60, x=(50, 5, 20)); eng(p, "dg", typ=7, lvl=35, x=(25, 0, 0)); p["dgRatio"] = 1
        p.update(mode=[1, 2, 1][c % 3], glide=(c * 25) % 140, voices=1)
        filt(p, [5, 1][c % 2], 280 + (c * 70) % 900, 15 + (c * 3) % 25, 15 + (c * 4) % 30, 25)
        amp(p, 2, 700, 75, 180)
        env(p, 1, 1, 220 + (c * 20) % 300, 15, 200, 30 + (c * 3) % 35, D['dCut'])
        if c % 6 == 5: lfo(p, 2, 0, 0, 40, D['dCut'], sync=1, div=2)
        fx(p, ch=0, rev=0, space=0, satAmt=20 + (c * 3) % 25, compAmt=30, width=60)
        sig(p, dark=20 + (c * 4) % 30)
        p["velSens"] = 45
    elif cat == "Ambient Textures":
        eng(p, "og", typ=[3, 4, 6, 2, 5][c % 5], lvl=60, uni=3, det=15, x=(30 + (c * 4) % 40, 60 + (c * 3) % 35, 40))
        eng(p, "dg", typ=[2, 0, 4, 1][c % 4], lvl=35, uni=3, det=20, x=(30, 20 + (c * 5) % 40, 70))
        filt(p, [0, 3, 1][c % 3], 2500 + (c * 350) % 5000, 25, 0, 10)
        amp(p, 2000 + (c * 200) % 3000, 3000, 90, 4000 + (c * 300) % 4000)
        env(p, 2, 3000, 8000, 50, 5000, 50, D['dPos'])
        lfo(p, 1, 5, 0.08 + (c % 5) * 0.03, 30, D['dCut'], retrig=0); lfo(p, 2, 4, 0.2, 10, D['dPan'])
        fx(p, ch=25, dly=20, rev=55 + (c * 3) % 30, space=80, dlyDiv=7, dlyFb=55, rvSize=95, phMix=20 if c % 3 == 0 else 0)
        sig(p, tex=45 + (c * 3) % 40, texr=20 + (c * 5) % 60, dark=(c * 5) % 40, crm=15 if c % 4 == 2 else 0)
    elif cat == "Analog Strings":
        eng(p, "an", typ=[0, 0, 4, 5][c % 4], lvl=65, uni=[5, 7, 4][c % 3], det=14 + (c * 2) % 14, x=(10, 30, 20 + (c * 3) % 30))
        if c % 2 == 0: eng(p, "og", typ=[0, 6][c % 4 == 0], lvl=35, x=(10, 30, 15))
        if c % 5 == 4: eng(p, "el", typ=0, lvl=35, x=(40, 40, 10))
        filt(p, 0, 3000 + (c * 300) % 4500, 8, 0, 30)
        amp(p, 250 + (c * 60) % 900, 1500, 85, 1200 + (c * 100) % 1500)
        env(p, 1, 400, 1500, 60, 1200, 20, D['dCut'])
        lfo(p, 2, 1, 0.3, 8, D['dPitch'] if c % 3 == 0 else D['dCut'])
        fx(p, ch=45 + (c * 3) % 30, rev=35, space=55, chRate=0.35, chDepth=60, phMix=25 if c % 4 == 1 else 0)
        sig(p, ht=10, hv=10, htu=20, dark=(c * 4) % 25)
    elif cat == "Vocal Textures":
        kind = c % 3
        if kind == 0: eng(p, "og", typ=[1, 2][c % 2], lvl=70, uni=2, det=10, x=(25, 40, 30))
        elif kind == 1: eng(p, "dg", typ=1, lvl=70, uni=3, det=12, x=(c * 4 % 100, 10, 60))
        else: eng(p, "og", typ=1, lvl=50, x=(20, 40, 30)); eng(p, "dg", typ=1, lvl=40, uni=2, x=(50, 0, 50))
        filt(p, [0, 3, 0][c % 3], 4000 + (c * 300) % 4000, 15, 0, 20)
        amp(p, 300 + (c * 80) % 900, 1500, 85, 1500)
        env(p, 2, 200, 2500, 30, 1500, 40 + (c * 3) % 40, D['dPos'])
        lfo(p, 2, 5, 0.25 + (c % 3) * 0.15, 30, D['dPos']); lfo(p, 1, 0, 5, 1.5, D['dPitch'], fade=800)
        fx(p, ch=25, rev=45, space=55, dly=12 if c % 2 else 0, dlyDiv=5, rvSize=80)
        sig(p, tex=15 if c % 3 == 0 else 0, crm=15 if c % 4 == 1 else 0, dark=(c * 3) % 30, htu=15)
    elif cat == "Neo Soul Keys":
        eng(p, "el", typ=[1, 0, 2, 2, 6, 7][c % 6], lvl=80, x=(45 + (c * 5) % 40, 35 + (c * 3) % 35, 15), uni=1)
        if c % 6 == 4: eng(p, "an", typ=1, lvl=20, x=(0, 10, 30))
        if c % 6 == 5: eng(p, "dg", typ=5, lvl=30, x=(c * 9 % 100, 0, 15))
        p["elVelT"] = 70 + (c * 3) % 30; p["elNoise"] = 25 + (c * 4) % 30
        filt(p, 1, 4000 + (c * 400) % 6000, 6, 5, 30)
        amp(p, 1, 2600, 50, 500)
        if c % 3 == 0: lfo(p, 2, 0, 4.5 + (c % 4) * 0.7, 30, D['dPan'])
        elif c % 3 == 1: lfo(p, 2, 1, 5.0, 18, D['dVol'])
        fx(p, ch=20 if c % 3 != 2 else 0, phMix=35 if c % 3 == 2 else 0, rev=20, space=30, satAmt=10 + (c * 3) % 25, compAmt=20)
        sig(p, ht=25, hv=30, htu=8, dark=(c * 5) % 30)
    else:  # Dreamy Arps
        kind = c % 4
        if kind == 0: eng(p, "dg", typ=[0, 6, 3][c % 3], lvl=70, x=(35, 10, 20)); p["dgRatio"] = 4
        elif kind == 1: eng(p, "el", typ=[3, 5][c % 2], lvl=70, x=(55, 20, 50))
        elif kind == 2: eng(p, "an", typ=[3, 2][c % 2], lvl=65, uni=2, det=8, x=(0, 15, 20)); eng(p, "dg", typ=0, lvl=25, x=(55, 0, 0))
        else: eng(p, "og", typ=7, lvl=70, x=(0, 20, 40))
        filt(p, 1, 3000 + (c * 300) % 5000, 22, 0, 40)
        amp(p, 1, 450 + (c * 30) % 400, 10, 500)
        env(p, 1, 1, 250, 0, 300, 35, D['dCut'])
        fx(p, ch=20, dly=35 + (c * 3) % 30, rev=30, space=50, dlyDiv=[2, 1, 3, 0][c % 4], dlyFb=45 + (c * 2) % 25)
        sig(p, tex=15 if c % 5 == 2 else 0, ht=8)
    return p

def fmt(v):
    if isinstance(v, int): return f"{v}"
    s = f"{v:.4f}".rstrip('0').rstrip('.')
    return s if s else "0"

LEVELS = {}
lv = os.path.join(HERE, 'vv_levels.txt')
if os.path.exists(lv):
    for ln in open(lv):
        if '=' in ln: k, v = ln.rsplit('=', 1); LEVELS[k.strip()] = float(v)

lines = ["// generado por tools/vv_presets.py  (categoria|nombre|descripcion|id=valor;...)\n", "static const char* const velvetPresetLines[] = {\n"]
total = 0; seen = set()
for ci, (cat, names) in enumerate(NAMES.items()):
    assert len(names) == 26, cat
    for i, nm in enumerate(names):
        r = random.Random(ci * 100 + i)
        p = recipe(cat, i, r)
        p["trim"] = LEVELS.get(nm, 0.0)
        key = tuple(sorted((k, round(float(v), 3)) for k, v in p.items()))
        assert key not in seen, (cat, nm); seen.add(key)
        vals = ";".join('%s=%s' % (k, fmt(float(v))) for k, v in p.items())
        lines.append('    "%s|%s|%s|%s",\n' % (cat, nm, DESC[cat], vals))
        total += 1
lines.append("};\n")
txt = "".join(lines)
txt = unicodedata.normalize("NFKD", txt).encode("ascii", "ignore").decode()
open(OUT, "w").write(txt)
print("presets:", total, "unicos:", len(seen))
