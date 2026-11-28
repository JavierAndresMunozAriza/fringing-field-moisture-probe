# Fase 2 en protoboard: calibración con capacitores de 22 pF en paralelo

- Fecha: 2026-11-28. Operador: equipo. Temperatura: no registrada.
- Tipo de captura: calibración del oscilador (no es café ni madera; sin humedad de referencia).
- Montaje: el de `data/2026-11-28_fase1_protoboard`, con un segundo capacitor de 22 pF (Cc1) en paralelo con C_prueba, nodo del pin 1 (guía, sección 7.3).
- `cap2x22pf_nominal44_r1.csv`: 106 lecturas con 2 × 22 pF. Capacitancia nominal 44 pF. **No se midió con LCR** (valor del LCR pendiente: no usar el nominal como dato de calibración).
- Resultado: sonda 255.93 kHz (periodo medio 3907.3 ns, 247 ppm de desviación); referencia 895.74 kHz.
- Contra la línea base de 1 × 22 pF (1903.5 ns): +2003.8 ns, es decir ≈ 91.1 ns por cada 22 pF nominales (modelo: ≈ 94.2 ns/pF).
- Observación: la frecuencia de la **referencia cambió** de 841.5 kHz (Fase 1) a 895.7 kHz (+6.4 %) sin tocar su circuito. Causas posibles, sin confirmar: contactos de la protoboard, alimentación o temperatura. Si la referencia se mueve, las capturas no son comparables entre sí.
