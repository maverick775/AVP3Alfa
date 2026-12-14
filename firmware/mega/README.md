# Firmware MEGA2560 (núcleo local)

Placa de desarrollo: Arduino Mega2560 "V2" [PROP-LB LB-01]; revisión exacta R2/R3 o clon por confirmar.

## Compilar (sin flashear)

```sh
tools/build_mega.sh            # compila y reporta .data/.bss con avr-size
```

Toolchain de referencia (AGENTS.md): `arduino-cli` 1.5.1, `arduino:avr` 1.8.8, `avr-gcc` 7.3.0.
La librería compartida se pasa con `--library lib/AVP3Alfa_Bridge`.

**Flashear está prohibido sin autorización explícita del propietario** (DB-10.3 sigue sin autorizar).

## Medición DB-8

Cada PR que toque la MEGA reporta `.data` + `.bss` (≤ 6116 B) y `min_ever` (≥ 600 B), con el comando y la toolchain.
`min_ever` solo puede medirse en placa (`avp3_stack_min_ever()`), y eso requiere autorización de banco.
