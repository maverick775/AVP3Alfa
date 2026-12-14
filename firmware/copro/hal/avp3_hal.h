/*
 * AVP3Alfa — HAL del coprocesador (uart, gpio, nvm, timer, watchdog).
 * Estado: [Propuesta], gate G2/G3. La selección del coprocesador (ESP32-S3 vs
 * Raspberry Pi Pico 2 W) está [Pendiente]: esta interfaz existe para que la
 * lógica de servicios (core/) sea la misma en ambos y se pruebe en host.
 *
 * Reglas:
 *  - C99, sin memoria dinámica, sin dependencias de Pico SDK ni de ESP-IDF.
 *  - Todas las operaciones son NO bloqueantes: devuelven lo que pudieron hacer.
 *  - Los identificadores son lógicos; cada port los traduce a pines/periféricos.
 *    Ningún pin físico se fija aquí (ICD del shield [Pendiente]).
 *  - El tiempo es monotónico (ms desde arranque, envuelve a 2^32). La fecha y
 *    hora nunca intervienen en temporizadores de seguridad.
 */
#ifndef AVP3_HAL_H
#define AVP3_HAL_H
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif

/* UART lógicas. */
typedef enum {
    AVP3_UART_BRIDGE = 0,   /* MEGA2560 <-> coprocesador (Serial1/Serial2 del MEGA) */
    AVP3_UART_MODEM  = 1,   /* único cliente AT del módem */
    AVP3_UART_COUNT
} avp3_uart_id_t;

/* Salidas/entradas lógicas. [Propuesta]: el árbol de potencia y el header
 * HAISEN (PWR-K, sin RESET/RI/STATUS) definen cuáles existen realmente. */
typedef enum {
    AVP3_GPIO_MODEM_RAIL_EN = 0,  /* corte duro del rail del módem */
    AVP3_GPIO_MODEM_PWRKEY  = 1,  /* PWR-K de la portadora */
    AVP3_GPIO_COUNT
} avp3_gpio_id_t;

typedef enum {
    AVP3_HAL_OK = 0,
    AVP3_HAL_BUSY,        /* reintentar más tarde (p. ej. NVM ocupada) */
    AVP3_HAL_ERR_RANGE,
    AVP3_HAL_ERR_IO
} avp3_hal_status_t;

typedef struct avp3_hal {
    void *ctx;  /* estado del port; el core no lo interpreta */

    /* uart: lee hasta `cap` bytes disponibles; escribe lo que quepa. */
    size_t (*uart_read)(void *ctx, avp3_uart_id_t id, uint8_t *buf, size_t cap);
    size_t (*uart_write)(void *ctx, avp3_uart_id_t id, const uint8_t *buf, size_t len);

    /* gpio */
    void    (*gpio_write)(void *ctx, avp3_gpio_id_t id, uint8_t level);
    uint8_t (*gpio_read)(void *ctx, avp3_gpio_id_t id);

    /* nvm: memoria no extraíble de configuración (FRAM/EEPROM externa o
     * flash A/B, según ADR [Pendiente]). Nunca la microSD. */
    avp3_hal_status_t (*nvm_read)(void *ctx, uint32_t addr, uint8_t *buf, size_t len);
    avp3_hal_status_t (*nvm_write)(void *ctx, uint32_t addr, const uint8_t *buf, size_t len);

    /* timer: ms monotónicos. */
    uint32_t (*now_ms)(void *ctx);

    /* watchdog: solo lo llama el core cuando hubo progreso real. */
    void (*wdt_feed)(void *ctx);
} avp3_hal_t;

#ifdef __cplusplus
}
#endif
#endif
