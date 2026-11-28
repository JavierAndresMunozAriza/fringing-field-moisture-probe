# Lista de compras v2 — prototipo final

Estado: v2 (2026-11-23), actualizada el 2026-11-25 (B1 y D11) y el 2026-11-28 (precios reales del carrito de Electrónicos Caldas; `Lista_de_compras.pdf` aún no incluye estos cambios). Es la fuente de `Lista_de_compras.pdf`. Placa disponible: ESP32-S3-DevKitC-1 N16R8. Pines en `hardware/pinout.md`; guía de armado en `hardware/guia_prototipo_final.md`.

Esta versión lista **todo lo que lleva el prototipo que se presenta**, con referencia exacta y un equivalente aceptable, buscado y validado en **electronicoscaldas.com**. La placa **ESP32-S3-DevKitC-1 N16R8** y su cable USB ya están disponibles. Las tres últimas columnas de cada tabla quedan en blanco para que el equipo anote si encontró la pieza, la tienda y el precio. Etiquetas: **[hoja]** hoja de datos leída · **[ficha de la tienda]** solo la ficha del producto · **[genérico]** sirve cualquiera con la especificación · **[código de pedido]** referencia armada con el código de pedido de la hoja.

## 1. Cambios respecto a la v1 y justificación

| Cambio | Justificación |
|---|---|
| CORRECCIÓN: A2 a A4 (10, 47 y 100 pF) se reemplazan por un solo capacitor de 22 pF al 5 % (A2), cantidad 10 | En la tienda, el capacitor con patillas ofrece 10, 47 y 100 pF solo al ±20 %: un C0G no se vende con esa tolerancia, así que esos no sirven y la v2 decía por error 'elegir ±5 %'. La única opción al 5 % es 22 pF, que coincide con la referencia SPC MC0805N220J (serie N, ±5 %) de su hoja. Con 22 pF se calibra en paralelo (22, 44, 66 y 88 pF) y se usa de referencia, sin importar ni soldar SMD. |
| Se quita B2: convertidor de nivel Adafruit 757 | El HD44780U funciona de 2.7 a 5.5 V y el PCF8574 de 2.5 a 6 V (hojas de datos), así que la pantalla se alimenta a 3.3 V y comparte niveles con la ESP32. La tienda local no vende ese convertidor. Riesgo: el vendedor la especifica a 5 V; el contraste a 3.3 V se prueba el primer día y solo si falla se importa el convertidor (plan B). |
| B1 pasa a una pieza concreta: LCD 1602A-BB-I2C | Está en stock (10 u.) con hoja del HD44780; antes era una referencia genérica. |
| Se quitan C1, C2 y C3 de la versión 1 (Li-Po 503450, TP4056 de uElectronics, elevador MT3608) y el divisor de lectura de batería | Todo el sistema es de 3.3 V, así que subir a 5 V no hace falta y el elevador sobra. Las piezas equivalentes están en la tienda local (18650, portapilas, HW-373 con protección, MCP1700). Quitar la lectura de batería ahorra un pin, código y una fuente de fallas. |
| Se agrega la opción recomendada de alimentación: power bank USB (C0) | Es lo más simple y seguro: sin cargador, regulador ni riesgo de batería. La batería propia queda como opción (grupo C). |
| Se quita la alternativa de 9 V | Obliga a un convertidor buck y no aporta nada frente al power bank ni a la 18650. |
| Se agregan A9 (zócalo DIP-14) y A10 (electrolítico 10 µF) | Zócalo: cambiar el chip sin desoldar y comparar TI con Toshiba. 10 µF: desacople de la alimentación del cabezal a través del cable de 40 a 50 cm. |
| Se agregan D6 a D10: caja del equipo, cable de 4 hilos, termoencogible, tornillos y soldadura con cautín | La versión 1 cubría solo el banco de pruebas. El prototipo final necesita caja (el PDF pide carcasa), un cabezal soldado, el cable hacia el cuerpo y las herramientas para armarlo. |
| D5 (placa universal 5 × 7) pasa de opcional a obligatoria | El oscilador debe ir soldado pegado a los electrodos: los contactos de la protoboard añaden pF parásitos variables, del mismo orden que la capacitancia que se quiere medir. |
| D4 deja de ser la caja BOX: ahora es el marco de la muestra, **sin fondo** | La BOX-20x15x8 se usa como caja del equipo (D6). El café va directo sobre el barniz de los electrodos, dentro de un marco que se apoya en la sonda: sin fondo de plástico entre los electrodos y la muestra. |
| A8 suma cables hembra-hembra | Para unir los pines macho del LCD con los pines macho de la placa. |
| Se agrega E1 (DS18B20) como opcional | La temperatura de la muestra puede influir en la lectura; registrarla cuesta poco (COP 5.600). No entra en el cálculo base. |

## Grupo A — Oscilador y calibración (prioridad 1)

| ID | Referencia exacta | Qué es / para qué | Cant. | Equivalente aceptable | ¿Encontrado? / Tienda / Precio |
|---|---|---|---|---|---|
| A1 | **SN74HC14N** (Texas Instruments, DIP-14) o **TC74HC14AP** (Toshiba, DIP-14) [hoja] | 6 inversores Schmitt trigger. **Un solo chip** aloja los dos osciladores y sus búferes | 3 | 74HC14 con patillas (DIP-14). **Serie HC, nunca HCT**. La foto de la ficha muestra un DIP-14 con patillas (confirmado por el equipo) | En carrito 2026-11-28 · Electrónicos Caldas · 3 × COP$ 2.850 = 8.550 |
| A2 | Capacitor cerámico **22 pF, ±5 %, 50 V**: ref. **SPC MC0805N220J500A5.08MM** (patillas 5.08 mm) [hoja]. En la tienda: 'Capacitores ceramicos multilayer', opción **22 pF - 5%** | Referencia del oscilador (1 pieza) y puntos de calibración: 1, 2, 3 y 4 en paralelo dan 22, 44, 66 y 88 pF | 10 | TDK **FK18C0G1H220J** (importación) [código de pedido]; SMD 0805 NP0 de 22 pF al 5 % de la misma tienda (hay que soldarlo) | En carrito 2026-11-28 · Electrónicos Caldas · 10 × COP$ 350 = 3.500 (SKU K220J15C0GF53L2, 22 pF -5 %, 50 V) |
| A5 | **SPC MC0805B104K500A5.08MM** (100 nF, ±10 %, 50 V, patillas 5.08 mm) [hoja] | Desacople de la alimentación del 74HC14 | 5 | Cerámico de 100 nF, ≥ 25 V, con patillas | En carrito 2026-11-28 · Electrónicos Caldas · 5 × COP$ 300 = 1.500 (SKU MLCC104M-25, 100 nF ±20 %, 25 V) |
| A6 | Resistencias de película metálica **MF 1 %, 1/4 W**: **47 k, 68 k, 100 k, 150 k y 220 kΩ** [hoja] | R de los osciladores (≈ 98 kΩ para 1 MHz con 10 pF fijos; se prueban varias). Hoja Multicomp MF25: ±1 %, ±50 ppm/°C | 3 de cada valor | Kit de resistencias 1 % que incluya esos valores | En carrito 2026-11-28 · Electrónicos Caldas · 47 k, 68 k, 100 k, 150 k y 220 k: 3 de cada una × COP$ 190 = 2.850 |
| A7 | Protoboard **WB-102** (840 puntos) o **MB102** (830 puntos) [ficha de la tienda] | Banco de pruebas de la fase 1 (el montaje final va soldado) | 1 | Cualquier protoboard de 830 puntos o más |  |
| A8 | Cables Dupont: macho-macho, macho-hembra y **hembra-hembra**, 10 a 20 cm [ficha de la tienda] | Conexiones de prueba y del LCD a la placa | 20 / 10 / 10 | — |  |
| A9 | Zócalo (base) **DIP-14** [ficha de la tienda] | Cambiar el chip sin desoldar y comparar TI con Toshiba | 2 | Cualquier zócalo DIP de 14 pines | En carrito 2026-11-28 · Electrónicos Caldas · 2 × COP$ 250 = 500 (SKU BDIP-14) |
| A10 | Capacitor electrolítico **10 µF, 10 o 16 V** [ficha de la tienda] | Desacople de la alimentación del cabezal (con el cable de 40 a 50 cm) | 2 | Cualquier electrolítico de 10 µF ≥ 6.3 V | En carrito 2026-11-28 · Electrónicos Caldas · 2 × COP$ 130 = 260 (SKU NRE-S100M35V4X7F, 10 µF 35 V) |

## Grupo D — Sonda y montaje (prioridad 1)

| ID | Referencia exacta | Qué es / para qué | Cant. | Equivalente aceptable | ¿Encontrado? / Tienda / Precio |
|---|---|---|---|---|---|
| D1 | Placa de cobre de una cara. Preferida: **FR4 de 1.6 mm** (agotada en la tienda local). Disponible: **baquelita FR-2 19.9 × 9 cm** o 20 × 20 cm [ficha de la tienda] | Electrodos: dos tiras de 100 × 10 mm con 5 mm de separación | 1 | FR4 de una cara en otra tienda, o cinta de cobre conductiva de 10 mm. Si se usa baquelita, sellarla con barniz por ambas caras | En carrito 2026-11-28 · Electrónicos Caldas · COP$ 5.400 (SKU B1V19.9x9) |
| D2 | Lámina de **acrílico de 3 mm**, **recomendado 200 × 100 mm** [genérico]. Estimación: baquelita cortada a unos 120 × 45 mm + placa universal de 50 × 70 mm al lado + márgenes de 10 mm; 150 × 80 mm no alcanza | Base de la sonda | 1 | No está en la tienda local |  |
| D3 | **Barniz o laca aislante** transparente [genérico] | Capa fina sobre los electrodos; anotar cuánto se aplica | 1 | No está en la tienda local |  |
| D4 | **Marco rígido, no metálico y SIN fondo**, interior mínimo 140 × 65 mm (20 mm de margen alrededor de las tiras de 100 × 25 mm) y 30 mm de alto [genérico] | Marco de la muestra: se apoya sobre la sonda, el café queda directo sobre el barniz; volumen fijo, con marca de nivel. Con sello suave no conductor contra fugas | 1 | Un recipiente plástico rectangular de esas medidas con el fondo cortado, o un marco hecho en el taller de acrílico. Uno redondo exigiría ≈ 143 mm de diámetro (casi el doble de café) |  |
| D5 | **Impreso universal 5 × 7 cm** (ref. PY-5CMx7CM) [ficha de la tienda] | Placa del oscilador del cabezal, soldada pegada a los electrodos. **Obligatoria** | 1 | — | Falta en el carrito · Electrónicos Caldas · COP$ 1.200 (16 u. el 2026-11-28) |
| D6 | Caja plástica **BOX-20x15x8** (20 × 15 × 8 cm) [ficha de la tienda] | Caja del equipo: ESP32, pantalla y batería. El PDF pide una carcasa | 1 | Caja impresa en 3D o cualquier caja plástica de medidas similares |  |
| D7 | Cable telefónico plano de **4 hilos**, por metro [ficha de la tienda] | Cable del cabezal al cuerpo: 3V3, GND y las dos señales | 1 m | Cualquier cable de 4 conductores flexibles | En carrito 2026-11-28 · Electrónicos Caldas · 1 m × COP$ 518 (SKU CT-4-xm-W, blanco) |
| D8 | Tubo termoencogible **3 mm**, por metro [ficha de la tienda] | Aislar las soldaduras del cabezal | 1 m | — | En carrito 2026-11-28 · Electrónicos Caldas · 1 m × COP$ 510 (SKU CB-HFT 600V 3.0, 3 mm) |
| D9 | Tornillos tipo máquina **#4-40** (3/8 o 1/2 pulgada) y tuercas hexagonales #4-40 [ficha de la tienda] | Fijar el LCD, la placa del cabezal y la sonda | 8 y 8 | Tornillos M3 con tuerca |  |
| D10 | Soldadura **estaño-plomo 60/40** con resina, 1 mm, y **cautín de 40 W** (110 V) [ficha de la tienda] | Armar el cabezal y el cableado. Solo si el laboratorio no tiene | 2 m y 1 | Cautín y soldadura del laboratorio |  |
| D11 | **Cloruro férrico x 25 g** [ficha de la tienda] | Grabado (atacado) de la placa de cobre D1 para formar los electrodos | 1 | Cloruro férrico x 1 lb (sobra para muchas placas) | En carrito 2026-11-28 · Electrónicos Caldas · COP$ 3.250 (SKU CLFE-25g) |

## Grupo B — Pantalla (prioridad 2)

| ID | Referencia exacta | Qué es / para qué | Cant. | Equivalente aceptable | ¿Encontrado? / Tienda / Precio |
|---|---|---|---|---|---|
| B1 | **LCD 20×4 2004A con adaptador I2C PCF8574T** (HD44780), **ya lo tiene el equipo**. El equipo también tiene un **OLED 0.96" SSD1306 (128×64, I2C)**; se prueban los dos con `firmware/tools/lcd_check` (`-DDISPLAY_BACKEND=lcd2004` u `oled`) y **se deja el que se vea y funcione mejor**. Comprar el **LCD 16×2 1602A azul con I2C** (ref. 1602A-BB-I2C) [hoja] **solo si `firmware/tools/lcd_check` falla** con el 2004A | Pantalla del prototipo: εr y humedad | 1 | Cualquier LCD 20×4 o 16×2 con adaptador I2C PCF8574 |  |

## Grupo C — Alimentación autónoma (opcional, no descartado)

| ID | Referencia exacta | Qué es / para qué | Cant. | Equivalente aceptable | ¿Encontrado? / Tienda / Precio |
|---|---|---|---|---|---|
| C0 | **Power bank USB** de 5 V (cualquier tienda) [genérico] | **Opción recomendada**: se conecta al USB de la placa. Sin cargador ni regulador | 1 | Cargador USB de pared |  |
| C1 | Batería **Li-ion 18650, 3.7 V, 1500 mAh** (ref. BRL18650-1500) [ficha de la tienda] | Batería propia (opción) | 1 | 18650 protegida de marca conocida |  |
| C2 | Portapilas **1 × 18650** con cables (ref. BH18650-1) [ficha de la tienda] | Soporte de la batería | 1 | — |  |
| C3 | Módulo cargador **HW-373** (TP4056, USB-C, con protección) [hoja] | Carga la batería y la protege. Desconectar la carga mientras se usa el equipo | 1 | Otro TP4056 **con** protección |  |
| C4 | Regulador **MCP1700-3302E** (TO-92, 3.3 V, 250 mA, baja caída) [hoja] | Pasa de 3.0 a 4.2 V a 3.3 V para el pin 3V3 de la placa | 1 | Otro LDO de 3.3 V con caída < 0.3 V |  |
| C5 | Capacitor cerámico **1 µF X7R**, ≥ 10 V [hoja] | Entrada y salida del MCP1700 (1 µF cada una) | 2 | — |  |
| C6 | Interruptor deslizante **SS-12D00G3** (SPDT, 300 mA) [ficha de la tienda] | Encender y apagar | 1 | Cualquier interruptor de 300 mA o más |  |

## Grupo E — Temperatura de la muestra (opcional)

| ID | Referencia exacta | Qué es / para qué | Cant. | Equivalente aceptable | ¿Encontrado? / Tienda / Precio |
|---|---|---|---|---|---|
| E1 | Sensor de temperatura **DS18B20** (ref. DS18B20, ±0.5 °C) [ficha de la tienda] y una resistencia de 4.7 kΩ | Registrar la temperatura de la muestra en cada medición | 1 y 1 | Cualquier termómetro del laboratorio, anotando el dato a mano |  |

## Dónde conseguir cada pieza (Electrónicos Caldas, 2026-11-23)

| Pieza | Producto | Precio y stock | Cómo se validó | Verificar al comprar |
|---|---|---|---|---|
| A1 · 74HC14 | [74HC14, ref. SN74HC14N / TC74HC14APF](https://www.electronicoscaldas.com/es/circuitos-digitales-74hc-series/222-compuerta-not-schmitt-trigger-74hc14.html) | COP$ 2.850 · 211 en stock | Hojas de TI (SCLS085K) y Toshiba leídas: 6 inversores Schmitt, VCC 2 a 6 V, DIP-14. Foto de la ficha: DIP-14. 'TC74HC14APF' probablemente es TC74HC14AP(F), con (F) = libre de plomo (inferencia) | La foto de la ficha muestra DIP-14 con patillas; al recibir, comprobar que diga HC y no HCT |
| A2, A5 · Capacitores | [Capacitores ceramicos multilayer](https://www.electronicoscaldas.com/es/capacitores-condensadores/497-capacitores-ceramicos-multilayer.html) | 22 pF -5 %: COP$ 350 · 100 nF ±20 %: COP$ 300 (carrito 2026-11-28) · en stock | Menú leído: 10, 47 y 100 pF solo ±20 %; **22 pF - 5%** es la única opción al 5 %, y coincide con SPC MC0805N220J (hoja). 100 nF ±20 % | Elegir **22 pF - 5%** y 50 V. Pedir el número de parte (MC0805N220J...). No comprar los de disco ni los de ±20 % |
| A6 · Resistencias | [Resistencias MF 1%](https://www.electronicoscaldas.com/es/resistencias-fijas-variables/295-resistencias-de-precision-mf-tolerancia-1.html) | COP$ 190 c/u · en stock | Menú con 47 k a 330 k y 1/4 W. Hoja Multicomp MF25: ±1 %, ±50 ppm/°C | Elegir 250 mW y cada valor |
| A7 · Protoboard | [WB-102 (840)](https://www.electronicoscaldas.com/es/otros-productos-electronicos/142-protoboard-wb-102.html)<br>[MB102 (830)](https://www.electronicoscaldas.com/es/otros-productos-electronicos/577-protoboard-mb102.html) | COP$ 16.400 · 5 u.<br>COP$ 12.000 · 1 u. | Solo la ficha | Contactos firmes |
| A8 · Cables | [Jumpers dupont](https://www.electronicoscaldas.com/es/cables-alambres/448-cables-para-puentes-y-conexiones-rapidas.html) | COP$ 125 c/u · en stock | Solo la ficha. Menú: género y 10 o 20 cm | Elegir género y largo |
| A9 · Zócalo DIP | [Base DIP](https://www.electronicoscaldas.com/es/bases-c-integrados/127-base-para-circuito-integrado-dip.html) | COP$ 250 (carrito 2026-11-28) · en stock | Solo la ficha. Menú con la opción de 14 pines | Elegir 14 pines |
| A10 · 10 µF | [Capacitores electrolíticos](https://www.electronicoscaldas.com/es/capacitores-condensadores/77-capacitor-electrolitico.html) | COP$ 130 (10 µF 35 V, carrito 2026-11-28) · en stock | Solo la ficha. Menú con 10 µF y varios voltajes | Elegir 10 µF y 10 o 16 V |
| D1 · Placa de cobre | [Baquelita FR-2 19.9x9](https://www.electronicoscaldas.com/es/circuitos-impresos-pcb-soldadura/1551-circuitos-impresos-baquelita-virgen-19-9x9.html)<br>[Baquelita FR-2 20x20](https://www.electronicoscaldas.com/es/circuitos-impresos-pcb-soldadura/143-circuitos-impresos-baquelita-virgen-20x20.html) | COP$ 5.400 · 1 u.<br>COP$ 12.000 · 5 u. | Solo la ficha. FR4 de una y dos caras: agotados | Preferible FR4; con baquelita, sellar con barniz |
| D5 · Placa universal | [Impreso universal 5x7 cm](https://www.electronicoscaldas.com/es/circuitos-impresos-pcb-soldadura/1704-circuito-impreso-universal-5-cm-x-7-cm.html) | COP$ 1.200 · en stock el 2026-11-28 | Ficha leída el 2026-11-28: impreso universal de una cara, 5 × 7 cm | — |
| D6 · Caja | [BOX-20x15x8](https://www.electronicoscaldas.com/es/cajas-gabinetes-organizadores/718-caja-plastica-box-20x15x8.html) | COP$ 24.250 · 25 u. | Solo la ficha: 20 × 15 × 8 cm | Medir el interior |
| D7 · Cable 4 hilos | [Cable telefónico de 4 hilos](https://www.electronicoscaldas.com/es/cables-alambres/878-cable-telefonico-de-4-hilos-x-metro.html) | COP$ 518 / m · 141 en stock | Solo la ficha: plano, flexible, 2 pares | Elegir color |
| D8 · Termoencogible | [Tubo termoencogible](https://www.electronicoscaldas.com/es/ferreteria-hardware/1175-tubo-termoencogible.html) | COP$ 510 / m (carrito 2026-11-28) · en stock | Solo la ficha: 2 a 1, 125 °C. Menú de diámetros | Elegir 3 mm |
| D9 · Tornillos | [Tornillos #4-40](https://www.electronicoscaldas.com/es/ferreteria-hardware/932-tornillos-tipo-maquina-rosca-4-40.html)<br>[Tuercas #4-40](https://www.electronicoscaldas.com/es/ferreteria-hardware/933-tuerca-para-tornillos-tipo-maquina-rosca-4-40.html) | COP$ 210 c/u<br>COP$ 555 c/u | Solo la ficha | Elegir largo de 3/8 o 1/2 pulgada |
| D10 · Soldadura y cautín | [Soldadura 60/40 por metro](https://www.electronicoscaldas.com/es/circuitos-impresos-pcb-soldadura/171-soldadura-estano-plomo-60-40-por-metros.html)<br>[Cautín 40 W](https://www.electronicoscaldas.com/es/herramientas-para-electronica/1261-cautin-de-40w.html) | COP$ 2.150 / m · 19 u.<br>COP$ 9.000 · 10 u. | Solo la ficha. La soldadura 60/40 contiene plomo | Ventilar y lavarse las manos; cautín de 110 V |
| D11 · Cloruro férrico | [Cloruro ferrico x 25 g](https://www.electronicoscaldas.com/es/circuitos-impresos-pcb-soldadura/141-cloruro-ferrico.html)<br>[Cloruro ferrico x 1 lb](https://www.electronicoscaldas.com/es/circuitos-impresos-pcb-soldadura/665-cloruro-ferrico-1-lb.html) | COP$ 3.250 · en stock<br>COP$ 17.000 · en stock | Solo la ficha (stock verificado el 2026-11-25) | Corrosivo y mancha: guantes, gafas, recipiente plástico; no verter al desagüe |
| B1 · LCD | [LCD 1602A + I2C](https://www.electronicoscaldas.com/es/displays-lcd-alfanumericos-y-graficos/1736-display-lcd-16x2-1602a-azul-con-i2c.html) | COP$ 15.600 · 10 u. | Solo si el 2004A del equipo falla en `lcd_check`. La ficha dice 5 V. Hojas: HD44780U 2.7 a 5.5 V; PCF8574 (TI) 2.5 a 6 V | Probar a 3.3 V y ajustar el contraste |
| C1 · Batería | [Batería 18650 1500 mAh](https://www.electronicoscaldas.com/es/fuentes-adaptadores-baterias/1719-bateria-recargable-de-litio-3-7-v-18650-1500mah.html) | COP$ 14.900 · 17 u. | Solo la ficha; no dice si trae protección | Pedir que sea protegida |
| C2 · Portapilas | [Conector 1 x 18650](https://www.electronicoscaldas.com/es/conectores-y-bases-para-pilas-y-baterias/1720-conector-bateria-1-x-18650.html) | COP$ 1.400 · 41 u. | Solo la ficha | — |
| C3 · Cargador | [HW-373 (TP4056 USB-C)](https://www.electronicoscaldas.com/es/drivers-de-potencia/1722-modulo-de-carga-con-tp4056.html) | COP$ 4.100 · 10 u. | Hoja HW-373: entrada 4.5 a 5.5 V, hasta 1 A, protección incorporada; OUT+/OUT− se desconectan al cargar | No usar el equipo mientras carga |
| C4 · Regulador | [MCP1700-3302E](https://www.electronicoscaldas.com/es/reguladores-referencias-conversores-de-voltaje/217-regulador-mcp1700-3302e.html) | COP$ 2.800 · 133 u. | Hoja Microchip: entrada 2.3 a 6 V, 250 mA, caída típica 178 mV a 250 mA, capacitores de 1 µF | Medir el consumo real antes de usarlo |
| C6 · Interruptor | [SS-12D00G3](https://www.electronicoscaldas.com/es/switches-teclados/1666-interruptor-deslizante-spdt-on-on-ss-12d00g3.html) | COP$ 350 · 27 u. | Solo la ficha: SPDT, 300 mA, 30 V DC | — |
| E1 · Temperatura | [DS18B20](https://www.electronicoscaldas.com/es/sensores-de-temperatura/325-sensor-de-temperatura-ds18b20.html) | COP$ 5.600 · 76 u. | Solo la ficha: ±0.5 °C, −55 a 125 °C | Opcional |
| D2, D3, C0 · No están | **No están en esta tienda**: acrílico, barniz, cinta de cobre, power bank, convertidor de nivel, elevador de 5 V | — | Búsqueda del sitio sin resultados | Acrílico: taller de acrílicos; barniz: ferretería o pinturas; power bank: cualquier tienda |

**Carrito de Electrónicos Caldas, 2026-11-28:** COP$ 26.838 por A1, A2, A5, A6, A9, A10, D1, D7, D8 y D11 (suma verificada contra las capturas del carrito); con la placa universal D5 (COP$ 1.200) son **COP$ 28.038**. No incluye caja (D6), tornillos (D9), soldadura y cautín (D10), acrílico, barniz, power bank ni el recipiente de la muestra.

**Costo aproximado en la tienda local (v2, precios base de la ficha):** A + D + B ≈ COP$ 93.400; con batería propia (C) ≈ COP$ 117.250; con DS18B20 y cautín ≈ COP$ 131.850. Estos totales son de la v2 del 2026-11-23: incluyen B1 (COP$ 15.600, que ya no se compra si el 2004A funciona) y no incluyen D11 (COP$ 3.250). Precios base de la ficha; no incluye acrílico, barniz, power bank ni el recipiente de la muestra.

**Qué se confirma y qué no:** no se puede afirmar al 100 % que el proyecto funcione; ver la sección 6 del PDF.
