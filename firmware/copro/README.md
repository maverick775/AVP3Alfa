# Firmware del coprocesador

Coprocesador de servicios: único dueño del puerto AT del módem, del directorio de contactos,
de la autorización E.164 y de las notificaciones.

**Selección del MCU: [Pendiente] (DB-11).** Candidatos por instrucción del propietario:
**ESP32 (p. ej. ESP32-S3)** y **Raspberry Pi Pico 2 W (RP2350)**. En ambos, Wi-Fi/BLE
deshabilitados por defecto o solo en modo servicio. Matriz: `docs/hardware/matriz-coprocesador.md`.

```
hal/            interfaz HAL (uart, gpio, nvm, timer, watchdog). C99, sin SDK.
core/           servicios portables (Bridge, ModemService, Directory, Diagnostics)
ports/rp2350/   port Raspberry Pi Pico 2 W (Pico SDK)      [Propuesta]
ports/esp32/    port ESP32-S3 (ESP-IDF)                    [Pendiente]
```

Regla: `core/` nunca incluye cabeceras del Pico SDK ni de ESP-IDF. Todo acceso al hardware pasa por `avp3_hal_t`.
