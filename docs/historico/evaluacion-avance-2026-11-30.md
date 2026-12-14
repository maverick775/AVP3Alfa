# AVP3Alfa — Evaluación general de avance y siguientes pasos

- Fecha: 2026-11-30. Documento nuevo; no modifica ningún documento anterior.
- Fuentes revisadas: `AVP3Alfa_Objetivos_Alcance_Handoff_v0.1.md`, `avp3alfa/AVP3Alfa_Entrega1_Arquitectura_Riesgos_v0.1.md`, los 7 documentos de `avp3alfa/v0.2/`, el roadmap subido (`uploads/hearth/5dfe64f9…`), la memoria del proyecto y los tres hilos del proyecto.
- Trabajo de solo lectura. Lo único ejecutado fue `git ls-remote` (lectura) sobre `maverick775/AVP-2SIM` y `maverick775/AVPxGPRS_SIM900`. No hubo commits, compilaciones, flasheos, pruebas físicas ni comunicaciones.
- Etiquetas: **[PROP]** confirmado por el propietario · **[VER]** verificado en código, documento o `git` · **[DIS]** propuesta · **[PEND]** pendiente de decisión o prueba · **[EVAL]** juicio de esta evaluación.

---

## 1. Resumen ejecutivo

1. **El trabajo en papel de G0–G1 está casi completo, y no hay nada aprobado ni medido.** Existen la Entrega 1 y siete documentos v0.2 (matriz funcional, contrato MEGA–Pico, bridge, ADR-001 RF, matriz de pruebas, propuesta de `AGENTS.md`, índice). Todos están en estado **propuesto**. No existe repositorio AVP3Alfa, ni código, ni compilación, ni medición de banco. [VER]
2. **El bloqueo principal es de decisión, no técnico.** Las diez decisiones bloqueantes DB-1 a DB-10 de la v0.2 (2026-11-17) siguen sin respuesta 13 días después. No hay mensajes tuyos en el proyecto entre el 2026-11-17 y el 2026-11-23. [VER, lectura de hilos]
3. **Las correcciones A–I están aplicadas en la v0.2.** Queda un residuo: la Entrega 1 no se editó y todavía contiene texto superado (cálculo de 200 controles, entradas de pánico en el diagrama, valores eléctricos sin marca de provisional). El índice v0.2 lo declara sustituido, pero quien lea la Entrega 1 sola puede tomarlo como vigente. [VER]
4. **El hilo del shield PCB no produjo nada.** Se detuvo a los 7 segundos por falta de créditos de uso, antes de leer un solo documento. Todo el trabajo de G2 (componentes, interfaces, potencia, shield) está sin empezar. [VER]
5. **El baseline de referencia no se ha movido.** Al 2026-11-30, `lts/integration` sigue en `9a801248…` y `main` en `33ba37aa…` (tag 2.7.3). No existe el tag `v2.7.5-LTS`. [VER]
6. **Recomendación [EVAL]:** dos frentes en paralelo. (a) Tú cierras las decisiones que solo tú puedes tomar, empezando por DB-1, DB-2, DB-6 y DB-10. (b) Yo avanzo de inmediato con lo reversible que no depende de ellas: el formulario de censo, el paquete G2 del shield con huecos marcados, el ADR-002 de persistencia del Pico y la tabla de diferencias entre 2.7.3 y `lts/integration`.

---

## 2. Verificación del baseline (2026-11-30)

| Referencia | SHA al 2026-11-17 (memoria) | SHA al 2026-11-30 (`git ls-remote`) | Estado |
|---|---|---|---|
| `AVP-2SIM` `lts/integration` | `9a801248c583de0d9d39952fab356ac4e8277643` | `9a801248c583de0d9d39952fab356ac4e8277643` | Sin cambios [VER] |
| `AVP-2SIM` `main` = tag `2.7.3` | `33ba37aae72eb5794e3bba035b914f7016dfe4a7` | igual | Sin cambios [VER] |
| `AVP-2SIM` `release/v2.7.5` = `v2.7.5^{}` | `23728e6…` | `23728e68834ee00bc22cb1a9a9465f65a87e0815` | Sin cambios; sigue siendo pre-release [VER] |
| Tag `v2.7.5-LTS` | no existe | no existe | El LTS sigue abierto [VER] |
| `AVPxGPRS_SIM900` `master` | `4de6618…` | `4de661834f36e7b40b169911b81c2f6b47244b00` | Sin cambios [VER] |
| Gitlink en `lts/integration` | `d5d9e4cfaf142175cd879a54cdc1f12a782e5ee0` | no re-verificado (requiere leer el árbol); `master` no se movió | Se asume igual hasta re-verificar [PEND] |

Consecuencia: todas las citas `archivo:línea` de la v0.2 siguen siendo válidas.

---

## 3. Estado por área

Escala de avance [EVAL]: **Hecho** (documento completo, falta aprobación), **Parcial**, **No iniciado**.

### 3.1 Requisitos y baseline (G0)

| Elemento | Estado | Evidencia | Qué falta |
|---|---|---|---|
| Interpretación de objetivo y límites | Hecho | Entrega 1 §1 | — |
| Baseline por SHA, gitlink y toolchain | Hecho | Entrega 1 §2; §2 de este documento | — |
| Revisión crítica del roadmap | Hecho | Entrega 1 §3 | — |
| Decisiones del propietario DP-01 a DP-11 | Registradas | v0.2 índice | — |
| Matriz funcional del clásico | Hecho, con huecos declarados | v0.2 doc 1 | Textos de respuesta SMS "por auditar"; expiración del modo prueba (SMS-13); regla de `[N/50]` (NOT-03) |
| Diferencias 2.7.3 (campo) frente a `lts/integration` (referencia) | **No iniciado** | Doc 1 §1.8.4: 99 commits de diferencia, no tabulados | Tabla de cambios visibles para el cliente |
| Censo de campo | **No iniciado** | Tarea S1-05 de la Entrega 1 nunca se produjo | Formulario. De él dependen DB-2, DB-6, los pines 16–19, la potencia y el CC1101 |
| PRD con requisitos medibles | **No iniciado** | Handoff §15.2 | Latencias objetivo (control RF → sirena, evento → SMS), autonomía con batería, población objetivo |

### 3.2 Arquitectura y contrato (G1)

| Elemento | Estado | Evidencia | Qué falta |
|---|---|---|---|
| Propiedad del módem (opción A) | Confirmado [PROP] | DP-04 | — |
| Contrato de responsabilidades y estados degradados | Hecho, propuesto | v0.2 doc 2 | DB-1, DB-5; valores de `T_link_lost` por medir |
| Bridge v0.2 | Hecho, propuesto | v0.2 doc 3 | DB-3, DB-4; baudrate, `T_ack`, `T_cmd_max`, `T_fresh` por medir |
| ADR-001 tabla RF en EEPROM del MEGA | Hecho, propuesto | v0.2 doc 4 | DB-1, DB-2, DB-7; herramienta de migración desde `controles.h` (`tools/rc/` sin auditar) |
| ADR de persistencia del Pico (NVM) | **No iniciado** | D5 de la Entrega 1 sin decidir; doc 2 y 3 dicen "NVM del Pico" sin definirla | ADR-002 (ver §7, paso 3) |
| Toolchain del Pico | **No decidido** | D9 de la Entrega 1: Pico SDK o arduino-pico, sin elegir | Decisión con versiones fijadas |
| Auditoría de herencia por módulo | Parcial | La columna "Destino" del doc 1 cubre funciones, no módulos | Tabla por módulo (`autoControl`, `SIM800Manager`, `ContactManager`, Timer1, watchdog) |
| Modelo de amenazas y estrategia de actualización | **No iniciado** | Handoff §11, §15.8 | Necesario para cerrar G1 aunque la nube vaya en gate S |

### 3.3 Componentes, interfaces, potencia y shield (G2)

| Elemento | Estado | Evidencia | Qué falta |
|---|---|---|---|
| Diagrama de bloques e interfaces IF-01..IF-13 | Parcial | Entrega 1 §5 | Estados en reset por línea; actualizar con DP-03 y DP-05 (sin audio, MEGA reutilizado) |
| Matriz de componentes | Parcial | Entrega 1 §6 | Números de parte, segunda fuente, disponibilidad a 36 meses |
| Árbol de potencia y presupuesto por estado | **No iniciado** | S1-10 nunca se produjo | Faltan los Ah de la batería, la corriente de la sirena y el cargador |
| Documentación exacta del módem y la portadora | **Falta (dato tuyo)** | Doc 5 §5.0: solo HD V1.00, que no cubre A7670G | Documentación de SIMCom para A7670G-LABE / `A110B06A7670M7`; esquemático HAISEN |
| Shield PCB para MEGA2560 | **No iniciado** | El hilo falló por créditos sin generar contenido | Paquete de requisitos del shield (ver §7, paso 2) |

### 3.4 Firmware, repositorio y pruebas (G3–G5)

| Elemento | Estado | Evidencia |
|---|---|---|
| Repositorio AVP3Alfa | No existe; requiere DB-10.1 | DP-01 confirmado, creación no autorizada |
| `AGENTS.md` del repo nuevo | Propuesta lista | v0.2 doc 6 |
| Esqueleto del MEGA y medición de SRAM (EXP-05) | No iniciado; requiere DB-10.2 | Estimación de ~330 B, calculada, no medida |
| Simulación del bridge (B-01) | No iniciado; requiere DB-3 | No necesita hardware |
| Pruebas de banco C-CL, C-DAT, E, B, RF-P | **Ninguna ejecutada** | Doc 5: columnas de resultado vacías a propósito |

### 3.5 Gates

| Gate | Avance [EVAL] | Qué lo cierra |
|---|---|---|
| G0 Requisitos y baseline | ~75 % | Censo, PRD mínimo, diferencias 2.7.3/LTS y tus respuestas DB-2, DB-6, DB-7 |
| G1 Arquitectura y riesgos | ~60 % | Aprobación de docs 2–4 (DB-1, DB-3, DB-4, DB-5, DB-8), ADR-002, toolchain del Pico, modelo de amenazas |
| G2 Componentes e interfaces | ~10 % | Documentación del SKU, potencia medida, EXP-01/02/03 |
| G3–G7 | 0 % | — |
| Gate S (nube) y gate L (LoRa) | 0 %, y así debe seguir | No bloquean la alarma clásica |

---

## 4. Correcciones obligatorias A–I

| Corr. | ¿Aplicada en v0.2? | Dónde | Residuo u observación [EVAL] |
|---|---|---|---|
| A. 200 contactos ≠ 200 controles | Sí | Doc 4: máximo **[PEND]**; 218/178 como techo calculado | La Entrega 1 conserva "200 controles × 9 B" (§4.E), "capacidad justa para 200 controles" (§6.2) y Q6 "asume ≤ 200". El índice los da por sustituidos, pero el archivo no está marcado |
| B. Baja de 10 min: dos políticas, sin elegir | Sí | Doc 2 §2.6 (P1/P2) | ADR-001 describe como comportamiento base, ante banco corrupto, "sin tabla RF válida", que es un comportamiento tipo P2. Lo remite a DB-1, pero conviene redactarlo como las dos opciones, igual que en §2.6 |
| C. No reutilizar el ADR histórico E.164 | Sí | Doc 4, "Relación con el ADR histórico" | — |
| D. Telcel + Emnify pendiente; validaciones separadas | Sí | Doc 5 C-CL / C-DAT / C-DUAL; doc 2 §2.8; DB-9 | — |
| E. `SMS_SUBMITTED`, cuatro niveles | Sí | Doc 3 §3.4; `DELIVERED` retirado | — |
| F. IDs separados, wraparound, reinicio, deduplicación | Sí | Doc 3 §3.5, §3.9, §3.10 | El contador `boot` del Pico vive en "NVM del Pico", que no está diseñada. Se escribe una vez por arranque en flash: la resistencia de la flash y el comportamiento ante un corte deben cubrirse en ADR-002 |
| G. Valores eléctricos provisionales | Sí | Doc 5 §5.0 | La Entrega 1 IF-03/04/05 y §6.2 citan HD V1.00 (VIH de PWRKEY 2.94 V, ≥ 2.8 A, bulk ≥ 300 µF) sin la marca de provisional. Hay además dos valores "por citar con versión" en el doc 3 §3.5 y el doc 4 (resistencia y tiempo de escritura de la EEPROM) |
| H. Propuesta de `AGENTS.md` sin tocar el LTS | Sí | Doc 6 | — |
| I. Cifras de trayectoria | Sí | Índice v0.2, nota | — |

**Conclusión:** A–I quedan cumplidas en la v0.2. Los residuos están en la Entrega 1, que sigue "vigente como contexto". Propongo una consolidación v0.3 (paso 8 de §7) que marque o retire ese texto, en lugar de editar la Entrega 1.

---

## 5. Riesgos y bloqueos actuales

| ID | Bloqueo o riesgo | Tipo | Efecto | Acción |
|---|---|---|---|---|
| BK-1 | DB-1 a DB-10 sin respuesta desde el 2026-11-17 | Decisión | Nada sale del papel; los docs 2–4 no se pueden aprobar | Tus respuestas (§6) |
| BK-2 | Sin documentación del A7670G-LABE ni de la portadora HAISEN | Dato | Ningún valor eléctrico ni de interfaz del módem puede ser final; bloquea el esquemático del shield en la parte del módem | Pedir al proveedor o FAE; yo puedo hacer la búsqueda pública |
| BK-3 | Sin censo de campo | Dato | DB-2, DB-6, pines 16–19, forma física del MEGA instalado, CC1101, potencia: todo depende de esto | Formulario (paso 1) |
| BK-4 | El shield se pidió, pero el hilo no produjo nada | Ejecución | G2 sin empezar | Paquete G2 del shield (paso 2) |
| RK-01 | Voz y SMS en LTE con Telcel no probados (solo por fallback) | Técnico, crítico | Si falla, el A7670G no sirve para el servicio clásico | C-CL-02 a C-CL-07, requiere DB-10.4 |
| RK-03 | Potencia: ráfaga del módem con sirena y batería baja | Técnico, crítico | Reinicios de MEGA o Pico | E-03, E-04; requiere los datos de batería y sirena |
| RK-05 | SRAM del MEGA (~330 B calculados para el bridge) | Técnico, alto | Puede romper la regla de delta | EXP-05, solo compilar; requiere DB-10.2 |
| RK-13 [nuevo] | El MEGA instalado puede no ser una placa Arduino MEGA estándar | Compatibilidad, alto | Un shield apilable supone headers estándar; si la placa es propia o va cableada, el shield se vuelve una placa con arnés | Pregunta en el censo antes del esquemático |
| RK-14 [nuevo] | Diferencias de comportamiento entre los equipos de campo (2.7.2/2.7.3) y la referencia (`lts/integration`) | Producto, medio | El cliente verá como cambios lo que ya trae la LTS: cooldown, perfiles de sirena, `control` | Tabla de diferencias (paso 4) |

---

## 6. Decisiones que solo tú puedes tomar, con mi recomendación

Las recomendaciones son **[DIS]**: no las aplico hasta que las confirmes.

| ID | Pregunta | Recomendación | Por qué |
|---|---|---|---|
| DB-1 | Bajas RF en aislamiento: P1 o P2; regla ante banco corrupto | **P1**, y ante banco corrupto reactivar la generación anterior **solo mientras no haya Pico**, con `EVT_FAULT` e indicación local, y republicar al reconectar | Coincide con DP-09 (prioridad local). Con P1, un control revocado ya puede seguir activo durante el aislamiento, así que dejar todos los controles sin servicio por una corrupción no protege más. Ningún control RF apaga la alarma (RF-03) |
| DB-2 | Máximo de controles y 24 bits | Necesito tu dato. Si el máximo es ≤ 218 y todos son de 24 bits, se queda la EEPROM interna y el shield no lleva memoria para el MEGA | Decide si el shield lleva FRAM o EEPROM para el MEGA |
| DB-3 | Bridge binario o JSON | **Binario COBS + CRC-16** | Memoria del MEGA y resincronización determinista |
| DB-4 | Comando pendiente cuando el MEGA se reinicia | **(a) no reemitir**; el Pico avisa "no se pudo confirmar, repita" | Evita que suene una sirena que el reinicio apagó. Quien pidió la alarma recibe una respuesta explícita |
| DB-5 | Indicación local de estado degradado | **LED en el shield** (sin cambiar los beeps actuales) | El LED cuesta poco en un shield nuevo y no cambia nada audible para el cliente |
| DB-6 | Entradas cableadas de pánico o sensores | Necesito tu dato | Si existen, el shield necesita entradas protegidas; si son función nueva, van a la segunda entrega |
| DB-7 | Límites 5/3/2, `reset`, `actualiza`, numeración | Conservar 5/3/2; `reset` solo ADMIN, reinicia Pico y módem pero no el MEGA; `actualiza` pasa a "reporta generación"; conservar la numeración visible | Es el cambio mínimo visible para el cliente |
| DB-8 | Regla de SRAM del MEGA | **Aprobar:** `min_ever` ≥ 600 B y SRAM estática ≤ 6116 B, medidas contra el esqueleto | El delta de 100 B contra un binario con todo el software celular dentro no compara lo mismo |
| DB-9 | Telcel + Emnify | **U1** (solo Telcel) en la primera entrega | No bloquea lo clásico; U2/U3 cuando haya documentación del SKU |
| DB-10 | Autorizaciones | Autorizar ya (1) crear el repo y (2) compilar sin flashear. (3) y (4) cuando tengas el módem en banco | (1) y (2) no tocan hardware ni el LTS y cierran DB-8 |

---

## 7. Siguientes pasos priorizados

Responsable: **E** = Erick, **C** = Claude. "Aut." = autorización que requiere el paso.

### Prioridad 0 — Desbloqueo (esta semana)

| # | Paso | Resp. | Artefacto | Aut. |
|---|---|---|---|---|
| 0.1 | Responder DB-1, DB-2, DB-6 y DB-10 (las que más cambian el diseño del shield y abren el repo) | E | Respuesta en el hilo | — |
| 0.2 | Responder el resto: DB-3, DB-4, DB-5, DB-7, DB-8, DB-9 | E | Respuesta en el hilo | — |
| 0.3 | Conseguir la documentación del A7670G-LABE (`A110B06A7670M7`) y el esquemático HAISEN | E (proveedor), C (búsqueda pública en paralelo) | PDFs con versión en `avp3alfa/fuentes/` | — |

### Prioridad 1 — Lo que puedo hacer ya, sin autorizaciones (reversible, solo documentos)

| # | Paso | Desbloquea | Artefacto propuesto | Aut. |
|---|---|---|---|---|
| 1 | **Formulario de censo de campo**: forma física del MEGA instalado (Arduino MEGA estándar o placa propia), shields y arnés existentes, accesibilidad de los pines 16–19, fuente, batería (Ah, edad), cargador, sirena (A, tipo), receptor RF o CC1101, repetidores, gabinete y espacio, versión de firmware, número de contactos y controles, tipo de control, entradas cableadas | DB-2, DB-6, RK-13, potencia | `avp3alfa/v0.3/07_Censo_Campo_Formulario.md` (y una versión en hoja de cálculo si la prefieres) | — |
| 2 | **Paquete G2 del shield para MEGA2560** (retoma el hilo fallido): requisitos del shield, diagrama de bloques actualizado, árbol de potencia con huecos marcados, matriz de interfaces y niveles con estado en reset por línea, propuesta de conectores y arnés, BOM preliminar con alternativas y estado de validación, puntos de prueba, requisitos mecánicos. Todo lo que dependa del módem o del censo, marcado **[PEND]** | G2, esquemático | `avp3alfa/v0.3/08_Shield_MEGA_Requisitos_G2.md` | — |
| 3 | **ADR-002, persistencia del Pico**: flash QSPI con A/B y journal frente a FRAM externa; escritura con XIP, cortes, resistencia, contador `boot`, bajas pendientes. Incluye la **decisión de toolchain del Pico** (Pico SDK o arduino-pico, versiones fijadas) | D5, D9, corrección F | `avp3alfa/v0.3/09_ADR-002_Persistencia_Pico.md` | — |
| 4 | **Diferencias 2.7.3 frente a `lts/integration`** visibles para el cliente (99 commits) | RK-14, DB-7 | `avp3alfa/v0.3/10_Diferencias_2.7.3_vs_LTS.md` | — (lectura del repo) |
| 5 | **PRD mínimo con requisitos medibles**: latencia control → sirena, evento → `SMS_SUBMITTED`, autonomía con batería, tiempo de recuperación del módem, población objetivo | Criterios de aceptación del doc 5 | `avp3alfa/v0.3/11_PRD_Requisitos_Medibles.md` | — |
| 6 | **Auditoría de herencia por módulo** (S1-03 pendiente) | Plan de firmware | `avp3alfa/v0.3/12_Auditoria_Herencia_Modulos.md` | — |
| 7 | **Modelo de amenazas y estrategia de actualización** (MEGA, Pico y protocolo; anti-retroceso; estado seguro de salidas) | Cierre de G1 | `avp3alfa/v0.3/13_Amenazas_Actualizacion.md` | — |
| 8 | **Consolidación v0.3**: índice nuevo que incorpore tus respuestas DB, marque el texto superado de la Entrega 1 (residuos A, B y G de §4) y aplique las decisiones a los docs 2–4 | Lectura sin ambigüedad | `avp3alfa/v0.3/00_Indice_v0.3.md` | — |

Orden sugerido: 1 y 2 primero (el shield es lo último que pediste y el censo lo alimenta), después 3 y 4, y 5 a 8 al final. El paso 8 tiene sentido una vez que hayas respondido las DB.

### Prioridad 2 — Requiere tu autorización, sin hardware

| # | Paso | Aut. | Artefacto |
|---|---|---|---|
| 9 | Crear el repositorio AVP3Alfa con el `AGENTS.md` del doc 6 y la estructura `docs/` | DB-10.1: quién lo crea y si yo puedo hacer commits ahí | Repo con docs v0.3 |
| 10 | EXP-05: compilar el esqueleto del MEGA sin software celular y medir `.data`/`.bss` (sin flashear) | DB-10.2 | Reporte `avr-size` con toolchain fijada; cierra DB-8 |
| 11 | B-01: implementación de referencia del bridge en PC con inyección de errores | DB-3 + repo | Simulador y reporte: sin activaciones duplicadas, resincronización |

### Prioridad 3 — Banco (requiere autorización por bloque y hardware en tus manos)

| # | Paso | Aut. |
|---|---|---|
| 12 | E-01 + C-CL-01: identificar módem, firmware y portadora; continuidad sin alimentar | DB-10.3 (F) |
| 13 | C-CL-02 a C-CL-07 con Telcel: registro, SMS y llamada en LTE, identificación sin `<alpha>` | DB-10.4 (F, C) |
| 14 | E-03, E-04, E-06, E-07: consumo, ráfaga, alimentación parcial, estado de salidas en reset | F, C, L |
| 15 | B-02, B-05, B-06 y RF-P en montaje MEGA + Pico | F, L |

Con el esquemático del shield como meta, el camino crítico [EVAL] es: **censo + DB-2/DB-6 + documentación HAISEN → paquete G2 → E-01/E-03/E-04 → esquemático de ingeniería**. La PCB de ingeniería puede adelantarse cuando potencia, conexiones y footprint estén cerrados (Entrega 1 §8, G6); antes no.

---

## 8. Datos que necesito de ti (no son decisiones)

1. Documentación de SIMCom que cubra A7670G-LABE y el firmware `A110B06A7670M7`; esquemático u hoja de la portadora HAISEN CAT1_A767x.
2. Batería: capacidad (Ah) y edad típica. Sirena: corriente y tipo. Circuito de carga actual.
3. Forma física del MEGA instalado: ¿Arduino MEGA2560 estándar con headers, o placa propia? ¿Hay shields o arnés montados encima? ¿Están accesibles los pines 16–19?
4. Máximo de controles RF por equipo y si todos son de 24 bits, incluidos los de largo alcance y los del CC1101.
5. Si hay entradas cableadas de pánico o sensores en equipos instalados, y por qué pines.
