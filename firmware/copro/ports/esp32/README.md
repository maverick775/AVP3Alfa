# Port ESP32 (p. ej. ESP32-S3) — [Pendiente]

Vacío a propósito hasta que la matriz `docs/hardware/matriz-coprocesador.md` tenga datos.

- Toolchain candidata: ESP-IDF con versión fijada [Pendiente: versión exacta]. Sin Arduino-ESP32 en la ruta crítica [Propuesta].
- Debe implementar `hal/avp3_hal.h` y enlazar `core/` sin cambios.
- Wi-Fi/BLE: no inicializados por defecto [Propuesta].
