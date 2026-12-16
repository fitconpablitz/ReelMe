# Reel Me — notas v0.3 (Pablo, 2026-12-15)

Notas solamente. No implementar hasta que Pablo lo pida.

## Controles

- Knobs con step de 1 unidad al arrastrar; Speed en steps de 0.1x.
  (Hoy: porcentajes step 0.1 y Speed step 0.01. Valorar valor tecleado
  exacto con decimales, como en KrispyLoops.)
- Selector de velocidad nominal por formato, que hoy no existe:
  Reel 15 / 7.5 / 3.75 ips; Cassette 1⅞ / 3¾ ips; VHS SP / LP / EP;
  Betamax βI / βII / βIII; DAT 48 / 44.1 / 32 kHz. Debe afectar ancho
  de banda, ruido, wow/flutter y saturación, no solo la velocidad.
- Selector de velocidad de Rewind / Fast Forward: 16x / 8x / 4x.
- Possession debe empujar los parámetros hasta 400% para escuchar el
  extremo. Hoy el macro escala profundidades hasta ~2.4x; decidir si el
  knob pasa a 0–400% o si 100% equivale internamente a x4.

## Eco

- Echo Heads con más cabezales (evaluar hasta 8).
- Echo Time de 1 ms a 8 s (hoy 40–1500 ms). En 1 ms entra en territorio
  comb/flanger; en 8 s es loop/dub largo. Requiere buffer de eco mayor.
- Botón Sync para Time y Feedback sincronizados al DAW: Time en
  divisiones (1/16, 1/8, 3/16, 1/4, 3/8, 1/2, 1 compás...); Feedback
  ligado a cuántas repeticiones/decay por compases se quiere.
- Otros delays además de normal y ping-pong a evaluar: reverse delay,
  freeze delay, dub throw, multi-tap rítmico, dotted/triplet, slapback,
  modulated/chorus-flanger, pitch-shifted delay (shimmer/dive),
  granular, ducking delay y tape loop delay.

## Print-through

- Amplificar el efecto EchoPrint/print-through: suena bien. Hoy el
  fantasma llega a ~20% a ±0.38 s. Evaluar rango mayor, balance
  pre/post, distancia ajustable y generaciones repetidas.

## Fuera del plan original (pendiente de decidir)

Loop capture, freeze, scrub manual, splice glitch, MIDI tocable,
Dolby mismatch, tipo de cinta cassette I/II/IV/Metal, dub throw,
reverse/freeze delay, modulación LFO/envolvente, presets de usuario
Save/Load y resize de UI.
