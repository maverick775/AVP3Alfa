/* AVP3Alfa — motor AT. Estado: [Propuesta], fase F1. Contrato en avp3_at.h. */
#include <stdlib.h>
#include <string.h>
#include "avp3_at.h"

#define CTRL_Z 0x1A
#define ESC    0x1B

/* Cabeceras a las que sigue texto escrito por un tercero. */
static const char *const k_literal[] = { "+CMGR:", "+CMGL:", "+CMT:" };
/* Avisos admitidos mientras se espera una de esas cabeceras. Cualquier otra línea
 * podría ser la cabecera corrupta, y lo siguiente sería el texto del SMS. */
static const char *const k_urc[] = { "RING", "+CLIP:", "+CMTI:", "+CREG:", "+CEREG:", "NO CARRIER" };

static bool starts(const char *s, const char *p) { return strncmp(s, p, strlen(p)) == 0; }

static bool any_prefix(const char *s, const char *const *v, size_t n)
{
    size_t i;
    for (i = 0; i < n; i++) if (starts(s, v[i])) return true;
    return false;
}
#define IS_LITERAL(s) any_prefix((s), k_literal, sizeof k_literal / sizeof k_literal[0])
#define IS_URC(s)     any_prefix((s), k_urc, sizeof k_urc / sizeof k_urc[0])

static bool active(const avp3_at_t *a) { return a->st == AVP3_AT_BUSY || a->st == AVP3_AT_PROMPT; }

static void finish(avp3_at_t *a, avp3_at_status_t st)
{
    a->st = st;
    a->tx_len = a->tx_pos = 0;
}

static void quarantine(avp3_at_t *a, uint32_t now)
{
    a->quarantine = true;
    a->last_rx = now;
    a->in_raw = a->raw_end = a->bad = false;
    a->len = 0;
}

static void proto_error(avp3_at_t *a, uint32_t now)
{
    if (active(a)) finish(a, AVP3_AT_PROTO);
    quarantine(a, now);
}

static void tx_pump(avp3_at_t *a, const avp3_hal_t *hal, uint32_t now)
{
    if (a->tx_pos >= a->tx_len) return;
    a->tx_pos += hal->uart_write(hal->ctx, AVP3_UART_MODEM,
                                 (const uint8_t *)a->cmd + a->tx_pos, a->tx_len - a->tx_pos);
    if (a->tx_pos >= a->tx_len) a->t0 = now;   /* el timeout corre desde el último byte */
}

void avp3_at_init(avp3_at_t *a, avp3_at_line_fn on_urc, void *urc_ctx)
{
    memset(a, 0, sizeof *a);
    a->err = -1;
    a->on_urc = on_urc;
    a->urc_ctx = urc_ctx;
}

bool avp3_at_start(avp3_at_t *a, const avp3_hal_t *hal, const avp3_at_req_t *req)
{
    size_t n, i;
    if (a->st == AVP3_AT_QUEUED || active(a)) return false;
    n = strlen(req->cmd);
    if (n == 0 || n + 1 > sizeof a->cmd) return false;
    for (i = 0; i < n; i++)
        if ((uint8_t)req->cmd[i] < 0x20 || req->cmd[i] == 0x7F) return false;   /* inyección de comandos */
    memcpy(a->cmd, req->cmd, n);
    a->cmd[n] = '\r';
    a->req = *req;
    a->req.cmd = NULL;
    a->tx_len = n + 1;                         /* no se transmite hasta AVP3_AT_BUSY */
    a->tx_pos = 0;
    a->err = -1;
    a->matched = 0;
    a->raw_truncated = a->body_sent = false;
    a->timeout = req->timeout_ms;
    a->t0 = hal->now_ms(hal->ctx);
    a->st = AVP3_AT_QUEUED;
    return true;
}

void avp3_at_expect_raw(avp3_at_t *a, char *dst, size_t cap, size_t n)
{
    a->raw = dst;
    a->raw_cap = cap;
    a->raw_len = 0;
    a->raw_left = n;
    a->raw_set = true;
    if (cap) dst[0] = '\0';
}

bool avp3_at_send_body(avp3_at_t *a, const avp3_hal_t *hal, const char *body, uint32_t timeout_ms)
{
    size_t n, i;
    if (a->st != AVP3_AT_PROMPT) return false;
    n = strlen(body);
    if (n + 1 > sizeof a->cmd) return false;
    for (i = 0; i < n; i++) {
        const char c = body[i];
        a->cmd[i] = (c == CTRL_Z || c == ESC) ? '?' : c;   /* cerrarían o anularían el envío */
    }
    a->cmd[n] = CTRL_Z;
    a->tx_len = n + 1;
    a->tx_pos = 0;
    a->body_sent = true;
    a->timeout = timeout_ms;
    a->t0 = hal->now_ms(hal->ctx);
    a->st = AVP3_AT_BUSY;
    return true;
}

static void send_esc(const avp3_hal_t *hal)
{
    const uint8_t esc = ESC;
    (void)hal->uart_write(hal->ctx, AVP3_UART_MODEM, &esc, 1);
}

void avp3_at_abort(avp3_at_t *a, const avp3_hal_t *hal)
{
    if (a->st == AVP3_AT_QUEUED) { finish(a, AVP3_AT_ABORTED); return; }
    if (!active(a)) return;
    if (a->req.want_prompt) send_esc(hal);
    finish(a, AVP3_AT_ABORTED);
    quarantine(a, hal->now_ms(hal->ctx));
}

/* Devuelve true si la línea es un final; deja el estado y el código. */
static bool final_of(const char *s, avp3_at_status_t *st, int32_t *err)
{
    *err = -1;
    if (strcmp(s, "OK") == 0) { *st = AVP3_AT_OK; return true; }
    if (strcmp(s, "ERROR") == 0) { *st = AVP3_AT_ERROR; return true; }
    if (starts(s, "+CMS ERROR:")) *st = AVP3_AT_CMS;
    else if (starts(s, "+CME ERROR:")) *st = AVP3_AT_CME;
    else return false;
    *err = (int32_t)strtol(s + 11, NULL, 10);
    return true;
}

static bool is_echo(const avp3_at_t *a, size_t n)
{
    return !a->body_sent && a->tx_len == n + 1 && memcmp(a->line, a->cmd, n) == 0;
}

static void own_line(avp3_at_t *a, uint32_t now)
{
    const bool literal = IS_LITERAL(a->line);
    a->matched++;
    a->raw_set = false;
    if (a->req.on_line) a->req.on_line(a->req.ctx, a->line);
    if (!literal || !active(a)) return;        /* active: on_line pudo cancelar */
    if (!a->raw_set) { proto_error(a, now); return; }
    a->raw_skip_lf = true;
    a->in_raw = true;
}

static void on_line(avp3_at_t *a, uint32_t now)
{
    const size_t n = a->len;
    const bool bad = a->bad;
    const bool own_literal = active(a) && a->req.prefix && IS_LITERAL(a->req.prefix);
    avp3_at_status_t st;
    int32_t err;

    a->line[n] = '\0';
    a->len = 0;
    a->bad = false;
    if (n == 0 && !bad) return;
    if (bad) {                                 /* nunca se interpreta a medias */
        a->lines_bad++;
        if (own_literal || IS_LITERAL(a->line)) proto_error(a, now);
        return;
    }
    if (final_of(a->line, &st, &err)) {
        if (!active(a)) { a->lines_stray++; return; }
        if (st == AVP3_AT_OK && a->req.want_prompt && !a->body_sent) { proto_error(a, now); return; }
        a->err = err;
        finish(a, st);
        return;
    }
    if (active(a)) {
        if (a->req.prefix && starts(a->line, a->req.prefix)) { own_line(a, now); return; }
        if (is_echo(a, n)) return;
        if (own_literal && !IS_URC(a->line)) { proto_error(a, now); return; }
    }
    if (IS_LITERAL(a->line)) { proto_error(a, now); return; }   /* respuesta tardía: sigue texto ajeno */
    if (a->on_urc) a->on_urc(a->urc_ctx, a->line);
}

static void on_byte(avp3_at_t *a, uint8_t c, uint32_t now)
{
    if (a->quarantine) { a->bytes_quarantined++; return; }
    if (a->in_raw) {
        if (a->raw_skip_lf) { a->raw_skip_lf = false; if (c == '\n') return; }
        if (a->raw_left > 0) {
            if (a->raw_len + 1 < a->raw_cap) { a->raw[a->raw_len++] = (char)c; a->raw[a->raw_len] = '\0'; }
            else a->raw_truncated = true;
            a->raw_left--;
            return;
        }
        a->in_raw = false;
        if (c != '\r') proto_error(a, now);    /* la longitud no coincide con el texto */
        return;
    }
    if (a->len == 0 && !a->bad) {
        if (c == ' ') return;                  /* espacio que sigue a '>' */
        if (c == '>' && a->st == AVP3_AT_BUSY && a->req.want_prompt && !a->body_sent) {
            a->st = AVP3_AT_PROMPT;
            a->t0 = now;
            return;
        }
    }
    if (c == '\r') { on_line(a, now); return; }
    if (c == '\n') return;
    if (c < 0x20 || a->len + 1 >= sizeof a->line) { a->bad = true; return; }
    a->line[a->len++] = (char)c;
}

void avp3_at_poll(avp3_at_t *a, const avp3_hal_t *hal)
{
    uint8_t buf[AVP3_AT_RX_BUDGET];
    const uint32_t now = hal->now_ms(hal->ctx);
    const size_t n = hal->uart_read(hal->ctx, AVP3_UART_MODEM, buf, sizeof buf);
    size_t i;

    if (n > 0) a->last_rx = now;
    for (i = 0; i < n; i++) on_byte(a, buf[i], now);
    if (a->quarantine && (uint32_t)(now - a->last_rx) >= AVP3_AT_QUIET_MS) a->quarantine = false;
    if (!active(a) && (a->len > 0 || a->bad) && (uint32_t)(now - a->last_rx) >= AVP3_AT_QUIET_MS) {
        a->lines_bad++;                        /* línea que nunca terminó: no debe bloquear la cola */
        a->len = 0;
        a->bad = false;
    }

    if (a->st == AVP3_AT_QUEUED) {
        if (n == 0 && !a->quarantine && a->len == 0 && !a->bad) {
            a->t0 = now;
            a->st = AVP3_AT_BUSY;
        } else if ((uint32_t)(now - a->t0) >= AVP3_AT_QUEUE_MS) {
            finish(a, AVP3_AT_TIMEOUT);        /* no llegó a transmitirse */
        }
    }
    if (active(a)) {
        tx_pump(a, hal, now);
        if ((uint32_t)(now - a->t0) >= a->timeout) {
            if (a->req.want_prompt) send_esc(hal);
            finish(a, AVP3_AT_TIMEOUT);
            quarantine(a, now);
        }
    }
}
