# Guía del prototipo final

Estado: v1 (2026-11-23). Misma información que `Guia_prototipo_final.pdf`. Lista de compras: `hardware/BOM.md`. Pines: `hardware/pinout.md`.

## 1. Qué se presenta el día de la entrega

Un instrumento portátil con tres partes y un procedimiento: un **cabezal de medición** (la sonda con su oscilador), un **cuerpo electrónico** (la ESP32-S3, la pantalla y la alimentación) y un **recipiente de muestra**, más la **curva de calibración** y la **tabla de errores** que demuestran que mide humedad. El PDF de la Entrega 1 pide: sonda de cobre sobre acrílico, circuito de acondicionamiento, ESP32, pantalla LCD con εr y humedad, alimentación y carcasa. Todo eso está incluido.

| Módulo | Qué contiene | Estado hoy |
|---|---|---|
| **1. Cabezal de medición** | Dos electrodos de cobre (100 × 10 mm, separación 5 mm) sobre acrílico y barniz; placa perforada con el 74HC14 (oscilador de la sonda, oscilador de referencia con un capacitor de 22 pF y dos búferes), resistencias, desacoples; cable de 4 hilos hacia el cuerpo | Por construir (piezas por comprar) |
| **2. Cuerpo electrónico** | ESP32-S3-DevKitC-1; pantalla LCD 16×2 I2C a 3.3 V; conector del cabezal; alimentación por power bank USB o batería 18650 con regulador; caja BOX-20x15x8 con ventana para la pantalla | Placa lista; el resto por construir |
| **3. Recipiente de muestra** | Recipiente rígido no metálico (≥ 140 × 65 × 30 mm) con marca de nivel; bolsas herméticas con las muestras ya preparadas | Por conseguir |
| **4. Firmware** | Núcleo de cálculo (conteo → período → capacitancia → εr → humedad), capa de hardware, calibración. **Hecho:** núcleo con 22 pruebas, lectura de los dos osciladores, arranque en la placa. **Falta:** controlador de la pantalla, constantes de calibración, salida por serie en CSV | Parcial |
| **5. Calibración y resultados** | Curva humedad contra señal por material, repetibilidad, tabla de errores, límites declarados, informe de resultados (semana 4) | Por hacer |

> **Lo que NO lleva (para mantenerlo simple y funcional):** Wi-Fi y servidor web, zumbador y LED, pantalla de 4 líneas, plano de tierra trasero, FDC1004, lectura del nivel de batería. Todo eso se puede agregar después sin tocar el núcleo de medición.

## 2. Cómo funciona (en una página)

- Cada oscilador es un 74HC14 con una resistencia de la salida a la entrada y un capacitor de la entrada a tierra. Su frecuencia depende de ese capacitor.
- En el **oscilador de la sonda** el capacitor es la sonda (más lo fijo del circuito). Al cambiar la humedad cambia εr de la muestra, la capacitancia sube y la frecuencia baja.
- El **oscilador de referencia** usa un capacitor fijo de 22 pF (serie N, estable): si cambian la temperatura o la alimentación, cambian los dos por igual, y el cociente los cancela.
- La ESP32-S3 cuenta los pulsos de cada oscilador durante 20 ms con su contador por hardware. Con esos conteos el firmware calcula el período, la capacitancia, εr y, **solo si hay una calibración con fuente**, la humedad.
- La humedad no se mide directamente: se obtiene calibrando contra muestras de humedad conocida por estufa.

## 3. Esquemas de conexión

Estos esquemas muestran cómo conectar cada parte. Cada color es una señal: <font color="#1F5FA8">**azul**</font> sonda, <font color="#00695C">**verde**</font> referencia, <font color="#B3261E">**rojo**</font> alimentación de 3.3 V, **negro** tierra, <font color="#A15C00">**ámbar**</font> I2C.

> **Figura 1.** Diagrama de bloques: el cabezal (sonda y oscilador) se une al cuerpo (ESP32-S3, pantalla y alimentación) con un cable de 4 hilos. *(esquema vectorial: ver `Guia_prototipo_final.pdf`)*

> **Figura 2.** Esquema de la placa del oscilador. El electrodo E1 va al nodo de entrada (pin 1) y E2 a GND. Cada oscilador es una compuerta Schmitt con una resistencia de la salida a la entrada y un capacitor a GND; sus salidas pasan por un búfer hacia J1. Los valores de R (≈ 98 kΩ y ≈ 47 kΩ) son orientativos y se ajustan en la fase 1. *(esquema vectorial: ver `Guia_prototipo_final.pdf`)*

> **Figura 3.** Conexión del cuerpo: el cable del cabezal (J2) y la pantalla a la ESP32-S3. Cada cable va al pin del encabezado indicado. *(esquema vectorial: ver `Guia_prototipo_final.pdf`)*

> **Figura 4.** Alimentación con batería propia (opcional) hacia el pin 3V3. Para la opción recomendada, conectar el power bank al USB de la placa (figura 3). *(esquema vectorial: ver `Guia_prototipo_final.pdf`)*

> **Figura 5.** Boceto de la sonda y del cabezal, con las medidas de la línea base de la Entrega 1: tiras de 100 × 10 mm con 5 mm de separación. *(esquema vectorial: ver `Guia_prototipo_final.pdf`)*

## 4. Tablas de conexión

**Placa ESP32-S3-DevKitC-1.** Todas las señales son de 3.3 V. Pines que no se usan: GPIO0, 3, 45, 46 (arranque), 19 y 20 (USB), 26 a 37 (memoria) y 38 (LED).

| Señal | GPIO | Conecta a |
|---|---|---|
| Salida del oscilador de la sonda (búfer) | 4 | Cable del cabezal, hilo OUT_P |
| Salida del oscilador de referencia (búfer) | 5 | Cable del cabezal, hilo OUT_R |
| I2C SDA | 1 | Pantalla, pin SDA |
| I2C SCL | 2 | Pantalla, pin SCL |
| Alimentación 3.3 V | pin 3V3 | Pantalla VCC y cable del cabezal, hilo 3V3 |
| Tierra | pin G | Pantalla GND y cable del cabezal, hilo GND |
| Temperatura (opcional) | 6 | DS18B20, con resistencia de 4.7 kΩ a 3V3 |

**Placa del oscilador (74HC14, DIP-14).** Numeración verificada en la hoja de TI: 1A=1, 1Y=2, 2A=3, 2Y=4, 3A=5, 3Y=6, GND=7, 4Y=8, 4A=9, 5Y=10, 5A=11, 6Y=12, 6A=13, VCC=14.

| Parte | Pines del 74HC14 | Componentes |
|---|---|---|
| Oscilador de la sonda | Compuerta 1: entrada pin 1, salida pin 2 | Resistencia R_sonda (≈ 98 kΩ, se ajusta) de la salida (pin 2) a la entrada (pin 1). Electrodo 1 a la entrada (pin 1); electrodo 2 a GND |
| Oscilador de referencia | Compuerta 2: entrada pin 3, salida pin 4 | Resistencia R_ref (≈ 47 kΩ) de la salida (pin 4) a la entrada (pin 3). Capacitor de 22 pF (5 %) de la entrada (pin 3) a GND |
| Búfer de la sonda | Compuerta 3: entrada pin 5, salida pin 6 | Pin 2 a pin 5; el pin 6 va al hilo OUT_P del cable |
| Búfer de la referencia | Compuerta 4: entrada pin 9, salida pin 8 | Pin 4 a pin 9; el pin 8 va al hilo OUT_R del cable |
| Compuertas sin usar | Compuertas 5 y 6: entradas pines 11 y 13 | Conectar los pines 11 y 13 a GND (las entradas sin usar no se dejan al aire, según la hoja de Toshiba) |
| Alimentación | Pin 14 (VCC) y pin 7 (GND) | 100 nF entre pines 14 y 7, pegado al chip; 10 µF a la entrada del cable; todo a 3.3 V |

**Cable del cabezal (4 hilos, 40 a 50 cm):** orden sugerido OUT_P · GND · OUT_R · 3V3, con la tierra entre las dos señales para reducir el cruce (el efecto no está medido).

**Alimentación.** Opción recomendada: power bank al USB de la placa. Opción batería propia: 18650 → módulo HW-373 (B+/B−) → interruptor → MCP1700 con 1 µF a la entrada y 1 µF a la salida → pin 3V3. No conectar el USB mientras la batería alimenta el pin 3V3, ni usar el equipo mientras se carga.

## 5. Cómo se construye, paso a paso

| Fase | Qué se hace | Criterio para pasar a la siguiente |
|---|---|---|
| **0. Compras** | Comprar el grupo A y D. Al recibir: verificar el número de parte de los capacitores (MC0805N220J...), que el 74HC14 diga HC (no HCT), y medir cada capacitor con el LCR. | Todo recibido y verificado |
| **1. Oscilador en protoboard** | Montar el oscilador de la sonda con un capacitor de 22 pF en lugar de la sonda, y el de referencia con otro de 22 pF. Conectar a GPIO4 y GPIO5 y cargar el firmware actual. | Frecuencia de ≈ 1 MHz en ambos y lecturas estables: registrar 100 lecturas y calcular la dispersión |
| **2. Calibración con capacitores conocidos** | Poner en la entrada de la sonda 1, 2, 3 y 4 capacitores de 22 pF en paralelo (22, 44, 66 y 88 pF, cada combinación medida con el LCR) y anotar el período; ajustar T = pendiente × C + offset. | Relación lineal con residuos pequeños; el offset da la capacitancia fija del circuito |
| **3. Construir la sonda** | Cortar dos tiras de cobre de 100 × 10 mm con 5 mm de separación (medir con calibrador), medir su capacitancia con el LCR, soldar los cables, aplicar barniz fino y montar sobre el acrílico. | Separación de 5 mm medida y capacitancia entre tiras registrada |
| **4. Cabezal soldado** | Pasar el oscilador a la placa perforada con zócalo, desacoples y cable de 4 hilos, pegado a los electrodos. Aislar con termoencogible. | Repetir las pruebas de las fases 1 y 2 con la placa soldada; medir el aire y el recipiente vacío |
| **5. Muestras y calibración** | Preparar muestras de humedad conocida (sección 6) y medir cada una con el protocolo. Ajustar el modelo humedad contra señal normalizada y cargar las constantes en el firmware. | Curva ajustada; error de validación con muestras que no se usaron para ajustar |
| **6. Pantalla** | Conectar la pantalla a 3.3 V (GPIO1, GPIO2), ajustar el contraste y escribir el controlador. Si no se lee bien a 3.3 V, aplicar el plan B (5 V y convertidor de nivel). | εr y humedad legibles en la pantalla |
| **7. Alimentación autónoma (opcional)** | Armar la cadena de batería, medir el consumo real y probar el interruptor y la carga. | Funciona sin USB; si el consumo supera lo que da el regulador, usar el power bank |
| **8. Caja y ensamble** | Recortar la ventana de la pantalla, fijar la placa y la pantalla con tornillos #4-40, abrir la salida del cable y etiquetar. | Equipo cerrado funcionando |
| **9. Ensayo general** | Medir muestras nuevas de principio a fin como en la demostración, con otra persona operando. | Resultados dentro de lo esperado y sin sorpresas |
| **10. Informe** | Registro de mediciones, tabla de errores, curva de calibración y límites (semana 4 del plan). | Documento listo |

## 6. Muestras y calibración

- **Humedad de referencia (gravimetría):** pesar la muestra, secarla en estufa a 105 °C hasta masa constante, pesarla seca. En base húmeda, U = (m_húmeda − m_seca) / m_húmeda × 100. (La norma aplicable al café y a la madera se confirma con el laboratorio.)
- **Muestras a humedad objetivo:** partir de material seco y agregar agua en masa: m_agua = m_seca × U / (1 − U), con U en fracción (por ejemplo 0.15). Sellar en bolsa hermética y dejar reposar antes de medir (el tiempo de reposo no está verificado; confirmarlo con el laboratorio).
- **Cuántas:** al menos 5 o 6 niveles de humedad por material, con 3 muestras por nivel, y 5 mediciones por muestra. Parte de ellas se reservan para validar, sin usarlas para ajustar.
- **Protocolo de medición (el mismo siempre):** mismo recipiente, mismo llenado (enrasar con una regla), misma posición de la sonda, misma temperatura; esperar a que la lectura se estabilice y registrar la temperatura.
- **Modelo:** regresión lineal de la humedad contra la capacitancia normalizada con la referencia, por material. No se usan coeficientes de otros trabajos sin citar su fuente.
- **Entregables:** curva de calibración, error medio y máximo en las muestras de validación, repetibilidad, y los límites (espesor y densidad de la muestra).

## 7. El día de la entrega

| Qué llevar | Detalle |
|---|---|
| El instrumento | Cerrado, cargado o conectado, con un power bank de repuesto |
| Muestras | Bolsas herméticas con muestras de humedad conocida (café y madera), etiquetadas con el valor de laboratorio; una muestra "sorpresa" medida por el equipo y comprobada después |
| Recipiente y regla | El recipiente de la muestra y la regla para enrasar |
| Computador | Con el monitor serie abierto y la curva de calibración, por si falla la pantalla |
| Documentos | Informe de resultados impreso, tabla de errores, esta guía y la lista de materiales |
| Repuestos | Cables Dupont, un 74HC14 de repuesto en zócalo, cable USB, destornillador |

**Guion de demostración (5 minutos):** (1) el problema y la física en 30 segundos: el agua tiene εr alto y el grano seco bajo; (2) el equipo y sus partes; (3) medir aire y el recipiente vacío; (4) medir tres muestras y comparar con el valor de estufa; (5) mostrar la curva de calibración y la tabla de errores; (6) decir los límites con honestidad.

| Si falla... | Plan B |
|---|---|
| La pantalla | Mostrar los valores en el computador por el puerto serie |
| La batería | Conectar el power bank o el USB del computador |
| Un oscilador | Cambiar el 74HC14 del zócalo por el de repuesto |
| Una muestra da una lectura rara | Repetir con el protocolo; si persiste, mostrar las repeticiones y explicar la dispersión |

## 8. Riesgos honestos

- Las capacitancias parásitas pueden comerse la sensibilidad, porque la sonda tiene menos de 1 pF: por eso el oscilador va pegado a los electrodos y se mide con los capacitores de 22 pF (fases 1 y 2).
- La densidad del grano es el principal confusor: exige el protocolo de llenado.
- El campo marginal ve una capa superficial de la muestra: usar profundidad de muestra suficiente (el recipiente tiene 30 mm).
- La madera es anisótropa y depende de la especie: calibrar por tipo de madera.
- La pantalla a 3.3 V, el consumo con batería y el ruido real están sin verificar: se prueban en las fases 1, 6 y 7.
- Todo es modelo hasta tener el oscilador medido. **No se puede garantizar el resultado al 100 %**: lo demuestran las fases 2, 5 y 9.
