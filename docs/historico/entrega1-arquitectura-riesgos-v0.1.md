# AVP3Alfa — Entrega 1: interpretación, baseline, revisión crítica, arquitectura y plan

- Fecha: 2026-11-17. Versión documental 0.1. Estado: análisis para revisión del propietario. No es aprobación de esquemático, BOM, PCB ni firmware.
- Alcance de esta entrega: solo lectura y análisis. No se hicieron commits, push, tags, cambios al LTS, compilaciones, flasheos, SMS, llamadas ni pruebas físicas.

## Leyenda de evidencia (se usa en todo el documento)

| Etiqueta | Significado |
|---|---|
| **[PROP]** | Confirmado por el propietario (instrucción del 2026-11-17 o documento de alcance v0.1) |
| **[VER]** | Verificado en código o documentación primaria (se cita archivo@SHA o documento/versión/sección) |
| **[BANCO]** | Resultado de banco reportado, no reproducido por mí |
| **[DIS]** | Propuesta de diseño |
| **[HIP]** | Hipótesis |
| **[PEND]** | Pendiente de decisión o prueba |
| **(calc.)** | Valor calculado, no medido |

Abreviatura de SHAs del repositorio `maverick775/AVP-2SIM` usados como referencia:
- `LTSI` = `lts/integration` @ `9a801248c583de0d9d39952fab356ac4e8277643` (2026-11-01).
- `MAIN` = `main` @ `33ba37aae72eb5794e3bba035b914f7016dfe4a7` (= tag `2.7.3`).
- `GPRS5` = `AVPxGPRS_SIM900` @ `d5d9e4cfaf142175cd879a54cdc1f12a782e5ee0` (gitlink de `LTSI`).

---

## 1. Interpretación del objetivo y límites de AVP3Alfa

**Objetivo [PROP].** Aprovechar la intervención física que ya exige la salida del SIM800L para instalar, en equipos AVP existentes, una plataforma MEGA2560 + Raspberry Pi Pico 2 + módem LTE Cat 1 (A7670G como candidato) cuyo **primer resultado es la alarma clásica modernizada**: misma experiencia de uso (RF 433 MHz, pánico, sirena, SMS/llamadas, permisos), con autorización independiente de `<alpha>`, configuración sin recompilar por cliente, persistencia recuperable, diagnóstico y recuperación. AVP3/servicios web y LoRa quedan **preparados pero detrás de gates propios**.

**Cómo lo interpreto en términos de ingeniería [DIS]:**

1. El producto de la primera entrega es un *retrofit* (placa + arnés + procedimiento de migración), no solo una PCB.
2. La función de seguridad central es: *un evento local válido produce la respuesta local correcta (sirena/salidas) sin depender de Pico, módem, nube ni SD*. Todo lo demás es servicio.
3. La segunda función crítica es: *ningún error, timeout, reinicio o restauración concede permisos*.
4. La partición MEGA/Pico es una hipótesis a convertir en contrato; el MEGA hereda comportamiento validado, el Pico concentra comunicaciones, directorio y persistencia.
5. El horizonte de 36 meses es un objetivo de soporte condicionado (operador, SIM, mantenimiento, batería, suministro), no una garantía.

**Límites explícitos [PROP]:** no cambiar a un solo MCU sin decisión comparativa aprobada; no confundir Pico 2 con Pico 2 W; LoRa y web no bloquean la primera entrega; no tocar el LTS; no generar firmware completo; no ejecutar acciones físicas o salientes sin autorización.

**Conflicto de autoridad detectado (no lo resuelvo en silencio):**

| Fuente | Dice | Estado |
|---|---|---|
| Instrucción del propietario 2026-11-17 | Arquitectura de trabajo MEGA2560 + Pico 2; A7670G candidato | **Manda** (nivel 1) |
| Documento de alcance v0.1 (2026-11-16) §6, §7.1 | "No se exige todavía uno o varios MCU"; ESP32-S3 y Cortex-M como candidatos | Superado por la instrucción actual en la partición; sigue vigente en todo lo demás |
| `AGENTS.md`@`LTSI` §"AVP3-ALFA" y `.cursor/rules/avp3-planner.mdc`@`LTSI` | AVP3-ALFA = ESP32-S3/STM32F4, LTE-M/NB-IoT o LoRaWAN, rama `avp3-alfa` a crear desde tag `v2.7.5-LTS` | Desactualizado respecto a la instrucción actual. Recomiendo actualizarlo **cuando** autorices cambios al repo (no lo toqué) |
| `v2.7.5_LTS_release_readiness.md`@`LTSI` §Gobernanza | "Los preparativos de AVP3-ALFA comienzan **después** de este release" | Conflicto de calendario: el LTS no está cerrado (ver §2). Decisión tuya: ¿AVP3Alfa avanza en paralelo en repositorio/rama separada sin tocar código LTS? (Pregunta Q1) |

---

## 2. Inventario de fuentes y baseline realmente verificado

### 2.1 Fuentes de entrada

| Fuente | Acceso | Notas |
|---|---|---|
| Roadmap AVP3-ALFA (adjunto) | Leído completo | Documento de intención generado con IA. Sus referencias [^1], [^8], [^10] apuntan a archivos de otra plataforma con URLs firmadas: **no accesibles ni verificables**; trato sus cifras como no respaldadas |
| `AVP3Alfa_Objetivos_Alcance_Handoff_v0.1.md` | **Sí disponible** en los archivos del proyecto (25 KB, 2026-11-16) | Leído completo. Es el "Reporte de objetivos y alcance" |
| `maverick775/AVP-2SIM` | Clon completo sin blobs + `git ls-remote` el 2026-11-17 | 75 ramas, 139 refs de PR, 5 tags |
| `maverick775/AVPxGPRS_SIM900` | Clon público el 2026-11-17 | 9 ramas, 3 tags |
| SIMCom A7670 Series Hardware Design | V1.00, 2020-06-09 (copia Elecrow) | **No lista A7670G**; solo A7670C/E/SA. Necesito la versión vigente que cubra A7670G-LABE [PEND] |
| SIMCom "LTE Cat 1 Module" A7670G spec | V 2021.11 (copia Seeed) | Bandas, form factor, compatibilidades declaradas |
| Raspberry Pi Pico 2 Datasheet | Release 5, build 03/07/2026 (RP-008299-DS) | Alimentación, GPIO, SWD |
| arduino-pico docs "Using this core with PlatformIO" (latest) | Leído 2026-11-17 | Plataforma requerida |
| TinyGSM `master` @ `ffae5b9a4ef5e2ad0f9d50f9c5fe1b6a399402d4` (2026-11-14), tags hasta `v0.13.0-rc.1` | Clon superficial | Existe driver `TINY_GSM_MODEM_A7672X` |
| Manual AT A76XX, errata, notas de firmware, RP2350 datasheet completo, normativa mexicana | **No consultados aún** [PEND] | Se piden en el sprint 1 |

### 2.2 Baseline del repositorio (verificado [VER])

| Ref | SHA completo | Fecha | Significado según el propio repo |
|---|---|---|---|
| `main` = tag `2.7.3` | `33ba37aae72eb5794e3bba035b914f7016dfe4a7` | 2026-08-21 | "baseline de campo v2.7.2 / parche 2.7.3" (`AGENTS.md`@`LTSI`) |
| tag `2.7.4` = `lts/v2.7.4` | `a673cf7868e8c34f8426f978aed2bbae6ba5023a` | 2026-08-27 | Release intermedio sin sufijo LTS |
| tag `v2.7.5` (anotado `53193b3c…`) → `release/v2.7.5` | `23728e68834ee00bc22cb1a9a9465f65a87e0815` | 2026-10-30 | Mensaje del tag: **"BUILD PILOTO EXPRESS de validación (pre-release, no release oficial)… Gates abiertos: medición de pila, banco físico SIM800 real, BANK-FINAL G1-G6, aceptación de memoria, soak, A-WRAP…"** |
| `lts/integration` | `9a801248c583de0d9d39952fab356ac4e8277643` | 2026-11-01 | Candidata LTS; 99 commits por delante de `main`; 2 commits (M1, #136) por delante de `release/v2.7.5` |
| `lts/staging` | `7a5bd3238cb86801124f07dc6bf8ca5a6e633e16` | 2026-10-16 | Candidata A1 |
| tag `v2.7.5-LTS` | **No existe** | — | `v2.7.5_LTS_release_readiness.md`@`LTSI`: **NO-GO** de tag y de merge a `main` hasta banco consolidado con CSV |

**Conclusión de baseline:** el LTS **no está cerrado**. No hay baseline LTS congelado al cual anclar AVP3Alfa. Propongo usar como *referencia de comportamiento* `LTSI` (comportamiento más reciente) y como *referencia de campo* `MAIN`/2.7.3 (lo instalado), registrando ambos SHAs en cada comparación [DIS]. La documentación del repo también está desfasada consigo misma: `AGENTS.md` cita `lts/integration @ 59176c8` y el readiness cita `5d0447d`; el HEAD real es `9a80124`.

### 2.3 Submódulo `AVPxGPRS_SIM900` (gitlink exacto) [VER]

| Rama de AVP-2SIM | Gitlink (`git ls-tree`) | `.gitmodules branch =` |
|---|---|---|
| `lts/integration`, `lts/staging`, `release/v2.7.5`, `dev` | `d5d9e4cfaf142175cd879a54cdc1f12a782e5ee0` ("test(sirens): drain EMI ring once per second in wait_for_resp", 2026-09-20) | `master` |
| `main`, `lts/v2.7.4` | `d12395cf2c50c9303ce1d95e705c6c8645953892` ("fix(hf27-05): bound CMGR/CLCC alpha copy…", 2026-08-17) | `refactor/v2-7` |
| `integration` | `a0ccc9f9989494f0976da824eaad60f99d8025bf` | `refactor/v2-7` |

- `AVPxGPRS_SIM900/master` está en `4de661834f36e7b40b169911b81c2f6b47244b00` (2026-09-26, solo docs): **un commit por delante del gitlink**. Seguir `branch = master` no reproduce el build; el build lo fija el gitlink `d5d9e4c`.
- En `main` el `.gitmodules` dice `refactor/v2-7` pero el gitlink `d12395c` no está en `refactor/v2-7` (está en `master` y `hotfix/hf27-05`). Otra prueba de que el campo `branch` es informativo.
- Licencia del submódulo: **MIT, Copyright (c) 2015 Seeed Studio** (`LICENSE`@`GPRS5`). Resuelve el pendiente de licencia del roadmap Fase 0.
- El submódulo sí se usa en el build: `src/AVP-2SIM.h:14` y `src/SIM800Manager/SIMBus.h:5` incluyen `lib/AVPxGPRS_SIM900/GPRS_Shield_Arduino.h`; la clase `GPRS` usa `SoftwareSerial` (`GPRS_Shield_Arduino.h:68,631`@`GPRS5`).

### 2.4 Toolchain y flags de referencia [VER]

De `docs/release/v2.7.5_LTS_release_readiness.md`@`LTSI`: `arduino-cli 1.5.1`, core `arduino:avr 1.8.8`, `avr-gcc 7.3.0`, FQBN `arduino:avr:mega`, `--warnings all`, `TEST_MODE=0`, `PROFILE=1`; sketch productivo `examples/Programacion/AVP2_7`. Huella reportada @`5d0447d`: Flash 122920 B / SRAM estática (.data+.bss) 6116 B. Hex de referencia ARC (2026-10-02, SHA fuente `960441ec…`): TM0 123062/6116 B. **No recompilé nada** (no autorizado ni necesario para esta entrega). `library.properties` sigue en `version=2.7.2` (deriva documentada en el repo).

- SRAM libre para pila+heap (calc.): 8192 − 6116 = **2076 B**. `min_ever` medido: **PENDIENTE (banco)** en `ARC-BANK-2026-10-RESULTS.md`@`LTSI`. El piso BLOQUEANTE es ≥ 500 B.

### 2.5 Hechos del código heredado relevantes para AVP3Alfa [VER, @`LTSI`]

| Hecho | Evidencia |
|---|---|
| **`RCManager` no existe.** No hay `class RCManager` ni `RCManager::` en `.h/.cpp/.ino` de `lts/integration`, `release/v2.7.5`, `main`, `dev`, `integration`, `refactor/autocontrol`, `refactor/modemManager`. Los documentos lo confirman: "No existe `RCCode` ni `RCManager` (diferido LTS)" | `.cursor/plans/int-11c_sram_reduction_*.plan.md:131`; `docs/release/v2.7-sprint3-plan.md:48` |
| RF 433 MHz = librería `RCSwitch` en el sketch, receptor en INT0, transmisor de repetidor en pin 15; CC1101 opcional (`MODULO_AZUL`) a 433.92 MHz | `examples/Programacion/AVP2_7/AVP2_7.ino` (líneas ~78–135, ~237) |
| El catálogo de controles vive en el sketch (`controles.h`, PROGMEM, `RC_Control` con `codigoA/codigoB uint32_t`, etiqueta 14 B, tipo 1 B) | Doc. de alcance §2.2 (blob `23136eb…`) |
| Módem por **SoftwareSerial** en pines 62/63 a 4800 baud; RST en pin 9; RING en pin 3 (INT1); `supply` pin 4; sirena `alarm` pin 7 y `fire` pin 8 | `AVP2_7.ino` (`MODEM_TX 62`, `MODEM_RX 63`, `BAUDRATE 4800`, `SIM_RESET_PIN 9`); `src/AVP-2SIM.h:306-310` |
| `SIMBus` **deshabilita la recepción RCSwitch** durante transacciones SoftwareSerial (callbacks `pauseRC/resumeRC`) | `src/SIM800Manager/SIMBus.h:50-53,111`; `AVP2_7.ino` `pauseRC()` |
| `Serial1/2/3` **no se usan** en `src/` ni en el sketch productivo; `Serial` (USB) se usa como monitor a 4800 | búsqueda `Serial[123]` sin resultados; `SerialMon.begin(BAUDRATE)` |
| Pin 15 (= RX3) está ocupado por `RP_TRANSMIT`, así que `Serial3` no está libre sin cambiar arnés | `AVP2_7.ino` `#define RP_TRANSMIT 15` |
| Sirena por Timer1 (`TimerOne`), ISR de perfiles | `src/AVP-2SIM.cpp:1131-1133`; `library.properties depends=TimerOne` |
| Roles por prefijo de alias: `*` admin, `#` soporte (reemplazó `$`), `!` sistema; 251 slots SIM | `src/AVP-2SIM.h:193-195`; `src/CommonTypes.h:275`. El repo reconoce deriva doc↔código sobre `$`/`#` |
| **La verificación cruzada CPBF de contactos REGULAR depende de `<alpha>`:** si `alpha` es nulo o vacío devuelve `CPBF_ERROR` (rechazo, fail-closed) | `src/phoneBook/ContactManager.cpp:738-741` |
| Enum real: `AlarmMode { OFF=0, WARNING=1, EMERGENCY=2, ALARM_INVALID=0xFF }` | `src/CommonTypes.h:220-225` |
| Watchdog AVR WDTO_8S habilitado post-setup; registro de causa de reset (WDRF/EXTRF/PORF/BORF) | `AVP2_7.ino` (`#define WATCHDOG 1`, bloque `[WDT-B2]`) |
| Restricciones duras del repo: sin `new/malloc/String` en runtime, delta SRAM LTS ≤ +100 B, UART del módem solo vía SIMBus/SIM800Manager | `AGENTS.md`@`LTSI` |
| SEC-2 (checksum de directorio) suspendido por costar 6–10 min por escaneo en AVP2; diseño preservado para AVP3 | `AGENTS.md`@`LTSI`, `docs/adr/ADR-SEC2-directory-checksum.md` [BANCO del repo] |
| ADR espejo EEPROM E.164 A/B (BCD, SRAM ≤ 8 B) fuera de alcance LTS, preservado para AVP3 | `docs/adr/ADR-EEPROM-E164-auth-mirror.md` |
| Historia del repositorio inicia 2024-08-07 ("Repo init") | `git log --reverse origin/main` |

**Consecuencia directa [VER→DIS]:** con el A7670G entregando `<alpha>` vacío [BANCO], el camino heredado de autorización REGULAR por CPBF rechazaría a todos los contactos regulares. No es un ajuste: la autorización debe reimplementarse por número E.164 completo contra un directorio local. Esto ya justifica que el directorio no viva en el MEGA.

### 2.6 Evidencia de banco reportada (no reproducida) [BANCO]

A7670G-LABE en portadora HAISEN/CAT1_A767x, `AT+CGMR` = `A110B06A7670M7`; `CPBS/CPBR` devuelven número y alias; `CMGR/CLIP/CLCC` entregan `<alpha>` vacío. No hay registros (CSV/log) adjuntos en el proyecto. No atribuyo esto a un bug reconocido.

---

## 3. Tabla crítica del roadmap

Clasificación: **V** válido (con evidencia), **PV** por verificar, **C** contradictorio o incorrecto.

| # | Afirmación del roadmap | Clase | Evidencia y corrección |
|---|---|---|---|
| R1 | Base "AVP-2SIM **2.7.2 LTS**"; congelar rama `release/2.7.2-LTS` | **C** | No existe esa rama ni tag 2.7.2. El LTS en curso es 2.7.5-LTS, **sin tag**, NO-GO (§2.2). Corrección: anclar a SHAs (`LTSI`, `MAIN`), no a nombres de versión |
| R2 | "Más de 20 años de lógica de campo" y "750+ sistemas de campo" | **PV** | Fuente ([^1], [^8]) inaccesible. El repo inicia en 2024-08-07. Puede ser cierto para el producto, no para el código. Pedir fuente (Q8) |
| R3 | `RCManager` (decodificación OOK, debounce, callbacks) "se mantiene sin cambios en Mega" | **C** | No existe (§2.5). El RF real es `RCSwitch` + catálogo PROGMEM en el sketch + lógica en `AVP-2SIM.cpp` |
| R4 | `CommonTypes.h` como fuente única y "si el Mega reporta `AlarmMode::EMERGENCY = 0`" el Pico interpreta igual | **C** | En el código `EMERGENCY = 2` (`CommonTypes.h:223`). Ilustra el riesgo de usar enums como ABI; además lo prohíbes. Corrección: códigos de protocolo explícitos en una especificación, independientes de los enums de cada firmware |
| R5 | "SMS se queda en Mega" y a la vez A7670G en UART1 del Pico | **C** | Un solo puerto AT no admite dos clientes sin arbitraje/multiplexación. Ver §4 |
| R6 | Bridge: si el Pico no confirma un EMG en 3 s ×3, el Mega "escala a SMS directo como respaldo" | **C** | Si el Pico es dueño del módem, el MEGA no tiene SMS directo. "Fallback a SMS" requiere redefinirse (§4.4) |
| R7 | A7670G "compatible con set SIM7600"; usar `TINY_GSM_MODEM_SIM7600` | **C/PV** | La hoja SIMCom (V 2021.11) declara compatibilidad AT con la serie A7670X y de form factor con A7670X/A7672X/SIM7070G; **no** menciona SIM7600. TinyGSM tiene driver propio `TINY_GSM_MODEM_A7672X` (en `master`@`ffae5b9`; tags `v0.12.0`, `v0.13.0-rc.1` — confirmar en qué tag entró). Corrección: auditar los comandos que realmente usaremos contra el manual AT A76XX vigente |
| R8 | Footprint A7670G compatible SIM7070G "permite reuso del socket modular del Pico 2" | **C/PV** | La compatibilidad LCC+LGA 24×24 mm es de **módulo** (hoja SIMCom). El Pico 2 no tiene "socket de módem". En banco usamos una **portadora** HAISEN, cuyo pinout/conector es otro asunto. Pin-a-pin no está declarado |
| R9 | Fallback GSM 2G nativo "preserva la robustez SMS"; forzar 2G con `AT+CNMP` si LTE no registra en 60 s | **C/PV** | La hoja lista GSM 850/900/1800/1900. Pero el propio repo registra degradación 2G Telcel en zona de taller (`AGENTS.md`, banco 24-ago-2026) y prohibiste forzar RAT con ejemplos de otro modelo. Corrección: la prestación debe validarse **en LTE** (voz/SMS) por operador; 2G es contingencia no garantizada |
| R10 | Llamadas: no se analiza voz en LTE | **PV** | En LTE la voz requiere VoLTE/IMS provisionado por operador/SIM, o CSFB a 2G/3G. Sin evidencia de llamada en LTE con SKU+FW+SIM+operador concretos (riesgo R02 del alcance) |
| R11 | `platformio.ini` con `platform = raspberrypi`, `board = rpipico2`, framework arduino | **C** | Según la documentación de arduino-pico, el core de Philhower requiere `platform = https://github.com/maxgerhardt/platform-raspberrypi.git` (no fusionado en la plataforma oficial). El ejemplo tal cual no es reproducible. Además fija versiones sin pin (`vshymanskyy/TinyGSM` sin versión) |
| R12 | Env `mega2560` en PlatformIO con `-DAVP_VERSION=2.7.2 -DENABLE_SMS_RETRIES=true` | **C/PV** | El build de referencia es arduino-cli 1.5.1 + avr 1.8.8 + avr-gcc 7.3.0; PlatformIO trae otra toolchain AVR y cambia el binario respecto a la evidencia LTS. `ENABLE_SMS_RETRIES` se define en el sketch, no por flag. "Ya se planea esta migración" sin evidencia en el repo |
| R13 | Bridge JSON (ArduinoJson) en ambos lados; criterio "SRAM < 80 %" | **C** | SRAM estática actual 6116/8192 = 74.7 % (calc.) antes de bridge. Tus reglas: delta ≤ 100 B y `min_ever` ≥ 500 B; "< 80 %" no es criterio. JSON en el MEGA es inviable con ese presupuesto (comparación en §4.D) |
| R14 | Test "1000 mensajes, 0 % pérdida" como entregable | **C** | Criterio no significativo para seguridad: debe medirse con inyección de errores, reinicios unilaterales, duplicados y latencia p99, no solo conteo |
| R15 | Picos ">2 A recomendados por TinyGSM" | **C** | Fuente primaria: A7670 HD V1.00 §3.1: fuente capaz de **2.8 A** pico con caída de VBAT < 300 mV; ≥ 300 µF (o ≥ 1000 µF si la fuente no da 2.8 A). Verificar en la versión que cubra A7670G |
| R16 | DS3231 obligatorio | **PV** | Puede bastar tiempo de red (NITZ/`CCLK`) + reloj del RP2350 + marca de calidad del timestamp. Decidir tras definir requisitos de trazabilidad offline |
| R17 | SX1268 433 MHz "compatible con la banda de los repetidores"; certificar "COFETEL/IFT" | **C/PV** | COFETEL dejó de existir en 2013 (fue sustituida por el IFT); la autoridad vigente en 2026 debe confirmarse con fuente oficial tras la reforma de 2025. 433.05–434.79 MHz es ISM por el RR UIT 5.138 en la Región 1; México está en la Región 2 (ISM 902–928 MHz). Compartir frecuencia con el RF legado no garantiza compatibilidad ni cumplimiento. Pendiente de verificación regulatoria |
| R18 | LoRa: "mismo payload + CRC" | **C** | CRC no autentica. Cualquier comando por radio requiere autenticidad y antirepetición |
| R19 | Core 1 del Pico "dedicado exclusivamente a supervisión" y watchdog cruzado que resetea al MEGA | **C** | Rechazado por tus reglas; dos núcleos no aíslan fallos (comparten memoria, buses, flash XIP). Un watchdog cruzado sin histéresis puede crear cascadas de reinicio |
| R20 | Licencia AVPxGPRS por verificar | **V (resuelto)** | MIT, Seeed Studio 2015 (`LICENSE`@`GPRS5`) |
| R21 | Logging en microSD, extracción en caliente sin colgarse | **V (como requisito)** | Coherente con el alcance (SD nunca autoridad). Mantener |
| R22 | Prototipar por capas; simulador AT; inyección temprana de fallos; versionado estricto | **V** | Buenas prácticas, se adoptan |
| R23 | Separar el rail del módem del de lógica | **V** | Coherente con HD §3.1 |
| R24 | Cronograma de 12 semanas | **PV** | Estimación sin base de recursos ni banco. No se asume como compromiso (el alcance §12 prohíbe fechas antes de E0–E2) |
| R25 | `notifyAdmins` "pasa a MQTT publish/subscribe" | **C/PV** | La primera entrega es la alarma clásica: la notificación SMS/llamada sigue siendo la prestación base; MQTT es gate posterior |

---

## 4. Reparto MEGA – Pico – módem y alternativas

Recordatorio de restricción [PROP]: nunca dos salidas UART a una misma entrada ni dos clientes AT concurrentes sin arbitraje documentado.

### 4.A Opción A — Pico único propietario del módem; MEGA cliente por bridge **(recomendada)** [DIS]

```
MEGA2560 (núcleo de alarma) ==UART HW (Serial1 o Serial2)== Pico 2 (servicios) ==UART 1.8 V== A7670G
   RF/entradas/sirena                                        directorio, NVM,      PWRKEY/RESET/
   caché local de controles (EEPROM)                         ModemService,         RI/STATUS al Pico
                                                             diagnóstico           (y opcionalmente al MEGA)
```

| Pregunta | Respuesta en A |
|---|---|
| ¿Quién inicializa el módem? | Pico: secuencia PWRKEY (HD §3.2.1: pulso bajo 50 ms; STATUS ~11.2 s), configuración, verificación de `CGMR`, red, SMS |
| ¿Quién procesa URC, SMS y llamadas? | Pico: único parser AT; resuelve el número E.164 completo contra su directorio, aplica política y envía al MEGA una **orden ya autorizada** (o evento informativo) |
| ¿Quién conserva colas y contexto? | Pico: colas acotadas de SMS/llamadas salientes con prioridad; contexto de sesión celular. MEGA: solo estado de alarma y una cola corta de eventos pendientes de ACK |
| ¿Prioridad de alarmas? | MEGA actúa localmente primero (sirena) y después notifica; en el Pico, la cola de notificaciones de alarma tiene prioridad sobre consultas/diagnóstico/datos; un mensaje de alarma puede interrumpir sesiones de datos |
| ¿Si el Pico se reinicia? | MEGA sigue operando RF/entradas/sirena con la última generación válida de controles en su EEPROM. Pierde notificaciones remotas y comandos por SMS/llamada hasta que el Pico vuelve. Al volver: handshake con nueva época, el MEGA reenvía eventos no confirmados (con ID estable para deduplicar) |
| ¿Qué sobrevive si falla el bridge? | Todo lo local. No sobrevive ningún servicio celular (SMS, voz, datos). Esto es explícito y debe reflejarse en la promesa comercial y en el indicador local de falla |
| ¿Qué es "fallback a SMS"? | Solo: *si el canal de datos/MQTT no está disponible, el Pico notifica por SMS usando el mismo módem*. **No** es un canal independiente: comparte Pico, módem, SIM, operador, antena y fuente |
| Puntos de fallo compartidos | Pico, bridge, módem, SIM/saldo/suspensión, operador/cobertura, antena, rail del módem |

Ventajas verificables:
- Elimina SoftwareSerial del MEGA y con él las **ventanas con RF deshabilitado** (`SIMBus` pausa RCSwitch) [VER] → mejora probable de recepción RF [HIP, medir].
- Elimina `GPRS`/`SIM800Manager`/`ContactManager` del MEGA → libera SRAM y Flash (magnitud por medir; es la principal fuente del margen para el bridge) [HIP].
- El MEGA nunca toca `<alpha>`: autorización por E.164 completo en el Pico.

Costes: hay que **reimplementar en el Pico** el contrato de SMS/llamadas/comandos que hoy vive en `SIM800Manager`, `SMSHandler`, `AVP-2KW.h`, `ContactManager` (≈16.8 k líneas en `src/` incluyendo `AVP-2SIM.cpp` de 6983 líneas, conteo `wc -l`@`LTSI`). Debe hacerse con matriz funcional y pruebas de regresión, no copiando.

Variante A+ (a evaluar, no recomendada aún) [DIS/PEND]: interruptor analógico/buffer tri-estado controlado por el MEGA que le permita, solo si el Pico está muerto y tras desconectar eléctricamente el TX del Pico, enviar un SMS de "falla de equipo". Añade complejidad, un segundo parser AT mínimo en el MEGA y pruebas de exclusión. Solo la propondría si el análisis de riesgos exige notificar la caída del Pico.

Variante interna del Pico (experimento EXP-04): usar **CMUX** (3GPP TS 27.010) para separar canal de control/SMS/voz y canal de datos sobre la misma UART. Solo si el manual AT A76XX vigente lo soporta para este firmware; si no, el Pico serializa el acceso AT con prioridades.

### 4.B Opción B — MEGA conserva el módem (AT/SMS/voz); Pico sin acceso celular en la primera entrega [DIS]

| Pregunta | Respuesta en B |
|---|---|
| Inicializa / procesa URC, SMS, llamadas | MEGA, con un `ModemService` portado a A7670G (no es "sin cambios": el parser actual es SIM800L @ 4800 SoftwareSerial) |
| Colas y contexto | MEGA (presupuesto SRAM crítico) |
| Directorio/autorización | Pico guarda el directorio; el MEGA le consulta el E.164 por bridge **antes** de autorizar → la autorización remota depende del Pico de todos modos |
| Si el Pico se reinicia | SMS/llamadas entrantes no se pueden autorizar (fail-closed); local sigue |
| Si falla el bridge | Igual que el punto anterior; el MEGA aún podría notificar a una lista mínima en EEPROM |
| Fallback a SMS | Datos/MQTT no existen en la primera entrega salvo proxy por el MEGA (inviable por SRAM) |
| Fallo compartido | MEGA + módem + SIM + operador |

Valor: preserva más código heredado y ofrece una ruta corta de "clásico con A7670G". Límites: conserva SoftwareSerial (o mueve el módem a un UART HW del MEGA, con nivel 1.8 V), mantiene las ventanas RF, no resuelve AVP3 (datos) y la SRAM del MEGA queda como cuello de botella. **No la recomiendo** como arquitectura objetivo; podría servir como prototipo de reducción de riesgo celular (EXP-02) si quieres validar el A7670G con el firmware heredado.

### 4.C Opción C — Dos módems [DIS]

C1: SIM800L en el MEGA (legado) + A7670G en el Pico. C2: dos módems LTE.

- Solo aporta independencia real si son distintos operadores, SIM, antena, fuente y procesador; aun así comparten la caja, la batería y la sirena.
- C1 se apoya en 2G, cuya degradación ya está registrada en el repo; no moderniza.
- Coste: dos SIM, dos planes, doble antena, doble pico de corriente (≥ 2 × 2.8 A si transmiten a la vez), más espacio y soporte.
- Justificable solo si defines un requisito de disponibilidad de notificación que un solo módem no puede cumplir (Q4).

### 4.D Bridge MEGA–Pico: binario frente a JSON acotado (resumen para D7) [DIS]

| Criterio | Binario con framing | JSON acotado |
|---|---|---|
| Coste en MEGA | Parser de estado finito de decenas de bytes de SRAM (calc. orden de magnitud, medir en EXP-05) | Buffer de línea completo + tokenizador; ArduinoJson añade Flash y SRAM; difícil acotar en ≤ 100 B |
| Resincronización | Delimitador COBS (0x00) + longitud + CRC-16 | Fin de línea; ruido puede producir JSON válido pero incorrecto |
| Integridad | CRC-16/CCITT sobre cabecera+payload (detecta errores accidentales, **no autentica**) | Igual, añadido aparte |
| Legibilidad en diagnóstico | Requiere decodificador (el Pico puede traducir a log legible) | Legible directo |
| Evolución | Campo de versión + TLV opcional | Campos opcionales |

Propuesta de trama v0 (por validar en S1-04): `ver u8 | type u8 | flags u8 | seq u8 | boot_epoch u16 | txid u16 | len u8 | payload ≤ 48 B | crc16`, little-endian, códigos de tipo y error definidos en la especificación (no en enums de C). Reglas: `ACK` = recibido y validado; `DONE` = ejecutado localmente; `DELIVERED` = el operador aceptó el SMS (`+CMGS`), nunca "recibido por la persona". Deduplicación por (`boot_epoch`, `txid`) con ventana acotada; las activaciones son idempotentes por `txid`. Heartbeat con época: si la época del otro lado cambia, se descarta el estado de sesión y se re-sincroniza la generación de configuración.

Baudrate: no lo fijo. Error calculado del ATmega2560 a 16 MHz con U2X (calc. con `UBRR = 16e6/(8·baud) − 1`): 115200 → +2.1 %; 76800 → +0.16 %; 38400 → +0.16 %; 250000 → 0 %. El RP2350 usa divisor fraccional. Elegir en EXP-05/07 según latencia, carga de ISR y efecto sobre RF.

Nota de SRAM (calc., verificar): en el core AVR, referenciar `Serial1` enlaza sus buffers RX/TX de 64 B cada uno más el objeto, del orden de 150 B, que por sí solo supera el delta de 100 B. Debe compensarse retirando SoftwareSerial/`GPRS`/`SIM800Manager` del MEGA o con un driver USART mínimo. Esto es parte de la excepción o justificación que pide tu regla de SRAM.

### 4.E Recomendación

Opción **A**, con el MEGA como núcleo autónomo y la caché local de controles en su EEPROM (ver la propuesta de RF más abajo: RF no depende del Pico), y el Pico como único dueño del módem. El "fallback a SMS" del roadmap se redefine como degradación de datos→SMS en el mismo módem. La decisión requiere tu aprobación (D1).

**Propuesta para RF y permisos cuando el Pico o el directorio no están disponibles [DIS]:**
- RF: el MEGA valida códigos contra la **última generación confirmada** en EEPROM (A/B con generación y CRC para detectar corrupción accidental). El Pico publica cambios de controles como transacción con número de generación; el MEGA confirma la generación escrita. Si el Pico reporta una generación mayor que no logró publicar, el MEGA lo señala en diagnóstico y, pasado un `T_max` que debes aprobar (D6), aplica una política conservadora (por ejemplo, solo controles marcados "permanentes"). Así una baja no sobrevive indefinidamente.
- Contactos (SMS/llamada): sin Pico no hay módem, así que no hay autorizaciones remotas que conceder. Al reiniciar, el Pico solo autoriza desde un directorio cargado y validado (generación vigente); si no hay directorio válido, rechaza todo excepto la política de emergencia que definas.
- Presupuesto EEPROM MEGA (calc.): 200 controles × 9 B (A+B+tipo) = 1800 B por copia; A/B = 3600 B de 4096 B. Cabe justo; las etiquetas quedan en el Pico. Validar el máximo real de controles con el censo (Q6).

---

## 5. Diagrama de bloques y mapa preliminar de interfaces (sin pinout final)

### 5.1 Diagrama de bloques [DIS]

```
                    12 V (fuente existente; tensión/capacidad por censo)
                      │
        ┌─────────────┼───────────────────────────────┬───────────────────────┐
        │             │                               │                       │
   Protección     Cargador/supervisión batería     Buck 5 V (lógica)      Buck VBAT 3.8 V (módem,
   entrada        (respaldo; química por decidir)      │                    ≥ 2.8 A pico, bulk ≥ 300 µF)
   (TVS, fusible,                                       │                       │ load switch controlado
   polaridad)                                           │                       │ por Pico (corte duro)
                                                        │                       │
   ┌────────────────────────────┐   UART HW 5 V↔3.3 V   ┌───────────────────┐   UART 3.3 V↔1.8 V  ┌──────────────┐
   │ MEGA2560 (núcleo alarma)   │◄═══ (adapt. niveles) ═►│ Pico 2 (RP2350)  │◄═══ (adapt. niveles)═►│ A7670G       │
   │ RF RCSwitch/CC1101 (INT0)  │   + líneas RESET/      │ ModemService     │   PWRKEY, RESET,     │ (portadora o │
   │ entradas pánico/sensores   │     READY cruzadas     │ Directory/Config │   RI, STATUS         │  módulo)     │
   │ sirena Timer1 → drivers    │                        │ NVM (flash/FRAM) │                      │ SIM, antena  │
   │ repetidor TX pin 15        │                        │ Diagnostics      │                      └──────────────┘
   │ EEPROM: caché controles A/B│                        │ SD opcional (SPI)│
   │ USB (servicio)             │                        │ SWD + USB (serv.)│──── Expansión LoRa (SPI + IRQ +
   └──────────┬─────────────────┘                        └───────────────────┘      reset + rail propio, sin poblar)
              │
     Salidas de potencia (sirena/relevadores) con supresión y retorno separado
```

### 5.2 Mapa preliminar de interfaces [DIS, sin pines finales]

| ID | Interfaz | Extremos | Niveles | Dirección | Estado en reset / desconexión | Notas y evidencia |
|---|---|---|---|---|---|---|
| IF-01 | Bridge UART | MEGA `Serial1` o `Serial2` ↔ Pico UART0/1 | 5 V ↔ 3.3 V | bidireccional | RX del Pico protegido si el MEGA está energizado y el Pico no; TX del MEGA con pull-up | `Serial1/2` libres en `LTSI` [VER]; `Serial3` choca con pin 15 [VER]. Pico 2 DS §5.2 no declara GPIO "5 V tolerant" → **adaptación obligatoria** MEGA→Pico. Pico→MEGA: VIH del ATmega a 5 V es 0.6·VCC = 3.0 V (datasheet ATmega2560, por citar con versión) → 3.3 V deja 0.3 V de margen: usar buffer 5 V con entradas TTL [DIS] |
| IF-02 | Reset/estado cruzado | MEGA ↔ Pico | 5 V ↔ 3.3 V | según diseño | Ninguno puede mantener al otro en reset indefinido | Para recuperación escalonada, no para watchdog en cascada |
| IF-03 | AT del módem | Pico ↔ A7670G | 3.3 V ↔ **1.8 V** | bidireccional | Módem apagado: sin retroalimentación por RX/TX | A7670 HD V1.00 §2.2/§5.2 (dominio 1.8 V), §3.3 (adaptador con MMBT3904, no recomendado > 115200 bps). RTS/CTS "no soportado" en V1.00 → verificar en versión vigente [PEND]. La portadora HAISEN puede ya traer adaptador: **desconocido** [PEND] |
| IF-04 | PWRKEY / RESET / RI / STATUS | Pico ↔ A7670G | PWRKEY VIH ≥ 2.94 V (HD §3.2.1 Tabla 9) | salidas Pico, entradas Pico | PWRKEY y RESET no deben quedar flotando al arrancar el Pico | ≤ 10 nF en PWRKEY/RESET (HD §3.2.1). RESET "solo emergencia" (HD §3.2.3) |
| IF-05 | Alimentación del módem | Buck VBAT ↔ A7670G | 3.4–4.2 V, recomendado 3.8 V | — | Load switch para corte duro como último nivel de recuperación | HD §3.1 |
| IF-06 | RF 433 MHz | receptor/CC1101 ↔ MEGA | 5 V (receptor) / CC1101 3.3 V vía SPI | entrada IRQ | — | Heredado; revisar cómo se adapta el CC1101 hoy (censo) |
| IF-07 | Repetidor TX | MEGA pin 15 → transmisor | 5 V | salida | — | Heredado [VER] |
| IF-08 | Sirena/salidas | MEGA pines 7/8 → drivers | lógica 5 V, carga 12 V | salida | **Estado seguro en reset: inactivo** (hoy el código pone `HIGH` en `begin()`; confirmar polaridad del hardware) | `src/AVP-2SIM.cpp:905-906` [VER] |
| IF-09 | Entradas pánico/sensores/supply | campo → MEGA | por censo | entrada | Protección ESD/sobretensión | pin 4 `supply` [VER]; resto por censo |
| IF-10 | NVM | Pico flash interna y/o FRAM externa | 3.3 V | SPI/I2C | — | Decisión D5 |
| IF-11 | SD opcional | Pico SPI | 3.3 V | — | Extracción en caliente sin bloqueo | Nunca autoridad |
| IF-12 | Servicio | USB MEGA, USB Pico, SWD Pico | — | — | **Evitar retroalimentación**: VBUS→VSYS por Schottky D1 en Pico 2 (DS §5.5) | Requiere diseño de ORing y prueba con fuente apagada |
| IF-13 | Expansión LoRa | Pico SPI + IRQ + RESET + rail | 3.3 V | — | No poblado en primera entrega | Banda por decidir (R17) |

---

## 6. Matriz de selección de componentes y criterios de descarte

### 6.1 Criterios (con peso propuesto) [DIS]

1. Seguridad funcional local y comportamiento en reset/alimentación parcial (descarte si no es controlable).
2. Documentación primaria del SKU exacto (descarte si no existe hoja/manual de la variante y firmware).
3. Prestación celular validada en México por operador (voz y SMS en LTE; descarte si solo funciona por fallback 2G).
4. Disponibilidad ≥ 36 meses y segunda fuente o sustituto definido.
5. Fabricación, prueba de fábrica y reparación (accesibilidad, montaje).
6. Toolchain mantenible y reproducible.
7. Coste total (unidad + montaje + pruebas + soporte), no solo unitario.

### 6.2 Matriz preliminar

| Bloque | Candidato | Estado de validación | Ventajas | Riesgos / criterio de descarte |
|---|---|---|---|---|
| Coprocesador | **Raspberry Pi Pico 2 (RP2350, sin radio)** | [PROP] objetivo; [VER] DS Release 5: VSYS 1.8–5.5 V, 3V3 < 300 mA, 2 UART, 26 GPIO expuestos, SWD de 3 pines | Toolchain abierto, SWD, RAM amplia | Módulo con castellated pads vs. RP2350 en placa; stepping del chip (erratas de GPIO en revisiones tempranas, corregidas según Raspberry Pi en A4) [PEND: verificar stepping del lote]; GPIO no declarados 5 V tolerant en DS |
| Coprocesador alt. | Pico 2 W | Descartado para primera entrega [DIS] | Wi-Fi/BLE para servicio | Radio adicional, consumo, certificación, superficie de ataque; no requerido |
| Coprocesador alt. | RP2350 en PCB propia | Para G6/G7 [DIS] | Coste, integración | Diseño de flash QSPI, cristal, LDO; más validación |
| Núcleo | MEGA2560 existente | [PROP] | Herencia directa | Placa del cliente o nueva: decidir si se reutiliza la del campo (Q2) |
| Módem | **A7670G-LABE** (portadora HAISEN CAT1_A767x) | [BANCO] candidato; FW `A110B06A7670M7` | LTE Cat 1 + GSM según hoja; form factor común A767x | `<alpha>` vacío; voz LTE/VoLTE por operador sin probar; hoja de HW vigente para G no obtenida; audio: la hoja de la variante lista "analog audio", HD V1.00 solo PCM → verificar si AVP necesita audio (Q5) |
| Módem alt. | A7670SA (variante Latinoamérica) | [PEND] | Posible mejor ajuste de bandas para América | Verificar bandas vs. operadores mexicanos y VoLTE |
| Módem alt. | SIM7600 (variante Américas) | [PEND] | Cat 4, soporte TinyGSM maduro | Coste, consumo, form factor distinto |
| Módem alt. | Otro fabricante Cat 1 / Cat 1bis | [PEND] | Segunda fuente | Re-trabajo de capa AT |
| Módem descartado | SIM800L / SIM7000G como objetivo | [DIS] | — | 2G en degradación (repo); SIM7000G = LTE-M sin voz garantizada |
| NVM config | Flash QSPI del Pico con A/B + journal | [DIS] | Sin componente extra | Ciclos de borrado, escritura bloquea XIP; validar cortes |
| NVM config alt. | FRAM SPI/I2C externa | [DIS] | Escritura inmediata, alta resistencia, ideal para generaciones | Coste, capacidad, suministro |
| Caché MEGA | EEPROM interna ATmega2560 (4 KB) | [DIS] | Sin componente; persistente | Capacidad justa para 200 controles A/B (calc. §4.E) |
| Respaldo/logs | microSD opcional | [DIS] | Importación/respaldo | Nunca autoridad; fallos de tarjeta |
| Tiempo | NITZ/CCLK + reloj RP2350; DS3231 opcional | [PEND] | — | Definir requisitos de timestamp offline |
| Adaptación 5↔3.3 | Buffers unidireccionales (familia LVC/AHCT) | [DIS] | Definidos por dirección; sin ambigüedad | Evitar traductores bidireccionales auto-dirección en líneas con pull-ups/ruido |
| Adaptación 3.3↔1.8 | Traductor unidireccional o el de la portadora | [PEND] | — | Depende de portadora |
| Potencia módem | Buck dedicado ≥ 3 A + bulk ≥ 300 µF + load switch | [DIS] | Cumple HD §3.1 | Medir caída en ráfaga y con batería baja |
| LoRa | Reserva SPI/rail/espacio, sin poblar | [PROP] | — | Banda por normativa (R17) |

No incluyo números de parte de reguladores ni buffers hasta tener requisitos de tensión/corriente del censo.

---

## 7. Riesgos prioritarios y experimentos

| ID | Riesgo | Sev. | Experimento (requiere autorización física donde aplica) | Criterio de salida |
|---|---|---|---|---|
| RK-01 | Voz/SMS no funcionan en LTE con SKU+FW+SIM+operador reales (solo por fallback) | Crítica | **EXP-01**: matriz de banco A7670G con cada SIM/operador: registro (`CEREG`/`COPS`), SMS MO/MT, llamada MO/MT con RAT registrada en cada momento | Cada prestación requerida pasa **en LTE** con registro de RAT, ≥ N repeticiones (N a acordar) |
| RK-02 | Autorización sin `<alpha>` | Crítica | **EXP-02**: capturar `CLIP`/`CLCC`/`CMGR` crudos (número, tipo de número, formato) para números nacionales/internacionales/ocultos | Se obtiene E.164 completo normalizable en todos los casos o se define el rechazo |
| RK-03 | Potencia: caída de VBAT en ráfaga, brownout del Pico/MEGA, interacción con sirena | Crítica | **EXP-03**: osciloscopio en VBAT, 3V3, 5 V durante registro/llamada/SMS con sirena activa, batería baja | Caída VBAT < 300 mV (HD §3.1); sin reset de lógica |
| RK-04 | Concurrencia AT en el Pico (SMS + llamada + datos) | Alta | **EXP-04**: soporte CMUX en FW actual; si no, scheduler AT con prioridad | Alarma notificada dentro del objetivo con datos activos |
| RK-05 | SRAM del MEGA para el bridge | Alta | **EXP-05**: compilar (arduino-cli de referencia) un esqueleto del núcleo sin SIM800Manager + bridge mínimo; medir `.data/.bss` y `min_ever` con StackPaint | Delta ≤ 100 B vs. referencia acordada o excepción justificada; `min_ever` ≥ 600 B |
| RK-06 | Niveles y retroalimentación (USB, módem apagado, Pico apagado) | Alta | **EXP-06**: medir tensiones en RX/TX con cada dominio apagado | Ninguna línea alimenta un dominio apagado por encima de su límite |
| RK-07 | Regresión de RF (recepción, tiempos) | Alta | **EXP-07**: tasa de recepción RF con y sin UART HW activo a la velocidad del bridge | Igual o mejor que el baseline con SoftwareSerial |
| RK-08 | Cortes durante publicación de configuración (altas/bajas) | Alta | **EXP-08**: corte de energía programado en cada fase de escritura A/B en Pico y EEPROM MEGA (host + banco) | Nunca se pierde una baja; nunca se resucita un permiso |
| RK-09 | Disponibilidad y FW mantenible del A7670G (36 meses) | Media | Consulta a distribuidor/FAE: ciclo de vida, canal de FW, cambios de variante | Carta/aviso escrito o plan de sustituto |
| RK-10 | Variantes de campo (fuente, batería, sirena, arnés) | Alta | **Censo** (formulario) | Población objetivo definida y kits de arnés |
| RK-11 | Cascadas de reinicio MEGA↔Pico↔módem | Media | Pruebas de inyección: Pico colgado, bridge con ruido, módem sin respuesta | Sin bucles; recuperación escalonada con límites |
| RK-12 | Regulación LoRa/RF | Media (no bloquea 1ª entrega) | Consulta a fuente oficial vigente | Banda y potencia documentadas |

---

## 8. Roadmap revisado por gates

| Gate | Entregables | Depende de | Condición para avanzar |
|---|---|---|---|
| **G0 Requisitos/baseline** | Esta entrega; matriz funcional del clásico (por comando/SMS/llamada/RF/sirena) desde `LTSI` y `MAIN`; censo de campo; decisión de referencia de comportamiento; requisitos medibles de latencia local/celular | — | Tu aprobación de D1–D4 y de la matriz funcional |
| **G1 Arquitectura y riesgos** | Contrato de responsabilidades MEGA/Pico; especificación del bridge v0; modelo de datos y amenazas; ADRs | G0 | Revisión técnica aprobada |
| **G2 Componentes e interfaces** | Matriz con fuentes primarias por SKU; ICD con estados en reset; árbol de potencia y presupuesto por estado (medido donde se pueda) | G1 + EXP-01/02/03 | Riesgos críticos RK-01..03 viables |
| **G3 Prototipos aislados** | Bridge en banco (MEGA + Pico, sin módem); ModemService en Pico contra simulador AT y luego módem; NVM con cortes | G2 | Criterios EXP-04/05/07/08 |
| **G4 Integración** | Montaje de ingeniería completo; regresión del clásico | G3 | Funciones locales completas y medibles |
| **G5 Validación** | Concurrencia, cortes, fallos, seguridad, soak | G4 | Sin fallos críticos abiertos |
| **G6 PCB de ingeniería/piloto** | Esquemático, BOM, PCB, pruebas de fábrica, piloto | G2 cerrado en conexiones/potencia/footprint (puede adelantarse la PCB de ingeniería) | Métricas y costes aceptados |
| **G7 Producción** | Proceso repetible, trazabilidad | G6 | Sin riesgos críticos pendientes |
| Gate S (AVP3 servicios) | Contrato eventos/comandos, TLS, provisión | G4 | Independiente del clásico |
| Gate L (LoRa) | Caso de uso, banda, radio | G2 (reserva HW) | No bloquea G4–G7 |

No asigno fechas: el alcance §12 lo prohíbe antes de cerrar E0–E2 y no hay datos de recursos.

---

## 9. Plan del primer sprint (G0 → G1 temprano)

Responsables: **E** = Erick (propietario), **C** = Claude (análisis/documentos, sin acciones físicas). Todo lo físico requiere tu autorización explícita por tarea.

| # | Tarea | Resp. | Evidencia de cierre | Autorización |
|---|---|---|---|---|
| S1-01 | Responder Q1–Q10 y decidir D1–D4 | E | Respuesta en el hilo | — |
| S1-02 | Matriz funcional del clásico: inventario de comandos SMS (`AVP-2KW.h`), flujos de llamada, RF, sirena, roles, desde `LTSI` con referencias de línea; marcar diferencias con `MAIN` | C | Documento con archivo@SHA por fila | No (lectura) |
| S1-03 | Auditoría de herencia por módulo (mantener en MEGA / encapsular / portar / reimplementar / retirar) incluyendo `autoControl`, `SIM800Manager`, `ContactManager`, sirena/Timer1, watchdog | C | Tabla con justificación y SHA | No |
| S1-04 | Especificación del bridge v0 (binario vs. JSON, framing, ACK/NACK, épocas, idempotencia) con presupuesto SRAM calculado | C | Documento + ADR | No |
| S1-05 | Censo de campo: formulario (revisión de placa, fuente, batería, sirena, RF/CC1101, gabinete, arnés, operador, población de contactos/controles) | C redacta, E llena | Formulario y respuestas | No |
| S1-06 | Obtener documentación primaria exacta: A7670 HD versión que cubra A7670G, manual AT A76XX para la rama de FW `A110B06A7670M7`, release notes, hoja de la portadora HAISEN (esquemático) | E (proveedor/FAE), C (búsqueda pública) | PDFs con versión en archivos del proyecto | No |
| S1-07 | Capturas de banco crudas que ya existan (CPBR/CMGR/CLIP/CLCC) | E | Logs con fecha y FW | No (si ya existen) |
| S1-08 | EXP-02 lectura pasiva: capturar `CLIP`/`CLCC` de llamadas entrantes de prueba | E | Log | **Sí** (llamadas) |
| S1-09 | EXP-05 compilación de esqueleto MEGA para medir SRAM (solo compilar en la nube o en tu PC, sin flashear) | C | Salida de `arduino-cli` con versiones | Sí: crear rama/repo de trabajo (no LTS) |
| S1-10 | Borrador de árbol de potencia y presupuesto por estado con huecos marcados | C | Documento | No |

---

## 10. Preguntas (máximo diez) que cambian arquitectura, seguridad, coste o compatibilidad

1. **Q1 Repositorio y base:** ¿AVP3Alfa se desarrolla ya, en un repositorio o rama separada del LTS (sin tocar `lts/integration`), aunque el LTS 2.7.5 siga sin tag? ¿Qué SHA tomamos como referencia de comportamiento: `LTSI` 9a80124 o `MAIN` 2.7.3?
2. **Q2 Hardware reutilizado:** ¿la intervención reutiliza el MEGA instalado del cliente o se instala una placa nueva con MEGA (o ATmega2560 en PCB)? Esto cambia arnés, pruebas de fábrica y estado en reset.
3. **Q3 Llamadas:** ¿qué hace hoy el producto con llamadas: solo disparo/identificación por llamada perdida, o también audio (escucha, voz)? Si no hay audio, la interfaz de audio del módem sale del diseño.
4. **Q4 Disponibilidad de notificación:** ¿aceptas que, si cae el Pico o el módem, el equipo solo opera localmente sin notificar (con indicación local de falla)? Si no, hay que evaluar A+ o dos módems.
5. **Q5 Operadores y SIM:** ¿qué operadores y tipos de SIM (Telcel, AT&T, Movistar, MVNO; prepago/postpago) deben soportarse en la primera población? Define la matriz de EXP-01 y VoLTE.
6. **Q6 Dimensionamiento:** ¿máximo real de contactos y de controles RF por equipo en campo (no la plantilla)? El cálculo de EEPROM del MEGA asume ≤ 200 controles.
7. **Q7 Roles vigentes:** ¿la política vigente es `*` admin, `#` soporte, `!` sistema y "regular" sin prefijo, con permisos tal como en `LTSI`? ¿Hay roles nuevos para AVP3 (por ejemplo, instalador)?
8. **Q8 Cifras del roadmap:** ¿tienes la fuente de "750+ sistemas" y "20 años"? Si existe, define el tamaño de la población del retrofit.
9. **Q9 Alimentación de campo:** ¿tensión y capacidad de la fuente y batería instaladas, y corriente de la sirena? Sin esto no puedo cerrar el árbol de potencia.
10. **Q10 Revocación sin Pico:** ¿cuánto tiempo máximo aceptas que un control RF dado de baja siga funcionando si el Pico no logra publicar la baja al MEGA (por ejemplo, 0 = baja inmediata obligatoria con confirmación)?

---

## Decisiones que requieren tu aprobación antes de esquemático y firmware de integración

| ID | Decisión | Recomendación |
|---|---|---|
| D1 | Propiedad del módem | Opción A: Pico único propietario; MEGA cliente por bridge |
| D2 | Referencia de comportamiento y repositorio de trabajo | Repositorio/rama nueva fuera del LTS; referencia `LTSI` 9a80124 con diferencias vs. `MAIN` registradas |
| D3 | Definición de "fallback a SMS" | Degradación datos→SMS en el mismo módem; no se presenta como canal redundante |
| D4 | Política de RF y permisos con Pico caído | MEGA valida RF con caché EEPROM A/B por generación; contactos solo vía Pico con directorio válido |
| D5 | NVM de configuración del Pico | Flash interna A/B con journal + evaluar FRAM para generaciones |
| D6 | `T_max` de revocación sin publicar (Q10) | Pendiente de tu valor |
| D7 | Formato del bridge | Binario con framing y CRC, campos de ancho fijo little-endian; JSON solo hacia la nube |
| D8 | UART del MEGA para el bridge | `Serial1` o `Serial2` (libres); no `Serial3` (pin 15 ocupado) |
| D9 | Toolchain | MEGA: mantener arduino-cli 1.5.1 / avr 1.8.8 / avr-gcc 7.3.0 hasta tener razón para cambiar; Pico: arduino-pico vía plataforma de maxgerhardt o Pico SDK, con versiones fijadas (decidir en G1) |
| D10 | Actualizar `AGENTS.md`/`avp3-planner.mdc` del repo para reflejar MEGA + Pico 2 | Sí, en un PR aparte cuando lo autorices |

---

### Fuentes primarias consultadas

- `maverick775/AVP-2SIM` @ `9a801248c583de0d9d39952fab356ac4e8277643`, `33ba37aae72eb5794e3bba035b914f7016dfe4a7`, `23728e68834ee00bc22cb1a9a9465f65a87e0815` (archivos citados en cada fila).
- `maverick775/AVPxGPRS_SIM900` @ `d5d9e4cfaf142175cd879a54cdc1f12a782e5ee0`, `d12395cf2c50c9303ce1d95e705c6c8645953892`, `4de661834f36e7b40b169911b81c2f6b47244b00`.
- SIMCom, *A7670 Series Hardware Design* V1.00 (2020-06-09): https://www.elecrow.com/download/product/CRT01260S/A7670_Series_Hardware_Design_V1.00.pdf
- SIMCom, *LTE Cat 1 Module A7670G* V 2021.11: https://files.seeedstudio.com/wiki/edge_box_esp/4G_module_A7670G_Spec.pdf
- Raspberry Pi, *Pico 2 Datasheet* Release 5 (03/07/2026): https://pip-assets.raspberrypi.com/categories/1005-raspberry-pi-pico-2/documents/RP-008299-DS-3-pico-2-datasheet.pdf
- arduino-pico, *Using this core with PlatformIO*: https://arduino-pico.readthedocs.io/en/latest/platformio.html
- TinyGSM `master` @ `ffae5b9a4ef5e2ad0f9d50f9c5fe1b6a399402d4`: https://github.com/vshymanskyy/TinyGSM
- Pendientes de obtener: manual AT A76XX vigente, HD que cubra A7670G, datasheet RP2350 (sección de I/O y erratas), datasheet ATmega2560 (VIH), disposición regulatoria mexicana vigente.
