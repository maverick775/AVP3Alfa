# Documentación AVP3Alfa — índice

| Ruta | Contenido | Origen (archivos del proyecto) | Estado |
|---|---|---|---|
| `decisiones/registro-decisiones-v0.4.md` | Cambio de instrucciones 2026-12-14, DB-11 coprocesador | nuevo | Vigente |
| `decisiones/registro-decisiones-v0.3.md` | Línea base 2026-11-30 y decisiones abiertas | v0.3/00 | Vigente |
| `decisiones/registro-decisiones-v0.2.md` | DB-1..DB-10 con opciones | v0.2/00 | Vigente salvo correcciones v0.3 |
| `decisiones/ADR-001-configuracion-rf-persistente.md` | Tabla RF persistente en la MEGA | v0.2/04 | PROPUESTO |
| `decisiones/ADR-002-persistencia-y-toolchain-pico.md` | FRAM SPI + Pico SDK | v0.3/09 | PROPUESTO; toolchain sujeta a DB-11 |
| `decisiones/ADR-003-motor-at.md` | Motor AT propio del coprocesador y plan de migración | nuevo | PROPUESTO |
| `decisiones/ADR-004-licencia-y-colaboracion.md` | Licencia MIT y reglas de colaboración | nuevo | ACEPTADO (licencia) |
| `diseno/modem-service.md` | SIM800Manager sin librería externa: diseño y aportes de Seeed | nuevo | PROPUESTO |
| `contrato-mega-pico.md` | Quién decide y quién ejecuta; operación degradada | v0.2/02 | PROPUESTO |
| `bridge/especificacion.md` | Protocolo MEGA–Pico (COBS + CRC-16) | v0.2/03 | PROPUESTO. Ver nota C-01 |
| `matriz-funcional.md` | Comportamiento del clásico que no debe cambiar | v0.2/01 | Vigente |
| `pruebas/matriz-pruebas.md` | Pruebas celulares y eléctricas | v0.2/05 | Vigente |
| `hardware/shield-mega-requisitos-g2.md` | Requisitos del shield rev A | v0.3/08 | G2 |
| `hardware/matriz-coprocesador.md` | ESP32-S3 vs Pico 2 W | nuevo | Pendiente (DB-11) |
| `hardware/censo-campo.md` | Formulario de censo por equipo | v0.3/07 | Pendiente de llenar |
| `hardware/investigacion-mcp-kicad-v0.1.md` | Herramientas KiCad | herramientas/ | Investigación |
| `referencia/LTS_REF.env` | SHA de referencia del LTS | — | Verificado 2026-11-30 |
| `referencia/herencia.md` | Clasificación de módulos del LTS | nuevo | PROPUESTO |
| `referencia/diferencias-2.7.3-vs-lts.md` | Cambios visibles 2.7.3 → referencia | v0.3/10 | Vigente |
| `historico/` | Entrega 1, alcance v0.1, evaluación 2026-11-30 | raíz, evaluacion/ | Histórico, no normativo |

Los documentos migrados se copiaron **sin editar** desde los archivos del proyecto el 2026-11-30.
Las correcciones C-01..C-05 de `registro-decisiones-v0.3.md` prevalecen sobre el texto de v0.2
(por ejemplo, `especificacion.md` §3.2 aún dice que `Serial3` no está libre; C-01 lo corrige).

Desde el 2026-12-14 (`registro-decisiones-v0.4.md`), donde los documentos migrados dicen "Pico" debe leerse
"coprocesador": la selección ESP32-S3 vs Pico 2 W está pendiente (DB-11).
