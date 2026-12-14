# AVP3Alfa v0.2 — 3. Especificación del bridge MEGA–Pico (protocolo v0.2)

- Fecha: 2026-11-17. Estado: propuesta de diseño. No implementada, no simulada, no medida. Todos los tiempos, tamaños de cola y consumos de memoria son **calculados o por medir**, y se marcan así.
- Sustituye al resumen §4.D de la Entrega 1. Cambios respecto a v0: identificadores separados por función, estados de confirmación explícitos (`SMS_SUBMITTED` en lugar de `DELIVERED`), reglas de wraparound, reinicio unilateral y deduplicación.
- Contexto: documento 2 (contrato). El bridge es un enlace cableado interno punto a punto. No lleva autenticación criptográfica en v0.2; el CRC detecta errores accidentales y **no autentica**. Quien tiene acceso físico al cable ya tiene acceso al MEGA.

## 3.1 Decisión de formato: binario frente a JSON acotado

| Criterio | Binario con framing | JSON acotado por línea |
|---|---|---|
| Memoria en MEGA | Buffer de una trama (≤ 60 B) y parser de estados | Buffer de línea mayor, tokenizador, conversión de números; librerías JSON añaden Flash y SRAM |
| Resincronización | Delimitador único que no aparece en los datos (COBS) | Fin de línea; un byte dañado puede dejar un JSON sintácticamente válido y semánticamente distinto |
| Campos | Ancho fijo, rango verificable byte a byte | Tipos implícitos, valores ausentes |
| Diagnóstico | Necesita decodificador; el Pico puede volcar las tramas en texto en su registro | Legible directamente |
| Evolución | Versión + bits de capacidades + longitud por mensaje | Campos opcionales |

**Propuesta:** binario. JSON queda para el lado nube del Pico (gate S). Decisión DB-3.

## 3.2 Capa física (pendiente, no se fija aquí)

- MEGA: `Serial1` o `Serial2`; ambos libres en la referencia. `Serial3` no, porque el pin 15 lo usa el transmisor de repetidores. Con el MEGA instalado **[PROP]**, hay que confirmar en el censo que los pines 16–19 están físicamente accesibles en las placas de campo.
- Niveles 5 V ↔ 3.3 V con adaptación unidireccional en cada sentido (Entrega 1, IF-01).
- 8N1. Sin control de flujo por hardware en v0.2; el protocolo limita lo que hay en vuelo (§3.8).
- Baudrate: sin fijar. Tiempo de una trama máxima de 60 bytes (calculado, 10 bits por byte): 15.6 ms a 38 400 bps; 5.2 ms a 115 200 bps. Error de baudrate del ATmega2560 a 16 MHz con U2X (calculado): 38 400 → +0.16 %; 115 200 → +2.1 %. Se elige tras medir el efecto de las interrupciones UART sobre la recepción RF.

## 3.3 Trama

Antes de codificar, todos los campos multibyte en **little-endian**:

| Offset | Campo | Tipo | Descripción |
|---|---|---|---|
| 0 | `ver` | u8 | Versión mayor del protocolo. v0.2 usa `0x00` (desarrollo). Trama con `ver` desconocida: se descarta y se cuenta |
| 1 | `type` | u8 | Tipo de mensaje (§3.6). Los códigos se definen en esta especificación; no son enums de ningún firmware |
| 2 | `flags` | u8 | bit0 `REL`: requiere ACK de enlace. bit1 `RETX`: retransmisión. bits 2–7 reservados, deben ser 0; si no lo son, se descarta |
| 3 | `link_seq` | u8 | Secuencia de enlace del emisor (§3.5) |
| 4 | `link_ack` | u8 | Último `link_seq` del otro lado aceptado en esta sesión |
| 5 | `sess` | u16 | Sesión del emisor (§3.5) |
| 7 | `len` | u8 | Longitud del payload, 0–48 |
| 8 | `payload` | `len` bytes | Según `type` |
| 8+len | `crc` | u16 | CRC-16/CCITT-FALSE (polinomio 0x1021, inicial 0xFFFF, sin reflexión) sobre los bytes 0 a 7+len |

- Codificación en línea: COBS sobre la trama completa y un byte `0x00` final como delimitador. Máximo en línea: 58 + 1 (COBS) + 1 (delimitador) = **60 bytes**.
- Resincronización: tras cualquier error (longitud excedida, COBS inválido, CRC incorrecto) el receptor descarta hasta el siguiente `0x00`. No hay estado que dependa de bytes anteriores al delimitador.
- Una trama con `len` mayor que 48 o distinta de la longitud esperada para su `type` se descarta y se responde `NACK(BAD_LENGTH)` si el CRC era válido.

## 3.4 Qué confirma cada cosa

Cuatro niveles distintos. Ninguno implica al siguiente.

| Nivel | Señal | Significa | No significa |
|---|---|---|---|
| 1. Recepción | `ACK` de enlace (o `link_ack` en cualquier trama) | La trama llegó íntegra y con formato válido | Que se haya aceptado, guardado o ejecutado |
| 2. Aceptación | `RSP(status=ACCEPTED)` o `EVT_ACCEPTED` | El contenido se validó y el receptor asumió la responsabilidad (lo tiene en cola) | Que sobreviva a un reinicio |
| 3. Persistencia | `RSP(status=PERSISTED)` | Escrito en memoria no volátil, releído y verificado | Que esté activo o ejecutado |
| 4. Ejecución | `RSP(status=EXECUTED, result)` | El MEGA aplicó la acción; `result` dice qué ocurrió realmente (aplicada, escalada, refrescada, rechazada por cooldown) | Nada sobre notificaciones |

Entrega externa (solo en el Pico; se informa al MEGA únicamente como dato de diagnóstico):

| Estado | Evidencia | Significa |
|---|---|---|
| `NOTIF_QUEUED` | Entrada en la cola de salida | El Pico tiene el aviso pendiente |
| `SMS_SUBMITTED` | `+CMGS: <mr>` del módem | La red aceptó el mensaje para su envío. **No** indica que llegó al teléfono |
| `SMS_FAILED` | `+CMS ERROR` o timeout de envío | No se entregó a la red; se reintenta según prioridad |
| `SMS_STATUS_REPORTED` | Informe de estado de la red (`+CDS`/`+CDSI`), si se solicita y el operador lo entrega | El centro de mensajes reporta entrega al terminal. Disponibilidad con Telcel y con este firmware: **[PEND]**, prueba C-CL-09 |
| `NOTIF_EXPIRED` | Caducidad en cola | Se abandonó; queda en el registro |

No existe ningún estado "recibido por la persona". El término `DELIVERED` queda retirado del protocolo.

## 3.5 Identificadores

Cinco identificadores con funciones separadas. No se reutiliza uno para el trabajo de otro.

| ID | Ancho | Quién lo asigna | Alcance | Persistencia | Para qué sirve |
|---|---|---|---|---|---|
| `link_seq` | u8 | Cada emisor | Un sentido, una sesión | RAM | Detectar retransmisiones de una trama en el enlace |
| `txn_id` | u16 | Quien hace la petición | Una sesión del solicitante | RAM | Emparejar petición y respuesta(s) |
| `op_id` (evento u operación) | u32 = `boot` u16 (alto) + `ctr` u16 (bajo) | El origen del hecho: MEGA para eventos, Pico para comandos | Toda la vida del equipo | `boot` en NVM; `ctr` en RAM | Identidad estable de un hecho para deduplicar a través de reintentos y reinicios |
| `sess` | u16 | Cada lado | Un arranque de ese lado | NVM (contador de arranques) | Detectar reinicio unilateral y anular estado de la sesión anterior |
| `gen` | u32 | Pico | Configuración RF y de política del MEGA | NVM en ambos lados | Ordenar versiones de configuración; impedir retrocesos |

### `link_seq`

- Ventana de 1 (parar y esperar): el emisor no envía otra trama `REL` hasta recibir el ACK de la anterior.
- Empieza en 0 tras cada handshake. Una retransmisión conserva el mismo `link_seq` y pone `RETX`.
- Receptor: si `link_seq` es igual al último aceptado en esta sesión, es un duplicado: se vuelve a confirmar y **no** se procesa. Si es el siguiente (módulo 256), se acepta. Cualquier otro valor: `NACK(SEQ)` y se cuenta.
- Wraparound: con ventana 1 solo se compara con el último aceptado, así que el paso de 255 a 0 no es ambiguo.

### `txn_id`

- Empieza en 1 en cada sesión del solicitante; 0 está reservado ("sin transacción"). Al llegar a 0xFFFF pasa a 1.
- Como mucho 2 transacciones abiertas por lado (una de control, una de configuración), así que el wraparound no puede chocar con una transacción viva.
- Una respuesta con `txn_id` desconocido o de otra sesión se descarta y se cuenta.

### `op_id`

- `boot` es el contador de arranques del origen, guardado en NVM e incrementado una vez por arranque antes de emitir nada. `ctr` empieza en 1 en cada arranque.
- Si `ctr` llega a 0xFFFF sin reiniciar, el origen incrementa `boot` en NVM, pone `ctr` a 1 y abre sesión nueva (handshake). No hay reutilización.
- Si `boot` llega a 0xFFFF no se desborda: se queda ahí, se activa el indicador `SERVICE_REQUIRED` y el equipo sigue operando localmente. 65 535 arranques a una escritura por arranque queda dentro de la resistencia nominal de la EEPROM del ATmega2560 (100 000 ciclos según su hoja de datos; valor por citar con versión).
- Si la escritura de `boot` falla en el arranque (corte de energía), el origen arranca con `SERVICE_REQUIRED` y no emite `op_id` hasta lograrlo; lo local sigue funcionando.

### `sess`

- `sess` = `boot` del emisor. Va en todas las tramas.
- Cada lado recuerda la `sess` del otro fijada en el último handshake. Una trama con `sess` distinta que no sea `HELLO` se descarta con `NACK(STALE_SESSION)` y dispara un handshake.
- Un `HELLO` recibido en cualquier momento reinicia el estado de enlace, aunque la `sess` coincida. Esto cubre el caso de un contador de arranques que no llegó a guardarse.

### `gen`

- Entero creciente. El MEGA acepta solo `gen` mayor que la activa, o igual con la misma huella (repetición idempotente de un commit ya hecho). Nunca menor.
- No hay wraparound: a partir de 0xFFFFFF00 el Pico rechaza cambios y exige servicio. A un cambio por minuto durante 36 meses se consumen unos 1.6 millones de valores (calculado), lejos del límite.
- Detalle en el documento 4.

## 3.6 Mensajes

Códigos y payloads. Todos los campos son de ancho fijo; los valores de `mode`, `origin`, `role` y `result` se definen aquí y cada firmware los traduce a sus tipos internos.

Enumeraciones del protocolo:
- `mode`: 0 = OFF, 1 = WARNING, 2 = EMERGENCY. Otros valores: rechazo.
- `origin`: 0 = SMS, 1 = CALL, 2 = RF_A, 3 = RF_B, 4 = TIMEOUT (fin por duración), 5 = SERVICE. Otros: rechazo.
- `role`: 1 = ADMIN, 2 = REGULAR, 3 = SUPPORT, 4 = SYSTEM, 0 = no aplica (eventos locales).
- `result`: 0 = APPLIED, 1 = REFRESHED, 2 = SCALED, 3 = REJECTED_COOLDOWN, 4 = REJECTED_STATE, 5 = REJECTED_POLICY.

### Enlace

| `type` | Nombre | Sentido | `REL` | Payload |
|---|---|---|---|---|
| 0x01 | `HELLO` | ambos | no | `proto_major` u8, `proto_minor` u8, `caps` u16, `fw_ver` u8[3], `reset_cause` u8, `rf_gen` u32, `rf_fp` u32 (huella CRC32 de la configuración activa; 0 en el Pico si no aplica), `boot` u16 |
| 0x02 | `HELLO_ACK` | ambos | no | `proto_minor_agreed` u8, `caps_agreed` u16, `peer_sess` u16, `status` u8 |
| 0x03 | `HEARTBEAT` | ambos | no | MEGA: `uptime_s` u32, `mode` u8, `state_flags` u8, `rf_gen` u32, `evq_used` u8, `evt_lost` u8. Pico: `uptime_s` u32, `modem_state` u8, `svc_flags` u8, `rf_gen_wanted` u32, `lease_s` u16 |
| 0x04 | `ACK` | ambos | no | vacío (la confirmación va en `link_ack`) |
| 0x05 | `NACK` | ambos | no | `code` u8, `bad_seq` u8 |

`lease_s` solo tiene efecto con la política P2 del contrato; con P1 se envía 0 y el MEGA lo ignora.

### Eventos del MEGA

| `type` | Nombre | `REL` | Payload |
|---|---|---|---|
| 0x10 | `EVT_ALARM_STATE` | sí | `op_id` u32, `mode` u8, `prev_mode` u8, `origin` u8, `result` u8, `control_id` u16 (0xFFFF si no aplica), `rf_gen` u32, `cause_op` u32 (el `op_id` del comando que lo causó, 0 si es local) |
| 0x11 | `EVT_SUPPLY` | sí | `op_id` u32, `on_battery` u8 |
| 0x12 | `EVT_BOOT` | sí | `op_id` u32, `reset_cause` u8, `evt_lost_prev` u8 |
| 0x13 | `EVT_FAULT` | sí | `op_id` u32, `fault_code` u8, `detail` u16 |
| 0x18 | `EVT_ACCEPTED` (Pico → MEGA) | sí | `op_id` u32 |

### Comandos del Pico

| `type` | Nombre | `REL` | Payload |
|---|---|---|---|
| 0x20 | `CMD_ALARM_SET` | sí | `txn_id` u16, `op_id` u32, `mega_sess` u16, `mode` u8, `role` u8, `origin` u8, `age_s` u16 |
| 0x21 | `CMD_LOCAL_MODE` | sí | `txn_id` u16, `op_id` u32, `mega_sess` u16, `what` u8 (1 = prueba de controles activar, 2 = desactivar, 3 = demo, 4 = ping a repetidores), `age_s` u16 |
| 0x22 | `CMD_STATUS_GET` | sí | `txn_id` u16 |
| 0x23 | `CMD_DIAG_GET` | sí | `txn_id` u16, `page` u8 |
| 0x30 | `CFG_BEGIN` | sí | `txn_id` u16, `gen` u32, `base_gen` u32, `schema` u8, `kind` u8 (1 = tabla RF, 2 = política), `count` u16, `total_len` u16, `crc32` u32 |
| 0x31 | `CFG_CHUNK` | sí | `txn_id` u16, `offset` u16, `data` ≤ 40 B |
| 0x32 | `CFG_COMMIT` | sí | `txn_id` u16, `gen` u32, `crc32` u32 |
| 0x33 | `CFG_ABORT` | sí | `txn_id` u16 |
| 0x34 | `CFG_INFO_GET` | sí | `txn_id` u16 |

### Respuestas del MEGA

| `type` | Nombre | `REL` | Payload |
|---|---|---|---|
| 0x40 | `RSP` | sí | `txn_id` u16, `status` u8 (1 = ACCEPTED, 2 = PERSISTED, 3 = EXECUTED, 4 = REJECTED), `code` u8, `data` ≤ 16 B según la petición |

Para `CFG_COMMIT`, `RSP(PERSISTED)` lleva `gen` u32 y `rf_fp` u32 de la configuración **ya activa** tras releerla. Ese es el "ACK persistente" que el contrato exige para dar por efectiva una baja.

## 3.7 Códigos de error

| `code` | Nombre | Uso |
|---|---|---|
| 0x01 | `BAD_LENGTH` | Longitud no corresponde al tipo |
| 0x02 | `BAD_VERSION` | `ver` o `schema` no soportados |
| 0x03 | `SEQ` | `link_seq` inesperado |
| 0x04 | `STALE_SESSION` | `sess` o `mega_sess` no vigente |
| 0x05 | `BAD_FIELD` | Valor fuera de rango o bits reservados distintos de 0 |
| 0x06 | `BUSY` | Hay otra transacción del mismo tipo abierta; reintentar después |
| 0x07 | `STALE_CMD` | `age_s` excede el máximo |
| 0x08 | `GEN_NOT_NEWER` | Generación menor o igual con huella distinta |
| 0x09 | `CFG_INTEGRITY` | CRC32 o tamaño de la imagen recibida no coincide |
| 0x0A | `STORAGE` | Fallo de escritura o verificación en EEPROM |
| 0x0B | `UNSUPPORTED` | Tipo o capacidad no negociada |
| 0x0C | `NOT_READY` | Sin handshake completo |

## 3.8 Fiabilidad, prioridades y backpressure

- **Reintentos de enlace:** una trama `REL` sin confirmar se retransmite tras `T_ack` con espera creciente, máximo `N_retx` veces; después el enlace se declara caído y se vuelve al handshake. Las peticiones pendientes no se pierden por eso: se rigen por §3.9.
- **`T_ack` no puede fijarse todavía.** El MEGA tiene tramos bloqueantes heredados durante los que no atiende el protocolo, aunque el UART por interrupción sí acumula bytes. El peor conocido es la transmisión a repetidores: 5 envíos con 250 ms de pausa más la duración de cada envío (`repeater()` en la referencia). Con los parámetros por defecto de `RCSwitch` estimo del orden de segundos (calculado, no medido). `T_ack` debe ser mayor que el peor tramo medido, o ese tramo debe hacerse cooperativo. Medición: prueba B-02.
- **Backpressure:** ventana 1 más heartbeats sin `REL`. En vuelo hacia el MEGA hay como mucho una trama `REL` (≤ 60 B) y un heartbeat (24 B en línea con el payload actual, calculado). El buffer de recepción estándar del core AVR es de 64 B: si el MEGA está bloqueado, puede desbordarse y perder una trama, que se recupera por retransmisión. Regla para el Pico: no enviar heartbeat mientras espera un ACK.
- **Prioridades de emisión en el MEGA:** 1) `EVT_ALARM_STATE`, 2) `RSP` de comandos de alarma, 3) `EVT_SUPPLY` y `EVT_FAULT`, 4) respuestas de configuración, 5) diagnóstico. Una transferencia de configuración cede el turno entre fragmentos a cualquier mensaje de prioridad 1–3.
- **Prioridades en el Pico:** `CMD_ALARM_SET` por delante de todo; una transferencia `CFG_*` se suspende si entra un comando de alarma.
- **Colas:** acotadas en ambos lados. Al llenarse la cola de eventos del MEGA se descarta el más antiguo de menor prioridad y se incrementa `evt_lost`; un `EVT_ALARM_STATE` nunca se descarta para hacer sitio a un evento de menor prioridad.

## 3.9 Deduplicación y frescura de comandos

Objetivo: un reintento no puede activar dos veces, y un comando viejo no puede ejecutarse después de un reinicio.

1. El MEGA guarda en RAM los últimos `K` `op_id` de comandos ejecutados con su `result` (propuesta K = 4; 20 B, calculado).
2. Llega `CMD_ALARM_SET`:
   - `mega_sess` distinta de la sesión actual del MEGA → `REJECTED(STALE_SESSION)`. No se ejecuta.
   - `age_s` mayor que `T_cmd_max` → `REJECTED(STALE_CMD)`.
   - `op_id` presente en la ventana → se devuelve el `result` guardado, **sin ejecutar de nuevo**.
   - En otro caso se ejecuta, se guarda y se responde `EXECUTED` con el `result` real.
3. El Pico conserva cada comando hasta recibir `EXECUTED` o `REJECTED`. Si el enlace cae, lo reenvía con el **mismo `op_id`** al recuperarse, siempre que la sesión del MEGA no haya cambiado.
4. Si la sesión del MEGA cambió (reinicio del MEGA), la ventana de deduplicación se perdió. El Pico **no** reenvía automáticamente. Dos opciones, a decidir (DB-4):
   - (a) no reemitir nunca: se informa al solicitante "no se pudo confirmar la acción";
   - (b) reemitir una sola vez como comando nuevo si `age_s` ≤ `T_fresh`. El riesgo es volver a activar una sirena que el reinicio apagó; el beneficio es no perder una petición de emergencia hecha segundos antes.
5. `mode = OFF` es idempotente y `CMD_STATUS_GET` no tiene efectos, pero pasan por las mismas reglas.
6. Los eventos del MEGA se deduplican en el Pico por `op_id`; como `boot` forma parte del identificador, sobreviven al reinicio de cualquiera de los dos. El Pico guarda el mayor `op_id` aceptado por `boot` del MEGA.

`T_cmd_max` y `T_fresh` quedan sin valor hasta medir latencias reales del bridge y del módem.

## 3.10 Handshake, versiones y reinicio unilateral

1. Tras arrancar, o tras declarar caído el enlace, cada lado envía `HELLO` periódicamente hasta recibir `HELLO_ACK`.
2. Compatibilidad: `proto_major` debe coincidir. Se usa el menor `proto_minor` y la intersección de `caps`. Si `proto_major` difiere: `HELLO_ACK(status = BAD_VERSION)`, el enlace queda en estado incompatible, el MEGA opera en D2 y el Pico lo reporta. No se intenta interpretar tramas de otra versión mayor.
3. Con el handshake completo: `link_seq` a 0 en ambos sentidos, transacciones abiertas de la sesión anterior anuladas, transferencias `CFG_*` a medias descartadas (el banco inactivo se invalida).
4. Reinicio del Pico visto por el MEGA: llega `HELLO` con `sess` nueva. El MEGA responde, reenvía los eventos no aceptados y espera que el Pico compare `rf_gen` y `rf_fp`.
5. Reinicio del MEGA visto por el Pico: llega `HELLO` con `sess` nueva y `reset_cause`. El Pico anula los comandos abiertos (§3.9), compara generación y huella, republica si hace falta y trata el reinicio como evento notificable.
6. Reinicio simultáneo: ambos envían `HELLO`; no hay maestro. El handshake converge porque cada `HELLO` se responde de forma independiente.
7. Heartbeat cada `T_hb` en ambos sentidos. Sin heartbeat válido durante `T_link_lost`: enlace caído y estado D2 o D3 del contrato. El heartbeat informa progreso real (`uptime_s`, ocupación de colas), no es un simple pulso.

## 3.11 Qué queda fuera de v0.2

- Autenticación o cifrado del bridge.
- Transporte de texto libre: el MEGA no recibe ni envía cadenas de usuario.
- Actualización de firmware del MEGA a través del bridge.
- Reset cruzado por protocolo.

## 3.12 Presupuesto de memoria en el MEGA (calculado; medir antes de aceptar)

| Elemento | Bytes estimados |
|---|---|
| Objeto `HardwareSerial` con buffers RX y TX de 64 B (core `arduino:avr` 1.8.8; tamaño por confirmar con `avr-size`) | ~157 |
| Buffer de trama decodificada (58 B) | 58 |
| Cola de eventos (4 × 18 B, tamaño del payload de `EVT_ALARM_STATE`) | 72 |
| Ventana de deduplicación (4 × 5 B) | 20 |
| Estado de enlace, sesión y transacciones | ~20 |
| **Total** | **~330** |

Un driver USART propio con buffers más pequeños puede bajar el primer renglón. La comparación con el límite de SRAM debe hacerse contra un build del MEGA sin el software celular (DB-8).
