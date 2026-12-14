/*
 * AVP3Alfa — núcleo portable del coprocesador.
 * Estado: [Propuesta], esqueleto G3. Solo el servicio Bridge (recepción) existe;
 * ModemService, Directory y Diagnostics están [Pendiente] (ver core/README.md).
 */
#ifndef AVP3_CORE_H
#define AVP3_CORE_H
#include <stdint.h>
#include "avp3_hal.h"
#include "avp3_bridge.h"
#ifdef __cplusplus
extern "C" {
#endif

/* Bits de progreso por servicio. El watchdog se alimenta solo cuando todos
 * los servicios requeridos reportaron progreso desde la última alimentación. */
#define AVP3_PROG_BRIDGE  0x01u
#define AVP3_PROG_MODEM   0x02u   /* [Pendiente] ModemService */
#define AVP3_PROG_DIR     0x04u   /* [Pendiente] Directory */
#define AVP3_PROG_DIAG    0x08u   /* [Pendiente] Diagnostics */

#define AVP3_CORE_RX_BUDGET 64u   /* bytes máximos del bridge por tick (acotado) */

typedef struct {
    avp3_rx_t    bridge_rx;
    avp3_frame_t last_rx;
    uint32_t     frames_rx;
    uint8_t      progress;
    uint8_t      required;
} avp3_core_t;

void avp3_core_init(avp3_core_t *c, uint8_t required_progress);
/* Un paso cooperativo. No bloquea. Devuelve el número de tramas válidas recibidas. */
uint32_t avp3_core_tick(avp3_core_t *c, const avp3_hal_t *hal);

#ifdef __cplusplus
}
#endif
#endif
