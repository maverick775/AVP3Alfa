# AVP3Alfa v0.2 — 5. Matriz de pruebas celulares y eléctricas

- Fecha: 2026-11-17. Estado: plan. **Ninguna prueba se ha ejecutado.** Todas las columnas de resultado están vacías a propósito.
- Toda prueba que encienda el módem en red, envíe SMS, haga llamadas, active sirena o relevadores, o flashee una placa necesita tu **autorización explícita por bloque**. La columna "Aut." lo indica: F = física en banco, C = genera comunicaciones (SMS, llamadas, datos con coste), L = activa cargas, — = solo análisis o simulación.
- Cada ejecución registra: fecha, operador de la prueba, SKU y lote del módem, salida de `AT+CGMR`, portadora y su revisión, SIM (operador, tipo de plan), SHA de firmware de MEGA y Pico, revisión del montaje, instrumento y archivo de captura.

## 5.0 Valores de referencia: provisionales

Los valores eléctricos y de temporización del módem que aparecen aquí proceden de *A7670 Series Hardware Design* V1.00 (2020-06-09), que lista A7670C/E/SA y **no** el A7670G, y no describe la portadora HAISEN CAT1_A767x. Se usan solo para dimensionar instrumentos y como hipótesis a contrastar. **No son criterios de aceptación finales.** Los criterios finales salen de: (1) la documentación de SIMCom que cubra explícitamente A7670G-LABE y la rama de firmware `A110B06A7670M7`, (2) el esquemático o la hoja de la portadora adquirida, y (3) la medición.

| Parámetro | Valor provisional | Fuente | Estado |
|---|---|---|---|
| VBAT del módulo | 3.4–4.2 V, 3.8 V recomendado | HD V1.00 §3.1 | Provisional |
| Pico de corriente | Fuente capaz de 2.8 A con caída < 300 mV | HD V1.00 §3.1 | Provisional; depende de si el módem cae a GSM |
| Niveles de UART del módulo | 1.8 V | HD V1.00 §2.2, §5.2 | Provisional; la portadora puede traer adaptación |
| PWRKEY | Pulso bajo de 50 ms para encender; ≥ 2.5 s para apagar | HD V1.00 §3.2 | Provisional |
| Entrada de alimentación de la portadora, adaptación de niveles, pines expuestos, número de ranuras SIM | Desconocido | — | **Sin documentación**: primera tarea del bloque E |
| Fuente de campo | 12 V / 5 A nominal | **[PROP]** | Tolerancia y rizado por medir |
| Batería | Plomo-ácido de 12 V | **[PROP]** | Capacidad (Ah), estado y circuito de carga pendientes |
| Corriente de sirena | Desconocida | — | Pendiente (censo y medición) |

## 5.1 Bloque C-CL — Servicios clásicos con Telcel

Una sola SIM Telcel en el módem. Este bloque es independiente de Emnify y debe poder aprobarse por sí solo.

| ID | Objetivo | Método | Qué se registra | Criterio de aceptación (propuesto) | Aut. |
|---|---|---|---|---|---|
| C-CL-01 | Identidad del módem y portadora | `ATI`, `AT+CGMR`, `AT+CGMM`, IMEI; fotos de la portadora | SKU, firmware, revisión | Coincide con lo adquirido; queda en el expediente | F |
| C-CL-02 | Registro en red | Arranque en frío, `AT+CEREG?`/`AT+CREG?`, `AT+COPS?`, `AT+CSQ` | RAT y banda registradas, tiempo hasta registro | Registra en LTE con Telcel en ≥ N arranques consecutivos; N a acordar | F, C |
| C-CL-03 | SMS entrante en LTE | SMS desde un móvil; lectura con `+CMT` o `+CMTI`/`AT+CMGR` | Texto, remitente tal como llega (número y tipo), RAT en ese instante | Remitente completo y normalizable a E.164 en todos los casos | F, C |
| C-CL-04 | SMS saliente en LTE | `AT+CMGS` a un móvil | `+CMGS: <mr>`, tiempo hasta `+CMGS`, hora de llegada observada en el teléfono | `SMS_SUBMITTED` en LTE sin cambiar de RAT; latencias registradas | F, C |
| C-CL-05 | Llamada entrante: identificación | Llamada desde móviles con número nacional, con prefijo internacional y con identidad oculta | `RING`, `+CLIP` y `+CLCC` en crudo; RAT antes, durante y después | Se obtiene el número completo sin usar `<alpha>`; identidad oculta → rechazo | F, C |
| C-CL-06 | Llamada entrante: mecanismo | La misma prueba observando si el módem atiende por VoLTE o baja a 2G/3G | RAT durante la llamada, tiempo hasta `+CLIP`, tiempo de retorno a LTE | Documentar el mecanismo real. Si depende de bajar de RAT, queda como riesgo abierto con el operador, no como aprobado | F, C |
| C-CL-07 | Colgar sin contestar | `AT+CHUP` o equivalente tras identificar | Tiempo de corte; cargo de llamada, si lo hay | Corta sin establecer audio | F, C |
| C-CL-08 | Agenda SIM como origen de migración | `AT+CPBS`, `AT+CPBR` con una SIM de pruebas con alias con prefijos | Entradas leídas frente a las esperadas | Lectura completa y exacta de los slots usados. Solo valida la importación; no la autorización | F |
| C-CL-09 | Informe de estado de SMS | Solicitar informe y observar `+CDS`/`+CDSI` | Si llega, con qué retraso | Solo informativo: decide si existe `SMS_STATUS_REPORTED` | F, C |
| C-CL-10 | SMS con llamada simultánea y ráfagas | Llamada entrante mientras se envía un SMS; 5 SMS entrantes seguidos | URC intercalados, pérdidas | Ninguna pérdida de SMS ni de identificación | F, C |
| C-CL-11 | Pérdida y recuperación de red | Antena retirada o caja apantallada y retorno | Tiempos de detección y re-registro; comportamiento de la cola | Recupera sin reinicio del Pico; lo encolado se envía o caduca según la regla | F, C |
| C-CL-12 | SIM ausente, sin saldo o suspendida | SIM retirada; SIM de prepago sin saldo | Códigos de error reales | Estados distinguibles en diagnóstico; sin bucles de reinicio | F, C |
| C-CL-13 | Reinicio y corte de alimentación del módem | Niveles de recuperación del contrato §2.4 | Tiempo de cada nivel; estado tras cada uno | Cada nivel devuelve el módem a servicio o agota intentos de forma acotada | F |
| C-CL-14 | Persistencia de ajustes del módem | Reinicio tras configurar formato SMS, indicaciones y `CLIP` | Qué ajustes sobreviven | El Pico reaplica los que no sobreviven; lista documentada | F |
| C-CL-15 | Cobertura en puntos de instalación | Muestreo de señal y RAT en sitios representativos | Operador, banda, nivel, ventana de tiempo | Define condiciones de instalación de la oferta de 36 meses | F, C |

## 5.2 Bloque C-DAT — Datos (un solo perfil cada vez)

Se ejecuta primero con la SIM Telcel y, por separado, con la SIM Emnify sola. No hay dos SIM presentes a la vez en este bloque.

| ID | Objetivo | Método | Criterio (propuesto) | Aut. |
|---|---|---|---|---|
| C-DAT-01 | Contexto de datos | APN, activación, dirección IP | Sesión estable; parámetros documentados por SIM | F, C |
| C-DAT-02 | TLS hacia un servidor de pruebas | Conexión con validación de certificado | Conecta y rechaza un certificado inválido | F, C |
| C-DAT-03 | SMS y llamada entrantes con sesión de datos activa | Repetir C-CL-03 y C-CL-05 con datos en curso | Sin pérdida de eventos clásicos; retraso medido | F, C |
| C-DAT-04 | Consumo de datos en reposo | Sesión mantenida 24 h | Volumen medido, base del modelo de coste | F, C |
| C-DAT-05 | Emnify sola: registro en México | Qué red visitada y RAT obtiene | Documentado por zona | F, C |
| C-DAT-06 | Emnify sola: qué servicios clásicos existen | Intento de SMS entre personas y de llamada entrante con esa SIM | Solo documentar. Hipótesis a verificar con Emnify: una SIM de datos IoT no ofrece la numeración y voz que requiere el servicio clásico | F, C |

## 5.3 Bloque C-DUAL — Telcel + Emnify (pendiente, no planificado en detalle)

La concurrencia de ambos servicios **sigue sin resolver** y no se da por posible. Antes de diseñar pruebas hay que saber, con documentación del SKU y de la portadora exactos:

1. Si A7670G-LABE y la portadora HAISEN admiten dos SIM y con qué modo (una activa a la vez o ambas en espera).
2. Qué ocurre con SMS y llamadas dirigidos a la línea Telcel mientras la SIM activa es Emnify.
3. Cuánto tarda y qué se pierde en cada conmutación.

Arquitecturas candidatas, sin elegir:

| Opción | Efecto sobre lo clásico | Coste |
|---|---|---|
| U1 — Solo Telcel, también para datos | Sin impacto | Un plan; sin Emnify en la primera entrega |
| U2 — Un módem, dos SIM con conmutación | Mientras Emnify está activa, la línea Telcel no recibe: **el servicio clásico queda inalcanzable en esas ventanas** | Dos planes; lógica de conmutación |
| U3 — Dos módems | Sin impacto si alimentación y antenas lo soportan | Segundo módem, antena, doble pico de corriente |

Pruebas previstas solo como títulos, a detallar cuando haya documentación: C-DUAL-01 detección de dos SIM; C-DUAL-02 tiempo de conmutación; C-DUAL-03 pérdida de SMS y llamadas Telcel durante uso de Emnify; C-DUAL-04 recuperación tras conmutación fallida. Decisión bloqueante DB-9, que **no** bloquea el bloque C-CL.

## 5.4 Bloque E — Eléctricas

| ID | Objetivo | Método y punto de medición | Criterio (propuesto) | Aut. |
|---|---|---|---|---|
| E-01 | Documentar la portadora | Inspección, identificación de regulador, adaptadores, conectores; continuidad sin alimentar | Esquema parcial suficiente para decidir IF-03 a IF-05 | F |
| E-02 | Fuente de campo en vacío y en carga | Tensión y rizado en la entrada de 12 V con carga resistiva escalonada | Caracterización; define el margen del regulador | F |
| E-03 | Consumo por estado | Corriente en 12 V y en cada rail: reposo, registro, SMS, llamada, datos, sirena, combinación | Tabla medida que sustituye al presupuesto calculado | F, C, L |
| E-04 | Ráfaga del módem | Osciloscopio en VBAT del módulo y en 5 V y 3.3 V de lógica durante registro, SMS y llamada, en LTE y, si ocurre, en GSM | Caída de VBAT dentro del límite del documento aplicable al SKU; sin reinicio de MEGA ni Pico | F, C |
| E-05 | Sirena y relevadores | Osciloscopio en 12 V, 5 V, 3.3 V y masa al conmutar; con y sin módem transmitiendo | Sin reinicios ni tramas del bridge corruptas por encima del umbral fijado en B-03 | F, L |
| E-06 | Alimentación parcial y retroalimentación | Tensión en cada dominio apagado con: solo USB del Pico, solo USB del MEGA, módem apagado con Pico activo, Pico apagado con MEGA activo | Ningún dominio apagado supera el valor seguro definido por su hoja de datos | F |
| E-07 | Estado de salidas en reset y arranque | Captura de pines de sirena durante reset del MEGA, arranque, reprogramación y watchdog | Sirena inactiva en todos los casos; polaridad confirmada | F, L |
| E-08 | Niveles lógicos | VOH y VOL en cada línea del bridge y del módem, con la carga real | Márgenes respecto a VIH y VIL de cada receptor según sus hojas de datos | F |
| E-09 | Corte y retorno de red eléctrica | Conmutación a batería y regreso; microcortes | Sin reinicio; evento de suministro correcto | F |
| E-10 | Batería baja y descarga | Fuente variable simulando descarga de la batería hasta el umbral de corte | Umbrales de aviso y de apagado ordenado; sin escrituras de configuración por debajo del umbral | F |
| E-11 | Autonomía | Descarga con perfil de uso acordado | Horas medidas frente al requisito (por definir) | F, L |
| E-12 | Carga de batería | Caracterizar el circuito existente: tensión de flotación, corriente | Decide si se reutiliza o se sustituye | F |
| E-13 | Térmica | Temperatura de reguladores y módem en gabinete cerrado con uso sostenido | Dentro de límites de hoja de datos con margen | F, C |
| E-14 | Antenas | Posición de antena celular frente a RF 433 MHz: tasa de recepción RF durante transmisión celular | Sin degradación medible de RF | F, C |

## 5.5 Bloque B — Bridge (apoya a los documentos 2 y 3)

| ID | Objetivo | Método | Criterio (propuesto) | Aut. |
|---|---|---|---|---|
| B-01 | Lógica del protocolo en simulación | Implementación de referencia en PC para ambos extremos; inyección de pérdida, duplicados, corrupción y reordenamiento | Ninguna activación duplicada; resincronización tras cualquier error | — |
| B-02 | Tramos bloqueantes del MEGA | Instrumentar el firmware de referencia en banco: duración máxima sin atender el lazo (repetidores, RF, sirena) | Valor medido que fija `T_ack` | F |
| B-03 | Tasa de error en el montaje | Tráfico continuo con sirena y módem activos | Errores detectados por CRC por debajo de un umbral; cero errores no detectados en la muestra | F, L |
| B-04 | Reinicio unilateral | Reinicio de cada lado en cada estado del protocolo | Comportamiento del documento 3 §3.9 y §3.10 | F |
| B-05 | Memoria del MEGA | `avr-size` y StackPaint en la peor ruta | `min_ever` ≥ 600 B; SRAM estática según DB-8 | F |
| B-06 | Efecto sobre RF | Tasa de recepción de controles con tráfico de bridge a cada baudrate candidato | Igual o mejor que la referencia con SoftwareSerial | F |

## 5.6 Bloque RF-P — Persistencia RF (apoya a ADR-001)

| ID | Objetivo | Método | Criterio (propuesto) | Aut. |
|---|---|---|---|---|
| RF-P-01 | Corte en cada paso de la transacción | Corte controlado de alimentación del MEGA en cada paso | Siempre arranca con una generación íntegra; nunca con mezcla | F |
| RF-P-02 | Banco corrupto | Alterar bytes del banco activo | Aplica la regla elegida en DB-1; evento de falla | F |
| RF-P-03 | Generación menor o repetida | `CFG_BEGIN` con generación antigua o igual con otra huella | Rechazo; estado sin cambios | F |
| RF-P-04 | Baja con enlace sano | Baja de un control y prueba inmediata del control | Sin efecto tras `RSP(PERSISTED)`; tiempo total medido frente al objetivo de 10 min | F |
| RF-P-05 | Baja en aislamiento | Baja con el bridge desconectado | Comportamiento exacto de la política elegida (P1 o P2), incluida la indicación | F |
| RF-P-06 | Respaldo antiguo | Importar en el Pico un respaldo anterior a una baja | El control dado de baja no vuelve | F |
| RF-P-07 | Capacidad y tiempo de búsqueda | Tabla al máximo; último registro y código inexistente | Tiempo medido; sin pérdida de tramas RF consecutivas | F |
| RF-P-08 | RF durante la escritura | Pulsar controles mientras se escribe un banco | Los controles vigentes siguen funcionando | F, L |

## 5.7 Orden propuesto

1. E-01 y C-CL-01 (identificar exactamente lo que se compró). Sin esto no hay criterios finales.
2. B-01 (simulación, no requiere banco).
3. C-CL-02 a C-CL-07 con Telcel: decide si el A7670G sirve para el servicio clásico.
4. E-03, E-04, E-06, E-07: deciden el árbol de alimentación.
5. B-02, B-05, B-06 y RF-P cuando exista el repositorio de trabajo.
6. C-DAT. C-DUAL solo tras DB-9.
