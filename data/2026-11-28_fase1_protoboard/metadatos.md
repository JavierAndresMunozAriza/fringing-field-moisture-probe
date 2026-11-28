# Fase 1 en protoboard: línea base (22 pF en lugar de la sonda)

- Fecha: 2026-11-28. Operador: equipo. Temperatura: no registrada (ASSUMPTION: ambiente).
- Tipo de captura: calibración del oscilador, **no** es una muestra de café ni de madera. No hay valor de humedad de referencia.
- Montaje: protoboard, guía `hardware/guia_montaje.md` sección 6 (Figura 4). Alimentación 3V3 de la ESP32 por jumper al riel +.
- Componentes: 74HC14 en protoboard; R_sonda = 100 kΩ (1 %); R_ref = 47 kΩ (1 %); C_prueba = 22 pF (5 %) en lugar de la sonda; C_ref = 22 pF (5 %). Valores nominales: no se midieron con LCR.
- Firmware: build normal (sin `-DOSC_SIM`), compuerta de 20 ms, promedio de 8; la versión incluye el aviso con los dos contadores en `main.c` (cambio aún sin commit).
- Captura: `fase1_r22pf_r1.csv`, 103 lecturas CSV crudas del puerto serie.
- Resumen (calculado de las 103 lecturas): sonda 524.57 kHz, desviación 273 ppm; referencia 841.50 kHz, desviación 405 ppm.
- Modelo de la guía (T ≈ R·C·0.942, 3.3 V): sonda ≈ 483 kHz y referencia ≈ 1.03 MHz. Las diferencias medidas (+9 % y −18 %) quedan **sin explicar**; hipótesis: tolerancias, umbrales del 74HC14 interpolados a 3.3 V y capacitancias parásitas distintas en cada nodo. Se resolverá con la calibración (Fase 2).
