# Revisión crítica del informe "Sonda de Medición de Constante Dieléctrica v2.1" (Proyecto_CamposF.pdf)

Fecha de la revisión: 2026-11-23. Documento revisado: 27 páginas, junio de 2026, ESP32-C6 + NE555 + LCD 20×4. Revisión hecha leyendo el texto completo y los diagramas; las simulaciones y comprobaciones propias se indican como tales.

## 1. Qué es el documento y qué no es

Es una **guía de diseño y armado** (teoría, lista de materiales, conexiones, código, calibración, guion de exposición). **No contiene ninguna medición**: el Cuadro 4 ("Completar con mediciones reales del prototipo", p. 7) está en blanco, y no hay tablas de error, gráficas ni fotos del prototipo. Todos los números (capacitancias, voltajes, conteos del ADC) son calculados. Por lo tanto el documento **no demuestra que el sistema funcione**; si el equipo tiene mediciones aparte, hay que pedírselas.

## 2. Veredicto

Documento largo y bien presentado, pero con **fallas de fondo en el principio de medición**, no solo en los componentes:

1. El circuito detector, tal como está dibujado (sección 5.3), no produce tensión continua.
2. Aun corregido, la señal en el rango útil del café es de decenas de mV, del orden de 1 LSB del ADC por cada 1 % de humedad.
3. Los valores de εr del café (8 y 20) no tienen sustento y el umbral "APTO" (εr < 5) clasificaría como aceptable café muy húmedo.

La calidad de las piezas (ESP32-C6, NE555, resistencias, capacitores) **no es el problema**: son piezas corrientes y razonables. El problema es el diseño.

## 3. Hallazgos críticos

### F1. El detector, tal como está dibujado, da ≈ 0 V (verificado por simulación propia)

Circuito (sección 5.3 y paso 6.1): salida del NE555 → placa 1 → [capacitancia Cx entre placas] → placa 2 → ánodo del 1N4148 → cátodo con R_L = 100 kΩ y C_f = 100 nF a tierra, más el divisor 10 k / 22 k hacia el ADC. La placa 2 **no tiene ningún camino de corriente continua a tierra** salvo el propio diodo.

Razón: Cx bloquea la corriente continua, así que la corriente media que entra al nodo de la placa 2 debe ser cero. Pero la carga (R_L y el divisor) exige una corriente media positiva que solo puede venir del diodo. La única solución estable es que la tensión en el cátodo caiga a ≈ 0. Un rectificador de media onda acoplado por capacitor necesita un camino de retorno de continua (por ejemplo un diodo a tierra, que lo convierte en circuito fijador).

Simulación (script propio, diodo 1N4148 con parámetros SPICE típicos, onda cuadrada del 555 de 3.3 V, 67.9 kHz, 73.6 % de ciclo, carga real = R_L en paralelo con el divisor = 24.2 kΩ): tensión continua en el cátodo = **0.0 mV** para todos los casos (aire, café, agua; con y sin 9 pF parásitos). El informe predice 3.49 V en aire. **Control**: el mismo simulador con un diodo de retorno a tierra da tensiones positivas y crecientes con Cx, así que el 0 no es un error del simulador.

Alcance: es lo que resulta con las hipótesis del informe. En un montaje real pueden aparecer pocos mV por fugas, pero no los 2.3 a 2.5 V que el paso 6.7 espera leer en GPIO0 con la sonda en aire.

### F2. El signo de la dependencia contradice el modelo del informe

Con Cx en **serie** (como está dibujado), la tensión detectada **sube** al aumentar la capacitancia (control de F1: 17 mV en aire, 41 mV con εr = 2.5, 57 mV con 3.5, 842 mV con agua). El informe usa la fórmula de un divisor con Cx en **derivación** (`1/√(1+(2πfCxR_L)²)`), que da una tensión que *baja* con Cx, y declara la pendiente negativa como "físicamente correcta". La fórmula no corresponde al circuito que ellos dibujan. Además usa Vcc/√2 (valor eficaz de una senoidal) como si fuera el nivel continuo tras un rectificador, e ignora la caída del diodo y la carga del divisor.

### F3. Valores de εr del café sin sustento y clasificación peligrosa

El informe asigna εr = 8 al café a 14–20 % y εr = 20 al café a más de 20 % (Cuadro 2), sin cita. Nuestra nota (`docs/investigacion/01_cafe.md`, Berbert et al. 2007, café pergamino a 21 °C) da ε′ ≈ 2.5 a 3.6 (suelto) y hasta ≈ 4.6 (compactado) a 80 kHz para 12.6–22.7 % b.h., es decir, **entre 2 y 4 veces menos**. El código clasifica como "APTO" todo εr < 5 (`UMBRAL_ER_APTO`) y "PELIGROSO" solo a partir de εr ≥ 10, valores que el café real no alcanza: con esos umbrales, café a 22 % de humedad se mostraría en verde, sin zumbador. En una herramienta cuyo objetivo declarado es evitar hongos y micotoxinas, ese error es un falso "seguro". (Alcance: la nota de café es de pergamino y las lecturas de figuras tienen ±0.05; el informe no dice qué grano usa.)

### F4. Resolución real mucho peor que la afirmada

El informe afirma que 2741 cuentas de ADC bastan "para distinguir diferencias de humedad del orden del 1 %". Mi simulación del circuito corregido (con diodo de retorno): pasar de εr = 2.5 a 3.5 cambia la tensión en GPIO0 unos **11 mV**. Con la pendiente de nuestra nota (≈ 0.09 de ε′ por cada 1 % de humedad) eso es ≈ **1 mV por 1 %**, es decir, del orden de **1 LSB** (0.8 mV) del ADC, antes de ruido. Como la medida es una amplitud absoluta sin compensación alguna, el ruido del ADC con Wi-Fi activo, la deriva del diodo con la temperatura y la variación de la alimentación del boost afectan directamente a esa lectura. No los medí; a ese nivel de señal es esperable que dominen. Para comparar: nuestro oscilador, en el modelo, da ≈ 0.6 fF por conteo en 20 ms, y 1 % de humedad ≈ 76 fF como cota superior (≈ 120 conteos).

### F5. Calibración de dos puntos aire y agua

Calibrar con agua destilada (εr 78–80) y extrapolar a εr 2–4 es una interpolación lineal entre extremos para una respuesta no lineal; el café ocupa menos del 3 % del rango. El agua en contacto con cobre desnudo se contamina e introduce conducción. Los coeficientes de humedad (`H = 12·ln(εr) − 2`) son valores propuestos sin fuente; el propio informe pide ajustarlos con muestras, pero los constantes de calibración son `#define` que obligan a recompilar.

### F6. Geometría y efecto de borde

- El paso 6.1 manda cortar un espaciador de acrílico de **10 × 5 cm y 12 mm** entre las placas y atornillar las esquinas. Si es un bloque macizo, no queda sitio para la muestra y C0 no sería 3.689 pF "en aire" (sería la del acrílico). Si es un marco, el texto no lo dice. Esto es ambiguo y debe aclararse.
- El factor de borde η = 1 + d/(π·A/P) = 1.229 es una fórmula heurística sin cita; decir que "se compensa automáticamente con la calibración" no es válido, porque la parte del campo que sale de la zona rellena depende de εr de la muestra.
- Las capacitancias parásitas (la capacitancia del 1N4148, hasta ≈ 4 pF según SPICE típico; el cable dupont de 40 cm de la placa 2, sin blindaje) son del mismo orden que C0 = 3.7 pF y no aparecen en el modelo.
- "Medir tableros sin preparación": un tablero entre las placas deja entrehierros de aire cuya capacitancia domina sobre la de la madera. Solo sirve para tableros de menos de 12 mm.

### F7. Errores de cálculo y de redacción

- Ec. (14): `(125,7)²` debería ser `(12,57)²` (2π·67.9 kHz·295 pF·100 kΩ = 12.6); el resultado 0.280 V corresponde al valor correcto, así que es un error tipográfico.
- Ec. (13)/(14) ignoran que el divisor de 32 kΩ carga el nodo del detector (R_L efectiva = 24.2 kΩ, no 100 kΩ).
- Se usa a la vez 3.3 V/4095 como paso del ADC y un rango de 3.1 V de entrada.
- El "Diagrama General" (p. 10) **no se renderizó**: en el PDF aparece código TikZ sin compilar en vez del esquema. La única descripción del circuito detector es el dibujo en ASCII de la p. 11.
- Afirmaciones de contexto sin cita (pérdidas "anuales", umbral 12–13 %, costo de un medidor comercial).

### F8. Hardware y software

Verificado contra documentación:
- **GPIO8 (zumbador) y GPIO9 (LED verde) son pines de arranque (strapping)** en la ESP32-C6 (GPIO4, 5, 8, 9 y 15, según la guía GPIO de ESP-IDF). Un LED o zumbador en esos pines puede alterar el arranque.
- El código usa el esquema de calibración **line fitting** (`adc_cali_create_scheme_line_fitting`). La documentación de ESP-IDF para la ESP32-C6 solo describe el esquema **curve fitting**; es probable que el código, tal como está impreso, no compile (no lo compilé). También `CONFIG_ADC_CALI_EFUSE_TP_ENABLE` no parece corresponder a la C6 (no verificado). `ADC_ATTEN_DB_11` es un alias obsoleto de 12 dB.

No verificado (señalado como riesgo):
- La LCD 20×4 alimentada a 3.3 V puede tener contraste insuficiente.
- El zumbador activo de 5 V conectado directo a un GPIO de 3.3 V.
- LiPo y TP4056: el informe no menciona protección contra sobredescarga.
- 128 lecturas del ADC con 1 ms entre ellas bloquean 128 ms por medición, con Wi-Fi AP activo (ruido).
- La contraseña del Wi-Fi está escrita en el código y se muestra en la pantalla.

## 4. ¿Son sus materiales peores que los nuestros?

No de forma que importe. Y **que sus componentes fueran peores no implicaría que el nuestro funcione mejor**: el rendimiento lo decide el principio de medición y el circuito, no el precio de las piezas. Tampoco nuestro sistema está validado todavía.

| Aspecto | Informe externo | Nuestro diseño | Lectura |
|---|---|---|---|
| Magnitud medida | Amplitud continua tras un diodo, leída con el ADC | Frecuencia contada con el PCNT, con oscilador de referencia | El nuestro es más robusto **por diseño**; sin comprobar en hardware |
| Compensación de deriva | Ninguna | Oscilador de referencia con C0G en el mismo chip | Ventaja de diseño nuestra |
| Resolución (modelo) | ≈ 1 LSB por 1 % | ≈ 0.6 fF por conteo; 1 % ≈ 76 fF (cota superior) | Ventaja nuestra en el modelo; falta ruido real |
| Geometría | Placas paralelas 10×5 cm, d = 12 mm; la muestra va entre placas; C0 = 3.7 pF | Tiras coplanares, campo marginal, una sola cara; C0 ≈ 0.84 pF | Distintas: la de ellos mide volumen entre placas, la nuestra una capa superficial; la nuestra es más sensible a parásitas |
| Datos de εr | Valores propuestos sin fuente | Datos publicados (Berbert 2007) y el firmware se niega a dar humedad sin calibración | Ventaja nuestra |
| Calibración | Aire y agua, constantes en el código | C0G de referencia y muestras de humedad conocida (semana 4) | Más sólida la nuestra; pendiente |
| Microcontrolador | ESP32-C6, 160 MHz | ESP32-S3 N16R8, con PCNT | Ambos sobran; no es el cuello de botella |
| Pantalla | LCD 20×4 a 3.3 V | LCD 16×2 a 5 V con convertidor de nivel | La de ellos informa más; el contraste a 3.3 V no está verificado |
| Funciones extra | Wi-Fi, servidor web, LED, zumbador | Ninguna todavía | Ventaja suya en funciones |
| Pruebas de software | Ninguna mostrada; el código quizá no compile | 22 pruebas del núcleo + 25 de Python; compila y arranca en la placa | Ventaja nuestra |
| Documentación | 27 páginas; esquema roto; sin resultados | Lista de compras con validación; sin informe completo | Mejor presentada la suya; la nuestra, más verificable |

## 5. Qué tomar y qué evitar para nuestro proyecto

Tomar: los indicadores LED y zumbador por umbral (una vez calibrados), la calibración gravimétrica con estufa a 105 °C (ya la tenemos prevista), la advertencia sobre la temperatura del agua si se usa como referencia, y la estructura de guion de exposición.

Evitar: valores de εr sin fuente, umbrales de "apto" inventados, calibraciones en `#define`, pines de arranque, y presentar números calculados como resultados.

Riesgos propios que este informe nos recuerda: nuestras capacitancias son de menos de 1 pF en la sonda, así que las parásitas importan más que en el diseño de ellos; hay que medirlas con los C0G (tarea P5) antes de afirmar sensibilidad.

## 6. Qué no verifiqué

- No se construyó ni midió su circuito; F1, F2 y F4 salen de una simulación propia con un diodo de parámetros típicos.
- No compilé su código.
- Los valores de ε′ del café vienen de nuestra nota (pergamino), no de una medición propia.
- La reacción del contraste de la LCD, el zumbador y la protección de la LiPo son riesgos, no hechos comprobados.
