#include <string.h>
#include "avp3_cobs.h"
#include "check.h"

static int roundtrip(const uint8_t *in, size_t n)
{
    uint8_t enc[300], dec[300];
    size_t e = avp3_cobs_encode(in, n, enc, sizeof enc), d, i;
    if (e == 0 || e > AVP3_COBS_MAX_ENCODED(n)) return 0;
    for (i = 0; i < e; i++) if (enc[i] == 0) return 0;     /* nunca 0x00 en línea */
    d = avp3_cobs_decode(enc, e, dec, sizeof dec);
    return d == n && memcmp(in, dec, n) == 0;
}

int main(void)
{
    const uint8_t a[] = {0x00};
    const uint8_t b[] = {0x00, 0x00};
    const uint8_t c[] = {0x11, 0x22, 0x00, 0x33};
    const uint8_t c_enc[] = {0x03, 0x11, 0x22, 0x02, 0x33};
    uint8_t out[16], big[254], big2[255];
    size_t i, e;
    CHECK(roundtrip(a, 1));
    CHECK(roundtrip(b, 2));
    CHECK(roundtrip(c, 4));
    e = avp3_cobs_encode(c, 4, out, sizeof out);
    CHECK(e == 5 && memcmp(out, c_enc, 5) == 0);           /* ejemplo de la literatura COBS */
    for (i = 0; i < sizeof big; i++) big[i] = (uint8_t)(i + 1);
    for (i = 0; i < sizeof big2; i++) big2[i] = (uint8_t)((i % 255) + 1);
    CHECK(roundtrip(big, sizeof big));
    CHECK(roundtrip(big2, sizeof big2));
    /* Entradas inválidas */
    { const uint8_t bad1[] = {0x00, 0x01}; CHECK(avp3_cobs_decode(bad1, 2, out, sizeof out) == 0); }
    { const uint8_t bad2[] = {0x05, 0x01}; CHECK(avp3_cobs_decode(bad2, 2, out, sizeof out) == 0); }
    /* Capacidad insuficiente */
    CHECK(avp3_cobs_encode(c, 4, out, 4) == 0);
    return DONE();
}
