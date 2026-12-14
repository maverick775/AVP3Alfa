# AVP3Alfa v0.3 — 7. Formulario de censo de campo

- Fecha: 2026-11-30. Estado: formulario para llenar. Una copia por equipo visitado (o por modelo de instalación, si son idénticos).
- Para qué sirve: cerrar DB-2 (máximo de controles, 24 bits) y DB-6 (entradas cableadas), y obtener los datos de potencia, mecánica y arnés que el shield (documento 8) necesita para pasar de requisitos a esquemático.
- Reglas: solo observación y medición pasiva. **No** desconectar la alarma en servicio, no activar la sirena y no enviar SMS ni hacer llamadas para llenar este formulario. Donde una medición exija una de esas acciones, dejar la casilla vacía y marcar "requiere banco".
- Marcar cada respuesta como **M** (medido), **O** (observado o fotografiado), **D** (declarado por el instalador o cliente) o **?** (no se sabe).

---

## A. Identificación

| # | Campo | Respuesta | M/O/D/? |
|---|---|---|---|
| A1 | ID interno del equipo / cliente (sin datos personales) | | |
| A2 | Fecha de instalación original | | |
| A3 | Versión de firmware (aviso de arranque "AVP-PRO v…" o registro) | | |
| A4 | ¿El sketch fue compilado con `REPETIDORES`, `MODULO_AZUL`, `SIN_AVISOS`, `WATCHDOG`? | | |
| A5 | Perfil de sirena y duración configurados (SHORT/DEFAULT/LONG; LEGACY/SINGLE_TONE) si aplica | | |
| A6 | Fotos tomadas: gabinete abierto, placa MEGA (ambas caras si es posible), módem, fuente, batería, sirena, receptor RF | Sí / No | |

## B. Placa MEGA instalada (decide si el shield apila)

| # | Campo | Respuesta | M/O/D/? |
|---|---|---|---|
| B1 | ¿Arduino Mega 2560 con headers estándar, clon, o placa propia con ATmega2560? | | |
| B2 | Revisión serigrafiada (R2, R3, "V2", otra) y fabricante | | |
| B3 | ¿Existen header IOREF y los pines SDA/SCL junto a AREF? (los tiene la R3, no la R2) | | |
| B4 | ¿Hay shields o placas apiladas encima? ¿Cuáles? | | |
| B5 | ¿Cómo llegan los cables a la MEGA: jumpers Dupont, bornes, conectores soldados, cables soldados directo? | | |
| B6 | Pines con cable conectado (marcar): 2, 3, 4, 7, 8, 9, 13, 15, 16, 17, 18, 19, 50–53, 62 (A8), 63 (A9), otros: ____ | | |
| B7 | ¿Los pines 16–19 (Serial1/Serial2) están libres y accesibles? | | |
| B8 | ¿Cómo se alimenta la MEGA: jack DC (VIN), pin VIN, pin 5V, USB? | | |
| B9 | Altura libre sobre la MEGA hasta la tapa del gabinete (mm) | | |

## C. Módem y celular actual

| # | Campo | Respuesta | M/O/D/? |
|---|---|---|---|
| C1 | Módulo instalado (SIM800L, SIM900, otro) y cómo se alimenta (regulador, diodo, directo) | | |
| C2 | Operador y tipo de plan de la SIM (prepago / postpago / M2M) | | |
| C3 | Ubicación de la antena celular (interna, externa, tipo) | | |
| C4 | Nivel de señal reportado por el comando `estado` si ya se usó (no enviar uno nuevo para esto) | | |

## D. RF 433 MHz y controles (cierra DB-2)

| # | Campo | Respuesta | M/O/D/? |
|---|---|---|---|
| D1 | Receptor RF: módulo genérico de 433 MHz o CC1101 ("módulo azul") | | |
| D2 | Pin de datos del receptor (esperado: 2 / INT0) | | |
| D3 | ¿Hay transmisor para repetidores? ¿En qué pin? (el código actual usa el **13**) | | |
| D4 | Número de controles registrados en este equipo (contar en `controles.h` del cliente) | | |
| D5 | Máximo de controles que el cliente o la colonia podría necesitar a 36 meses | | |
| D6 | Tipos de control: llavero, largo alcance, otros. Marca/modelo si se sabe | | |
| D7 | ¿Todos los controles transmiten tramas de 24 bits? (en modo `controles`/`rctest` el registro muestra la longitud; si no hay registro, "?") | | |
| D8 | ¿Hay repetidores RF instalados? ¿Cuántos? | | |

## E. Entradas cableadas (cierra DB-6)

| # | Campo | Respuesta | M/O/D/? |
|---|---|---|---|
| E1 | ¿Hay botones de pánico cableados a la MEGA? ¿En qué pines? | | |
| E2 | ¿Hay sensores (puerta, PIR, humo) cableados? ¿En qué pines? | | |
| E3 | Si existen: tipo de contacto (NA/NC), longitud del cable, ¿con resistencia de fin de línea? | | |
| E4 | Pin 4 (detección de suministro): ¿de dónde sale la señal? (divisor desde la fuente, relevador, otro) | | |

## F. Alimentación

| # | Campo | Respuesta | M/O/D/? |
|---|---|---|---|
| F1 | Fuente: marca, modelo, tensión y corriente de placa (esperado 12 V / 5 A) | | |
| F2 | Tensión medida en la salida de la fuente con la alarma en reposo (V) | | |
| F3 | Batería: química, tensión nominal, **capacidad (Ah)**, fecha o edad aproximada | | |
| F4 | Tensión medida en bornes de batería con red presente (V) | | |
| F5 | Circuito de carga: integrado en la fuente, cargador aparte, diodo/resistencia, otro. Modelo si existe | | |
| F6 | ¿Hay fusible? ¿Dónde y de qué valor? | | |
| F7 | ¿Cómo se conmuta red → batería (automático en la fuente, diodos, relevador)? | | |

## G. Sirena y salidas

| # | Campo | Respuesta | M/O/D/? |
|---|---|---|---|
| G1 | Tipo de sirena (piezo, bocina con driver, motor), marca, potencia de placa (W) | | |
| G2 | Corriente de sirena: dato de placa (A). Medición solo si ya hay una prueba programada por el cliente; no activar para el censo | | |
| G3 | ¿Qué maneja los pines 7 y 8: relevador, transistor, MOSFET, módulo? ¿Con diodo de rueda libre? | | |
| G4 | ¿Los relevadores se activan con nivel BAJO o ALTO? (el código pone HIGH en reposo) | | |
| G5 | ¿Hay otras cargas (estrobo, luz, segunda sirena)? | | |
| G6 | Longitud y calibre del cable a la sirena | | |

## H. Gabinete, mecánica e instalación

| # | Campo | Respuesta | M/O/D/? |
|---|---|---|---|
| H1 | Medidas interiores del gabinete (mm) y material (metálico / plástico) | | |
| H2 | Espacio libre junto a la MEGA para una placa de módem de aprox. 40 × 40 mm más antenas (sí / no / mm disponibles) | | |
| H3 | ¿Hay pasamuros o espacio para una antena celular externa? | | |
| H4 | Ubicación del equipo (interior, exterior techado, poste) y exposición a calor directo | | |
| H5 | Acceso para servicio: ¿se puede abrir sin escalera o herramientas especiales? | | |

## I. Contactos y uso

| # | Campo | Respuesta | M/O/D/? |
|---|---|---|---|
| I1 | Número de contactos en la SIM: admins, soporte, alarmas vinculadas, regulares | | |
| I2 | ¿Este equipo está vinculado con otros AVP? ¿Con qué versión de firmware? | | |
| I3 | ¿Se usan las llamadas para activar, los SMS, o ambos? | | |

---

## Cómo se usan las respuestas

| Respuesta | Decide |
|---|---|
| B1–B3, B9 | Si el shield apila sobre la MEGA (documento 8 §8.1) y qué huella de headers usa |
| B6–B7, D3 | Asignación final de pines del bridge y de la indicación de estado |
| D4–D7 | DB-2: EEPROM interna (≤ 218 controles de 24 bits) o memoria externa para la MEGA |
| E1–E4 | DB-6: entradas protegidas en el shield o función nueva para la segunda entrega |
| F1–F7, G1–G6 | Árbol de potencia, protección y presupuesto de corriente (documento 8 §8.4) |
| H1–H5 | Huella del shield, montaje del módem y antenas |
| I1–I3 | Migración de contactos y compatibilidad con equipos vinculados |
