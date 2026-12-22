/* Motor AT contra un módem falso con reloj virtual (sin hardware). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "avp3_at.h"
#include "at_dialogs.h"
#include "check.h"

typedef struct {
    uint32_t now;
    uint8_t  rx[4096];
    uint32_t at[4096];       /* instante en que llega cada byte */
    size_t   n, pos, chunk;  /* chunk: máximo por lectura, para variar los cortes */
    char     tx[1024];
    size_t   txn, tx_room;   /* bytes que acepta cada escritura */
} modem_t;

static modem_t M;
static avp3_at_t A;
static char urc[32][AVP3_AT_LINE_MAX], own[8][AVP3_AT_LINE_MAX], sms[161];
static size_t sms_cap = sizeof sms;
static int nurc, nown;

static size_t f_read(void *c, avp3_uart_id_t id, uint8_t *b, size_t cap)
{
    size_t k = 0;
    (void)c;
    if (id != AVP3_UART_MODEM) return 0;
    if (cap > M.chunk) cap = M.chunk;
    while (k < cap && M.pos < M.n && M.at[M.pos] <= M.now) b[k++] = M.rx[M.pos++];
    return k;
}
static size_t f_write(void *c, avp3_uart_id_t id, const uint8_t *b, size_t l)
{
    (void)c;
    if (id != AVP3_UART_MODEM) return 0;
    if (l > M.tx_room) l = M.tx_room;
    memcpy(M.tx + M.txn, b, l);
    M.txn += l;
    return l;
}
static uint32_t f_now(void *c) { (void)c; return M.now; }
static const avp3_hal_t H = { 0, f_read, f_write, 0, 0, 0, 0, f_now, 0 };

static void on_urc(void *c, const char *l) { (void)c; if (nurc < 32) strcpy(urc[nurc], l); nurc++; }
static void on_own(void *c, const char *l) { (void)c; if (nown < 8) strcpy(own[nown], l); nown++; }
static void on_cmgr(void *c, const char *l)
{
    const char *k = strrchr(l, ',');
    char *end;
    unsigned long n;
    on_own(c, l);
    if (!k) return;
    n = strtoul(k + 1, &end, 10);
    if (end == k + 1 || *end || n > 160) return;   /* no se entiende: el motor falla cerrado */
    avp3_at_expect_raw(&A, sms, sms_cap, n);
}

static void reset(void)
{
    const uint32_t t = M.now;
    memset(&M, 0, sizeof M);
    M.now = t; M.chunk = 64; M.tx_room = 1024;
    nurc = nown = 0;
    sms[0] = '\0';
    avp3_at_init(&A, on_urc, NULL);
}
/* 4800 baudios 8N1, como el LTS; ms es el retardo del primer byte. */
static void feedn(const char *s, size_t l, uint32_t ms)
{
    size_t i;
    for (i = 0; i < l; i++) { M.rx[M.n] = (uint8_t)s[i]; M.at[M.n++] = M.now + ms + (uint32_t)(i * 2083u / 1000u); }
}
static void feed(const char *s, uint32_t ms) { feedn(s, strlen(s), ms); }
static void run(uint32_t ms) { while (ms--) { avp3_at_poll(&A, &H); M.now++; } }
static uint32_t finish_ms(void)
{
    const uint32_t t = M.now;
    while (!avp3_at_done(&A) && A.st != AVP3_AT_PROMPT && M.now - t < 100000u) run(1);
    return M.now - t;
}
static bool start(const char *cmd, const char *prefix, uint32_t to, bool prompt, avp3_at_line_fn fn)
{
    avp3_at_req_t r;
    memset(&r, 0, sizeof r);
    r.cmd = cmd; r.prefix = prefix; r.timeout_ms = to; r.want_prompt = prompt; r.on_line = fn;
    return avp3_at_start(&A, &H, &r);
}

/* F0 + P-01: cada diálogo, con cortes de lectura distintos. */
static void t_dialogs(void)
{
    static const size_t chunks[] = { 1, 7, 64 };
    size_t i, c;
    for (i = 0; i < N_DIALOGS; i++) for (c = 0; c < 3; c++) {
        const at_dialog_t *d = &k_dialogs[i];
        uint32_t ms, arrive;
        bool ok;
        reset(); M.chunk = chunks[c];
        CHECK(start(d->cmd, d->prefix, 5000, false, on_own));
        feed(d->rx, 20);
        arrive = M.at[M.n - 1] - M.now;
        ms = finish_ms();
        ok = A.st == (avp3_at_status_t)d->st && A.err == d->err && A.matched == d->matched && nurc == d->urcs;
        if (!ok) printf("diálogo: %s\n", d->name);
        CHECK(ok);
        CHECK(ms < arrive + 100u);
        CHECK(M.txn == strlen(d->cmd) + 1 && M.tx[M.txn - 1] == '\r');
    }
}
/* P-03: ningún diálogo cortado antes de su línea final puede dar un final correcto. */
static void t_truncated(void)
{
    size_t i, k;
    for (i = 0; i < N_DIALOGS; i++) {
        const at_dialog_t *d = &k_dialogs[i];
        const size_t l = strlen(d->rx) - 1;   /* sin el último '\n', que no hace falta */
        for (k = 0; k < l; k++) {
            reset();
            start(d->cmd, d->prefix, 1000, false, on_own);
            feedn(d->rx, k, 20);
            finish_ms();
            CHECK(A.st == AVP3_AT_TIMEOUT);
        }
    }
}
/* P-02 */
static void t_urc(void)
{
    reset();
    feed("\r\n+CMTI: \"SM\",4\r\n", 0);       /* ya estaba en RX al pedir el comando */
    start("AT", NULL, 500, false, NULL);
    M.now += 100;
    avp3_at_poll(&A, &H);
    CHECK(M.txn == 0 && nurc == 1);           /* primero se vacía RX */
    feed("\r\nOK\r\n", 20);
    finish_ms();
    CHECK(A.st == AVP3_AT_OK && nurc == 1);

    reset();
    feed(k_boot, 0); run(300);
    CHECK(nurc == 5 && strcmp(urc[4], "SMS Ready") == 0);

    reset();                                  /* un OK huérfano no completa el comando siguiente */
    feed("\r\nOK\r\n", 0); M.now += 50;
    start("AT+CFUN?", "+CFUN:", 500, false, on_own);
    finish_ms();
    CHECK(A.st == AVP3_AT_TIMEOUT && A.lines_stray == 1);
}
static size_t cmgr(char *out, size_t cap, const char *body, unsigned len)
{
    size_t n = (size_t)snprintf(out, cap, CMGR_FMT, len);
    return n + (size_t)snprintf(out + n, cap - n, "%s\r\n\r\nOK\r\n", body);
}
/* P-04 */
static void t_hostile(void)
{
    char b[600];
    const unsigned hl = (unsigned)strlen(k_hostile);
    size_t n, k, hdr;
    int leaks = 0;

    n = cmgr(b, sizeof b, k_hostile, hl);
    hdr = n - hl - 8;                         /* 8 = CRLF CRLF OK CRLF */
    reset(); start("AT+CMGR=1", "+CMGR:", 5000, false, on_cmgr); feed(b, 20); finish_ms(); run(1000);
    CHECK(A.st == AVP3_AT_OK && A.matched == 1 && nurc == 0 && strcmp(sms, k_hostile) == 0);

    for (k = 0; k + 1 < n; k++) {             /* cortado en cualquier punto */
        reset(); start("AT+CMGR=1", "+CMGR:", 1000, false, on_cmgr); feedn(b, k, 20); finish_ms(); run(1000);
        CHECK(A.st == AVP3_AT_TIMEOUT && nurc == 0);
    }
    for (k = 0; k < hdr + hl; k++) {          /* se pierde un byte cualquiera, salvo en la longitud */
        char c[600];
        if (k >= hdr - 4 && k < hdr - 2) continue;
        memcpy(c, b, k); memcpy(c + k, b + k + 1, n - k - 1);
        reset(); start("AT+CMGR=1", "+CMGR:", 1000, false, on_cmgr); feedn(c, n - 1, 20); finish_ms(); run(1000);
        if (nurc) { leaks++; printf("fuga con el byte %u perdido: %s\n", (unsigned)k, urc[0]); }
    }
    CHECK(leaks == 0);

    /* longitud menor que el texto: lo sobrante no se interpreta */
    n = cmgr(b, sizeof b, k_hostile, 6);
    reset(); start("AT+CMGR=1", "+CMGR:", 5000, false, on_cmgr); feedn(b, n, 20); finish_ms(); run(1000);
    CHECK(A.st == AVP3_AT_PROTO && nurc == 0);

    n = cmgr(b, sizeof b, "HolaXRING\r\n+CLIP: \"" NUM_ADMIN "\",145", 4);
    reset(); start("AT+CMGR=1", "+CMGR:", 5000, false, on_cmgr); feedn(b, n, 20); finish_ms(); run(1000);
    CHECK(A.st == AVP3_AT_PROTO && nurc == 0);

    /* cabecera más larga que el buffer: no se conoce la longitud y sigue el texto */
    reset(); start("AT+CMGR=1", "+CMGR:", 5000, false, on_cmgr);
    memset(b, 'x', 300); memcpy(b, "\r\n+CMGR: ", 9);
    strcpy(b + 300, "\r\nRING\r\n+CLIP: \"" NUM_ADMIN "\",145\r\n\r\nOK\r\n");
    feed(b, 20); finish_ms(); run(1000);
    CHECK(A.st == AVP3_AT_PROTO && nurc == 0);

    /* cabecera sin longitud (AT+CSDH=0) */
    reset(); start("AT+CMGR=1", "+CMGR:", 5000, false, on_cmgr);
    feed("\r\n+CMGR: \"REC UNREAD\",\"" NUM_VECINO "\",\"\",\"x\"\r\n", 20); feed(k_hostile, 150); feed("\r\n\r\nOK\r\n", 400);
    finish_ms(); run(1000);
    CHECK(A.st == AVP3_AT_PROTO && nurc == 0);

    /* respuesta que llega después del timeout, en reposo */
    n = cmgr(b, sizeof b, k_hostile, hl);
    reset(); start("AT+CMGR=1", "+CMGR:", 1000, false, on_cmgr); feedn(b, n, 3000); finish_ms(); run(5000);
    CHECK(A.st == AVP3_AT_TIMEOUT && nurc == 0);
    CHECK(start("AT", NULL, 500, false, NULL)); feed("\r\nOK\r\n", 20); finish_ms();
    CHECK(A.st == AVP3_AT_OK);                /* se recupera */

    /* SMS más largo que el destino: se avisa y no se desborda */
    n = cmgr(b, sizeof b, k_hostile, hl);
    sms_cap = 10;
    reset(); start("AT+CMGR=1", "+CMGR:", 5000, false, on_cmgr); feedn(b, n, 20); finish_ms();
    CHECK(A.st == AVP3_AT_OK && A.raw_truncated && strlen(sms) == 9 && nurc == 0);
    sms_cap = sizeof sms;
}
/* P-05: el alias llega completo; decidir el permiso no es tarea del motor. */
static void t_alias(void)
{
    reset(); start("AT+CLCC", "+CLCC:", 5000, false, on_own);
    feed("\r\n+CLCC: 1,1,4,0,0,\"" NUM_VECINO "\",145,\"TOKIO\"\r\n\r\nOK\r\n", 20); finish_ms();
    CHECK(nown == 1 && strstr(own[0], "\"" NUM_VECINO "\",145,\"TOKIO\"") != NULL);
}
/* P-06 */
static void t_garbage(void)
{
    char b[700];
    uint32_t x = 2463534242u;
    int i, j;
    reset(); start("AT+CSQ", "+CSQ:", 5000, false, on_own);
    memset(b, 'x', 400); strcpy(b + 400, "\r\n+CSQ: 9,0\r\n\r\nOK\r\n");
    feed(b, 20); finish_ms();
    CHECK(A.st == AVP3_AT_OK && A.matched == 1 && A.lines_bad == 1);

    reset(); start("AT+CSQ", "+CSQ:", 1000, false, on_own);
    feedn("\r\nOK\0x\r\n", 8, 20); finish_ms();
    CHECK(A.st == AVP3_AT_TIMEOUT);           /* un NUL no recorta la línea hasta "OK" */

    reset(); feed("basura sin fin de linea", 0); run(100);
    CHECK(start("AT", NULL, 500, false, NULL)); run(700);
    CHECK(A.st == AVP3_AT_BUSY); feed("\r\nOK\r\n", 0); finish_ms();
    CHECK(A.st == AVP3_AT_OK);

    for (i = 0; i < 2000; i++) {              /* bytes aleatorios: termina, sin desbordes, y se recupera */
        reset(); start("AT+CMGR=1", (i & 1) ? "+CMGR:" : "+CSQ:", 1500, false, on_cmgr);
        for (j = 0; j < 600; j++) {
            x ^= x << 13; x ^= x >> 17; x ^= x << 5;
            b[j] = (x & 7u) ? "\r\n+CMGR: \"0,1>OK"[(x >> 8) % 17u] : (char)(x >> 16);
        }
        feedn(b, 600, 5); finish_ms();
        if (!avp3_at_done(&A)) CHECK(false);
        run(3000);
        start("AT", NULL, 500, false, NULL); feed("\r\nOK\r\n", 20); finish_ms();
        CHECK(A.st == AVP3_AT_OK);
    }
}
/* P-08 y P-09, solo la parte del motor */
static void t_send(void)
{
    uint32_t ms;
    reset(); start("AT+CMGS=\"" NUM_VECINO "\"", "+CMGS:", 5000, true, on_own); feed("\r\n> ", 20); finish_ms();
    CHECK(A.st == AVP3_AT_PROMPT);
    M.txn = 0; M.tx_room = 3;                 /* UART que acepta de a poco */
    CHECK(avp3_at_send_body(&A, &H, "Alarma\x1A" "AT", 60000));
    feed("\r\n+CMGS: 41\r\n\r\nOK\r\n", 15000); ms = finish_ms();
    CHECK(A.st == AVP3_AT_OK && A.matched == 1 && nurc == 0 && ms > 15000 && ms < 15100);
    CHECK(M.txn == 10 && memcmp(M.tx, "Alarma?AT\x1A", 10) == 0);

    reset(); start("AT+CMGS=\"" NUM_VECINO "\"", "+CMGS:", 5000, true, on_own); feed("\r\n+CMS ERROR: 38\r\n", 20); finish_ms();
    CHECK(A.st == AVP3_AT_CMS && A.err == 38);

    reset(); start("AT+CMGS=\"" NUM_VECINO "\"", "+CMGS:", 5000, true, on_own); feed("\r\n> ", 20); finish_ms();
    avp3_at_send_body(&A, &H, "Alarma", 60000); feed("\r\n+CMS ERROR: 38\r\n", 900); finish_ms();
    CHECK(A.st == AVP3_AT_CMS && A.err == 38);

    reset(); start("AT+CMGS=\"" NUM_VECINO "\"", "+CMGS:", 5000, true, on_own); feed("\r\nOK\r\n", 20); finish_ms();
    CHECK(A.st == AVP3_AT_PROTO);             /* OK sin haber enviado el cuerpo */

    reset(); start("AT+CMGS=\"" NUM_VECINO "\"", "+CMGS:", 5000, true, on_own); feed("\r\n> ", 20); finish_ms();
    avp3_at_send_body(&A, &H, "Alarma", 60000); feed("\r\nOK\r\n", 100); finish_ms();
    CHECK(A.st == AVP3_AT_OK && A.matched == 0);   /* sin +CMGS: el llamador no puede dar SMS_SUBMITTED */

    reset(); start("AT+CMGS=\"" NUM_VECINO "\"", "+CMGS:", 1000, true, on_own); feed("\r\n> ", 20); finish_ms();
    run(1100);                                /* nadie envía el cuerpo: ESC y timeout */
    CHECK(A.st == AVP3_AT_TIMEOUT && M.tx[M.txn - 1] == 0x1B);

    reset(); start("AT+CMGS=\"" NUM_VECINO "\"", "+CMGS:", 1000, true, on_own); feed("\r\n> ", 20); finish_ms();
    avp3_at_abort(&A, &H);
    CHECK(A.st == AVP3_AT_ABORTED && M.tx[M.txn - 1] == 0x1B);
}
static void t_api(void)
{
    char big[AVP3_AT_TX_MAX + 1];
    reset();
    memset(big, 'A', sizeof big - 1); big[sizeof big - 1] = '\0';
    CHECK(!start("", NULL, 500, false, NULL));
    CHECK(!start(big, NULL, 500, false, NULL));
    CHECK(!start("AT+CMGS=\"1\"\rAT+CFUN=0", NULL, 500, false, NULL));
    CHECK(!avp3_at_send_body(&A, &H, "x", 500));
    CHECK(start("AT", NULL, 500, false, NULL) && !start("AT", NULL, 500, false, NULL));
    CHECK(finish_ms() <= 502 && A.st == AVP3_AT_TIMEOUT);

    M.now = 0xFFFFFF00u;                      /* el reloj da la vuelta a mitad del comando */
    reset(); start("AT", NULL, 1000, false, NULL); run(600);
    CHECK(A.st == AVP3_AT_BUSY);
    finish_ms();
    CHECK(A.st == AVP3_AT_TIMEOUT && M.now > 700 && M.now < 800);
}

int main(void)
{
    M.now = 1000;
    t_dialogs(); t_truncated(); t_urc(); t_hostile(); t_alias(); t_garbage(); t_send(); t_api();
    return DONE();
}
