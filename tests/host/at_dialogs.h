/*
 * Fase F0 — diálogos de referencia del módem (respuestas AT).
 *
 * Procedencia: SINTÉTICOS. No son capturas de banco: el LTS no guarda trazas serie
 * en crudo. El formato sale de estas fuentes de AVP-2SIM @ 9a801248 y
 * AVPxGPRS_SIM900 @ d5d9e4cf [Verificado en código]:
 *   LTS-H  tests/host/smscfg_harness.cpp y tests/test_atdriver_capture.py
 *   LTS-D  docs/ (SEC-INC-01-audit, AUDIT_BILLING_NGR, sprint-BILL-01)
 *   LIB    lo que analiza GPRS_Shield_Arduino.cpp
 *   HYP    [Hipótesis] formato supuesto; falta el manual AT o una captura
 * El formato del A7670G está [Pendiente]. Los números son ficticios: el repositorio es público.
 */
#ifndef AT_DIALOGS_H
#define AT_DIALOGS_H

#define NUM_VECINO "+520000000002"
#define NUM_ADMIN  "+520000000001"

typedef struct {
    const char *name, *src, *cmd, *prefix, *rx;
    int st;        /* avp3_at_status_t esperado */
    int err;       /* código esperado, -1 si no aplica */
    int matched;   /* líneas propias */
    int urcs;      /* avisos entregados */
} at_dialog_t;

static const at_dialog_t k_dialogs[] = {
    { "AT",                 "LTS-H", "AT",            NULL,      "\r\nOK\r\n", AVP3_AT_OK, -1, 0, 0 },
    { "AT con eco",         "LIB",   "AT",            NULL,      "AT\r\r\nOK\r\n", AVP3_AT_OK, -1, 0, 0 },
    { "CFUN activo",        "HYP",   "AT+CFUN?",      "+CFUN:",  "\r\n+CFUN: 1\r\n\r\nOK\r\n", AVP3_AT_OK, -1, 1, 0 },
    { "CPIN listo",         "LTS-H", "AT+CPIN?",      "+CPIN:",  "\r\n+CPIN: READY\r\n\r\nOK\r\n", AVP3_AT_OK, -1, 1, 0 },
    { "SIM ausente",        "HYP",   "AT+CPIN?",      "+CPIN:",  "\r\n+CME ERROR: 10\r\n", AVP3_AT_CME, 10, 0, 0 },
    { "CREG",               "LTS-H", "AT+CREG?",      "+CREG:",  "\r\n+CREG: 0,1\r\n\r\nOK\r\n", AVP3_AT_OK, -1, 1, 0 },
    { "CSQ",                "LTS-H", "AT+CSQ",        "+CSQ:",   "\r\n+CSQ: 20,0\r\n\r\nOK\r\n", AVP3_AT_OK, -1, 1, 0 },
    { "CSQ con CMTI",       "LTS-H", "AT+CSQ",        "+CSQ:",   "\r\n+CMTI: \"SM\",3\r\n\r\n+CSQ: 20,0\r\n\r\nOK\r\n", AVP3_AT_OK, -1, 1, 1 },
    { "CSQ con llamada",    "LTS-H", "AT+CSQ",        "+CSQ:",   "\r\nRING\r\n\r\n+CLIP: \"" NUM_VECINO "\",145\r\n\r\n+CSQ: 20,0\r\n\r\nOK\r\n", AVP3_AT_OK, -1, 1, 2 },
    { "CMGL vacia",         "LIB",   "AT+CMGL=\"REC UNREAD\",1", "+CMGL:", "\r\nOK\r\n", AVP3_AT_OK, -1, 0, 0 },
    { "CLCC sin alias",     "LTS-D", "AT+CLCC",       "+CLCC:",  "\r\n+CLCC: 1,1,4,0,0,\"" NUM_VECINO "\",145,\"\"\r\n\r\nOK\r\n", AVP3_AT_OK, -1, 1, 0 },
    { "CLCC alias TOKIO",   "LTS-D", "AT+CLCC",       "+CLCC:",  "\r\n+CLCC: 1,1,4,0,0,\"" NUM_VECINO "\",145,\"TOKIO\"\r\n\r\nOK\r\n", AVP3_AT_OK, -1, 1, 0 },
    { "CLCC sin llamada",   "LIB",   "AT+CLCC",       "+CLCC:",  "\r\nOK\r\n", AVP3_AT_OK, -1, 0, 0 },
    { "Sin saldo 38",       "LTS-D", "AT+CMGD=1",     NULL,      "\r\n+CMS ERROR: 38\r\n", AVP3_AT_CMS, 38, 0, 0 },
    { "CMS 500",            "LTS-H", "AT+CMGD=1",     NULL,      "\r\n+CMS ERROR: 500\r\n", AVP3_AT_CMS, 500, 0, 0 },
    { "ERROR",              "LIB",   "AT+CMGD=1",     NULL,      "\r\nERROR\r\n", AVP3_AT_ERROR, -1, 0, 0 },
};
#define N_DIALOGS (sizeof k_dialogs / sizeof k_dialogs[0])

/* Arranque del SIM800L tras AT+CFUN=1,1 (LTS-H). Llega sin comando en curso. */
static const char k_boot[] = "\r\nRDY\r\n\r\n+CFUN: 1\r\n\r\n+CPIN: READY\r\n\r\nCall Ready\r\n\r\nSMS Ready\r\n";

/* SMS que imita respuestas del módem y una llamada del administrador. */
static const char k_hostile[] = "Hola\r\nOK\r\nRING\r\n+CLIP: \"" NUM_ADMIN "\",145\r\n+CMTI: \"SM\",9";
/* Cabecera de AT+CMGR con AT+CSDH=1; %u es la longitud del texto (HYP). */
#define CMGR_FMT "\r\n+CMGR: \"REC UNREAD\",\"" NUM_VECINO "\",\"\",\"26/12/22,12:00:00-24\",145,4,0,0,\"+520000000000\",145,%u\r\n"

#endif
