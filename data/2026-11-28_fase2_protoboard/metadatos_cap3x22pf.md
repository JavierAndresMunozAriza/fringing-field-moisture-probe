# Fase 2: paso de 3 × 22 pF (nominal 66 pF)

- Fecha: 2026-11-28. Mismo montaje que `metadatos.md`, con Cc1 y Cc2 en paralelo con C_prueba.
- `cap3x22pf_nominal66_r1.csv`: 107 lecturas. Capacitancia nominal 66 pF; **sin medir con LCR**.
- Resultado: sonda 171.49 kHz (periodo medio 5831.3 ns, 225 ppm de desviación); referencia 857.43 kHz.
- Incrementos de periodo: +2004 ns (22 → 44 pF nominal) y +1924 ns (44 → 66 pF nominal).
- Ajuste provisional con los tres valores NOMINALES: pendiente 89.27 ns/pF, offset −47 ns, residuos −13.3, +26.6 y −13.3 ns (≈ 0.3 pF). Compatible con la tolerancia del ±5 % de los capacitores. **No usar como calibración** hasta tener los valores medidos.
- Frecuencia de la referencia en las tres capturas: 841.5, 895.7 y 857.4 kHz: varía hasta 6 % entre capturas con estabilidad alta dentro de cada una. Hipótesis sin confirmar: la mano o los cables cerca del nodo de la referencia (solo 22 pF) lo perturban.
