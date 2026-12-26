# AVP3Alfa

Modernización de la Alarma Vecinal Programable (AVP) instalada: la **MEGA2560** sigue siendo el núcleo local de alarma y un **coprocesador** se suma como dueño del módem celular. Candidatos: **ESP32 (p. ej. ESP32-S3)** o **Raspberry Pi Pico 2 W**; la selección está pendiente (DB-11).

> Estado: **G2/G3, desarrollo.** Nada de este repositorio está validado en banco ni en campo. No es firmware de producción.
> Lo vigente en campo sigue siendo `maverick775/AVP-2SIM` (baseline 2.7.3); la referencia de comportamiento es su rama `lts/integration` por SHA (`docs/referencia/LTS_REF.env`).

## Arquitectura

```
 RF 433 MHz ─┐                                   ┌─ SIM Telcel
 Sirena/sal. ─┤  MEGA2560  ──bridge UART──  Coprocesador ──UART AT── A7670G (HAISEN)
 LED estado ─┘  (núcleo local)  COBS+CRC16   ESP32-S3 | Pico 2 W  └─ NVM no extraíble (config)
```

- La alarma local nunca espera al coprocesador, al módem ni a la nube.
- El coprocesador es el único cliente AT; la MEGA no maneja números ni textos de SMS.
- Detalle: `docs/contrato-mega-pico.md` y `docs/bridge/especificacion.md`.

## Contenido

| Ruta | Qué es |
|---|---|
| `lib/AVP3Alfa_Bridge/` | Librería AVP3-Alfa compartida (C99, sin memoria dinámica): COBS, CRC-16/CCITT-FALSE y trama del bridge |
| `firmware/mega/` | Esqueleto del sketch de la MEGA (sin software celular) para medir SRAM (DB-8) |
| `firmware/copro/` | Coprocesador: HAL (`uart`, `gpio`, `nvm`, `timer`, `watchdog`), servicios portables en `core/` y ports `rp2350` (Pico 2 W) y `esp32` (pendiente) |
| `tests/host/` | Pruebas de host de la librería y del núcleo del coprocesador |
| `tools/` | Compilación sin flasheo, clon de la referencia LTS |
| `hardware/shield/` | Shield de la MEGA (pendiente de esquemático) |
| `docs/` | Especificaciones, decisiones, pruebas y referencia. Empieza por `docs/00_indice.md` |

## Empezar

```sh
cmake -S tests/host -B build/host && cmake --build build/host && ctest --test-dir build/host --output-on-failure
tools/build_mega.sh        # requiere arduino-cli 1.5.1 + arduino:avr 1.8.8; NO flashea
```

## Reglas

Colaboradores y agentes: **`AGENTS.md`** es obligatorio. Resumen: evidencia clasificada en cada PR, nada de flasheo, banco, SMS o llamadas sin autorización explícita del propietario, y el repositorio LTS es de solo lectura.

## Colaborar

Lee [`CONTRIBUTING.md`](CONTRIBUTING.md). Se puede ayudar sin hardware: el núcleo del coprocesador se prueba en PC. *English issues and pull requests are welcome.* Las fallas de seguridad se reportan en privado, según [`SECURITY.md`](SECURITY.md).

## Licencia y créditos

Licencia [MIT](LICENSE). AVP nació sobre la librería [GPRS_SIM900](https://github.com/Seeed-Studio/GPRS_SIM900) de Seeed Studio; sus autores y aportes están en [`THIRD_PARTY_NOTICES.md`](THIRD_PARTY_NOTICES.md).

Propietario y autoridad de aprobación: Erick Martínez.
