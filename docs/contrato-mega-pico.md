# AVP3Alfa v0.2 — 2. Contrato de responsabilidades y operación degradada MEGA–Pico

- Fecha: 2026-11-17. Estado: propuesta de diseño para aprobación. Nada de esto está implementado ni probado.
- Base **[PROP]**: MEGA instalado reutilizado para entradas, salidas y RF; Pico 2 como coprocesador; opción A (Pico único propietario del puerto AT del módem); llamadas sin audio; prioridad al funcionamiento local estable.
- Referencias de comportamiento: documento 1 (matriz funcional), IDs entre paréntesis.

## 2.1 Principios del contrato

1. **El MEGA decide el estado de la alarma.** Es el único que conmuta sirena y salidas, el único que aplica admisión, duración y cooldown de rearme. El Pico solicita; no ordena salidas directamente.
2. **El Pico decide quién es quién.** Es el único que identifica números, resuelve roles y autoriza acciones remotas. El MEGA nunca ve un número telefónico.
3. **El MEGA decide qué control RF es válido** con su propia copia persistente de la tabla RF. El Pico es el editor de esa tabla; el MEGA es su ejecutor.
4. **Ninguna duda concede permisos.** Timeout, CRC incorrecto, sesión desconocida, generación desconocida o campo fuera de rango terminan en rechazo.
5. **Lo local no espera.** El MEGA actúa sobre sirena y salidas antes de informar al Pico y sin esperar su respuesta (NOT-06).
6. **Un ACK del Pico significa "trama recibida y válida"**, no "aviso enviado" ni "aviso recibido por una persona". Los estados de notificación son informativos para el MEGA y no cambian el estado de la alarma.

## 2.2 Matriz de responsabilidades

D = decide, E = ejecuta, I = informado, — = no participa.

| Función | MEGA | Pico | Módem | Nota |
|---|---|---|---|---|
| Recepción y validación de códigos RF (RF-01..04) | D, E | I | — | Tabla RF persistente en MEGA (documento 4) |
| Transmisión a repetidores (RF-08) | D, E | I | — | |
| Sirena, salidas, beeps (SIR-01, SIR-05) | D, E | I | — | |
| Duración de alarma y cooldown de rearme (SIR-02..04) | D, E | I | — | El Pico envía rol y origen; el MEGA aplica la lista blanca de bypass |
| Detección de suministro (NOT-04) | E | I | — | El Pico notifica |
| Modo prueba de controles, demo, ping (SMS-13, 16, 17) | E | D (autoriza y solicita) | — | El MEGA puede rechazar por estado |
| Inicialización, encendido, reset y corte de alimentación del módem | — | D, E | E | PWRKEY, RESET y load switch solo desde el Pico |
| Parser AT, URC, SMS entrantes, llamadas entrantes | — | D, E | E | Único cliente AT |
| Identificación E.164 y autorización por rol (ROL-01..05) | — | D, E | — | |
| Directorio de contactos (200 totales **[PROP]**) | — | D, E | — | NVM del Pico |
| Edición de la tabla RF (altas, bajas, etiquetas) | E (persistir y confirmar) | D | — | Transacción con generación y ACK persistente |
| Cola de SMS salientes y prioridades (NOT-01) | — | D, E | E | |
| Textos de usuario y sufijo `[N/50]` (NOT-03) | — | D, E | — | El MEGA no almacena textos de SMS |
| Aviso a alarmas vinculadas (NOT-05) | I | D, E | E | Disparado por evento del MEGA |
| Recuperación del módem (SUP-02) | — | D, E | E | Escalonada, con límites |
| Diagnóstico y registro | E (contadores propios) | D, E | — | El Pico consulta contadores del MEGA |
| Datos y nube (gate S) | — | D, E | E | Fuera de la primera entrega |
| Fecha y hora | — | D | fuente | El MEGA solo usa tiempo monotónico propio |

## 2.3 Qué persiste cada lado

| Dato | Dónde | Motivo |
|---|---|---|
| Tabla RF activa (códigos A/B, tipo, identificador de control) y su generación | EEPROM del MEGA | El RF debe funcionar sin Pico |
| Política de alarma (duración, perfil de sirena, `regularCanEmergency`, `controlAbEmergency`) | EEPROM del MEGA | Hoy son constantes de compilación por cliente; deben sobrevivir sin Pico |
| Contador de arranques del MEGA | EEPROM del MEGA | Identidad de sesión y de eventos |
| Estado de la alarma en curso | RAM del MEGA | Comportamiento actual: un reinicio del MEGA termina la alarma. Si quieres otra cosa es un cambio visible que debe aprobarse |
| Directorio de contactos, etiquetas RF, copia maestra de la tabla RF, generación deseada | NVM del Pico | Autoridad de configuración |
| Bajas RF pendientes de confirmación del MEGA | NVM del Pico | No deben perderse en un reinicio del Pico |
| Eventos del MEGA aún no notificados | RAM del MEGA (cola corta) y, tras recibirlos, NVM o RAM del Pico según prioridad | Ver 2.5 |

## 2.4 Estados de operación

| Estado | Condición | RF y sirena | SMS y llamadas | Indicación |
|---|---|---|---|---|
| **N — Normal** | Bridge con sesión establecida, generaciones iguales, módem registrado | Sí | Sí | Ninguna |
| **D1 — Módem no disponible** | Bridge bien; módem sin registro, sin SIM, sin saldo o en recuperación | Sí | No. Los avisos se encolan con límite y caducidad | Pico informa al MEGA; indicación local por definir (DB-5) |
| **D2 — Pico o bridge no disponible** | Sin heartbeat válido durante `T_link_lost` | Sí, con la tabla RF persistida (ver 2.6) | No | El MEGA lo indica localmente (DB-5) |
| **D3 — MEGA no disponible** | El Pico no recibe heartbeat del MEGA | Desconocido para el Pico | El Pico puede avisar a admins "equipo sin respuesta" **una vez por episodio**; rechaza comandos de alarma con respuesta explícita | SMS a admins |
| **D4 — Configuración divergente** | Bridge bien, la generación persistida en MEGA no es la deseada por el Pico | Sí, con la generación persistida | Sí | El Pico reintenta la publicación; si hay una baja pendiente, avisa a admins |
| **D5 — Directorio del Pico inválido** | El Pico arranca sin directorio verificable | Sí | Entrantes: se rechaza todo. Salientes: solo si existe una lista de admins válida; si no, ninguno | Indicación local |
| **M — Mantenimiento** | Actualización o carga de configuración por servicio | Por definir en el plan de actualización | Por definir | Local |

Reglas de transición:

- El MEGA entra en D2 por tiempo, nunca por una sola trama perdida. `T_link_lost` se fija con medición (EXP de bridge); propuesta inicial de trabajo: 3 periodos de heartbeat.
- Salir de D2 exige un handshake completo con sesión nueva o confirmada y comparación de generaciones. No se ejecuta ningún comando recibido antes del handshake.
- El Pico **no** reinicia al MEGA por falta de heartbeat en la primera entrega. La línea de reset cruzado queda como recurso de servicio hasta que el análisis de cascadas (riesgo RK-11 de la Entrega 1) lo justifique. Mismo criterio en sentido contrario.
- El módem se recupera por niveles, cada uno con un máximo de intentos y espera creciente: comando AT de reinicio funcional → pulso PWRKEY → RESET → corte de alimentación. Un nivel no se repite más de N veces por hora; al agotarse, el Pico queda en D1 estable y reintenta con periodo largo. Los valores se fijan en banco.

## 2.5 Flujo de un evento local (ejemplo: control RF válido, botón A)

1. MEGA valida el código contra su tabla, aplica admisión y conmuta la sirena. Asigna `event_id`.
2. MEGA encola `EVT_ALARM_STATE` (modo, origen RF_A, `control_id`, resultado de admisión, generación RF usada).
3. Pico responde `ACK` de recepción. Cuando ha guardado el evento en su cola persistente o lo ha entregado a la cola de salida, responde `EVT_ACCEPTED`. Solo entonces el MEGA lo retira de su cola.
4. Pico compone los avisos (pone la etiqueta), los envía y registra por cada destinatario el estado `SMS_SUBMITTED` cuando el módem devuelve `+CMGS`.
5. Si el Pico no está, el evento queda en la cola del MEGA. La cola es corta y en RAM: **si se llena o el MEGA se reinicia, los eventos más antiguos de menor prioridad se pierden**. El contador de eventos perdidos se conserva y se reporta al reconectar.

Tamaño de la cola de eventos del MEGA: pendiente de medición de SRAM. Propuesta de trabajo: 4 eventos de 18 bytes (72 B, calculado).

## 2.6 Bajas de controles RF durante aislamiento: dos políticas

El objetivo de 10 minutos para que una baja sea efectiva **solo puede garantizarse mientras el bridge funciona**. Si el Pico acepta una baja y no logra entregarla al MEGA (D2 o D4), hay dos comportamientos posibles y son incompatibles entre sí. No selecciono ninguno; la decisión es DB-1.

### Política P1 — Continuidad con baja pendiente

- El MEGA sigue validando RF con la última tabla que persistió, sin límite de tiempo.
- Una baja es **efectiva** solo cuando el MEGA devuelve el ACK persistente (tabla escrita, verificada y activada). Hasta entonces su estado es `BAJA_PENDIENTE` y el Pico lo dice así al administrador: "Baja registrada, pendiente de aplicar en la alarma".
- El Pico guarda la baja pendiente en NVM y la reintenta indefinidamente con espera creciente. Avisa a los admins si sigue pendiente pasados 10 minutos, y de nuevo cuando se aplica.
- Durante el aislamiento, un control dado de baja **sigue activando la alarma**.

| A favor | En contra |
|---|---|
| La alarma local nunca deja de responder a los controles vigentes por una avería del Pico o del cable | El plazo de 10 min no se cumple en aislamiento; el control revocado funciona hasta que se repare el enlace |
| Coincide con la prioridad declarada de funcionamiento local estable | Requiere que el administrador entienda "pendiente" y que exista un procedimiento de servicio para forzar la baja en sitio |
| Comportamiento idéntico al actual cuando falla la parte celular | El riesgo es una activación indebida (sirena), no un apagado: ningún control RF apaga la alarma (RF-03) |

### Política P2 — Permisos con vigencia renovable

- La tabla RF del MEGA solo es válida mientras tenga una **vigencia** concedida por el Pico. El Pico la renueva en cada heartbeat correcto con generación coincidente. Vigencia propuesta para cumplir el objetivo: ≤ 10 minutos.
- Si la vigencia expira (Pico caído, bridge roto, generación divergente), el MEGA **deja de aceptar controles RF**. Tras un reinicio del MEGA no hay vigencia hasta el primer handshake.
- Una baja es efectiva, como máximo, al expirar la vigencia en curso, aunque nunca llegue al MEGA.

| A favor | En contra |
|---|---|
| El plazo de baja se cumple siempre, incluso en aislamiento | **Pérdida de disponibilidad:** una avería del Pico, del bridge o un corte que deje al MEGA arrancado sin Pico desactiva todos los controles a los 10 min o menos. Los vecinos pierden el botón de pánico por una falla que no es del MEGA |
| No depende de que el administrador interprete "pendiente" | Convierte al Pico y al bridge en punto único de fallo de la función principal; contradice el principio 5 y la prioridad de funcionamiento local |
| | Exige indicación local inequívoca de "controles deshabilitados" y un procedimiento de emergencia |

Variantes que **no** propongo como solución porque introducen conceptos que no existen hoy: clases de controles con distinta vigencia, o vigencias distintas por control. Si alguna te interesa, debe entrar como requisito tuyo.

Condiciones comunes a ambas políticas:

- La baja de un **contacto** (SMS y llamadas) es efectiva de inmediato en el Pico, porque el Pico es quien autoriza. El problema de aislamiento solo afecta a controles RF.
- El Pico nunca confirma "control eliminado" sin ACK persistente del MEGA.
- Restaurar un respaldo no puede reactivar un control dado de baja: la generación solo crece (documento 4).

## 2.7 Reinicios

| Suceso | Comportamiento propuesto |
|---|---|
| Reinicio del Pico | MEGA pasa a D2 al vencer `T_link_lost`; conserva alarma en curso y RF. Al volver, handshake con sesión nueva del Pico; MEGA reenvía eventos no aceptados (mismo `event_id`); Pico compara generaciones y republica si hace falta. Comandos del Pico de la sesión anterior quedan anulados |
| Reinicio del MEGA | La alarma en curso termina (comportamiento actual). MEGA arranca con tabla RF y política persistidas; en P2 sin vigencia. El Pico detecta sesión nueva del MEGA, **no** reenvía comandos de alarma anteriores (regla de frescura, documento 3 §3.9) y avisa a admins del reinicio según la causa reportada |
| Reinicio del módem | Solo afecta al Pico. Estado D1 hasta volver a registrar |
| Corte total y retorno | Orden de arranque no garantizado: cada lado debe tolerar que el otro no esté. El MEGA no espera al Pico para habilitar RF (P1) |

## 2.8 Qué significa "fallback a SMS"

Con la opción A, el único sentido válido es: *si el servicio de datos no está disponible, el Pico envía por SMS, con el mismo módem, los avisos que habría publicado por datos*. Comparten Pico, módem, SIM, operador, antena y alimentación. No es redundancia.

Con Telcel para lo clásico y Emnify para datos **[PROP]**, la relación entre ambos servicios depende de una decisión todavía abierta (un módem con una SIM, un módem con conmutación de SIM, o dos módems). La concurrencia Telcel + Emnify se mantiene **[PEND]** y no se asume en este contrato (documento 5, bloque C-DUAL).

## 2.9 Presupuesto del MEGA (calculado, sin medir)

Punto de partida verificado: SRAM estática 6116 B con todo el software celular dentro del MEGA (`v2.7.5_LTS_release_readiness.md` @ referencia). La opción A retira `GPRS`, `SIM800Manager`, `ContactManager`, `SMSHandler` y sus buffers. No conozco su peso exacto: debe medirse compilando un esqueleto (experimento EXP-05 de la Entrega 1, requiere tu autorización para crear el repositorio de trabajo).

Altas estimadas por el bridge (documento 3 §3.12): del orden de 330 B si se usa `HardwareSerial` estándar del core. Supera el delta de 100 B si se mide contra el binario actual; la comparación correcta es contra el esqueleto sin módem. Propongo que la regla de SRAM de AVP3Alfa para el MEGA sea: `min_ever` ≥ 600 B medido con StackPaint en la peor ruta (RF + evento + trama entrante), y SRAM estática no superior a la de referencia. Queda como DB-8.
