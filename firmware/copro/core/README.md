# Núcleo portable del coprocesador

Lógica de negocio independiente del MCU. Solo usa `hal/avp3_hal.h` y `lib/AVP3Alfa_Bridge`.
Se compila y se prueba en host (`tests/host/test_core.c`) con un HAL falso.

| Servicio | Responsabilidad | Estado |
|---|---|---|
| `Bridge` | Recepción/emisión de tramas con la MEGA, handshake de época, idempotencia | [Propuesta] solo recepción |
| `avp3_at` (motor AT) | Transacciones AT por líneas, avisos (URC) y texto de SMS por longitud. Base de `ModemService`; diseño en ADR-003 | [Propuesta] probado en host, sin módem real y sin conectar a `avp3_core_tick()` |
| `ModemService` | Único cliente AT; encendido, verificación real de radio (`AT+CFUN?`), voz/SMS, `+CMGS` = `SMS_SUBMITTED` | [Propuesta] contrato en `avp3_modem.h`, sin implementación; diseño en `docs/diseno/modem-service.md` |
| `Directory` | 200 contactos, autorización por E.164 completo, fail-closed, generaciones crecientes | [Pendiente] |
| `Diagnostics` | Contadores, registros acotados con teléfonos enmascarados | [Pendiente] |

Watchdog: `avp3_core_tick()` lo alimenta solo cuando todos los servicios requeridos reportaron progreso
desde la última alimentación ([Propuesta]; criterio exacto de "progreso" por servicio [Pendiente]).
