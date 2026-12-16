# OPTO — compresor óptico (111)

Compresor óptico estilo LA-2A para FL Studio, Ableton y cualquier DAW con VST3 o AU, con presets para cada pieza de batería y para voces de géneros mainstream.

## Controles

| Control | Qué hace |
|---|---|
| **PEAK REDUCTION** | Cuánto comprime. Subilo hasta que la aguja marque lo que buscás. |
| **GAIN** | Volumen de salida, para recuperar lo que bajó la compresión. |
| **COMPRESS / LIMIT** | Compress = 3:1 suave. Limit = mucho más agresivo. |
| **EMPHASIS** | Hace que el compresor reaccione más a los agudos: controla eses, platillos y voces chillonas. |
| **VELOCIDAD** | 50 = clásico (ataque de 10 ms, release lento). Menos = más rápido (hats, snares, adlibs). Más = más lento y suave. |
| **SC HPF** | El compresor deja de "escuchar" los graves: menos bombeo con kick/808 en buses y voces. |
| **TUBO** | Color de válvula (armónicos pares). |
| **MIX** | Compresión paralela (New York). |

El release es de dos etapas, como una celda óptica real: cuanto más tiempo comprime, más lento suelta.

## Presets

- **Drums:** Kick Punch, Kick Aplastado (Trap), Snare Cuerpo, Snare Crack (Paralelo), Clap, Hi-Hat Control, Hi-Hat Suave, Toms, Overheads, Room Destruido, Percusión, 808 Sostener, Drum Bus Glue
- **Voces:** Pop Lead, Trap Lead, Reggaetón Lead, R&B Suave, Rap Al frente, Rock, Coros/Backs, Adlibs Aplastados, Voz Paralelo

Los presets están calibrados para pistas que pican cerca de **-6 dBFS**. Si tu pista entra más baja, subí PEAK REDUCTION; si entra más alta, bajalo.

## Descargar

- **Windows:** https://github.com/eleukauno/OPTO/raw/main/descargas/OPTO-Windows.zip
- **Mac:** https://github.com/eleukauno/OPTO/raw/main/descargas/OPTO-macOS.zip

Se actualizan solos cada vez que se compila una versión nueva.

## Instalar

- **Windows:** copiá `OPTO.vst3` a `C:\Program Files\Common Files\VST3`
- **Mac:** `OPTO.vst3` → `/Library/Audio/Plug-Ins/VST3` y `OPTO.component` → `/Library/Audio/Plug-Ins/Components`

Después reescaneá los plugins en el DAW.

## Compilar a mano

```
cmake -B build
cmake --build build --config Release
```
