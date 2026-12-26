/*
 * AVP3Alfa — ModemService: contrato público. Estado: [Propuesta], fase F2. Sin implementación.
 *
 * Sustituye en el coprocesador a SIM800Manager (AVP-2SIM @ 9a801248), sin la clase GPRS.
 * Usa solo avp3_at y avp3_hal. Diseño: docs/diseno/modem-service.md
 *
 *  - Ninguna función espera al módem. Los resultados llegan por avp3_modem_event_t.
 *  - No conoce contactos, permisos, alarmas ni textos: eso es de Directory y de la capa superior.
 *  - Los números se entregan tal como llegan del módem; normalizar y autorizar es de Directory.
 */
#ifndef AVP3_MODEM_H
#define AVP3_MODEM_H
#include <stdbool.h>
#include <stdint.h>
#include "avp3_at.h"
#include "avp3_hal.h"
#ifdef __cplusplus
extern "C" {
#endif

#define AVP3_PHONE_MAX  17u   /* E.164: '+', 15 dígitos y '\0' */
#define AVP3_SMS_MAX    161u  /* un SMS GSM-7 y '\0' */
#define AVP3_SMSQ_LEN   8u    /* igual que el LTS */

/* Equivalen a ModemState_t. RADIO_OFF es nuevo: responde a AT, pero CFUN? no es 1. */
typedef enum {
    AVP3_MDM_OFF = 0, AVP3_MDM_BOOTING, AVP3_MDM_CONFIGURING, AVP3_MDM_READY,
    AVP3_MDM_RADIO_OFF, AVP3_MDM_SUSPECT, AVP3_MDM_RECOVERING, AVP3_MDM_DEAD, AVP3_MDM_DORMANT
} avp3_modem_state_t;

/* Equivalen a NetworkHealth_t. */
typedef enum {
    AVP3_NET_UNKNOWN = 0, AVP3_NET_READY, AVP3_NET_PASSIVE, AVP3_NET_DEGRADED,
    AVP3_NET_NOSIGNAL, AVP3_NET_SUSPECT, AVP3_NET_LOST, AVP3_NET_RECOVERING
} avp3_net_health_t;

typedef enum { AVP3_SMS_P_ALARM = 0, AVP3_SMS_P_NORMAL, AVP3_SMS_P_LOW } avp3_sms_prio_t;

typedef enum {
    AVP3_SMS_SUBMITTED = 0,  /* llegó +CMGS: <mr>. Aceptado por la red, NO entregado */
    AVP3_SMS_UNKNOWN,        /* se envió el texto y no hubo respuesta: pudo salir */
    AVP3_SMS_REJECTED,       /* +CMS ERROR; código en cms_err */
    AVP3_SMS_NO_CREDIT,      /* código de saldo según el perfil del módem */
    AVP3_SMS_EXPIRED,        /* venció en la cola */
    AVP3_SMS_EVICTED         /* cedió su lugar a uno más urgente */
} avp3_sms_result_t;

typedef enum {
    AVP3_EV_STATE = 0, AVP3_EV_NET, AVP3_EV_CALL, AVP3_EV_SMS_IN, AVP3_EV_SMS_OUT
} avp3_modem_event_type_t;

/* Los punteros solo valen durante la llamada. */
typedef struct {
    avp3_modem_event_type_t type;
    union {
        avp3_modem_state_t state;
        avp3_net_health_t  net;
        /* Confirmada con AT+CLCC. number vacío: identidad oculta o ilegible, rechazar. */
        struct { const char *number; uint8_t ton; } call;
        struct { const char *number; uint8_t ton; const char *text; bool truncated; } sms_in;
        struct { uint16_t id; avp3_sms_result_t result; uint8_t mr; int32_t cms_err; } sms_out;
    } u;
} avp3_modem_event_t;

typedef void (*avp3_modem_event_fn)(void *ctx, const avp3_modem_event_t *ev);

/* Todo lo que cambia de un módem a otro. */
typedef struct {
    const char    *name;
    const char *const *boot_urc;   /* avisos de arranque, terminado en NULL */
    const char *const *config;     /* comandos de configuración, terminado en NULL */
    const int16_t *no_credit_cms;  /* códigos +CMS de saldo, terminado en -1 */
    uint32_t boot_ms;              /* espera máxima de arranque */
    uint32_t pwrkey_on_ms, pwrkey_off_ms, rail_off_ms;
    uint32_t cmgs_ms;              /* espera de +CMGS tras Ctrl-Z */
} avp3_modem_profile_t;

extern const avp3_modem_profile_t avp3_profile_sim800l;   /* referencia de banco */
extern const avp3_modem_profile_t avp3_profile_a7670g;    /* [Pendiente] manual AT A76XX */

typedef struct avp3_modem avp3_modem_t;   /* se definirá en F2; memoria estática del llamador */

void avp3_modem_init(avp3_modem_t *m, const avp3_modem_profile_t *p, avp3_modem_event_fn fn, void *ctx);

/* Un paso acotado. Devuelve true si hubo progreso real (para AVP3_PROG_MODEM). */
bool avp3_modem_tick(avp3_modem_t *m, const avp3_hal_t *hal);

/* Encola una copia. Devuelve un id distinto de 0, o 0 si no se aceptó. */
uint16_t avp3_modem_send_sms(avp3_modem_t *m, const char *e164, const char *text, avp3_sms_prio_t prio);

bool avp3_modem_hangup(avp3_modem_t *m);
bool avp3_modem_request_restart(avp3_modem_t *m);   /* pasa por el árbitro de recuperación */

avp3_modem_state_t avp3_modem_state(const avp3_modem_t *m);
avp3_net_health_t  avp3_modem_net(const avp3_modem_t *m);
bool               avp3_modem_can_send(const avp3_modem_t *m);

#ifdef __cplusplus
}
#endif
#endif
