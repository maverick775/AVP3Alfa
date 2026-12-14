/*
 * AVP3Alfa — port RP2350 (Pico 2 W) del coprocesador.
 * Estado: [Propuesta], gate G3. Sin módem ni NVM todavía; no compilado en esta
 * sesión (falta fijar el tag del Pico SDK).
 *
 * El port solo implementa avp3_hal_t; la lógica vive en core/.
 * Modelo (ADR-002): núcleo 0 cooperativo; UART por DMA a buffers circulares
 * [Pendiente]; núcleo 1 sin uso; watchdog solo con progreso real; sin malloc
 * después de init; radio CYW43 sin inicializar.
 */
#include "pico/stdlib.h"
#include "hardware/uart.h"
#include "hardware/watchdog.h"
#include "avp3_hal.h"
#include "avp3_core.h"

#define BRIDGE_UART  uart1          /* [Pendiente] pines según ICD del shield */
#define BRIDGE_BAUD  38400u         /* [Pendiente] B-02 */

static size_t p_uart_read(void *ctx, avp3_uart_id_t id, uint8_t *buf, size_t cap)
{
    size_t n = 0;
    (void)ctx;
    if (id != AVP3_UART_BRIDGE) return 0;          /* TODO(G3): UART del módem */
    while (n < cap && uart_is_readable(BRIDGE_UART)) buf[n++] = (uint8_t)uart_getc(BRIDGE_UART);
    return n;
}
static size_t p_uart_write(void *ctx, avp3_uart_id_t id, const uint8_t *buf, size_t len)
{
    size_t n = 0;
    (void)ctx;
    if (id != AVP3_UART_BRIDGE) return 0;
    while (n < len && uart_is_writable(BRIDGE_UART)) uart_putc_raw(BRIDGE_UART, (char)buf[n++]);
    return n;
}
static void    p_gpio_write(void *ctx, avp3_gpio_id_t id, uint8_t lv) { (void)ctx; (void)id; (void)lv; }  /* TODO(G3) */
static uint8_t p_gpio_read(void *ctx, avp3_gpio_id_t id) { (void)ctx; (void)id; return 0; }
static avp3_hal_status_t p_nvm_read(void *ctx, uint32_t a, uint8_t *b, size_t l)
{ (void)ctx; (void)a; (void)b; (void)l; return AVP3_HAL_ERR_IO; }  /* fail-closed hasta tener NVM */
static avp3_hal_status_t p_nvm_write(void *ctx, uint32_t a, const uint8_t *b, size_t l)
{ (void)ctx; (void)a; (void)b; (void)l; return AVP3_HAL_ERR_IO; }
static uint32_t p_now_ms(void *ctx) { (void)ctx; return to_ms_since_boot(get_absolute_time()); }
static void     p_wdt_feed(void *ctx) { (void)ctx; watchdog_update(); }

static const avp3_hal_t g_hal = {
    0, p_uart_read, p_uart_write, p_gpio_write, p_gpio_read,
    p_nvm_read, p_nvm_write, p_now_ms, p_wdt_feed
};
static avp3_core_t g_core;

int main(void)
{
    stdio_init_all();
    uart_init(BRIDGE_UART, BRIDGE_BAUD);
    /* TODO(G3): nvm_init(); boot_counter_commit() ANTES del primer HELLO (ADR-002). */
    avp3_core_init(&g_core, AVP3_PROG_BRIDGE);
    /* TODO(G3): watchdog_enable() con timeout acordado [Pendiente]. */
    for (;;) {
        (void)avp3_core_tick(&g_core, &g_hal);
        tight_loop_contents();
    }
}
