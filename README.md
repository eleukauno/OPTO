# ZEROFIVE — suite de plugins de voz (zerofive)

Cinco plugins VST3 / AU para FL Studio, Ableton y cualquier DAW, con estética blanco y negro, presets de fábrica, presets de usuario, comparación A/B y ventana escalable (75 % a 150 %).

| Plugin | Qué es |
|---|---|
| **ZF - FASTVOCALCONTROL** | Rider automático de volumen de voz |
| **ZF - REALVOCALCOMP** | Compresor de voz de pocos controles (gate + comp + gain) |
| **ZF - CLEANVOCALEQ** | Channel strip de consola: filtros, EQ de 4 bandas, compresor y gate |
| **ZF - SOUTHSIDECOMP** | Compresor completo de 8 estilos con sidechain y oversampling |
| **ZF - HUSTLERSDISTORSION** | Saturación analógica de 5 estilos |

## Descargar

**Pack completo (los 5):**
- **Windows:** https://github.com/eleukauno/OPTO/raw/zerofive/descargas/ZEROFIVE-Bundle-Windows.zip
- **Mac:** https://github.com/eleukauno/OPTO/raw/zerofive/descargas/ZEROFIVE-Bundle-macOS.zip

**Por separado:** `descargas/ZF-<Plugin>-Windows.zip` o `-macOS.zip` (por ejemplo `ZF-SouthsideComp-Windows.zip`).

Se actualizan solos cada vez que se compila una versión nueva.

## Instalar

- **Windows:** copiá los `.vst3` a `C:\Program Files\Common Files\VST3`
- **Mac:** los `.vst3` a `/Library/Audio/Plug-Ins/VST3` y los `.component` a `/Library/Audio/Plug-Ins/Components`

Después reescaneá los plugins en el DAW. Aparecen bajo el fabricante **zerofive**.

## En todos los plugins

- **Presets:** menú desplegable con categorías, flechas `<` `>`, **SAVE** para guardar los tuyos (quedan en la sección USUARIO).
- **A / B:** compará dos ajustes; **A>B** copia el actual al otro slot.
- **...**: tamaño de la ventana, borrar presets de usuario, abrir la carpeta de presets, volver todo a default.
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
