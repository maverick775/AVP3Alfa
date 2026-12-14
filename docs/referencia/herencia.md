# Herencia del LTS: clasificación por módulo

- Referencia: `maverick775/AVP-2SIM` `lts/integration` @ `9a801248c583de0d9d39952fab356ac4e8277643`, gitlink `src/lib/AVPxGPRS_SIM900` → `d5d9e4cfaf142175cd879a54cdc1f12a782e5ee0` (ver `LTS_REF.env`).
- Estado de este documento: **PROPUESTA [DIS]**. Nada se copia al repo hasta que su fila pase a "Aprobado" y llegue en un PR propio con la cita del archivo y el SHA de origen en la cabecera del archivo copiado.
- Líneas: `wc -l` sobre el clon de lectura del 2026-11-30 [VER].

Clases (AGENTS.md): **M** mantener en MEGA · **E** encapsular · **P** portar al Pico · **R** reimplementar conservando contrato · **X** retirar (requiere aprobación).

| Módulo en la referencia | Líneas | Qué hace | Clase propuesta | Destino en AVP3Alfa | Notas |
|---|---|---|---|---|---|
| `examples/Programacion/AVP2_7/AVP2_7.ino` (`handleRemote`, `repeater`, `pauseRC/resumeRC`) | 513 | RF 433 MHz (RCSwitch, INT0), repetidor por pin 13, CC1101 opcional | **M + E** | `firmware/mega/` | `repeater()` bloquea ≈ 5.5 s [CALC]: volverlo cooperativo antes de fijar `T_ack` (C-02) |
| `examples/Programacion/AVP2_7/controles.h`, `Controles/` | — | Tabla de controles compilada | **R** | Tabla RF persistente (ADR-001) | Numeración visible se conserva (DB-7) |
| `src/AVP_RearmCooldown.h` | 101 | Política de rearme (sin Arduino) | **M** | `firmware/mega/` | Ya es lógica pura; candidata a prueba de host directa |
| `src/AVP_ActivationPolicy.h` | 45 | Política de activación por origen | **M** | `firmware/mega/` | El origen SMS/llamada llega ahora por el bridge (`origin` u8) |
| `src/AVP_PrivilegedBypass.h`, `AVP_ProfileIds.h`, `AVP_DeploySelector.h`, `AVP_2SIM_Config.h` | 208 | Perfiles y configuración de despliegue | **R** | Política del MEGA (CFG kind 2) | Revisar qué es de cliente y qué de compilación |
| `src/AVP-2SIM.cpp/.h` | 7 924 | Clase principal: modos de alarma, sirena, comandos, glue celular | **E** (alarma) + **P** (comandos) | MEGA: modos y salidas. Pico: parseo de comandos | El archivo mezcla capas: separar por función, no copiar entero |
| `src/CommonTypes.h` | 498 | Tipos compartidos | **R** | `lib/AVP3Alfa_Bridge` (solo lo del contrato) | Los códigos del bridge los define la especificación, no estos enums |
| `src/SIM800Manager/*` (AtDriver, SIMBus, SmsDriver, NetworkMonitor, SmsP0Stale) | ≈ 6 700 | Driver AT SIM800 sobre SoftwareSerial 62/63 @ 4800 | **R** en el coprocesador | `firmware/copro/core/` (ModemService) capa AT A7670G | Sin TinyGSM (ADR-002). Rescatar casos de prueba y lecciones (P0 stale, CMGDA) |
| `src/smsHandler/*` (SMSHandler, SMSNotifier, `AVP-2KW.h`) | ≈ 1 980 | Palabras clave, parseo y notificación SMS | **P** | `firmware/copro/core/` | Los textos visibles no cambian sin aprobación (doc. 10) |
| `src/phoneBook/*` (ContactManager, PhoneBookSIM) | ≈ 2 970 | Directorio en SIM | **R** en el coprocesador | Directorio en FRAM (ADR-002) | Autorización solo por E.164 completo: corrige el hallazgo de comparación por sufijo (doc. 10) |
| `src/utils/StackPaint.*` | 227 | Medición de pila | **R** | `firmware/mega/` (`avp3_stack_min_ever`) | Mismo método, para comparar con DB-8 |
| `src/utils/WorkArena.h`, `src/WorkArena.cpp` | 49 | Arena de trabajo compartida | **X** en MEGA | — | Sin capa celular en la MEGA no hace falta; confirmar |
| `src/aliasHygiene.cpp` | 35 | Limpieza de alias | **P** | `firmware/copro/core/` | Alias nunca autoriza |
| `src/lib/AVPxGPRS_SIM900` (submódulo) | — | Librería GPRS SIM900 | **X** | — | No entra al repo nuevo |
| `tests/host/*`, `tests/*.cpp`, `tests/*.py` | — | Pruebas de host | **R** | `tests/host/` | Reutilizar escenarios, no los stubs del SIM800 |
| `tools/rc/*`, `tools/directory/*` | — | Herramientas de alta de controles y directorio | **R** | `tools/` | Migración de equipos de campo: necesitan el censo (doc. censo-campo) |
| `.cursor/`, `docs/sprints/`, `docs/release/` del LTS | — | Historia de proceso del LTS | **X** | — | Se consultan en la referencia; no se copian |

## Pendientes

1. Aprobar o corregir la clase de cada fila (Erick).
2. Auditoría de cada módulo antes de su PR de migración (paso 8 de la v0.3).
