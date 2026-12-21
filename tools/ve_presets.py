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

def m(t, **kw): return (t, { k.replace('_', ' ') if not k.endswith('_') else k: v for k, v in kw.items() })

# ============================================================================ TRAP
P('TRAP', 'Future', 'Dark Atmos', 'Oscura, nasal, con autotune marcado',
  'Voz oscura y envuelta: compresion optica lenta, cinta, eses controladas y un slap corto que la deja flotando.',
  ch(m(PRE_, GAIN=2, TYPE='N', HPF=90, DRIVE=3),
     m(EQ, HF=-1.5, HF_FREQ=11000, HMF=2, HMF_FREQ=2600, LMF=-2.5, LMF_FREQ=420, LF=-1, LF_FREQ=120),
     m(OPTO, PEAK_RED=55, GAIN=2, EMPHASIS=4),
     m(TAPE, AMOUNT=5, SPEED='7.5', WOW=8, FLUTTER=6, TONE=-1.5),
     m(DESS, THRESH=-28, RANGE=8, FREQ=6200),
     m(SLAP, TIME=95, FEEDBACK=8, TONE=3500, WIDTH=40, MIX=14),
     m(LEV, TARGET=-17, RANGE=5, SPEED='MED')),
  fx=dict(pon=1, pamt=85, key='A', scale='MINOR', ron=1, rsize=55, rmix=14, width=110))
P('TRAP', 'Travis Scott', 'Psychedelic', 'Psicodelica, saturada y ancha',
  'Valvula, compresion FET, formante apenas abajo, delay de cinta y plate grande con doblado estereo.',
  ch(m(PRE_, GAIN=3, TYPE='N', HPF=80, DRIVE=4),
     m(TSAT, DRIVE=5, BIAS=6, TONE=0.5, MIX=80),
     m(EQ, HF=2, HF_FREQ=10000, HMF=2.5, HMF_FREQ=3200, LMF=-3, LMF_FREQ=350, LF=-1),
     m(FET, INPUT=20, RATIO='8', ATTACK=4, RELEASE=6, OUTPUT=0),
     m(FORM, SHIFT=-1, MIX=100),
     m(TDLY, SYNC='1/4', FEEDBACK=38, WOW=4, SAT=5, TONE=2800, MIX=16),
     m(PLATE, DECAY=2.6, MIX=18, PREDELAY=35, DAMP=4, LOW_CUT=250),
     m(DBL, AMOUNT=45, DETUNE=12, DELAY=20, WIDTH=100, VOICES='2')),
  fx=dict(pon=1, pamt=80, key='C', scale='MINOR', width=125))
P('TRAP', 'Playboi Carti', 'Opium', 'Aguda, rota y distorsionada',
  'Preamp brillante, clipper duro, bitcrusher sutil, mucho aire y un ping pong corto. La voz al frente y sucia.',
  ch(m(PRE_, GAIN=4, TYPE='C', HPF=140, DRIVE=6, AIR=2),
     m(PEAK, THRESH=-14, RATIO=12, RELEASE=40),
     m(HCLIP, DRIVE=7, CEILING=-2, MIX=70),
     m(EQ, HF=4, HF_FREQ=9000, HMF=3, HMF_FREQ=4200, LMF=-4, LMF_FREQ=300, LF=-4, LF_FREQ=160),
     m(BIT, BITS=10, RATE=26000, TONE=14000, MIX=18),
     m(AIR, AIR=6, FREQ=11000, SHINE=5),
     m(PING, SYNC='1/16', FEEDBACK=25, TONE=7000, MIX=10)),
  fx=dict(pon=1, pamt=95, key='F#', scale='MINOR', form=1, width=120))
P('TRAP', 'Don Toliver', 'Melodic', 'Melodica, suave y espaciosa',
  'Consola calida, EQ dinamico en las durezas, nivelador, chorus leve y hall largo para las melodias.',
  ch(m(CONS, GAIN=2, CONSOLE='BRIT', DRIVE=2, HPF=85, PRESENCE=2),
     m(DEQ, RANGE=-5, FREQ=3400, THRESH=-30, Q=2.5),
     m(LEV, TARGET=-17, RANGE=7, SPEED='SLOW'),
     m(VCA, THRESH=-20, RATIO=3, ATTACK=8, RELEASE=180, KNEE=8),
     m(ENH, AMOUNT=5, BODY=5, CLARITY=4, AIR=5, SMOOTH=4),
     m(CHOR, DEPTH=2, RATE=0.4, DELAY=10, MIX=15),
     m(HALL, DECAY=3.2, MIX=16, PREDELAY=45, DAMP=5, SIZE=7)),
  fx=dict(pon=1, pamt=70, key='D', scale='MINOR', don=1, dtime='1/4', dfb=30, dmix=10, width=115))
P('TRAP', 'Young Thug', 'Experimental', 'Elastica, nasal y cambiante',
  'Formante arriba, armonizador sutil, saturacion FET y flanger lento: una voz que se estira.',
  ch(m(PRE_, GAIN=3, TYPE='C', HPF=110, DRIVE=4),
     m(FORM, SHIFT=2, MIX=60),
     m(SAT, DRIVE=5, TYPE='FET', MIX=75, TONE=1),
     m(VCA, THRESH=-22, RATIO=5, ATTACK=2, RELEASE=120),
     m(HARM, VOICE_1='+3RD', VOICE_2='OFF', LEVEL=20, WIDTH=80, SCALE='MINOR'),
     m(FLAN, DEPTH=3, RATE=0.15, FEEDBACK=30, MIX=18),
     m(PLATE, DECAY=1.4, MIX=14, PREDELAY=15)),
  fx=dict(pon=1, pamt=75, key='G', scale='MINOR', width=120))
P('TRAP', 'Lil Baby', 'Atlanta', 'Directa, seca y al frente',
  'Cadena seca de Atlanta: compresion fuerte, presencia, de-esser y apenas una sala chica.',
  ch(m(CLEAN, GAIN=2, HPF=100),
     m(EQ, HF=2, HF_FREQ=12000, HMF=3, HMF_FREQ=3600, LMF=-3, LMF_FREQ=380, LF=-2, LF_FREQ=140),
     m(VCA, THRESH=-22, RATIO=6, ATTACK=3, RELEASE=90, AUTO='AUTO', KNEE=4),
     m(PRES, PRESENCE=5, FOCUS=6, FREQ=3400, MUD_CUT=4),
     m(DESS, THRESH=-26, RANGE=9, FREQ=6800),
     m(ROOM, SIZE=2, DECAY=0.35, MIX=8, WIDTH=60),
     m(PCTL, THRESH=-5, SPEED=7)),
  fx=dict(pon=1, pamt=60, key='C', scale='MINOR', width=100))
P('TRAP', 'Gunna', 'Wunna', 'Relajada, suave y brillante',
  'Opto suave seguido de bus comp, aire generoso y delay de cinta al cuarto con pitch lento.',
  ch(m(TUBEP, GAIN=2, DRIVE=3, BIAS=5, HPF=90, WARMTH=4, AIR=1.5),
     m(OPTO, PEAK_RED=45, GAIN=1, SPEED='SLOW'),
     m(BUS, THRESH=-14, RATIO='2', ATTACK='10', RELEASE='AUTO', MAKEUP=2),
     m(AIR, AIR=5, FREQ=12000, SHINE=3, SMOOTH=5),
     m(DESS, THRESH=-30, RANGE=7, FREQ=7200, MODE='WIDE'),
     m(TDLY, SYNC='1/4D', FEEDBACK=30, WOW=2, SAT=3, TONE=3500, MIX=12)),
  fx=dict(pon=1, pamt=55, key='E', scale='MINOR', ron=1, rsize=45, rmix=12, width=115))
P('TRAP', '21 Savage', 'Monotone', 'Grave, monotona y seca',
  'Hierro en los graves, compresion FET lenta, nada de brillo extra y un room chico casi imperceptible.',
  ch(m(XFMR, COLOR=6, CORE='IRON', FOCUS=110, GAIN=1),
     m(EQ, HF=-1, HF_FREQ=10000, HMF=1.5, HMF_FREQ=2500, LMF=-1.5, LMF_FREQ=500, LF=1.5, LF_FREQ=110),
     m(FET, INPUT=16, RATIO='4', ATTACK=3, RELEASE=4),
     m(DESS, THRESH=-30, RANGE=6, FREQ=5800),
     m(LEV, TARGET=-18, RANGE=4, SPEED='FAST'),
     m(ROOM, SIZE=1.5, DECAY=0.3, MIX=6)),
  fx=dict(pon=0, width=100))
P('TRAP', 'Lil Uzi Vert', 'Eternal', 'Aguda, energica y brillante',
  'Preamp brillante, exciter, clipper suave y ping pong rapido: todo hacia arriba y hacia los costados.',
  ch(m(PRE_, GAIN=3, TYPE='C', HPF=130, DRIVE=4, AIR=3),
     m(FILT, HPF=140, LPF=19000, HP_SLOPE='24'),
     m(VCA, THRESH=-24, RATIO=5, ATTACK=1.5, RELEASE=80, AUTO='AUTO'),
     m(EXC, AMOUNT=5, FREQ=5000, MODE='TAPE', AIR=5),
     m(SCLIP, DRIVE=5, CEILING=-1.5, SHAPE=6),
     m(PING, SYNC='1/8', FEEDBACK=35, TONE=8000, MIX=14),
     m(WIDE, WIDTH=140, MONO_BASS=150)),
  fx=dict(pon=1, pamt=90, key='B', scale='MINOR', ron=1, rsize=35, rmix=10, width=130))
P('TRAP', 'Kodak Black', 'Florida', 'Ronca, cruda y con aire de calle',
  'Cadena cruda: gate, preamp de consola, tubo, compresion de picos y un slap.',
  ch(m(GATE, THRESH=-55, RANGE=12, RATIO=2.5, RELEASE=180),
     m(CONS, GAIN=3, CONSOLE='AMER', DRIVE=4, HPF=95, PRESENCE=3),
     m(TSAT, DRIVE=4, BIAS=4, TONE=0.5, MIX=70),
     m(PEAK, THRESH=-12, RATIO=10, RELEASE=50),
     m(SEQ, DEPTH_1=4, FREQ_1=320, Q_1=3, DEPTH_2=3, FREQ_2=2900, Q_2=6),
     m(SLAP, TIME=120, FEEDBACK=12, TONE=3000, MIX=15)),
  fx=dict(pon=1, pamt=50, key='C', scale='MINOR'))
# ============================================================================ BOOM BAP
P('BOOM BAP', 'J. Cole', 'Storyteller', 'Calida, clara y natural',
  'Consola britanica, opto, vintage EQ con graves y aire suaves, plate corto. Natural y adelante.',
  ch(m(CONS, GAIN=2, CONSOLE='BRIT', DRIVE=3, HPF=75, PRESENCE=2, LOW=1),
     m(OPTO, PEAK_RED=40, GAIN=1),
     m(VEQ, LOW_BOOST=3, LOW_ATTEN=2, LOW_FREQ='100', HIGH_BOOST=3, HIGH_FREQ='10K', BANDWIDTH=6),
     m(DESS, THRESH=-28, RANGE=6, FREQ=6500),
     m(PLATE, DECAY=1.2, MIX=10, PREDELAY=25, DAMP=5)),
  fx=dict(width=100))
P('BOOM BAP', 'Kendrick Lamar', 'Versatile', 'Precisa, dinamica y con caracter',
  'Compresion en serie (FET y opto), EQ quirurgico, presencia y delay ping pong corto para las dobles.',
  ch(m(PRE_, GAIN=2, TYPE='A', HPF=90, DRIVE=2),
     m(SEQ, DEPTH_1=3, FREQ_1=280, Q_1=2.5, DEPTH_2=4, FREQ_2=3100, Q_2=8, HPF=70),
     m(FET, INPUT=14, RATIO='4', ATTACK=5, RELEASE=6),
     m(OPTO, PEAK_RED=35, GAIN=1),
     m(PRES, PRESENCE=4, FOCUS=5, FREQ=3000, MUD_CUT=3),
     m(PING, SYNC='1/8', FEEDBACK=20, TONE=5000, MIX=8)),
  fx=dict(width=105))
P('BOOM BAP', 'Westside Gunn', 'Grimy Rap', 'Sucia, nasal y con mucho medio',
  'Preamp vintage, EQ al medio, FET, saturacion analogica, color de cinta y una sala corta.',
  ch(m(CONS, GAIN=3, CONSOLE='AMER', DRIVE=5, HPF=120, PRESENCE=4),
     m(EQ, HF=-3, HF_FREQ=9000, HMF=4, HMF_FREQ=1800, LMF=2, LMF_FREQ=700, LF=-4, LF_FREQ=180),
     m(FET, INPUT=22, RATIO='12', ATTACK=4, RELEASE=5),
     m(SAT, DRIVE=6, TYPE='FET', MIX=70, TONE=-1),
     m(TAPE, AMOUNT=6, SPEED='7.5', WOW=12, FLUTTER=10, TONE=-2),
     m(ROOM, SIZE=2.5, DECAY=0.45, MIX=12, WIDTH=50)),
  fx=dict(width=90))
P('BOOM BAP', 'Freddie Gibbs', 'Gangsta Grit', 'Grave, firme y articulada',
  'Valvula, bus comp, transformador en los graves y slap delay de los 90.',
  ch(m(TUBEP, GAIN=2, DRIVE=4, BIAS=5, HPF=80, WARMTH=5),
     m(BUS, THRESH=-16, RATIO='4', ATTACK='3', RELEASE='.3', MAKEUP=2),
     m(ISAT, DRIVE=4, FOCUS=120, IRON=5, MIX=70),
     m(EQ, HF=1, HF_FREQ=12000, HMF=2, HMF_FREQ=2200, LMF=-2, LMF_FREQ=450, LF=1, LF_FREQ=90),
     m(DESS, THRESH=-27, RANGE=7, FREQ=6000),
     m(SLAP, TIME=135, FEEDBACK=10, TONE=3200, MIX=12)),
  fx=dict(width=100))
P('BOOM BAP', 'MF DOOM', 'Villain Tape', 'Opaca, lo-fi y de cinta',
  'Lo-fi de radio, cinta lenta, compresion de bus y un pasa bajos que oscurece todo.',
  ch(m(PRE_, GAIN=2, TYPE='N', HPF=110, DRIVE=5),
     m(LOFI, AMOUNT=4, MODE='RADIO', NOISE=2, WOBBLE=2, MIX=55),
     m(BUS, THRESH=-18, RATIO='4', ATTACK='10', RELEASE='.6', MAKEUP=3),
     m(TAPE, AMOUNT=6, SPEED='7.5', WOW=20, FLUTTER=15, TONE=-2.5),
     m(FILT, HPF=120, LPF=9000, LP_SLOPE='12'),
     m(ROOM, SIZE=3, DECAY=0.5, MIX=10)),
  fx=dict(width=80))
P('BOOM BAP', 'Nas', 'Illmatic', 'Clara, seca y clasica',
  'Cadena clasica de los 90: consola, compresion VCA rapida, EQ vintage y plate apenas audible.',
  ch(m(CONS, GAIN=2, CONSOLE='AMER', DRIVE=3, HPF=85, PRESENCE=3),
     m(VCA, THRESH=-20, RATIO=4, ATTACK=4, RELEASE=120, KNEE=5),
     m(VEQ, LOW_BOOST=2, LOW_FREQ='100', HIGH_BOOST=2, HIGH_FREQ='8K', BANDWIDTH=4, HIGH_ATTEN=1, ATTEN_SEL='20K'),
     m(DESS, THRESH=-28, RANGE=6),
     m(PLATE, DECAY=1.0, MIX=7, PREDELAY=10, DAMP=6)),
  fx=dict(width=95))
P('BOOM BAP', 'Joey Bada$$', 'Golden Era', 'Calida, rimada y con punch',
  'Tubo, opto, exciter suave y delay de cinta a la corchea.',
  ch(m(TUBEP, GAIN=3, DRIVE=4, HPF=85, WARMTH=4, AIR=1),
     m(OPTO, PEAK_RED=50, GAIN=2, SPEED='FAST'),
     m(EXC, AMOUNT=3, FREQ=3500, MODE='TUBE', AIR=2),
     m(DESS, THRESH=-27, RANGE=7, FREQ=6400),
     m(TDLY, SYNC='1/8', FEEDBACK=22, WOW=3, SAT=4, TONE=2600, MIX=10)),
  fx=dict(width=100))
P('BOOM BAP', 'Tyler, The Creator', 'Eccentric', 'Grave, expresiva y teatral',
  'Formante grave, saturacion de cinta, chorus y room ancho. Mucho caracter.',
  ch(m(PRE_, GAIN=3, TYPE='N', HPF=70, DRIVE=4, LOW=1.5),
     m(FORM, SHIFT=-2, MIX=50),
     m(VCA, THRESH=-22, RATIO=4, ATTACK=5, RELEASE=160),
     m(SAT, DRIVE=5, TYPE='TAPE', MIX=80, TONE=-0.5),
     m(CHOR, DEPTH=3, RATE=0.3, DELAY=12, MIX=14),
     m(ROOM, SIZE=6, DECAY=0.9, MIX=14, WIDTH=100)),
  fx=dict(width=120))
P('BOOM BAP', 'A$AP Rocky', 'Harlem Haze', 'Fluida, brumosa y estilizada',
  'Preamp suave, nivelador, presencia, flanger lento y hall: estilo nublado.',
  ch(m(PRE_, GAIN=2, TYPE='A', HPF=90, DRIVE=3),
     m(LEV, TARGET=-17, RANGE=6, SPEED='SLOW'),
     m(VCA, THRESH=-21, RATIO=4, ATTACK=6, RELEASE=200, AUTO='AUTO'),
     m(PRES, PRESENCE=4, FOCUS=4, FREQ=2800, MUD_CUT=4),
     m(FLAN, DEPTH=2, RATE=0.08, FEEDBACK=20, MANUAL=3, MIX=12),
     m(HALL, DECAY=2.8, MIX=12, PREDELAY=40, SIZE=6)),
  fx=dict(pon=1, pamt=40, key='D', scale='MINOR', width=120))
P('BOOM BAP', 'Earl Sweatshirt', 'Lo-Fi Drift', 'Baja, densa y apagada',
  'Muy oscura: transformador, EQ dinamico, lo-fi de cassette y un leveler lento.',
  ch(m(XFMR, COLOR=5, CORE='NICKEL', FOCUS=150),
     m(DEQ, RANGE=-6, FREQ=2500, THRESH=-32, Q=1.5),
     m(LOFI, AMOUNT=3, MODE='TAPE', NOISE=3, WOBBLE=3, TONE=-2, MIX=45),
     m(LEV, TARGET=-19, RANGE=5, SPEED='SLOW'),
     m(FILT, HPF=90, LPF=11000, LP_SLOPE='6'),
     m(PLATE, DECAY=0.9, MIX=8, DAMP=8)),
  fx=dict(width=85))
# ============================================================================ REGGAETON
P('REGGAETON', 'Bad Bunny', 'Conejo', 'Grave, nasal y con autotune presente',
  'Autotune rapido, compresion VCA, saturacion de cinta, delay ping pong y plate: el sonido urbano latino.',
  ch(m(PRE_, GAIN=2, TYPE='N', HPF=100, DRIVE=3),
     m(PITCH, SPEED=10, KEY='C', SCALE='MINOR', AMOUNT=100, HUMANIZE=10),
     m(VCA, THRESH=-22, RATIO=5, ATTACK=3, RELEASE=110, AUTO='AUTO'),
     m(EQ, HF=2.5, HF_FREQ=11000, HMF=2, HMF_FREQ=3000, LMF=-3, LMF_FREQ=330, LF=-1),
     m(TAPE, AMOUNT=3, SPEED='15', WOW=5, FLUTTER=5),
     m(DESS, THRESH=-26, RANGE=8),
     m(PING, SYNC='1/8D', FEEDBACK=30, TONE=6000, MIX=10),
     m(PLATE, DECAY=1.8, MIX=12, PREDELAY=30)),
  fx=dict(width=115))
P('REGGAETON', 'Feid', 'Ferxxo Verde', 'Suave, cercana y melodica',
  'Opto suave, aire, doblador y hall con pitch moderado.',
  ch(m(CLEAN, GAIN=2, HPF=95),
     m(OPTO, PEAK_RED=45, GAIN=1, SPEED='SLOW'),
     m(EQ, HF=3, HF_FREQ=12000, HMF=1.5, HMF_FREQ=3500, LMF=-2, LMF_FREQ=300, LF=-2, LF_FREQ=150),
     m(AIR, AIR=5, FREQ=11000, SHINE=2, SMOOTH=5),
     m(DBL, AMOUNT=35, DETUNE=8, DELAY=16, WIDTH=90),
     m(HALL, DECAY=2.4, MIX=13, PREDELAY=35, SIZE=6)),
  fx=dict(pon=1, pamt=65, key='A', scale='MINOR', width=115))
P('REGGAETON', 'Rauw Alejandro', 'R&B Latino', 'Aguda, limpia y con brillo',
  'Cadena pop latina: preamp claro, EQ dinamico, bus comp, exciter, chorus y plate.',
  ch(m(PRE_, GAIN=2, TYPE='C', HPF=110, DRIVE=2, AIR=1.5),
     m(DEQ, RANGE=-4, FREQ=2800, THRESH=-28, Q=2),
     m(BUS, THRESH=-15, RATIO='4', ATTACK='3', RELEASE='AUTO', MAKEUP=2),
     m(EXC, AMOUNT=3, FREQ=6000, MODE='CLEAN', AIR=4),
     m(DESS, THRESH=-27, RANGE=8, FREQ=7000),
     m(CHOR, DEPTH=2, RATE=0.5, MIX=12),
     m(PLATE, DECAY=2.0, MIX=14, PREDELAY=25)),
  fx=dict(pon=1, pamt=60, key='F', scale='MINOR', width=120))
P('REGGAETON', 'J Balvin', 'Colores', 'Limpia, alegre y redonda',
  'Transparente y redonda: preamp limpio, leveler, compresion suave, presencia y slap.',
  ch(m(CLEAN, GAIN=2, HPF=90, LPF=20000),
     m(LEV, TARGET=-17, RANGE=6),
     m(VCA, THRESH=-19, RATIO=3, ATTACK=6, RELEASE=150, KNEE=8),
     m(PRES, PRESENCE=4, FOCUS=5, FREQ=3300, MUD_CUT=3),
     m(DESS, THRESH=-28, RANGE=6),
     m(SLAP, TIME=90, FEEDBACK=10, TONE=5000, WIDTH=50, MIX=10),
     m(PLATE, DECAY=1.3, MIX=10)),
  fx=dict(pon=1, pamt=50, key='G', scale='MAJOR', width=110))
P('REGGAETON', 'Myke Towers', 'Young Kingz', 'Rapeada, grave y firme',
  'Rap latino: tubo, FET, EQ quirurgico, de-esser y delay de cinta suave.',
  ch(m(TUBEP, GAIN=2, DRIVE=3, HPF=90, WARMTH=4),
     m(FET, INPUT=16, RATIO='4', ATTACK=4, RELEASE=5),
     m(SEQ, DEPTH_1=3, FREQ_1=350, Q_1=3, DEPTH_2=2, FREQ_2=4200, Q_2=7),
     m(DESS, THRESH=-27, RANGE=7, FREQ=6200),
     m(TDLY, SYNC='1/4', FEEDBACK=25, WOW=2, SAT=3, TONE=3000, MIX=9)),
  fx=dict(pon=1, pamt=45, key='C', scale='MINOR', width=105))
P('REGGAETON', 'Mora', 'Paraiso', 'Atmosferica, suave y aerea',
  'Mucho espacio: opto, aire, formante sutil, hall largo y doblado amplio.',
  ch(m(PRE_, GAIN=2, TYPE='A', HPF=100, DRIVE=2, AIR=2),
     m(OPTO, PEAK_RED=50, GAIN=1, EMPHASIS=5),
     m(AIR, AIR=6, FREQ=12000, SHINE=3, SMOOTH=5),
     m(FORM, SHIFT=1, MIX=40),
     m(HALL, DECAY=3.6, MIX=18, PREDELAY=50, SIZE=8, DAMP=4),
     m(DBL, AMOUNT=40, DETUNE=10, DELAY=22, WIDTH=100, VOICES='4')),
  fx=dict(pon=1, pamt=70, key='E', scale='MINOR', width=125))
P('REGGAETON', 'Anuel AA', 'Real Hasta', 'Grave, cavernosa y con autotune duro',
  'Autotune rapido, formante abajo, hierro en los graves, compresion fuerte y hall oscuro.',
  ch(m(XFMR, COLOR=5, CORE='IRON', FOCUS=100, GAIN=1),
     m(PITCH, SPEED=0, KEY='C', SCALE='MINOR', AMOUNT=100, HUMANIZE=0),
     m(FORM, SHIFT=-2, MIX=70),
     m(VCA, THRESH=-24, RATIO=6, ATTACK=2, RELEASE=100, AUTO='AUTO'),
     m(EQ, HF=1, HF_FREQ=10000, HMF=2, HMF_FREQ=2600, LMF=-2, LMF_FREQ=380, LF=1.5, LF_FREQ=100),
     m(HALL, DECAY=3.0, MIX=14, PREDELAY=30, DAMP=7)),
  fx=dict(width=110))
P('REGGAETON', 'Dei V', 'Trap Latino', 'Seca, directa y brillante',
  'Trap latino moderno: preamp brillante, peak comp, clipper suave, aire y ping pong.',
  ch(m(PRE_, GAIN=3, TYPE='C', HPF=120, DRIVE=4),
     m(PEAK, THRESH=-12, RATIO=8, RELEASE=50),
     m(EQ, HF=3, HF_FREQ=10000, HMF=2.5, HMF_FREQ=3800, LMF=-3, LMF_FREQ=320, LF=-3, LF_FREQ=150),
     m(SCLIP, DRIVE=4, CEILING=-1.5),
     m(AIR, AIR=5, FREQ=10000, SHINE=4),
     m(PING, SYNC='1/8', FEEDBACK=28, TONE=7000, MIX=9)),
  fx=dict(pon=1, pamt=85, key='D', scale='MINOR', width=115))
P('REGGAETON', 'Quevedo', 'Columbia', 'Grave, calida y relajada',
  'Grave y redonda: consola, opto lento, vintage EQ de graves y plate con delay a la negra.',
  ch(m(CONS, GAIN=2, CONSOLE='BRIT', DRIVE=3, HPF=70, LOW=2),
     m(OPTO, PEAK_RED=48, GAIN=2, SPEED='SLOW'),
     m(VEQ, LOW_BOOST=4, LOW_ATTEN=3, LOW_FREQ='60', HIGH_BOOST=2, HIGH_FREQ='12K', BANDWIDTH=7),
     m(ISAT, DRIVE=3, FOCUS=90, IRON=4, MIX=60),
     m(DESS, THRESH=-28, RANGE=6),
     m(PLATE, DECAY=1.7, MIX=12, PREDELAY=30, DAMP=5)),
  fx=dict(pon=1, pamt=55, key='A', scale='MINOR', don=1, dtime='1/4', dfb=28, dmix=8, width=110))
P('REGGAETON', 'Duki', 'Rockstar', 'Rapida, aguda y con energia',
  'Trap argentino: preamp C, FET, saturacion, exciter y ping pong rapido con autotune marcado.',
  ch(m(PRE_, GAIN=3, TYPE='C', HPF=120, DRIVE=5),
     m(FET, INPUT=20, RATIO='8', ATTACK=5, RELEASE=6),
     m(SAT, DRIVE=4, TYPE='TUBE', MIX=70),
     m(EXC, AMOUNT=4, FREQ=4500, MODE='TUBE', AIR=4),
     m(DESS, THRESH=-25, RANGE=9),
     m(PING, SYNC='1/16', FEEDBACK=30, TONE=7000, MIX=12),
     m(ROOM, SIZE=3, DECAY=0.5, MIX=8)),
  fx=dict(pon=1, pamt=85, key='B', scale='MINOR', width=120))
# ============================================================================ DRILL
P('DRILL', 'Central Cee', 'London Flow', 'Rapida, clara y seca',
  'Drill de Londres: preamp limpio, compresion VCA rapida, presencia y sala corta.',
  ch(m(CLEAN, GAIN=2, HPF=110),
     m(VCA, THRESH=-23, RATIO=5, ATTACK=2, RELEASE=80, AUTO='AUTO', KNEE=4),
     m(PRES, PRESENCE=5, FOCUS=6, FREQ=3600, MUD_CUT=5),
     m(DESS, THRESH=-27, RANGE=8),
     m(ROOM, SIZE=2, DECAY=0.35, MIX=7)),
  fx=dict(pon=1, pamt=40, key='C', scale='MINOR', width=100))
P('DRILL', 'Pop Smoke', 'Woo', 'Muy grave, ronca y potente',
  'Formante grave, hierro, FET pesado, saturacion y hall oscuro: la voz de barritono que llena todo.',
  ch(m(XFMR, COLOR=7, CORE='IRON', FOCUS=90, GAIN=1),
     m(FORM, SHIFT=-2, MIX=55),
     m(FET, INPUT=22, RATIO='8', ATTACK=4, RELEASE=5),
     m(ISAT, DRIVE=5, FOCUS=90, IRON=6, MIX=70),
     m(EQ, HF=-1, HF_FREQ=10000, HMF=2, HMF_FREQ=1800, LMF=-1, LMF_FREQ=500, LF=2, LF_FREQ=90),
     m(HALL, DECAY=2.0, MIX=10, DAMP=8, SIZE=5)),
  fx=dict(width=105))
P('DRILL', 'Sheff G', 'Brooklyn', 'Seca, marcada y agresiva',
  'Gate, preamp americano, peak comp y saturacion FET con slap.',
  ch(m(GATE, THRESH=-50, RANGE=15, RATIO=3),
     m(CONS, GAIN=3, CONSOLE='AMER', DRIVE=4, HPF=110, PRESENCE=3),
     m(PEAK, THRESH=-13, RATIO=12, RELEASE=45),
     m(SAT, DRIVE=5, TYPE='FET', MIX=60),
     m(DESS, THRESH=-26, RANGE=8),
     m(SLAP, TIME=100, FEEDBACK=8, MIX=10)),
  fx=dict(width=100))
P('DRILL', 'Headie One', 'UK Smooth', 'Suave, grave y cercana',
  'Tubo, opto, EQ dinamico y plate oscuro: drill melodico.',
  ch(m(TUBEP, GAIN=2, DRIVE=3, HPF=85, WARMTH=5),
     m(OPTO, PEAK_RED=45, GAIN=1),
     m(DEQ, RANGE=-5, FREQ=3000, THRESH=-30),
     m(DESS, THRESH=-28, RANGE=7),
     m(PLATE, DECAY=1.5, MIX=10, DAMP=7)),
  fx=dict(pon=1, pamt=55, key='F', scale='MINOR', width=105))
P('DRILL', 'Fivio Foreign', 'Bronx Energy', 'Gritada, cruda y energica',
  'Para gritos: peak comp, clipper duro, presencia y room. Aguanta mucho nivel sin romper la salida.',
  ch(m(PRE_, GAIN=1, TYPE='C', HPF=120, DRIVE=5),
     m(PEAK, THRESH=-10, RATIO=20, RELEASE=40),
     m(HCLIP, DRIVE=5, CEILING=-2, MIX=60),
     m(PRES, PRESENCE=5, FOCUS=5, FREQ=2800, MUD_CUT=4),
     m(DESS, THRESH=-24, RANGE=9),
     m(ROOM, SIZE=3, DECAY=0.4, MIX=9)),
  fx=dict(width=105))
P('DRILL', 'Digga D', 'West London', 'Seca, compacta y oscura',
  'Compacta: leveler, bus comp, EQ quirurgico y tape delay a la corchea.',
  ch(m(CLEAN, GAIN=2, HPF=100),
     m(LEV, TARGET=-18, RANGE=5, SPEED='FAST'),
     m(BUS, THRESH=-16, RATIO='4', ATTACK='1', RELEASE='.3', MAKEUP=2),
     m(SEQ, DEPTH_1=4, FREQ_1=400, Q_1=2, DEPTH_2=3, FREQ_2=5000, Q_2=6),
     m(TDLY, SYNC='1/8', FEEDBACK=18, MIX=8, TONE=2500)),
  fx=dict(width=100))
P('DRILL', 'Dave', 'Poetic', 'Clara, intima y dinamica',
  'Natural e intima: consola britanica, opto suave, vintage EQ y plate largo con poca mezcla.',
  ch(m(CONS, GAIN=2, CONSOLE='BRIT', DRIVE=2, HPF=75, PRESENCE=2),
     m(OPTO, PEAK_RED=35, GAIN=1, SPEED='SLOW'),
     m(VEQ, LOW_BOOST=2, LOW_FREQ='100', HIGH_BOOST=3, HIGH_FREQ='12K', BANDWIDTH=7),
     m(PLATE, DECAY=2.2, MIX=9, PREDELAY=40),
     m(LEV, TARGET=-18, RANGE=4, SPEED='SLOW')),
  fx=dict(width=105))
P('DRILL', 'Unknown T', 'Grave Bounce', 'Grave, ritmica y con presencia',
  'Graves con hierro, FET rapido, presencia y slap corto.',
  ch(m(ISAT, DRIVE=4, FOCUS=110, IRON=5, MIX=80),
     m(FET, INPUT=18, RATIO='4', ATTACK=6, RELEASE=6),
     m(PRES, PRESENCE=4, FOCUS=6, FREQ=3200, MUD_CUT=4),
     m(DESS, THRESH=-27, RANGE=7),
     m(SLAP, TIME=85, FEEDBACK=6, MIX=9)),
  fx=dict(width=100))
# ============================================================================ PLUGG / PLUGGNB
P('PLUGG / PLUGGNB', 'Summrs', 'Dreamy Plugg', 'Aguda, suave y envuelta',
  'Pluggnb soñador: autotune rapido, chorus, hall grande y doblado.',
  ch(m(PRE_, GAIN=2, TYPE='A', HPF=120, DRIVE=2, AIR=2),
     m(VCA, THRESH=-22, RATIO=4, ATTACK=4, RELEASE=150, AUTO='AUTO'),
     m(EQ, HF=3, HF_FREQ=12000, HMF=2, HMF_FREQ=4000, LMF=-3, LMF_FREQ=300, LF=-3, LF_FREQ=160),
     m(CHOR, DEPTH=4, RATE=0.5, MIX=20),
     m(HALL, DECAY=4.0, MIX=20, PREDELAY=40, SIZE=8),
     m(DBL, AMOUNT=40, DETUNE=12, WIDTH=100, VOICES='4')),
  fx=dict(pon=1, pamt=95, key='C#', scale='MINOR', width=130))
P('PLUGG / PLUGGNB', 'Autumn!', 'Glow', 'Brillante, pegadiza y aerea',
  'Brillo fuerte: exciter, aire, ping pong y plate con autotune al maximo.',
  ch(m(CLEAN, GAIN=2, HPF=130),
     m(OPTO, PEAK_RED=50, GAIN=2, SPEED='FAST'),
     m(EXC, AMOUNT=4, FREQ=5000, MODE='CLEAN', AIR=5),
     m(AIR, AIR=6, FREQ=13000, SHINE=4),
     m(PING, SYNC='1/8D', FEEDBACK=35, TONE=8000, MIX=14),
     m(PLATE, DECAY=2.4, MIX=15)),
  fx=dict(pon=1, pamt=100, key='G#', scale='MINOR', width=125))
P('PLUGG / PLUGGNB', 'SoFaygo', 'Bounce', 'Melodica, liviana y rebotada',
  'Liviana: preamp C, leveler, saturacion de cinta, delay de cinta y width.',
  ch(m(PRE_, GAIN=2, TYPE='C', HPF=120, DRIVE=3),
     m(LEV, TARGET=-17, RANGE=6, SPEED='MED'),
     m(TAPE, AMOUNT=4, SPEED='30', WOW=6, FLUTTER=6, TONE=1),
     m(TDLY, SYNC='1/8D', FEEDBACK=30, WOW=3, MIX=12, TONE=4000),
     m(WIDE, WIDTH=140, MONO_BASS=160)),
  fx=dict(pon=1, pamt=90, key='A', scale='MAJOR', ron=1, rsize=50, rmix=14, width=120))
P('PLUGG / PLUGGNB', 'KanKan', 'Plugg Rage', 'Distorsionada, oscura y repetitiva',
  'Saturacion de valvula fuerte, bitcrusher, filtros y delay de cinta oscuro.',
  ch(m(TUBEP, GAIN=3, DRIVE=6, BIAS=7, HPF=140, WARMTH=3),
     m(BIT, BITS=9, RATE=18000, TONE=9000, MIX=25),
     m(FILT, HPF=150, LPF=12000, HP_SLOPE='24', LP_SLOPE='12'),
     m(PEAK, THRESH=-14, RATIO=10, RELEASE=60),
     m(TDLY, SYNC='1/4', FEEDBACK=45, WOW=5, SAT=6, TONE=2200, MIX=15)),
  fx=dict(pon=1, pamt=90, key='D#', scale='MINOR', width=110))
P('PLUGG / PLUGGNB', 'Izaya Tiji', 'Pluggnb Silk', 'Suave, sedosa y cercana',
  'Pluggnb de terciopelo: opto, enhancer, armonizador sutil y hall.',
  ch(m(TUBEP, GAIN=2, DRIVE=2, HPF=110, WARMTH=4, AIR=2),
     m(OPTO, PEAK_RED=42, GAIN=1, SPEED='SLOW'),
     m(ENH, AMOUNT=6, BODY=4, CLARITY=5, AIR=6, SMOOTH=5),
     m(HARM, VOICE_1='+3RD', VOICE_2='-OCT', LEVEL=18, WIDTH=90, SCALE='MINOR'),
     m(HALL, DECAY=3.4, MIX=18, PREDELAY=45, SIZE=7)),
  fx=dict(pon=1, pamt=85, key='F', scale='MINOR', width=125))
# ============================================================================ JERK
P('JERK', 'Xaviersobased', 'Based Jerk', 'Aguda, saturada y rapida',
  'Jerk: formante arriba, clipper suave fuerte, bitcrusher y slap.',
  ch(m(PRE_, GAIN=3, TYPE='C', HPF=150, DRIVE=6),
     m(FORM, SHIFT=3, MIX=60),
     m(SCLIP, DRIVE=8, CEILING=-2, SHAPE=4),
     m(BIT, BITS=8, RATE=16000, TONE=10000, MIX=20),
     m(SLAP, TIME=70, FEEDBACK=15, TONE=6000, MIX=12)),
  fx=dict(pon=1, pamt=100, key='C', scale='MINOR', width=110))
P('JERK', 'Osamason', 'Blown Out', 'Rota, saturada y al limite',
  'Saturacion extrema controlada: FET en ALL, clipper duro, lo-fi y limitador de voz.',
  ch(m(PRE_, GAIN=4, TYPE='C', HPF=150, DRIVE=8),
     m(FET, INPUT=26, RATIO='ALL', ATTACK=6, RELEASE=6, OUTPUT=5),
     m(HCLIP, DRIVE=9, CEILING=-3, MIX=80),
     m(LOFI, AMOUNT=3, MODE='PHONE', NOISE=1, MIX=30),
     m(LIM, GAIN=6, CEILING=-2, RELEASE=60, CHARACTER='LOUD')),
  fx=dict(pon=1, pamt=90, key='E', scale='MINOR', width=100))
P('JERK', 'Nettspend', 'Ethereal Jerk', 'Aerea, fina y lejana',
  'Fina y lejana: filtros, formante arriba, chorus, hall grande y ancho extra.',
  ch(m(CLEAN, GAIN=2, HPF=160),
     m(FILT, HPF=180, LPF=16000, HP_SLOPE='24'),
     m(FORM, SHIFT=2, MIX=50),
     m(VCA, THRESH=-24, RATIO=4, ATTACK=3, RELEASE=140),
     m(CHOR, DEPTH=5, RATE=0.7, MIX=22),
     m(HALL, DECAY=4.5, MIX=22, PREDELAY=30, SIZE=9),
     m(WIDE, WIDTH=160, MONO_BASS=200)),
  fx=dict(pon=1, pamt=95, key='A#', scale='MINOR', width=140))
# ============================================================================ HYPERPOP
P('HYPERPOP', 'Bladee', 'Drain Gang', 'Fragil, aguda y con autotune extremo',
  'Autotune instantaneo, formante arriba, chorus y hall enorme.',
  ch(m(CLEAN, GAIN=2, HPF=150),
     m(PITCH, SPEED=0, KEY='D', SCALE='MINOR', AMOUNT=100, HUMANIZE=0, RANGE='HIGH'),
     m(FORM, SHIFT=2, MIX=70),
     m(OPTO, PEAK_RED=50, GAIN=2),
     m(CHOR, DEPTH=5, RATE=0.8, MIX=25),
     m(HALL, DECAY=5.0, MIX=25, PREDELAY=20, SIZE=10)),
  fx=dict(width=135))
P('HYPERPOP', 'Ecco2k', 'Angelic', 'Angelical, suave y muy aerea',
  'Muy aerea: tubo, aire, armonias, plate largo y doblado de cuatro voces.',
  ch(m(TUBEP, GAIN=2, DRIVE=2, HPF=140, AIR=3),
     m(VCA, THRESH=-22, RATIO=3, ATTACK=5, RELEASE=200),
     m(AIR, AIR=7, FREQ=14000, SHINE=3, SMOOTH=6),
     m(HARM, VOICE_1='+5TH', VOICE_2='+OCT', LEVEL=20, WIDTH=100, SCALE='MAJOR'),
     m(PLATE, DECAY=4.5, MIX=24, PREDELAY=30, DAMP=3),
     m(DBL, AMOUNT=40, DETUNE=14, WIDTH=100, VOICES='4')),
  fx=dict(pon=1, pamt=100, key='E', scale='MAJOR', width=135))
P('HYPERPOP', 'Charli XCX', 'Brat', 'Pop, brillante y comprimida',
  'Pop agresivo: preamp brillante, bus comp, clipper suave, exciter y ping pong.',
  ch(m(PRE_, GAIN=3, TYPE='C', HPF=120, DRIVE=4, AIR=2),
     m(BUS, THRESH=-18, RATIO='10', ATTACK='1', RELEASE='.1', MAKEUP=4),
     m(SCLIP, DRIVE=5, CEILING=-1.5, SHAPE=5),
     m(EXC, AMOUNT=5, FREQ=4000, MODE='TAPE', AIR=5),
     m(DESS, THRESH=-25, RANGE=9),
     m(PING, SYNC='1/16', FEEDBACK=25, MIX=10)),
  fx=dict(pon=1, pamt=90, key='C', scale='MAJOR', width=120))
P('HYPERPOP', '100 gecs', 'Overload', 'Caotica, aguda y destrozada',
  'Formante muy arriba, bitcrusher, clipper duro, flanger y limitador: maximo caos sin clipear la salida.',
  ch(m(PRE_, GAIN=3, TYPE='C', HPF=160, DRIVE=7),
     m(FORM, SHIFT=5, MIX=80),
     m(BIT, BITS=7, RATE=12000, TONE=11000, MIX=30),
     m(HCLIP, DRIVE=8, CEILING=-3, MIX=70),
     m(FLAN, DEPTH=6, RATE=0.4, FEEDBACK=60, MIX=25),
     m(LIM, GAIN=3, CEILING=-2, CHARACTER='LOUD')),
  fx=dict(pon=1, pamt=100, key='F', scale='MAJOR', width=120))
P('HYPERPOP', 'glaive', 'Digicore', 'Emocional, aguda y procesada',
  'Digicore: autotune duro, saturacion de cinta, aire, ping pong y width.',
  ch(m(PRE_, GAIN=2, TYPE='C', HPF=140, DRIVE=4),
     m(PITCH, SPEED=5, KEY='G', SCALE='MAJOR', AMOUNT=100, HUMANIZE=5, RANGE='HIGH'),
     m(SAT, DRIVE=5, TYPE='TAPE', MIX=70, TONE=1),
     m(AIR, AIR=6, FREQ=12000, SHINE=5),
     m(PING, SYNC='1/8', FEEDBACK=30, TONE=9000, MIX=12),
     m(WIDE, WIDTH=150, MONO_BASS=180)),
  fx=dict(width=125))
P('HYPERPOP', 'ericdoa', 'Glitch Pop', 'Brillante, emotiva y moderna',
  'Pop digital: compresion de picos, EQ dinamico, exciter, chorus y plate.',
  ch(m(CLEAN, GAIN=2, HPF=130),
     m(PEAK, THRESH=-13, RATIO=8, RELEASE=70),
     m(DEQ, RANGE=-4, FREQ=3200, THRESH=-28),
     m(EXC, AMOUNT=4, FREQ=5500, MODE='CLEAN', AIR=6),
     m(CHOR, DEPTH=3, RATE=0.6, MIX=16),
     m(PLATE, DECAY=2.6, MIX=16)),
  fx=dict(pon=1, pamt=95, key='B', scale='MAJOR', width=125))
# ============================================================================ INDIE
P('INDIE', 'Steve Lacy', 'Bedroom Funk', 'Suave, cercana y vintage',
  'Grabacion de cuarto: tubo, opto, lo-fi de cassette suave, chorus y room.',
  ch(m(TUBEP, GAIN=2, DRIVE=4, HPF=90, WARMTH=5),
     m(OPTO, PEAK_RED=40, GAIN=1),
     m(LOFI, AMOUNT=2, MODE='TAPE', NOISE=1, WOBBLE=2, MIX=30),
     m(CHOR, DEPTH=3, RATE=0.4, MIX=18),
     m(ROOM, SIZE=4, DECAY=0.6, MIX=12)),
  fx=dict(width=110))
P('INDIE', 'Mac DeMarco', 'Wobbly Tape', 'Relajada, chueca y de cinta',
  'Cinta con mucho wow, chorus ancho, bus comp y plate.',
  ch(m(CONS, GAIN=2, CONSOLE='BRIT', DRIVE=3, HPF=90),
     m(BUS, THRESH=-16, RATIO='4', ATTACK='10', RELEASE='.6', MAKEUP=2),
     m(TAPE, AMOUNT=5, SPEED='7.5', WOW=45, FLUTTER=25, TONE=-1.5),
     m(CHOR, DEPTH=5, RATE=0.9, MIX=25),
     m(PLATE, DECAY=1.8, MIX=14)),
  fx=dict(width=115))
P('INDIE', 'Tame Impala', 'Psych Phaser', 'Lejana, psicodelica y doblada',
  'Psicodelia: compresion fuerte, flanger, delay de cinta y hall con doble voz.',
  ch(m(PRE_, GAIN=2, TYPE='N', HPF=110, DRIVE=4),
     m(VCA, THRESH=-26, RATIO=8, ATTACK=8, RELEASE=250),
     m(FLAN, DEPTH=5, RATE=0.2, FEEDBACK=50, MIX=25),
     m(TDLY, SYNC='1/8D', FEEDBACK=40, WOW=4, SAT=4, TONE=3000, MIX=16),
     m(HALL, DECAY=3.5, MIX=20, SIZE=8),
     m(DBL, AMOUNT=50, DETUNE=8, DELAY=25, WIDTH=100)),
  fx=dict(width=130))
P('INDIE', 'Dominic Fike', 'Sunny Punk', 'Clara, ligera y espontanea',
  'Liviana: preamp A, FET suave, presencia, slap y room.',
  ch(m(PRE_, GAIN=2, TYPE='A', HPF=95, DRIVE=3),
     m(FET, INPUT=14, RATIO='4', ATTACK=4, RELEASE=6),
     m(PRES, PRESENCE=4, FOCUS=5, FREQ=3000, MUD_CUT=3),
     m(SLAP, TIME=115, FEEDBACK=10, MIX=12, WIDTH=40),
     m(ROOM, SIZE=3, DECAY=0.5, MIX=10)),
  fx=dict(width=110))
P('INDIE', 'Frank Ocean', 'Blonde', 'Intima, calida y con formantes jugados',
  'Muy intima: consola, opto, formante, vintage EQ y plate largo.',
  ch(m(CONS, GAIN=2, CONSOLE='BRIT', DRIVE=2, HPF=80, PRESENCE=1, LOW=1),
     m(OPTO, PEAK_RED=38, GAIN=1, SPEED='SLOW'),
     m(FORM, SHIFT=1, MIX=35),
     m(VEQ, LOW_BOOST=2, LOW_FREQ='60', HIGH_BOOST=3, HIGH_FREQ='16K', BANDWIDTH=8),
     m(PLATE, DECAY=2.8, MIX=14, PREDELAY=45, DAMP=4)),
  fx=dict(pon=1, pamt=30, key='F#', scale='MAJOR', width=115))
P('INDIE', 'Joji', 'Melancholy', 'Triste, oscura y espaciosa',
  'Oscura y lenta: transformador, opto, lo-fi suave, delay y hall enorme.',
  ch(m(XFMR, COLOR=4, CORE='NICKEL', FOCUS=140),
     m(OPTO, PEAK_RED=45, GAIN=1, SPEED='SLOW'),
     m(EQ, HF=-2, HF_FREQ=9000, HMF=1, HMF_FREQ=2500, LMF=-2, LMF_FREQ=400, LF=1, LF_FREQ=120),
     m(LOFI, AMOUNT=2, MODE='VINYL', NOISE=2, WOBBLE=1, MIX=25),
     m(TDLY, SYNC='1/4', FEEDBACK=35, TONE=2500, MIX=12),
     m(HALL, DECAY=4.5, MIX=22, PREDELAY=60, SIZE=9, DAMP=6)),
  fx=dict(width=120))
P('INDIE', 'Clairo', 'Soft Bedroom', 'Suave, susurrada y cercana',
  'Susurrada: leveler, compresion suave, enhancer y room chico.',
  ch(m(CLEAN, GAIN=3, HPF=100),
     m(LEV, TARGET=-17, RANGE=7, SPEED='SLOW'),
     m(VCA, THRESH=-20, RATIO=3, ATTACK=10, RELEASE=200, KNEE=10),
     m(ENH, AMOUNT=5, BODY=5, CLARITY=4, AIR=5, SMOOTH=6),
     m(ROOM, SIZE=3, DECAY=0.5, MIX=12)),
  fx=dict(width=105))
P('INDIE', 'The 1975', 'Glossy Indie', 'Brillante, pop y comprimida',
  'Indie pop brillante: bus comp, exciter, chorus y plate con delay.',
  ch(m(PRE_, GAIN=2, TYPE='A', HPF=110, DRIVE=3, AIR=1.5),
     m(BUS, THRESH=-16, RATIO='4', ATTACK='3', RELEASE='AUTO', MAKEUP=3),
     m(EXC, AMOUNT=3, FREQ=5000, MODE='TAPE', AIR=4),
     m(CHOR, DEPTH=3, RATE=0.5, MIX=15),
     m(PLATE, DECAY=2.2, MIX=14)),
  fx=dict(don=1, dtime='1/8D', dfb=25, dmix=8, width=120))
P('INDIE', 'Rex Orange County', 'Sweet Warm', 'Calida, dulce y natural',
  'Calidez: tubo, opto rapido, vintage EQ con aire y room.',
  ch(m(TUBEP, GAIN=2, DRIVE=3, HPF=85, WARMTH=5, AIR=1),
     m(OPTO, PEAK_RED=42, GAIN=1, SPEED='FAST'),
     m(VEQ, LOW_BOOST=2, LOW_FREQ='100', HIGH_BOOST=3, HIGH_FREQ='10K', BANDWIDTH=6),
     m(ROOM, SIZE=4, DECAY=0.7, MIX=12),
     m(DESS, THRESH=-28, RANGE=6)),
  fx=dict(width=105))
P('INDIE', 'Omar Apollo', 'Velvet', 'Sedosa, aguda y sensual',
  'Sedosa: consola, VCA suave, aire, armonias suaves y hall.',
  ch(m(CONS, GAIN=2, CONSOLE='MODERN', DRIVE=2, HPF=100, PRESENCE=2),
     m(VCA, THRESH=-21, RATIO=3, ATTACK=6, RELEASE=180, KNEE=8),
     m(AIR, AIR=5, FREQ=12000, SHINE=2, SMOOTH=5),
     m(HARM, VOICE_1='+3RD', VOICE_2='OFF', LEVEL=15, WIDTH=80, SCALE='MAJOR'),
     m(HALL, DECAY=3.0, MIX=16, SIZE=7)),
  fx=dict(pon=1, pamt=40, key='A', scale='MAJOR', width=120))
# ============================================================================ POP
P('POP', 'The Weeknd', 'After Hours', 'Brillante, falsete y espaciosa',
  'Pop de los 80: preamp claro, compresion en serie, exciter, delay al cuarto y hall grande.',
  ch(m(PRE_, GAIN=2, TYPE='A', HPF=110, DRIVE=2, AIR=2),
     m(PEAK, THRESH=-14, RATIO=6, RELEASE=60),
     m(OPTO, PEAK_RED=40, GAIN=1),
     m(EXC, AMOUNT=3, FREQ=6000, MODE='CLEAN', AIR=5),
     m(DESS, THRESH=-27, RANGE=8, FREQ=7000),
     m(TDLY, SYNC='1/4', FEEDBACK=30, WOW=1, SAT=2, TONE=5000, MIX=12),
     m(HALL, DECAY=3.0, MIX=16, PREDELAY=40, SIZE=8)),
  fx=dict(pon=1, pamt=50, key='F', scale='MINOR', width=120))
P('POP', 'Justin Bieber', 'Clean Pop', 'Limpia, pareja y brillante',
  'Pop moderno: EQ dinamico, leveler, VCA, aire y plate.',
  ch(m(CLEAN, GAIN=2, HPF=100),
     m(DEQ, RANGE=-5, FREQ=3000, THRESH=-28),
     m(LEV, TARGET=-17, RANGE=6),
     m(VCA, THRESH=-22, RATIO=4, ATTACK=4, RELEASE=120, AUTO='AUTO'),
     m(AIR, AIR=5, FREQ=12000, SHINE=3, SMOOTH=5),
     m(PLATE, DECAY=1.8, MIX=12)),
  fx=dict(pon=1, pamt=60, key='E', scale='MAJOR', width=110))
P('POP', 'Ariana Grande', 'Airy Stack', 'Aguda, aerea y apilada',
  'Muy aerea: tubo, opto, aire fuerte, doblado de cuatro voces y hall.',
  ch(m(TUBEP, GAIN=2, DRIVE=2, HPF=130, WARMTH=3, AIR=3),
     m(OPTO, PEAK_RED=45, GAIN=1, EMPHASIS=5),
     m(AIR, AIR=7, FREQ=13000, SHINE=4, SMOOTH=6),
     m(DESS, THRESH=-26, RANGE=9, FREQ=7500),
     m(DBL, AMOUNT=45, DETUNE=8, DELAY=14, WIDTH=100, VOICES='4'),
     m(HALL, DECAY=2.8, MIX=16, SIZE=7)),
  fx=dict(pon=1, pamt=55, key='A', scale='MAJOR', width=125))
P('POP', 'Billie Eilish', 'Whisper', 'Susurrada, intima y cercana',
  'Susurro al frente: preamp limpio con ganancia, opto lento, EQ dinamico, room chico y graves con cuerpo.',
  ch(m(CLEAN, GAIN=4, HPF=70),
     m(OPTO, PEAK_RED=50, GAIN=2, SPEED='SLOW'),
     m(EQ, HF=1.5, HF_FREQ=10000, HMF=-1, HMF_FREQ=3500, LMF=1, LMF_FREQ=250, LF=1.5, LF_FREQ=100),
     m(DESS, THRESH=-30, RANGE=8, FREQ=6000),
     m(ROOM, SIZE=2, DECAY=0.4, MIX=10)),
  fx=dict(width=100))
P('POP', 'Sabrina Carpenter', 'Espresso', 'Dulce, brillante y juguetona',
  'Pop dulce: consola moderna, bus comp, exciter, chorus suave y plate.',
  ch(m(CONS, GAIN=2, CONSOLE='MODERN', DRIVE=2, HPF=110, PRESENCE=3),
     m(BUS, THRESH=-15, RATIO='4', ATTACK='3', RELEASE='AUTO', MAKEUP=2),
     m(EXC, AMOUNT=3, FREQ=5000, MODE='CLEAN', AIR=4),
     m(DESS, THRESH=-27, RANGE=8),
     m(CHOR, DEPTH=2, RATE=0.4, MIX=12),
     m(PLATE, DECAY=1.6, MIX=12)),
  fx=dict(pon=1, pamt=55, key='C', scale='MAJOR', width=115))
P('POP', 'Dua Lipa', 'Disco Pop', 'Grave para el pop, firme y bailable',
  'Disco pop: preamp N, FET, presencia, ping pong a la corchea con punto y plate.',
  ch(m(PRE_, GAIN=2, TYPE='N', HPF=95, DRIVE=3, LOW=1),
     m(FET, INPUT=16, RATIO='4', ATTACK=4, RELEASE=6),
     m(PRES, PRESENCE=4, FOCUS=5, FREQ=3200, MUD_CUT=3),
     m(DESS, THRESH=-27, RANGE=7),
     m(PING, SYNC='1/8D', FEEDBACK=28, MIX=10),
     m(PLATE, DECAY=1.8, MIX=12)),
  fx=dict(pon=1, pamt=45, key='B', scale='MINOR', width=115))
P('POP', 'Bruno Mars', 'Retro Soul', 'Potente, retro y con brillo',
  'Soul retro: tubo, FET, vintage EQ, cinta y slap con plate.',
  ch(m(TUBEP, GAIN=2, DRIVE=4, HPF=90, WARMTH=4, AIR=1.5),
     m(FET, INPUT=18, RATIO='8', ATTACK=4, RELEASE=6),
     m(VEQ, LOW_BOOST=2, LOW_FREQ='100', HIGH_BOOST=4, HIGH_FREQ='8K', BANDWIDTH=5),
     m(TAPE, AMOUNT=3, SPEED='30', WOW=3, FLUTTER=3),
     m(SLAP, TIME=110, FEEDBACK=10, MIX=10),
     m(PLATE, DECAY=1.5, MIX=10)),
  fx=dict(width=110))
P('POP', 'Harry Styles', 'Vintage Rock', 'Calida, rockera y vintage',
  'Rock pop vintage: consola, opto, saturacion de valvula, chorus y room grande.',
  ch(m(CONS, GAIN=2, CONSOLE='BRIT', DRIVE=4, HPF=90, PRESENCE=2, LOW=1),
     m(OPTO, PEAK_RED=45, GAIN=1),
     m(TSAT, DRIVE=4, BIAS=5, MIX=60),
     m(CHOR, DEPTH=2, RATE=0.3, MIX=10),
     m(ROOM, SIZE=6, DECAY=1.0, MIX=14)),
  fx=dict(width=110))
P('POP', 'Post Malone', 'Rockstar Croon', 'Ronca, melodica y con autotune',
  'Ronca y melodica: transformador, VCA, saturacion de cinta, delay de cinta y hall.',
  ch(m(XFMR, COLOR=4, CORE='STEEL', FOCUS=130),
     m(VCA, THRESH=-22, RATIO=5, ATTACK=4, RELEASE=140, AUTO='AUTO'),
     m(TAPE, AMOUNT=4, SPEED='15', WOW=6, FLUTTER=5),
     m(DESS, THRESH=-27, RANGE=7),
     m(TDLY, SYNC='1/4', FEEDBACK=32, TONE=3200, MIX=12),
     m(HALL, DECAY=2.6, MIX=14, SIZE=7)),
  fx=dict(pon=1, pamt=70, key='D', scale='MAJOR', width=115))
P('POP', 'SZA', 'Neo Soul', 'Suave, flexible y con aire',
  'Neo soul: tubo, opto, enhancer, armonias graves y plate largo.',
  ch(m(TUBEP, GAIN=2, DRIVE=3, HPF=100, WARMTH=4, AIR=2),
     m(OPTO, PEAK_RED=42, GAIN=1, SPEED='SLOW'),
     m(ENH, AMOUNT=5, BODY=4, CLARITY=5, AIR=6, SMOOTH=5),
     m(HARM, VOICE_1='-3RD', VOICE_2='+5TH', LEVEL=16, WIDTH=90, SCALE='MINOR'),
     m(PLATE, DECAY=2.6, MIX=15, PREDELAY=35)),
  fx=dict(pon=1, pamt=50, key='G#', scale='MINOR', width=120))


# ============================================================================ V2
# Mas compresion, mas color, armonicos reales, glue multibanda, compresion paralela y mas espacio.
def _bump(d, key, add, lo, hi):
    if key in d: d[key] = max(lo, min(hi, d[key] + add))
    return d

COMP_TYPES = { FET, OPTO, VCA, BUS, PEAK }
COLOR_TYPES = { SAT, TSAT, TAPE, ISAT, XFMR, PRE_, TUBEP, CONS, EXC, SCLIP, HCLIP, LOFI }
SPACE_TYPES = { PLATE, HALL, ROOM, SLAP, TDLY, PING, CHOR, FLAN, WIDE, CHAM, SPRING, SHIM, DDLY, MTAP, DBL, HARM }
DEFAULTS = { FET: dict(INPUT=18), OPTO: {'PEAK RED': 40}, VCA: dict(THRESH=-18, RATIO=4), BUS: dict(THRESH=-12), PEAK: dict(THRESH=-10),
             SAT: dict(DRIVE=4), TSAT: dict(DRIVE=4), TAPE: dict(AMOUNT=4), ISAT: dict(DRIVE=4), XFMR: dict(COLOR=4), EXC: dict(AMOUNT=3),
             PRE_: dict(DRIVE=3), TUBEP: dict(DRIVE=4), CONS: dict(DRIVE=3) }

# perfil de armonicos por genero: (AMOUNT, 2ND, 3RD, 4TH, 5TH, HIGH, FOCUS)
HPROF = { 'TRAP': (5, 70, 45, 25, 20, 15, 200), 'BOOM BAP': (6, 45, 70, 20, 35, 10, 160), 'REGGAETON': (4.5, 65, 35, 25, 15, 20, 220),
          'DRILL': (5.5, 50, 65, 20, 30, 10, 180), 'PLUGG / PLUGGNB': (4.5, 70, 30, 35, 10, 25, 250), 'JERK': (7, 50, 70, 30, 45, 35, 300),
          'HYPERPOP': (6.5, 55, 55, 35, 35, 45, 300), 'INDIE': (4.5, 75, 30, 30, 10, 10, 150), 'POP': (4, 70, 30, 25, 10, 25, 220) }
# FX extra por genero (se alternan entre artistas)
EXTRA = { 'TRAP': [DDLY, SHIM, MTAP], 'BOOM BAP': [SPRING, MTAP, CHAM], 'REGGAETON': [DDLY, CHAM, MTAP], 'DRILL': [MTAP, DDLY, CHAM],
          'PLUGG / PLUGGNB': [SHIM, DDLY], 'JERK': [MTAP, SHIM, DDLY], 'HYPERPOP': [SHIM, DDLY, MTAP], 'INDIE': [SPRING, CHAM, DDLY], 'POP': [DDLY, CHAM, SHIM] }
EXTRA_SET = { DDLY: dict(SYNC='1/4', FEEDBACK=38, DUCK=75, MIX=22), SHIM: dict(DECAY=4.5, MIX=16, SHIMMER=45), MTAP: dict(SYNC='1/8', PATTERN='DOTTED', FEEDBACK=25, MIX=16),
              SPRING: dict(DECAY=1.8, MIX=16, TENSION=5, DRIP=5), CHAM: dict(DECAY=1.1, MIX=16) }
RTYPE = { 'TRAP': 'HALL', 'BOOM BAP': 'CHAMBER', 'REGGAETON': 'PLATE', 'DRILL': 'ROOM', 'PLUGG / PLUGGNB': 'SHIMMER', 'JERK': 'PLATE', 'HYPERPOP': 'SHIMMER', 'INDIE': 'SPRING', 'POP': 'HALL' }
DTYPE = { 'TRAP': 'DUCK', 'BOOM BAP': 'TAPE', 'REGGAETON': 'PING PONG', 'DRILL': 'MULTI-TAP', 'PLUGG / PLUGGNB': 'PING PONG', 'JERK': 'MULTI-TAP', 'HYPERPOP': 'DUCK', 'INDIE': 'TAPE', 'POP': 'DUCK' }

def v2(pr, idx):
    g = pr['genre']; chain = []
    for t, d in pr['chain']:
        d = dict(d)
        base = dict(DEFAULTS.get(t, {})); base.update(d); d = base if t in DEFAULTS else d
        if t == FET: _bump(d, 'INPUT', 6, 0, 34)
        if t == OPTO: _bump(d, 'PEAK RED', 15, 0, 85)
        if t == VCA: _bump(d, 'THRESH', -6, -40, 0); d['RATIO'] = min(10, d.get('RATIO', 4) * 1.5)
        if t == BUS: _bump(d, 'THRESH', -5, -30, 0)
        if t == PEAK: _bump(d, 'THRESH', -4, -30, 0)
        if t == LEV: d['RANGE'] = min(12, d.get('RANGE', 6) + 2)
        for k in ('DRIVE', 'AMOUNT', 'COLOR'):
            if t in (SAT, TSAT, ISAT, PRE_, TUBEP, CONS, XFMR, TAPE): _bump(d, k, 2, 0, 9)
        if t == EXC: _bump(d, 'AMOUNT', 1.5, 0, 9)
        if t == AIR: _bump(d, 'AIR', 1, 0, 9)
        if t in (PLATE, HALL, ROOM, CHAM, SPRING, SHIM): _bump(d, 'MIX', 4, 0, 60)
        if t in (SLAP, TDLY, PING): _bump(d, 'MIX', 4, 0, 60)
        chain.append((t, d))
    types = [t for t, _ in chain]
    # armonicos reales despues del ultimo modulo de color (o del preamp)
    a, h2, h3, h4, h5, hh, foc = HPROF[g]
    hm = (HARMG, { 'AMOUNT': a, '2ND': h2, '3RD': h3, '4TH': h4, '5TH': h5, 'HIGH': hh, 'FOCUS': foc })
    ci = max([i for i, t in enumerate(types) if t in COLOR_TYPES] or [0])
    chain.insert(ci + 1, hm); types = [t for t, _ in chain]
    # compresion paralela despues del ultimo compresor
    pi = max([i for i, t in enumerate(types) if t in COMP_TYPES] or [ci + 1])
    chain.insert(pi + 1, (PAR, { 'THRESH': -34 if g in ('BOOM BAP', 'DRILL', 'JERK') else -30, 'BLEND': 45 if g in ('BOOM BAP', 'DRILL', 'TRAP', 'JERK') else 35,
                               'DRIVE': 4 if g in ('BOOM BAP', 'JERK', 'HYPERPOP') else 2.5, 'TONE': 1.5 }))
    types = [t for t, _ in chain]
    # glue multibanda antes del primer efecto de espacio
    si = min([i for i, t in enumerate(types) if t in SPACE_TYPES] or [len(chain)])
    chain.insert(si, (MB, { 'THRESH': -24, 'RATIO': 3 if g in ('INDIE',) else 3.5, 'HIGH TRIM': 1.0 if g in ('POP', 'HYPERPOP', 'PLUGG / PLUGGNB', 'REGGAETON') else 0.5, 'LOW TRIM': -0.5 }))
    # un FX de espacio extra (antes del limitador si hay)
    ex = EXTRA[g][idx % len(EXTRA[g])]
    li = [i for i, (t, _) in enumerate(chain) if t in (LIM, PCTL)]
    chain.insert(li[0] if li else len(chain), (ex, dict(EXTRA_SET[ex])))
    # mas brillo
    for t, d in chain:
        if t == EQ: d['HF'] = min(6, d.get('HF', 0) + 1.5)
        if t in (PRE_, TUBEP): d['AIR'] = min(4, d.get('AIR', 0) + 1)
        if t == CONS: d['PRESENCE'] = min(6, d.get('PRESENCE', 2) + 1)
        if t == PITCH: d['on_'] = 0          # el autotune queda cargado pero apagado
    types = [t for t, _ in chain]
    # pulido final de mix: tono final con aire y calidez, y limitador de voz para densidad (sin pasar el techo)
    tail = []
    if FTONE not in types: tail.append((FTONE, { 'TILT': 0.6, 'HIGH': 1.2, 'AIR': 3.5 if g in ('POP', 'HYPERPOP', 'PLUGG / PLUGGNB', 'REGGAETON', 'TRAP') else 2.5, 'WARMTH': 3.5 }))
    if LIM not in types: tail.append((LIM, { 'GAIN': 2.5, 'CEILING': -1.5, 'RELEASE': 80, 'CHARACTER': 'WARM' if g in ('BOOM BAP', 'INDIE', 'DRILL') else 'CLEAN' }))
    chain = chain + tail
    pr['chain'] = chain[:16]
    fx = dict(pr['fx'])
    fx['pon'] = 0                            # pitch apagado por defecto en todos los presets
    fx.setdefault('dtone', 3500 if g in ('BOOM BAP', 'INDIE') else 5000); fx.setdefault('rpre', 25); fx.setdefault('rdamp', 4 if g not in ('BOOM BAP', 'INDIE') else 6)
    fx.setdefault('ron', 1); fx.setdefault('rsize', 50); fx.setdefault('rmix', 12); fx['rtype'] = fx.get('rtype', RTYPE[g])
    if 'don' not in fx and idx % 2 == 0: fx.update(don=1, dtime='1/4' if g not in ('DRILL', 'JERK') else '1/8D', dfb=30, dmix=10)
    fx['dtype'] = fx.get('dtype', DTYPE[g])
    pr['fx'] = fx

_count = {}
for _pr in PRE:
    _i = _count.get(_pr['genre'], 0); _count[_pr['genre']] = _i + 1
    v2(_pr, _i)
