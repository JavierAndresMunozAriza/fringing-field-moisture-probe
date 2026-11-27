# Plan de medición y calibración

Estado: v0. Fuente: `hardware/guia_prototipo_final.md`, secciones 5 (fase 5) y 6. Nada de lo que sigue es un resultado: es el procedimiento para obtenerlos. No se usan coeficientes de otros trabajos sin su fuente; lo no verificado se marca `ASSUMPTION:`.

## 1. Humedad de referencia (gravimetría)

- Pesar la muestra, secarla en estufa a 105 °C hasta masa constante y pesarla seca.
- Base húmeda: U = (m_húmeda − m_seca) / m_húmeda × 100 (%).
- La norma aplicable al café y a la madera se confirma con el laboratorio.

## 2. Muestras a humedad objetivo

- Partir de material seco y agregar agua en masa: m_agua = m_seca × U / (1 − U), con U en fracción (por ejemplo 0.15). La fórmula sale de la sección 6 de la guía.
- Sellar en bolsa hermética y dejar reposar antes de medir. ASSUMPTION: el tiempo de reposo no está verificado; confirmarlo con el laboratorio.
- Cantidad: al menos 5 o 6 niveles de humedad por material, 3 muestras por nivel, 5 lecturas por muestra.
- Reservar parte de las muestras para validar; no se usan para ajustar.
- Una curva por material (café y cada tipo de madera).

## 3. Protocolo fijo de medición

Siempre igual: mismo recipiente, mismo llenado (enrasar con una regla), misma posición de la sonda, misma temperatura. Esperar a que la lectura se estabilice y registrar la temperatura (°C).

## 4. Qué se registra por lectura

| Campo | Unidad / ejemplo | Nota |
|---|---|---|
| fecha, hora | AAAA-MM-DD hh:mm | |
| material | café / madera (especie) | |
| id_muestra | `cafe_U15_m2` | nivel y número de muestra |
| uso | ajuste / validación | |
| U_ref | % (base húmeda) | valor de estufa, con método |
| m_húmeda, m_seca | g | de la gravimetría |
| lectura n | 1 a 5 | |
| T_ambiente | °C | |
| recipiente, llenado | texto | mismo siempre |
| conteo sonda, conteo referencia | cuentas | de la línea `CSV` |
| operador | nombre | |

## 5. Archivos en `data/`

Reglas completas en `data/README.md`. Nombre: `data/<AAAA-MM-DD>_<material>/<id_muestra>_r<n>.csv` (captura cruda) más `metadatos.md` por carpeta. Los datos crudos no se sobrescriben.

## 6. Captura serie y ajuste

1. Con el firmware cargado (secuencia manual de `firmware/README.md`), registrar el puerto: `tio -b 115200 --log-file data/<carpeta>/<archivo>.txt /dev/ttyACM0`.
2. El archivo contiene las líneas `CSV_HEADER,...` y `CSV,...` (columnas en `data/README.md`).
3. Ajustar con `python3 docs/calculos/calibration_fit.py` (uso en `firmware/README.md`). Los puntos de capacitores conocidos usan `--points 22:cap22.txt ...`.
4. Humedad contra capacitancia normalizada con la referencia, regresión lineal por material. Cargar las constantes solo en `firmware/src/calibration/`.

## 7. Entregables

- Curva de calibración por material, con su base de calibración.
- Error medio y error máximo (puntos porcentuales de humedad) en las muestras de validación.
- Repetibilidad: dispersión de las 5 lecturas por muestra.
- Límites: espesor y densidad de la muestra, profundidad de penetración del campo, temperatura.

Las capturas `SYNTHETIC` del simulador no son fuente de calibración.
