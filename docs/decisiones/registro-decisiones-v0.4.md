# Registro de decisiones v0.4 (2026-12-14)

Complementa `registro-decisiones-v0.3.md`. Lo no mencionado aquí sigue como en v0.3.

## Cambio de instrucciones del propietario (2026-12-14) — [Confirmado]

Las instrucciones de proyecto actualizadas por Erick piden:
- Evaluar **ESP32 (p. ej. ESP32-S3)** frente a **Raspberry Pi Pico 2 W (RP2350)** como coprocesador.
  Esto sustituye la instrucción del 2026-11-17 ("Pico 2, no Pico 2 W").
- Firmware del coprocesador con **HAL** (`uart`, `gpio`, `nvm`, `timer`, `watchdog`) y servicios portables
  (`ModemService`, `Directory`, `Bridge`, `Diagnostics`).
- NVM no extraíble para la configuración activa; microSD solo auxiliar.
- Reservas sin poblar para LoRa y LED de estado en el shield.

## Decisiones abiertas

| ID | Tema | Estado | Quién |
|---|---|---|---|
| DB-2 | Máximo de controles RF (24 bits) | [Pendiente] | Dato de Erick |
| DB-6 | Entradas cableadas | [Pendiente] | Dato de Erick |
| DB-7.5 | Patrón de sirena ST-A2 vs 2.7.3 | [Pendiente] | Erick |
| **DB-11** | Coprocesador: ESP32-S3 vs Pico 2 W (`docs/hardware/matriz-coprocesador.md`) | [Pendiente] | Propuesta técnica + aprobación de Erick |

## Efecto sobre documentos anteriores

- ADR-002 (FRAM SPI + Pico SDK) sigue PROPUESTO, pero su parte de toolchain solo aplica si DB-11 elige Pico 2 W.
  La parte de persistencia (FRAM externa) se reevalúa contra la flash A/B de cada candidato.
- Los documentos v0.2/v0.3 migrados dicen "Pico"; léase "coprocesador" salvo donde trate de detalles del RP2350.
  No se editaron para conservar su trazabilidad.
- Estructura de firmware: `firmware/pico/` pasa a `firmware/copro/{hal,core,ports/rp2350,ports/esp32}` [Propuesta].
