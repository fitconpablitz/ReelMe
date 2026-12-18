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
- Possession: Pablo reporto el 2026-12-18 que arriba de 60% el plugin
  queda inutilizable. No basta ampliar el knob de 100% a 200%: hay que
  recalibrar la curva para que 0–100% sea musical (repartir ahi el rango
  util actual ~0–55%) y 100–200% sea la zona extrema (actual 60–100% y
  mas). Remapear tambien los valores de Possession de los presets.
  La nota anterior de llevarlo a 400% queda sustituida por 200% con
  curva recalibrada, salvo que Pablo diga otra cosa.

## Presets

- Falta un preset **Default** (2026-12-18). Pablo iba a especificar como
  debe quedar la seccion de Echo en ese preset; frase incompleta, por
  confirmar valores de Echo del Default.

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
Dolby mismatch, tipo de cinta cassette I/II/IV/Metal,
reverse/freeze delay y modulacion LFO/envolvente.
(Dub Throw, Save/Load y resize UI ya entraron en v0.2.0.)
