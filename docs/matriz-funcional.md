# AVP3Alfa v0.2 — 1. Matriz funcional del clásico

- Fecha: 2026-11-17. Estado: borrador para aprobación del propietario.
- Referencia de comportamiento **[PROP]**: `maverick775/AVP-2SIM` `lts/integration` @ `9a801248c583de0d9d39952fab356ac4e8277643`, con gitlink `src/lib/AVPxGPRS_SIM900` @ `d5d9e4cfaf142175cd879a54cdc1f12a782e5ee0`. Todas las citas de archivo:línea son de ese SHA.
- Etiquetas: **[PROP]** confirmado por el propietario; **[VER]** verificado en código; **[DIS]** propuesta; **[PEND]** pendiente.
- Alcance de la lectura: verifiqué la tabla de permisos, el despacho de alarma, llamadas, RF, políticas de activación, cooldown y límites. **No** audité línea por línea el texto de cada respuesta SMS ni cada rama de error; esas filas dicen "texto por auditar". La columna "Destino AVP3Alfa" es propuesta y depende del contrato (documento 2).

Esta matriz describe lo que hace el código, no lo que dicen los manuales. Donde el comportamiento es una decisión de producto que no debe cambiar por accidente al portar, lo marco como **CONTRATO**.

## 1.1 Roles e identificación

| ID | Comportamiento actual [VER] | Evidencia | Destino AVP3Alfa [DIS] |
|---|---|---|---|
| ROL-01 | Cuatro tipos con efecto: ADMIN, REGULAR, SUPPORT, SYSTEM (valores numéricos 1–4 en la lista blanca de bypass) | `src/AVP_PrivilegedBypass.h` | Roles locales `*`, `#`, `!` y regular **[PROP]**. En el Pico el rol es un campo del registro, no un prefijo de alias |
| ROL-02 | El rol se deriva del **prefijo del alias** en la agenda SIM: `*` admin, `#` soporte, `!` sistema; sin prefijo = regular | `src/AVP-2SIM.h:193-195`, `getUserType()` en `src/AVP-2SIM.cpp:2813` | Se conserva el significado, se retira el mecanismo (alias). La importación desde SIM traduce prefijo → rol una sola vez |
| ROL-03 | Límites: 5 admins, 3 alarmas vinculadas, 2 soporte, 200 usuarios; regulares desde el slot 11; 251 slots SIM | `src/AVP-2SIM.h:76,81,93-96`; `src/CommonTypes.h:275` | 200 contactos totales **[PROP]**. Confirmar si los límites 5/3/2 se conservan (DB-7) |
| ROL-04 | Admins, soporte y alarmas vinculadas se guardan en RAM al arrancar (`initializeUsers`); los regulares se verifican contra la SIM en cada uso con `AT+CPBF` por alias | `src/AVP-2SIM.cpp:2880`; `src/phoneBook/ContactManager.cpp:738-811` | Reimplementar: búsqueda por E.164 completo en tabla del Pico. La ruta CPBF por `<alpha>` no se porta |
| ROL-05 | Si `<alpha>` llega vacío, la verificación de REGULAR devuelve error y **rechaza** | `ContactManager.cpp:740-741` | CONTRATO: cualquier fallo de identificación rechaza. Se mantiene |

## 1.2 Comandos SMS

Palabras clave en `src/smsHandler/AVP-2KW.h` (18 grupos; gana la primera coincidencia en el orden de la tabla). Permisos en `src/smsHandler/SMSHandler.cpp:262-279`. SYSTEM no figura en la tabla: tiene su propia rama (SMS-19).

| ID | Comando (palabras) | Roles permitidos [VER] | Efecto [VER] | Destino AVP3Alfa [DIS] |
|---|---|---|---|---|
| SMS-01 | `alarma`, `emergencia`, `peligro` | ADMIN, REGULAR | Activa alarma. Modo resuelto por política: ADMIN → EMERGENCY; REGULAR → EMERGENCY o WARNING según `regularCanEmergency`. Si se admite: avisa a admins y, en EMERGENCY, a alarmas vinculadas (`onSmsCommandAction`, `src/AVP-2SIM.cpp:215-227`; `src/AVP_ActivationPolicy.h`) | Pico identifica y autoriza; envía `CMD_ALARM_SET` al MEGA; el MEGA aplica admisión/cooldown y responde; Pico notifica |
| SMS-02 | `alerta`, `advertencia`, `cuidado` | ADMIN, REGULAR | Activa WARNING; avisa a admins si se admite (`AVP-2SIM.cpp:228-235`) | Igual que SMS-01 |
| SMS-03 | `apaga`, `apagar`, `desactivar`, `off` | **Solo ADMIN** | `setAlarmMode(OFF)`; avisa a admins (`AVP-2SIM.cpp:236-243`) | Igual. CONTRATO: un regular no apaga |
| SMS-04 | `agrega`, `invita`, `nuevo` | ADMIN, SUPPORT | Alta de contacto (admin o regular); verificación asíncrona de duplicados; escribe en SIM (`CPBW`) (`SMSHandler.cpp` ~1050-1160) | Pico: transacción de directorio con generación. Texto y sintaxis por auditar |
| SMS-05 | `borra`, `elimina`, `remover`, `remueve` | **Solo ADMIN** | Baja de contacto | Pico: baja con generación; debe ser efectiva antes de confirmar |
| SMS-06 | `busca`, `encuentra`, `consulta` | ADMIN, SUPPORT | Búsqueda de contacto; responde rol | Pico |
| SMS-07 | `vincula`, `link`, `avp` | ADMIN, SUPPORT | Alta de alarma vinculada (tipo SYSTEM) con verificación asíncrona | Pico |
| SMS-08 | `actualiza`, `directorio`, `contactos` | ADMIN, SUPPORT | Recarga del directorio desde SIM | Redefinir: en AVP3Alfa la SIM no es autoridad. Propuesta: el comando pasa a "revalidar/reportar generación". Requiere aprobación (cambio visible) |
| SMS-09 | `lista`, `admins`, `activos` | ADMIN, SUPPORT | Lista de administradores (≤ 5 entradas por mensaje, `CommonTypes.h:49`) | Pico |
| SMS-10 | `avps`, `vinculos` | ADMIN, SUPPORT | Lista de alarmas vinculadas | Pico |
| SMS-11 | `soporte` | Solo ADMIN | Lista de números de soporte | Pico |
| SMS-12 | `control` (+ índice) | ADMIN, SUPPORT; solo con alarma OFF | Consulta etiqueta y tipo del control RF por índice (`SMSHandler.cpp` ~812-818; `handleControlQueryReply` `AVP-2SIM.cpp:2354`) | Pico responde desde su tabla (etiquetas viven en el Pico) |
| SMS-13 | `controles`, `rctest` | ADMIN, SUPPORT | Modo prueba de controles: un control válido solo produce un beep, no activa (`enableRCTest`, `AVP2_7.ino` `handleRemote`) | Pico ordena `CMD_RC_TEST` al MEGA. Definir expiración del modo (hoy por auditar) |
| SMS-14 | `estado`, `revisa`, `status` | ADMIN, SUPPORT | Responde: versión, ARMADO o EN ESPERA (cooldown), fuente (TOMACORRIENTE / BATERIA DE RESPALDO), conteos de admins, vinculadas, usuarios, controles (`getAVPStatus`, `AVP-2SIM.cpp:2451-2478`) | Pico compone con datos propios y estado consultado al MEGA. Añadir versiones MEGA/Pico/protocolo y generación |
| SMS-15 | `prueba`, `hola` | ADMIN, REGULAR, SUPPORT | Prueba de sistema; respuesta por auditar | Pico |
| SMS-16 | `demo`, `show`, `muestra` | ADMIN, SUPPORT | Modo demostración (sirena); se ejecuta en el siguiente ciclo (`demoMode`, `AVP-2SIM.cpp:5279`) | `CMD_DEMO` al MEGA |
| SMS-17 | `ping`, `repetidor`, `sonar` | ADMIN, SUPPORT | Transmite código PING a repetidores RF (`repeater`, `AVP2_7.ino`) | `CMD_REPEATER_PING` al MEGA |
| SMS-18 | `rst`, `reset`, `reinicia` | Tabla: ADMIN, SUPPORT; el manejador añade un filtro "solo ADMIN" (`SMSHandler.cpp:1607-1609`) | Reinicio | **Discrepancia interna tabla vs. manejador.** Decidir alcance en AVP3Alfa: ¿reinicia Pico, módem, MEGA o todo? (DB-7) |
| SMS-19 | SMS de un contacto SYSTEM con comando de alerta | SYSTEM | Si no está en EMERGENCY: activa WARNING ("Alerta automática por Alarma Vinculada"); en cooldown rechaza **en silencio**; nunca responde a la alarma vinculada (`SMSHandler.cpp:515-530`) | Pico → `CMD_ALARM_SET(WARNING, role=SYSTEM)`. CONTRATO: sin respuesta al emisor (evita bucles entre alarmas) |
| SMS-20 | `MUTE` existe en el enum (`SMSHandler.h:26`) pero **no tiene palabras clave** | — | Sin efecto alcanzable por SMS | No portar salvo decisión |
| SMS-21 | Comando de directorio mientras hay una operación asíncrona en curso | — | Rechaza con "Operacion de directorio en curso, intente mas tarde" (no responde a SYSTEM) (`SMSHandler.cpp:499-508`) | Pico: una transacción de configuración a la vez; misma respuesta |
| SMS-22 | Remitente no reconocido o contenido inválido | — | Validación previa (`isValidPhoneNumber`, `validateSMSContent`, `AVP-2SIM.cpp:2481-2555`); detalle de respuesta por auditar | CONTRATO: desconocido no obtiene acción. Decidir si se registra el intento |

## 1.3 Llamadas

| ID | Comportamiento actual [VER] | Evidencia | Destino AVP3Alfa [DIS] |
|---|---|---|---|
| CALL-01 | Llamada entrante detectada por pin RING (INT1); el equipo lee el identificador, cuelga y actúa. **No hay audio** en el flujo | `AVP-2SIM.cpp:916`, `3509`, `3620+` | Sin audio **[PROP]**: la interfaz de audio del módem sale del diseño. Pico detecta (`RING`/`+CLIP`/`+CLCC`), cuelga y decide |
| CALL-02 | ADMIN o REGULAR, alarma por debajo de EMERGENCY → activa (EMERGENCY, o WARNING si la política lo degrada); confirma por SMS al llamante; avisa a admins; en EMERGENCY avisa a vinculadas | `_processCallAction`, `AVP-2SIM.cpp:3833-3869` | `CMD_ALARM_SET(origin=CALL)` |
| CALL-03 | ADMIN llama con alarma en EMERGENCY → **apaga**; confirma por SMS | `AVP-2SIM.cpp:3870-3876` | Igual. CONTRATO |
| CALL-04 | ADMIN llama con alarma en WARNING → escala a EMERGENCY (cae en CALL-02) | misma función | Igual |
| CALL-05 | REGULAR llama con alarma en EMERGENCY → sin efecto | misma función | Igual |
| CALL-06 | SYSTEM y SUPPORT nunca operan la alarma por llamada | comentario y condición en `AVP-2SIM.cpp:3836-3838` | Igual. CONTRATO |
| CALL-07 | Llamada rechazada por cooldown → SMS de espera al llamante | `notifyRearmCooldownWait`, `AVP-2SIM.cpp:5623` | Pico envía el aviso con el resultado que devuelve el MEGA |
| CALL-08 | Si no se obtiene el identificador a la primera hay reintento acotado (`CALL-CID-RETRY`); si el bus AT está ocupado más de 2.5 s se abandona la lectura | `AVP-2SIM.cpp:3518-3537`, `3640-3655` | Reimplementar con URC en UART hardware; medir en banco |

## 1.4 RF 433 MHz y repetidores

| ID | Comportamiento actual [VER] | Evidencia | Destino AVP3Alfa [DIS] |
|---|---|---|---|
| RF-01 | Recepción con `RCSwitch` en INT0; solo se aceptan tramas de **24 bits** | `AVP2_7.ino` `RC_LEN 24`, `handleRemote()` | Se mantiene en MEGA |
| RF-02 | Cada control tiene código A y código B. Botón A, si la alarma no está en EMERGENCY: activa EMERGENCY (o WARNING si `AVP_CONTROL_AB_EMERGENCY=0`). Botón B, solo desde OFF: activa WARNING | `handleRemote()` bloques A y B; `AVP_ActivationPolicy.h` | Se mantiene en MEGA; la tabla pasa de PROGMEM a configuración persistente (documento 4) |
| RF-03 | **Ningún control RF apaga la alarma** | `handleRemote()` no tiene rama OFF | CONTRATO. Se mantiene |
| RF-04 | El RF no pasa por el bypass privilegiado: el cooldown lo rechaza con un beep | `AVP_PrivilegedBypass.h`; `handleRemote()` | Se mantiene en MEGA |
| RF-05 | Al activar por RF: aviso prioritario a admins con índice y etiqueta ("EMERGENCIA: control remoto N (etiqueta).") y, en EMERGENCY, aviso a vinculadas | `handleRemote()` | MEGA emite evento con `control_id`; el Pico pone la etiqueta y notifica |
| RF-06 | Catálogo en `controles.h` (PROGMEM), búsqueda lineal, índice `uint8_t` (límite estructural actual 255); registro: A y B `uint32_t`, etiqueta 14 B, tipo (llavero / largo alcance) | `examples/Programacion/AVP2_7/controles.h` | Documento 4. El máximo real de controles sigue **[PEND]** |
| RF-07 | La recepción RF se deshabilita durante `handleRemote()`, durante la transmisión a repetidores y durante transacciones del módem por SoftwareSerial | `handleRemote()`, `repeater()`, `src/SIM800Manager/SIMBus.h:50-53,111` | La tercera ventana desaparece al quitar SoftwareSerial. Las dos primeras se conservan y se miden |
| RF-08 | Repetidores (opción `REPETIDORES`): al cambiar de modo se transmite un código de 32 bits (ON / WARNING / OFF / PING), 5 repeticiones con 250 ms entre ellas, por el pin 15 | `AVP2_7.ino` `repeater()`, `RP_*` | Se mantiene en MEGA. Códigos fijos compartidos entre instalaciones: riesgo de seguridad ya existente, fuera del alcance de la primera entrega salvo decisión |
| RF-09 | CC1101 opcional (`MODULO_AZUL`) a 433.92 MHz | `AVP2_7.ino` ~237 | Se mantiene; censar qué equipos lo llevan |

## 1.5 Sirena, duración y rearme

| ID | Comportamiento actual [VER] | Evidencia | Destino AVP3Alfa [DIS] |
|---|---|---|---|
| SIR-01 | Dos salidas (`alarm` pin 7, `fire` pin 8) manejadas por ISR de Timer1; dos perfiles: 1 = LEGACY, 2 = SINGLE_TONE | `AVP-2SIM.h:308-309`; `AVP-2SIM.cpp:1131-1133`; `perfilesAVP.example.h` | Se mantiene en MEGA sin cambios funcionales |
| SIR-02 | Duración por perfil: SHORT 60 s / 30 s, DEFAULT 180 s / 60 s, LONG 300 s / 180 s (EMERGENCY / WARNING) | `perfilesAVP.example.h` | Pasa a configuración persistente (hoy es compilación por cliente) |
| SIR-03 | Rearme: cooldown escalonado 60 s → 180 s → 300 s; se reinicia tras 600 s de inactividad; tope de episodio 600 s | `src/AVP_RearmCooldown.h` | Se mantiene en MEGA. Banco de 2.7.5 sigue pendiente en el repo: su estado de validación no es "aprobado" |
| SIR-04 | Bypass del cooldown solo para ADMIN por SMS o llamada, y SYSTEM por SMS en WARNING | `src/AVP_PrivilegedBypass.h` | El Pico envía rol y origen; **la decisión de bypass sigue en el MEGA** |
| SIR-05 | Beeps de confirmación, alerta y de control en modo prueba | `AVP-2SIM.cpp:1142-1203` | MEGA |
| SIR-06 | En `setupPins()` las salidas de sirena se ponen en HIGH | `AVP-2SIM.cpp:902-906` | Confirmar polaridad en el hardware instalado y el estado durante reset del MEGA (prueba eléctrica E-07) |

## 1.6 Notificaciones, cola y suministro

| ID | Comportamiento actual [VER] | Evidencia | Destino AVP3Alfa [DIS] |
|---|---|---|---|
| NOT-01 | Cola de salida de 8 mensajes, 3 prioridades, hasta 5 reintentos | `AVP-2SIM.h:90-91,848-850` | Pico: cola acotada con prioridades; tamaños por definir con medición |
| NOT-02 | Aviso de arranque a admins: "Sistema AVP-PRO v… ARMADO y funcionando con …"; se omite con `SIN_AVISOS` | `AVP-2SIM.cpp:3045-3072`; `AVP2_7.ino` | Pico, cuando MEGA y módem estén listos |
| NOT-03 | Sufijo anti-spam `[N/50]` en los SMS | `AVP-2SIM.h:454-473,868` | Pico. Regla exacta del contador por auditar |
| NOT-04 | Cambio de suministro (pin 4, LOW = batería) con antirrebote y aviso | `checkSupply`, `AVP-2SIM.cpp:5576-5590` | MEGA detecta y emite evento; Pico notifica |
| NOT-05 | Aviso a alarmas vinculadas: SMS con el texto "Alerta" a cada una (máx. 3) | `alertLinkedAlarms`, `AVP-2SIM.cpp:4378-4397` | Pico. CONTRATO de compatibilidad con equipos 2.x vecinos: mismo texto |
| NOT-06 | "Armado local OK" aunque no haya red: la sirena actúa y la confirmación queda en cola | `AVP-2SIM.cpp:3862-3867` | CONTRATO central: lo local no espera a la red |

## 1.7 Supervisión

| ID | Comportamiento actual [VER] | Evidencia | Destino AVP3Alfa [DIS] |
|---|---|---|---|
| SUP-01 | Watchdog AVR de 8 s, habilitado al final de `setup()`; registra causa de reset | `AVP2_7.ino` | MEGA conserva watchdog; añadir criterio de progreso |
| SUP-02 | Recuperación del módem (FSM de red, reinicios, `simWatchdog`) | `AVP-2SIM.cpp:1679-2168`, `6298` | No se porta el código. El Pico reimplementa la recuperación para A7670G con evidencia de banco propia |

## 1.8 Hallazgos que requieren tu confirmación

1. **Entradas cableadas:** en el código de referencia no hay lectura de entradas de pánico o sensores. Las únicas entradas digitales son RING (módem) y suministro (pin 4). El documento de alcance habla de "entradas de pánico/sensores". Necesito saber si existen en el hardware instalado por otra vía o si son una función nueva (DB-6).
2. **`reset`:** la tabla de permisos admite SUPPORT y el manejador solo ADMIN.
3. **`actualiza`:** pierde su sentido cuando la SIM deja de ser autoridad.
4. **Diferencias con `main` (2.7.3, lo instalado):** no las tabulé. `lts/integration` va 99 commits por delante e incluye cooldown de rearme, perfiles de sirena en ejecución y `control`. Si en campo hay equipos 2.7.3 o anteriores, el cliente verá esos cambios como novedades.
