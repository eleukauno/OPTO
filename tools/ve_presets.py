# Presets de ZF- VOCAL ENGINE V4 (lo lee ve_gen.py): 6 generos x 30 presets, sin nombres de artistas.
# Cada preset es una voz final mezclada y masterizada: fuerte, comprimida, con cuerpo, presencia, brillo y aire.
# La curva de brillo/presencia sale de las referencias de trap/rap/rnb/pop que mando Lucas (medidas, no copiadas).
# Nivel de entrada de referencia: voz alrededor de -18 LUFS (la auto calibracion lo ajusta).
PRE_='ANALOG PREAMP'; TUBEP='TUBE PREAMP'; CONS='VINTAGE CONSOLE PREAMP'; CLEAN='CLEAN PREAMP'; XFMR='TRANSFORMER COLOR'
EQ='4-BAND PARAMETRIC EQ'; VEQ='VINTAGE EQ'; SEQ='SURGICAL EQ'; DEQ='DYNAMIC EQ'; FILT='HIGH-PASS / LOW-PASS'
FET='FET COMPRESSOR'; OPTO='OPTO COMPRESSOR'; VCA='VCA COMPRESSOR'; BUS='VINTAGE BUS COMPRESSOR'; PEAK='FAST PEAK COMPRESSOR'; LEV='VOCAL LEVELER'; GATE='GATE / EXPANDER'
SAT='ANALOG SATURATION'; TSAT='TUBE SATURATION'; TAPE='TAPE SATURATION'; ISAT='TRANSFORMER SATURATION'; EXC='EXCITER'; SCLIP='SOFT CLIPPER'; HCLIP='HARD CLIPPER'; BIT='BIT CRUSHER'; LOFI='LO-FI PROCESSOR'
DESS='DE-ESSER'; ENH='VOCAL ENHANCER'; PRES='VOCAL PRESENCE'; AIR='AIR GENERATOR'; FORM='FORMANT SHIFTER'; PITCH='PITCH CORRECTION'; DBL='VOCAL DOUBLER'; HARM='HARMONIZER'
PLATE='VINTAGE PLATE REVERB'; HALL='HALL REVERB'; ROOM='ROOM REVERB'; SLAP='SLAP DELAY'; TDLY='ANALOG TAPE DELAY'; PING='PING PONG DELAY'; CHOR='CHORUS'; FLAN='FLANGER'; WIDE='STEREO WIDTH'
MB='MULTIBAND COMPRESSOR'; PAR='PARALLEL COMPRESSOR'; HARMG='HARMONIC GENERATOR'; CHAM='CHAMBER REVERB'; SPRING='SPRING REVERB'; SHIM='SHIMMER REVERB'; DDLY='DUCKING DELAY'; MTAP='MULTI-TAP DELAY'
LIM='VOCAL LIMITER'; PCTL='PEAK CONTROLLER'; FTONE='FINAL TONE'; OUTG='OUTPUT GAIN'

def m(t, **kw): return (t, { k.replace('_', ' ') if not k.endswith('_') else k: v for k, v in kw.items() })
def r1(x): return round(float(x), 1)

GENRES = {
    # brillo, cuerpo, compresion, espacio, ancho
    'RAP':                     dict(b=0.55, body=0.65, c=0.65, sp=0.25, w=0.3),
    'TRAP':                    dict(b=0.70, body=0.55, c=0.70, sp=0.40, w=0.4),
    'RNB':                     dict(b=0.62, body=0.65, c=0.45, sp=0.55, w=0.5),
    'POP':                     dict(b=0.80, body=0.55, c=0.55, sp=0.45, w=0.5),
    'REGGAETON':               dict(b=0.72, body=0.55, c=0.62, sp=0.35, w=0.45),
    'HYPERPOP / JERK / RAGETRAP': dict(b=0.88, body=0.45, c=0.80, sp=0.40, w=0.55),
}
NAMES = {
 'RAP': ['Boom Bap Classic', 'Grimy Raw', 'Storyteller Warm', 'Punchline Dry', 'Lyrical Clear', 'Old School 90s', 'Underground Dusty', 'Conscious Smooth', 'Battle Hard', 'East Coast Grit',
         'West Coast Smooth', 'Southern Heavy', 'Dark Drill Rap', 'UK Rap Crisp', 'Jazz Rap Mellow', 'Abstract Lo-Fi', 'Hardcore Shout', 'Double Time Tight', 'Laid Back Pocket', 'Cinematic Mafioso',
         'Street Raw', 'Radio Rap Polish', 'Mixtape Loud', 'Studio Clean', 'Vintage Console', 'Phone Verse Lo-Fi', 'Adlib Stack', 'Hook Wide', 'Spoken Intro', 'Arena Rap'],
 'TRAP': ['Atlanta Dry', 'Dark Melodic', 'Melodic Wide', 'Autotune Ready', 'Hard Punch', 'Street Trap', 'Plug Trap', 'Luxury Polished', 'Bright Lead', 'Slow Drip',
          'Opium Dark', 'Adlib Hype', 'Doubles Thick', 'Melodic Hook', 'Night Ride', 'Cloud Trap', 'Spacey Delay', 'Grimy Trap', 'Club Trap', 'Emo Trap',
          'Drill Trap', 'Minimal Dry', 'Radio Trap', 'Wet Hall', 'Tape Trap', 'Hustle Hard', 'Glossy Air', 'Deep Monotone', 'Ballad Trap', 'Stadium Trap'],
 'RNB': ['Silk Smooth', 'Neo Soul Warm', 'Dark RnB', 'Falsetto Air', 'Bedroom Intimate', '90s RnB', 'Modern Glossy', 'Alt RnB Moody', 'Slow Jam Lush', 'Stacked Harmonies',
         'Velvet Lead', 'Breathy Close', 'Soul Vintage', 'Gospel Power', 'Late Night Hall', 'Trapsoul', 'Lo-Fi RnB', 'Airy Pop RnB', 'Chorus Dream', 'Dry Intimate',
         'Warm Tape', 'Bright Silk', 'Deep Croon', 'Whisper Lead', 'Plate Classic', 'Ambient RnB', 'Groove Dry', 'Afro RnB', 'Retro Funk', 'Ballad Big'],
 'POP': ['Radio Pop', 'Bright Pop', 'Airy Stack', 'Dance Pop', 'Synth Pop 80s', 'Indie Pop Soft', 'Ballad Pop', 'Pop Rock', 'Teen Pop Shine', 'Electro Pop',
         'Whisper Pop', 'Disco Pop', 'Big Chorus', 'Acoustic Pop', 'Dark Pop', 'Hyper Clean', 'Vintage Pop', 'Bedroom Pop', 'Pop Punk', 'K-Pop Gloss',
         'Latin Pop', 'Folk Pop', 'Arena Pop', 'Dream Pop', 'Funk Pop', 'Minimal Pop', 'Euphoric Pop', 'Retro Soul Pop', 'Chill Pop', 'Stadium Anthem'],
 'REGGAETON': ['Perreo Clasico', 'Dembow Duro', 'Romantico', 'Trap Latino', 'Moombahton', 'Old School 2005', 'Urbano Moderno', 'Perreo Oscuro', 'Club Latino', 'Dembow Dominicano',
               'Bachata Urbana', 'Lento Sensual', 'Hook Latino Wide', 'Malianteo', 'Pop Urbano', 'Neoperreo', 'Playero Lo-Fi', 'Romantico Air', 'Calle Dura', 'Afrobeat Latino',
               'Dancehall', 'Corrido Tumbado', 'Salsa Urbana', 'Doble Coro', 'Mixtape Latino', 'Radio Urbano', 'Noche Hall', 'Seco Directo', 'Delay Latino', 'Estadio'],
 'HYPERPOP / JERK / RAGETRAP': ['Hyperpop Glitch', 'Rage Loud', 'Jerk Bounce', 'Digicore', 'Nightcore Bright', 'PluggnB Sweet', 'Rage Plug', 'Glitch Stack', 'Formant Up', 'Emo Hyper',
               'Cloud Rap', 'Vamp Dark', 'Opium Rage', 'Jerk Dry', 'Bubblegum', 'Breakcore Edge', 'Hyper Bright', 'Synth Rage', 'Rage Wide', 'Distant Hyper',
               'Bitcrush Edge', 'Pitch Up Stack', 'Rage Adlib', 'Jersey Jerk', 'Swag Jerk', 'Hyper Ballad', 'Underground Rage', 'Radio Hyper', 'Trance Hyper', 'Robot Hyper'],
}
DESC = {
 'RAP': 'Voz de rap al frente, con cuerpo y palabras claras', 'TRAP': 'Voz de trap fuerte y brillante, lista para el beat',
 'RNB': 'Voz de RnB suave y brillante, con aire y espacio', 'POP': 'Voz de pop pulida, brillante y pareja',
 'REGGAETON': 'Voz urbana latina con presencia y brillo', 'HYPERPOP / JERK / RAGETRAP': 'Voz moderna, muy brillante, apretada y con energia',
}

import os as _os
_tf = _os.path.join(HERE, 've_tame.txt')
TAME = set(l.strip() for l in open(_tf, encoding='utf-8') if l.strip()) if _os.path.exists(_tf) else set()

def has(n, *w): n = n.lower(); return any(x in n for x in w)

def build(genre, idx, name):
    g = GENRES[genre]
    # atributos del caracter a partir del nombre (cada palabra mueve el sonido) + variacion por indice
    b = g['b']; body = g['body']; c = g['c']; sp = g['sp']; w = g['w']; dark = 0.0; lofi = 0.0
    if has(name, 'bright', 'shine', 'gloss', 'air', 'nightcore', 'hyper bright', 'bubblegum', 'k-pop', 'euphoric', 'crisp'): b += 0.15
    if has(name, 'dark', 'opium', 'vamp', 'grimy', 'oscuro', 'shadow', 'moody', 'murky'): dark += 0.5; b -= 0.12
    if has(name, 'warm', 'vintage', 'soul', 'tape', 'console', 'retro', '90s', 'old school', 'croon', 'deep'): body += 0.15; b -= 0.05
    if has(name, 'hard', 'punch', 'loud', 'battle', 'shout', 'duro', 'calle', 'rage', 'heavy', 'mixtape', 'hustle', 'malianteo'): c += 0.15
    if has(name, 'smooth', 'silk', 'soft', 'chill', 'whisper', 'breathy', 'intimate', 'lento', 'romantico', 'mellow', 'laid back'): c -= 0.12
    if has(name, 'dry', 'seco', 'minimal', 'punchline', 'tight'): sp -= 0.2
    if has(name, 'wet', 'hall', 'ambient', 'cloud', 'space', 'distant', 'lush', 'dream', 'cinematic', 'arena', 'stadium', 'estadio', 'big', 'noche'): sp += 0.25
    if has(name, 'wide', 'stack', 'chorus', 'doble', 'doubles', 'harmonies', 'big chorus', 'hook'): w += 0.3
    if has(name, 'lo-fi', 'phone', 'bitcrush', 'playero', 'dusty', 'underground'): lofi += 0.6
    b = min(1, max(0, b + ((idx * 7) % 5 - 2) * 0.03)); c = min(1, max(0.2, c)); sp = min(1, max(0, sp)); w = min(1, max(0, w)); body = min(1, max(0, body))
    ch = []; fx = dict(pon=0)
    full = (genre.split(' / ')[0].title() if genre != 'RNB' else 'RnB') + ' - ' + name
    tame = full in TAME   # el test midio demasiada distorsion: menos color y FET mas suave
    if tame: lofi *= 0.6
    hp = int(80 + (1 - body) * 50 + (10 if 'HYPER' in genre else 0))
    # 1) preamp (rota segun el preset para que cada cadena sea distinta)
    pk = idx % 7
    if has(name, 'tape', 'vintage', 'soul', 'retro', 'old school', '90s'): pk = 1
    if has(name, 'clean', 'polish', 'gloss', 'radio', 'k-pop'): pk = 5
    if pk == 0: ch.append(m(PRE_, GAIN=0, TYPE='A', HPF=hp, DRIVE=1.0, LOW=0, AIR=r1(b * 2)))
    elif pk == 1: ch.append(m(TUBEP, GAIN=0, DRIVE=1.1, BIAS=4, HPF=hp, WARMTH=r1(2 + body * 3), AIR=r1(b * 2)))
    elif pk == 2: ch.append(m(CONS, GAIN=0, CONSOLE='BRIT', DRIVE=1.1, HPF=hp, PRESENCE=r1(1 + b * 2), LOW=r1(body)))
    elif pk == 3: ch.append(m(PRE_, GAIN=0, TYPE='N', HPF=hp, DRIVE=1.1, LOW=r1(body), AIR=r1(b)))
    elif pk == 4: ch.append(m(CONS, GAIN=0, CONSOLE='AMER', DRIVE=1.1, HPF=hp, PRESENCE=r1(1.5 + b * 2), LOW=0))
    elif pk == 5: ch.append(m(CLEAN, GAIN=0, HPF=hp))
    else: ch.append(m(PRE_, GAIN=0, TYPE='C', HPF=hp, DRIVE=1.0, LOW=0, AIR=r1(1 + b * 2)))
    # 2) limpieza: barro y nasal
    ek = idx % 4
    mud = r1(-2 - (1 - body) * 2 - dark * 0.5)
    if ek == 0: ch.append(m(EQ, HF=r1(1.5 + b * 2.5), HF_FREQ=11000, HMF=r1(1 + b * 1.5), HMF_FREQ=3400, LMF=mud, LMF_FREQ=330, LF=r1(-1 + body * 1.5), LF_FREQ=110))
    elif ek == 1: ch.append(m(SEQ, DEPTH_1=r1(-mud + 0.5), FREQ_1=310, DEPTH_2=2.0, FREQ_2=1100, Q_1=3, Q_2=5, HPF=20))
    elif ek == 2: ch.append(m(DEQ, RANGE=-4, FREQ=3000, THRESH=-30, Q=2))
    else: ch.append(m(VEQ, LOW_BOOST=r1(1 + body * 2), LOW_ATTEN=r1(1 + (1 - body)), LOW_FREQ='100', HIGH_BOOST=r1(2 + b * 3), HIGH_FREQ='12K', BANDWIDTH=6, HIGH_ATTEN=0, ATTEN_SEL='20K'))
    # 3) compresion en dos etapas (fuerte y pareja, como voz de tema terminado)
    ck = (idx // 2) % 6
    thr = r1(-22 - c * 8)
    if has(name, 'smooth', 'silk', 'soul', 'romantico', 'lento', 'ballad'): ck = 1
    if has(name, 'hard', 'punch', 'rage', 'battle', 'duro', 'shout'): ck = 0
    if ck == 0: ch += [m(FET, INPUT=r1((2 if tame else 4) + c * 3), RATIO='4', ATTACK=4, RELEASE=6, OUTPUT=0), m(VCA, THRESH=thr, RATIO=r1(3 + c * 2), ATTACK=5, RELEASE=120, AUTO='AUTO', KNEE=8, SC_HPF=100)]
    elif ck == 1: ch += [m(OPTO, PEAK_RED=int(42 + c * 15), MODE='COMP', GAIN=0, EMPHASIS=3, SPEED='NORM'), m(VCA, THRESH=thr, RATIO=r1(2.5 + c * 1.5), ATTACK=8, RELEASE=150, AUTO='AUTO', KNEE=10, SC_HPF=100)]
    elif ck == 2: ch += [m(PEAK, THRESH=r1(-12 - c * 3), RATIO=8, RELEASE=60, KNEE=3), m(OPTO, PEAK_RED=int(45 + c * 12), MODE='COMP', GAIN=0, EMPHASIS=3, SPEED='NORM')]
    elif ck == 3: ch += [m(FET, INPUT=r1((2 if tame else 4) + c * 3), RATIO='4', ATTACK=3, RELEASE=5, OUTPUT=0), m(OPTO, PEAK_RED=int(40 + c * 12), MODE='COMP', GAIN=0, EMPHASIS=3, SPEED='SLOW')]
    elif ck == 4: ch += [m(LEV, TARGET=-17, RANGE=6, SPEED='MED'), m(VCA, THRESH=thr, RATIO=r1(3 + c * 2), ATTACK=4, RELEASE=110, AUTO='AUTO', KNEE=8, SC_HPF=100)]
    else: ch += [m(PEAK, THRESH=r1(-12 - c * 3), RATIO=8, RELEASE=60, KNEE=3), m(BUS, THRESH=r1(-16 - c * 4), RATIO='4', ATTACK='10', RELEASE='AUTO')]
    # 4) color sutil (armonicos medidos, nunca distorsion)
    kk = idx % 6
    if lofi > 0: ch.append(m(LOFI, AMOUNT=r1(1.5 + lofi), MODE='PHONE' if has(name, 'phone') else ('VINYL' if has(name, 'dusty', 'playero') else 'TAPE'), NOISE=0.3, WOBBLE=1, MIX=int(22 + lofi * 15)))
    elif tame: pass
    elif kk == 0: ch.append(m(TAPE, AMOUNT=0.7, SPEED='30', WOW=1, FLUTTER=1, TONE=0))
    elif kk == 1: ch.append(m(TSAT, DRIVE=1.1, BIAS=3, MIX=28))
    elif kk == 2: ch.append(m(HARMG, AMOUNT=0.6, **{'2ND': 65, '3RD': 20, '4TH': 12, '5TH': 5, 'HIGH': 5, 'FOCUS': 250, 'MIX': 40}))
    elif kk == 3: ch.append(m(ISAT, DRIVE=1.1, FOCUS=110, IRON=3, MIX=30))
    elif kk == 4: ch.append(m(SAT, DRIVE=1.1, TYPE='TUBE', MIX=25, TONE=0))
    # (kk == 5: sin color: la voz queda limpia)
    # 5) presencia, brillo y aire (curva de las referencias: +2/+3 dB en 2.5-5 kHz, +4/+6 dB en 6-12 kHz)
    tk = idx % 5
    if tk in (0, 3): ch.append(m(PRES, PRESENCE=r1(2.5 + b * 2), FOCUS=5, FREQ=3300, MUD_CUT=r1(2 + (1 - body) * 2)))
    if tk in (1, 4): ch.append(m(ENH, AMOUNT=r1(3.5 + b * 2), BODY=r1(3 + body * 3), CLARITY=r1(3 + b * 3), AIR=r1(4 + b * 3), SMOOTH=5))
    if tk == 2: ch.append(m(EXC, AMOUNT=r1(1.5 + b * 1.5), FREQ=5500, MODE='CLEAN', AIR=r1(2 + b * 2), MIX=55))
    ch.append(m(AIR, AIR=r1(3.5 + b * 3 - dark * 2), FREQ=12000 if idx % 2 else 11000, SHINE=1, SMOOTH=5))
    # 6) eses siempre controladas (con tanto brillo es clave)
    ch.append(m(DESS, THRESH=r1(-27 - b * 2), RANGE=r1(7 + b * 2), FREQ=int(6200 + b * 1200), MODE='SPLIT' if idx % 3 else 'WIDE'))
    # 7) especiales por genero / nombre
    if has(name, 'formant up', 'pitch up', 'nightcore', 'chipmunk'): ch.append(m(FORM, SHIFT=r1(2 + (idx % 2)), MIX=55))
    if has(name, 'harmonies', 'stack', 'coro', 'doble', 'doubles', 'adlib'): ch.append(m(DBL, AMOUNT=int(22 + w * 10), DETUNE=8, DELAY=16, WIDTH=100, VOICES='4' if has(name, 'stack', 'harmonies') else '2'))
    if has(name, 'robot', 'autotune', 'glitch', 'digicore'): ch.append(m(PITCH, SPEED=5 if has(name, 'robot', 'glitch', 'digicore') else 15, KEY='C', SCALE='MINOR', AMOUNT=100, HUMANIZE=10, on_=0))
    if has(name, 'gospel', 'harmonies', 'big chorus'): ch.append(m(HARM, VOICE_1='+3RD', VOICE_2='+5TH' if idx % 2 else 'OFF', LEVEL=12, WIDTH=80, SCALE='MAJOR'))
    if has(name, 'bitcrush', 'breakcore', 'glitch'): ch.append(m(BIT, BITS=12, RATE=22050, TONE=12000, JITTER=0, MIX=18))
    if has(name, 'chorus', 'dream', '80s', 'synth'): ch.append(m(CHOR, DEPTH=1.5, RATE=0.4, MIX=10))
    elif has(name, 'trance', 'cloud', 'vamp'): ch.append(m(FLAN, DEPTH=2, RATE=0.12, FEEDBACK=20, MIX=9))
    # 8) espacio: delay + reverb segun el caracter
    dk = idx % 6; rk = (idx // 3) % 6
    if has(name, 'delay', 'spacey', 'drip', 'night'): dk = 1
    if sp > 0.15:
        if dk == 0: ch.append(m(TDLY, SYNC='1/4', FEEDBACK=int(22 + sp * 15), WOW=1, SAT=1.0, TONE=3800, MIX=int(8 + sp * 8)))
        elif dk == 1: ch.append(m(DDLY, SYNC='1/4', FEEDBACK=int(30 + sp * 15), DUCK=75, MIX=int(12 + sp * 8)))
        elif dk == 2: ch.append(m(PING, SYNC='1/8D', FEEDBACK=int(20 + sp * 12), TONE=6000, MIX=int(8 + sp * 6)))
        elif dk == 3: ch.append(m(SLAP, TIME=110, FEEDBACK=8, MIX=int(8 + sp * 5), TONE=4500, WIDTH=40))
        elif dk == 4: ch.append(m(MTAP, SYNC='1/8', PATTERN='DOTTED', FEEDBACK=20, MIX=int(8 + sp * 6)))
    if has(name, 'hall', 'arena', 'stadium', 'estadio', 'cinematic', 'big', 'noche'): rk = 1
    if has(name, 'plate'): rk = 0
    if sp <= 0.15: ch.append(m(ROOM, SIZE=1.5, DECAY=0.3, MIX=6, WIDTH=60))
    elif rk == 0: ch.append(m(PLATE, DECAY=r1(1.4 + sp * 1.4), MIX=int(8 + sp * 8), PREDELAY=30, DAMP=4, LOW_CUT=250))
    elif rk == 1: ch.append(m(HALL, DECAY=r1(2.0 + sp * 1.5), MIX=int(8 + sp * 8), PREDELAY=40, SIZE=7, DAMP=5, LOW_CUT=220))
    elif rk == 2: ch.append(m(ROOM, SIZE=r1(2 + sp * 3), DECAY=r1(0.4 + sp * 0.6), MIX=int(7 + sp * 6), WIDTH=70))
    elif rk == 3: ch.append(m(CHAM, DECAY=r1(1.0 + sp), MIX=int(8 + sp * 7)))
    elif rk == 4: ch.append(m(SHIM, DECAY=r1(3 + sp * 2), MIX=int(6 + sp * 6), SHIMMER=25) if 'HYPER' in genre or has(name, 'dream', 'ambient', 'euphoric') else m(SPRING, DECAY=r1(1.2 + sp), MIX=int(8 + sp * 6), TENSION=5, DRIP=3))
    else: ch.append(m(PLATE, DECAY=r1(1.2 + sp * 1.2), MIX=int(7 + sp * 7), PREDELAY=20, DAMP=5, LOW_CUT=280))
    if w > 0.45: ch.append(m(WIDE, WIDTH=int(110 + w * 25), MONO_BASS=150))
    fx['rtype'] = { PLATE: 'PLATE', HALL: 'HALL', ROOM: 'ROOM', CHAM: 'CHAMBER', SPRING: 'SPRING', SHIM: 'SHIMMER' }.get([t for t, _ in ch if t in (PLATE, HALL, ROOM, CHAM, SPRING, SHIM)][-1], 'PLATE')
    voice = ('Brillante' if b > 0.75 else 'Clara') + (', oscura' if dark else '') + (', calida' if body > 0.7 else '') + (', muy comprimida' if c > 0.75 else (', suave' if c < 0.45 else ', comprimida')) + (', seca' if sp < 0.2 else (', espaciosa' if sp > 0.6 else '')) + (', ancha' if w > 0.6 else '')
    return ch, fx, voice

# ============================================================================ etapa final de mix + master (todas las cadenas)
# FINAL TONE (cuerpo, presencia, aire) > MB GLUE (pareja) > PARALLEL (densidad) > VOCAL LIMITER (volumen de tema terminado)
# El volumen sale de la compresion y del limitador (5 ms de anticipacion), nunca de saturar.
def finalize_chain(name, chain, drive):
    keep = [c for c in chain if c[0] not in (LIM, PCTL, FTONE, MB, PAR)]
    tail = [m(FTONE, TILT=0.5, LOW=1.5, HIGH=2.0, AIR=5, WARMTH=3), m(MB, THRESH=-26, RATIO=3.0, LOW_TRIM=0.5, HIGH_TRIM=1.0),
            m(PAR, THRESH=-36, RATIO=8, ATTACK=1.5, RELEASE=120, BLEND=24, DRIVE=0.4, TONE=1),
            m(LIM, GAIN=drive, CEILING=-1.0, RELEASE=120, CHARACTER='CLEAN')]
    out = keep + tail
    while len(out) > 16:
        # si no entra, primero se saca el ancho / chorus / un delay, despues la paralela
        for t in (WIDE, CHOR, FLAN, SLAP, MTAP, PING, PAR):
            idx = next((i for i, (tt, _) in enumerate(out) if tt == t), -1)
            if idx >= 0: out.pop(idx); break
        else: out.pop(len(out) - 5)
    return out

# armado: cada cadena tiene que ser unica (ve_gen.py lo verifica); si choca, se le suma un detalle distinto
_used = set()
_extras = [lambda: m(WIDE, WIDTH=115, MONO_BASS=150), lambda: m(CHOR, DEPTH=1.5, RATE=0.35, MIX=8), lambda: m(SLAP, TIME=95, FEEDBACK=6, MIX=6, TONE=5000, WIDTH=30),
           lambda: m(GATE, THRESH=-58, RANGE=8, RATIO=2, RELEASE=200), lambda: m(XFMR, COLOR=1.5, CORE='STEEL', FOCUS=120), lambda: m(FILT, HPF=100, LPF=19500, HP_SLOPE='24')]
for genre, names in NAMES.items():
    assert len(names) == 30, genre
    for i, nm in enumerate(names):
        chain, fx, voice = build(genre, i, nm)
        k = 0
        while tuple(t for t, _ in finalize_chain(nm, chain, 7)) in _used:
            e = _extras[k % len(_extras)](); chain = chain[:-1] + [e] + chain[-1:] if k < len(_extras) else [e] + chain; k += 1
        _used.add(tuple(t for t, _ in finalize_chain(nm, chain, 7)))
        desc = DESC[genre] + '. Cadena: preamp, limpieza, compresion en dos etapas, color sutil, presencia y aire, de-esser, espacio y etapa final de mix + master.'
        P(genre, genre.split(' / ')[0].title() if genre != 'RNB' else 'RnB', nm, voice, desc, chain, fx)

