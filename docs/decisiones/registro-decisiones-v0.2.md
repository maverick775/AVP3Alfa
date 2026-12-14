# AVP3Alfa — Revisión documental v0.2: índice, decisiones registradas y decisiones bloqueantes

- Fecha: 2026-11-17. Base: Entrega 1 (v0.1), aceptada por el propietario como base de planificación.
- Trabajo de solo lectura. No se modificó el LTS, no se publicó nada en GitHub, no se compiló, flasheó, fabricó, activaron cargas ni se enviaron comunicaciones.
- Referencia de comportamiento: `maverick775/AVP-2SIM` `lts/integration` @ `9a801248c583de0d9d39952fab356ac4e8277643` (confirmado con `git ls-remote` el 2026-11-17), gitlink `src/lib/AVPxGPRS_SIM900` @ `d5d9e4cfaf142175cd879a54cdc1f12a782e5ee0`.

## Documentos de esta revisión

| # | Documento | Contenido |
|---|---|---|
| 1 | `01_Matriz_Funcional_Clasico_v0.2.md` | Comportamiento del clásico por función, con evidencia y destino propuesto |
| 2 | `02_Contrato_MEGA_Pico_Operacion_Degradada_v0.2.md` | Quién decide y ejecuta; estados degradados; las dos políticas de baja |
| 3 | `03_Bridge_MEGA_Pico_Especificacion_v0.2.md` | Protocolo v0.2: trama, identificadores, confirmaciones, deduplicación |
| 4 | `04_ADR-001_Configuracion_RF_Persistente_v0.2.md` | Tabla RF en el MEGA (estado PROPUESTO) |
| 5 | `05_Matriz_Pruebas_Celulares_Electricas_v0.2.md` | Plan de pruebas; ninguna ejecutada |
| 6 | `06_AGENTS_md_Propuesta_AVP3Alfa_v0.2.md` | Propuesta de `AGENTS.md` para el repositorio nuevo |

## Decisiones del propietario registradas (2026-11-17)

| ID | Decisión | Efecto en los documentos |
|---|---|---|
| DP-01 | Repositorio nuevo AVP3Alfa, separado del LTS | Doc. 6; ninguna ruta de trabajo en el LTS |
| DP-02 | Referencia de comportamiento: `lts/integration` por SHA completo y gitlink | Encabezado de cada documento |
| DP-03 | Se reutiliza el MEGA instalado para entradas, salidas y RF | Doc. 2 y 4; el bridge debe usar pines accesibles en las placas de campo |
| DP-04 | Pico 2 como coprocesador; opción A como arquitectura recomendada | Doc. 2 |
| DP-05 | Llamadas solo para identificación y disparo; sin audio | Doc. 1 (CALL-01); la interfaz de audio sale del diseño |
| DP-06 | 200 contactos en total; máximo de controles pendiente | Doc. 4: capacidad como techo calculado, no como requisito |
| DP-07 | Roles locales `*`, `#`, `!` y regular | Doc. 1 (ROL) |
| DP-08 | Telcel para servicios clásicos; Emnify como objetivo de datos | Doc. 5: bloques separados; concurrencia pendiente |
| DP-09 | Prioridad: funcionamiento local estable | Principio 5 del contrato |
| DP-10 | Fuente nominal 12 V / 5 A; batería de plomo-ácido de 12 V. Pendientes: Ah, consumo de sirena, circuito de carga | Doc. 5 §5.0 y bloque E |
| DP-11 | Objetivo de 10 minutos para que una baja de control sea efectiva | Doc. 2 §2.6: cumplible con enlace sano; en aislamiento depende de DB-1 |

## Correcciones obligatorias: dónde quedaron aplicadas

| Corrección | Aplicación |
|---|---|
| A. No equiparar 200 contactos con 200 controles | Doc. 4: el máximo de controles es pendiente; la capacidad (218 o 178 por banco, calculada) es el techo de una opción. Se retira el cálculo "200 controles × 9 B" de la Entrega 1 §4 |
| B. Baja de 10 min no resuelta en aislamiento; dos políticas | Doc. 2 §2.6: P1 y P2 con sus consecuencias, sin selección. Se retira la mención a "controles permanentes" de la Entrega 1 |
| C. No reutilizar el ADR histórico E.164 | Doc. 4, sección "Relación con el ADR histórico": no se usa como implementación |
| D. Concurrencia Telcel + Emnify pendiente; validaciones separadas | Doc. 5: C-CL (Telcel), C-DAT (un perfil cada vez), C-DUAL (pendiente). Doc. 2 §2.8 |
| E. `SMS_SUBMITTED` en lugar de `DELIVERED`; cuatro niveles | Doc. 3 §3.4 |
| F. Identificadores separados; wraparound, reinicio, deduplicación | Doc. 3 §3.5, §3.9, §3.10 |
| G. Valores eléctricos no finales | Doc. 5 §5.0: tabla de valores provisionales con su fuente y límite de validez |
| H. Propuesta de `AGENTS.md` sin tocar el LTS | Doc. 6 |
| I. Cifras de trayectoria | Ver nota siguiente |

**Nota sobre cifras de trayectoria.** "Más de 20 años" y "750+ sistemas" son una declaración del propietario sobre la empresa y el producto. No equivalen a años de validación del firmware actual (el repositorio inicia en agosto de 2024) ni a una población de instalaciones auditada. No se usan para dimensionar el retrofit ni como evidencia de madurez del código; la población objetivo sale del censo.

## Partes de la Entrega 1 que esta revisión sustituye

- §4.D (resumen del bridge v0): sustituido por el documento 3.
- §4.E, párrafo "Propuesta para RF y permisos": sustituido por los documentos 2 §2.6 y 4.
- Fila de EEPROM del MEGA en §6.2 y decisión D6 (`T_max`): sustituidas por DB-1 y DB-2.
- El resto de la Entrega 1 sigue vigente como contexto.

---

## Decisiones bloqueantes

Cada una indica qué detiene, las opciones y qué necesito de ti. No hay más preguntas abiertas que estas.

### DB-1 — Política de bajas RF en aislamiento
- **Detiene:** contrato MEGA–Pico, ADR-001, mensaje `HEARTBEAT` (`lease_s`), pruebas RF-P-02 y RF-P-05, textos de respuesta de baja.
- **Opciones:** P1, continuidad con baja pendiente hasta ACK persistente del MEGA. P2, vigencia renovable de 10 min o menos, con pérdida de todos los controles si el Pico o el bridge fallan.
- **Incluye:** qué hace el MEGA si su banco activo se corrompe: quedarse sin tabla RF o reactivar la generación anterior con aviso.
- **Necesito:** P1 o P2, y la regla ante banco corrupto.

### DB-2 — Máximo de controles RF y ancho de código
- **Detiene:** elección entre EEPROM interna del MEGA (techo calculado de 218 controles con códigos de 24 bits, 178 con 32 bits) y memoria externa en la placa nueva; por tanto, esquemático.
- **Necesito:** el máximo de controles por equipo que debe soportarse y confirmación de si todos los controles de campo, incluidos los de largo alcance, son de 24 bits.

### DB-3 — Formato del bridge
- **Detiene:** implementación de referencia en simulación (prueba B-01).
- **Opciones:** binario con COBS y CRC-16 (propuesto) o JSON acotado.
- **Necesito:** aprobación del binario o indicación contraria.

### DB-4 — Comando de alarma pendiente cuando el MEGA se reinicia
- **Detiene:** regla de frescura del bridge (doc. 3 §3.9).
- **Opciones:** (a) no reemitir nunca e informar al solicitante; (b) reemitir una vez si la petición es reciente.
- **Necesito:** (a) o (b).

### DB-5 — Indicación local de estado degradado
- **Detiene:** contrato §2.4 y, si hace falta un indicador nuevo, esquemático.
- **Hecho:** hoy la única señal local es la sirena con sus beeps.
- **Necesito:** si aceptas un patrón de beeps para "sin comunicaciones" o "controles deshabilitados", o si quieres un indicador luminoso en la placa nueva.

### DB-6 — Entradas cableadas de pánico o sensores
- **Detiene:** matriz funcional, mapa de interfaces, esquemático.
- **Hecho:** el código de referencia solo lee RING y el pin de suministro; no hay entradas de pánico ni de sensores.
- **Necesito:** si existen en los equipos instalados (y por qué pines), o si son una función nueva de AVP3Alfa.

### DB-7 — Cambios visibles para el cliente
- **Detiene:** matriz funcional aprobada y textos del Pico.
- **Necesito sí o no en cada uno:** (1) conservar los límites 5 admins, 3 alarmas vinculadas, 2 soporte; (2) `reset` solo para ADMIN y qué reinicia; (3) nuevo significado de `actualiza`; (4) conservar el número visible de cada control tras la migración.

### DB-8 — Regla de SRAM del MEGA en AVP3Alfa
- **Detiene:** aceptación del bridge en el MEGA (estimado ~330 B, calculado).
- **Propuesta:** medir contra un build del MEGA sin software celular; exigir `min_ever` ≥ 600 B y SRAM estática no mayor que la de referencia (6116 B).
- **Necesito:** aprobar esa regla o mantener el delta de 100 B contra el binario actual.

### DB-9 — Arquitectura Telcel + Emnify
- **Detiene:** bloque C-DUAL, número de ranuras SIM, posible segundo módem, modelo de coste. **No** detiene la validación clásica con Telcel.
- **Opciones:** U1 solo Telcel en la primera entrega; U2 un módem con dos SIM y conmutación; U3 dos módems.
- **Necesito:** confirmar que la primera entrega puede validarse con U1 y dejar U2/U3 para después de tener la documentación del SKU y la portadora.

### DB-10 — Autorizaciones para el siguiente paso
- **Detiene:** todo lo que no sea papel.
- **Necesito, por separado:** (1) crear el repositorio AVP3Alfa y quién lo crea; (2) compilar ahí un esqueleto del MEGA para medir SRAM, sin flashear; (3) el bloque de banco E-01 y C-CL-01, que es identificar módem y portadora sin enviar comunicaciones; (4) el bloque C-CL-02 a C-CL-07, que sí genera SMS y llamadas con la SIM Telcel.

### Datos que debes aportar (no son decisiones)
- Documentación de SIMCom que cubra A7670G-LABE y el firmware `A110B06A7670M7`, y el esquemático u hoja de la portadora HAISEN.
- Capacidad de la batería (Ah), corriente de la sirena y descripción del circuito de carga.
- Si los pines 16–19 del MEGA (Serial1 y Serial2) están accesibles en las placas instaladas.
