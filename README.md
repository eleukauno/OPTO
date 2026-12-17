# OPTO — compresor óptico (111)

Compresor óptico estilo LA-2A para FL Studio, Ableton y cualquier DAW con VST3 o AU, con presets para cada pieza de batería y para voces de géneros mainstream.

## Novedades v2.0

- Interfaz nueva de hardware: panel blanco gastado, VU grande al centro, PEAK REDUCTION y GAIN a los costados.
- **Seis colores:** CLARO, INVERT (negro con perillas blancas), AZUL, BORDO, NARANJA y JADE, con los botones de arriba a la derecha. Se guarda con el proyecto.
- **Ventana escalable:** arrastrá la esquina de abajo a la derecha (60 % a 200 %).
- Nuevos: **MODE** (PURE / CLASSIC / FAST), **ATTACK**, **RELEASE**, **SMOOTH** y **OVERSAMPLING** (OFF / 2x / 4x).
- Los proyectos viejos abren igual: los controles nuevos arrancan en el sonido clásico.

![](capturas/opto.png)
![](capturas/opto_invertido.png)
![](capturas/opto_azul.png)
![](capturas/opto_bordo.png)
![](capturas/opto_naranja.png)
![](capturas/opto_jade.png)

## Controles

| Control | Qué hace |
|---|---|
| **PEAK REDUCTION** | Cuánto comprime. Subilo hasta que la aguja marque lo que buscás. |
| **GAIN** | Volumen de salida, para recuperar lo que bajó la compresión. |
| **COMP / LIMIT** | Comp = 3:1 suave. Limit = mucho más agresivo. |
| **MODE** | PURE = limpio, sin válvula y más suave. CLASSIC = el opto de siempre. FAST = ataque y release rápidos, casi sin memoria (drums, adlibs). |
| **ATTACK / RELEASE** | Multiplican los tiempos de la celda (x0.25 a x4). En el medio, x1.0. |
| **SMOOTH** | Rodilla más abierta y detector más lento: compresión más pareja e invisible. |
| **PRESENCE** | Hace que el compresor reaccione más a los agudos: controla eses, platillos y voces chillonas. |
| **MIX** | Compresión paralela (New York). |
| **TUBE** | Color de válvula (armónicos pares). |
| **SC HPF** | El compresor deja de "escuchar" los graves: menos bombeo con kick/808 en buses y voces. |
| **SPEED** | Velocidad general. 50 = clásico (ataque de 10 ms, release lento). |
| **OVERSAMPLING** | OFF, 2x (como antes) o 4x. |
| **VU** | Tocalo para pasar de reducción de ganancia (GR) a nivel de salida (OUT). |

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
