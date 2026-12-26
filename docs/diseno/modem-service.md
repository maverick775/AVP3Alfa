# ModemService: SIM800Manager sin librería externa

- Versión 0.1, 2026-12-25. Estado: **[Propuesta]**, fase F2. Sin implementación.
- Contrato en C: `firmware/copro/core/avp3_modem.h`. Motor AT: ADR-003 y `avp3_at`.
- Referencias [Verificado en código]: AVP-2SIM @ `9a801248`, AVPxGPRS_SIM900 @ `d5d9e4c`, GPRS_SIM900 de Seeed @ `4e57e65`.

## 1. Objetivo

Llevar al coprocesador el comportamiento de `SIM800Manager` sin la clase `GPRS`, y dejar claro qué viene de la librería de Seeed y qué es propio.

## 2. Qué depende hoy de la librería

| Capa del LTS | Líneas (.cpp) | Uso de la librería | Destino |
|---|---|---|---|
| `SIM800Manager` | 2691 | `init(GPRS&)` y una llamada, `findContactByName` | Se porta la política |
| `SmsDriver` | 1550 | Ninguno directo | Se porta la política |
| `NetworkMonitor` | 270 | Ninguno | Se porta |
| `AtDriver` | 200 | Ninguno directo; usa `SIMBus` | Lo sustituye `avp3_at` |
| `SIMBus` | 977 | Casi todo: métodos `GPRS` y `sim900_*` | Desaparece |
| `PhoneBookSIM` | — | `sim900_*` | No se porta; lo sustituye `Directory` |

La política ya está separada de la librería. El acoplamiento real está en `SIMBus`, así que se sustituye el transporte y se conserva la política.

## 3. Función por función

Autoría: líneas actuales según `git blame -w` del fork. Es una medida aproximada; indica quién tocó cada línea por última vez, no quién ideó la función.

| Función de la librería | Autoría principal | Qué aportó | Reemplazo en AVP3Alfa | Fase |
|---|---|---|---|---|
| `sim900_send_cmd`, `sim900_wait_for_resp`, `sim900_read_buffer` | Seeed | Enviar y esperar, con timeout total y entre caracteres | `avp3_at`: línea final completa, sin esperas | F1, en PR |
| `init`, `checkPowerUp` | Seeed, ortegafernando, AVP | Secuencia inicial | Estados `BOOTING` y `CONFIGURING` | F2 |
| `powerUpDown` | Seeed | Pulso de encendido | GPIO por HAL, tiempos en el perfil | F2 |
| `hardwareReset` | AVP | Pulso RST | Corte del rail. HAISEN no expone RESET | F2 |
| `sendAT_CMD` | AVP | Comando con reintentos | `avp3_at_start` | F1, en PR |
| `isNetworkRegistered` | lanselambor (Seeed) | `CREG` | Sondeo de red; `CEREG` pendiente de manual | F3 |
| `getSignalStrength` | Imaduddin A Majid | `CSQ` | Sondeo de red | F3 |
| `isSMSunread` | Seeed | `CMGL` sin marcar como leído | Aviso `+CMTI` y `CMGL` de respaldo | F4 |
| `readSMS` | Seeed y AVP | Campos de `CMGR`; AVP añadió rechazar respuestas cortadas | Lectura por longitud, sin alias | F4 |
| `deleteSMS` | juan3211, Seeed | `CMGD` | Borrar solo después de entregar el mensaje | F4 |
| `isCallActive` | Seeed y AVP | `CPAS` + `CLCC` | `RING` y `+CLIP` inician; `CLCC` confirma | F5 |
| `hangup` | Seeed | `ATH` | Transacción `ATH` | F5 |
| `sendSMS` | ortegafernando, Seeed, juan3211 | Prompt, texto, Ctrl-Z | Exige `+CMGS: <mr>` | F6 |
| Agenda (`getBookEntry`, `addBookEntry`, `delBookEntry`) | Jonas Meyer | `CPBR` y `CPBW` | No se porta. Sirve de referencia para importar contactos | — |
| `getBookStorage`, `findContactByName` | AVP | `CPBS` y `CPBF` | No se porta | — |
| TCP, HTTP, NTP, USSD, ubicación | Simon Roehrl y otros | Datos | No se usa en AVP | — |

## 4. Arquitectura

```
 Directory · Bridge · textos de SMS
        │  avp3_modem_send_sms()      ▲  avp3_modem_event_t
 ┌──────▼─────────────────────────────┴──────┐
 │ avp3_modem     estados y recuperación     │  ← SIM800Manager
 │ modem_net      salud de red               │  ← NetworkMonitor
 │ modem_sms_tx   cola, reintentos, saldo    │  ← SmsDriver
 │ modem_sms_rx   recepción                  │  ← drenaje en AVP-2SIM.cpp
 │ modem_call     llamada entrante           │  ← isCallActive y RING
 │ perfil         SIM800L │ A7670G           │  ← constantes dispersas
 ├───────────────────────────────────────────┤
 │ avp3_at        una transacción a la vez   │  ← SIMBus, AtDriver, sim900_*
 └──────┬────────────────────────────────────┘
        │ avp3_hal (uart, gpio, timer)
```

Un planificador interno decide quién usa el motor. Entre comandos, el orden es: llamada, SMS de alarma, recepción de SMS, otros SMS, sondeo de red. No interrumpe un comando en curso.

## 5. Qué comportamiento se conserva

| Regla | Valor en el LTS |
|---|---|
| Cola y vigencia de SMS | 8 lugares; 60 min |
| Ritmo de envío | 4.5 s entre SMS; 50 por hora |
| Reintentos | 3 intentos; espera de 15 s, 30 s... hasta 120 s |
| Saldo agotado | Códigos 38, 42 y 50 pausan la cola. No reinician la radio |
| Tras reiniciar la radio | 5 s sin enviar; `CMGF` y `CNMI` confirmados leyendo su valor |
| Reinicios de radio | Un solo árbitro; espera de 180, 240 y 300 s tras fallos |
| Señal | `CSQ` 99 aislado no es pérdida; se escala con 10 lecturas seguidas |
| Recuperación | 5 niveles: limpiar, reiniciar radio, radio completa, módem, corte físico |

Los valores se midieron o ajustaron con SIM800L. Para el A7670G son punto de partida, no criterio de aceptación.

## 6. Qué cambia

| # | Cambio | Motivo |
|---|---|---|
| 1 | Las esperas (`delay` de hasta 5 s al recuperar, 2.8 s al arrancar) pasan a estados | El coprocesador no debe dejar de atender a la MEGA |
| 2 | `READY` exige `AT+CFUN?` = 1 | Un módem puede contestar `AT` con la radio apagada |
| 3 | `SUBMITTED` exige `+CMGS: <mr>` | El camino rápido del LTS acepta solo `OK` |
| 4 | Una sola ruta de envío | El LTS tiene camino rápido y camino confiable; el segundo reenvía si falla el primero |
| 5 | Salen contactos, textos y sufijos | Son lógica de negocio |
| 6 | Una llamada sin número legible se entrega vacía y se rechaza | Fail-closed |
| 7 | Un módem sin recuperar por 20 min ya no provoca el reinicio de la MEGA | La alarma local no depende del módem |

**Decisión para F6.** Si se envió el texto y no hubo respuesta, el SMS pudo salir. Propongo reintentar solo los de alarma: es preferible un aviso duplicado a uno perdido. Los demás se marcan `UNKNOWN` sin reintento.

## 7. Migración

El contrato viejo no se copia tal cual. Equivalencias principales:

| `SIM800Manager` | `avp3_modem` |
|---|---|
| `init(GPRS&, Stream*, cb)` | `avp3_modem_init(perfil, evento)` |
| `tick()` | `avp3_modem_tick()` |
| `enqueueSMS`, `enqueueNotifySMS` | `avp3_modem_send_sms` |
| `getModemState`, `getNetworkHealth`, `canDispatchSms` | `avp3_modem_state`, `_net`, `_can_send` |
| `onRingDetected` | Desaparece: el motor recibe `RING` |
| `requestCallPriority`, `isBusBusy`, `setDrainInProgress` | Desaparecen: los resuelve el planificador |
| `radioSoftReset`, `hardReset`, `resetModem` | `avp3_modem_request_restart` |
| `enqueueStatusReply`, `enqueueFindReply`, `handleCommand` | Capa superior |

F2 se divide en tres PR pequeños: (a) perfil, arranque y configuración; (b) salud de red; (c) recuperación. La cola de SMS llega con F6.

## 8. Pruebas de F2 y criterio de aceptación

| ID | Prueba en PC, con módem simulado | Resultado esperado |
|---|---|---|
| M-01 | Arranque normal y arranque sin respuesta | `READY`, o recuperación acotada sin bucle |
| M-02 | `AT` responde y `CFUN?` devuelve 0 o 4 | `RADIO_OFF`; no se envían SMS |
| M-03 | Reinicio de radio que borra `CMGF` y `CNMI` | No envía hasta confirmarlos |
| M-04 | `CSQ` 99 una vez y diez seguidas | Sin acción; después, escala |
| M-05 | Saldo agotado con mala señal | No se reinicia la radio |
| M-06 | Módem mudo durante 24 h simuladas | Reinicios con límite; `tick()` nunca espera |
| M-07 | Mismos diálogos en el LTS y en el nuevo | Mismas transiciones, salvo las de la sección 6 |

Se acepta si M-01 a M-07 pasan en CI, no hay memoria dinámica y ninguna inclusión de Arduino, `GPRS` ni `sim900`.

## 9. Pendientes

1. Aprobar la fila de `SIM800Manager` en `docs/referencia/herencia.md`. La portación usa código del repositorio privado AVP-2SIM y lo publicaría.
2. Manual AT A76XX para `A110B06A7670M7`.
3. Decisión de reintento de la sección 6.
4. SMS en texto o PDU, antes de F4 (ADR-003).
