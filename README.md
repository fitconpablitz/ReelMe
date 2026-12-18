# HBN Reel Me v0.3.1

Primer build de la máquina de cinta híbrida: emulación realista +
transporte creativo imposible.

## Concepto

- Buffer circular de **60 segundos** que graba siempre.
- Formatos: **Reel, Cassette, VHS Hi-Fi, VHS Lo-Fi, Microcassette, Betamax, 8-Track y DAT**.
- Transporte: **Play, Stop, Rewind, Fast Forward, Reverse, Return Live y Reset**. Return Live regresa con inercia musical; Reset borra la caché de cinta/eco/pitch y vuelve al vivo de inmediato.
- Al alcanzar el borde en vivo reproduciendo más rápido que 1x, la cabeza
  **salta hacia atrás** la cantidad de compases de **Jump Back**
  (4 por defecto, usando el BPM del DAW) con un empalme de 256 muestras.
- **Possession** es el macro maestro: en 0% la UI y el sonido son vintage
  y fieles; en 100% la máquina está poseída (más wow/flutter/wobble,
  dropouts, saturación, pérdida de agudos y transporte extremo).
  Reality = 100 − Possession.
- Pitch shifter granular independiente (−24 a +24 st) + armonía.
- Tape echo multi-cabeza (1–4 cabezas) con feedback degradado y ping-pong.
- Daño: hiss, hum, crackle, dropouts, print-through, crosstalk y
  tracking VHS.

## Compilar en Mac

```bash
cmake -S . -B build -G "Unix Makefiles" -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

El VST3 queda en
`build/HBNReelMe_artefacts/Release/VST3/HBN Reel Me.vst3`.
Cópialo a `~/Library/Audio/Plug-Ins/VST3/` y reescanea en tu DAW.
Si macOS lo bloquea: `xattr -cr "HBN Reel Me.vst3"`.

Identidad: bundle `com.pablorojas.hbnreelme`, PLUGIN_CODE `RLME`,
manufacturer `Prbl`. Coexiste con FeelVerb, RevMix2 y KrispyLoops.

## Pruebas locales

```bash
cmake -S . -B build -G "Unix Makefiles" -DCMAKE_BUILD_TYPE=Release -DHBN_REELME_TESTS=ON
cmake --build build --config Release
./build/HBNReelMeTests_artefacts/Release/HBNReelMeTests
./build/HBNReelMeTests_artefacts/Release/HBNReelMeTests --screenshot design-review/ui-v0.1.0.png 35
```

- **Master Mix** junto a Speed, antes del limitador.
- **Dub Throw**: botón momentáneo que lanza la señal al eco con envío, feedback y mix reforzados durante dos tiempos de eco.
- **Save/Load** de presets de usuario (`.reelmepreset`) en Documentos/Reel Me Presets.
- **Resize UI** con proporción fija 1180×700 (940×558 a 1600×950).
- **Warm Limiter** fuerte y cálido al final de la cadena, con saturación
  suave, envolvente estéreo enlazada y techo de 0.97.

## Notas v0.3.1

- Latencia reportada: 120 ms (distancia inicial al borde en vivo).
- El pitch shifter es granular de dos granos: carácter lo-fi intencional,
  no transparente.
- Pendiente para v0.3: loop capture, scrub manual, freeze, splice glitch,
  sincronía de eco al tempo y control MIDI.

## Notas v0.3.1
- Preset **Default** con Echo Mix en 0%.
- Echo Heads 1–8, Echo Time 1 ms–8 s, Sync de Time (divisiones) y
  Feedback (decay por compases) con el DAW.
- Delay modes: Normal, Ping-Pong, Reverse, Freeze, Dub, Multi-Tap,
  Pitch Shift, Granular, Ducking y Slapback.
- Knobs en steps de 1 unidad; Speed en steps de 0.1x.
- Selector de velocidad nominal por formato y de Rewind/FF 4x/8x/16x.
- EchoPrint/print-through amplificado.
- Possession 0–200% recalibrado: 0–100% musical, 100–200% extremo.
- v0.3.1: un solo ECHO SYNC encadena Time y Feedback; con SYNC el knob
  Time pasa a DIVISION y Feedback a DECAY en compases. Delay Mode es un
  knob de la seccion Echo, sin selector aparte.
