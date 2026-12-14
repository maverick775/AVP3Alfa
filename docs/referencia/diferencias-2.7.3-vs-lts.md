# AVP3Alfa v0.3 — 10. Diferencias de comportamiento: 2.7.3 (campo) frente a `lts/integration` (referencia)

- Fecha: 2026-11-30. Estado: inventario de solo lectura.
- `main` = tag `2.7.3` @ `33ba37aae72eb5794e3bba035b914f7016dfe4a7` (baseline de campo según `AGENTS.md` del LTS: 2.7.2/2.7.3). `lts/integration` @ `9a801248c583de0d9d39952fab356ac4e8277643`. La base común es `main` mismo: `lts/integration` = `main` + **99 commits** [VER, `git rev-list --count`]. En `src/` cambian 31 archivos (+3111 / −238 líneas).
- Por qué importa: AVP3Alfa toma `lts/integration` como referencia de comportamiento (DP-02), pero los clientes tienen 2.7.2/2.7.3. Todo lo que está en esta tabla lo van a ver como **novedad** el día del retrofit, aunque AVP3Alfa no lo invente.
- Método: lectura de los mensajes de commit y de los diffs de los commits funcionales. **No** es una auditoría línea por línea de los 31 archivos. Las filas marcadas "Visible" se clasificaron por juicio propio a partir del mensaje y del diff del commit.
- Etiquetas: **[VER]** verificado en commit · **[EVAL]** clasificación propia.

## 10.1 Cambios visibles para el cliente

| # | Cambio | Commit(s) [VER] | Qué nota el cliente | Tratamiento en AVP3Alfa [EVAL] |
|---|---|---|---|---|
| V-01 | **Cooldown de rearme** 1 → 3 → 5 min; se reinicia tras 10 min de inactividad; tope de 10 min por episodio | `257658f` (2026-09-17) | Un segundo disparo seguido puede ser rechazado: beep único si es por RF, SMS de "espera" si es por SMS o llamada | Se mantiene en la MEGA (doc. 1 SIR-03). Comunicarlo en la migración |
| V-02 | `estado` responde **EN ESPERA** en lugar de ARMADO durante el cooldown | `257658f`, `457cd7a` | Texto nuevo en `estado` | Mantener el texto aprobado (catálogo A12/E01b, aprobado por el propietario el 2026-09-17 según el commit) |
| V-03 | Bypass del cooldown: ADMIN por SMS o llamada, SYSTEM solo por SMS | `960441e` (ARC-REFINE-01) | Un admin siempre puede reactivar | Mantener; el MEGA decide (doc. 2 principio 1) |
| V-04 | Perfiles de sirena seleccionables (LEGACY / SINGLE_TONE) | `6c80695`, `acbd99e` | Puede cambiar el sonido si el instalador elige SINGLE_TONE | Pasa a configuración persistente (doc. 1 SIR-01/02) |
| V-05 | Patrón de EMERGENCY **ST-A2**: 10 pasos, ciclo de 9.5 s (5 s + 5 × (500 ms de silencio + cuatro pulsos de 500 ms)) | `c21a1f8` | Ritmo de sirena distinto al de 2.7.3 | Hay que decidir si AVP3Alfa conserva ST-A2 o el patrón de 2.7.3. Es comportamiento audible; se añade a DB-7 |
| V-06 | Pausa de WARNING fijada en 1520 ms | `f13e87c` | Ritmo del modo alerta | Igual que V-05 |
| V-07 | Duraciones por perfil (SHORT / DEFAULT / LONG) y bandera `REGULAR_CAN_EMERGENCY` (de fábrica 1) | `17d1056`, `400b977` | Si un instalador usó la bandera en 0, un regular activa WARNING en vez de EMERGENCY | Pasa a política persistente en la MEGA (doc. 2 §2.3) |
| V-08 | **Reintento de identificación de llamada**: si falla la identidad, no cuelga y reintenta `+CLCC` hasta 2 veces en 6 s | `f10db3e` (CALL-CID-RETRY-01) | La llamada puede tardar más en colgarse; un SMS puede esperar hasta 6 s | Reimplementar en el Pico con URC (doc. 1 CALL-08); medir en C-CL-05 |
| V-09 | Alta de contactos: valida largo del alias y que empiece con letra antes de escribir en la SIM | `b526941` | Algunos `agrega`/`vincula` antes aceptados ahora se rechazan | En AVP3Alfa el alias deja de ser mecanismo de rol. Definir reglas de alias propias |
| V-10 | Autorización de REGULAR por SMS y llamada con verificación `CPBF` y comparación de números | `ac3c6a9`, `b0c1310` | Rechazos de regulares que antes pasaban (o al revés), según el alias en la SIM | **No se porta** (ver 10.3) |
| V-11 | Nombre del ADMIN en avisos: si `<alpha>` llega sucio tras `CFUN`, usa el nombre guardado o "???" | `0b21000` | Texto de aviso | El Pico toma el nombre de su directorio, no de `<alpha>` |

## 10.2 Cambios internos (no visibles, relevantes como lecciones)

| # | Cambio | Commit(s) [VER] | Lección para AVP3Alfa |
|---|---|---|---|
| I-01 | Comparaciones de `millis()` seguras ante desborde | `a1bc2aa` | Regla general en MEGA y Pico: tiempo monotónico con aritmética de desborde |
| I-02 | Cola de SMS: un P0 congelado cede el turno tras 120 s de AT muerto | `55b8a33`, `2fb5b22` | La cola del Pico necesita una regla equivalente de cabeza bloqueada |
| I-03 | Retención contra `CFUN` prematuro por facturación | `db40363` | La recuperación del módem no debe reiniciar la radio en medio de un envío |
| I-04 | Verificación de la configuración de SMS tras reinicio de radio | `d5b34e3` | Coincide con C-CL-14: el Pico reaplica la configuración tras cada reinicio del módem |
| I-05 | Captura AT: entregar la línea del token, no la anterior | `5fc70ad` | Pruebas host del parser AT del Pico con capturas reales |
| I-06 | Reintento de lectura de slot prioritario con nombre vacío | `a7dc7b0` | Otro síntoma de `<alpha>` poco fiable |
| I-07 | Sirenas: arranque de Timer1 desde cero y protección del TOV1 | `918d305`, `ffb1ba0`, `47f4a54` | El código de sirena de `lts/integration` es el que se conserva en la MEGA |
| I-08 | Buffer de `debugPrint` de 80 a 72 B; piso operativo de pila de 500 B | `a2ce220`, `149c04a` | Coincide con la regla de SRAM de DB-8 |

## 10.3 Hallazgo de seguridad: la LTS compara números por los últimos 10 dígitos

[VER] `src/CommonTypes.h:358-372`, `numerosCoincidenE164()`: extrae los dígitos de los dos números y compara **solo los últimos 10**. El campo TON/NPI se ignora (`(void)tonNpiCpbf`, con el comentario "match = sufijo 10"). Se usa en `src/phoneBook/ContactManager.cpp:783` para autorizar regulares.

- En México el número nacional tiene 10 dígitos, así que dentro del país equivale a comparar el número completo. Pero un número extranjero con los mismos 10 últimos dígitos también coincidiría, y no se verifica el prefijo de país.
- La instrucción original del propietario prohíbe autorizar por sufijo telefónico (§10). AVP3Alfa ya lo resuelve por diseño: autorización por **E.164 completo** normalizado (`+52` + 10 dígitos) en el directorio del Pico (doc. 1 ROL-04, doc. 6). Esta función **no se porta**.
- Para la LTS es un riesgo conocido de bajo impacto en territorio nacional. No propongo tocar la LTS (fuera de alcance y sin autorización). Si quieres, lo registro como deuda en el repositorio LTS cuando lo autorices.

## 10.4 Correcciones a documentos anteriores

1. Doc. 1 §1.8.4 dice que `lts/integration` "incluye cooldown de rearme, perfiles de sirena en ejecución y `control`". El comando `control` **ya existe en 2.7.3** (`src/smsHandler/AVP-2KW.h` en `main`, `kw_cq0`). La tabla de palabras clave no cambió entre las dos versiones. Para el cliente, `control` no es nuevo.
2. Transmisor a repetidores en el pin 13, no en el 15 (documento 8 §8.0). Igual en 2.7.3 y en `lts/integration`.

## 10.5 Decisión que se suma a DB-7

**DB-7.5 — Sonido de la sirena.** ¿AVP3Alfa conserva el patrón ST-A2 y la pausa de 1520 ms de `lts/integration` (V-05, V-06), o el patrón de 2.7.3 que el cliente conoce hoy? Recomendación [EVAL]: ST-A2, porque es la versión trabajada en el sprint de sirenas de la LTS (con tabla de tiempos de banco, `ed00bb6`; el banco consolidado de 2.7.5 sigue pendiente), y anunciarlo en la migración junto con el cooldown (V-01). Queda **abierta** porque no forma parte de la línea base aprobada.
