# AGENTS.md — AVP3Alfa

Instrucciones para agentes de IA y colaboradores que trabajen en este repositorio.

## Qué es este proyecto

Modernización de equipos AVP (Alarma Vecinal Programable) instalados. Primer resultado: la alarma clásica modernizada. Servicios web y LoRa tienen gates propios y no bloquean lo anterior.

- **MEGA2560 instalado:** núcleo local de alarma. RF 433 MHz, sirena y salidas, política de admisión y rearme, tabla RF persistente.
- **Coprocesador de servicios:** único propietario del puerto AT del módem, directorio de contactos, autorización E.164, notificaciones, persistencia y diagnóstico. **Selección pendiente (DB-11):** ESP32 (p. ej. ESP32-S3) o Raspberry Pi Pico 2 W (RP2350). En ambos, Wi-Fi/BLE deshabilitados por defecto o solo en modo servicio. En este documento, "Pico" en textos anteriores significa "coprocesador".
- **Módem:** SIMCom A7670G-LABE en portadora HAISEN "CAT1 24x24" es el **candidato de banco** (referencia: foto del vendedor, no hoja de datos). No expone RESET ni RI: la detección de llamadas y SMS es solo por URC.
- **Placa de desarrollo:** Arduino Mega2560 "V2" (revisión exacta por confirmar). Equipos de campo: según censo.
- **Operadores:** Telcel para el servicio clásico; Emnify como objetivo de datos. Primera entrega: **solo Telcel** (DB-9 U1). La operación simultánea está pendiente y no debe asumirse.

Propietario del producto y única autoridad de aprobación: Erick Martínez.

## Orden de prioridades

1. Funcionamiento local de la alarma.
2. Seguridad de permisos y configuración.
3. Fiabilidad y recuperación.
4. Compatibilidad de campo.
5. Mantenibilidad y diagnóstico.
6. Funciones nuevas y coste.

Si dos requisitos chocan, gana el de número menor. Si no está claro, se pregunta al propietario; no se elige en silencio.

## Leer antes de proponer cambios

0. `docs/00_indice.md` — mapa de la documentación.
1. `docs/decisiones/` — registro de decisiones y ADR. Un ADR en estado PROPUESTO no es una decisión. Las marcadas [PROP-LB] son línea base de trabajo del propietario (2026-11-30): se usan para avanzar, pero no autorizan banco, flasheo ni comunicaciones.
2. `docs/contrato-mega-pico.md` — quién decide y quién ejecuta cada función.
3. `docs/bridge/` — especificación del protocolo. Los códigos se definen ahí, no en cabeceras de C.
4. `docs/matriz-funcional.md` — comportamiento del clásico que no debe cambiar por accidente.
5. `docs/referencia/herencia.md` — clase de cada módulo del LTS antes de traer código.

## Referencia de comportamiento

El comportamiento heredado se toma de `maverick775/AVP-2SIM`, rama `lts/integration`, **siempre por SHA completo**, junto con el gitlink de `src/lib/AVPxGPRS_SIM900` de ese mismo commit. El campo `branch` de `.gitmodules` no fija nada. Los valores vigentes están en `docs/referencia/LTS_REF.env` y `tools/fetch_reference.sh` clona esa referencia en `reference/` (ignorado por git, push deshabilitado).

- Código traído del LTS: llega en un PR propio, con la ruta y el SHA de origen en la cabecera del archivo, y su fila de `herencia.md` aprobada.

- No copiar código del LTS sin clasificarlo: mantener en MEGA / encapsular / portar al coprocesador / reimplementar conservando contrato / retirar con aprobación.
- El repositorio LTS es de solo lectura desde aquí. Nada de este proyecto autoriza commits, merges o tags en él.
- No dar por hecho que un módulo existe por aparecer en un documento. Verificar en código. Ejemplo conocido: `RCManager` no existe.

## Clasificación de evidencia (obligatoria en documentos y PR)

- Confirmado por el propietario.
- Verificado en código o documentación primaria (archivo y SHA, o documento, versión y sección).
- Resultado de banco reportado, no reproducido.
- Propuesta de diseño.
- Hipótesis.
- Pendiente de decisión o prueba.

Separar siempre lo medido de lo calculado. No inventar contenidos de archivos, resultados de pruebas, compilaciones ni mediciones.

## Reglas duras de arquitectura

- Un solo cliente AT: el coprocesador. Nunca dos salidas UART a una misma entrada.
- El MEGA no maneja números telefónicos ni textos de SMS.
- El coprocesador no conmuta sirena ni salidas: solicita al MEGA.
- La alarma local no espera al coprocesador, al módem, a la nube ni a la SD.
- Autorización solo por coincidencia E.164 completa contra un directorio válido. Prohibido autorizar por alias, por `<alpha>`, por sufijo, por CRC o por hash truncado.
- Error, timeout, dato ambiguo o configuración inválida → rechazo.
- CRC detecta corrupción accidental; no autentica.
- Una configuración antigua no puede reactivar permisos retirados. Las generaciones solo crecen.
- `+CMGS` significa "aceptado por la red" (`SMS_SUBMITTED`). No existe el estado "entregado a la persona".
- No cambiar a un solo MCU, ni cambiar de módem, ni fijar el coprocesador, sin decisión comparativa aprobada.

## Reglas de firmware

MEGA (ATmega2560, 8 KB de SRAM):
- Sin `new`, `malloc`, `realloc` ni `String` en ejecución. Buffers y colas de tamaño fijo.
- Cadenas en Flash.
- Cada PR que toque el MEGA reporta `.data` + `.bss` y `min_ever` de pila medidos, con el comando y la toolchain usados. Línea base DB-8: `.data` + `.bss` ≤ 6116 B y `min_ever` ≥ 600 B, medidos contra el esqueleto sin software celular (`tools/build_mega.sh`).
- Sin esperas indefinidas. Las escrituras en EEPROM son cooperativas.
- Toolchain de referencia hasta nueva decisión: `arduino-cli` 1.5.1, core `arduino:avr` 1.8.8, `avr-gcc` 7.3.0.
- Puertos: el bridge usa `Serial1` o `Serial2`; `Serial3` también está libre (corrección C-01). El transmisor a repetidores usa el pin 13.
- LED de estado del shield manejado por la MEGA (DB-5); los beeps no cambian.

Coprocesador (ESP32-S3 o Pico 2 W, DB-11 pendiente):
- Capa HAL en `firmware/copro/hal/avp3_hal.h` (`uart`, `gpio`, `nvm`, `timer`, `watchdog`), no bloqueante y sin SDK. Los servicios (`Bridge`, `ModemService`, `Directory`, `Diagnostics`) viven en `firmware/copro/core/`, no incluyen cabeceras del Pico SDK ni de ESP-IDF y se prueban en host con un HAL falso. Cada MCU es un port en `firmware/copro/ports/`.
- Política de memoria explícita: qué se asigna al iniciar y qué nunca se asigna en ejecución. Auditar lo que asignan el SDK y las librerías.
- Colas acotadas; ninguna tarea bloquea la atención al MEGA.
- Dos núcleos no son aislamiento de fallos.
- Versiones de plataforma y librerías fijadas en el repositorio (Pico SDK o ESP-IDF con tag fijado). Sin TinyGSM.
- Radio Wi-Fi/BLE sin inicializar por defecto; habilitarla requiere decisión aprobada.
- Configuración activa en NVM no extraíble (FRAM/EEPROM externa o flash A/B; ADR-002 PROPUESTO, sujeto a DB-11); la SD nunca es autoridad ni requisito de arranque.
- El contador `boot` se compromete en NVM antes del primer `HELLO`.
- Verificación real del módem (`AT+CFUN?`), no solo respuesta a `AT`.

Ambos:
- Watchdog basado en progreso real, no en un pulso periódico.
- Recuperación por niveles con límite de intentos; sin bucles de reinicio.
- Registros acotados. Los números telefónicos se enmascaran en los registros.
- Tiempo monotónico para todo temporizador de seguridad; la fecha y hora no intervienen.

## Protocolo MEGA–coprocesador

- Trama binaria COBS + CRC-16/CCITT-FALSE (DB-3 [PROP-LB]). Implementación única en `lib/AVP3Alfa_Bridge`, compartida por MEGA, coprocesador y pruebas de host: no se duplica en cada firmware.
- Campos de ancho fijo, little-endian, definidos en la especificación. No se transmiten estructuras de C ni valores implícitos de enums.
- Tras un reinicio de la MEGA no se reemite un comando pendiente; el coprocesador avisa "no se pudo confirmar, repita" (DB-4 a).
- Cualquier cambio de formato cambia la versión y actualiza la especificación en el mismo PR.
- Un ACK de enlace solo confirma recepción. Distinguir recepción, aceptación, persistencia y ejecución.
- Un reintento nunca puede ejecutar dos veces una activación.

## Documentación de componentes

No declarar como definitivos pinouts, tensiones, tiempos, footprints ni compatibilidad mecánica sin la hoja de datos del componente **y** de la portadora exactos, con versión. Un valor tomado de un documento que no cubre el SKU adquirido se marca como provisional.

## No hacer sin autorización explícita del propietario

- Merges, tags o push a `main`. Commits y push a ramas de trabajo de este repositorio solo cuando el propietario los haya autorizado para esa tarea.
- Cualquier cambio en el repositorio LTS.
- Flashear placas, fabricar, ejecutar pruebas físicas.
- Enviar SMS, hacer llamadas o generar tráfico de datos con coste.
- Activar sirenas, relevadores u otras cargas.
- Cambiar un comportamiento visible para el cliente (textos de SMS, comandos, permisos, tiempos de sirena, numeración de controles).
- Fijar fechas de entrega.

## Estructura del repositorio

```
lib/AVP3Alfa_Bridge/   librería compartida C99 (COBS, CRC-16, trama). Sin malloc. Formato de librería Arduino.
firmware/mega/         sketch de la MEGA2560 (núcleo local)
firmware/copro/        coprocesador: hal/, core/ (servicios portables), ports/rp2350, ports/esp32
tests/host/            pruebas de host (CMake + ctest); corren en CI en cada PR
tools/                 compilación sin flasheo, referencia LTS, utilidades
hardware/shield/       shield de la MEGA (KiCad, cuando exista; reservas sin poblar para LoRa y LED de estado)
docs/                  especificaciones, decisiones, pruebas, referencia, histórico
```

## Comandos

- Pruebas de host: `cmake -S tests/host -B build/host && cmake --build build/host && ctest --test-dir build/host --output-on-failure`
- MEGA, compilar sin flashear: `tools/build_mega.sh`
- Coprocesador: núcleo probado en host con las pruebas de arriba; ports en `firmware/copro/ports/*/README.md`
- Referencia LTS (solo lectura): `tools/fetch_reference.sh`

## Ramas

- `main`: protegida; solo entra por PR revisado por el propietario.
- Trabajo en `feat/…`, `fix/…`, `docs/…`; un tema por PR.
- Los tags los crea solo el propietario.

## Forma de cada tarea

Objetivo · Evidencia · Propuesta · Impacto · Prueba · Criterio de aceptación · Pendientes y autorización requerida.

## Gates

G0 requisitos y baseline · G1 arquitectura y riesgos · G2 componentes e interfaces · G3 prototipos aislados · G4 integración · G5 validación · G6 PCB y piloto · G7 producción. Servicios web y LoRa: gates separados.

## Idioma

Documentos y mensajes en español. Identificadores, código y nombres técnicos en inglés cuando sea más preciso.
