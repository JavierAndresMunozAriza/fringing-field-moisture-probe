# Café: permitividad relativa vs. humedad (borrador v0)

**Respuesta corta.** Para café **pergamino** a 21 °C, la permitividad relativa medida con un puente LCR entre 80 kHz y 5 MHz va de **ε′ ≈ 2.1–2.2** (12.6 % b.h., 5 MHz, ρ ≈ 335 kg/m³) a **ε′ ≈ 2.8–3.0** (22.7 % b.h.), y sube con la humedad, sube con la densidad aparente y **baja al aumentar la frecuencia**. La densidad aparente (cuán compactado está el grano) es el confusor principal: pesa tanto como unos 4–5 puntos de humedad por cada 75 kg/m³. No encontré datos de café **verde** ni **tostado** en kHz–MHz.

Estado: borrador. Los valores marcados *(gráfico)* se leyeron de las figuras del artículo (±0.05); los de tablas se transcribieron de la imagen de la tabla.

## 1. Valores objetivo (café pergamino)

Fuente principal: Berbert et al., *Rev. Bras. Sementes* 29(2), 2007 (acceso abierto). Tres variedades (Mundo Novo, Catuaí Vermelho, Catuaí Amarelo), 21 °C, 63 % HR, humedad en base húmeda (b.h.).

| Humedad (b.h.) | ρ aparente (kg/m³) | ε′ a 0.08 MHz | ε′ a 5 MHz | Origen |
|---|---|---|---|---|
| 12.6 ± 0.2 % | 334.7 (sin compactar) | 2.50–2.64 | 2.12–2.19 | Fig. 1 *(gráfico)* |
| 17.5 ± 0.3 % | 338.7 (sin compactar) | 2.95–3.10 | 2.53–2.65 | Fig. 1 *(gráfico)* |
| 22.7 ± 0.4 % | 343.0 (sin compactar) | 3.40–3.55 | 2.80–2.95 | Fig. 1 *(gráfico)* |
| 12.6 ± 0.2 % | 409.7 (compactado) | 2.97–3.10 | 2.45–2.47 | Fig. 2 *(gráfico)* |
| 17.5 ± 0.3 % | 441.0 (compactado) | 3.63–3.80 | 3.00–3.15 | Fig. 2 *(gráfico)* |
| 22.7 ± 0.4 % | 453.7 (compactado) | 4.40–4.62 | 3.48–3.67 | Fig. 2 *(gráfico)* |

Dato textual del artículo: a 12.0 ± 0.4 % b.h., 5 MHz y 21 °C, ε′ "variou de 2,08 a 2,46" y el factor de pérdida ε″ de 0,0670 a 0,1071; el mínimo corresponde a Catuaí Amarelo (326 kg/m³) y el máximo a Catuaí Vermelho (443 kg/m³).

Rango de humedad ensayado: 11.0–23.1 % b.h.; densidad aparente 326–455 kg/m³. El objetivo comercial citado para pergamino seco (10–12 % b.h., Cenicafé) queda en el extremo bajo de lo medido; **no verificado como cita** (ver §4).

## 2. Cómo convertir ε′ en humedad (Tablas 1 y 2 del artículo)

Tabla 1 (variedades Mundo Novo y Catuaí Amarelo): regresión `U = a·ε′ − b·ρ + c`, con U en % b.h. y ρ en kg/m³. Los símbolos ε′ y ρ no se ven en la imagen de la tabla; la estructura se dedujo de las ecuaciones y se comprobó con tres puntos leídos de las figuras a 5 MHz (errores de −0.6 a +1.5 % b.h., dentro del rango de residuos −1.8 a 2.4 de la tabla).

| f (MHz) | a | b | c | r² | Error estándar (% b.h.) |
|---|---|---|---|---|---|
| 0.080 | 8.6504 | 0.0613 | 12.6318 | 0.9277 | 1.0 |
| 0.500 | 10.2823 | 0.0603 | 10.0528 | 0.9086 | 1.2 |
| 1.000 | 10.6157 | 0.0600 | 9.4642 | 0.9172 | 1.1 |
| 5.000 | 11.4707 | 0.0574 | 8.2349 | 0.9443 | 0.9 |

Tabla 2 (densidad desconocida, dos frecuencias): `U = a·ε′(5 MHz) − b·ε′(f) − c`. A 0.5 y 5 MHz: a = 28.4576, b = 18.2487, c = 6.2953, r² = 0.7977, error estándar 1.7 % b.h. A 0.08 y 5 MHz: a = 13.9060, b = 4.3237, c = 6.7502, r² = 0.7555, error estándar 1.9 % b.h.

**Lectura para el proyecto.** Con ρ conocida el error estándar es ≈1.0 % b.h. (Tabla 1); sin ρ, medir a dos frecuencias da ≈1.7–1.9 % b.h. (Tabla 2). Una sonda de una sola frecuencia y sin control del empaquetado heredará el efecto de ρ completo (≈0.06 % b.h. por kg/m³), así que conviene fijar el empaquetado o medir a dos frecuencias.

## 3. Qué implica para la sonda (cálculos propios)

Script: `docs/calculos/cps_capacitance.py` (8 pruebas pasan). Capacitancia de la muestra con la fórmula de tiras coplanares, **sin** sustrato de acrílico, barniz ni parásitas, y suponiendo semiespacio completo de muestra (cota superior de sensibilidad):

| ε′ de la muestra | C muestra, CPS (pF) | C muestra, Ec. (4) del PDF (pF) |
|---|---|---|
| 2.12 (12.6 % b.h., 5 MHz, suelto) | 1.78 | 1.24 |
| 3.65 (22.7 % b.h., 5 MHz, compactado) | 3.07 | 2.14 |

- **Sensibilidad:** 0.841 pF por unidad de ε′, es decir, 8.4 fF por 0.01 de ε′. Con `a ≈ 11.5` (5 MHz) eso son ≈ 0.014 % b.h. por fF. El FDC1004 declara un error absoluto de ±6 fF tras calibrar offset (≈ ±0.08 % b.h. en el mejor caso): alcanza en teoría; lo limitarán las parásitas y el empaquetado.
- **Ec. (4) del PDF** subestima 1.44 veces frente a la fórmula de tiras coplanares (0.586 vs. 0.841 pF por unidad de ε′). La fórmula de tiras coplanares está tomada de memoria: **confirmar en Gupta et al.** antes de usarla en el informe (tarea T5).
- **Frecuencia:** los datos cubren 75 kHz–5 MHz. El datasheet del FDC1004 usa 25 kHz como condición de prueba del driver de shield (confirmar la frecuencia de excitación en §6.3), por debajo de lo medido: habría que extrapolar y ε″ crece a baja frecuencia (conducción iónica). Un oscilador RC permitiría trabajar entre 0.5 y 5 MHz, donde los datos son mejores. Esto alimenta el criterio RC vs. FDC1004 de la Semana 2.
- **Profundidad de la capa de muestra:** el plan de Opus estima ~14 mm para el 90 % de la sensibilidad (aproximación sin verificar, T5). Hasta confirmarlo, usar capas de al menos 25–30 mm.

## 4. Lagunas y verificación pendiente

- [ ] Café **verde** (trillado) y **tostado** en kHz–MHz: sin datos. Decidir con el equipo qué grano se mide (el PDF dice solo "granos de café").
- [ ] Berbert et al. 2001 (*J. Agric. Eng. Res.* 80(1), 65–80): solo conozco el resumen (75 kHz–5 MHz, 11.0–23.1 % b.h., 326–455 kg/m³); texto completo de pago, no leído.
- [ ] Valores de las figuras: releer con zoom y anotar la incertidumbre.
- [ ] Objetivo comercial de humedad (10–12 %, Cenicafé) y métodos de estufa (ISO 6673 para verde a 105 °C; ISO 11294 para tostado molido, con ISO 11817 Karl Fischer): citados por el buscador de fuentes, sin leer las normas.
- [ ] Autores del artículo de 2007: la extracción automática dio "Berbet"; comprobar la grafía en SciELO.

## 5. Fuentes

| # | Fuente | Uso | Acceso |
|---|---|---|---|
| 1 | P. A. Berbert et al., "Determinação do teor de água de sementes de café empregando o método da capacitância em radiofreqüências", *Rev. Bras. Sementes* 29(2), 2007. <https://scielo.br/j/rbs/a/ZFG5hBMRpyVQLs785kbrkfh/?lang=pt> | Datos de §1 y §2 (leídos) | Abierto |
| 2 | Berbert et al., "Dielectric properties of parchment coffee", *J. Agric. Eng. Res.* 80(1), 2001. <https://agris.fao.org/search/en/records/65dfa6fb63b8185d9cadce4e> | Solo resumen | Registro abierto, texto de pago |
| 3 | Texas Instruments, FDC1004 (SNOSCY5C), Ec. (1), p. 16. <https://www.ti.com/product/FDC1004> | `C = medición / 2¹⁹ + C_offset` | Abierto |
| 4 | Velasquez et al., *Int. J. Food Prop.*, 2018 (0.3–6 GHz). <https://www.tandfonline.com/doi/full/10.1080/10942912.2018.1490320> | Fuera de banda (GHz) | Sin comprobar |
| 5 | Sensor capacitivo para café verde en secado, 2016. <https://informahealthcare.com/doi/abs/10.1080/23311932.2016.1210067> | Contexto | Sin comprobar |
| 6 | Sensor capacitivo en grano Robusta a 100 Hz–10 kHz (2022). <https://garuda.kemdiktisaintek.go.id/documents/detail/3293277> | Contexto; sin curvas de ε′ | Sin comprobar |

## Siguiente paso

Madera y tableros (`02_madera.md`), después frecuencia y técnica (`03_frecuencia_tecnica.md`).
