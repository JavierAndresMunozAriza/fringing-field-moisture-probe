# Datos de medición

Los datos de esta carpeta son crudos y de solo agregar: nunca se sobrescriben ni se editan. Una corrección va en un archivo nuevo que cita al original. Toda captura registra tipo de muestra, fecha y condiciones.

## Organización sugerida

```
data/<AAAA-MM-DD>_<material>/
  metadatos.md
  <id_muestra>_r<n>.csv
data/SYNTHETIC_<AAAA-MM-DD>_osc_sim/   # solo simulación, ver abajo
```

Ejemplo: `data/2026-12-01_cafe/cafe_U15_m2_r3.csv`.

## Columnas del CSV serie

`CSV_HEADER,time_ms,probe_count,ref_count,gate_ns,probe_period_ns,ref_period_ns,probe_freq_hz`

Cada lectura: `CSV,<time_ms>,<probe_count>,<ref_count>,<gate_ns>,<probe_period_ns>,<ref_period_ns>,<probe_freq_hz>`. Tiempo en ms, compuerta y períodos en ns, frecuencia en Hz.

## Metadatos obligatorios por captura

- Tipo de muestra (café o madera y especie) y `id_muestra`; uso (ajuste o validación).
- Fecha y hora; temperatura (°C).
- Recipiente y nivel de llenado.
- Operador.
- Valor de humedad de referencia (%, base húmeda) y su método (gravimetría a 105 °C u otro).
- Versión del firmware y opciones de compilación.

## Advertencia: capturas SYNTHETIC

Las capturas del modo simulación (`-DOSC_SIM=ON`, líneas `SIM,...,SYNTHETIC`) no son mediciones. Van en una carpeta con `SYNTHETIC` en el nombre y nunca se usan para calibrar ni se mezclan con datos reales.
