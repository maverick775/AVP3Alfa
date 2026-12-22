# ADR-003 — Motor AT propio en el coprocesador

- Fecha: 2026-12-22. Estado: **PROPUESTO**. El propietario eligió construir el motor primero en AVP3Alfa [Confirmado, 2026-12-22]; los detalles de diseño siguen siendo propuesta.
- Alcance de este documento: fases F0 (casos de referencia) y F1 (motor). No trae código del LTS.

## Contexto

En el LTS (`AVP-2SIM` @ `9a801248`, `AVPxGPRS_SIM900` @ `d5d9e4cf`), el acceso al módem está repartido entre la librería, `AtDriver` y `SIMBus`.

| Problema | Evidencia |
|---|---|
| Varias consultas de la librería esperan 3000 ms de silencio después de la respuesta completa | [Medido en PC] con la librería real y un módem simulado; sin confirmar en banco |
| `isCallActive` busca `OK` en cualquier parte: el alias `TOKIO` deja la llamada sin origen registrado | [Medido en PC] |
| `AtDriver` descarta los avisos ajenos que llegan durante un comando | [Verificado en código] `AtDriver.cpp` |
| Un envío se da por bueno con `OK`, sin exigir `+CMGS:` | [Verificado en código] `sendSMSFast` |

La portadora HAISEN no expone RI. Si se pierde un `RING`, no hay otra señal de la llamada.

## Decisión propuesta

`firmware/copro/core/avp3_at.{h,c}`: C99, sobre `avp3_hal_t`, sin memoria dinámica. Es el único código que lee o escribe `AVP3_UART_MODEM`. La política (estados, recuperación, colas, saldo) irá encima, en `ModemService`.

1. `avp3_at_poll()` procesa como mucho 64 bytes y regresa.
2. Un comando termina solo con una línea final completa o por timeout. `AVP3_AT_TIMEOUT` significa resultado desconocido: un SMS pudo haber salido.
3. El comando se transmite cuando la recepción está vacía. Así un `OK` atrasado no completa el comando siguiente.
4. Las líneas ajenas se entregan como avisos.
5. El texto de un SMS se lee por la longitud que da `AT+CSDH=1`. Si la cabecera no se entiende o la longitud no cuadra, el comando termina en `AVP3_AT_PROTO`.
6. Tras un timeout o una incoherencia hay **cuarentena**: se descarta todo hasta tener 500 ms de silencio.
7. Los comandos con caracteres de control se rechazan. En el cuerpo, Ctrl-Z y ESC se sustituyen por `?`.

No se usa TinyGSM (ADR-002) ni se copió código de otras librerías.

## Consecuencias y límites conocidos

- **`avp3_at_poll()` debe llamarse seguido.** A 115200 baudios llegan unos 11.5 bytes por ms [Calculado], así que 64 bytes cubren unos 5 ms. El tamaño del buffer de recepción de cada port está [Pendiente].
- **La cuarentena puede descartar un `RING` auténtico.** Se prefiere eso a aceptar una llamada falsa. `ModemService` debe comprobar `AT+CLCC` y releer los SMS pendientes después de cada `TIMEOUT` o `PROTO`.
- **Riesgo residual en modo texto.** Si se corrompe justo el número de longitud y el valor nuevo cae antes de un salto de línea del texto, parte del SMS se leería como líneas. Por eso `+CLIP` nunca autoriza: solo inicia la verificación con `AT+CLCC` y el directorio E.164. El modo PDU elimina este caso porque el texto llega en hexadecimal; conviene decidirlo antes de F4.
- **El motor no decide `SMS_SUBMITTED`.** `AVP3_AT_OK` con `matched == 0` tras `AT+CMGS` no lo demuestra: hace falta la línea `+CMGS: <mr>`.
- **Requiere `ATE0`.** Con eco, el texto de un SMS saliente se leería como respuesta. `ModemService` debe verificarlo.

## Casos de referencia (F0)

`tests/host/at_dialogs.h`. Son **sintéticos**: el LTS no guarda trazas serie en crudo. Cada caso indica de dónde sale su formato, y los que son hipótesis van marcados. Deben sustituirse por capturas de SIM800L y de A7670G cuando haya banco autorizado.

## Pruebas

`tests/host/test_at.c`, contra un módem falso con reloj virtual a 4800 baudios.

| ID | Qué comprueba | Cobertura |
|---|---|---|
| P-01 | Termina a menos de 100 ms del último byte | Completa en host |
| P-02 | Avisos en medio de otra respuesta | Completa en host |
| P-03 | Respuesta cortada en cualquier byte | Completa en host |
| P-04 | SMS que imita `OK`, `RING` y `+CLIP`: íntegro, cortado o con un byte perdido | Completa en host, salvo pérdida dentro de la longitud |
| P-05 | Alias `TOKIO` íntegro | Parcial: el rechazo de desconocidos es de `Directory` |
| P-06 | Líneas largas, bytes nulos y basura aleatoria | Completa en host |
| P-08, P-09 | `+CMGS` a los 15 s; error 38 antes y después del prompt | Parcial: la política de reintento y saldo es F6 |

## Plan

F2 portar la política de `SIM800Manager` · F3 consultas y `AT+CFUN?` · F4 recepción de SMS · F5 llamadas · F6 envío · F7 perfil A7670G.

## Pendientes

1. Manual AT de la serie A76XX para el firmware `A110B06A7670M7`: formato de `AT+CSDH=1`, longitud con UCS2, tiempos máximos.
2. Texto o PDU para los SMS, antes de F4.
3. Capturas reales. Requiere autorización de banco.
4. Aprobar en `docs/referencia/herencia.md` la fila de `SIM800Manager` antes de F2.
