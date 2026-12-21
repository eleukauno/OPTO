#!/usr/bin/env python3
# ZF- VOCAL ENGINE: genera las definiciones de los modulos (ModuleDefs.inc) y los presets de artistas (Presets.inc)
# Fuente unica de verdad: los rangos de cada parametro se usan para convertir valores reales a 0..1.
import math, os, sys, json

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, '..', 'Plugins', 'VocalEngine')

KEYS = ['C','C#','D','D#','E','F','F#','G','G#','A','A#','B']
SCALES = ['CHROMATIC','MAJOR','MINOR','HARM MINOR','PENTA MAJ','PENTA MIN','DORIAN','PHRYGIAN']
SYNC = ['FREE','1/32','1/16','1/16D','1/8T','1/8','1/8D','1/4T','1/4','1/4D','1/2']
VOICES = ['OFF','-OCT','-5TH','-4TH','-3RD','+3RD','+4TH','+5TH','+6TH','+OCT']

def K(label, a, b, d, unit='', ctl='knob', kind='lin'): return dict(label=label, kind=kind, a=a, b=b, d=d, unit=unit, ctl=ctl, ch=[])
def L(label, a, b, d, unit='Hz', ctl='knob'): return K(label, a, b, d, unit, ctl, 'log')
def C(label, ch, d, ctl='seg'): return dict(label=label, kind='ch', a=0, b=len(ch) - 1, d=ch.index(d), unit='', ctl=ctl, ch=ch)

# (nombre, titulo de la tarjeta, categoria, no lineal, descripcion, parametros)
M = []
def mod(name, title, cat, nl, desc, *params): M.append(dict(name=name, title=title, cat=cat, nl=nl, desc=desc, p=list(params)))

# --------------------------------------------------------------------------- INPUT / PREAMP
mod('ANALOG PREAMP', 'PREAMP', 0, True, 'Preamp analogico: ganancia, tres colores (A suave, N transformador, C brillante), filtro de graves y saturacion.',
    K('GAIN', -24, 24, 0, 'dB', 'big'), C('TYPE', ['A','N','C'], 'N'), L('HPF', 20, 300, 60), K('DRIVE', 0, 10, 3), K('LOW', -6, 6, 0, 'dB'), K('AIR', -6, 6, 0, 'dB'))
mod('TUBE PREAMP', 'TUBE PRE', 0, True, 'Preamp a valvula: armonicos pares, cuerpo calido y brillo suave.',
    K('GAIN', -24, 24, 0, 'dB', 'big'), K('DRIVE', 0, 10, 4), K('BIAS', 0, 10, 5), L('HPF', 20, 300, 70), K('WARMTH', 0, 10, 4), K('AIR', -6, 6, 0, 'dB'))
mod('VINTAGE CONSOLE PREAMP', 'CONSOLE', 0, True, 'Canal de consola vintage: tres sabores de consola, presencia y graves con peso.',
    K('GAIN', -24, 24, 0, 'dB', 'big'), C('CONSOLE', ['BRIT','AMER','MODERN'], 'BRIT'), K('DRIVE', 0, 10, 3), L('HPF', 20, 300, 80), K('PRESENCE', 0, 6, 2, 'dB'), K('LOW', -6, 6, 0, 'dB'))
mod('CLEAN PREAMP', 'CLEAN PRE', 0, False, 'Preamp limpio y transparente: solo nivel, filtros y fase.',
    K('GAIN', -24, 24, 0, 'dB', 'big'), C('PHASE', ['NORM','INV'], 'NORM'), L('HPF', 20, 400, 80), L('LPF', 6000, 22000, 22000))
mod('TRANSFORMER COLOR', 'TRANSFORMER', 0, True, 'Color de transformador: satura solo los graves y medios graves como el hierro real.',
    K('COLOR', 0, 10, 4, '', 'big'), C('CORE', ['NICKEL','STEEL','IRON'], 'STEEL'), L('FOCUS', 40, 400, 120), K('GAIN', -12, 12, 0, 'dB'), K('TOP', -6, 6, 0, 'dB'))
# --------------------------------------------------------------------------- EQ
mod('4-BAND PARAMETRIC EQ', 'EQ', 1, False, 'EQ de cuatro bandas: estantes en HF y LF, campanas en HMF y LMF.',
    K('HF', -12, 12, 0, 'dB'), L('HF FREQ', 2000, 16000, 12000, 'Hz', 'box'), K('HMF', -12, 12, 0, 'dB'), L('HMF FREQ', 600, 8000, 4000, 'Hz', 'box'),
    K('LMF', -12, 12, 0, 'dB'), L('LMF FREQ', 150, 2000, 800, 'Hz', 'box'), K('LF', -12, 12, 0, 'dB'), L('LF FREQ', 40, 400, 100, 'Hz', 'box'))
mod('VINTAGE EQ', 'VINTAGE EQ', 1, True, 'EQ pasivo vintage: el truco de subir y bajar graves a la vez, brillo amplio y transformador.',
    K('LOW BOOST', 0, 10, 0), K('LOW ATTEN', 0, 10, 0), C('LOW FREQ', ['20','30','60','100'], '60'), K('HIGH BOOST', 0, 10, 0),
    C('HIGH FREQ', ['3K','5K','8K','10K','12K','16K'], '10K'), K('BANDWIDTH', 0, 10, 5), K('HIGH ATTEN', 0, 10, 0), C('ATTEN SEL', ['5K','10K','20K'], '20K'))
mod('SURGICAL EQ', 'SURGICAL', 1, False, 'EQ quirurgico: dos cortes finos para resonancias y filtros.',
    K('DEPTH 1', 0, 24, 0, 'dB'), L('FREQ 1', 80, 12000, 300, 'Hz', 'box'), K('DEPTH 2', 0, 24, 0, 'dB'), L('FREQ 2', 80, 12000, 3500, 'Hz', 'box'),
    K('Q 1', 1, 20, 6), K('Q 2', 1, 20, 6), L('HPF', 20, 400, 20), L('LPF', 3000, 22000, 22000))
mod('DYNAMIC EQ', 'DYN EQ', 1, False, 'EQ dinamico: la banda solo actua cuando esa frecuencia se pasa del umbral.',
    K('RANGE', -12, 12, -4, 'dB'), L('FREQ', 100, 12000, 3000, 'Hz', 'box'), K('THRESH', -50, 0, -24, 'dB'), K('Q', 0.5, 8, 2),
    L('ATTACK', 0.5, 50, 5, 'ms'), L('RELEASE', 20, 500, 120, 'ms'))
mod('HIGH-PASS / LOW-PASS', 'FILTERS', 1, False, 'Filtros pasa altos y pasa bajos con pendiente seleccionable y resonancia.',
    L('HPF', 20, 1000, 80), L('LPF', 1000, 22000, 20000), C('HP SLOPE', ['12','24','36'], '12'), C('LP SLOPE', ['6','12','24'], '12'), K('RESO', 0, 10, 0))
# --------------------------------------------------------------------------- DYNAMICS
mod('FET COMPRESSOR', 'FET COMP', 2, True, 'Compresor FET rapido y agresivo, con el modo todos-los-botones.',
    K('INPUT', 0, 40, 18, 'dB', 'big'), C('RATIO', ['4','8','12','20','ALL'], '4'), K('ATTACK', 1, 7, 3), K('RELEASE', 1, 7, 5), K('OUTPUT', -12, 12, 0, 'dB'))
mod('OPTO COMPRESSOR', 'OPTO COMP', 2, True, 'Compresor optico: suave, musical, liberacion en dos etapas.',
    K('PEAK RED', 0, 100, 40, '', 'big'), C('MODE', ['COMP','LIMIT'], 'COMP'), K('GAIN', -12, 12, 0, 'dB'), K('EMPHASIS', 0, 10, 3), C('SPEED', ['SLOW','NORM','FAST'], 'NORM'))
mod('VCA COMPRESSOR', 'COMPRESSOR', 2, False, 'Compresor VCA completo: umbral, ratio, ataque, liberacion, rodilla y filtro de sidechain.',
    K('THRESH', -40, 0, -18, 'dB', 'big'), L('RATIO', 1.5, 20, 4, ':1'), L('ATTACK', 0.1, 30, 3, 'ms'), L('RELEASE', 50, 1500, 150, 'ms'),
    C('AUTO', ['OFF','AUTO'], 'OFF'), K('KNEE', 0, 12, 6, 'dB'), L('SC HPF', 20, 400, 80), K('MAKEUP', -12, 12, 0, 'dB'))
mod('VINTAGE BUS COMPRESSOR', 'BUS COMP', 2, False, 'Compresor de bus vintage: pega la voz, con tiempos fijos clasicos.',
    K('THRESH', -30, 0, -12, 'dB', 'big'), C('RATIO', ['2','4','10'], '4'), C('ATTACK', ['.1','.3','1','3','10','30'], '3'), C('RELEASE', ['.1','.3','.6','1.2','AUTO'], 'AUTO'), K('MAKEUP', 0, 15, 0, 'dB'))
mod('FAST PEAK COMPRESSOR', 'PEAK COMP', 2, False, 'Compresor de picos ultrarrapido para domar consonantes y golpes.',
    K('THRESH', -30, 0, -10, 'dB', 'big'), K('RATIO', 4, 30, 10, ':1'), L('RELEASE', 10, 300, 60, 'ms'), K('KNEE', 0, 6, 2, 'dB'), K('MAKEUP', -6, 12, 0, 'dB'))
mod('VOCAL LEVELER', 'LEVELER', 2, False, 'Nivelador de voz: sube las partes bajas y baja las altas sin aplastar.',
    K('TARGET', -30, -6, -18, 'dB', 'big'), K('RANGE', 0, 12, 6, 'dB'), C('SPEED', ['SLOW','MED','FAST'], 'MED'), K('FLOOR', -70, -30, -50, 'dB'), K('OUTPUT', -12, 12, 0, 'dB'))
mod('GATE / EXPANDER', 'GATE', 2, False, 'Gate y expansor: limpia respiraciones y ruido de sala.',
    K('THRESH', -80, -10, -50, 'dB', 'big'), K('RANGE', 0, 80, 20, 'dB'), L('RATIO', 1.5, 20, 3, ':1'), L('ATTACK', 0.1, 20, 1, 'ms'),
    L('HOLD', 1, 200, 30, 'ms'), L('RELEASE', 10, 1000, 150, 'ms'), L('SC HPF', 20, 1000, 120))
# --------------------------------------------------------------------------- COLOR / TEXTURE
mod('ANALOG SATURATION', 'SATURATION', 3, True, 'Saturacion analogica con tres circuitos: valvula, cinta y FET.',
    K('DRIVE', 0, 10, 4, '', 'big'), C('TYPE', ['TUBE','TAPE','FET'], 'TAPE'), K('MIX', 0, 100, 100, '%'), K('TONE', -5, 5, 0), K('OUTPUT', -12, 12, 0, 'dB'))
mod('TUBE SATURATION', 'TUBE SAT', 3, True, 'Saturacion de valvula: armonicos pares con polarizacion ajustable.',
    K('DRIVE', 0, 10, 4, '', 'big'), K('BIAS', 0, 10, 5), K('TONE', -5, 5, 0), K('MIX', 0, 100, 100, '%'), K('OUTPUT', -12, 12, 0, 'dB'))
mod('TAPE SATURATION', 'TAPE', 3, True, 'Maquina de cinta: saturacion, velocidad, wow y flutter.',
    K('AMOUNT', 0, 10, 4, '', 'big'), C('SPEED', ['7.5','15','30'], '15'), K('WOW', 0, 100, 10, '%'), K('FLUTTER', 0, 100, 10, '%'), K('TONE', -5, 5, 0))
mod('TRANSFORMER SATURATION', 'IRON SAT', 3, True, 'Saturacion de transformador: graves gordos que se comprimen solos.',
    K('DRIVE', 0, 10, 4, '', 'big'), L('FOCUS', 40, 400, 100), K('IRON', 0, 10, 5), K('MIX', 0, 100, 100, '%'), K('OUTPUT', -12, 12, 0, 'dB'))
mod('EXCITER', 'EXCITER', 3, True, 'Excitador armonico: genera brillo nuevo arriba de la frecuencia elegida.',
    K('AMOUNT', 0, 10, 3, '', 'big'), L('FREQ', 1000, 12000, 4000), C('MODE', ['TUBE','TAPE','CLEAN'], 'TUBE'), K('AIR', 0, 10, 3), K('MIX', 0, 100, 100, '%'))
mod('SOFT CLIPPER', 'SOFT CLIP', 3, True, 'Clipper suave: recorta picos con curva redondeada, sin subir el volumen.',
    K('DRIVE', 0, 18, 4, 'dB', 'big'), K('CEILING', -12, 0, -1, 'dB'), K('SHAPE', 0, 10, 5), K('OUTPUT', -12, 6, 0, 'dB'), K('MIX', 0, 100, 100, '%'))
mod('HARD CLIPPER', 'HARD CLIP', 3, True, 'Clipper duro sobremuestreado: recorte seco y agresivo.',
    K('DRIVE', 0, 18, 3, 'dB', 'big'), K('CEILING', -12, 0, -1, 'dB'), K('OUTPUT', -12, 6, 0, 'dB'), K('MIX', 0, 100, 100, '%'))
mod('BIT CRUSHER', 'BITCRUSH', 3, False, 'Reductor de bits y de frecuencia de muestreo.',
    K('BITS', 2, 16, 12, 'bit', 'big'), L('RATE', 1000, 44100, 22050), L('TONE', 1000, 20000, 12000), K('JITTER', 0, 10, 0), K('MIX', 0, 100, 50, '%'))
mod('LO-FI PROCESSOR', 'LO-FI', 3, True, 'Lo-fi: telefono, radio, vinilo o cassette.',
    K('AMOUNT', 0, 10, 5, '', 'big'), C('MODE', ['PHONE','RADIO','VINYL','TAPE'], 'RADIO'), K('NOISE', 0, 10, 2), K('WOBBLE', 0, 10, 2), K('TONE', -5, 5, 0), K('MIX', 0, 100, 100, '%'))
# --------------------------------------------------------------------------- VOCAL PROCESSING
mod('DE-ESSER', 'DE-ESSER', 4, False, 'De-esser: baja las eses solo cuando aparecen.',
    K('THRESH', -50, 0, -24, 'dB', 'big'), K('RANGE', 0, 24, 8, 'dB'), L('FREQ', 3000, 12000, 6500, 'Hz', 'box'), C('MODE', ['SPLIT','WIDE'], 'SPLIT'), C('LISTEN', ['OFF','ON'], 'OFF'))
mod('VOCAL ENHANCER', 'ENHANCER', 4, True, 'Realzador de voz: cuerpo, claridad, aire y suavidad en una perilla.',
    K('AMOUNT', 0, 10, 5, '', 'big'), K('BODY', 0, 10, 4), K('CLARITY', 0, 10, 5), K('AIR', 0, 10, 4), K('SMOOTH', 0, 10, 3))
mod('VOCAL PRESENCE', 'PRESENCE', 4, True, 'Presencia: trae la voz al frente y limpia el barro.',
    K('PRESENCE', 0, 10, 4, '', 'big'), K('FOCUS', 0, 10, 5), L('FREQ', 1500, 6000, 3200, 'Hz', 'box'), K('MUD CUT', 0, 10, 3))
mod('AIR GENERATOR', 'AIR', 4, True, 'Generador de aire: brillo de alta frecuencia con armonicos y control de eses.',
    K('AIR', 0, 10, 4, '', 'big'), L('FREQ', 6000, 18000, 10000), K('SHINE', 0, 10, 3), K('SMOOTH', 0, 10, 4))
mod('FORMANT SHIFTER', 'FORMANT', 4, False, 'Cambia el timbre (formantes) sin tocar la afinacion.',
    K('SHIFT', -12, 12, 0, 'st', 'big'), K('MIX', 0, 100, 100, '%'), K('TONE', -5, 5, 0))
mod('PITCH CORRECTION', 'PITCH', 4, False, 'Afinacion en tiempo real: tonalidad, escala, velocidad y humanizado.',
    K('SPEED', 0, 100, 20, 'ms', 'big'), C('KEY', KEYS, 'C', 'menu'), C('SCALE', SCALES, 'CHROMATIC', 'menu'), K('AMOUNT', 0, 100, 100, '%'), K('HUMANIZE', 0, 100, 20, '%'), C('RANGE', ['LOW','MID','HIGH'], 'MID'))
mod('VOCAL DOUBLER', 'DOUBLER', 4, False, 'Doblador de voz: copias desafinadas y corridas en el estereo.',
    K('AMOUNT', 0, 100, 50, '%', 'big'), K('DETUNE', 0, 30, 10, 'ct'), K('DELAY', 5, 40, 18, 'ms'), K('WIDTH', 0, 100, 100, '%'), C('VOICES', ['2','4'], '2'))
mod('HARMONIZER', 'HARMONY', 4, False, 'Armonizador diatonico: dos voces que siguen la tonalidad.',
    C('VOICE 1', VOICES, '+3RD', 'menu'), C('VOICE 2', VOICES, '+5TH', 'menu'), C('KEY', KEYS, 'C', 'menu'), C('SCALE', ['MAJOR','MINOR'], 'MINOR', 'seg'), K('LEVEL', 0, 100, 40, '%'), K('WIDTH', 0, 100, 70, '%'))
# --------------------------------------------------------------------------- SPATIAL
mod('VINTAGE PLATE REVERB', 'PLATE', 5, False, 'Plate vintage: denso y brillante, el clasico de la voz.',
    L('DECAY', 0.3, 6, 1.6, 's', 'big'), K('MIX', 0, 100, 20, '%'), K('PREDELAY', 0, 150, 20, 'ms'), K('DAMP', 0, 10, 4), L('LOW CUT', 20, 800, 200), K('WIDTH', 0, 100, 100, '%'))
mod('HALL REVERB', 'HALL', 5, False, 'Hall: espacio grande y envolvente.',
    L('DECAY', 0.8, 8, 2.6, 's', 'big'), K('MIX', 0, 100, 15, '%'), K('PREDELAY', 0, 150, 30, 'ms'), K('DAMP', 0, 10, 5), L('LOW CUT', 20, 800, 180), K('SIZE', 0, 10, 7))
mod('ROOM REVERB', 'ROOM', 5, False, 'Room: sala chica y natural.',
    K('SIZE', 0, 10, 4, '', 'big'), L('DECAY', 0.2, 2, 0.6, 's'), K('MIX', 0, 100, 15, '%'), K('PREDELAY', 0, 60, 5, 'ms'), K('DAMP', 0, 10, 5), K('WIDTH', 0, 100, 80, '%'))
mod('SLAP DELAY', 'SLAP', 5, False, 'Slap delay: un rebote corto, el sonido del rap clasico.',
    K('TIME', 40, 250, 110, 'ms', 'big'), K('FEEDBACK', 0, 60, 10, '%'), L('TONE', 1000, 12000, 4000), K('WIDTH', 0, 100, 30, '%'), K('MIX', 0, 100, 20, '%'))
mod('ANALOG TAPE DELAY', 'TAPE DELAY', 5, True, 'Delay de cinta: repeticiones oscuras que se ensucian y se mueven.',
    C('SYNC', SYNC, '1/4', 'menu'), K('TIME', 20, 1500, 375, 'ms'), K('FEEDBACK', 0, 95, 35, '%'), K('WOW', 0, 10, 3), K('SAT', 0, 10, 4), L('TONE', 800, 10000, 3000), K('MIX', 0, 100, 18, '%'))
mod('PING PONG DELAY', 'PING PONG', 5, False, 'Ping pong: las repeticiones saltan de izquierda a derecha.',
    C('SYNC', SYNC, '1/8D', 'menu'), K('TIME', 20, 1500, 300, 'ms'), K('FEEDBACK', 0, 90, 40, '%'), L('TONE', 1000, 16000, 6000), K('WIDTH', 0, 100, 100, '%'), K('MIX', 0, 100, 15, '%'))
mod('CHORUS', 'CHORUS', 5, False, 'Chorus estereo de dos lineas.',
    K('DEPTH', 0, 10, 4, '', 'big'), L('RATE', 0.05, 5, 0.6, 'Hz'), K('DELAY', 2, 25, 8, 'ms'), K('WIDTH', 0, 100, 100, '%'), K('MIX', 0, 100, 30, '%'))
mod('FLANGER', 'FLANGER', 5, False, 'Flanger con realimentacion positiva o negativa.',
    K('DEPTH', 0, 10, 5, '', 'big'), L('RATE', 0.03, 5, 0.25, 'Hz'), K('FEEDBACK', -90, 90, 40, '%'), K('MANUAL', 0.3, 8, 2, 'ms'), K('MIX', 0, 100, 40, '%'))
mod('STEREO WIDTH', 'WIDTH', 5, False, 'Ancho estereo: mid/side, graves en mono y efecto Haas.',
    K('WIDTH', 0, 200, 130, '%', 'big'), L('MONO BASS', 20, 300, 20), K('HAAS', 0, 20, 0, 'ms'), K('BALANCE', -100, 100, 0))
# --------------------------------------------------------------------------- FINAL
mod('VOCAL LIMITER', 'LIMITER', 6, False, 'Limitador de voz con anticipacion: techo real, sin clipeo.',
    K('GAIN', 0, 18, 3, 'dB', 'big'), K('CEILING', -12, 0, -1, 'dB'), L('RELEASE', 10, 500, 80, 'ms'), C('CHARACTER', ['CLEAN','WARM','LOUD'], 'CLEAN'))
mod('PEAK CONTROLLER', 'PEAK CTRL', 6, False, 'Control de picos transparente.',
    K('THRESH', -20, 0, -4, 'dB', 'big'), K('SPEED', 0, 10, 6), K('KNEE', 0, 10, 5), C('MODE', ['PEAK','RMS'], 'PEAK'))
mod('FINAL TONE', 'FINAL TONE', 6, True, 'Tono final: inclinacion, graves, agudos, aire y calidez.',
    K('TILT', -5, 5, 0, '', 'big'), K('LOW', -6, 6, 0, 'dB'), K('HIGH', -6, 6, 0, 'dB'), K('AIR', 0, 10, 0), K('WARMTH', 0, 10, 2))
mod('OUTPUT GAIN', 'OUTPUT', 6, False, 'Ganancia de salida, paneo, modo mono y fase.',
    K('GAIN', -24, 24, 0, 'dB', 'big'), K('PAN', -100, 100, 0), C('MODE', ['STEREO','MONO','SWAP'], 'STEREO'), C('PHASE L', ['NORM','INV'], 'NORM'), C('PHASE R', ['NORM','INV'], 'NORM'))

# --------------------------------------------------------------------------- V2 (se agregan al final para no romper sesiones viejas)
mod('MULTIBAND COMPRESSOR', 'MB GLUE', 2, False, 'Compresor multibanda de 3 bandas: pega la voz sin que los graves bombeen las eses.',
    K('THRESH', -40, 0, -20, 'dB', 'big'), L('RATIO', 1.5, 10, 3, ':1'), K('LOW TRIM', -6, 6, 0, 'dB'), L('LOW XO', 80, 500, 200, 'Hz', 'box'),
    K('HIGH TRIM', -6, 6, 0, 'dB'), L('HIGH XO', 1500, 8000, 3500, 'Hz', 'box'), L('ATTACK', 1, 50, 10, 'ms'), L('RELEASE', 30, 800, 150, 'ms'))
mod('PARALLEL COMPRESSOR', 'PARALLEL', 2, True, 'Compresion paralela (New York): aplasta una copia y la suma por debajo de la voz original.',
    K('THRESH', -50, -10, -32, 'dB', 'big'), K('RATIO', 4, 20, 10, ':1'), L('ATTACK', 0.1, 30, 1.5, 'ms'), L('RELEASE', 30, 800, 120, 'ms'),
    K('BLEND', 0, 100, 40, '%'), K('DRIVE', 0, 10, 3), K('TONE', -5, 5, 1))
mod('HARMONIC GENERATOR', 'HARMONICS', 3, True, 'Generador de armonicos reales (2do al 8vo) con control de cada orden: pares calidos, impares con filo.',
    K('AMOUNT', 0, 10, 4, '', 'big'), K('2ND', 0, 100, 60, '%'), K('3RD', 0, 100, 40, '%'), K('4TH', 0, 100, 20, '%'), K('5TH', 0, 100, 15, '%'), K('HIGH', 0, 100, 10, '%'),
    L('FOCUS', 80, 4000, 180), K('MIX', 0, 100, 100, '%'))
mod('CHAMBER REVERB', 'CHAMBER', 5, False, 'Camara de eco: densa, oscura y pegada a la voz.',
    L('DECAY', 0.4, 4, 1.2, 's', 'big'), K('MIX', 0, 100, 18, '%'), K('PREDELAY', 0, 120, 15, 'ms'), K('DAMP', 0, 10, 5), L('LOW CUT', 20, 800, 180), K('SIZE', 0, 10, 5))
mod('SPRING REVERB', 'SPRING', 5, False, 'Reverb de resorte: el rebote metalico de los amplis y del dub.',
    L('DECAY', 0.5, 5, 2, 's', 'big'), K('MIX', 0, 100, 22, '%'), K('TENSION', 0, 10, 5), L('TONE', 1000, 8000, 4000), K('DRIP', 0, 10, 4), K('WIDTH', 0, 100, 70, '%'))
mod('SHIMMER REVERB', 'SHIMMER', 5, False, 'Reverb shimmer: cola que sube de octava y brilla.',
    L('DECAY', 1, 10, 4, 's', 'big'), K('MIX', 0, 100, 22, '%'), K('SHIMMER', 0, 100, 40, '%'), C('INTERVAL', ['+12','+7','+19','-12'], '+12'), K('DAMP', 0, 10, 4), K('PREDELAY', 0, 150, 30, 'ms'))
mod('DUCKING DELAY', 'DUCK DELAY', 5, False, 'Delay que se esconde mientras cantas y aparece en los huecos.',
    C('SYNC', SYNC, '1/4', 'menu'), K('TIME', 20, 1500, 375, 'ms'), K('FEEDBACK', 0, 95, 40, '%'), K('DUCK', 0, 100, 70, '%'), L('RELEASE', 50, 1000, 250, 'ms'), L('TONE', 800, 12000, 5000), K('WIDTH', 0, 100, 60, '%'), K('MIX', 0, 100, 25, '%'))
mod('MULTI-TAP DELAY', 'MULTI-TAP', 5, False, 'Delay de tres repeticiones con patrones ritmicos y paneo.',
    C('SYNC', SYNC, '1/8', 'menu'), K('TIME', 20, 1500, 250, 'ms'), C('PATTERN', ['STRAIGHT','DOTTED','TRIPLET','SWING'], 'STRAIGHT', 'menu'), K('FEEDBACK', 0, 90, 25, '%'), K('SPREAD', 0, 100, 80, '%'), L('TONE', 800, 12000, 5000), K('MIX', 0, 100, 18, '%'))

assert len(M) == 55, len(M)
for m in M: assert len(m['p']) <= 8, m['name']
BYNAME = { m['name']: i for i, m in enumerate(M) }
CATS = ['INPUT / PREAMP', 'EQUALIZATION', 'DYNAMICS', 'COLOR / TEXTURE', 'VOCAL PROCESSING', 'SPATIAL EFFECTS', 'FINAL PROCESSING']

def to_norm(p, v):
    if p['kind'] == 'ch':
        idx = p['ch'].index(v) if isinstance(v, str) else int(v)
        return 0.0 if len(p['ch']) < 2 else idx / (len(p['ch']) - 1)
    a, b = p['a'], p['b']
    v = max(a, min(b, float(v)))
    if p['kind'] == 'log': return math.log(v / a) / math.log(b / a)
    return (v - a) / (b - a)

def ff(x):
    t = '%.6g' % x
    if '.' not in t and 'e' not in t: t += '.0'
    return t + 'f'

def cstr(s): return '"' + s.replace('\\', '\\\\').replace('"', '\\"') + '"'

def enum_name(n):
    return 'T_' + ''.join(ch if ch.isalnum() else '_' for ch in n.upper()).replace('__', '_').strip('_')

def write_defs():
    lines = ['// generado por tools/ve_gen.py: no editar a mano', '#pragma once', 'namespace ve {']
    lines.append('enum ModType { T_NONE = 0,')
    for i, m in enumerate(M): lines.append('    %s = %d,' % (enum_name(m['name']), i + 1))
    lines.append('    T_COUNT = %d };' % (len(M) + 1))
    lines.append('inline const char* const kCategories[] = { %s };' % ', '.join(cstr(c) for c in CATS))
    lines.append('inline const ModDef kMods[] = {')
    lines.append('    { "EMPTY", "", -1, false, "", 0, {} },')
    for m in M:
        ps = []
        for p in m['p']:
            ch = ', '.join(cstr(c) for c in p['ch'])
            ps.append('{ %s, %d, %s, %s, %s, %s, %d, { %s } }' % (cstr(p['label']), {'lin':0,'log':1,'ch':2}[p['kind']], ff(p['a']), ff(p['b']),
                      ff(to_norm(p, p['ch'][p['d']] if p['kind']=='ch' else p['d'])), cstr(p['unit']), {'knob':0,'big':1,'box':2,'seg':3,'menu':4}[p['ctl']], ch))
        lines.append('    { %s, %s, %d, %s, %s, %d, { %s } },' % (cstr(m['name']), cstr(m['title']), m['cat'], 'true' if m['nl'] else 'false', cstr(m['desc']), len(m['p']), ', '.join(ps)))
    lines.append('};')
    lines.append('}')
    open(os.path.join(OUT, 'ModuleDefs.inc'), 'w').write('\n'.join(lines) + '\n')

# =========================================================================== PRESETS
PRE = []
def P(genre, artist, char, voice, desc, chain, fx=None, inp=0.0, out=0.0, mix=100):
    PRE.append(dict(genre=genre, artist=artist, char=char, voice=voice, desc=desc, chain=chain, fx=fx or {}, inp=inp, out=out, mix=mix))

def ch(*mods): return list(mods)

exec(open(os.path.join(HERE, 've_presets.py'), encoding='utf-8').read())

LEVELS = {}
lvf = os.path.join(HERE, 've_levels.txt')
if os.path.exists(lvf):
    for line in open(lvf, encoding='utf-8'):
        if '\t' in line:
            k, v = line.rstrip('\n').split('\t'); LEVELS[k] = float(v)

DRIVE = {}
dvf = os.path.join(HERE, 've_drive.txt')
if os.path.exists(dvf):
    for line in open(dvf, encoding='utf-8'):
        if '\t' in line:
            k, v = line.rstrip('\n').split('\t'); DRIVE[k] = float(v)
if 'finalize_chain' in globals():
    for pr in PRE:
        nm = '%s - %s' % (pr['artist'], pr['char'])
        pr['chain'] = finalize_chain(nm, pr['chain'], DRIVE.get(nm, 7.0))
    LEVELS = {}   # en V4 el nivel lo pone el limitador: la salida queda en 0

FX = dict(pon=('fx_pon', 0), pamt=('fx_pamt', 0), key=('fx_key', 0), scale=('fx_scale', 0), form=('fx_form', 0), don=('fx_don', 0),
          dtime=('fx_dtime', 5), dfb=('fx_dfb', 25), dmix=('fx_dmix', 15), ron=('fx_ron', 0), rsize=('fx_rsize', 40), rmix=('fx_rmix', 15),
          bon=('fx_bon', 0), bamt=('fx_bamt', 40), width=('fx_width', 100), dtype=('fx_dtype', 0), rtype=('fx_rtype', 0),
          dtone=('fx_dtone', 4500), rpre=('fx_rpre', 20), rdamp=('fx_rdamp', 4))
DTYPES = ['TAPE','PING PONG','DUCK','MULTI-TAP']; RTYPES = ['PLATE','HALL','ROOM','CHAMBER','SPRING','SHIMMER']
DTIME = ['1/16','1/8T','1/8','1/8D','1/4T','1/4','1/4D','1/2']

def write_presets():
    seen = {}
    lines = ['// generado por tools/ve_gen.py: no editar a mano']
    for pr in PRE:
        name = '%s - %s' % (pr['artist'], pr['char'])
        sig = tuple(t for t, _ in pr['chain'])
        assert sig not in seen, 'cadena repetida: %s y %s' % (name, seen[sig])
        seen[sig] = name
        assert 1 <= len(pr['chain']) <= 16, name
        vals = []
        for si, (tname, over) in enumerate(pr['chain']):
            assert tname in BYNAME, tname
            ti = BYNAME[tname]; m = M[ti]
            vals.append(('s%d_type' % si, ti + 1))
            labels = { p['label']: k for k, p in enumerate(m['p']) }
            mixv, trim, onv = 100, 0, 1
            for key, v in over.items():
                if key == 'mix_': mixv = v; continue
                if key == 'trim_': trim = v; continue
                if key == 'on_': onv = v; continue
                assert key in labels, '%s: %s no tiene %s' % (name, tname, key)
                k = labels[key]
                vals.append(('s%d_p%d' % (si, k + 1), round(to_norm(m['p'][k], v), 6)))
            for k, p in enumerate(m['p']):
                if p['label'] not in over:
                    vals.append(('s%d_p%d' % (si, k + 1), round(to_norm(p, p['ch'][p['d']] if p['kind']=='ch' else p['d']), 6)))
            if mixv != 100: vals.append(('s%d_mix' % si, mixv))
            if trim != 0: vals.append(('s%d_trim' % si, trim))
            vals.append(('s%d_on' % si, onv))
        for k, v in pr['fx'].items():
            pid, _ = FX[k]
            if k == 'key': v = KEYS.index(v) if isinstance(v, str) else v
            if k == 'scale': v = SCALES.index(v) if isinstance(v, str) else v
            if k == 'dtime': v = DTIME.index(v) if isinstance(v, str) else v
            if k == 'dtype': v = DTYPES.index(v) if isinstance(v, str) else v
            if k == 'rtype': v = RTYPES.index(v) if isinstance(v, str) else v
            vals.append((pid, float(v)))
        vals.append(('input', pr['inp']))
        vals.append(('output', pr['out'] + LEVELS.get(name, 0.0)))
        vals.append(('mix', pr['mix']))
        chain_txt = ' > '.join(M[BYNAME[t]]['title'] for t, _ in pr['chain'])
        lines.append('{ %s, %s, %s, %s, %s, %s, %s, { %s } },' % (cstr(pr['genre']), cstr(pr['artist']), cstr(pr['char']), cstr(name), cstr(pr['voice']), cstr(pr['desc']), cstr(chain_txt),
                     ', '.join('{ %s, %s }' % (cstr(a), ff(b)) for a, b in vals)))
    open(os.path.join(OUT, 'Presets.inc'), 'w', encoding='utf-8').write('\n'.join(lines) + '\n')
    man = [dict(genre=p['genre'], name='%s - %s' % (p['artist'], p['char']), voice=p['voice'], chain=[t for t, _ in p['chain']], description=p['desc']) for p in PRE]
    os.makedirs(os.path.join(HERE, '..', 'Documentation'), exist_ok=True)
    json.dump(man, open(os.path.join(HERE, '..', 'Documentation', 'VOCAL_ENGINE_Presets.json'), 'w', encoding='utf-8'), ensure_ascii=False, indent=1)
    print('presets:', len(PRE), 'cadenas unicas:', len(seen))

write_defs()
write_presets()
