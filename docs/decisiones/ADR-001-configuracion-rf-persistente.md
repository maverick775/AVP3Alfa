# ADR-001 (AVP3Alfa) — Configuración RF persistente en el MEGA

- Fecha: 2026-11-17. Versión documental 0.2.
- **Estado: PROPUESTO.** No aprobado, no implementado, no probado. Las capacidades y tiempos son calculados.
- Decide: dónde vive la tabla de controles RF que el MEGA usa para validar, cómo se actualiza sin recompilar y cómo se comporta ante cortes y revocaciones.
- No decide: el máximo de controles (**pendiente**, no se equipara a los 200 contactos), ni la política de bajas durante aislamiento (DB-1, documento 2 §2.6).

## Contexto

Hechos verificados en la referencia (`AVP-2SIM` `lts/integration` @ `9a801248c583de0d9d39952fab356ac4e8277643`):

- El catálogo de controles es un arreglo `PROGMEM` en `examples/Programacion/AVP2_7/controles.h`, compilado por cliente. Registro: `codigoA` y `codigoB` `uint32_t`, etiqueta de 14 B, tipo de 1 B. La plantilla versionada está vacía.
- La búsqueda es lineal y el índice es `uint8_t` (`getRCControl(uint8_t idx, …)`), así que el código actual no puede direccionar más de 255 controles.
- Solo se aceptan tramas RF de 24 bits (`RC_LEN 24`), aunque los códigos se guardan en 32 bits.
- El firmware de referencia **no usa la EEPROM interna** (sin `EEPROM.h` ni `eeprom_*` en `src/`). Los 4096 B del ATmega2560 están libres, salvo que algún equipo de campo tenga datos antiguos de otra versión; al no leerse, no importan.
- Existe herramienta de conversión de controles heredados en `tools/rc/` (no auditada en esta revisión).

Requisitos del propietario: administrar controles sin recompilar; el RF debe funcionar sin Pico; una baja no debe sobrevivir indefinidamente; restaurar un respaldo no debe resucitar permisos en silencio; CRC no autentica.

### Relación con el ADR histórico E.164

`docs/adr/ADR-EEPROM-E164-auth-mirror.md` del repositorio LTS **no se reutiliza como implementación**. Es un diseño sin banco ejecutado (lo dice su propio encabezado), trata otra tabla (números de contactos regulares, no controles RF) y arrastra reglas de higiene de alias que AVP3Alfa retira. Lo único que comparte con este ADR es la idea general de dos copias; el formato, las reglas y las pruebas de aquí se definen desde cero.

## Opciones consideradas

| Opción | Descripción | Resultado |
|---|---|---|
| O1 | Mantener `controles.h` compilado por cliente | Descartada: contradice el objetivo de no recompilar |
| O2 | Tabla solo en el Pico; el MEGA consulta cada código recibido | Descartada: el RF dejaría de funcionar sin Pico |
| O3 | Tabla en el Pico y copia en RAM del MEGA | Descartada: consume SRAM del MEGA y se pierde en cada reinicio |
| O4 | Huellas o hashes truncados de los códigos en el MEGA | Descartada: prohibido autorizar por hash truncado |
| **O5** | **Tabla completa en la EEPROM interna del MEGA, dos bancos, con generación** | **Propuesta**, si el máximo de controles cabe (ver capacidad) |
| O6 | Igual que O5 en una memoria no volátil externa conectada al MEGA (FRAM o EEPROM I2C/SPI en la placa nueva) | Alternativa si el máximo no cabe en O5. Añade componente, cableado al MEGA instalado y un modo de fallo nuevo |
| O7 | Un banco más un diario de cambios | Reserva: más capacidad en la EEPROM interna a cambio de lógica de recuperación más compleja |

## Decisión propuesta (O5)

### Registro en el MEGA

El MEGA guarda solo lo que necesita para validar. Las etiquetas viven en el Pico.

| Campo | Tipo | Nota |
|---|---|---|
| `control_id` | u16 | Identificador estable asignado por el Pico. **No es un índice** y no se reutiliza tras una baja |
| `code_a` | u24 o u32 | Código del botón A |
| `code_b` | u24 o u32 | Código del botón B; valor reservado para "sin botón B" |
| `kind` | u8 | Tipo de control (llavero, largo alcance) |

Tamaño: 9 B con códigos de 24 bits, 11 B con 32 bits. La elección entre 24 y 32 bits depende de confirmar que **todos** los controles de campo, incluidos los de largo alcance y los recibidos por CC1101, son de 24 bits (censo).

### Distribución de la EEPROM

| Zona | Tamaño | Contenido |
|---|---|---|
| Sistema | 64 B | Contador de arranques (dos copias con verificación), piso de generación (dos copias), versión de esquema |
| Política | 2 × 32 B | Duración de alarma, perfil de sirena, `regularCanEmergency`, `controlAbEmergency`; dos bancos con generación propia |
| Banco RF A | 1984 B | Cabecera de 16 B + registros |
| Banco RF B | 1984 B | Igual |

Cabecera de banco (16 B): `magic` u16, `schema` u8, `flags` u8, `gen` u32, `count` u16, `len` u16, `crc32` u32 sobre cabecera y registros.

### Capacidad (calculada)

Con (1984 − 16) = 1968 B útiles por banco:

| Registro | Controles máximos por banco |
|---|---|
| 9 B (códigos de 24 bits) | 218 |
| 11 B (códigos de 32 bits) | 178 |

Estas cifras son el **techo de esta opción**, no el requisito. Si el máximo real de controles por equipo supera el techo, hay que pasar a O6 u O7. Es la decisión bloqueante DB-2.

### Búsqueda

Lineal sobre la EEPROM, sin copia en RAM. Leer la EEPROM interna es rápido frente a la duración de una trama RF; el tiempo total para el techo de registros debe medirse (prueba RF-P-07), junto con su efecto sobre la ventana en la que la recepción RF está deshabilitada durante `handleRemote()`.

### Actualización (transacción)

Mensajes `CFG_*` del documento 3. La imagen siempre es **completa** (no hay deltas en v0.2).

1. `CFG_BEGIN(gen, base_gen, count, total_len, crc32)`. El MEGA rechaza si `gen` no es mayor que la activa, si `gen` es menor que el piso, si `count` excede la capacidad o si el esquema no es soportado.
2. El MEGA invalida la cabecera del banco **inactivo**.
3. `CFG_CHUNK` sucesivos escriben los registros en el banco inactivo. La escritura es cooperativa: un byte por pasada del lazo principal, de modo que RF, sirena y watchdog siguen atendidos. Tiempo de escritura de un banco completo: del orden de 6.5 s más el transporte (calculado con el tiempo típico de escritura por byte de la hoja de datos del ATmega2560, valor por citar con versión).
4. `CFG_COMMIT(gen, crc32)`. El MEGA relee el banco inactivo completo, calcula el CRC32 y lo compara. Solo si coincide escribe la cabecera con `gen`: ese es el punto de compromiso.
5. El MEGA relee la cabecera, actualiza el piso de generación, cambia a ese banco y responde `RSP(PERSISTED, gen, rf_fp)`. Hasta este mensaje, para el Pico la generación nueva **no está activa**.

Cortes de energía:

| Momento del corte | Estado al arrancar |
|---|---|
| Antes del paso 4 | Banco inactivo sin cabecera válida; sigue la generación anterior. El Pico repite la transacción |
| Durante la escritura de la cabecera | Cabecera incoherente con su CRC → banco inválido; sigue la anterior |
| Después de la cabecera, antes de actualizar el piso | Dos bancos válidos; gana la generación mayor. El piso se actualiza al arrancar |
| Después del paso 5, sin que llegue la respuesta | El MEGA ya usa la nueva. El Pico pregunta con `CFG_INFO_GET` o repite el commit, que el MEGA responde de forma idempotente |

### Regla contra la resurrección de permisos

- El **piso de generación** es la mayor generación que el MEGA ha activado. Un banco con generación inferior al piso no se usa nunca.
- Consecuencia: si el banco activo se corrompe más adelante, el banco anterior (que puede contener un control ya dado de baja) no se reactiva en silencio. El MEGA queda en "sin tabla RF válida": no acepta controles, emite `EVT_FAULT`, lo indica localmente y el Pico republica en cuanto puede.
- Este punto tiene el mismo dilema que la política de bajas: disponibilidad frente a revocación. La alternativa es reactivar el banco anterior con aviso de falla. La regla que elijas en DB-1 debe aplicarse aquí de forma coherente.
- El Pico nunca publica una generación menor o igual a una ya confirmada. Importar un respaldo antiguo en el Pico produce una generación **nueva**, y las bajas posteriores al respaldo se conservan mediante la lista de `control_id` retirados, que no se borra.

### Sustituciones en campo

| Caso | Comportamiento propuesto |
|---|---|
| Pico nuevo con MEGA existente | El Pico nuevo desconoce la generación. Lee `CFG_INFO_GET`, y cualquier publicación usa una generación mayor que la del MEGA. No puede leer los códigos del MEGA: la tabla se restaura desde el respaldo del servicio |
| MEGA nuevo o EEPROM borrada con Pico existente | Generación 0 y sin tabla: no acepta controles hasta que el Pico publica |
| Ambos nuevos | Importación completa por el procedimiento de instalación |

No se define lectura de códigos desde el MEGA hacia el Pico: evita que el bridge sirva para extraer la tabla.

### Integridad y autenticidad

- CRC32 detecta corrupción accidental. **No autentica.** Dentro del equipo, la autoridad sobre la tabla la tiene el Pico por estar cableado al MEGA.
- La autenticidad de una importación externa (archivo, herramienta de servicio, futuro canal web) es responsabilidad del Pico y queda para el modelo de amenazas. Hasta que exista, las importaciones solo se aceptan por el puerto de servicio con presencia física.

### Numeración visible

Hoy los avisos dicen "control remoto N (etiqueta)" y el comando `control N` consulta por índice del arreglo. Con identificadores estables, el número visible puede dejar de coincidir con la posición. Propuesta: el Pico mantiene un número visible por control, fijado en la migración con el índice actual, y no lo reasigna. Es un comportamiento visible para el cliente y requiere tu aprobación (DB-7).

## Consecuencias

A favor:
- El RF funciona sin Pico y sin consumir SRAM permanente apreciable en el MEGA.
- Altas y bajas sin recompilar ni reflashear el MEGA.
- Cada cambio tiene generación, confirmación persistente y comportamiento definido ante cortes.

En contra:
- Capacidad limitada por la EEPROM interna (techo calculado arriba).
- Un cambio reescribe un banco completo: varios segundos durante los que la tabla anterior sigue vigente.
- Desgaste: cada cambio escribe en un banco. Con escritura solo de bytes que cambian y alternancia de bancos, el límite nominal de 100 000 ciclos por celda queda lejos del uso previsto; debe confirmarse con el número de cambios esperado por equipo.
- La política de bajas en aislamiento sigue abierta (DB-1).

## Pruebas que validan este ADR

Ver documento 5, bloque RF-P. Las mínimas: corte de energía en cada paso de la transacción, corrupción inyectada de un banco, generación menor o repetida, capacidad máxima, recepción RF durante la escritura, restauración de respaldo antiguo en el Pico.

## Pendientes

1. Máximo de controles por equipo (DB-2).
2. Confirmar 24 bits para todos los controles de campo.
3. Política de bajas en aislamiento y regla ante banco corrupto (DB-1).
4. Numeración visible (DB-7).
5. Procedimiento y herramienta de migración desde `controles.h` de cada cliente.
