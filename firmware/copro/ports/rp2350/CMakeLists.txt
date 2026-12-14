# AVP3Alfa — port del coprocesador para Raspberry Pi Pico 2 W (RP2350).
# Estado: [Propuesta]. Selección ESP32-S3 vs Pico 2 W [Pendiente] (DB-11).
# Toolchain ADR-002 T1: Pico SDK + arm-none-eabi-gcc, versiones fijadas.
# El SDK entra como submódulo en ./pico-sdk con tag fijado [Pendiente: tag exacto].
cmake_minimum_required(VERSION 3.13)

set(PICO_BOARD pico2_w)
set(PICO_PLATFORM rp2350-arm-s)
if(NOT DEFINED PICO_SDK_PATH)
  set(PICO_SDK_PATH ${CMAKE_CURRENT_LIST_DIR}/pico-sdk)
endif()
include(${PICO_SDK_PATH}/external/pico_sdk_import.cmake)

project(avp3_copro_rp2350 C CXX ASM)
set(CMAKE_C_STANDARD 11)
pico_sdk_init()

set(COPRO  ${CMAKE_CURRENT_LIST_DIR}/../..)
set(BRIDGE ${COPRO}/../../lib/AVP3Alfa_Bridge/src)
add_executable(avp3_copro
  src/main.c
  ${COPRO}/core/avp3_core.c
  ${BRIDGE}/avp3_cobs.c ${BRIDGE}/avp3_crc16.c ${BRIDGE}/avp3_frame.c)
target_include_directories(avp3_copro PRIVATE ${BRIDGE} ${COPRO}/hal ${COPRO}/core)
target_compile_options(avp3_copro PRIVATE -Wall -Wextra)
# Sin pico_cyw43_arch: la radio queda sin inicializar por defecto.
target_link_libraries(avp3_copro pico_stdlib hardware_uart hardware_dma hardware_spi hardware_watchdog)
pico_enable_stdio_usb(avp3_copro 1)   # consola de servicio (USB CDC)
pico_enable_stdio_uart(avp3_copro 0)
pico_add_extra_outputs(avp3_copro)
