# Presets de artistas de ZF- VOCAL ENGINE (lo lee ve_gen.py).
# Inspirados en caracteristicas sonoras publicas: no son copias de las sesiones reales de cada artista.
# Cada cadena tiene una arquitectura propia (ve_gen.py rechaza dos cadenas con la misma secuencia de modulos).
# Nivel de referencia de entrada: voz alrededor de -18 LUFS.
PRE_='ANALOG PREAMP'; TUBEP='TUBE PREAMP'; CONS='VINTAGE CONSOLE PREAMP'; CLEAN='CLEAN PREAMP'; XFMR='TRANSFORMER COLOR'
EQ='4-BAND PARAMETRIC EQ'; VEQ='VINTAGE EQ'; SEQ='SURGICAL EQ'; DEQ='DYNAMIC EQ'; FILT='HIGH-PASS / LOW-PASS'
FET='FET COMPRESSOR'; OPTO='OPTO COMPRESSOR'; VCA='VCA COMPRESSOR'; BUS='VINTAGE BUS COMPRESSOR'; PEAK='FAST PEAK COMPRESSOR'; LEV='VOCAL LEVELER'; GATE='GATE / EXPANDER'
SAT='ANALOG SATURATION'; TSAT='TUBE SATURATION'; TAPE='TAPE SATURATION'; ISAT='TRANSFORMER SATURATION'; EXC='EXCITER'; SCLIP='SOFT CLIPPER'; HCLIP='HARD CLIPPER'; BIT='BIT CRUSHER'; LOFI='LO-FI PROCESSOR'
DESS='DE-ESSER'; ENH='VOCAL ENHANCER'; PRES='VOCAL PRESENCE'; AIR='AIR GENERATOR'; FORM='FORMANT SHIFTER'; PITCH='PITCH CORRECTION'; DBL='VOCAL DOUBLER'; HARM='HARMONIZER'
PLATE='VINTAGE PLATE REVERB'; HALL='HALL REVERB'; ROOM='ROOM REVERB'; SLAP='SLAP DELAY'; TDLY='ANALOG TAPE DELAY'; PING='PING PONG DELAY'; CHOR='CHORUS'; FLAN='FLANGER'; WIDE='STEREO WIDTH'
MB='MULTIBAND COMPRESSOR'; PAR='PARALLEL COMPRESSOR'; HARMG='HARMONIC GENERATOR'; CHAM='CHAMBER REVERB'; SPRING='SPRING REVERB'; SHIM='SHIMMER REVERB'; DDLY='DUCKING DELAY'; MTAP='MULTI-TAP DELAY'
LIM='VOCAL LIMITER'; PCTL='PEAK CONTROLLER'; FTONE='FINAL TONE'; OUTG='OUTPUT GAIN'

# ============================================================================ V3: VOCES MAINSTREAM LIMPIAS
# Criterio: voz al frente, clara y pareja, lista para el mix. Saturacion sutil (nunca distorsion audible),
# compresion en dos etapas (control de picos + nivelado) con 4-8 dB de reduccion, EQ que limpia barro y suma aire,
# de-esser, glue suave y espacio medido. El test del VST mide la distorsion (THD) de cada preset y rechaza los que se pasen.
def m(t, **kw): return (t, { k.replace('_', ' ') if not k.endswith('_') else k: v for k, v in kw.items() })
def pre(ty='A', hp=90, drive=1.0, low=0, air=0, gain=0): return m(PRE_, GAIN=gain, TYPE=ty, HPF=hp, DRIVE=drive, LOW=low, AIR=air)
def tube(hp=90, drive=1.2, bias=4, warmth=3, air=1): return m(TUBEP, GAIN=0, DRIVE=drive, BIAS=bias, HPF=hp, WARMTH=warmth, AIR=air)
def cons(c='BRIT', hp=90, drive=1.2, pres=1.5, low=0): return m(CONS, GAIN=0, CONSOLE=c, DRIVE=drive, HPF=hp, PRESENCE=pres, LOW=low)
def clean(hp=95): return m(CLEAN, GAIN=0, HPF=hp)
def xfmr(col=2, core='STEEL', foc=120): return m(XFMR, COLOR=col, CORE=core, FOCUS=foc)
def eq(hf=2.5, hff=11000, hmf=0.0, hmff=3200, lmf=-2.5, lmff=350, lf=-1.0, lff=120): return m(EQ, HF=hf, HF_FREQ=hff, HMF=hmf, HMF_FREQ=hmff, LMF=lmf, LMF_FREQ=lmff, LF=lf, LF_FREQ=lff)
def veq(lb=1.5, la=1, lfq='100', hb=3, hfq='12K', bw=6, ha=0): return m(VEQ, LOW_BOOST=lb, LOW_ATTEN=la, LOW_FREQ=lfq, HIGH_BOOST=hb, HIGH_FREQ=hfq, BANDWIDTH=bw, HIGH_ATTEN=ha, ATTEN_SEL='20K')
def seq(d1=3, f1=320, d2=2.5, f2=3000, q1=3, q2=6, hp=20): return m(SEQ, DEPTH_1=d1, FREQ_1=f1, DEPTH_2=d2, FREQ_2=f2, Q_1=q1, Q_2=q2, HPF=hp)
def deq(r=-4, f=3000, t=-30, q=2): return m(DEQ, RANGE=r, FREQ=f, THRESH=t, Q=q)
def filt(hp=110, lp=19000): return m(FILT, HPF=hp, LPF=lp, HP_SLOPE='24')
def fet(i=8, r='4', a=4, rel=6, out=0): return m(FET, INPUT=i, RATIO=r, ATTACK=a, RELEASE=rel, OUTPUT=out)
def opto(pr=50, sp='NORM', mode='COMP'): return m(OPTO, PEAK_RED=pr, MODE=mode, GAIN=0, EMPHASIS=3, SPEED=sp)
def vca(t=-24, r=3.5, a=6, rel=150, auto='AUTO', knee=8): return m(VCA, THRESH=t, RATIO=r, ATTACK=a, RELEASE=rel, AUTO=auto, KNEE=knee, SC_HPF=100)
def bus(t=-18, r='4', a='10', rel='AUTO'): return m(BUS, THRESH=t, RATIO=r, ATTACK=a, RELEASE=rel)
def peak(t=-12, r=8, rel=60): return m(PEAK, THRESH=t, RATIO=r, RELEASE=rel, KNEE=3)
def lev(t=-18, rng=5, sp='MED'): return m(LEV, TARGET=t, RANGE=rng, SPEED=sp)
def gate(t=-55, rng=10): return m(GATE, THRESH=t, RANGE=rng, RATIO=2, RELEASE=200)
def sat(d=2, ty='TAPE', mix=40, tone=0): return m(SAT, DRIVE=d, TYPE=ty, MIX=mix, TONE=tone)
def tsat(d=1.8, mix=35, bias=4): return m(TSAT, DRIVE=d, BIAS=bias, MIX=mix)
def tape(a=2, sp='15', wow=3, fl=3, tone=0): return m(TAPE, AMOUNT=a, SPEED=sp, WOW=wow, FLUTTER=fl, TONE=tone)
def isat(d=1.5, foc=110, iron=3, mix=40): return m(ISAT, DRIVE=d, FOCUS=foc, IRON=iron, MIX=mix)
def exc(a=2, f=5500, mode='CLEAN', air=2, mix=60): return m(EXC, AMOUNT=a, FREQ=f, MODE=mode, AIR=air, MIX=mix)
def harm(a=0.7, h2=60, h3=25, mix=50): return m(HARMG, AMOUNT=a, **{'2ND': h2, '3RD': h3, '4TH': 15, '5TH': 5, 'HIGH': 5, 'FOCUS': 250, 'MIX': mix})
def air(a=4, f=12000, shine=1, smooth=5): return m(AIR, AIR=a, FREQ=f, SHINE=shine, SMOOTH=smooth)
def pres(p=3, f=3200, mud=3, focus=5): return m(PRES, PRESENCE=p, FOCUS=focus, FREQ=f, MUD_CUT=mud)
def enh(a=4, body=4, cl=4, ai=5, sm=5): return m(ENH, AMOUNT=a, BODY=body, CLARITY=cl, AIR=ai, SMOOTH=sm)
def dess(t=-27, r=7, f=6500, mode='SPLIT'): return m(DESS, THRESH=t, RANGE=r, FREQ=f, MODE=mode)
def par(t=-32, b=22, d=0.5, tone=1): return m(PAR, THRESH=t, RATIO=8, ATTACK=1.5, RELEASE=120, BLEND=b, DRIVE=d, TONE=tone)
def mb(t=-22, r=2.5, ht=0.5, lt=-0.5): return m(MB, THRESH=t, RATIO=r, LOW_TRIM=lt, HIGH_TRIM=ht)
def form(s=1, mix=30): return m(FORM, SHIFT=s, MIX=mix)
def pitch(key='C', scale='MINOR', spd=15): return m(PITCH, SPEED=spd, KEY=key, SCALE=scale, AMOUNT=100, HUMANIZE=20, on_=0)
def dbl(a=25, det=8, d=18, v='2'): return m(DBL, AMOUNT=a, DETUNE=det, DELAY=d, WIDTH=100, VOICES=v)
def harmz(v1='+3RD', v2='OFF', lvl=15, sc='MINOR'): return m(HARM, VOICE_1=v1, VOICE_2=v2, LEVEL=lvl, WIDTH=80, SCALE=sc)
def plate(d=1.8, mix=12, pd=25, damp=4): return m(PLATE, DECAY=d, MIX=mix, PREDELAY=pd, DAMP=damp, LOW_CUT=250)
def hall(d=2.6, mix=11, pd=35, size=7): return m(HALL, DECAY=d, MIX=mix, PREDELAY=pd, SIZE=size, DAMP=5, LOW_CUT=220)
def room(size=3, d=0.5, mix=9): return m(ROOM, SIZE=size, DECAY=d, MIX=mix, WIDTH=70)
def cham(d=1.2, mix=12): return m(CHAM, DECAY=d, MIX=mix)
def spring(d=1.6, mix=12): return m(SPRING, DECAY=d, MIX=mix, TENSION=5, DRIP=3)
def shim(d=4, mix=9, s=30): return m(SHIM, DECAY=d, MIX=mix, SHIMMER=s)
def slap(t=110, mix=11, fb=8): return m(SLAP, TIME=t, FEEDBACK=fb, MIX=mix, TONE=4500, WIDTH=40)
def tdly(sync='1/4', fb=28, mix=12, tone=3500): return m(TDLY, SYNC=sync, FEEDBACK=fb, WOW=2, SAT=1.5, TONE=tone, MIX=mix)
def ping(sync='1/8D', fb=28, mix=10): return m(PING, SYNC=sync, FEEDBACK=fb, TONE=6000, MIX=mix)
def ddly(sync='1/4', fb=35, mix=18): return m(DDLY, SYNC=sync, FEEDBACK=fb, DUCK=75, MIX=mix)
def mtap(sync='1/8', pat='DOTTED', mix=12): return m(MTAP, SYNC=sync, PATTERN=pat, FEEDBACK=20, MIX=mix)
def chor(d=2, mix=12): return m(CHOR, DEPTH=d, RATE=0.4, MIX=mix)
def flan(d=2, mix=10): return m(FLAN, DEPTH=d, RATE=0.12, FEEDBACK=20, MIX=mix)
def wide(w=125, mb_=150): return m(WIDE, WIDTH=w, MONO_BASS=mb_)
def lofi(a=2, mode='RADIO', mix=25): return m(LOFI, AMOUNT=a, MODE=mode, NOISE=0.5, WOBBLE=1, MIX=mix)
def ftone(tilt=0.3, hi=1.0, ai=2.5, warm=1.5, low=0): return m(FTONE, TILT=tilt, LOW=low, HIGH=hi, AIR=ai, WARMTH=warm)
def lim(g=1.0, ch_='CLEAN'): return m(LIM, GAIN=g, CEILING=-1.0, RELEASE=90, CHARACTER=ch_)
def pctl(t=-6): return m(PCTL, THRESH=t, SPEED=6, KNEE=6)
def FX(**kw): d = dict(pon=0); d.update(kw); return d

# ============================================================================ TRAP
P('TRAP', 'Future', 'Dark Atmos', 'Oscura, nasal y envuelta', 'Valvula suave, cuerpo oscuro, FET + optico para que quede pareja y un delay que solo aparece en los huecos.',
  ch(tube(hp=95, drive=1.0, warmth=4), eq(hf=1.5, hff=10000, hmf=1.5, hmff=2400, lmf=-3, lmff=420), fet(i=5), opto(50, 'SLOW'), deq(-4, 3200), dess(-28, 7, 6200), tape(1.0, '15', 4, 3, -1), mb(), ddly('1/4', 35, 16), hall(2.8, 11), lim()),
  FX(key='A', rtype='HALL'))
P('TRAP', 'Travis Scott', 'Psychedelic', 'Grave, ancha y psicodelica', 'Preamp con transformador, VCA, color de valvula sutil, delay de cinta a la negra y plate grande con doble voz por los costados.',
  ch(pre('N', 85, 1.2), seq(3, 300, 2, 3600), vca(-25, 4, 5, 140), tsat(1.2, 30), eq(hf=3, hmf=1.5, hmff=2800, lmf=-2, lmff=300), dess(-27, 7), par(-32, 20), tdly('1/4', 32, 13), plate(2.6, 13, 35), dbl(22, 10, 20), wide(120), lim()),
  FX(key='C', rtype='PLATE'))
P('TRAP', 'Playboi Carti', 'Opium', 'Aguda, brillante y al frente', 'Mucho brillo y aire, compresion rapida para que cada palabra golpee, sin distorsion; ping pong corto.',
  ch(clean(140), eq(hf=4, hff=10000, hmf=2.5, hmff=4200, lmf=-4, lmff=300, lf=-3, lff=160), peak(-13, 10), vca(-22, 4, 3, 100), exc(2.5, 5000, 'TAPE', 3, 50), air(5, 11000, 2), dess(-25, 8, 7000), ping('1/16', 22, 9), lim(1.5)),
  FX(key='F#', rtype='ROOM'))
P('TRAP', 'Don Toliver', 'Melodic', 'Suave, melodica y espaciosa', 'Consola calida, EQ dinamico en la dureza, nivelador y optico; chorus suave y hall largo para las melodias.',
  ch(cons('BRIT', 85, 1.2, 2), deq(-5, 3400, -30, 2.5), lev(-17, 6, 'SLOW'), opto(52), enh(4, 5, 4, 5, 5), dess(-28, 7), chor(1.5, 10), hall(3.2, 13, 45), lim(0.8)),
  FX(key='D', don=1, dtime='1/4', dfb=28, dmix=9, dtype='DUCK', rtype='HALL'))
P('TRAP', 'Young Thug', 'Experimental', 'Elastica, nasal y cambiante', 'Preamp brillante, formantes apenas arriba, VCA rapido, saturacion FET muy leve y flanger lento de fondo.',
  ch(pre('C', 110, 1.2), form(1, 25), vca(-24, 4, 3, 110), sat(1.3, 'FET', 30, 0.5), eq(hf=3, hmf=1, hmff=3000, lmf=-2.5, lmff=320), dess(-26, 7), harmz('+3RD', 'OFF', 12), flan(2, 9), plate(1.6, 12), lim()),
  FX(key='G', rtype='PLATE'))
P('TRAP', 'Lil Baby', 'Atlanta', 'Directa, seca y al frente', 'Seca de Atlanta: FET + VCA, presencia, eses controladas y una sala muy chica.',
  ch(clean(100), eq(hf=2.5, hmf=2, hmff=3600, lmf=-3, lmff=380, lf=-2, lff=140), fet(9), vca(-20, 3, 6, 120), pres(3.5, 3400, 4), dess(-26, 8, 6800), room(2, 0.35, 7), pctl(-5)),
  FX(rtype='ROOM'))
P('TRAP', 'Gunna', 'Wunna', 'Relajada, suave y brillante', 'Valvula, optico lento y bus comp que la pega; aire alto y delay de cinta a la negra con punto.',
  ch(tube(90, 1.2, 4, 3, 1.5), opto(48, 'SLOW'), bus(-16, '2', '10'), air(5, 12500, 1, 5), dess(-29, 7, 7200, 'WIDE'), tdly('1/4D', 28, 11, 3800), mb(-22, 2.5, 1.0), lim()),
  FX(key='E', ron=1, rsize=45, rmix=11, rtype='PLATE'))
P('TRAP', '21 Savage', 'Monotone', 'Grave, monotona y seca', 'Hierro sutil en los graves, FET lento, sin brillo exagerado y una sala minima.',
  ch(xfmr(2, 'IRON', 110), eq(hf=1, hff=10000, hmf=1.5, hmff=2500, lmf=-1.5, lmff=500, lf=1, lff=110), fet(7, '4', 3, 4), lev(-18, 4, 'FAST'), dess(-30, 6, 5800), room(1.5, 0.3, 6), lim(0.8)),
  FX(rtype='ROOM'))
P('TRAP', 'Lil Uzi Vert', 'Eternal', 'Aguda, energica y brillante', 'Filtro de graves firme, VCA rapido, excitador suave, aire y ping pong; abierto al estereo.',
  ch(pre('C', 125, 1.2, 0, 2), filt(130), vca(-24, 4, 2, 90), exc(2, 5000, 'TAPE', 3, 55), air(4.5, 11000, 2), dess(-25, 8), ping('1/8', 26, 11), wide(125, 160), lim(1.2)),
  FX(key='B', ron=1, rsize=35, rmix=9, rtype='PLATE'))
P('TRAP', 'Kodak Black', 'Florida', 'Ronca, cruda y con calle', 'Gate suave, consola americana, valvula leve, control de picos, cortes finos y slap.',
  ch(gate(-55, 10), cons('AMER', 95, 1.2, 2.5), tsat(1.2, 30, 3), peak(-12, 8), seq(3, 320, 2.5, 2900, 3, 6), dess(-27, 7), slap(120, 11), lim()),
  FX(rtype='ROOM'))
# ============================================================================ BOOM BAP
P('BOOM BAP', 'J. Cole', 'Storyteller', 'Calida, clara y natural', 'Consola britanica, optico, EQ pasivo con graves y aire suaves; plate corto casi invisible.',
  ch(cons('BRIT', 75, 1.2, 2, 1), opto(45), veq(2, 1.5, '100', 3, '10K', 6), dess(-28, 6), plate(1.2, 8, 25, 5), lim(0.8)),
  FX(rtype='PLATE'))
P('BOOM BAP', 'Kendrick Lamar', 'Versatile', 'Precisa, dinamica y con caracter', 'FET + optico en serie, cortes finos, presencia y ping pong corto para las dobles.',
  ch(pre('A', 90, 1.2), seq(3, 280, 3, 3100, 2.5, 8, 70), fet(7, '4', 5, 6), opto(42), pres(3, 3000, 3), dess(-27, 7), ping('1/8', 18, 7), lim()),
  FX(rtype='ROOM'))
P('BOOM BAP', 'Westside Gunn', 'Grimy Rap', 'Nasal, con mucho medio y textura', 'Consola americana, EQ al medio, FET, cinta lenta y una sala corta. Color sucio pero sin romper.',
  ch(cons('AMER', 115, 1.2, 3), eq(hf=-1, hff=9000, hmf=3, hmff=1800, lmf=1.5, lmff=700, lf=-3, lff=180), fet(10, '8', 4, 5), tape(1.5, '7.5', 8, 6, -1.5), dess(-28, 6), room(2.5, 0.45, 10), lim(1.0, 'WARM')),
  FX(rtype='ROOM'))
P('BOOM BAP', 'Freddie Gibbs', 'Gangsta Grit', 'Grave, firme y articulada', 'Valvula, bus comp de los 90, hierro sutil en los graves y slap delay.',
  ch(tube(80, 1.2, 4, 4), bus(-17, '4', '3', '.3'), isat(1.4, 120, 3, 40), eq(hf=1.5, hmf=2, hmff=2200, lmf=-2, lmff=450, lf=1, lff=90), dess(-27, 7), slap(135, 10), lim()),
  FX(rtype='ROOM'))
P('BOOM BAP', 'MF DOOM', 'Villain Tape', 'Opaca, de cinta y radio', 'Radio lo-fi en paralelo (poco), cinta lenta, bus comp y pasa bajos que oscurece; la voz sigue entendiendose.',
  ch(pre('N', 110, 1.2), bus(-18, '4', '10', '.6'), lofi(2, 'RADIO', 25), tape(1.5, '7.5', 12, 10, -2), filt(110, 10000), room(3, 0.5, 9), lim(1.0, 'WARM')),
  FX(rtype='ROOM'))
P('BOOM BAP', 'Nas', 'Illmatic', 'Clara, seca y clasica', 'Consola, VCA rapido, EQ vintage y un plate apenas audible.',
  ch(cons('AMER', 85, 1.2, 2.5), vca(-22, 4, 4, 120, 'OFF', 5), veq(1.5, 0, '100', 2, '8K', 4, 1), dess(-28, 6), plate(1.0, 7, 10, 6), pctl(-6)),
  FX(rtype='PLATE'))
P('BOOM BAP', 'Joey Bada$$', 'Golden Era', 'Calida, rimada y con punch', 'Valvula, optico rapido, excitador suave y delay de cinta a la corchea.',
  ch(tube(85, 1.2, 4, 3, 1), opto(52, 'FAST'), exc(1.6, 3500, 'TUBE', 1.5, 50), dess(-27, 7, 6400), tdly('1/8', 20, 9, 2600), lim()),
  FX(rtype='ROOM'))
P('BOOM BAP', 'Tyler, The Creator', 'Eccentric', 'Grave, expresiva y teatral', 'Preamp con cuerpo, VCA, cinta, chorus leve y room ancho.',
  ch(pre('N', 70, 1.2, 1.5), vca(-23, 3.5, 5, 160), tape(1.5, '15', 4, 4, -0.5), eq(hf=2, lmf=-2, lmff=300), dess(-28, 6), chor(2, 10), room(6, 0.9, 11), lim()),
  FX(rtype='ROOM'))
P('BOOM BAP', 'A$AP Rocky', 'Harlem Haze', 'Fluida, brumosa y estilizada', 'Nivelador, VCA con liberacion automatica, presencia, flanger muy leve y hall.',
  ch(pre('A', 90, 1.2), lev(-17, 6, 'SLOW'), vca(-24, 3.5, 6, 200), pres(3, 2800, 4), dess(-27, 7), flan(1.5, 8), hall(2.8, 10, 40, 6), lim()),
  FX(rtype='HALL'))
P('BOOM BAP', 'Earl Sweatshirt', 'Lo-Fi Drift', 'Baja, densa y apagada', 'Transformador, EQ dinamico, cassette muy suave en paralelo, nivelador lento y plate oscuro.',
  ch(xfmr(2.5, 'NICKEL', 150), deq(-5, 2500, -32, 1.5), lofi(1.5, 'TAPE', 20), lev(-19, 5, 'SLOW'), filt(90, 12000), plate(0.9, 8, 15, 8), lim(0.6, 'WARM')),
  FX(rtype='PLATE'))
# ============================================================================ REGGAETON
P('REGGAETON', 'Bad Bunny', 'Conejo', 'Grave, nasal y presente', 'Afinacion cargada (apagada), VCA, EQ con aire, cinta sutil, ping pong y plate: urbano latino moderno.',
  ch(pre('N', 100, 1.2), pitch('C', 'MINOR', 10), vca(-24, 4, 4, 110), eq(hf=3, hmf=2, hmff=3000, lmf=-3, lmff=330), tape(1.5, '15', 3, 3), dess(-26, 8), mb(), ping('1/8D', 26, 10), plate(1.8, 11, 30), lim(1.2)),
  FX(key='C', rtype='PLATE'))
P('REGGAETON', 'Feid', 'Ferxxo Verde', 'Suave, cercana y melodica', 'Optico lento, EQ brillante, aire y un doble muy suave con hall.',
  ch(clean(95), opto(50, 'SLOW'), eq(hf=3.5, hff=12000, hmf=1.5, hmff=3500, lmf=-2, lmff=300, lf=-2, lff=150), air(4.5, 11000, 1, 5), dess(-27, 7), dbl(20, 7, 16), hall(2.4, 11, 35, 6), lim()),
  FX(key='A', rtype='HALL'))
P('REGGAETON', 'Rauw Alejandro', 'R&B Latino', 'Aguda, limpia y con brillo', 'Preamp brillante, EQ dinamico, bus comp, excitador limpio, chorus leve y plate.',
  ch(pre('C', 110, 1.2, 0, 1.5), deq(-4, 2800, -28), bus(-15, '4', '3'), exc(1.8, 6000, 'CLEAN', 3, 55), dess(-27, 8, 7000), chor(1.5, 9), plate(2.0, 12, 25), lim(1.2)),
  FX(key='F', rtype='PLATE'))
P('REGGAETON', 'J Balvin', 'Colores', 'Limpia, alegre y redonda', 'Transparente: nivelador, VCA suave, presencia, slap y plate.',
  ch(clean(90), lev(-17, 6), vca(-21, 3, 7, 150, 'OFF', 9), pres(3, 3300, 3), dess(-28, 6), slap(90, 9), plate(1.3, 9), lim()),
  FX(key='G', rtype='PLATE'))
P('REGGAETON', 'Myke Towers', 'Young Kingz', 'Rapeada, grave y firme', 'Valvula, FET, cortes finos, de-esser y delay de cinta suave.',
  ch(tube(90, 1.2, 4, 4), fet(8, '4', 4, 5), seq(3, 350, 2, 4200, 3, 7), dess(-27, 7, 6200), tdly('1/4', 22, 8, 3000), lim()),
  FX(rtype='ROOM'))
P('REGGAETON', 'Mora', 'Paraiso', 'Atmosferica, suave y aerea', 'Optico, aire alto, formantes apenas arriba, hall largo y doble de cuatro voces bajo.',
  ch(pre('A', 100, 1.2, 0, 2), opto(50), air(5, 12000, 1, 6), form(1, 20), dess(-27, 7), hall(3.4, 13, 50, 8), dbl(18, 9, 22, '4'), lim()),
  FX(key='E', rtype='HALL'))
P('REGGAETON', 'Anuel AA', 'Real Hasta', 'Grave, cavernosa y comprimida', 'Hierro sutil, afinacion cargada (apagada), VCA firme, EQ grave y hall oscuro.',
  ch(xfmr(2.5, 'IRON', 100), pitch('C', 'MINOR', 0), vca(-25, 4.5, 3, 100), eq(hf=1.5, hff=10000, hmf=2, hmff=2600, lmf=-2, lmff=380, lf=1.5, lff=100), dess(-27, 7), hall(3.0, 11, 30, 6), lim(1.2)),
  FX(rtype='HALL'))
P('REGGAETON', 'Dei V', 'Trap Latino', 'Seca, directa y brillante', 'Control de picos, EQ brillante, aire y ping pong; trap latino moderno sin saturar.',
  ch(pre('C', 120, 1.2), peak(-12, 8), eq(hf=3.5, hff=10000, hmf=2.5, hmff=3800, lmf=-3, lmff=320, lf=-3, lff=150), air(4.5, 10000, 2), dess(-26, 8), ping('1/8', 24, 8), lim(1.5)),
  FX(rtype='ROOM'))
P('REGGAETON', 'Quevedo', 'Columbia', 'Grave, calida y relajada', 'Consola, optico lento, EQ vintage de graves, hierro suave y plate con delay a la negra.',
  ch(cons('BRIT', 70, 1.2, 1.5, 2), opto(50, 'SLOW'), veq(3, 2, '60', 2, '12K', 7), isat(1.2, 90, 3, 35), dess(-28, 6), plate(1.7, 11, 30), lim()),
  FX(key='A', don=1, dtime='1/4', dfb=26, dmix=8, rtype='PLATE'))
P('REGGAETON', 'Duki', 'Rockstar', 'Rapida, aguda y con energia', 'Preamp brillante, FET, valvula leve, excitador, ping pong rapido y sala.',
  ch(pre('C', 120, 1.2), fet(9, '8', 5, 6), tsat(1.2, 30), exc(2, 4500, 'TUBE', 2.5, 50), dess(-25, 8), ping('1/16', 24, 9), room(3, 0.5, 7), lim(1.2)),
  FX(key='B', rtype='ROOM'))
# ============================================================================ DRILL
P('DRILL', 'Central Cee', 'London Flow', 'Rapida, clara y seca', 'Limpia y rapida: VCA, presencia, de-esser y sala corta.',
  ch(clean(110), vca(-23, 4, 2, 80), pres(4, 3600, 5), dess(-27, 8), room(2, 0.35, 6), pctl(-5)),
  FX(rtype='ROOM'))
P('DRILL', 'Pop Smoke', 'Woo', 'Muy grave, ronca y potente', 'Transformador, FET, hierro suave en los graves, EQ con peso y hall oscuro. Formantes sin tocar.',
  ch(xfmr(3, 'IRON', 90), fet(9, '8', 4, 5), isat(1.6, 90, 4, 45), eq(hf=1, hff=10000, hmf=2, hmff=1800, lmf=-1, lmff=500, lf=2, lff=90), dess(-28, 6), hall(2.0, 9, 20, 5), lim(1.0, 'WARM')),
  FX(rtype='HALL'))
P('DRILL', 'Sheff G', 'Brooklyn', 'Seca, marcada y agresiva', 'Gate, consola americana, control de picos, saturacion FET leve y slap.',
  ch(gate(-52, 12), cons('AMER', 110, 1.2, 3), peak(-12, 10), sat(1.3, 'FET', 30), dess(-26, 8), slap(100, 9), lim(1.2)),
  FX(rtype='ROOM'))
P('DRILL', 'Headie One', 'UK Smooth', 'Suave, grave y cercana', 'Valvula, optico, EQ dinamico y plate oscuro.',
  ch(tube(85, 1.2, 4, 5), opto(48), deq(-5, 3000, -30), dess(-28, 7), plate(1.5, 9, 20, 7), lim()),
  FX(rtype='PLATE'))
P('DRILL', 'Fivio Foreign', 'Bronx Energy', 'Gritada, cruda y energica', 'Para gritos: control de picos fuerte, clipper suave con muy poco recorte, presencia y room.',
  ch(pre('C', 120, 1.2), peak(-10, 16), m(SCLIP, DRIVE=2, CEILING=-1, SHAPE=7, MIX=50), pres(3.5, 2800, 4), dess(-24, 9), room(3, 0.4, 8), lim(1.2)),
  FX(rtype='ROOM'))
P('DRILL', 'Digga D', 'West London', 'Seca, compacta y oscura', 'Nivelador rapido, bus comp, cortes finos y delay de cinta a la corchea.',
  ch(clean(100), lev(-18, 5, 'FAST'), bus(-17, '4', '1', '.3'), seq(3.5, 400, 3, 5000, 2, 6), dess(-27, 7), tdly('1/8', 16, 7, 2500), lim()),
  FX(rtype='ROOM'))
P('DRILL', 'Dave', 'Poetic', 'Clara, intima y dinamica', 'Natural e intima: consola britanica, optico suave, EQ vintage y plate largo con poca mezcla.',
  ch(cons('BRIT', 75, 1.2, 2), opto(40, 'SLOW'), veq(1.5, 0, '100', 3, '12K', 7), plate(2.2, 8, 40), lev(-18, 4, 'SLOW'), lim(0.6)),
  FX(rtype='PLATE'))
P('DRILL', 'Unknown T', 'Grave Bounce', 'Grave, ritmica y con presencia', 'Hierro sutil, FET rapido, presencia y slap corto.',
  ch(isat(1.4, 110, 3, 50), fet(8, '4', 6, 6), pres(3.5, 3200, 4), dess(-27, 7), slap(85, 8), lim()),
  FX(rtype='ROOM'))
# ============================================================================ PLUGG / PLUGGNB
P('PLUGG / PLUGGNB', 'Summrs', 'Dreamy Plugg', 'Aguda, suave y envuelta', 'VCA, EQ brillante, chorus, hall grande y doble de cuatro voces bajo.',
  ch(pre('A', 120, 1.2, 0, 2), vca(-23, 3.5, 4, 150), eq(hf=3.5, hff=12000, hmf=2, hmff=4000, lmf=-3, lmff=300, lf=-3, lff=160), dess(-26, 7), chor(3, 14), hall(3.8, 14, 40, 8), dbl(20, 10, 20, '4'), lim()),
  FX(key='C#', rtype='HALL'))
P('PLUGG / PLUGGNB', 'Autumn!', 'Glow', 'Brillante, pegadiza y aerea', 'Optico rapido, excitador limpio, aire, ping pong y plate.',
  ch(clean(130), opto(52, 'FAST'), exc(2, 5000, 'CLEAN', 3, 55), air(5, 13000, 2), dess(-26, 8), ping('1/8D', 30, 12), plate(2.3, 13), lim(1.2)),
  FX(key='G#', rtype='PLATE'))
P('PLUGG / PLUGGNB', 'SoFaygo', 'Bounce', 'Melodica, liviana y rebotada', 'Preamp brillante, nivelador, cinta rapida, delay de cinta y ancho.',
  ch(pre('C', 120, 1.2), lev(-17, 6), tape(1.5, '30', 3, 3, 1), eq(hf=3, lmf=-2.5, lmff=300), dess(-26, 7), tdly('1/8D', 28, 11, 4500), wide(130, 160), lim()),
  FX(key='A', ron=1, rsize=50, rmix=12, rtype='PLATE'))
P('PLUGG / PLUGGNB', 'KanKan', 'Plugg Rage', 'Oscura, repetitiva y con textura', 'Valvula, bitcrusher muy bajo en paralelo, filtros, control de picos y delay de cinta oscuro.',
  ch(tube(140, 1.2, 5, 3), m(BIT, BITS=11, RATE=24000, TONE=10000, MIX=12), filt(150, 13000), peak(-13, 8), dess(-26, 7), tdly('1/4', 38, 13, 2400), lim(1.0)),
  FX(key='D#', rtype='ROOM'))
P('PLUGG / PLUGGNB', 'Izaya Tiji', 'Pluggnb Silk', 'Suave, sedosa y cercana', 'Valvula, optico lento, enhancer, armonia suave y hall.',
  ch(tube(110, 1.2, 4, 4, 2), opto(48, 'SLOW'), enh(5, 4, 5, 6, 5), harmz('+3RD', '-OCT', 12), dess(-27, 7), hall(3.2, 13, 45, 7), lim()),
  FX(key='F', rtype='HALL'))
# ============================================================================ JERK
P('JERK', 'Xaviersobased', 'Based Jerk', 'Aguda, rapida y con brillo', 'Preamp brillante, formantes apenas arriba, control de picos firme, aire y slap.',
  ch(pre('C', 150, 1.2), form(2, 30), peak(-12, 10), air(4.5, 11000, 2), dess(-25, 8), slap(70, 10, 12), lim(1.5)),
  FX(rtype='ROOM'))
P('JERK', 'Osamason', 'Blown Out', 'Densa, cargada y al limite', 'FET en modo todos los botones con poca entrada, clipper suave muy leve y limitador: densa pero sin romper.',
  ch(pre('C', 150, 1.2), fet(10, 'ALL', 6, 6, 2), m(SCLIP, DRIVE=2, CEILING=-1, SHAPE=6, MIX=25), eq(hf=3, lmf=-3, lmff=320, lf=-3, lff=150), dess(-24, 8), room(2, 0.4, 6), lim(1.8, 'LOUD')),
  FX(rtype='ROOM'))
P('JERK', 'Nettspend', 'Ethereal Jerk', 'Aerea, fina y lejana', 'Filtros, formantes suaves, VCA, chorus, hall grande y ancho extra.',
  ch(clean(160), filt(180, 16000), form(1.5, 25), vca(-24, 4, 3, 140), dess(-26, 7), chor(3, 16), hall(4.2, 16, 30, 9), wide(140, 200), lim()),
  FX(key='A#', rtype='HALL'))
# ============================================================================ HYPERPOP
P('HYPERPOP', 'Bladee', 'Drain Gang', 'Fragil, aguda y procesada', 'Afinacion cargada (apagada), formantes arriba, optico, chorus y hall enorme.',
  ch(clean(150), pitch('D', 'MINOR', 0), form(2, 40), opto(52), eq(hf=3, lmf=-3, lmff=320), dess(-26, 7), chor(4, 18), hall(4.6, 16, 20, 10), lim()),
  FX(rtype='SHIMMER'))
P('HYPERPOP', 'Ecco2k', 'Angelic', 'Angelical, suave y muy aerea', 'Valvula, VCA, mucho aire, armonias suaves, shimmer y doble de cuatro voces.',
  ch(tube(140, 1.2, 4, 2, 2.5), vca(-22, 3, 5, 200), air(6, 14000, 1, 7), harmz('+5TH', '+OCT', 12, 'MAJOR'), dess(-26, 8), shim(4.5, 12, 35), dbl(18, 12, 20, '4'), lim()),
  FX(key='E', rtype='SHIMMER'))
P('HYPERPOP', 'Charli XCX', 'Brat', 'Pop, brillante y comprimida', 'Preamp brillante, bus comp firme, excitador, de-esser y ping pong.',
  ch(pre('C', 120, 1.2, 0, 2), bus(-19, '4', '1', '.1'), exc(2.2, 4000, 'TAPE', 3, 55), eq(hf=2.5, lmf=-2.5, lmff=300), dess(-25, 9), ping('1/16', 22, 9), lim(1.6)),
  FX(key='C', rtype='PLATE'))
P('HYPERPOP', '100 gecs', 'Overload', 'Aguda, caotica y brillante', 'Formantes arriba, bitcrusher bajo en paralelo, flanger y limitador: caos controlado, sin romper la voz.',
  ch(pre('C', 160, 1.2), form(3, 45), m(BIT, BITS=10, RATE=20000, TONE=12000, MIX=15), vca(-24, 4, 2, 100), eq(hf=3, lmf=-3, lmff=300), dess(-24, 8), flan(4, 16), lim(1.8, 'LOUD')),
  FX(key='F', rtype='ROOM'))
P('HYPERPOP', 'glaive', 'Digicore', 'Emocional, aguda y procesada', 'Afinacion cargada (apagada), cinta leve, aire, ping pong y ancho.',
  ch(pre('C', 140, 1.2), pitch('G', 'MAJOR', 5), sat(1.3, 'TAPE', 30, 1), air(5, 12000, 2), dess(-25, 8), ping('1/8', 28, 11), wide(135, 180), lim(1.2)),
  FX(rtype='PLATE'))
P('HYPERPOP', 'ericdoa', 'Glitch Pop', 'Brillante, emotiva y moderna', 'Control de picos, EQ dinamico, excitador limpio, chorus y plate.',
  ch(clean(130), peak(-13, 8), deq(-4, 3200, -28), exc(2, 5500, 'CLEAN', 3, 55), dess(-26, 7), chor(2.5, 13), plate(2.4, 13), lim(1.2)),
  FX(key='B', rtype='PLATE'))
# ============================================================================ INDIE
P('INDIE', 'Steve Lacy', 'Bedroom Funk', 'Suave, cercana y vintage', 'Valvula, optico, cassette muy leve en paralelo, chorus y room.',
  ch(tube(90, 1.2, 4, 5), opto(45), lofi(1.2, 'TAPE', 18), chor(2.5, 14), room(4, 0.6, 11), lim(0.6, 'WARM')),
  FX(rtype='ROOM'))
P('INDIE', 'Mac DeMarco', 'Wobbly Tape', 'Relajada, chueca y de cinta', 'Consola, bus comp, cinta con mucho wow, chorus ancho y plate.',
  ch(cons('BRIT', 90, 1.2, 1.5), bus(-16, '4', '10', '.6'), tape(1.5, '7.5', 35, 20, -1), chor(4, 18), plate(1.8, 12), lim(0.6, 'WARM')),
  FX(rtype='SPRING'))
P('INDIE', 'Tame Impala', 'Psych Phaser', 'Lejana, psicodelica y doblada', 'VCA firme, flanger, delay de cinta, hall y doble voz.',
  ch(pre('N', 110, 1.2), vca(-26, 5, 8, 250), eq(hf=2, lmf=-3, lmff=350), dess(-27, 7), flan(4, 18), tdly('1/8D', 34, 13, 3000), hall(3.4, 14, 30, 8), dbl(30, 8, 25), lim()),
  FX(rtype='HALL'))
P('INDIE', 'Dominic Fike', 'Sunny Punk', 'Clara, ligera y espontanea', 'Preamp A, FET suave, presencia, slap y room.',
  ch(pre('A', 95, 1.2), fet(7, '4', 4, 6), pres(3, 3000, 3), dess(-27, 7), slap(115, 10), room(3, 0.5, 9), lim()),
  FX(rtype='ROOM'))
P('INDIE', 'Frank Ocean', 'Blonde', 'Intima, calida y aireada', 'Consola, optico lento, EQ vintage con aire de 16k, formantes casi sin tocar y plate largo.',
  ch(cons('BRIT', 80, 1.2, 1, 1), opto(42, 'SLOW'), form(0.5, 20), veq(1.5, 0, '60', 3, '16K', 8), dess(-28, 6), plate(2.8, 12, 45, 4), lim(0.6)),
  FX(key='F#', rtype='PLATE'))
P('INDIE', 'Joji', 'Melancholy', 'Triste, oscura y espaciosa', 'Transformador, optico, EQ oscuro, vinilo muy leve, delay y hall enorme.',
  ch(xfmr(2, 'NICKEL', 140), opto(48, 'SLOW'), eq(hf=0, hff=9000, hmf=1, hmff=2500, lmf=-2, lmff=400, lf=1, lff=120), lofi(1, 'VINYL', 15), tdly('1/4', 30, 10, 2500), hall(4.2, 15, 60, 9), lim(0.6)),
  FX(rtype='HALL'))
P('INDIE', 'Clairo', 'Soft Bedroom', 'Suave, susurrada y cercana', 'Nivelador, compresion suave, enhancer y room chico.',
  ch(clean(100), lev(-17, 7, 'SLOW'), vca(-21, 2.5, 10, 200, 'OFF', 10), enh(4, 5, 4, 5, 6), dess(-28, 6), room(3, 0.5, 10), lim(0.5)),
  FX(rtype='ROOM'))
P('INDIE', 'The 1975', 'Glossy Indie', 'Brillante, pop y comprimida', 'Bus comp, excitador de cinta, chorus y plate con delay.',
  ch(pre('A', 110, 1.2, 0, 1.5), bus(-16, '4', '3', 'AUTO'), exc(2, 5000, 'TAPE', 3, 50), dess(-27, 7), chor(2, 12), plate(2.2, 12), lim()),
  FX(don=1, dtime='1/8D', dfb=24, dmix=8, rtype='PLATE'))
P('INDIE', 'Rex Orange County', 'Sweet Warm', 'Calida, dulce y natural', 'Valvula, optico rapido, EQ vintage con aire y room.',
  ch(tube(85, 1.2, 4, 5, 1), opto(42, 'FAST'), veq(1.5, 0, '100', 3, '10K', 6), room(4, 0.7, 11), dess(-28, 6), lim(0.6)),
  FX(rtype='ROOM'))
P('INDIE', 'Omar Apollo', 'Velvet', 'Sedosa, aguda y sensual', 'Consola moderna, VCA suave, aire, armonia suave y hall.',
  ch(cons('MODERN', 100, 1.2, 2), vca(-21, 3, 6, 180, 'OFF', 8), air(4.5, 12000, 1, 5), harmz('+3RD', 'OFF', 12, 'MAJOR'), dess(-27, 7), hall(3.0, 13, 35, 7), lim()),
  FX(key='A', rtype='HALL'))
# ============================================================================ POP
P('POP', 'The Weeknd', 'After Hours', 'Brillante, falsete y espaciosa', 'Pop de los 80: control de picos, optico, excitador limpio, delay de cinta a la negra y hall grande.',
  ch(pre('A', 110, 1.2, 0, 2), peak(-14, 6), opto(45), exc(1.8, 6000, 'CLEAN', 4, 55), dess(-27, 8, 7000), mb(-22, 2.5, 1.0), tdly('1/4', 30, 12, 5000), hall(3.0, 14, 40, 8), lim(1.2)),
  FX(key='F', rtype='HALL'))
P('POP', 'Justin Bieber', 'Clean Pop', 'Limpia, pareja y brillante', 'Pop moderno: EQ dinamico, nivelador, VCA, aire y plate.',
  ch(clean(100), deq(-5, 3000, -28), lev(-17, 6), vca(-22, 4, 4, 120), air(5, 12000, 1, 5), dess(-27, 7), mb(-22, 2.5, 0.8), plate(1.8, 11), lim(1.4)),
  FX(key='E', rtype='PLATE'))
P('POP', 'Ariana Grande', 'Airy Stack', 'Aguda, aerea y apilada', 'Valvula, optico, mucho aire, doble de cuatro voces y hall.',
  ch(tube(130, 1.2, 4, 2, 3), opto(48), air(6, 13000, 1, 7), dess(-26, 9, 7500), dbl(25, 8, 14, '4'), hall(2.8, 13, 35, 7), lim(1.2)),
  FX(key='A', rtype='HALL'))
P('POP', 'Billie Eilish', 'Whisper', 'Susurrada, intima y cercana', 'Susurro al frente: preamp limpio, optico lento, graves con cuerpo, aire medido y room chico.',
  ch(clean(70), opto(52, 'SLOW'), eq(hf=2, hff=10000, hmf=-1, hmff=3500, lmf=1, lmff=250, lf=1.5, lff=100), dess(-30, 8, 6000), room(2, 0.4, 9), lim(1.0)),
  FX(rtype='ROOM'))
P('POP', 'Sabrina Carpenter', 'Espresso', 'Dulce, brillante y juguetona', 'Consola moderna, bus comp, excitador limpio, chorus suave y plate.',
  ch(cons('MODERN', 110, 1.2, 3), bus(-16, '4', '3', 'AUTO'), exc(1.8, 5000, 'CLEAN', 3, 55), dess(-27, 8), chor(1.5, 10), plate(1.6, 11), lim(1.2)),
  FX(key='C', rtype='PLATE'))
P('POP', 'Dua Lipa', 'Disco Pop', 'Grave para el pop, firme y bailable', 'Preamp N, FET, presencia, ping pong a la corchea con punto y plate.',
  ch(pre('N', 95, 1.2, 1), fet(8, '4', 4, 6), pres(3, 3200, 3), dess(-27, 7), mb(-22, 2.5, 0.8), ping('1/8D', 26, 9), plate(1.8, 11), lim(1.3)),
  FX(key='B', rtype='PLATE'))
P('POP', 'Bruno Mars', 'Retro Soul', 'Potente, retro y con brillo', 'Valvula, FET, EQ vintage, cinta rapida, slap y plate.',
  ch(tube(90, 1.2, 4, 4, 1.5), fet(9, '8', 4, 6), veq(1.5, 0, '100', 3.5, '8K', 5), tape(1.5, '30', 2, 2), slap(110, 9), plate(1.5, 9), lim(1.2)),
  FX(rtype='CHAMBER'))
P('POP', 'Harry Styles', 'Vintage Rock', 'Calida, rockera y vintage', 'Consola, optico, valvula leve, chorus suave y room grande.',
  ch(cons('BRIT', 90, 1.2, 2, 1), opto(45), tsat(1.2, 30), dess(-27, 7), chor(1.5, 9), room(6, 1.0, 12), lim()),
  FX(rtype='CHAMBER'))
P('POP', 'Post Malone', 'Rockstar Croon', 'Ronca, melodica y comprimida', 'Transformador, VCA, cinta leve, delay de cinta y hall.',
  ch(xfmr(2, 'STEEL', 130), vca(-23, 4, 4, 140), tape(1.5, '15', 4, 4), eq(hf=2.5, lmf=-2, lmff=320), dess(-27, 7), tdly('1/4', 30, 11, 3200), hall(2.6, 12, 30, 7), lim(1.2)),
  FX(key='D', rtype='HALL'))
P('POP', 'SZA', 'Neo Soul', 'Suave, flexible y con aire', 'Valvula, optico lento, enhancer, armonias suaves y plate largo.',
  ch(tube(100, 1.2, 4, 4, 2), opto(45, 'SLOW'), enh(5, 4, 5, 6, 5), harmz('-3RD', '+5TH', 12), dess(-27, 7), plate(2.6, 13, 35), lim()),
  FX(key='G#', rtype='PLATE'))
