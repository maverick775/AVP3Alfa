# ADR-002 (AVP3Alfa) — Persistencia de configuración del Pico y toolchain del Pico

- Fecha: 2026-11-30. Versión documental 0.3.
- **Estado: PROPUESTO.** No aprobado, no implementado, no probado. Tamaños y tiempos calculados.
- Resuelve las decisiones D5 (NVM del Pico) y D9 (toolchain del Pico) de la Entrega 1, que la v0.2 dejó sin documento. También cubre el residuo de la corrección F: el contador `boot` del Pico vive en "NVM del Pico", que no estaba definida.
- Etiquetas: **[PROP-LB]** línea base · **[VER]** verificado · **[DIS]** propuesta · **[CALC]** calculado · **[HIP]** hipótesis · **[PEND]** pendiente.

---

## Parte 1 — Persistencia

### Qué tiene que guardar el Pico

Los registros salen de los documentos 2 (§2.3), 3 (§3.5) y 4 (ADR-001).

| Dato | Tamaño estimado [CALC] | Frecuencia de escritura | Consecuencia si se pierde o corrompe |
|---|---|---|---|
| Directorio de contactos: 200 registros × (`contact_id` u16, E.164 en BCD 8 B, rol u8, flags u8, alias opcional 16 B) ≈ 28 B | ≈ 5.6 KB | Altas y bajas (pocas por semana) | Estado D5: se rechaza todo lo entrante |
| Copia maestra de la tabla RF: hasta 218 × (`control_id` u16, A y B 3+3 B, tipo u8, número visible u16, etiqueta 14 B) ≈ 26 B | ≈ 5.7 KB | Altas y bajas de controles | No se puede republicar a la MEGA |
| `control_id` retirados (mapa de bits sobre 4096 IDs) | 512 B | Cada baja | **Un respaldo antiguo podría reactivar un control** (doc. 4) |
| Generación deseada, piso de generación, siguiente `control_id`, siguiente `contact_id` | < 32 B | Cada cambio | Retroceso de generación |
| Bajas RF pendientes de ACK persistente de la MEGA (P1) | ≤ 64 entradas × 8 B = 512 B | Cada baja y cada ACK | **Una baja aceptada se perdería** |
| Contador de arranques `boot` del Pico (dos copias) | 8 B | **Cada arranque** y cada desborde de `ctr` | Reutilización de `op_id` y `sess` |
| Mayor `op_id` aceptado por cada `boot` de la MEGA | 8 B | Cada evento aceptado | Doble notificación de un evento |
| Eventos de alta prioridad aceptados y aún no notificados | ≤ 16 × 24 B ≈ 384 B | Cada evento | Aviso de alarma perdido tras un reinicio del Pico |
| Política de servicio (tiempos de cola, textos fijos no) | < 256 B | Rara | Valores por defecto |

Total de un banco ≈ **13 KB** [CALC]. Con dos bancos (A/B) más la zona de sistema: **≈ 27 KB**.

### Requisitos

1. Una baja aceptada no se pierde por un corte, a ningún nivel de escritura.
2. Un corte durante una escritura deja siempre una generación íntegra; nunca una mezcla.
3. Ninguna escritura detiene la atención del bridge ni del módem más allá de lo que toleran sus buffers.
4. El contador `boot` se escribe en cada arranque durante 36 meses sin acercarse al límite de resistencia del medio.
5. Restaurar un respaldo antiguo no reactiva permisos retirados (doc. 4).
6. La SD nunca es autoridad (Entrega 1, IF-11).

### Opciones

| Opción | Descripción | Evaluación |
|---|---|---|
| N1 | Flash QSPI interna del Pico 2, dos bancos de sectores de 4 KB más un diario | Sin componente extra. Pero cada borrado o programación deja la flash fuera del espacio ejecutable: los dos núcleos deben ejecutar desde RAM o detenerse durante el borrado de un sector (decenas de ms típicos, hasta cientos en el peor caso según las hojas de flash serie; valor exacto por citar con la hoja del chip de flash de la placa). Una FIFO UART del RP2350 de 32 bytes se llena en ≈ 2.8 ms a 115 200 bps [CALC], así que sin DMA a RAM se pierden bytes del bridge o del módem. El contador de arranques necesita nivelación de desgaste. Un corte durante el borrado destruye el sector completo |
| **N2** | **FRAM SPI externa en el shield para todo lo mutable; la flash solo para el firmware** | **Propuesta.** Escritura byte a byte sin borrado, a la velocidad del bus SPI: no hay ventana de varios ms y no se toca el XIP. La resistencia nominal de las FRAM de estas familias es del orden de 10¹³–10¹⁴ ciclos por byte (por citar con la hoja del componente elegido), lo que vuelve irrelevante el contador de arranques. Un corte solo afecta a los bytes en vuelo |
| N3 | EEPROM I²C/SPI externa | Escritura por páginas con ciclo de ~5 ms y ~10⁶ ciclos: mejor que la flash interna, peor que la FRAM en tiempos y resistencia |
| N4 | microSD como almacenamiento principal | Descartada: extraíble, fallos de tarjeta y la regla de "nunca autoridad" |

### Decisión propuesta (N2)

- **Componente:** FRAM SPI de 3.3 V. Como un banco ronda 13 KB y hacen falta dos, se propone **64 KB (512 Kbit)** para dejar margen a crecer. Uno de 32 KB entra con poco margen (≈ 27 KB [CALC]). Candidatos, a confirmar con su hoja de datos vigente: familias MB85RS (RAMXEED/Fujitsu) y FM25V / CY15B (Infineon). Se conecta al SPI0 del Pico (documento 8, IF-10). El documento 8 ya refleja este tamaño.
- **Distribución:**

| Zona | Tamaño | Contenido |
|---|---|---|
| Sistema | 256 B | `boot` (dos copias con CRC), piso de generación (dos copias), versión de esquema, contador de fallos de FRAM |
| Diario corto | 1 KB | Bajas pendientes y altas en curso; cada entrada con secuencia y CRC |
| Banco A | ≈ 16 KB | Cabecera (`magic`, `schema`, `gen`, longitudes, CRC32) + directorio + tabla RF maestra + retirados + política |
| Banco B | ≈ 16 KB | Igual |
| Cola persistente de eventos | 1 KB | Eventos aceptados (`EVT_ACCEPTED`) y no notificados |
| Reserva | resto | Crecimiento y registro de diagnóstico acotado |

- **Transacción de configuración** (mismo patrón que ADR-001 en la MEGA): escribir la imagen completa en el banco inactivo → releer y verificar el CRC32 → escribir la cabecera con la generación nueva (punto de compromiso) → actualizar el piso. Al arrancar gana el banco íntegro de mayor generación que no sea inferior al piso.
- **Baja de un contacto:** efectiva en RAM al instante y comprometida en FRAM antes de confirmar al administrador (doc. 2 §2.6).
- **Baja de un control (P1, [PROP-LB]):** se anota primero en el diario como `BAJA_PENDIENTE` y luego se comprometen la tabla maestra y el mapa de retirados. La entrada del diario se borra solo al recibir `RSP(PERSISTED)` de la MEGA con una generación igual o mayor.
- **Contador `boot`:** se incrementa y se compromete en FRAM **antes** de emitir el primer `HELLO`. Si la FRAM no responde, el Pico arranca con `SERVICE_REQUIRED`, no emite `op_id` (doc. 3 §3.5) y queda en D5.
- **Sin FRAM o FRAM corrupta en ambos bancos:** estado D5 del contrato. **No** hay una copia silenciosa de reserva en la flash: tener dos autoridades es justo lo que este diseño evita. La restauración se hace por el procedimiento de servicio, que crea una generación nueva sin reactivar retirados.
- **Batería baja:** el Pico no inicia transacciones de configuración por debajo del umbral de `12V_SENSE` que fije la prueba E-10. Las escrituras del diario y del contador sí se permiten, porque son de pocos bytes.
- **Integridad, no autenticidad:** los CRC detectan corrupción accidental. La autenticidad de importaciones externas queda para el modelo de amenazas. Hasta entonces, solo por el puerto de servicio con presencia física (doc. 4).

### Pruebas que validan esta parte

| ID | Prueba | Criterio |
|---|---|---|
| P-NV-01 | Corte de alimentación del Pico en cada paso de la transacción (inyección en host y luego en banco) | Siempre arranca con una generación íntegra |
| P-NV-02 | Corte entre la aceptación de una baja RF y su ACK de la MEGA | La baja sigue pendiente tras el arranque y se reintenta |
| P-NV-03 | Corrupción inyectada en un banco y luego en ambos | Primer caso: usa el otro. Segundo caso: D5 con indicación |
| P-NV-04 | FRAM desconectada | D5, `SERVICE_REQUIRED`; la MEGA sigue operando local (P1) |
| P-NV-05 | Importar un respaldo anterior a una baja | El control retirado no vuelve |
| P-NV-06 | 10⁶ arranques simulados en host sobre el modelo de FRAM | Sin reutilización de `boot` |

---

## Parte 2 — Toolchain y modelo de ejecución del Pico

### Opciones

| Opción | Hechos | Evaluación |
|---|---|---|
| **T1 — Raspberry Pi Pico SDK (C/C++, CMake)** | SDK oficial; soporta RP2350 desde la serie 2.x [HIP: confirmar la versión y el tag exacto al crear el repo] | **Propuesta.** Control directo de DMA, UART, watchdog, flash y relojes, sin capas ocultas que asignen memoria. Build reproducible con CMake y el tag del SDK fijado como submódulo |
| T2 — arduino-pico (core de Earle Philhower) con Arduino IDE o `arduino-cli` | Soporta RP2350 en versiones recientes [HIP: confirmar]. La plataforma oficial de PlatformIO no lo incluye; requiere la plataforma de maxgerhardt (Entrega 1 §3) | Desarrollo más rápido y familiar para el equipo. Pero mete capas (`String`, `Serial` con buffers propios, asignaciones de librerías) que hay que auditar una por una para cumplir la política de memoria |
| T3 — Pico SDK + FreeRTOS SMP | — | Reserva. Solo si el modelo cooperativo no alcanza los tiempos medidos. Añade pilas por tarea y otra superficie de fallos |
| T4 — Rust (embassy / rp-hal) | — | Fuera de alcance: el equipo y el código heredado son C/C++ |

### Decisión propuesta

- **T1, Pico SDK** con el tag fijado en el repositorio y `arm-none-eabi-gcc` de versión fijada y registrada en cada build (misma disciplina que la MEGA: `arduino-cli` 1.5.1, `arduino:avr` 1.8.8, `avr-gcc` 7.3.0).
- **Sin TinyGSM:** la capa AT se escribe para el A7670G y se audita contra su manual (instrucción original del propietario, §6). Así se controla el manejo de URC (`RING`, `+CLIP`, `+CMTI`), que es la única vía de detección porque la portadora no expone RI (documento 8 §8.2).
- **Modelo de ejecución:**
  - Núcleo 0: lazo principal cooperativo con máquinas de estado (bridge, módem, directorio, notificaciones). Ninguna espera bloqueante.
  - UART del bridge y del módem por **DMA a buffers circulares en RAM**, para no perder bytes durante cualquier tramo largo.
  - Núcleo 1: sin uso en la primera entrega. No se reserva para el watchdog (instrucción original del propietario, §9).
  - Watchdog de hardware alimentado solo cuando las máquinas de estado críticas reportan progreso en la misma vuelta.
- **Política de memoria:** todo se asigna estáticamente o en la inicialización. Después de `init` se activa una bandera que hace que `malloc`, `new` y `realloc` terminen en un fallo controlado (registro + reinicio contado). Cada build reporta el uso estático de RAM y la marca de agua de la pila.
- **Depuración:** USB CDC para la consola de servicio y SWD (3 pines) para depurar y recuperar. Ninguno es necesario para operar.

### Pruebas

| ID | Prueba | Criterio |
|---|---|---|
| P-TC-01 | Build limpio en una máquina nueva desde el tag | Binario idéntico en bytes, o diferencia explicada |
| P-TC-02 | Intento de `malloc` después de `init` (build de prueba) | Fallo controlado y registrado |
| P-TC-03 | Ráfaga del módem y del bridge mientras se escribe la FRAM | Cero bytes perdidos en los contadores de UART |

## Pendientes

1. Confirmar el tag del Pico SDK y la versión de la toolchain al crear el repositorio (requiere que Erick lo cree, DB-10.1).
2. Elegir la referencia exacta de FRAM con su hoja de datos vigente (32 KB o 64 KB).
3. Umbral de batería baja para transacciones (E-10).
4. Modelo de amenazas para importaciones y canal de servicio.
