# Notas de construcción de la sonda

Estado: v0 (2026-11-23). Notas de medidas y montaje; el modelo 3D (archivo CAD) se crea aparte y nunca se edita a mano como binario.

## Geometría base (sin cambios respecto a la Entrega 1)

| Parámetro | Valor |
|---|---|
| Longitud de cada tira, L | 100 mm |
| Ancho de cada tira, w | 10 mm |
| Separación entre tiras, g | 5 mm |
| Huella total de los electrodos | 100 mm × (2·10 + 5) mm = 100 × 25 mm |
| Capacitancia de la muestra, εr = 1 (semiespacio, sin sustrato) | 0.841 pF (tiras coplanares, fórmula por confirmar en Gupta et al.) |

La Ec. (4) de la Entrega 1 da 0.586 pF por unidad de εr (razón 1.44). Ver `docs/calculos/`.

## Montaje

1. **Electrodos** sobre la base de acrílico: placa FR4 de una cara (recomendada, control del espacio de 5 mm) o cinta de cobre. Una tira va al nodo de entrada del 74HC14 y la otra a GND.
2. **Barniz** fino y uniforme sobre el cobre. Anotar el espesor aplicado: cambia la capacitancia y hay que repetirlo igual en cada sonda.
3. **Oscilador** (74HC14 + R) en una placa pequeña pegada a la sonda, con cables de pocos centímetros. Cada capacitancia parásita se suma a la del sensor y reduce la sensibilidad relativa. Con el oscilador de referencia (capacitor C0G) junto al primero.
4. **Alimentación del oscilador** con un capacitor de 100 nF pegado a las patillas del 74HC14.
5. **Recipiente** de volumen fijo, no metálico, con la sonda en el fondo o en un lado. Profundidad útil ≥ 30 mm. ASUMPCIÓN (sin verificar): la zona sensible es del orden de 14 mm de profundidad (aproximación del plan, tarea T5); se usan 25–30 mm hasta confirmarlo.
6. Dejar un margen de al menos 20 mm entre los electrodos y las paredes del recipiente. ASUMPCIÓN: confirmar moviendo la pared en una medición de prueba.

## Opcional: plano de tierra trasero

Un plano de cobre bajo la base reduce el ruido de la mano, pero añade capacitancia al sustrato y cambia el modelo. **No cambia L, w ni g**, pero invalida el cálculo de la capacitancia de la muestra con semiespacio (sin plano) hasta que se recalcule. Solo con acuerdo del equipo.

## Qué medir en el prototipo

- La capacitancia fija (cable, entrada del 74HC14, sustrato, parásitas) con capacitores C0G conocidos: define el término constante de la calibración `T = pendiente·C + offset` (ver `docs/calculos/oscillator.py`, `two_point_calibration`).
- La deriva con la temperatura del laboratorio y con la tensión de la batería, comparando el oscilador de la sonda con el de referencia.

## Máscara de ataque (placa de baquelita FR-2)

`cad/electrodos_baquelita.svg` es texto plano a escala 1:1 en mm: placa de 199 × 90 mm (la de 19.9 × 9 cm de `hardware/BOM.md`) con dos tiras de cobre de 100 × 10 mm separadas 5 mm, centradas. Se dibuja el cobre que se conserva (la máscara del ataque).

Notas del ataque químico:

- Cloruro férrico, 25 g, en recipiente plástico.
- Guantes y gafas.
- Enjuagar bien con agua al terminar.
- Sellar ambas caras con barniz.
- Medir la separación entre tiras con calibrador después del ataque: debe ser 5 mm; si no, registrarla y recalcular.
