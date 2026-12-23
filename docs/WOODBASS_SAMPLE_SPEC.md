# ZF - WOODBASS: qué está grabado, qué falta y cómo grabarlo

## 1. Qué trae el plugin (grabaciones reales)

Todas son grabaciones reales con licencia **CC0** (dominio público). Van comprimidas en FLAC adentro del plugin, unos 23 MB.

| Set | Instrumento | Articulación | Notas | Capas | Round robin |
|---|---|---|---|---|---|
| UPR1 | Contrabajo Otto Rubner 1958 (D. Smolken) | pizzicato | C1 a A3, 11 notas | 3 (p / m / f) | 4 |
| UPR2 | Contrabajo solo VSCO-2 (Versilian) | pizzicato | 14 notas | 2 | 2 |
| ARC1 | Rubner 1958 | arco, con loop | 11 notas | 3 (p / f / ff) | 2 (arco abajo / arriba) |
| ARC2 | Contrabajo VSCO-2 | arco con vibrato, con loop | 13 notas | 2 | 1 |
| SPIC | Contrabajo VSCO-2 | spiccato | 11 notas | 2 | 2 |
| TREM | Contrabajo VSCO-2 | tremolo, con loop | 8 notas | 2 | 1 |
| CPIZ | Sección de cellos VSCO-2 | pizzicato | 13 notas | 2 | 2 |
| NOIS | Rubner 1958 | slaps, nudillos, golpes de cuerpo, notas apagadas, clicks de dedo | 23 ruidos | – | – |

Entre las notas grabadas el plugin transpone a la muestra más cercana. Nunca transpone más de unos 2 semitonos dentro del rango grabado.

Para regenerar el paquete desde las fuentes: `tools/woodbass_prep_samples.py`.

## 2. Las 50 voces: qué es real y qué no

- **REAL**: es la grabación tal cual, sin cambios de carácter. Son 10 voces: 1, 2, 3, 31, 32, 34, 37, 38, 40 y 41.
- **VOICED**: es una grabación real con EQ, envolvente, capa de ruido real o sub. Sirve para sugerir una variante, por ejemplo cuerdas de tripa, radio o dub. **No** es una grabación de esa variante.
- **PROVISIONAL**: no hay ninguna grabación de ese tipo de instrumento. El plugin usa la fuente real más parecida, con voicing, y lo muestra en la interfaz como **"PROVISIONAL - FALTAN GRABACIONES"**.

### Grabaciones que faltan (voces provisionales)

| # | Voz | Qué hay que grabar |
|---|---|---|
| 13–20 | Fretless (Acoustic, Mwah, Warm, Jazz, Piezo, Dark, Bright, Soft) | Bajo acústico fretless. Notas sueltas con dedos, con y sin "mwah" (cuerdas roundwound sobre diapasón epoxi), slides de ±2 semitonos |
| 21–30 | Bajos acústicos de guitarra (ABG, Piezo DI, Pick, Thumb, Jumbo, Archtop, Parlor, Nylon, Flatwound, Roundwound) | Un ABG por modelo. Dedos, púa y pulgar. Mic + piezo DI grabados al mismo tiempo, en pistas separadas |
| 43 | Guitarrón | Guitarrón mexicano, toque de mariachi (octavas pulsadas) |
| 44 | Bass Balalaika | Balalaika contrabajo, con púa de cuero |
| 45 | Washtub Bass | Washtub con cuerda única. Notas por tensión, de E1 a E2 |
| 46 | Bass Ukulele | U-bass con cuerdas de poliuretano |

Lo que falta en voces que ya son reales:

- Contrabajo con **cuerdas de tripa** (la voz 5 hoy es un voicing).
- **Armónicos naturales** y **ghost notes** grabados de verdad (la voz 39 hoy usa notas reales muy cortas).
- **Slides / legato** grabados. El glide actual cambia el pitch de la muestra.

## 3. Especificación para grabar

- **Formato:** WAV, 48 kHz (o 44,1), 24 bit, mono por micrófono. No normalizar.
- **Notas:** cada 3 semitonos como mínimo, de E1 (MIDI 28) a G3 (MIDI 55). Mejor cromático.
- **Capas de velocidad:** 3 como mínimo (pp, mf, ff). Mejor 4.
- **Round robin:** 4 tomas por nota y capa.
- **Articulaciones:** sustain natural, muted (palm), staccato, slide arriba/abajo (±2 st), ghost, slap (si el instrumento lo permite). En los arcos: sustain con loop de al menos 3 segundos estables.
- **Micrófonos**, cada uno en su propia pista:
  - **CLOSE**: condensador a 15–20 cm del f-hole o de la boca.
  - **ROOM**: par a 2–3 m.
  - **PICKUP**: piezo o magnético, por DI.
- **Silencio:** 0,5 s antes del ataque. Dejar sonar hasta el silencio o hasta 8 s.
- **Ruidos:** 10 tomas de cada uno: tocar el cuerpo, rozar la cuerda, clicks de dedo, soltar la nota.

## 4. Usar tus propias grabaciones en el plugin

En el engranaje, elegí **"Usar mis grabaciones para este bajo (elegir carpeta)..."**. La carpeta queda guardada en la sesión, para esa voz de las 50.

El nombre de cada archivo define cómo se usa: `<nota>[_v1..v4][_rr1..rr4][_arco]`

```
E1.wav            E1, capa 1, toma 1
F#2_v3_rr2.wav    F#2, capa 3, toma 2
Bb1_v2.flac       Bb1, capa 2
A1_arco.wav       nota de arco (articulación BOWED)
```

Con grabaciones propias cargadas, la interfaz muestra **"TUS GRABACIONES (n)"** en lugar de "PROVISIONAL".
