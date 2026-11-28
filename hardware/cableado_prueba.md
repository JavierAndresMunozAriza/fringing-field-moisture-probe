# Cableado para la prueba de banco

Estado: v0. Prueba con el firmware compilado con `-DOSC_SIM=ON` (ver `firmware/README.md`). Números de pin del encabezado verificados el 2026-11-26 contra la tabla "Header Block" de la guía de usuario v1.1 de Espressif: J1 pines 1 y 2 = 3V3, J1 pin 4 = GPIO4, 5 = GPIO5, 6 = GPIO6, 7 = GPIO7, J1 pin 22 = GND; J3 pin 4 = GPIO1, pin 5 = GPIO2, pines 1, 21 y 22 = GND.

## Seguridad

- Máximo 3.3 V en cualquier GPIO. Nunca 5 V.
- Desconectar el USB antes de mover cables.
- No alimentar la pantalla con 5 V: los pull-up del adaptador pondrían 5 V en GPIO1 y GPIO2.

## Conexiones

| # | Desde | Hasta | Pin físico |
|---|---|---|---|
| 1 | LCD VCC | 3V3 | J1 pin 1 (o 2) |
| 2 | LCD GND | GND | J1 pin 22 (o J3 pin 1) |
| 3 | LCD SDA | GPIO1 | J3 pin 4 |
| 4 | LCD SCL | GPIO2 | J3 pin 5 |
| 5 | GPIO6 (salida simulada de la sonda) | GPIO4 (entrada sonda) | J1 pin 6 a J1 pin 4 |
| 6 | GPIO7 (salida simulada de la referencia) | GPIO5 (entrada referencia) | J1 pin 7 a J1 pin 5 |

La pantalla ya funcionó con este cableado (2026-11-26).

```
 ESP32-S3-DevKitC-1                    LCD 2004A + PCF8574T
 J1 pin 1  3V3  ------------------->  VCC
 J1 pin 22 GND  ------------------->  GND
 J3 pin 4  GPIO1 ------------------>  SDA
 J3 pin 5  GPIO2 ------------------>  SCL

 J1 pin 6  GPIO6 --[puente]--> J1 pin 4  GPIO4   (sonda)
 J1 pin 7  GPIO7 --[puente]--> J1 pin 5  GPIO5   (referencia)
```

## Pasos y resultado esperado

1. Apagado: hacer las conexiones 1 a 6 de la tabla.
2. Compilar, cargar y abrir la consola con la secuencia manual de `firmware/README.md`, compilando con `-- -DOSC_SIM=ON`.
3. Serie al arrancar: `CSV_HEADER,time_ms,probe_count,ref_count,gate_ns,probe_period_ns,ref_period_ns,probe_freq_hz` y `SIM,model,slope_ns_per_pf=<v>,offset_ns=<v>,SYNTHETIC`.
4. Cada pocos segundos un paso: `SIM,step=<i>,c_equiv_pf=<v>,probe_hz=<v>,ref_hz=<v>`, seguido de líneas `CSV,<time_ms>,...`.
5. Pasos esperados (modelo SYNTHETIC, pendiente 92.3 ns/pF, offset 923 ns): 22, 44, 66 y 88 pF, aprox. 338.6, 200.6, 142.6 y 110.5 kHz en `probe_freq_hz`.
6. LCD: la fila 1 muestra la frecuencia cambiando con cada paso (unos 339, 201, 143 y 111 kHz) y las otras tres filas quedan en `NO CAL` (no hay calibración). Verificado el 2026-11-28 con la placa: el usuario confirmó que se ve así.

Si aparece `no edges counted`: puente ausente o flojo (GPIO6 a GPIO4 o GPIO7 a GPIO5). Desconectar el USB, revisar y repetir.

Los datos son SYNTHETIC: no sirven para calibrar.

## Lista para informar al asistente

- [ ] LCD enciende y muestra texto (sí/no, qué texto)
- [ ] Aparece `CSV_HEADER` (sí/no)
- [ ] Aparece `SIM,model,...,SYNTHETIC` (sí/no)
- [ ] `probe_freq_hz` por paso: 22 pF = ___ Hz, 44 pF = ___ Hz, 66 pF = ___ Hz, 88 pF = ___ Hz
- [ ] `no edges counted` (sí/no, en qué canal)
- [ ] Cualquier error o reinicio en el log
