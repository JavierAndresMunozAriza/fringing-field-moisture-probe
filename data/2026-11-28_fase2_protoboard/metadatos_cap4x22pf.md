# Fase 2: paso de 4 × 22 pF (nominal 88 pF)

- Fecha: 2026-11-28. Mismo montaje, con Cc1, Cc2 y Cc3 en paralelo con C_prueba.
- `cap4x22pf_nominal88_r1.csv`: 103 lecturas. Capacitancia nominal 88 pF; **sin medir con LCR**.
- Resultado (media): sonda 130.82 kHz, periodo 7644.4 ns, 5733 ppm de desviación; referencia 915.72 kHz, 5758 ppm.
- Estructura de la captura: en los primeros ~12 s las dos frecuencias estuvieron más bajas (129.6 kHz y 907 kHz) y muy variables; después se estabilizaron (131.05 kHz y 917.3 kHz, 224 a 630 ppm). La correlación sonda-referencia es 1.000 y la **razón sonda/referencia** varía solo 152 ppm: perturbación común a los dos osciladores (alimentación o temperatura; sin confirmar). La mediana del periodo (7630.9 ns) casi no cambia al descartar los primeros 20 datos (7629.3 ns).
- Medianas del periodo de la sonda: 1906.4, 3907.3, 5831.2 y 7630.9 ns (22, 44, 66, 88 pF nominales). Incrementos: 2001, 1924 y 1800 ns.
- Ajuste provisional con `docs/calculos/calibration_fit.py` y valores NOMINALES: pendiente 86.81 ns/pF, offset 44.6 ns; residuos −48, +43, +57 y −53 ns (≈ 0.6 pF). Patrón cóncavo. Hipótesis: tolerancia de los capacitores (los incrementos equivalen a unos 23.0, 22.1 y 20.8 pF con esa pendiente). El LCR lo confirmará o no. **No usar como calibración** hasta tener los valores medidos.
