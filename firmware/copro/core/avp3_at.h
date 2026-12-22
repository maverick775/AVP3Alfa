/*
 * AVP3Alfa — motor AT: única puerta al módem. Estado: [Propuesta], fase F1.
 * Probado solo en host; sin módem real. Diseño: docs/decisiones/ADR-003-motor-at.md
 *
 * Escrito desde cero: no contiene código de TinyGSM, AVPxGPRS_SIM900 ni AVP-2SIM.
 *
 *  - No bloquea: avp3_at_poll() procesa como mucho AVP3_AT_RX_BUDGET bytes y vuelve.
 *  - Una transacción a la vez. Termina con una línea final completa o por timeout.
 *  - Una línea ajena al comando se entrega como aviso (URC), no se descarta.
 *  - El texto de un SMS se lee por longitud, nunca por líneas.
 *  - Ante datos incoherentes: AVP3_AT_PROTO y cuarentena. Todo lo recibido se
 *    descarta hasta que haya AVP3_AT_QUIET_MS de silencio.
 *  - No alimenta el watchdog, no asigna memoria y no depende de ningún SDK.
 *
 * Requiere eco apagado (ATE0) antes de enviar SMS.
 */
#ifndef AVP3_AT_H
#define AVP3_AT_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "avp3_hal.h"
#ifdef __cplusplus
extern "C" {
#endif

#define AVP3_AT_LINE_MAX   256u   /* incluye el '\0' */
#define AVP3_AT_TX_MAX     352u   /* un segmento SMS en PDU hexadecimal cabe */
#define AVP3_AT_RX_BUDGET  64u    /* bytes por poll */
#define AVP3_AT_QUIET_MS   500u   /* [Propuesta] ajustar en banco */
#define AVP3_AT_QUEUE_MS   5000u  /* espera máxima antes de poder transmitir */

typedef enum {
    AVP3_AT_IDLE = 0,
    AVP3_AT_QUEUED,    /* aceptado; se transmite al vaciar RX o acabar la cuarentena */
    AVP3_AT_BUSY,
    AVP3_AT_PROMPT,    /* el módem pidió el cuerpo: avp3_at_send_body() o avp3_at_abort() */
    /* Finales: */
    AVP3_AT_OK,        /* el llamador debe comprobar además avp3_at_t.matched */
    AVP3_AT_ERROR,
    AVP3_AT_CMS,       /* código en avp3_at_t.err */
    AVP3_AT_CME,
    AVP3_AT_TIMEOUT,   /* resultado DESCONOCIDO: un SMS pudo haber salido */
    AVP3_AT_PROTO,     /* respuesta incoherente */
    AVP3_AT_ABORTED
} avp3_at_status_t;

typedef void (*avp3_at_line_fn)(void *ctx, const char *line);

typedef struct {
    const char     *cmd;         /* sin '\r'; se rechaza si trae caracteres de control */
    const char     *prefix;      /* respuesta propia ("+CSQ:") o NULL. Debe seguir viva */
    uint32_t        timeout_ms;
    bool            want_prompt; /* AT+CMGS */
    avp3_at_line_fn on_line;     /* líneas que empiezan por prefix; puede ser NULL */
    void           *ctx;
} avp3_at_req_t;

typedef struct {
    /* Resultado, solo lectura para el llamador */
    avp3_at_status_t st;
    int32_t  err;            /* código +CMS/+CME, o -1 */
    uint16_t matched;        /* líneas propias recibidas */
    bool     raw_truncated;  /* el SMS no cupo en el destino */
    /* Diagnóstico */
    uint32_t lines_bad;      /* demasiado largas o con caracteres de control */
    uint32_t lines_stray;    /* finales sin comando en curso */
    uint32_t bytes_quarantined;
    /* Interno */
    avp3_at_line_fn on_urc;
    void    *urc_ctx;
    avp3_at_req_t req;
    uint32_t t0, last_rx, timeout;
    char    *raw;
    size_t   raw_cap, raw_len, raw_left;
    size_t   tx_len, tx_pos, len;
    bool     raw_set, in_raw, raw_skip_lf, raw_end, bad, quarantine, body_sent;
    char     line[AVP3_AT_LINE_MAX];
    char     cmd[AVP3_AT_TX_MAX];   /* también buffer de TX del cuerpo */
} avp3_at_t;

void avp3_at_init(avp3_at_t *a, avp3_at_line_fn on_urc, void *urc_ctx);

/* Encola un comando. false: hay otro en curso o el comando no es válido. */
bool avp3_at_start(avp3_at_t *a, const avp3_hal_t *hal, const avp3_at_req_t *req);

/* Solo desde on_line, con la cabecera +CMGR:/+CMGL:: los n bytes siguientes son
 * datos y se copian en dst (terminado en '\0'). Si la cabecera no se entiende, no
 * se llama: el motor falla cerrado con AVP3_AT_PROTO. */
void avp3_at_expect_raw(avp3_at_t *a, char *dst, size_t cap, size_t n);

/* En AVP3_AT_PROMPT: envía cuerpo + Ctrl-Z. false: fuera de estado o no cabe. */
bool avp3_at_send_body(avp3_at_t *a, const avp3_hal_t *hal, const char *body, uint32_t timeout_ms);

/* Cancela la transacción. Si ya se había pedido el cuerpo, envía ESC. */
void avp3_at_abort(avp3_at_t *a, const avp3_hal_t *hal);

void avp3_at_poll(avp3_at_t *a, const avp3_hal_t *hal);

static inline bool avp3_at_done(const avp3_at_t *a) { return a->st >= AVP3_AT_OK; }

#ifdef __cplusplus
}
#endif
#endif
