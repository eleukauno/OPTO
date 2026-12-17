# ZEROFIVE — suite de plugins (zerofive)

Veinticinco plugins VST3 / AU para FL Studio, Ableton y cualquier DAW, con estética blanco y negro, presets de fábrica, presets de usuario, comparación A/B y ventana de tamaño libre: arrastrá la esquina de abajo a la derecha (60 % a 200 %), o elegí un tamaño en el menú **...**.

| Plugin | Qué es |
|---|---|
| **ZF - FASTVOCALCONTROL** | Rider automático de volumen de voz |
| **ZF - REALVOCALCOMP** | Compresor de voz de pocos controles (gate + comp + gain) |
| **ZF - SOUTHSIDECOMP** | Compresor completo de 8 estilos con sidechain y oversampling (consola vintage negra) |
| **ZF - HUSTLERSDISTORSION** | Saturación analógica de 5 estilos |
| **ZF - HUSTLEQUALIZER** | EQ gráfico de 10 bandas con Q proporcional, filtros, transformador y VUs (une el viejo CLEANVOCALEQ y el viejo HUSTLEQUALIZER) |
| **ZF - CLEANVOCALEQ** | EQ paramétrico de 6 bandas en blanco y negro: espectro, BELL/SHELF/HP/LP/NOTCH/BP, bandas dinámicas, mid/side y módulo PUSH |
| **ZF - SATUNIQUE** | Saturador multibanda con FOCUS para elegir qué frecuencias se ensucian, con espectro de entrada y salida (rojo y negro) |
| **ZF - MULTIPLEMODULE** | Channel strip modular: PRE, GATE, COMP, EQ, SAT y OUT en el orden que elijas (rojo y negro) |
| **ZF - JADECHOIR** | Multi-efecto para coros: dobles, armonías, chorus, filtro, delay, reverb y duck, con 40 presets (jade y negro) |
| **ZF - NEBULA** | Multi-efecto creativo: glitch sincronizado, nube granular y color retro, con 40 presets (violeta y azul) |
| **ZF - TURNTABLIST** | Scratch con técnicas reales (baby, chirp, transform, flares, crab, tear, scribble, stab...) sincronizado al tempo o a mano con plato y crossfader (bordó y negro) |
| **ZF - DUSTMACHINE** | Sistema de degradación de doble sampler: dos motores digitales, polvo analógico, performance FX, granular, resampleo interno, motion y morph (rack negro y naranja) |
| **ZF - REVERSEVERB** | Reverb al revés que entra antes de la voz; pantalla con la onda y selección con rejilla para elegir qué parte la alimenta (30 presets) |
| **ZF - SNAREBUILD** | Suma cuerpo, cuerdas, clap y room corto a cualquier snare o clap |
| **ZF - FILTERSWEEP** | Filtro (LP/HP/BP/NOTCH/PEAK/SHELF, 12–48 dB) + automatización SWEEP/LFO/ENV/SEQ con curva editable, se repite cada 4/8/16/32 compases |
| **ZF - DARKVERB** | Reverb oscura de 8 líneas con drive, ducking y freeze |
| **ZF - HATROLLER** | Rolls de hi-hat de trap (1/16 a 1/64, tresillos) con rampa de afinación y volumen |
| **ZF - DUSTKEYS** | Detecta nota, acorde y tonalidad del sample |
| **ZF - DRUMLESSBOX** | Batería fantasma: ducking rítmico, ataques saturados y sub que marca el tempo |
| **ZFIVECHOPPER** (antes CHOPSHOP) | Chopea el loop solo y sin retraso, pegado al compás; casillas editables, color de entrada, comp, EQ y 6 colores de tema (50 presets) |
| **ZF - CRATEDIGGER** | Suena a sampleado de disco: época, wow, crackle, hiss, bits y mono |
| **ZF - VINTAGEKEYS** *(instrumento)* | Rhodes, wurli, órgano y clav de los 70 con trémolo y suciedad (100 presets) |
| **ZF - DUSTPAD** *(instrumento)* | Pads sucios de cinta, wow, ruido y filtro oscuro (30 presets) |
| **ZF - REESEBASS** *(instrumento)* | Bajo reese con glide, sub, filtro y distorsión (40 presets) |
| **ZF - CHORDMACHINE** *(instrumento)* | Una tecla = un acorde, fijo o de la tonalidad, con voicings y strum; manda MIDI y tiene sonido propio |

## Novedades v1.4.1

- **REVERSEVERB:** botón **ARRASTRAR** para llevar la succión al playlist del DAW. Arma un WAV con la reverb al revés de la parte elegida que termina justo donde arranca esa parte (con la voz incluida, o solo la reverb con **SOLO REVERB**). Un clic sin arrastrar lo guarda en `Documentos/zerofive/ReverseVerb Renders` y abre la carpeta. Hace falta que el proyecto haya sonado una vuelta completa de la pantalla.
- **ZFIVECHOPPER:** ya no satura (drive y tape compensados, limitador de salida, anti-click) y el VU marca bien.

## Novedades v1.4.0

- **ZFIVECHOPPER** (antes CHOPSHOP): el chop ya no va un compás atrasado. Cada casilla toca un slice que ya sonó en el mismo compás (o, si todavía no sonó, el del compás anterior), así queda en tempo desde el primer compás. Interfaz nueva, modo MANUAL (clic en una casilla para elegir qué slice suena y sus efectos), INPUT/HPF/LPF/DRIVE/TAPE, COMP y EQ, tema AZUL/ROJO/MARRON/NARANJA/ROSA/VIOLETA y 50 presets. Borrá el `ZF - CHOPSHOP.vst3` viejo.
- **REVERSEVERB:** pantalla con la onda de lo que suena (1 a 8 compases) y selección con rejilla (1/4, 1/8, 1/16, 1 compás) para elegir qué parte alimenta la reverb; modos REVERSE, GATE, TAIL e INFINITE; 30 presets.
- **FILTERSWEEP:** filtro y automatización juntos, curva de 4 puntos, repetición cada 4/8/16/32 compases para dejarlo siempre prendido; 25 presets.
- **CLEANVOCALEQ nuevo** (el viejo sigue en LEGACY): 6 bandas con tipo de filtro, canal (STEREO/MID/SIDE/LEFT/RIGHT), modo dinámico y PUSH (TUBE/TAPE/CONSOLE/IRON + AIR).
- **SATUNIQUE:** espectro de entrada y salida en la pantalla; los cortes de bandas y la campana de FOCUS se arrastran con el mouse.

## Novedades v1.3.0

- 13 plugins nuevos (9 efectos y 4 instrumentos), todos con ventana escalable.

## Novedades v1.2.0

- **HUSTLEQUALIZER nuevo:** EQ gráfico de 10 bandas (31 Hz a 16 kHz) con faders, Q proporcional, shelves opcionales en las puntas, HPF/LPF, polaridad, color de transformador y VUs de entrada y salida. 31 presets.
- **CLEANVOCALEQ y el HUSTLEQUALIZER viejo** pasan a **LEGACY** (`ZF - CLEANVOCALEQ LEGACY`, `ZF - HUSTLEQUALIZER LEGACY`). Si los usaste en proyectos, instalá `ZF-Legacy-Windows.zip` y abren igual que antes.
- **MULTIPLEMODULE:** interfaz nueva (barra lateral, cadena con íconos, curva de EQ con puntos que se arrastran, tipografía serif) y saturación **TRANS** (transformador).
- **SOUTHSIDECOMP:** interfaz vintage: frente negro envejecido, orejas de rack, perillas de baquelita con escala 0–10, dos VU grandes y lámpara piloto.

## Novedades v1.1.0

- **NEBULA:** 100 presets nuevos (voces, drums, glitch, granular, retro, distorsión, movimiento, espacios, transiciones, experimentales) y fondo violeta oscuro.
- **SATUNIQUE:** 45 presets por instrumento: 10 voces, 10 piano y guitarra, 10 bajo, 10 batería, 5 buses.
- **DUSTMACHINE:** control maestro de ruido (NOISE MASTER y NOISE OFF) que baja todo el ruido de la cadena a la vez, colores azul oscuro y naranja oscuro con textura sucia, y 20 presets más (60 en total).
- **HUSTLERSDISTORSION:** 35 presets nuevos, todos pensados para usar en mezcla.
- **Todos:** tipografía propia (Barlow Condensed + Share Tech Mono) y botones de deshacer/rehacer.

## Descargar

**Pack completo (Windows):** https://github.com/eleukauno/OPTO/raw/zerofive/descargas/ZEROFIVE-Bundle-Windows.zip

**Por separado:** `https://github.com/eleukauno/OPTO/raw/zerofive/descargas/ZF-<Plugin>-Windows.zip` (por ejemplo `ZF-Satunique-Windows.zip`).

Por ahora solo se compila Windows.

Se actualizan solos cada vez que se compila una versión nueva.

## Instalar

- **Windows:** copiá los `.vst3` a `C:\Program Files\Common Files\VST3`
- **Mac:** los `.vst3` a `/Library/Audio/Plug-Ins/VST3` y los `.component` a `/Library/Audio/Plug-Ins/Components`

Después reescaneá los plugins en el DAW. Aparecen bajo el fabricante **zerofive**.

## En todos los plugins

- **Presets:** menú desplegable con categorías, flechas `<` `>`, **SAVE** para guardar los tuyos (quedan en la sección USUARIO).
- **Deshacer / rehacer:** las flechas ↶ ↷ del encabezado.
- **A / B:** compará dos ajustes; **A>B** copia el actual al otro slot.
- **Tamaño:** arrastrá la esquina de abajo a la derecha; la proporción se mantiene y el tamaño queda guardado en el proyecto.
- **...**: tamaños fijos (75 % a 200 %), borrar presets de usuario, abrir la carpeta de presets, volver todo a default.
- Doble click en una perilla: vuelve a su valor por defecto. Ctrl/Cmd + arrastrar: ajuste fino.

---

## ZF - FASTVOCALCONTROL

![](capturas/fastvocalcontrol.png)

Mueve un fader invisible para que la voz quede siempre en el **TARGET**, sin comprimir ni aplastar transitorios. Ponelo **antes** del compresor.

| Control | Qué hace |
|---|---|
| **TARGET** | Nivel al que querés llevar la voz. |
| **RANGE LOW / HIGH** | Cuánto puede bajar y cuánto puede subir como máximo. |
| **VOCAL SENS** | Por debajo de este nivel considera que no hay voz y deja el fader quieto. |
| **MUSIC SENS** | Con la música en el sidechain, sube el target cuando la música viene más fuerte. |
| **BREATH DUCK** | Baja respiros y ruido entre frases. |
| **ATTACK / RELEASE / HOLD** | Velocidad para bajar, para subir, y cuánto espera antes de moverse. |
| **SPEED** | SLOW / MID / FAST (preajustes) o CUSTOM (usa attack y release). |
| **DETECTOR HPF / LPF** | Qué parte del espectro escucha el detector. |
| **LOOKAHEAD** | Anticipa las sílabas (agrega latencia, el DAW la compensa). |
| **DETECTOR** | RMS, PEAK o LUFS (más parecido al oído). |
| **RIDE** | Apagado = el fader queda en 0 dB. |

## ZF - REALVOCALCOMP

![](capturas/realvocalcomp.png)

Compresor de voz rápido de usar: bajás **COMP** y la voz se planta adelante. El volumen se compensa solo, y un limitador final evita que pase el techo.

| Control | Qué hace |
|---|---|
| **GATE** | Expansor/gate para limpiar ruido (en -80 = apagado). |
| **COMP** | Cuánto comprime. El makeup es automático. |
| **GAIN** | Volumen de salida. |
| **MODE** | SMOOTH, TIGHT, HARD o VINTAGE (ratio, rodilla y tiempos). |
| **DE-ESS / ESS FREQ** | De-esser integrado. |
| **LOW CUT** | Filtro de graves (en 20 Hz = apagado). |
| **WARMTH** | Saturación de válvula. |
| **MIX** | Compresión paralela. |
| **CEILING / LIMITER** | Techo del limitador final. |
| **AUTO GAIN** | Makeup automático encendido o apagado. |

## ZF - CLEANVOCALEQ

![](capturas/cleanvocaleq.png)

Channel strip de consola con curva de EQ en vivo.

| Sección | Controles |
|---|---|
| **Filtros** | HPF 16–350 Hz (18 dB/oct), LPF 22–3 kHz (12 dB/oct). En el extremo = OFF. |
| **LF** | Gain ±15 dB, Freq 30–450 Hz, BELL (campana en lugar de shelf). |
| **LMF / HMF** | Gain ±15 dB, Freq (200 Hz–2.5 kHz / 600 Hz–7 kHz), Q 0.5–2.5. |
| **HF** | Gain ±15 dB, Freq 1.5–16 kHz, BELL. |
| **Curve** | **E BROWN**: Q fijo, más suave. **G BLACK**: el Q se angosta cuando subís la ganancia y los shelves tienen un pequeño rebote. |
| **Compresor** | Ratio 1:1 a ∞, Threshold, Release, FAST ATK (si no, ataque automático según el programa). |
| **Gate / Expansor** | Range, Threshold, Release, modo EXP o GATE, FAST. |
| **Canal** | Input, Analog (color de consola), Output, Phase, Routing: EQ > DYN, DYN > EQ o SPLIT (filtros antes de la dinámica). |

## ZF - SOUTHSIDECOMP

![](capturas/southsidecomp.png)

Compresor para todo: voces, drums, buses y master. La pantalla muestra la entrada, la salida y la reducción en el tiempo, más la curva de transferencia.

| Control | Qué hace |
|---|---|
| **STYLE** | CLEAN, CLASSIC (feedback), OPTO, VOCAL, MASTER, BUS, PUNCH, PUMP. |
| **THRESHOLD / RATIO / KNEE / RANGE** | Umbral, relación (hasta ∞), rodilla (0–72 dB) y reducción máxima. |
| **ATTACK / RELEASE / HOLD** | 0.005–250 ms, 10–2500 ms, 0–500 ms. |
| **LOOKAHEAD** | Hasta 20 ms. |
| **AUTO REL** | Release que se adapta al material. |
| **SIDECHAIN** | SC Low Cut, SC High Cut, Stereo Link, EXT SC (entrada externa), SC LISTEN. |
| **CHANNELS** | STEREO, MID o SIDE. |
| **GAIN / AUTO GAIN** | Makeup manual o automático. |
| **DRY/WET** | Compresión paralela. |
| **SATURATE** | Saturación suave después de la compresión. |
| **OUTPUT** | Volumen final. |
| **OVERSAMPLE** | OFF, 2X, 4X. |

## ZF - HUSTLERSDISTORSION

![](capturas/hustlersdistorsion.png)

Saturación con carácter: desde calidez de cinta hasta destrucción total.

| Control | Qué hace |
|---|---|
| **DRIVE** | 0 a 10 (hasta +42 dB de empuje). |
| **STYLE** | TAPE (redonda), CONSOLE (dura, con brillo), IRON (transformador, graves gordos), TUBE (válvula asimétrica), SCREAM (agresiva). |
| **PUNISH** | +20 dB extra de drive. |
| **BIAS** | Asimetría: más armónicos pares. |
| **LOW CUT + THUMP** | Corte de graves; THUMP agrega una resonancia en el corte. |
| **HIGH CUT + STEEP** | Corte de agudos; STEEP lo hace de 24 dB/oct. |
| **TONE** | Inclinación del tono: oscuro ↔ brillante. |
| **AUTO** | Iguala el volumen de salida con el de entrada. |
| **MIX** | Saturación paralela. |
| **OVERSAMPLE** | OFF, 2X, 4X, 8X (menos aliasing con drive alto). |

## ZF - HUSTLEQUALIZER

![](capturas/hustlequalizer.png)

EQ gráfico de 10 bandas con color analógico. Une el CLEANVOCALEQ y el HUSTLEQUALIZER viejos en uno solo.

| Control | Qué hace |
|---|---|
| **Faders 31 – 16K** | ±12 dB por banda. El Q es proporcional: cuanto más subís o bajás, más angosta la campana. Doble clic vuelve a 0, Shift para ajuste fino. |
| **LOW SHELF / HIGH SHELF** | Las bandas de 31 Hz y 16 kHz pasan a shelf. |
| **HPF / LPF** | Filtros de 12 dB/oct (al mínimo / máximo quedan apagados). |
| **INPUT / POLARITY** | Ganancia de entrada e inversión de fase. |
| **COLOR + ANALOG** | Etapa de salida con transformador: armónicos pares, un poco más de peso abajo y aire redondeado. El color no sube el volumen. |
| **EQ IN** | Apaga el EQ y deja solo el color, para comparar. |
| **OUTPUT / OVERSAMPLE** | Salida y oversampling. |

## ZF - SATUNIQUE

![](capturas/satunique.png)

Saturador de 4 modelos con selección de frecuencias.

| Control | Qué hace |
|---|---|
| **DRIVE / MODEL / CHARACTER** | Cuánto satura, modelo (CONSOLE, VALVE, TAPE, IRON) y carácter (− impares, + pares). |
| **LOW / MID, MID / HIGH** | Dónde se dividen las 3 bandas. |
| **LOW / MID / HIGH DRIVE** | Saturación extra (o menos) en cada banda. |
| **LOW / MID / HIGH LEVEL** | Volumen de cada banda después de saturar. |
| **FOCUS FREQ / WIDTH / DRIVE** | Elegí una zona exacta del espectro y ensuciala más. |
| **LOWS / HIGHS** | Tono final. |
| **MIX / OUTPUT / AUTO GAIN / OVERSAMPLE** | Hasta 8x. |

## ZF - MULTIPLEMODULE

![](capturas/multiplemodule.png)

Channel strip completo. PRE va siempre primero y OUT siempre último; los 4 del medio van en el orden que elijas en los selectores de la pantalla.

| Módulo | Controles |
|---|---|
| **PRE** | Pre Gain, Pre HPF, Iron (transformador), Phase. |
| **GATE** | Threshold, Range, Release, On. |
| **COMP** | Threshold, Ratio, Attack, Release, Makeup, Mix (paralelo), Style (VCA, OPTO, FET), On. |
| **EQ** | Low y High shelf, Low Mid y High Mid campana, con su frecuencia. On. |
| **SAT** | Drive, Mix, Type (TAPE, TUBE, DIODE), On. |
| **OUT** | Width (0–200 %), Output, Oversample. |

## ZF - JADECHOIR

![](capturas/jadechoir.png)

Todo lo que un coro necesita en un solo plugin. La pantalla muestra dónde queda cada voz: los dobles a los costados, las armonías arriba o abajo según la nota, y el halo de la reverb y el delay.

| Sección | Controles |
|---|---|
| **DOBLES** | Voices (1–6), Detune (cents), Spread (retardo entre voces), Width, Level. |
| **ARMONIAS** | Voice A y Voice B en semitonos (−24 a +24), Level, Width. |
| **CHORUS** | Rate, Depth, Mix. |
| **FILTRO** | Low Cut, High Cut, Drive. |
| **DELAY** | Time, Feedback, Tone, Mix, Ping-Pong. |
| **REVERB** | Size, Damping, Pre-Delay, Mix. |
| **SALIDA** | Duck (baja los efectos mientras canta y los deja crecer entre frases), Width, Dry, Wet, Output. |

40 presets en 6 categorías: Dobles, Armonías, Modulación, Espacios, Texturas y Mezcla. Las armonías suben la voz completa un intervalo fijo (no siguen la tonalidad).

## ZF - NEBULA

![](capturas/nebula.png)

Glitch, granular y color retro en un solo plugin. Orden: GLITCH → GRAIN → COLOR → FILTER → SPACE → salida.

| Sección | Controles |
|---|---|
| **GLITCH** | Division (1/2 a 1/32, con tresillos, sigue el tempo del DAW), Probability, y cuánto aparece cada efecto: Stutter, Reverse, Gate y Tape Stop. Repeats y Mix. |
| **GRAIN** | Nube granular: Size, Density, Pitch, Pitch Rand, Scatter (qué tan atrás busca), Grain Rev, Feedback (shimmer y texturas que se acumulan), Spread y Mix. |
| **COLOR** | Wobble (wow y flutter), Bits y Downsample (digital), Distortion con 4 tipos (WARM, FUZZ, FOLD, RECT), Magnetic (cinta gastada con caídas), Noise y Crackle (vinilo). |
| **FILTER** | OFF, LP, HP o BP con Cutoff, Resonance y LFO (Rate y Depth). |
| **SALIDA** | Space (reverb) y Space Size, **Chaos** (escala toda la aleatoriedad junta), Width, Mix y Output. |

40 presets en 7 categorías: Glitch, Granular, Retro, Distorsión, Movimiento, Espacio y Caos. La pantalla muestra cada grano como una estrella (posición = paneo, altura = pitch) y el nombre de cada glitch cuando sucede.

## ZF - DUSTMACHINE

![](capturas/dustmachine.png)

Procesador creativo para samples, drums, melodías y voces: desde una degradación tibia y sutil hasta destrucción total. Cuatro pestañas:

**DEGRADATION**
| Sección | Controles |
|---|---|
| **ENGINE A / ENGINE B** | Bits (1–24), Sample Rate (500 Hz – 48 kHz), Aliasing (cuánto se deja pasar sin filtro antialias), Jitter (reloj inestable), Quantize (cuantización no lineal, más grano en lo suave), Noise, DAC (perfiles ficticios: CLEAN, MK-12, S-26, CRUNCH-8, TOY-4, VHS, cada uno con su filtro de reconstrucción, color e inestabilidad). |
| **DUAL ENGINE** | Routing SERIAL, PARALLEL o MID/SIDE (A al centro, B a los costados), Balance, A Mix, B Mix, **Generations** (pasa la señal 1 a 4 veces por los motores, como samplear un sample), Input Drive, Output Drive. |
| **ANALOG DUST** | Drive, Saturation, Wow, Flutter, Noise (hiss), Crackle, Tape Comp, Low Freq, High Freq, Stereo Degradation. |

**EXPERIMENTAL** (activo en MODE 02)
| Sección | Controles |
|---|---|
| **PERFORMANCE FX** | LOOPER, STUTTER, SCATTER (al azar), REVERSE, TAPE STOP, PITCH DROP, GATE, FREEZE. Division (1/1 a 1/32, sigue el tempo del DAW), Scatter (probabilidad), Repeat Len, Gate Len, Pitch, Randomness, Feedback, Mix. |
| **SAMPLE MANIPULATION** | Granular: Size, Density, Position, Pitch, Random, Reverse, **Speed** (time stretch: 100 % sigue la entrada, menos la estira, 0 la congela), Mix. |
| **RESAMPLING ENGINE** | **RESAMPLE** graba la salida procesada (1, 2 o 4 compases). **PLAY BUFFER** la vuelve a meter en la entrada para degradarla otra vez (nueva generación). REVERSE, LAYER (graba encima) y Buffer Mix. **EXPORT WAV** guarda el buffer en `Documentos/zerofive/DustMachine`. |

**SPACE / MASTER**: eco oscuro, reverb oscura, chorus lo-fi, resonador, ancho; filtros PRE y POST (LP, HP, BP, NOTCH); transitorios (Attack, Sustain); estéreo (a mono, offset entre canales, balance L/R); Input, Output, Global Mix, Analog Drift, Oversample (hasta 8x), Limiter y Bypass.

**MOTION / MORPH**
- **Motion Recording:** activá RECORD MOTION, mové el filtro POST, el sample rate del motor A y el drive, y apagalo. Con PLAY MOTION se repiten esos movimientos en loop (1, 2 o 4 compases, sincronizado al DAW).
- **Preset Morph:** elegí dos presets y pasá de uno al otro con la perilla MORPH.
- **Intelligent Randomizer:** el botón **RANDOMIZE** de la pantalla genera un ajuste al azar pero musical, con intensidad SUBTLE, MEDIUM o EXTREME (solo el extremo puede destruir el sonido).

40 presets, entre ellos DIRTY BOOMBAP, SOUL DEGRADATION, MEMPHIS TAPE, WESTSIDE DUST, DARK R&B, TRAP GLITCH, VINTAGE KEYS, DUSTY DRUMS, OLD SAMPLER, BROKEN CASSETTE, DARK TEXTURES y VHS MEMORY.

## ZF - TURNTABLIST

![](capturas/turntablist.png)

Graba el audio que le entra en un vinilo virtual y lo scratchea con las curvas de mano y de crossfader de cada técnica.

| Sección | Controles |
|---|---|
| **TECNICA** | BABY, FORWARD, BACKWARD, CHIRP, TRANSFORM, FLARE 1-CLICK, FLARE 2-CLICK, ORBIT, CRAB, TEAR, SCRIBBLE, STAB, DRAG, RELEASE, COMBO RANDOM (cambia de técnica en cada golpe) y MANUAL. |
| **RITMO** | Stroke (cuánto recorre el disco en cada golpe), Rate (1/2 a 1/16T, sigue el tempo del DAW), Scratch On. |
| **VINILO** | Cue Offset (dónde empieza el sonido que se scratchea, hacia atrás desde el momento de captura), Capture (HOLD = queda fijo, o recaptura cada 1, 2 o 4 compases), CAPTURE NOW. |
| **MANOS** | Humanize (golpes y tiempos imperfectos), Platter Mass (inercia del plato), Fader Cut-In (qué tan seco corta el crossfader), Hamster (fader invertido). |
| **CUANDO** | ALWAYS, BEAT 4 (último tiempo de cada compás), BAR 2 (compás por medio), BAR 4 (último compás de cada 4). Duck Dry baja la pista mientras suena el scratch. |
| **SONIDO** | Needle Tone (la púa se opaca cuando el disco va lento), Vinyl Noise, Crackle, Mixer Drive, Tone. |
| **SALIDA** | Scratch Level, Dry Level, Output. |

**Modo MANUAL:** arrastrá el disco con el mouse (una vuelta = 1,8 segundos, como a 33 rpm) y mové el crossfader de la pantalla. El crossfader también se puede automatizar desde el DAW.

**Consejo:** poné el plugin en el canal de la voz o del sample que querés rayar, con Dry Level al 100 % y "When" en BEAT 4 o BAR 4 para que los scratches aparezcan como fills.

---

## Compilar a mano

```
cmake -B build
cmake --build build --config Release
```

Test interno (procesa señales con cada preset y genera las capturas):

```
cmake -B build -DZF_BUILD_TESTS=ON
cmake --build build --target ZFTest
```
