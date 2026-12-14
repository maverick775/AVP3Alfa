/* Núcleo portable del coprocesador contra un HAL falso (sin hardware). */
#include <string.h>
#include "avp3_core.h"
#include "check.h"

typedef struct {
    uint8_t in[256];
    size_t  in_len, in_pos;
    unsigned wdt_feeds;
} fake_t;

static size_t f_read(void *ctx, avp3_uart_id_t id, uint8_t *buf, size_t cap)
{
    fake_t *f = (fake_t *)ctx;
    size_t n = 0;
    if (id != AVP3_UART_BRIDGE) return 0;
    while (n < cap && f->in_pos < f->in_len) buf[n++] = f->in[f->in_pos++];
    return n;
}
static size_t f_write(void *ctx, avp3_uart_id_t id, const uint8_t *b, size_t l) { (void)ctx; (void)id; (void)b; return l; }
static void f_gw(void *ctx, avp3_gpio_id_t id, uint8_t lv) { (void)ctx; (void)id; (void)lv; }
static uint8_t f_gr(void *ctx, avp3_gpio_id_t id) { (void)ctx; (void)id; return 0; }
static avp3_hal_status_t f_nr(void *ctx, uint32_t a, uint8_t *b, size_t l) { (void)ctx; (void)a; (void)b; (void)l; return AVP3_HAL_ERR_IO; }
static avp3_hal_status_t f_nw(void *ctx, uint32_t a, const uint8_t *b, size_t l) { (void)ctx; (void)a; (void)b; (void)l; return AVP3_HAL_ERR_IO; }
static uint32_t f_now(void *ctx) { (void)ctx; return 0; }
static void f_wdt(void *ctx) { ((fake_t *)ctx)->wdt_feeds++; }

int main(void)
{
    fake_t fk;
    avp3_hal_t hal = { 0, f_read, f_write, f_gw, f_gr, f_nr, f_nw, f_now, f_wdt };
    avp3_core_t core;
    avp3_frame_t fr;
    size_t n, i;
    uint32_t got = 0;

    memset(&fk, 0, sizeof fk);
    hal.ctx = &fk;
    memset(&fr, 0, sizeof fr);
    fr.type = AVP3_T_HEARTBEAT; fr.sess = 0x1234; fr.len = 3;
    fr.payload[0] = 0; fr.payload[1] = 1; fr.payload[2] = 2;

    /* Dos tramas seguidas: el core las recibe en ticks acotados. */
    n = avp3_frame_encode(&fr, fk.in, sizeof fk.in);
    CHECK(n > 0);
    memcpy(fk.in + n, fk.in, n);
    fk.in_len = 2 * n;

    avp3_core_init(&core, AVP3_PROG_BRIDGE);
    for (i = 0; i < 4; i++) got += avp3_core_tick(&core, &hal);
    CHECK(got == 2 && core.frames_rx == 2);
    CHECK(core.last_rx.sess == 0x1234 && core.last_rx.len == 3);
    CHECK(fk.wdt_feeds == 4);   /* el Bridge progresó en cada tick */

    /* Si un servicio requerido no progresa (ModemService aún no existe), no se alimenta el watchdog. */
    fk.wdt_feeds = 0;
    avp3_core_init(&core, AVP3_PROG_BRIDGE | AVP3_PROG_MODEM);
    for (i = 0; i < 4; i++) (void)avp3_core_tick(&core, &hal);
    CHECK(fk.wdt_feeds == 0);

    return DONE();
}
