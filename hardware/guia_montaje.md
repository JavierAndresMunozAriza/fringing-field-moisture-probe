# Guía de montaje paso a paso — sonda capacitiva de campo marginal

Estado: v1 (2026-11-28). Para estudiantes que nunca han soldado ni armado un oscilador. Complementa (no reemplaza) a [guia_prototipo_final.md](guia_prototipo_final.md). Lista de compras: [BOM.md](BOM.md). Pines de la ESP32: [pinout.md](pinout.md). Prueba de banco con simulación: [cableado_prueba.md](cableado_prueba.md). Medición con muestras: [../docs/plan_de_medicion.md](../docs/plan_de_medicion.md). Compilar y cargar el firmware: [../firmware/README.md](../firmware/README.md).

Las figuras están en la carpeta `figuras/` (Figura 1 a Figura 10; índice en el Anexo C).

---

## 0. Cómo usar esta guía

### 0.1 Orden de trabajo

Haga las secciones en este orden. No salte una fase: cada una comprueba algo que la siguiente necesita.

| Orden | Sección | Qué hace | Tiempo orientativo |
|---|---|---|---|
| 1 | 1 a 5 | Leer: qué se construye, qué es cada pieza, herramientas, seguridad | 1 h |
| 2 | 6 (Fase 1) | Oscilador en la protoboard, conectado a la ESP32 | 2 a 3 h |
| 3 | 7 (Fase 2) | Calibrar el oscilador con capacitores de 22 pF | 2 h |
| 4 | 8 (Fase 3) | Hacer la sonda: atacar la baquelita, medir, soldar cables, barnizar, montar | 3 h de trabajo + secado del barniz |
| 5 | 9.1 a 9.6 (el paso 9.4 lo manda a 10.1 a 10.3) | Soldar el oscilador y el cable en la placa universal, revisarlo sin el chip e insertar el chip | 4 a 6 h |
| 6 | 10.4 y 10.5 | Conectar el cable del cabezal a la ESP32 | 0.5 h |
| 7 | 9.7 y 9.8 | Repetir las pruebas de las fases 1 y 2 con la placa soldada; conectar los electrodos | 2 h |
| 8 | 11 | Primer encendido completo y pruebas finales | 1 h |
| 9 | 12 y 13 | Resolver problemas; lista final; seguir con el plan de medición | — |

ASSUMPTION: los tiempos son estimaciones para alguien que lo hace por primera vez; no se han medido. El secado del barniz depende del producto (lea el envase).

### 0.2 Símbolos

| Símbolo | Significa |
|---|---|
| ✅ | Verificación: compruebe esto antes de seguir. Si no se cumple, vaya a la sección 12 |
| ⚠ | Cuidado: riesgo de dañar una pieza o de lastimarse |
| 💡 | Consejo práctico |
| `ASSUMPTION:` | Dato que no está verificado ni medido en este proyecto; tómelo como orientación |

### 0.3 Reglas de oro

1. **Todo funciona a 3.3 V.** Nunca conecte nada a 5 V.
2. **Desconecte el USB antes de mover cualquier cable o pieza.**
3. **Un paso = una acción.** Al terminar cada paso, márquelo con lápiz.
4. **Anote todo** (valores medidos, número de capas de barniz, qué resistencia usó) en una libreta. Lo necesitará para el informe.

---

## 1. ¿Qué estamos construyendo?

### 1.1 La idea en sencillo

Un **capacitor** son dos piezas de metal (conductores) separadas por un aislante. Si se les pone una tensión (V), guardan carga eléctrica (Q). La **capacitancia** C = Q / V dice cuánta carga guardan por cada voltio; se mide en faradios (F). Aquí los valores son muy pequeños: **picofaradios** (1 pF = 10⁻¹² F).

Nuestra sonda es un capacitor "abierto": **dos tiras de cobre una al lado de la otra**, sobre la misma cara de una placa (L = 100 mm de largo, w = 10 mm de ancho, g = 5 mm de separación). El campo eléctrico (E, en V/m) no se queda entre las tiras: **sale de una tira, hace un arco por encima y entra en la otra**, como los arcos de agua de una fuente. Ese campo que "se desborda" hacia arriba es el **campo marginal** (en inglés, *fringing field*).

Si encima de las tiras se pone café o madera, parte de esos arcos atraviesa el material. Cada material tiene una **permitividad relativa** εr: un número que dice cuánto "ayuda" el material a guardar carga comparado con el aire (εr del aire ≈ 1). El agua tiene una εr mucho más alta que el grano o la madera secos, así que **más humedad → más εr → más capacitancia**.

### 1.2 ¿Cómo se mide una capacitancia tan pequeña?

Con un **oscilador**: un circuito que produce una señal cuadrada que sube y baja sola, muchas veces por segundo. Funciona así (analogía de un balde):

- La resistencia R es como un grifo y el capacitor C es como un balde.
- El chip 74HC14 mira el nivel del balde: cuando se llena hasta una marca alta, cambia y empieza a vaciarlo; cuando baja a una marca baja, cambia y empieza a llenarlo otra vez.
- **Balde más grande (más C) o grifo más cerrado (más R) → cada ciclo tarda más → menos ciclos por segundo (menor frecuencia).**

El tiempo de un ciclo es el **período** T (en segundos); la **frecuencia** es f = 1 / T (en hertz, Hz). El modelo del proyecto a 3.3 V es:

> T ≈ R · C · 0.942

La ESP32 **cuenta los ciclos** durante 20 ms y con eso calcula el período. Si la capacitancia de la sonda sube, el período sube y la frecuencia baja.

Hay **dos osciladores** en el mismo chip:

- El **de la sonda**: su capacitor son los electrodos (más lo fijo del circuito).
- El **de referencia**: su capacitor es fijo (22 pF). Si cambian la temperatura o la alimentación, los dos cambian casi igual; al dividir uno entre otro, ese cambio se cancela.

![Figura 1: diagrama de bloques del sistema](figuras/F01_bloques.svg)

*Figura 1. El cabezal (electrodos + placa del oscilador) se une con un cable de 4 hilos al cuerpo (ESP32-S3, pantalla LCD y alimentación USB o power bank); la muestra va en un recipiente sobre los electrodos.*

### 1.3 Qué mide y qué NO mide

| Sí mide | NO mide directamente |
|---|---|
| La frecuencia y el período de cada oscilador | La humedad |
| Después de calibrar con capacitores conocidos (Fase 2): la capacitancia en pF | La εr sin conocer la capacitancia del aire |
| Después de medir el aire: una estimación de εr (con un modelo **no validado** de ≈ 0.84 pF por unidad de εr) | |

**La humedad solo se obtiene con una calibración**: se miden muestras cuya humedad se conoce por estufa (gravimetría) y se ajusta una curva por material. Mientras eso no exista, la pantalla dice `H2O NO CAL`. Nunca invente una fórmula de humedad. Procedimiento: [../docs/plan_de_medicion.md](../docs/plan_de_medicion.md).

### 1.4 ¿Cómo se inicia el equipo?

1. Se conecta el USB (computador o power bank) al puerto **UART** de la placa ESP32-S3-DevKitC-1.
2. La ESP32 arranca sola. El botón **EN** la reinicia.
3. El firmware prepara la pantalla, cuenta los pulsos de los dos osciladores en ventanas de 20 ms, promedia 8 medidas y actualiza la pantalla y el puerto serie cada 0.5 s aproximadamente (constantes `CAL_GATE_US`, `CAL_AVG_WINDOW` y `CAL_REPORT_PERIOD_MS` en `firmware/src/calibration/calibration.h`).
4. Lo que se ve sin calibración (textos de `firmware/src/ui/ui_screen.c`):

| Fila del LCD | Texto | Significado |
|---|---|---|
| 1 | `f 339.09 kHz` (ejemplo) | Frecuencia del oscilador de la sonda en kHz |
| 2 | `C   NO CAL` | Falta la calibración con capacitores |
| 3 | `eps_r --` | Falta εr (necesita la calibración y el aire) |
| 4 | `H2O NO CAL` | Falta la calibración con muestras |

Si no llegan pulsos, la fila 1 dice `NO SIGNAL`.

---

## 2. Qué es cada cosa (glosario ilustrado)

"En el carrito" = pedido de Electrónicos Caldas del 2026-11-28 ([BOM.md](BOM.md)).

### 2.1 Piezas electrónicas

| Pieza | Qué es | Para qué sirve aquí | Cuántas | Cómo se reconoce |
|---|---|---|---|---|
| **Electrodos** (E1 y E2) | Las dos tiras de cobre de 100 × 10 mm, separadas 5 mm | Son la sonda: el "capacitor abierto" que siente la muestra. E1 va a la entrada del oscilador (pin 1); E2 va a tierra (GND) | 2 tiras (se hacen en la Fase 3) | Tiras de cobre brillante sobre la baquelita |
| **74HC14** | Circuito integrado con 6 **inversores Schmitt** (compuertas que invierten la señal y tienen dos umbrales, uno para subir y otro para bajar: eso es lo que hace oscilar al circuito) | Un solo chip tiene los dos osciladores y sus dos **búferes** (compuertas que copian la señal y la refuerzan para mandarla por el cable) | 3 en el carrito (1 en uso + repuestos) | Chip negro de 14 patas en dos filas (DIP-14), texto `74HC14` (SN74HC14N de TI o TC74HC14AP de Toshiba). ⚠ Debe decir **HC**, no **HCT**. Tiene una muesca semicircular o un punto en el extremo del **pin 1** |
| **Zócalo DIP-14** | Base de plástico con 14 contactos metálicos | Se suelda a la placa y el chip se enchufa en él: el chip no se calienta al soldar y se cambia sin desoldar | 2 | Marco de plástico con 14 agujeros con resorte; también tiene muesca |
| **Resistencias 1 %** | Piezas que limitan la corriente; su valor se mide en ohmios (Ω). "1 %" = su valor real está dentro de ±1 % del nominal | Son el "grifo" de cada oscilador: R_sonda y R_ref. Se prueban varias para elegir la frecuencia | 3 de cada valor: 47 kΩ, 68 kΩ, 100 kΩ, 150 kΩ, 220 kΩ (15 en total) | Cilindro pequeño con 2 patas y 5 bandas de color (ver tabla 2.3). Confirme siempre con el multímetro |
| **Capacitor 22 pF C0G** | Capacitor cerámico de 22 pF, ±5 %, 50 V. "C0G" (o NP0) = tipo de cerámica muy estable con la temperatura | 1 es el capacitor fijo del oscilador de referencia; los demás reemplazan a la sonda en las Fases 1 y 2 (1, 2, 3 y 4 en paralelo = 22, 44, 66 y 88 pF) | 10 | Lenteja pequeña con 2 patas. Valor típico de marcado: `220J` (22 × 10⁰ pF; J = ±5 %), no verificado en la pieza: mídalo con el LCR |
| **Capacitor 100 nF** | Capacitor cerámico de 100 nF (= 100 000 pF), 25 V. **No tiene polaridad** | **Desacople**: una pequeña reserva de carga pegada al chip, que absorbe los picos de corriente cuando las compuertas cambian. Va entre el pin 14 y el pin 7 | 5 | Lenteja con 2 patas; marcado habitual `104` (10 × 10⁴ pF) |
| **Capacitor 10 µF electrolítico** | Capacitor grande (10 µF, 35 V). **Tiene polaridad**: una pata es + y otra − | Reserva de energía a la entrada de la alimentación del cabezal, porque llega por un cable de 40 a 50 cm | 2 | Cilindro pequeño con una **franja** clara marcada con signos `−` en el lado negativo. La **pata larga es +** (va a 3V3); la de la franja es − (va a GND). ⚠ Al revés puede calentarse o dañarse |
| **ESP32-S3-DevKitC-1** | Placa con el microcontrolador (un pequeño computador) ESP32-S3 | Cuenta los pulsos, calcula y maneja la pantalla | 1 (ya la tiene el equipo) | Placa con dos filas de pines macho (encabezados **J1** y **J3**) y dos conectores USB-C (use el marcado **UART**) |
| **LCD 2004A + PCF8574T** | Pantalla de 20 columnas × 4 filas con un adaptador I2C (comunicación por 2 hilos: SDA datos, SCL reloj) | Muestra la frecuencia, la capacitancia, εr y la humedad | 1 (ya la tiene el equipo) | Pantalla con una placa pequeña soldada detrás con 4 pines: GND, VCC, SDA, SCL, y un potenciómetro azul (contraste) |

### 2.2 Materiales de montaje y herramientas de medida

| Pieza | Qué es | Para qué sirve aquí | Cuántas | Cómo se reconoce |
|---|---|---|---|---|
| **Protoboard** | Tablero con agujeros conectados por dentro, para armar circuitos sin soldar | Fases 1 y 2 (pruebas). El montaje final NO va en protoboard: sus contactos añaden pF variables | 1 (ya la tiene el equipo) | Ver 6.1 |
| **Placa universal 5 × 7 cm** (impreso universal) | Placa perforada con agujeros cada 2.54 mm (valor típico) y cobre alrededor de cada agujero, para soldar | El oscilador definitivo, pegado a los electrodos (Fase 4) | **Falta comprar** (D5) | Placa de 5 × 7 cm llena de agujeros con anillos de cobre por una cara |
| **Cable telefónico de 4 hilos** | Cable plano con 4 conductores flexibles aislados | Une el cabezal con la ESP32: OUT_P, GND, OUT_R, 3V3 | 1 m en el carrito (se usan 40 a 50 cm; el resto sirve para los cables cortos a los electrodos) | Cable plano blanco con 4 hilos de colores |
| **Cables Dupont** | Cables con terminales macho (punta) o hembra (agujero) | Conexiones de prueba; en el cable final, los terminales hembra que se enchufan en la ESP32 | Los tiene el equipo (macho-macho, macho-hembra, hembra-hembra) | Cables de colores con terminales cuadrados negros |
| **Termoencogible 3 mm** | Tubo de plástico que se encoge con calor (2:1, 125 °C según la ficha) | Aislar las uniones soldadas del cable | 1 m | Tubo negro flexible de 3 mm de diámetro |
| **Baquelita FR-2** | Placa rígida de papel con resina (aislante), con una capa de cobre en una cara | Base de los electrodos: se le quita el cobre sobrante y quedan las dos tiras | 1 placa de 199 × 90 mm (19.9 × 9 cm) | Placa color crema/café con una cara de cobre |
| **Cloruro férrico** | Sal química que, disuelta en agua, disuelve el cobre | "Atacar" la baquelita: quitar el cobre que no está protegido | 25 g | Polvo o cristales oscuros. ⚠ Corrosivo, mancha la ropa y la piel |
| **Acrílico 3 mm** | Lámina plástica transparente y rígida | Base plana y aislante donde se fijan la baquelita y la placa universal | **Falta comprar** (recomendado 200 × 100 mm) | Lámina transparente, a veces con papel protector |
| **Barniz aislante transparente** | Laca que forma una película aislante | Capa fina sobre el cobre: evita que el cobre toque la muestra y sella la baquelita | **Falta comprar** | Frasco o aerosol de barniz/laca transparente |
| **Medidor LCR** | Instrumento que mide inductancia (L), capacitancia (C) y resistencia (R) | Medir los capacitores de 22 pF y la capacitancia entre las tiras | Del laboratorio | Instrumento con pinzas o zócalo y escala en pF |
| **Multímetro** | Instrumento que mide tensión (V), resistencia (Ω) y continuidad (pitido) | Revisar conexiones, valores de R y que no haya cortos | Del laboratorio o del equipo | Perilla con modos V, Ω y el símbolo de continuidad (un altavoz o un diodo) |
| **Cautín 40 W** (soldador) | Herramienta con punta caliente para derretir el estaño | Soldar | Del laboratorio, o comprar (D10) | Lápiz con punta metálica y cable a 110 V; necesita un soporte |
| **Estaño 60/40 con resina** | Alambre de 1 mm de 60 % estaño y 40 % plomo, con resina (fundente) dentro | Une eléctricamente las patas al cobre | Del laboratorio, o comprar 2 m (D10) | Alambre gris en carrete. ⚠ **Contiene plomo**: trabaje con ventilación, no coma ni beba mientras suelda y **lávese las manos al terminar** |

### 2.3 Código de colores de las resistencias de 1 % (5 bandas)

Código estándar de 5 bandas: 3 cifras, multiplicador y tolerancia (marrón = 1 %). Léalo empezando por el lado opuesto a la banda marrón de tolerancia, que suele estar un poco separada. 💡 Aun así, **mida cada resistencia con el multímetro** antes de usarla.

| Valor | Banda 1 | Banda 2 | Banda 3 | Multiplicador | Tolerancia |
|---|---|---|---|---|---|
| 47 kΩ | amarillo | violeta | negro | rojo (×100) | marrón |
| 68 kΩ | azul | gris | negro | rojo (×100) | marrón |
| 100 kΩ | marrón | negro | negro | naranja (×1000) | marrón |
| 150 kΩ | marrón | verde | negro | naranja (×1000) | marrón |
| 220 kΩ | rojo | rojo | negro | naranja (×1000) | marrón |

---

## 3. Herramientas y materiales

### 3.1 Lista de verificación

Marque cada casilla cuando la pieza esté sobre la mesa.

**Del carrito (2026-11-28):**

- [ ] 74HC14 × 3 (verifique que digan **HC**, no HCT)
- [ ] Zócalo DIP-14 × 2
- [ ] Capacitor cerámico 22 pF 5 % 50 V × 10
- [ ] Resistencias 1 %: 47 k, 68 k, 100 k, 150 k y 220 kΩ, 3 de cada una
- [ ] Capacitor cerámico 100 nF 25 V × 5
- [ ] Capacitor electrolítico 10 µF 35 V × 2
- [ ] Cable telefónico de 4 hilos, 1 m
- [ ] Termoencogible 3 mm, 1 m
- [ ] Baquelita FR-2 19.9 × 9 cm
- [ ] Cloruro férrico 25 g

**Ya los tiene el equipo:**

- [ ] ESP32-S3-DevKitC-1 N16R8 y su cable USB
- [ ] LCD 2004A con adaptador PCF8574T
- [ ] Protoboard
- [ ] Cables Dupont macho-macho, macho-hembra y hembra-hembra
- [ ] Computador con Zephyr instalado (ver [../firmware/README.md](../firmware/README.md))

**Del laboratorio (o comprar):**

- [ ] Medidor LCR
- [ ] Multímetro con modo continuidad
- [ ] Cautín de 40 W con soporte y esponja húmeda
- [ ] Estaño 60/40 con resina de 1 mm
- [ ] Calibrador (pie de rey) para medir los 5 mm entre tiras

**Herramientas comunes (no están en el BOM; ASSUMPTION: se consiguen en el laboratorio o en casa):**

- [ ] Alicate de corte (cortafrío) y pelacables
- [ ] Pinzas de punta
- [ ] Bisturí o cúter y regla metálica
- [ ] Guantes de nitrilo y gafas de seguridad
- [ ] Recipiente de plástico o vidrio (nunca metálico) para el cloruro férrico, y una botella de plástico con tapa para guardarlo después
- [ ] Esponjilla o lija muy fina, jabón de loza, toallas de papel
- [ ] Alcohol isopropílico (para limpiar resina y grasa)
- [ ] Marcador permanente y cinta de enmascarar (para rotular)
- [ ] Taladro pequeño y brocas para los tornillos
- [ ] Secador de pelo o pistola de calor (para el termoencogible)
- [ ] Tornillos #4-40 o M3 con tuerca (D9 del BOM)

### 3.2 Qué falta comprar

| Qué | Dónde | Nota |
|---|---|---|
| Placa universal 5 × 7 cm (D5, ref. PY-5CMx7CM) | Electrónicos Caldas, COP$ 1.200 | **Obligatoria**: el oscilador final va soldado |
| Acrílico 3 mm, recomendado 200 × 100 mm (D2) | Taller de acrílicos | No lo vende la tienda |
| Barniz o laca aislante transparente (D3) | Ferretería o tienda de pinturas | No lo vende la tienda |
| Cautín 40 W y estaño 60/40 (D10) | Electrónicos Caldas | Solo si el laboratorio no tiene |
| Tornillos y tuercas #4-40 (D9) | Electrónicos Caldas | O tornillos M3 con tuerca |

---

## 4. ¿Son indispensables el acrílico y el barniz?

**Barniz: sí.** El diseño base de la Entrega 1 lo exige. Evita que el cobre toque la muestra (corriente de fuga, corrosión y contacto directo con la humedad) y además sella la baquelita FR-2, que absorbe humedad.

**Acrílico: sí para la entrega final; opcional para las primeras pruebas.** Lo pide el documento de la Entrega 1 ("sonda de cobre sobre acrílico") y da una base rígida, plana y aislante para fijar todo. Para las primeras pruebas se puede trabajar solo con la baquelita, que ya es aislante y rígida. Que el diseño final lleve acrílico es **juicio de ingeniería del autor, no un resultado medido**.

---

## 5. Seguridad

| Riesgo | Qué hacer |
|---|---|
| ⚠ **Más de 3.3 V en la ESP32** | Todo se alimenta del pin **3V3** de la ESP32. Ningún pin recibe más de 3.3 V. **Nunca use el pin 5V.** Lea la serigrafía (las letras impresas junto a cada pin) antes de enchufar |
| ⚠ **Pantalla a 5 V** | Nunca alimente el adaptador del LCD con 5 V: sus resistencias de pull-up pondrían 5 V en GPIO1 y GPIO2, y esos pines no los toleran |
| ⚠ **Cables movidos con tensión** | **Desconecte el USB antes de mover cualquier cable o pieza.** Un cable suelto puede hacer un corto |
| ⚠ **Cautín** | La punta quema (valor típico: más de 300 °C, no medido). Déjelo siempre en su soporte, nunca sobre la mesa. No toque la punta ni el metal cercano. Desconéctelo al terminar y déjelo enfriar |
| ⚠ **Plomo** (estaño 60/40) | Trabaje con ventilación y sin respirar el humo directamente. No coma ni beba en la mesa. **Lávese las manos** al terminar |
| ⚠ **Cloruro férrico** | Corrosivo y mancha. Guantes de nitrilo, gafas y ropa vieja. Recipiente de plástico o vidrio, nunca metálico. **No lo vierta al desagüe** (ver 8.1.7) |
| ⚠ **Chip al revés** | Un 74HC14 al revés pone la alimentación en pines equivocados y se calienta. Revise la muesca antes de conectar el USB |
| ⚠ **Electrolítico al revés** | Pata larga (+) a 3V3; franja (−) a GND. Al revés puede calentarse o inflarse |
| ⚠ **Polvo de baquelita** | Al cortar o perforar la FR-2, hágalo con ventilación y limpie el polvo con un trapo húmedo (consejo general, no medido) |

---

## 6. FASE 1: oscilador en la protoboard

**Objetivo:** armar los dos osciladores en la protoboard, con un capacitor de 22 pF en lugar de la sonda, conectarlos a la ESP32 y ver una frecuencia estable.

**Criterio para pasar a la Fase 2:** frecuencia de ≈ 1 MHz o menos en ambos osciladores, estable; registre 100 lecturas y calcule la dispersión.

### 6.1 Cómo es una protoboard por dentro

- Las **filas numeradas** (1, 2, 3…) tienen dos grupos de 5 agujeros: uno del lado **a-e** y otro del lado **f-j**. Los 5 agujeros de un grupo están unidos por dentro; llamaremos "tira" a cada grupo.
- El **canal central** separa el lado a-e del lado f-j: no hay conexión a través de él. El chip va **montado sobre el canal**.
- Los **rieles** son las líneas largas de los bordes, marcadas **rojo (+)** y **azul (−)**. Aquí: rojo = 3V3, azul = GND.
- ⚠ En algunas protoboards los rieles están **cortados a la mitad** (la línea de color se interrumpe). Compruébelo con el multímetro en continuidad entre un extremo y el otro del riel.

### 6.2 El chip 74HC14: dónde está cada pin

Con el chip **visto desde arriba y la muesca hacia arriba**, el pin 1 queda arriba a la izquierda; los pines 1 a 7 bajan por la izquierda y los pines 8 a 14 suben por la derecha. **El pin 14 queda frente al pin 1** y el pin 8 frente al pin 7.

![Figura 3: pines del 74HC14 en este proyecto](figuras/F03_pines_74hc14.svg)

*Figura 3. Vista superior del 74HC14 (DIP-14): función de cada pin en este proyecto, con el código de colores (rojo 3V3, negro GND, azul OUT_P, verde OUT_R).*

| Pin | Nombre (hoja de TI) | Función en este proyecto |
|---|---|---|
| 1 | 1A | Entrada del oscilador de la sonda (aquí va E1, o el 22 pF en las Fases 1 y 2) |
| 2 | 1Y | Salida del oscilador de la sonda |
| 3 | 2A | Entrada del oscilador de referencia |
| 4 | 2Y | Salida del oscilador de referencia |
| 5 | 3A | Entrada del búfer de la sonda (unida al pin 2) |
| 6 | 3Y | Salida del búfer de la sonda → **OUT_P** |
| 7 | GND | Tierra |
| 8 | 4Y | Salida del búfer de la referencia → **OUT_R** |
| 9 | 4A | Entrada del búfer de la referencia (unida al pin 4) |
| 10 | 5Y | Sin usar (libre) |
| 11 | 5A | Sin usar: **a GND** |
| 12 | 6Y | Sin usar (libre) |
| 13 | 6A | Sin usar: **a GND** |
| 14 | VCC | Alimentación **3V3** |

💡 Las entradas sin usar (11 y 13) se conectan a GND porque una entrada "al aire" puede oscilar sola y meter ruido. Las salidas sin usar (10 y 12) se dejan libres: nunca conecte una salida a GND o a 3V3.

### 6.3 El esquema eléctrico

El esquema es el "mapa" de las conexiones, sin importar dónde está físicamente cada pieza.

![Figura 2: esquema eléctrico de la placa del oscilador](figuras/F02_esquema_oscilador.svg)

*Figura 2. Esquema completo: compuerta 1 = oscilador de la sonda (R_sonda de pin 2 a pin 1; E1 al pin 1, E2 a GND), compuerta 2 = oscilador de referencia (R_ref de pin 4 a pin 3; 22 pF de pin 3 a GND), compuertas 3 y 4 = búferes hacia OUT_P y OUT_R, desacoples de 100 nF y 10 µF.*

**Tabla de nodos.** Un **nodo** (o *net*) es un conjunto de puntos unidos eléctricamente. Si dos puntos están en el mismo nodo, deben tener continuidad (pitido).

| Nodo | Qué une | Notas |
|---|---|---|
| **3V3** | Pin 14 · pata + del 10 µF · una pata del 100 nF · ESP32 3V3 | Nunca más de 3.3 V |
| **GND** | Pin 7 · pin 11 · pin 13 · pata − del 10 µF · otra pata del 100 nF · capacitor de la sonda (22 pF en Fases 1 y 2; E2 en el montaje final) · C_ref 22 pF · ESP32 G | Tierra común |
| **Entrada sonda** | Pin 1 · R_sonda · capacitor de la sonda (22 pF en Fases 1 y 2; **E1** en el montaje final) | Nodo sensible: cables cortos |
| **Salida sonda** | Pin 2 · R_sonda · pin 5 | |
| **Entrada referencia** | Pin 3 · R_ref · C_ref 22 pF | |
| **Salida referencia** | Pin 4 · R_ref · pin 9 | |
| **OUT_P** | Pin 6 · ESP32 **GPIO4** (J1 pin 4) | Señal azul |
| **OUT_R** | Pin 8 · ESP32 **GPIO5** (J1 pin 5) | Señal verde |
| (libres) | Pin 10 y pin 12 | No conectar |

### 6.4 Elegir las resistencias (R) — cómo R y C fijan la frecuencia

El modelo del proyecto (a 3.3 V) es:

> T ≈ R · C · 0.942  y  f = 1 / T

**Ejemplo con R = 47 kΩ y C = 22 pF:**

1. R · C = 47 000 Ω × 22 × 10⁻¹² F = 1.034 × 10⁻⁶ s
2. T ≈ 1.034 × 10⁻⁶ s × 0.942 = 0.974 × 10⁻⁶ s = 0.974 µs
3. f = 1 / 0.974 µs ≈ 1.03 MHz (teórico)

El valor real será **menor**: las capacitancias parásitas (protoboard, cables, la entrada del chip) se suman a C, y el retardo del chip alarga el ciclo. Por eso la frecuencia **se mide**, no se supone.

**Frecuencias teóricas del modelo** (sin parásitas; las reales serán más bajas):

| R | C = 22 pF | C ≈ 11 pF (sonda en aire, estimado) |
|---|---|---|
| 47 kΩ | 1.03 MHz | 2.05 MHz ⚠ (rechazada) |
| 68 kΩ | 710 kHz | 1.42 MHz (al borde) |
| 100 kΩ | 483 kHz | 965 kHz |
| 150 kΩ | 322 kHz | 643 kHz |
| 220 kΩ | 219 kHz | 439 kHz |

ASSUMPTION: los "≈ 11 pF" de la sonda final son una estimación del proyecto (unos 10 pF fijos del circuito + ≈ 1 pF de los electrodos en aire); no están medidos.

**Límite del firmware:** la ESP32 cuenta durante 20 ms con un contador de 16 bits y **rechaza más de 30 000 cuentas**. 30 000 cuentas / 0.020 s = **1.5 MHz**. Por encima de eso la medición se descarta: hay que **subir R**.

**Por qué no bajar mucho la frecuencia:** con menos ciclos en 20 ms hay menos resolución. Por ejemplo, a 400 kHz se cuentan 400 000 Hz × 0.020 s = 8000 cuentas por ventana.

**Recomendación para empezar:**

| Resistencia | Valor inicial | Por qué |
|---|---|---|
| **R_ref** | **47 kΩ** | Con 22 pF da ≈ 1.03 MHz teórico: cerca de 1 MHz y por debajo de 1.5 MHz |
| **R_sonda** | **100 kΩ** | Es el valor de la caja más cercano a los ≈ 98 kΩ orientativos del diseño. Con la sonda final (≈ 11 pF estimados) daría ≈ 965 kHz; con 47 kΩ pasaría de 1.5 MHz y se rechazaría |

💡 Use desde la Fase 1 la **misma R_sonda que usará con la sonda final**. La pendiente de la calibración (Fase 2) es proporcional a R (≈ R × 0.942): si cambia R, hay que repetir la calibración.

### 6.5 Montaje paso a paso en la protoboard

![Figura 4: montaje en la protoboard (Fases 1 y 2)](figuras/F04_protoboard.svg)

*Figura 4. Vista superior de la protoboard con filas y columnas numeradas, rieles, el 74HC14, las resistencias, los capacitores y los cables, con su tabla de nodos.*

**Cómo leer las coordenadas.** Cada agujero se nombra con su **columna** (letra a–j) y su **fila** (número 1–20), igual que en la Figura 4. Los 5 agujeros a–e de una misma fila están unidos por dentro: son una "tira". Los 5 agujeros f–j de esa fila son otra tira. El canal del centro las separa. Los rieles de los lados se nombran **riel − izq.**, **riel − der.** y **riel + der.** (el riel + izquierdo no se usa). Los cables puente llevan una etiqueta (H1 a H5) en la figura.

**Dónde queda cada pin del chip.** El chip se coloca con el **pin 1 en e8** y la muesca hacia la fila 1:

| Fila | Lado a–e | Lado f–j |
|---|---|---|
| 8 | pin 1 (e8) | pin 14 (f8) |
| 9 | pin 2 (e9) | pin 13 (f9) |
| 10 | pin 3 (e10) | pin 12 (f10) |
| 11 | pin 4 (e11) | pin 11 (f11) |
| 12 | pin 5 (e12) | pin 10 (f12) |
| 13 | pin 6 (e13) | pin 9 (f13) |
| 14 | pin 7 (e14) | pin 8 (f14) |

💡 Hay un nodo que ocupa más de una fila: el del pin 1 se extiende a la fila 4 con el cable H1, y el del pin 3 se extiende a la fila 15 con el cable H3. Es normal: las resistencias no caben acostadas entre filas vecinas del chip, por eso se "alejan" los nodos con un cable.

**Antes de empezar:**

1. Desconecte el USB de la ESP32.
2. Si quedaron los puentes de la prueba de banco (GPIO6 → GPIO4 y GPIO7 → GPIO5, ver [cableado_prueba.md](cableado_prueba.md)), **quítelos**. El montaje real no los usa.
3. Mida con el multímetro cada resistencia que va a usar (47 kΩ y 100 kΩ) y anote el valor.

**Rieles:**

4. Cable entre el **riel − izq.** (fila 19) y el **riel − der.** (fila 19): une los dos rieles de tierra (en la figura es el cable largo de abajo).

💡 Algunas protoboards tienen el riel partido a la mitad. Si el suyo está partido, una las dos mitades con un cable corto, como dice la Figura 4.

**El chip:**

5. Ubique la muesca del 74HC14. Póngalo sobre el canal central con el **pin 1 en e8**: pines 1 a 7 en e8 a e14 y pines 14 a 8 en f8 a f14.
6. Empújelo con suavidad hasta que entre del todo. Si las patas no entran, enderécelas un poco apoyando cada fila de patas contra la mesa.

✅ El pin 14 está en f8, justo frente al pin 1 (e8). Revise que la muesca mire hacia la fila 1.

**Alimentación del chip:**

7. Cable **rojo** de **j8** (tira del pin 14) al **riel + der.** (fila 8).
8. Cable **negro** de **a14** (tira del pin 7) al **riel − izq.** (fila 14).
9. Capacitor de **100 nF** de **g8** (tira del pin 14) a **g6**, con las patas lo más cortas posible y pegado al chip (no tiene polaridad).
10. Cable **negro** de **j6** al **riel − der.** (fila 6): así el otro lado del 100 nF queda a tierra.

**Entradas sin usar (compuertas 5 y 6):**

11. Cable **negro** de **j9** (tira del pin 13) al **riel − der.** (fila 9).
12. Cable **negro** de **j11** (tira del pin 11) al **riel − der.** (fila 11).

Los pines 10 y 12 (**f12** y **f10**) se dejan **sin conectar**.

**Oscilador de referencia (compuerta 2):**

13. Cable **H3** de **b10** (tira del pin 3) a **b15**: así el nodo del pin 3 llega hasta la fila 15.
14. Resistencia **R_ref = 47 kΩ** entre **c11** (tira del pin 4) y **c15** (nodo del pin 3). Si no cabe acostada, doble una pata.
15. Capacitor **C_ref = 22 pF** de **a15** al **riel − izq.** (fila 15).

**Oscilador de la sonda (compuerta 1):**

16. Cable **H1** de **d8** (tira del pin 1) a **d4**: el nodo del pin 1 llega hasta la fila 4.
17. Resistencia **R_sonda = 100 kΩ** entre **b9** (tira del pin 2) y **b4** (nodo del pin 1).
18. Capacitor de **22 pF** (**C_prueba**, en lugar de la sonda) de **a8** (tira del pin 1) al **riel − izq.** (fila 8).

**Búferes:**

19. Cable **H2** de **a9** (tira del pin 2) a **a12** (tira del pin 5).
20. Cable **H4** de **d11** (tira del pin 4) a **g13** (tira del pin 9). Cruza el canal.

**Desacople de la alimentación que llega de la ESP32:**

21. Capacitor **10 µF** en la fila 17 de los rieles de la derecha: **pata larga (+) al riel + der.** y **pata de la franja (−) al riel − der.**

✅ Revise la polaridad del 10 µF dos veces.

**Revisión sin tensión (USB todavía desconectado):**

22. Compare cada pieza con la tabla de nodos de la Figura 4, una por una.
23. Multímetro en continuidad entre el riel + der. y el riel − der.

✅ **No debe pitar de forma continua.** Un pitido muy breve al principio puede ser el 10 µF cargándose con la corriente del multímetro (comportamiento típico, no medido); un pitido continuo es un **cortocircuito**: busque el error antes de seguir.

### 6.6 Conexión a la ESP32

![Figura 9: el cuerpo con la ESP32-S3-DevKitC-1](figuras/F09_cuerpo_esp32.svg)

*Figura 9. ESP32-S3-DevKitC-1 vista desde arriba: pines usados de J1 y J3, el cable del cabezal, el LCD y, aparte, los puentes de la prueba de banco ("solo prueba de banco").*

Use cables Dupont **macho-hembra**: la punta macho en la protoboard y la hembra en el pin macho de la ESP32. Cada pin de la ESP32 tiene su nombre impreso al lado (serigrafía): léalo antes de enchufar.

| # | Desde (protoboard) | Hasta (ESP32) | Pin del encabezado | Color sugerido |
|---|---|---|---|---|
| 24 | **Riel + der.** (fila 20) | **3V3** | J1 pin 2 | rojo |
| 25 | **Riel − der.** (fila 20) | **G** (GND) | J1 pin 22 | negro |
| 26 | **a13** (pin 6 = OUT_P) | **GPIO4** | J1 pin 4 | azul |
| 27 | **j14** (pin 8 = OUT_R) | **GPIO5** | J1 pin 5 | verde |

28. Conecte el LCD como en [cableado_prueba.md](cableado_prueba.md) (cables hembra-hembra), si no está conectado:

| LCD | ESP32 | Pin del encabezado |
|---|---|---|
| VCC | 3V3 | J1 pin 1 |
| GND | G | J3 pin 1 |
| SDA | GPIO1 | J3 pin 4 |
| SCL | GPIO2 | J3 pin 5 |

💡 J1 pin 1 y J1 pin 2 son **ambos 3V3**; J1 pin 22 y J3 pin 1 son **ambos GND**. Aquí el LCD usa J1 pin 1 y J3 pin 1, y el oscilador J1 pin 2 y J1 pin 22, para que cada cable tenga su propio pin (así también está en la Figura 9). Si la Figura 9 muestra otro de esos pines equivalentes, también es correcto.

⚠ Junto a los pines de tierra hay un pin **5V**: no conecte nada ahí.

✅ Antes de enchufar el USB, revise otra vez los cuatro cables del oscilador contra la tabla.

### 6.7 Compilar, cargar y ver la frecuencia

27. Conecte el USB al puerto **UART** de la placa.
28. Siga **exactamente** la secuencia manual de 4 pasos de [../firmware/README.md](../firmware/README.md) (sección *Commands*): adjuntar la placa a WSL2 con `usbipd`, preparar la terminal, compilar, cargar y abrir la consola con `tio`.
   - ⚠ Compile la versión **normal**, **sin** `-DOSC_SIM=ON`. La versión de simulación es solo para la prueba de banco.
   - Si antes compiló la simulación, el `-p always` de la secuencia rehace todo desde cero.
29. Presione **EN** en la placa para ver el arranque en la consola.

**Qué mirar:**

- **LCD, fila 1:** `f xxx.xx kHz` = frecuencia del oscilador de la **sonda** en kHz. Las filas 2 a 4 dicen `C   NO CAL`, `eps_r --` y `H2O NO CAL` (normal: aún no hay calibración).
- **Consola serie:** primero una línea `CSV_HEADER,time_ms,probe_count,ref_count,gate_ns,probe_period_ns,ref_period_ns,probe_freq_hz` y luego líneas `CSV,...` con los valores.
  - `probe_freq_hz` = frecuencia de la sonda en Hz.
  - `ref_period_ns` = período de la referencia en ns. Su frecuencia es f_ref = 10⁹ / `ref_period_ns` (en Hz). Ejemplo: 1000 ns → 1 MHz.
  - El log también imprime líneas `probe ... ns (... Hz), ref ... ns`.

**Qué debe verse:**

✅ Fila 1 del LCD con una frecuencia estable (los últimos dígitos pueden moverse un poco).

✅ Ambas frecuencias en **≈ 1 MHz o menos** y por debajo de 1.5 MHz. Estimación con el modelo, no medida: sonda (100 kΩ, 22 pF) entre unos 300 y 480 kHz; referencia (47 kΩ, 22 pF) algo por debajo de 1.03 MHz.

✅ Al acercar un dedo **sin tocar** el capacitor de la sonda, la frecuencia de la sonda **baja** un poco (el dedo añade capacitancia). Eso demuestra que el oscilador responde.

**Si la frecuencia es mayor de ≈ 1.5 MHz:** el firmware descarta la medición y el log muestra `count near 16-bit limit (probe ..., ref ...): shorten the gate` y `oscillator read failed`. Solución del proyecto: **subir R** en el oscilador afectado (por ejemplo de 47 kΩ a 68 kΩ). No cambie la ventana de 20 ms.

**Si no hay señal:** el LCD dice `NO SIGNAL` y el log `no edges counted: check the oscillators and the wiring`. Desconecte el USB y vaya a la sección 12.

### 6.8 Registrar 100 lecturas y calcular la dispersión

30. Cierre `tio` (Ctrl+t y luego q).
31. Abra otra vez la consola guardando a un archivo (comando de [../firmware/README.md](../firmware/README.md)): `tio -b 115200 --log-file fase1.txt /dev/ttyACM0`.
32. Espere a que salgan al menos **100 líneas `CSV,...`** (cada reporte sale cada 0.5 s aproximadamente, así que algo más de 1 min) y cierre con Ctrl+t y q.
33. Abra el archivo en una hoja de cálculo (LibreOffice Calc o Excel), separe por comas y tome solo las líneas `CSV`.
34. Para `probe_period_ns` y para `ref_period_ns` calcule el promedio y la desviación estándar. **Dispersión relativa** = desviación estándar / promedio × 100 %.
35. Anote en la libreta: R_sonda y R_ref medidas, frecuencias promedio y dispersión relativa.

💡 ¿Qué es "estable"? El proyecto aún no fija un umbral. Como referencia (estimación con el modelo, no medida): una unidad de εr añade ≈ 0.84 pF a unos 11 pF totales, es decir ≈ 7.6 % del período. La dispersión debe ser **mucho menor** que eso.

---

## 7. FASE 2: calibración con capacitores de 22 pF

**Objetivo:** encontrar la relación entre el período T y la capacitancia C del oscilador de la sonda, usando capacitores conocidos. Así el firmware podrá convertir período en capacitancia.

**Criterio para pasar:** relación lineal con residuos pequeños; el offset da la capacitancia fija del circuito.

![Figura 10: calibración con 22, 44, 66 y 88 pF](figuras/F10_calibracion.svg)

*Figura 10. Uno, dos, tres o cuatro capacitores de 22 pF en paralelo (22, 44, 66 y 88 pF) entre el pin 1 y GND, en lugar de la sonda; cada combinación se mide antes con el LCR.*

### 7.1 La idea en palabras simples

Capacitores **en paralelo** (todos entre los mismos dos puntos) se **suman**: 1 + 1 + 1 + 1 capacitores de 22 pF = 88 pF.

El oscilador cumple aproximadamente una **recta**:

> T = pendiente · C + offset

- **Pendiente** (en ns/pF): cuántos nanosegundos crece el período por cada picofaradio que se agrega. Según el modelo vale ≈ R × 0.942; con R_sonda = 100 kΩ, ≈ 94.2 ns/pF (teórico).
- **Offset** (en ns): el período que quedaría si no se agregara ningún capacitor externo. Existe porque el circuito ya tiene una **capacitancia fija** (entrada del chip, protoboard, cables). Esa capacitancia fija vale ≈ offset / pendiente (en pF).

Con la pendiente y el offset, el firmware despeja la capacitancia: C = (T − offset) / pendiente.

### 7.2 Medir los capacitores con el LCR

1. Tome los capacitores de 22 pF que va a usar (4 en total, además del C_ref que ya está en la referencia). Rotúlelos con cinta: **C1** (es el C_prueba que ya está en la protoboard, en a8), **C2** (Cc1 en la Figura 4), **C3** (Cc2) y **C4** (Cc3).
2. Mida cada uno con el LCR y anote su valor en pF.
3. Mida cada **combinación** juntando las patas en paralelo con las pinzas del LCR: C1; C1+C2; C1+C2+C3; C1+C2+C3+C4. Anote los cuatro valores (por ejemplo 21.9 pF, 44.1 pF…; ejemplo inventado, use los suyos).

💡 Use cables del LCR cortos y, si su LCR tiene la función de "cero en abierto" (corrección de circuito abierto), hágala antes de medir. Valor típico, depende del equipo.

**Si no hay LCR:** use los valores nominales 22, 44, 66 y 88 pF y declare la incertidumbre por la tolerancia de ±5 %: en el peor caso ±1.1 pF, ±2.2 pF, ±3.3 pF y ±4.4 pF. Si todos los capacitores se desvían en el mismo sentido, la pendiente puede quedar mal hasta en un 5 %. Anótelo en el informe.

### 7.3 Capturar el período para cada combinación

Guarde las capturas en `data/`, que es de **solo agregar**: nunca sobrescriba un archivo; si repite, use otro nombre (por ejemplo `cap22_r2.txt`). Cree una carpeta con fecha, por ejemplo `data/2026-12-01_capacitores/`, y un `metadatos.md` con fecha, temperatura, R_sonda, firmware y valores del LCR (ver `data/README.md`).

Para cada combinación (22, 44, 66 y 88 pF):

4. **Desconecte el USB.**
5. Arme la combinación como en la zona naranja "Fase 2" de la Figura 4. **Solo la primera vez**, ponga estos dos cables (con el USB desconectado):
   - **H5:** de **e4** a **f4** (lleva el nodo del pin 1 a la tira f–j de la fila 4).
   - **G2:** de **j2** al **riel − der.** (fila 2), que es la tierra de los capacitores extra.

   Luego, según la combinación:
   - **22 pF:** solo C1 (ya está en a8 → riel − izq.).
   - **44 pF:** C1 + **C2 entre g4 y g2**.
   - **66 pF:** además **C3 entre h4 y h2**.
   - **88 pF:** además **C4 entre i4 y i2**.

   ✅ Cada capacitor extra va entre la fila 4 (nodo del pin 1) y la fila 2 (tierra). Los capacitores de este paso no tienen polaridad.
6. Conecte el USB. En WSL2, vuelva a hacer `usbipd attach --wsl --busid <BUSID>` (cada vez que se reconecta la placa; ver [../firmware/README.md](../firmware/README.md)).
7. Espere unos 10 s a que se llene el promedio móvil (consejo, no medido).
8. Capture: `tio -b 115200 --log-file data/<carpeta>/cap22.txt /dev/ttyACM0` (cambie el nombre: `cap44.txt`, `cap66.txt`, `cap88.txt`).
9. Deje al menos 100 líneas `CSV,...` y cierre con Ctrl+t y q.

✅ Con más capacitancia, la frecuencia del LCD **baja** en cada paso. Modelo teórico con 100 kΩ, sin parásitas: ≈ 483, 241, 161 y 121 kHz; los valores reales serán más bajos.

### 7.4 Ajustar la recta

10. En la carpeta del repositorio, ejecute (con los valores **medidos** con el LCR delante de cada archivo):

```
python3 docs/calculos/calibration_fit.py --points 21.9:data/<carpeta>/cap22.txt 44.1:data/<carpeta>/cap44.txt 66.0:data/<carpeta>/cap66.txt 88.2:data/<carpeta>/cap88.txt
```

(Los números 21.9, 44.1, 66.0 y 88.2 son un ejemplo: ponga los suyos.)

11. La herramienta imprime `slope_ns_per_pf = ...` (pendiente), `offset_ns = ...` (offset), los **residuos** en ns de cada punto (cuánto se aleja cada punto de la recta) y un bloque de código C como este:

```
// Oscillator calibration from <archivos> on <fecha>
const core_osc_cal_t CAL_PROBE_OSC = {.slope_ns_per_pf = <pendiente>f, .offset_ns = <offset>f};
```

✅ Los residuos son pequeños comparados con el período (la recta describe bien los puntos).

✅ La pendiente es del orden de R × 0.942 (≈ 94 ns/pF con 100 kΩ). Si es muy distinta, revise el valor de R.

12. Calcule la capacitancia fija: offset / pendiente (en pF). Anótela.

### 7.5 Cargar las constantes en el firmware

13. Abra `firmware/src/calibration/calibration.c`.
14. Reemplace la línea `const core_osc_cal_t CAL_PROBE_OSC = {.slope_ns_per_pf = 0.0f, .offset_ns = 0.0f};` por las dos líneas que imprimió la herramienta (comentario + constante).
15. No toque las demás constantes (`CAL_REF_PERIOD_AT_CAL_NS`, `CAL_PROBE_AIR_PF`, `CAL_MOISTURE`): se llenan en fases posteriores con datos medidos. Nunca invente valores.
16. Compile y cargue otra vez con la secuencia de [../firmware/README.md](../firmware/README.md).

✅ La fila 2 del LCD debería dejar de decir `C   NO CAL` y mostrar una capacitancia en pF cercana al valor del LCR de la combinación puesta.

⚠ Estas constantes valen **solo para esta R_sonda y este montaje** (protoboard). En la Fase 4 (placa soldada) se repite la calibración y esas son las constantes definitivas.

---

## 8. FASE 3: la sonda

### 8.1 Atacar la baquelita (hacer los electrodos)

"Atacar" (o grabar) es disolver con cloruro férrico el cobre que **no** está protegido. Lo que se protege con una máscara (tinta o cinta) queda: las dos tiras.

![Figura 7: ataque de la baquelita con cloruro férrico](figuras/F07_ataque_baquelita.svg)

*Figura 7. El proceso en 6 viñetas numeradas, desde la limpieza del cobre hasta la comprobación final de las tiras.*

**Plantilla:** [../cad/electrodos_baquelita.svg](../cad/electrodos_baquelita.svg), escala 1:1 en mm. Dibuja una placa de 199 × 90 mm con dos tiras negras de 100 × 10 mm separadas 5 mm, centradas. **Lo negro es el cobre que se conserva.**

#### 8.1.1 Materiales

- Baquelita FR-2 de 199 × 90 mm, cloruro férrico 25 g, agua.
- Recipiente de plástico o vidrio (nunca metálico), un poco más grande que la placa.
- Guantes de nitrilo, gafas, ropa vieja, toallas de papel.
- Para la máscara (elija uno; consejos generales, no probados en este proyecto): **marcador permanente** (varias pasadas) o **cinta de vinilo** (cinta aislante) recortada con cúter y regla.
- Esponjilla o lija muy fina y jabón de loza.
- Botella de plástico con tapa, rotulada, para guardar el cloruro usado.

#### 8.1.2 Imprimir y comprobar la plantilla

1. Abra `cad/electrodos_baquelita.svg` en el navegador o en Inkscape.
2. Imprima a **tamaño real (100 %)**, sin "ajustar a la página", en orientación horizontal.
3. Mida con una regla la tira impresa.

✅ La tira mide **100 mm × 10 mm** y la separación **5 mm**. Si no, la impresora escaló el dibujo: corrija la escala y vuelva a imprimir.

#### 8.1.3 (Opcional) Cortar la baquelita antes del ataque

💡 Recomendación (juicio, no medido): corte la baquelita al tamaño final **antes** de atacarla; así hay menos cobre que disolver y los 25 g rinden más. Deje un margen alrededor de las tiras (por ejemplo unos 10 mm por lado: ≈ 120 × 45 mm; ASSUMPTION, ajústelo a la Figura 8 y a su acrílico).

4. Marque la línea de corte. Con la regla metálica, pase el cúter varias veces por la misma línea, por las dos caras.
5. Doble sobre el borde de la mesa hasta que parta. Lime el borde si quedó áspero.

#### 8.1.4 Paso a paso del ataque

**① Limpiar el cobre.**

6. Frote el cobre con esponjilla o lija muy fina y jabón hasta que quede brillante y uniforme.
7. Enjuague, seque con papel y **no toque el cobre con los dedos** (la grasa impide el ataque).

**② Poner la máscara (proteger las tiras).**

8. Ponga la plantilla impresa sobre el cobre, alineada, y marque las esquinas de las dos tiras con una punta fina.
9. Dibuje las tiras con marcador permanente (rellene bien, 2 o 3 pasadas) o péguelas con cinta de vinilo recortada a 10 mm de ancho con cúter y regla.

✅ Mida con el calibrador: tiras de **10 mm** de ancho, **100 mm** de largo y **5 mm** de separación, paralelas.

**③ Preparar la solución.**

10. Póngase guantes y gafas. Trabaje con ventilación.
11. Disuelva el cloruro férrico en agua en el recipiente siguiendo **las instrucciones del envase**. ASSUMPTION: la cantidad de agua y la temperatura no están en las fuentes del proyecto. 💡 Eche el polvo poco a poco sobre el agua (no el agua sobre el polvo) y revuelva con un palito de plástico o madera.

**④ Atacar.**

12. Sumerja la placa con el cobre hacia arriba.
13. Mueva el recipiente con suavidad de vez en cuando.
14. Revise cada pocos minutos (sáquela con pinzas de plástico). Valor típico, no medido: tarda de 10 a 30 min.

✅ Termina cuando no queda cobre fuera de las tiras (se ve solo el color de la baquelita). No la deje mucho más tiempo: el ácido empieza a comerse los bordes de las tiras.

**⑤ Enjuagar y quitar la máscara.**

15. Saque la placa y enjuáguela con abundante agua.
16. Quite la máscara: el marcador con alcohol isopropílico; la cinta, despegándola.
17. Seque.

**⑥ Comprobar.**

18. Mida con el calibrador la separación entre tiras en varios puntos y el ancho de cada tira.
19. Multímetro en continuidad entre las dos tiras.

✅ Separación **5 mm** (si no, **anote el valor real**: el modelo se recalcula con él). Las tiras **NO** tienen continuidad entre sí. Cada tira sí tiene continuidad de un extremo al otro.

#### 8.1.5 Si sale mal

- Quedan puntos de cobre entre las tiras: vuelva a sumergir unos minutos, o ráspelos con cuidado con el cúter.
- Una tira quedó cortada o muy comida: rehaga con un pedazo nuevo de baquelita si hay; si no, regístrelo.

#### 8.1.6 Rotular

20. Marque en la baquelita (fuera de las tiras) cuál tira es **E1** (va al pin 1) y cuál es **E2** (va a GND). Desde ahora siempre igual.

#### 8.1.7 Cómo desechar el cloruro férrico

- **No lo vierta al desagüe** (indicación del BOM).
- Guárdelo en la botella de plástico con tapa, rotulada "Cloruro férrico usado — corrosivo", y entréguelo al laboratorio para su gestión de residuos químicos.
- Lave guantes y recipiente con abundante agua. Lávese las manos.

### 8.2 Medir la capacitancia entre las tiras (LCR)

1. Con la placa limpia y seca, conecte las pinzas del LCR: una a E1 y otra a E2, en el extremo de las tiras (fuera de la zona central).
2. Haga el "cero en abierto" del LCR si lo tiene; mantenga los cables cortos y quietos.
3. Ponga la placa sobre una mesa no metálica, sin nada encima, con las manos lejos. Anote el valor en pF ("aire").

**Qué esperar (estimación, no medida):** el modelo de tiras coplanares (no validado) da ≈ 0.84 pF por unidad de εr para el semiespacio de arriba. En aire, la baquelita de abajo también aporta, y se suman las parásitas de los cables del LCR. Espere **del orden de 1 pF** más esas parásitas.

4. Compare con el modelo y anote la diferencia. Este valor se vuelve a medir después del barniz (8.4) y se compara con la lectura del firmware en la Fase 4 (9.8).

✅ El valor es estable y del orden de picofaradios. Si da cero o no cambia al acercar la mano, revise el contacto de las pinzas.

### 8.3 Soldar los dos cables a las tiras (antes del barniz)

Los cables se sueldan **antes** de barnizar porque el barniz impide soldar.

#### 8.3.1 Si nunca ha soldado: practique primero

💡 Practique en un retazo de baquelita (lo que sobró del corte) o en una esquina de la placa universal. Técnica básica (consejos generales; tiempos típicos, no medidos):

1. Encienda el cautín y espere a que caliente. Humedezca la esponja.
2. **Estañe la punta:** derrita un poco de estaño en la punta y límpiela en la esponja. Debe quedar brillante.
3. Apoye la punta tocando **a la vez** la pata (o el cable) y el cobre, durante 1 a 2 s.
4. Acerque el estaño **a la unión** (no a la punta) hasta que fluya y la rodee. Retire el estaño.
5. Retire el cautín. **No mueva la pieza** hasta que el estaño se solidifique (unos segundos).
6. Una buena soldadura es **brillante y con forma de cono pequeño**. Opaca, en bola o agrietada = "soldadura fría": recaliéntela.
7. Corte la pata sobrante con el alicate (sujete la punta para que no salte).

⚠ No caliente demasiado tiempo el cobre de la baquelita FR-2: puede despegarse.

#### 8.3.2 Pasos

1. Corte dos cables cortos de unos pocos cm (lo justo para llegar a la placa universal, que va al lado; ver 8.5). 💡 Puede usar dos hilos del cable telefónico sobrante.
2. Pele unos 5 mm de cada extremo (valor típico) y estáñelos.
3. Elija el **mismo extremo** de las dos tiras, el que quedará hacia la placa universal (fuera de la zona de medición). Estañe una pequeña zona de cobre en ese extremo de cada tira.
4. Suelde un cable a **E1** y otro a **E2**. Rotule cada cable con cinta (E1 / E2).
5. Limpie la resina con alcohol isopropílico.

✅ Continuidad entre cada cable y su tira. **Sin** continuidad entre E1 y E2.

### 8.4 Barnizar

1. Limpie la placa con alcohol isopropílico y déjela secar. No toque el cobre.
2. Aplique una **capa fina y uniforme** de barniz transparente aislante sobre la cara del cobre, cubriendo las tiras y las soldaduras. Deje libre el extremo suelto de los cables.
3. Aplique también una capa fina en la **otra cara** (la FR-2 absorbe humedad: hay que sellarla por ambas caras).
4. Deje secar el tiempo que diga el envase.
5. Si aplica más capas, hágalo igual en ambas caras.
6. **Anote cuántas capas aplicó** y el producto usado. En cualquier otra sonda, siempre las mismas.

✅ Las tiras quedan cubiertas sin burbujas ni zonas sin barniz.

7. Vuelva a medir la capacitancia entre E1 y E2 con el LCR (como en 8.2) y anótela como "aire, con barniz".

### 8.5 Montaje mecánico sobre el acrílico

![Figura 8: corte lateral y vista superior del cabezal](figuras/F08_montaje_lateral.svg)

*Figura 8. Arriba, corte lateral por capas (acrílico, baquelita, cobre, barniz, muestra). Abajo, vista superior: electrodos, placa universal AL LADO, tornillos, salida del cable y cables cortos a los electrodos.*

**Dónde va cada cosa:**

| Pieza | Posición |
|---|---|
| Acrílico de 3 mm (recomendado 200 × 100 mm) | Abajo: es la base |
| Baquelita con los electrodos | Sobre el acrílico, **cobre hacia arriba** (la cara del cobre es la que toca la muestra) |
| Placa universal con el oscilador | **Al lado** de la baquelita, en el extremo donde salen los cables de E1 y E2 |
| Cables E1 y E2 | Cortos (pocos cm), de los electrodos a la placa |
| Cable de 4 hilos | Sale de la placa universal hacia el cuerpo |

**¿Por qué la placa universal va AL LADO y no encima ni debajo?** La sonda tiene menos de 1 pF por unidad de εr. Cualquier cobre o componente dentro de la zona del campo (encima o debajo de los electrodos) cambia esa capacitancia. Al lado, fuera de los electrodos, molesta mucho menos.

💡 Compruebe que todo cabe sobre el acrílico antes de perforar. Por eso se recomienda un acrílico de 200 × 100 mm: baquelita de unos 120 × 45 mm, placa universal de 50 × 70 mm al lado y 10 mm de margen en cada borde (cuenta mía, no medida; el BOM original decía 150 × 80 mm y no alcanza).

**Cómo fijar:**

1. Presente las piezas sobre el acrílico y marque los agujeros con marcador.
2. Placa universal: use sus agujeros de las esquinas si los trae; si no, perfore fuera de los pads usados. Fíjela con **tornillos #4-40 o M3 con tuerca**.
3. Baquelita: con tornillos en las esquinas, **fuera de la zona de las tiras**, o con pegamento.
4. Si usa pegamento: que sea **no conductor**, en **capa delgada y uniforme** (un pegamento disparejo cambia la distancia y el material bajo los electrodos).
5. 💡 Perfore el acrílico despacio, con broca pequeña primero y sin presionar mucho: se puede rajar (consejo general).
6. 💡 Fije el cable de 4 hilos al acrílico (brida o cinta) para que un tirón no arranque las soldaduras.

✅ La baquelita queda plana, firme y sin moverse; la placa universal no está encima ni debajo de las tiras.

---

### 8.6 El marco de la muestra (recipiente sin fondo)

La muestra de café **no va dentro de un recipiente con fondo**: va **directamente sobre el barniz de los electrodos**, dentro de un **marco sin fondo** que se apoya sobre la sonda (es lo que muestra la Figura 8).

**Por qué sin fondo.** Un fondo de plástico quedaría entre los electrodos y el café. Sería un dieléctrico extra cuyo espesor puede cambiar de un recipiente a otro, y reduciría la sensibilidad. Sin fondo, el campo entra directo al café. Es una recomendación de diseño, no está medida.

**Medidas.**
- Interior mínimo **140 × 65 mm** y **30 mm de alto**: las tiras miden 100 × 25 mm (10 + 5 + 10) y se deja un margen de **20 mm** por cada lado para que el campo no toque las paredes (de `cad/README.md`).
- Material **no metálico**, pared rígida y lisa por dentro.
- Un marco **redondo** también sirve, pero con el mismo margen necesitaría unos **143 mm de diámetro** (≈ 160 cm² contra 91 cm²): casi el doble de café, sin ventaja.
- La capa de café debe llenar **al menos 25 a 30 mm** (cifra del repo, sin verificar).

**Cómo conseguirlo (sugerencias).** Un recipiente plástico rectangular de esas medidas con el **fondo cortado**, o un marco hecho en el **taller de acrílico**.

**Cómo se usa.**
1. Apoye el marco sobre la baquelita barnizada, **centrado** sobre las dos tiras.
2. Ponga un **sello suave y no conductor** (cinta o goma delgada) entre el marco y la baquelita. Los granos enteros no se cuelan por una rendija, pero el café molido sí.
3. Llene hasta la **marca de nivel** y enrase con una regla. Mismo golpeteo y mismo procedimiento en todas las muestras (ver [../docs/plan_de_medicion.md](../docs/plan_de_medicion.md)).
4. La **placa del oscilador va fuera del marco**, al lado: nada de cobre ni de componentes dentro de la zona del café.

⚠ **El barniz roza con los granos y se desgasta.** Revíselo de vez en cuando. Si lo retoca, cambia la capacitancia: tendrá que **recalibrar**.

**Madera.** No lleva marco: la tabla se apoya plana sobre el barniz, con un peso encima para que no queden huecos de aire entre la tabla y los electrodos.

## 9. FASE 4: el cabezal soldado en la placa universal

**Objetivo:** pasar el oscilador de la protoboard a la placa universal, soldado y pegado a los electrodos, porque los contactos de la protoboard añaden picofaradios parásitos y variables, del mismo orden que lo que se quiere medir.

**Criterio para pasar:** repetir las pruebas de las Fases 1 y 2 con la placa soldada; medir el aire y el marco vacío.

![Figura 5: montaje en la placa universal 5 × 7 cm](figuras/F05_perfboard.svg)

*Figura 5. Lado de los componentes y lado de las soldaduras (puentes), con una cuadrícula de coordenadas para ubicar cada pieza y cada unión.*

Use las **coordenadas de la Figura 5** para la posición de cada pieza; esta sección da el orden, las conexiones y las comprobaciones. Las conexiones son las mismas de la protoboard (Figura 2 y tabla de nodos de 6.3).

### 9.1 Comprobar el tipo de pads

1. Multímetro en continuidad. Toque dos pads (anillos de cobre) vecinos.

✅ Si **no pita**: pads aislados (cada agujero es independiente). Es lo que supone la Figura 5: las uniones se hacen con puentes de alambre o estaño por el lado de las soldaduras.

⚠ Si **pita**: la placa tiene tiras de cobre que unen varios agujeros. La Figura 5 no sirve tal cual: hay que cortar las tiras entre pines con el cúter. Pida ayuda antes de seguir.

### 9.2 Qué va soldado y qué NO

La Figura 5 usa una cuadrícula con **columnas A–N** y **filas 1–18** (una zona de unos 3.6 × 4.6 cm de la placa de 5 × 7 cm). Cada pad se nombra con su columna y su fila, por ejemplo **G7**. El lado (a) de la figura es **desde arriba** (donde van los componentes); el lado (b) es la placa **volteada** (donde se suelda): ahí la columna A queda a la derecha.

| Pieza | ¿Soldada? | Dónde (Figura 5) |
|---|---|---|
| Zócalo DIP-14 | **Sí** | Pines 1 a 7 en **G7 a G13**; pines 14 a 8 en **J7 a J13**. Muesca hacia la fila 1 (donde están E1 y E2) |
| 74HC14 | **NO** | Va **enchufado en el zócalo** al final (9.6) |
| R_sonda (la elegida en la Fase 1, p. ej. 100 kΩ) | Sí | **E4 a E8** |
| R_ref (p. ej. 47 kΩ) | Sí | **D9 a D13** |
| C_ref 22 pF C0G | Sí | **C9 a C7** |
| 100 nF | Sí | **K6 a K8**, pegado al zócalo |
| 10 µF | Sí | **K16** (pata larga, +) e **I16** (franja, −) |
| Cable aislado HF | Sí | De **D14** a **K12**, por el lado de los componentes, por debajo del zócalo |
| Puentes L1 a L19 | Sí | Por el lado de las soldaduras, en el orden de 9.3 |
| Cable de 4 hilos | Sí (este extremo) | OUT_P en **F17**, GND en **G17**, OUT_R en **J17**, 3V3 en **L17** (sección 10) |
| Cables de E1 y E2 | Sí, al final | E1 en **G2**, E2 en **I2** (9.8) |
| Capacitores de 22 pF de calibración | **Temporalmente** | Entre **G2** y **I2**, solo para repetir la Fase 2 (9.7) |

### 9.3 Orden de soldadura

Se suelda de lo más bajo a lo más alto, para que la placa quede apoyada al soldar. Después de cada pieza, corte las patas sobrantes. El orden es el de la Figura 5.

1. **Zócalo DIP-14** en G7–G13 y J7–J13. Suelde primero dos pines en esquinas opuestas, revise que quedó plano y luego el resto.
2. **Resistencias:** R_sonda en E4–E8 y R_ref en D9–D13.
3. **Capacitores pequeños:** C_ref 22 pF en C9–C7 y 100 nF en K6–K8 (patas cortas, pegado al zócalo).
4. **Electrolítico 10 µF:** franja (−) en **I16**, pata larga (+) en **K16**. ⚠ Revise la polaridad dos veces.
5. **Puentes de alambre L1 a L19, por el lado de las soldaduras, en este orden.** Cada uno se suelda en sus dos extremos y también en los pads marcados "con unión":

| Puente | De → a | Une | Con unión en |
|---|---|---|---|
| L1 | G2 → G7 | E1 con el pin 1 | G4 |
| L2 | E4 → G4 | R_sonda con el nodo del pin 1 | — |
| L3 | E8 → G8 | R_sonda con el pin 2 | — |
| L4 | G8 → H8 → H11 → G11 | pin 2 con el pin 5 | — |
| L5 | G9 → C9 | pin 3 con C_ref | D9 (R_ref) |
| L6 | G10 → D10 → D14 | pin 4 con R_ref y con HF | D13 |
| L7 | J12 → K12 | pin 9 con el otro extremo de HF | — |
| L8 | G12 → F12 → F17 | pin 6 con OUT_P | — |
| L9 | J13 → J17 | pin 8 con OUT_R | — |
| L10 | G13 → G17 | pin 7 con GND | G16 |
| L11 | I1 → I13 → G13 | bus de GND (E2, pin 13, pin 11) | I2, I8, I10 |
| L12 | K8 → I8 | 100 nF con GND | J8 |
| L13 | J10 → I10 | pin 11 con GND | — |
| L14 | C7 → C1 → I1 | C_ref con GND | — |
| L15 | I16 → G16 | 10 µF (−) con GND | — |
| L16 | J7 → L7 | pin 14 con 3V3 | — |
| L17 | K6 → L6 | 100 nF con 3V3 | — |
| L18 | L6 → L17 | bus de 3V3 hasta el pad del cable | L7, L16 |
| L19 | K16 → L16 | 10 µF (+) con 3V3 | — |

💡 Un puente "pasa por encima" de los pads vecinos sin tocarlos: **solo se suelda donde dice la tabla**. Use alambre desnudo o cable fino y revise que no haga contacto con pads de otro nodo.

6. **Cable aislado HF** por el lado de los componentes: de **D14** a **K12**, por debajo del zócalo. Sirve para unir el pin 4 con el pin 9 sin cruzar otros puentes.
7. **Cable de 4 hilos** en F17, G17, J17 y L17 (sección 10). Deje libres **G2** (E1) e **I2** (E2) para los electrodos.
8. Limpie la resina con alcohol isopropílico.

✅ Inspeccione con buena luz (o lupa): ninguna gota de estaño une dos pads que no deben estar unidos.

### 9.4 El cable

9. Haga la sección 10.1 a 10.3 (soldar el extremo de la placa universal y armar el extremo de la ESP32) y vuelva aquí.

### 9.5 Verificación SIN chip (con el multímetro)

Con el **zócalo vacío** y el USB desconectado. Toque con las puntas del multímetro los **contactos del zócalo** (desde arriba) o los pads.

| # | Entre | Modo | Esperado |
|---|---|---|---|
| 1 | Zócalo pin 14 y extremo 3V3 del cable | Continuidad | Pita |
| 2 | Zócalo pin 7 y extremo GND del cable | Continuidad | Pita |
| 3 | Zócalo pin 11 y pin 7 | Continuidad | Pita |
| 4 | Zócalo pin 13 y pin 7 | Continuidad | Pita |
| 5 | Zócalo pin 2 y pin 5 | Continuidad | Pita |
| 6 | Zócalo pin 4 y pin 9 | Continuidad | Pita |
| 7 | Zócalo pin 6 y extremo OUT_P del cable | Continuidad | Pita |
| 8 | Zócalo pin 8 y extremo OUT_R del cable | Continuidad | Pita |
| 9 | Zócalo pin 1 y pin 2 | Resistencia | ≈ valor de R_sonda |
| 10 | Zócalo pin 3 y pin 4 | Resistencia | ≈ valor de R_ref |
| 11 | **3V3 y GND** (extremos del cable) | Continuidad | **NO pita de forma continua** (un pitido muy breve puede ser el 10 µF cargándose) |
| 12 | OUT_P y OUT_R; OUT_P y GND; OUT_R y 3V3 | Continuidad | No pita |
| 13 | Pin 1 y GND; pin 3 y GND | Continuidad | No pita (hay capacitores, no cortos) |

✅ Todas las filas como se espera. **Si la fila 11 pita de forma continua, NO conecte el USB**: hay un corto entre 3V3 y GND (sección 12).

### 9.6 Insertar el 74HC14

1. USB desconectado.
2. Oriente el chip con su muesca **del mismo lado que la muesca del zócalo**.
3. Si las patas están muy abiertas, enderécelas un poco apoyando cada fila contra la mesa.
4. Alinee todas las patas con los agujeros y presione parejo hasta el fondo.

✅ Ninguna pata quedó doblada hacia afuera o debajo del chip.

### 9.7 Repetir las pruebas de las Fases 1 y 2 (sin electrodos todavía)

Requiere el cable terminado (sección 10) y conectado a la ESP32 (10.5).

1. Con el USB desconectado, suelde **temporalmente** un capacitor de 22 pF entre el pad **G2** (E1, nodo del pin 1) y el pad **I2** (E2, GND), donde irán los electrodos.
2. Conecte el USB, siga [../firmware/README.md](../firmware/README.md) y repita **6.7 y 6.8**.

✅ Frecuencia estable, ≈ 1 MHz o menos. Anote la dispersión y compárela con la de la protoboard.

3. Repita la **Fase 2** (sección 7): para cada combinación, desconecte el USB, suelde temporalmente la combinación (medida antes con el LCR) en los mismos dos pads (G2 e I2), conecte y capture. Use una carpeta nueva en `data/`.
4. Ajuste con `calibration_fit.py --points ...` y cargue estas constantes en `firmware/src/calibration/calibration.c` (reemplazan a las de la protoboard).
5. Desuelde los capacitores de prueba y limpie los pads.

✅ Residuos pequeños; la capacitancia fija (offset / pendiente) es **menor o parecida** a la de la protoboard (sin los contactos de la protoboard; estimación, no medida).

### 9.8 Conectar los electrodos y medir el aire

1. USB desconectado.
2. Suelde el cable de **E1** al pad **G2** (nodo del pin 1) y el de **E2** al pad **I2** (GND). Cables cortos y fijos.
3. Conecte el USB. Con los electrodos limpios, sin nada encima y las manos lejos, capture 100 lecturas (como en 6.8) y anote la frecuencia y la capacitancia de la fila 2.

✅ Frecuencia por debajo de 1.5 MHz (estimación del modelo con 100 kΩ: ≈ 965 kHz teórico, real algo menor).

✅ La capacitancia que muestra la fila 2 es del orden de la medida con el LCR en 8.4 ("aire, con barniz"). Estimación: no será idéntica (cables y parásitas distintas).

4. Apoye el **marco de muestra** (vacío, sin café; ver 8.6) sobre la sonda y capture otra vez. Anote la diferencia.

---

## 10. El cable de 4 hilos y la conexión al cuerpo

![Figura 6: el cable de 4 hilos](figuras/F06_cable.svg)

*Figura 6. Extremo soldado a la placa universal y extremo con conectores Dupont hembra aislados con termoencogible; orden de los hilos OUT_P · GND · OUT_R · 3V3.*

### 10.1 Cortar e identificar los hilos

1. Corte **40 a 50 cm** del cable telefónico.
2. En cada extremo, separe los 4 hilos unos 3 cm (con cuidado de no cortar el aislante) y pele unos 5 mm de cada hilo (valor típico).
3. El cable del equipo tiene **4 hilos de colores (amarillo, azul, rojo y blanco), en dos pares, con cubierta blanca**. Con el multímetro en continuidad, identifique cada hilo de un extremo con su pareja del otro extremo.

   Los colores de las figuras (azul, verde, rojo, negro) son solo una convención de dibujo. Con su cable, el equipo decidió esta asignación (lo que importa es que el mismo hilo sea la misma señal en los dos extremos):

   | Señal | Hilo de su cable | Por qué |
   |---|---|---|
   | **3V3** | **rojo** | el rojo suele ser el positivo |
   | **GND** | **blanco** | el hilo que queda para la tierra |
   | **OUT_P** | **azul** | salida del oscilador de la sonda |
   | **OUT_R** | **amarillo** | salida del oscilador de referencia |

   💡 Si los hilos forman **dos pares trenzados**, agrupe cada señal con un hilo "quieto": un par con OUT_P y GND, y el otro con OUT_R y 3V3 (el 3V3 está desacoplado con 100 nF y 10 µF, así que para señales rápidas se comporta como tierra). Es una sugerencia de ingeniería, no está medida. Los hilos de un mismo par son los que están trenzados entre sí.
4. Si el cable fuera plano y el orden importara, de un borde al otro sería: **1 = OUT_P · 2 = GND · 3 = OUT_R · 4 = 3V3**. Con su cable de pares, lo que vale es la tabla del paso 3. La tierra queda entre las dos señales para reducir el cruce entre ellas (el efecto no está medido).
5. Rotule cada hilo en **los dos extremos** con cinta: P, G, R, V (o OUT_P, GND, OUT_R, 3V3). Anote en la libreta qué color corresponde a cada uno.

✅ Cada hilo tiene continuidad solo con su pareja del otro extremo.

### 10.2 Extremo de la placa universal (soldado)

6. Estañe la punta de cada hilo.
7. Suelde cada hilo en su pad (coordenadas en la Figura 5):

| Hilo | Pad de la placa universal |
|---|---|
| OUT_P | Nodo del pin 6 |
| GND | Nodo GND (pin 7) |
| OUT_R | Nodo del pin 8 |
| 3V3 | Nodo 3V3 (pin 14), junto al 10 µF |

8. Fije el cable a la placa o al acrílico para que no tire de las soldaduras.

### 10.3 Extremo de la ESP32 (Dupont hembra + termoencogible)

Este extremo **NO se suelda a la ESP32**: lleva terminales Dupont hembra que se enchufan en sus pines macho.

9. Corte **4 cables Dupont con terminal hembra** por la mitad (sirven hembra-hembra o hembra-macho). Usará las mitades con terminal hembra. 💡 Si puede, elija colores que coincidan: rojo para 3V3, negro para GND, azul para OUT_P y verde para OUT_R.
10. Pele unos 5 mm del extremo cortado de cada mitad Dupont.
11. Corte 4 trozos de **termoencogible de 3 mm** de unos 2 cm (valor sugerido).
12. ⚠ **Pase el termoencogible por el hilo del cable telefónico ANTES de unir.** Después ya no entra.
13. Una cada hilo del cable con su mitad Dupont: enrósquelos en línea y suéldelos.
14. Deje enfriar, corra el termoencogible sobre la unión y caliéntelo con el secador o la pistola de calor hasta que se ajuste.
15. Rotule cada terminal Dupont (OUT_P, GND, OUT_R, 3V3).

✅ Continuidad de cada terminal hembra con su pad de la placa universal. Sin continuidad entre terminales vecinos.

### 10.4 Tabla de pines del cuerpo (J1 y J3)

| Señal | GPIO / pin | Encabezado | Viene de |
|---|---|---|---|
| OUT_P (oscilador de la sonda) | GPIO4 | **J1 pin 4** | Cable del cabezal, hilo OUT_P |
| OUT_R (oscilador de referencia) | GPIO5 | **J1 pin 5** | Cable del cabezal, hilo OUT_R |
| 3V3 del cabezal | 3V3 | **J1 pin 2** (J1 pin 1 también es 3V3) | Cable del cabezal, hilo 3V3 |
| GND del cabezal | G | **J1 pin 22** (J3 pin 1 también es GND) | Cable del cabezal, hilo GND |
| LCD VCC | 3V3 | J1 pin 1 | LCD |
| LCD GND | G | J3 pin 1 | LCD |
| LCD SDA | GPIO1 | J3 pin 4 | LCD |
| LCD SCL | GPIO2 | J3 pin 5 | LCD |

Fuente: [pinout.md](pinout.md) y [cableado_prueba.md](cableado_prueba.md) (números de encabezado verificados contra la guía de usuario v1.1 de Espressif).

Los puentes GPIO6 → GPIO4 (J1 pin 6 a 4) y GPIO7 → GPIO5 (J1 pin 7 a 5) son **solo para la prueba de banco** con la simulación: **no se usan** en el montaje final.

### 10.5 Conexión final al cuerpo

1. USB desconectado.
2. Quite los cables de prueba de la protoboard que estaban en la ESP32.
3. Enchufe los 4 terminales del cable del cabezal según la tabla 10.4 (lea la serigrafía de cada pin).
4. El LCD queda conectado aparte, con sus 4 cables hembra-hembra, como en 6.6.

⚠ Ningún terminal en el pin **5V**.

✅ Cada terminal está en el pin de la tabla y bien enchufado hasta el fondo.

---

## 11. Primer encendido y pruebas finales

Haga cada prueba en orden y marque.

- [ ] **Sin tensión:** tabla de 9.5 completa, sin cortos 3V3-GND.
- [ ] **Chip** en el zócalo con la muesca correcta.
- [ ] **Cables** según 10.4; ninguno en 5V.
- [ ] **USB** al puerto UART; `usbipd attach` en WSL2.
- [ ] **Firmware normal** (sin `-DOSC_SIM=ON`) cargado con la secuencia de [../firmware/README.md](../firmware/README.md), con las constantes de la Fase 4 (9.7).
- [ ] **Primeros 10 s:** toque con cuidado el 74HC14. ✅ No está caliente. ⚠ Si se calienta, desconecte el USB de inmediato (sección 12).
- [ ] **Consola:** ✅ aparece `CSV_HEADER,...` y luego líneas `CSV,...`; no aparece `no edges counted` ni `oscillator read failed`.
- [ ] **LCD fila 1:** ✅ `f ... kHz` estable, por debajo de 1500 kHz.
- [ ] **LCD fila 2:** ✅ capacitancia en pF del orden de la medida con el LCR "aire, con barniz" (estimación).
- [ ] **LCD filas 3 y 4:** `eps_r --` y `H2O NO CAL` hasta completar la medición del aire y la calibración con muestras. Es lo correcto.
- [ ] **Referencia:** ✅ f_ref = 10⁹ / `ref_period_ns` estable y por debajo de 1.5 MHz.
- [ ] **Respuesta:** ✅ al acercar la mano a los electrodos (sin tocarlos), la frecuencia de la sonda **baja**; al alejarla, vuelve.
- [ ] **Cable:** ✅ al mover el cable con la mano, la lectura apenas cambia (anote cuánto).
- [ ] **Aire y marco vacío:** capturas guardadas en `data/` con su `metadatos.md`.

---

## 12. Problemas frecuentes

Antes de tocar nada: **desconecte el USB**. Las causas son "causas probables", no diagnósticos seguros: compruébelas una por una.

| Síntoma | Causa probable | Qué probar |
|---|---|---|
| LCD `NO SIGNAL`; log `no edges counted: check the oscillators and the wiring` | Chip sin alimentación, chip al revés, cable OUT_P/OUT_R en otro pin, R o puente pin 2→5 / pin 4→9 faltante | Medir 3.3 V entre pin 14 y pin 7 con el USB conectado (multímetro en V DC). Revisar la muesca. Revisar 10.4 y la tabla 9.5 |
| Solo un oscilador sin señal | Falta su R, su puente al búfer o su hilo del cable | Tabla 9.5, filas 5 a 10 |
| En la consola salen líneas `SIM,...` | Se cargó la versión de simulación (`-DOSC_SIM=ON`) | Recompilar la versión normal con `-p always` (ver [../firmware/README.md](../firmware/README.md)) |
| Log `count near 16-bit limit ...` y `oscillator read failed` | Frecuencia mayor de ≈ 1.5 MHz (más de 30 000 cuentas en 20 ms) | **Subir R** del oscilador afectado (47 → 68 → 100 kΩ). No cambiar la ventana |
| Frecuencia muy baja (decenas de kHz o menos) | R demasiado grande; capacitor equivocado (p. ej. un `223` = 22 nF en vez de `220` = 22 pF) | Medir R con el multímetro y el capacitor con el LCR |
| Frecuencia inestable (saltos grandes) | Contactos flojos en la protoboard, falta el 100 nF, entradas 11 o 13 al aire, cables largos, la mano cerca | Reapretar piezas; revisar 100 nF pegado al chip; pines 11 y 13 a GND; alejar las manos |
| La lectura cambia al mover el cable o la mano | Acople capacitivo del cable o del cuerpo con el nodo de entrada (pin 1) | Fijar el cable; cables a E1/E2 cortos; medir con las manos lejos; comprobar el orden OUT_P · GND · OUT_R · 3V3 |
| La lectura deriva poco a poco | Temperatura, barniz aún húmedo, humedad absorbida por la FR-2 | Esperar a que todo se estabilice; comparar con la referencia; revisar el barniz por ambas caras |
| LCD en blanco o solo con la luz de fondo | Contraste mal ajustado a 3.3 V; dirección I2C distinta (0x27 o 0x3F); SDA y SCL cruzados | Girar el potenciómetro del adaptador; correr `firmware/tools/lcd_check` (escanea el bus); revisar J3 pin 4 (SDA) y J3 pin 5 (SCL). Plan B en [BOM.md](BOM.md) |
| Log `LCD not ready (no ACK from the PCF8574?)` | Cable del LCD suelto o en otro pin | Revisar las 4 conexiones del LCD (6.6) |
| Cortocircuito 3V3-GND (tabla 9.5 fila 11 pita continuo) | Gota de estaño entre pads; 10 µF al revés; puente en el pad equivocado | Inspeccionar con lupa; quitar el estaño sobrante; revisar la polaridad del 10 µF |
| La ESP32 se reinicia o no arranca al conectar el cabezal | Corto o consumo excesivo en el cabezal | Desconectar el cabezal; si la ESP32 arranca sola, buscar el corto (fila anterior) |
| El 74HC14 se calienta | Chip al revés; una salida (pines 2, 4, 6, 8, 10, 12) unida a 3V3 o GND | **Desconectar el USB de inmediato.** Revisar orientación y la tabla 9.5. Si estuvo al revés, probar con un chip de repuesto |
| El 10 µF se calienta o se infla | Polaridad invertida | Desconectar y reemplazarlo con la pata larga a 3V3 |
| Las dos frecuencias se "pegan" o se mueven juntas | Cruce de señales entre hilos del cable | Comprobar que GND va entre OUT_P y OUT_R |
| `calibration_fit.py` da residuos grandes | Combinación mal medida o mal puesta; capturas mezcladas; contactos flojos | Repetir la combinación dudosa con otro nombre de archivo (no sobrescribir) |
| `west: unknown command "build"` | Falta `source ~/zephyrproject/zephyr/zephyr-env.sh` en esta terminal | Repetir el paso 1 de [../firmware/README.md](../firmware/README.md) |
| No aparece `/dev/ttyACM0` | La placa no está adjunta a WSL2 tras reconectarla | `usbipd attach --wsl --busid <BUSID>` en PowerShell |

---

## 13. Lista final de verificación

Imprima esta lista y márquela.

**Fase 1 — protoboard**

- [ ] Chip HC (no HCT), muesca correcta, rieles probados
- [ ] R_ref = ______ kΩ medida; R_sonda = ______ kΩ medida
- [ ] Sin corto 3V3-GND antes de conectar
- [ ] f_sonda = ______ kHz; f_ref = ______ kHz; ambas < 1.5 MHz
- [ ] 100 lecturas: dispersión sonda ______ %; referencia ______ %

**Fase 2 — calibración**

- [ ] LCR: 22 → ______ pF; 44 → ______ pF; 66 → ______ pF; 88 → ______ pF (o incertidumbre de ±5 % declarada)
- [ ] Capturas en `data/` con `metadatos.md`
- [ ] Pendiente = ______ ns/pF; offset = ______ ns; C_fija = ______ pF
- [ ] Constantes en `firmware/src/calibration/calibration.c`; fila 2 del LCD en pF

**Fase 3 — sonda**

- [ ] Plantilla impresa a 100 % (tira de 100 mm medida)
- [ ] Separación medida = ______ mm (5 mm de diseño); tiras sin continuidad entre sí
- [ ] C entre tiras (LCR): aire sin barniz ______ pF; con barniz ______ pF
- [ ] Cables E1 y E2 soldados y rotulados
- [ ] Barniz por ambas caras: ______ capas, producto ______
- [ ] Montado sobre acrílico, cobre arriba, placa universal al lado

**Fase 4 — cabezal**

- [ ] Tipo de pads comprobado
- [ ] Chip en zócalo (no soldado); 100 nF pegado; 10 µF con la polaridad correcta
- [ ] Tabla 9.5 completa sin errores
- [ ] Cable: orden OUT_P · GND · OUT_R · 3V3, rotulado, termoencogible puesto
- [ ] Repetición de las Fases 1 y 2 con la placa: dispersión ______ %; pendiente ______ ns/pF; offset ______ ns
- [ ] Electrodos conectados; aire ______ kHz / ______ pF; marco vacío ______ kHz / ______ pF

**Final**

- [ ] Sección 11 completa
- [ ] Todo anotado en la libreta y en `data/`

**Dónde seguir:** la medición con muestras de humedad conocida (gravimetría, protocolo fijo, registro y ajuste) está en [../docs/plan_de_medicion.md](../docs/plan_de_medicion.md). Las fases 5 a 10 del proyecto (muestras, pantalla, alimentación, caja, ensayo, informe) están en [guia_prototipo_final.md](guia_prototipo_final.md), sección 5.

---

## Anexo A. Resumen en una página: qué va dónde

| Pieza | Protoboard (Fase 1-2) | Placa universal (Fase 4) | ESP32 | Cabezal (acrílico) |
|---|---|---|---|---|
| 74HC14 | Sobre el canal central | En el zócalo (enchufado, no soldado) | — | Dentro de la placa universal |
| Zócalo DIP-14 | — | Soldado | — | — |
| R_sonda (≈ 100 kΩ) | Pin 2 ↔ pin 1 | Soldada pin 2 ↔ pin 1 | — | — |
| R_ref (≈ 47 kΩ) | Pin 4 ↔ pin 3 | Soldada pin 4 ↔ pin 3 | — | — |
| C_ref 22 pF | Pin 3 ↔ riel GND | Soldado pin 3 ↔ GND | — | — |
| 22 pF "de sonda" (Fases 1-2) | Pin 1 ↔ riel GND (1 a 4 en paralelo) | Temporal en pads E1-GND (9.7) | — | — |
| 100 nF | Pin 14 ↔ riel GND, pegado al chip | Pin 14 ↔ pin 7, pegado al zócalo | — | — |
| 10 µF | Riel + ↔ riel − (pata larga a +) | 3V3 ↔ GND a la entrada del cable | — | — |
| Puentes | Pin 2→5, pin 4→9, pines 11 y 13→GND | Ídem, soldados | — | — |
| Electrodos E1, E2 | — | E1 → nodo pin 1; E2 → GND | — | Baquelita sobre acrílico, cobre arriba, con barniz |
| Cable de 4 hilos | — | Soldado: OUT_P pin 6, GND, OUT_R pin 8, 3V3 | Dupont hembra: J1 pin 4, J1 pin 22, J1 pin 5, J1 pin 2 | Fijado al acrílico |
| Cables Dupont de prueba | OUT_P, OUT_R, 3V3, GND a la ESP32 | — | J1 pin 4, J1 pin 5, J1 pin 2, J1 pin 22 | — |
| LCD 2004A | — | — | J1 pin 1, J3 pin 1, J3 pin 4, J3 pin 5 | — |

## Anexo B. Tabla completa de conexiones (pin a pin)

### B.1 74HC14

| Pin | Nombre | Conecta a | Nodo |
|---|---|---|---|
| 1 | 1A | R_sonda (otra pata al pin 2); E1 (o 22 pF a GND en Fases 1-2) | Entrada sonda |
| 2 | 1Y | R_sonda; pin 5 | Salida sonda |
| 3 | 2A | R_ref (otra pata al pin 4); C_ref 22 pF a GND | Entrada referencia |
| 4 | 2Y | R_ref; pin 9 | Salida referencia |
| 5 | 3A | Pin 2 | Salida sonda |
| 6 | 3Y | Hilo OUT_P → ESP32 GPIO4 (J1 pin 4) | OUT_P |
| 7 | GND | GND; 100 nF; pines 11 y 13 | GND |
| 8 | 4Y | Hilo OUT_R → ESP32 GPIO5 (J1 pin 5) | OUT_R |
| 9 | 4A | Pin 4 | Salida referencia |
| 10 | 5Y | Nada (libre) | — |
| 11 | 5A | GND | GND |
| 12 | 6Y | Nada (libre) | — |
| 13 | 6A | GND | GND |
| 14 | VCC | 3V3; 100 nF | 3V3 |

### B.2 ESP32-S3-DevKitC-1

| Encabezado | Pin (serigrafía) | Conecta a | Uso |
|---|---|---|---|
| J1 pin 1 | 3V3 | LCD VCC | Final y pruebas |
| J1 pin 2 | 3V3 | Hilo 3V3 del cabezal (o riel + de la protoboard) | Final y pruebas |
| J1 pin 4 | GPIO4 | Hilo OUT_P (pin 6 del 74HC14) | Final y pruebas |
| J1 pin 5 | GPIO5 | Hilo OUT_R (pin 8 del 74HC14) | Final y pruebas |
| J1 pin 6 | GPIO6 | Puente a J1 pin 4 | **Solo prueba de banco** (`-DOSC_SIM=ON`) |
| J1 pin 7 | GPIO7 | Puente a J1 pin 5 | **Solo prueba de banco** (`-DOSC_SIM=ON`) |
| J1 pin 22 | G | Hilo GND del cabezal (o riel − de la protoboard) | Final y pruebas |
| J3 pin 1 | G | LCD GND | Final y pruebas |
| J3 pin 4 | GPIO1 | LCD SDA | Final y pruebas |
| J3 pin 5 | GPIO2 | LCD SCL | Final y pruebas |
| USB UART | — | Computador o power bank | Alimentación y consola |

Pines que no se usan: ver [pinout.md](pinout.md).

## Anexo C. Índice de figuras

| Figura | Archivo | Contenido | Sección |
|---|---|---|---|
| 1 | [figuras/F01_bloques.svg](figuras/F01_bloques.svg) | Diagrama de bloques del sistema | 1.2 |
| 2 | [figuras/F02_esquema_oscilador.svg](figuras/F02_esquema_oscilador.svg) | Esquema eléctrico completo de la placa del oscilador | 6.3 |
| 3 | [figuras/F03_pines_74hc14.svg](figuras/F03_pines_74hc14.svg) | Pines del 74HC14 y su función en el proyecto | 6.2 |
| 4 | [figuras/F04_protoboard.svg](figuras/F04_protoboard.svg) | Montaje en protoboard (Fases 1 y 2) | 6.5 |
| 5 | [figuras/F05_perfboard.svg](figuras/F05_perfboard.svg) | Montaje en la placa universal 5 × 7 cm | 9 |
| 6 | [figuras/F06_cable.svg](figuras/F06_cable.svg) | Cable de 4 hilos: extremo soldado y extremo Dupont | 10 |
| 7 | [figuras/F07_ataque_baquelita.svg](figuras/F07_ataque_baquelita.svg) | Ataque de la baquelita con cloruro férrico | 8.1 |
| 8 | [figuras/F08_montaje_lateral.svg](figuras/F08_montaje_lateral.svg) | Corte lateral y vista superior del cabezal | 8.5 |
| 9 | [figuras/F09_cuerpo_esp32.svg](figuras/F09_cuerpo_esp32.svg) | La ESP32-S3-DevKitC-1 con los pines usados | 6.6 |
| 10 | [figuras/F10_calibracion.svg](figuras/F10_calibracion.svg) | Calibración con 22, 44, 66 y 88 pF | 7 |
| — | [../cad/electrodos_baquelita.svg](../cad/electrodos_baquelita.svg) | Plantilla 1:1 de la máscara de los electrodos | 8.1 |
