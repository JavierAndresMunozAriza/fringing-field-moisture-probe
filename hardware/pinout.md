# Asignación de pines — ESP32-S3-DevKitC-1 (N16R8)

Estado: v1 (2026-11-23). Placa verificada: ESP32-S3-DevKitC-1 con módulo N16R8 (16 MB flash, 8 MB PSRAM octal). Firmware en Zephyr (`esp32s3_devkitc/esp32s3/procpu`). Los números de pin del encabezado vienen de la tabla "Header Block" de la guía de usuario v1.1 de Espressif ([enlace](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32s3/esp32-s3-devkitc-1/user_guide_v1.1.html)).

Regla de oro: **ningún GPIO recibe más de 3.3 V.** El límite exacto de entrada no se verificó en la hoja de datos del ESP32-S3 (sección 4.1); se asume 3.3 V como máximo seguro. Todo el sistema (cabezal y pantalla) trabaja a 3.3 V.

## Pines asignados

| Función | GPIO | Encabezado | Dirección | Nota |
|---|---|---|---|---|
| Oscilador de la sonda (búfer 74HC14) → PCNT unidad 0, canal A | 4 | J1 pin 4 | entrada | Zephyr: `PCNT0_CH0SIG_GPIO4`. Salida a 3.3 V |
| Oscilador de referencia (búfer 74HC14) → PCNT unidad 1, canal A | 5 | J1 pin 5 | entrada | Zephyr: `PCNT1_CH0SIG_GPIO5` (confirmar la macro al compilar) |
| I2C SDA (pantalla LCD 2004A de 20×4 con adaptador PCF8574T, a 3.3 V) | 1 | J3 pin 4 | bidireccional | I2C0 por defecto de la placa en Zephyr (`esp32s3_devkitc-pinctrl.dtsi`), 100 kHz. La pantalla se declara en `firmware/dts/lcd2004_i2c.overlay` |
| I2C SCL (pantalla) | 2 | J3 pin 5 | salida | Ídem |
| 1-Wire del DS18B20 (opcional) | 6 | J1 pin 6 | bidireccional | Resistencia de 4.7 kΩ a 3V3 |
| Consola serie (puerto UART de la placa) | 43 / 44 | J3 pin 2 / 3 | TX / RX | Ya cableado al puente USB; no tocar |

Prueba de banco con oscilador simulado (`-DOSC_SIM=ON`): GPIO6 y GPIO7 se usan **solo** como salidas de simulación, con puentes GPIO6 a GPIO4 (sonda) y GPIO7 a GPIO5 (referencia); ver `hardware/cableado_prueba.md`. GPIO6 es también el pin opcional del DS18B20, por lo que ambos usos no se combinan.

Pantalla alternativa: OLED 0.96" SSD1306 (módulo con pines GND, VIN, SCL, SDA) en los mismos GPIO1/GPIO2, a 3V3, dirección **0x3C** (serigrafía 0x78; 0x3D si se cambia el puente). ASSUMPTION: no medida. Se elige al compilar con `-DDISPLAY_BACKEND=oled` y se declara en `firmware/dts/oled_ssd1306_i2c.overlay` (I2C a 400 kHz). Solo se conecta una pantalla a la vez en las pruebas.

Pantalla LCD: dirección I2C del PCF8574T **0x27** (A0–A2 abiertos). ASSUMPTION: no se ha medido; `firmware/tools/lcd_check` la confirma con un escaneo del bus (un PCF8574AT responde en 0x3F y solo cambia `reg` en el overlay). Se alimenta con **3V3 y GND de la placa**.

**Advertencia: no alimentar el adaptador con 5 V.** Sus resistencias de pull-up de SDA y SCL van a VCC: con 5 V pondrían 5 V en GPIO1 y GPIO2, y los pines del ESP32-S3 no toleran 5 V.

Alimentación: por el USB de la placa (power bank o computador) o, con batería propia, por el pin **3V3** desde el regulador MCP1700. Las opciones de alimentación de la placa son excluyentes: no conectar el USB mientras la batería alimenta el pin 3V3.

## Pines que NO se usan (verificados)

| GPIO | Motivo | Fuente |
|---|---|---|
| 0, 3, 45, 46 | Pines de arranque (strapping) | ESP-IDF, resumen de GPIO del ESP32-S3 |
| 19, 20 | USB nativo (D−, D+) y JTAG por USB | ESP-IDF; guía de usuario v1.1 |
| 26–32 | Flash / PSRAM | ESP-IDF |
| 33–37 | PSRAM octal en la variante R8. La guía del kit solo menciona 35–37; se evitan 33–37 por criterio conservador de ESP-IDF | ESP-IDF; guía v1.1 |
| 38 | LED RGB direccionable (v1.1; en v1.0 es el GPIO48) | guía v1.1 |
| 39–42 | JTAG por pines (MTCK, MTDO, MTDI, MTMS); reservar si se depura con JTAG externo | guía v1.1 |

Libres para ampliar: 7, 8, 9, 10, 11–18, 21, 47, 48.

## Cambio respecto a la v0

Se eliminó la lectura de batería por ADC (GPIO7 y su divisor): con power bank no hace falta, y con la batería propia se prescinde del indicador de nivel para reducir pines, código y fallas.

## Reglas para el firmware

- Estos pines viven en un solo overlay de devicetree y en un solo bloque de constantes; el núcleo de cálculo no los conoce.
- Antes de compilar con una macro de pinmux nueva, revisar que existe en `esp32s3-pinctrl.h` y que no choca con la lista de arriba.
