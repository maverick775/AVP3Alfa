# Port Raspberry Pi Pico 2 W (RP2350) — [Propuesta]

Candidato a coprocesador junto con ESP32-S3 (selección [Pendiente], DB-11). Implementa `hal/avp3_hal.h`
y enlaza `core/` sin cambios.

- Placa: `PICO_BOARD=pico2_w` ([Verificado]: `src/boards/include/boards/pico2_w.h` existe en pico-sdk 2.1.0, 2.1.1 y 2.2.0).
- Radio CYW43 **no inicializada** por defecto: no se enlaza `pico_cyw43_arch` [Propuesta].
- Toolchain ADR-002 T1: Pico SDK como submódulo en `firmware/copro/ports/rp2350/pico-sdk` con tag fijado [Pendiente: tag exacto]. Sin TinyGSM.

```sh
git submodule update --init firmware/copro/ports/rp2350/pico-sdk
cmake -S firmware/copro/ports/rp2350 -B build/rp2350 && cmake --build build/rp2350
```

Persistencia ADR-002 N2 (FRAM SPI 64 KB en el shield) es [Propuesta] del ADR y depende de la selección del MCU.
