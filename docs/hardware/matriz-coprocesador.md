# Matriz comparativa del coprocesador — ESP32-S3 vs Raspberry Pi Pico 2 W

Estado: **[Pendiente]** (DB-11). Esqueleto de criterios; ninguna celda se llena sin fuente primaria
(hoja de datos del SKU exacto y de la placa/portadora, con versión y sección). No hay decisión tomada.

| Criterio | ESP32-S3 (SKU/módulo [Pendiente]) | Pico 2 W (RP2350 + CYW43439) | Fuente |
|---|---|---|---|
| UARTs físicas disponibles (bridge + módem + consola) | [Pendiente] | [Pendiente] | |
| RAM útil tras SDK y pila de red deshabilitada | [Pendiente] | [Pendiente] | |
| Consumo en reposo y activo, radio apagada | [Pendiente] | [Pendiente] | |
| Periféricos: SPI para NVM externa, DMA a UART, watchdog | [Pendiente] | [Pendiente] | |
| Toolchain reproducible y versión fijable (ESP-IDF / Pico SDK) | [Pendiente] | [Pendiente] | |
| Arranque seguro y OTA autenticada con rollback | [Pendiente] | [Pendiente] | |
| Superficie de ataque inalámbrica: Wi-Fi/BLE deshabilitados por defecto, modo servicio | [Pendiente] | [Pendiente] | |
| NVM no extraíble para configuración activa (flash A/B interna vs FRAM/EEPROM externa) | [Pendiente] | [Pendiente] | |
| Niveles lógicos frente al módem A7670G (HAISEN) y la MEGA (5 V) | 3.3 V [Pendiente confirmar] | 3.3 V [Pendiente confirmar] | |
| Disponibilidad y ciclo de vida a 36 meses | [Pendiente] | [Pendiente] | |
| Footprint/montaje en el shield de la MEGA | [Pendiente] | [Pendiente] | |

Verificado hasta ahora:
- [Verificado] `pico2_w` es placa soportada en pico-sdk 2.1.0, 2.1.1 y 2.2.0 (`src/boards/include/boards/pico2_w.h`).

Nota: la instrucción del 2026-11-17 fijaba "Pico 2 sin W". Las instrucciones de proyecto vigentes
(2026-12-14) piden evaluar ESP32 (p. ej. ESP32-S3) frente a Pico 2 W. Mandan las vigentes.
