# AVP3Alfa — Revisión v0.3: índice, línea base y estado de decisiones

- Fecha: 2026-11-30. Base: v0.2 (2026-11-17) más la línea base que confirmó el propietario el 2026-11-30.
- Trabajo de solo lectura. Las únicas operaciones en repositorios fueron `git ls-remote` y un clon de lectura de `lts/integration`. Sin commits, compilaciones, flasheos, pruebas físicas ni comunicaciones.
- Referencia: `maverick775/AVP-2SIM` `lts/integration` @ `9a801248c583de0d9d39952fab356ac4e8277643` (re-verificado el 2026-11-30, sin cambios desde el 2026-11-17).
- Los documentos 01–06 de la v0.2 siguen vigentes, salvo lo que se indica en "Correcciones". No se editaron.

## Documentos nuevos

| # | Documento | Contenido |
|---|---|---|
| 7 | `07_Censo_Campo_Formulario_v0.3.md` | Formulario por equipo: placa MEGA, RF y controles, entradas, potencia, sirena, gabinete. Cierra DB-2 y DB-6 |
| 8 | `08_Shield_MEGA_Requisitos_G2_v0.3.md` | Requisitos del shield rev A: bloques, potencia, interfaces y niveles con estado en reset, pines preliminares, BOM candidata, mecánica, puntos de prueba |
| 9 | `09_ADR-002_Persistencia_y_Toolchain_Pico_v0.3.md` | FRAM SPI como memoria de configuración del Pico; Pico SDK como toolchain; modelo de ejecución y política de memoria |
| 10 | `10_Diferencias_2.7.3_vs_LTS_v0.3.md` | Lo que el cliente notará como nuevo al pasar de 2.7.3 a la referencia; hallazgo de comparación por sufijo de 10 dígitos |

## Línea base del propietario (2026-11-30) [PROP-LB]

Erick indicó: "Confirmo Arduino Mega2560 V2 como placa base de desarrollo. Utiliza la imagen adjunta como referencia de la placa A7670G. Utiliza las decisiones recomendadas como línea base para trabajar propuestas y avances".

| ID | Línea base | Dónde se aplica |
|---|---|---|
| LB-01 | Arduino Mega2560 "V2" como placa base de desarrollo | Doc. 8. La revisión exacta (R2/R3 o clon) está por confirmar |
| LB-02 | Portadora HAISEN "CAT1 24x24" con A7670G LABE (foto del vendedor) como referencia del módem | Doc. 8 §8.2. Es una foto, no una hoja de datos: niveles, regulador y polaridad de PWR-K siguen [PEND] |
| DB-1 | P1: continuidad con baja pendiente hasta ACK persistente. Banco RF corrupto: reactivar la generación anterior solo mientras no haya Pico, con `EVT_FAULT` e indicación; republicar al reconectar | Doc. 2 §2.6, doc. 4, doc. 9 |
| DB-3 | Bridge binario COBS + CRC-16 | Doc. 3 |
| DB-4 | (a) no reemitir tras un reinicio de la MEGA; el Pico responde "no se pudo confirmar, repita" | Doc. 3 §3.9 |
| DB-5 | LED de estado en el shield, manejado por la MEGA; beeps sin cambios | Doc. 8 IF-14 |
| DB-7 | Conservar 5/3/2; `reset` solo ADMIN y reinicia Pico y módem, no la MEGA; `actualiza` = reportar generación; conservar la numeración visible de controles | Doc. 1 |
| DB-8 | `min_ever` ≥ 600 B y SRAM estática ≤ 6116 B, medidos contra un esqueleto sin software celular | Doc. 2 §2.9, prueba B-05 |
| DB-9 | U1: solo Telcel en la primera entrega | Doc. 5. La foto del vendedor dice que la doble SIM depende de módulo y firmware |
| DB-10 | (1) repositorio y (2) compilación sin flashear: aceptados en principio. **El repositorio lo crea Erick** (esta sesión no puede crear repositorios en GitHub). (3) y (4), banco y comunicaciones: **siguen sin autorizar** | §"Siguientes pasos" |

## Decisiones abiertas

| ID | Qué falta | Cómo se cierra |
|---|---|---|
| DB-2 | Máximo de controles por equipo y si todos son de 24 bits | Censo, sección D |
| DB-6 | Entradas cableadas de pánico o sensores | Censo, sección E |
| DB-7.5 (nueva) | Patrón de sirena: ST-A2 de la LTS o el de 2.7.3 | Doc. 10 §10.5 |
| DB-10.3 / DB-10.4 | Autorización de banco (E-01, C-CL-01) y de comunicaciones Telcel | Tu autorización explícita por bloque |

## Correcciones a documentos anteriores

| # | Corrección | Afecta | Evidencia |
|---|---|---|---|
| C-01 | **El transmisor a repetidores usa el pin 13, no el 15.** `RP_TRANSMIT 15` es el número de repeticiones. `Serial3` (14/15) también está libre | Entrega 1 §2.5 e IF-07; doc. 1 RF-08; doc. 3 §3.2; memoria | `AVP2_7.ino:102,106,229,476` @ `9a80124`; doc. 8 §8.0 |
| C-02 | `repeater()` bloquea ≈ 5.5 s [CALC]. Es la cota inferior de `T_ack` mientras sea bloqueante | Doc. 3 §3.8 ("del orden de segundos") | Doc. 8 §8.0 |
| C-03 | El comando `control` ya existe en 2.7.3; no es novedad de la LTS | Doc. 1 §1.8.4 | Doc. 10 §10.4 |
| C-04 | La portadora HAISEN no expone RESET ni RI: la escalera de recuperación pierde el nivel RESET; la detección de llamadas y SMS es solo por URC | Doc. 2 §2.4; Entrega 1 IF-04 | Doc. 8 §8.2 [IMG] |
| C-05 | Residuos de la Entrega 1 ya sustituidos por la v0.2 (200 controles × 9 B, entradas de pánico en el diagrama, valores de HD V1.00 sin marca de provisional) | Entrega 1 §4.E, §5, §6.2 | Evaluación 2026-11-30 §4 |

## Siguientes pasos

| # | Paso | Responsable | Requiere |
|---|---|---|---|
| 1 | Llenar el censo (doc. 7) al menos en la placa de desarrollo y en uno o dos equipos de campo | Erick | — |
| 2 | Fotos con escala de la portadora HAISEN (ambas caras) y de la Mega "V2" | Erick | — |
| 3 | Crear el repositorio AVP3Alfa vacío y decir si puedo hacer commits ahí | Erick | DB-10.1 |
| 4 | Con el repo: `AGENTS.md` (doc. 6), docs v0.3, esqueleto de la MEGA sin software celular y medición `avr-size` (EXP-05 / B-05) | Claude | Paso 3 |
| 5 | Simulación del bridge en PC (B-01) | Claude | Paso 3 |
| 6 | E-01 + C-CL-01: identificar el regulador, el nivel de UART y la polaridad de PWR-K de la portadora, sin conectar a la red | Erick en banco | DB-10.3 |
| 7 | Esquemático de la rev A del shield | Claude, con la herramienta que salga del hilo de KiCad | Pasos 2 y 6 |
| 8 | Modelo de amenazas y estrategia de actualización; PRD con requisitos medibles; auditoría de herencia por módulo | Claude | — |
