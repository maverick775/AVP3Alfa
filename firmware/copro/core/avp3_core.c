/* AVP3Alfa — núcleo portable del coprocesador. Estado: [Propuesta]. */
#include <string.h>
#include "avp3_core.h"

void avp3_core_init(avp3_core_t *c, uint8_t required_progress)
{
    memset(c, 0, sizeof *c);
    avp3_rx_init(&c->bridge_rx);
    c->required = required_progress;
}

static uint32_t bridge_tick(avp3_core_t *c, const avp3_hal_t *hal)
{
    uint8_t buf[AVP3_CORE_RX_BUDGET];
    size_t n = hal->uart_read(hal->ctx, AVP3_UART_BRIDGE, buf, sizeof buf);
    size_t i;
    uint32_t got = 0;
    for (i = 0; i < n; i++) {
        if (avp3_rx_push(&c->bridge_rx, buf[i], &c->last_rx)) {
            got++;
            /* TODO(G3): despachar según docs/bridge/especificacion.md. */
        }
    }
    c->frames_rx += got;
    c->progress |= AVP3_PROG_BRIDGE;   /* el servicio completó su paso sin bloquear */
    return got;
}

uint32_t avp3_core_tick(avp3_core_t *c, const avp3_hal_t *hal)
{
    uint32_t got = bridge_tick(c, hal);
    /* TODO(G3): modem_tick(); directory_tick(); diagnostics_tick(); */
    if ((c->progress & c->required) == c->required) {
        hal->wdt_feed(hal->ctx);
        c->progress = 0;
    }
    return got;
}
