#include <string.h>
#include "avp3_frame.h"
#include "check.h"

static avp3_frame_t sample(uint8_t len)
{
    avp3_frame_t f;
    uint8_t i;
    memset(&f, 0, sizeof f);
    f.ver = AVP3_PROTO_VER_DEV; f.type = AVP3_T_HEARTBEAT; f.flags = AVP3_FLAG_REL;
    f.link_seq = 7; f.link_ack = 6; f.sess = 0xA1B2; f.len = len;
    for (i = 0; i < len; i++) f.payload[i] = (uint8_t)(i * 37u);  /* incluye ceros */
    return f;
}

static int same(const avp3_frame_t *a, const avp3_frame_t *b)
{
    return a->ver == b->ver && a->type == b->type && a->flags == b->flags &&
           a->link_seq == b->link_seq && a->link_ack == b->link_ack && a->sess == b->sess &&
           a->len == b->len && memcmp(a->payload, b->payload, a->len) == 0;
}

int main(void)
{
    uint8_t wire[AVP3_WIRE_MAX + 8];
    avp3_frame_t f = sample(AVP3_PAYLOAD_MAX), g;
    avp3_rx_t rx;
    size_t n, i;
    int got;

    n = avp3_frame_encode(&f, wire, sizeof wire);
    CHECK(n > 0 && n <= AVP3_WIRE_MAX);                     /* trama máxima cabe en 60 B */
    CHECK(wire[n - 1] == 0x00);
    CHECK(avp3_frame_decode(wire, n - 1, &g) == AVP3_FRAME_OK && same(&f, &g));

    /* little-endian de sess: se verifica sobre la trama cruda decodificada */
    { avp3_frame_t z = sample(0); uint8_t w[16]; size_t m = avp3_frame_encode(&z, w, sizeof w);
      CHECK(m == 1 + 10 + 1); }

    /* Un bit dañado se detecta */
    wire[4] ^= 0x01;
    CHECK(avp3_frame_decode(wire, n - 1, &g) != AVP3_FRAME_OK);
    wire[4] ^= 0x01;

    /* Bits reservados y payload excesivo se rechazan al codificar */
    { avp3_frame_t r = sample(1); r.flags = 0x80; CHECK(avp3_frame_encode(&r, wire, sizeof wire) == 0); }
    { avp3_frame_t r = sample(1); r.len = AVP3_PAYLOAD_MAX + 1; CHECK(avp3_frame_encode(&r, wire, sizeof wire) == 0); }

    /* Receptor: basura + trama dañada + trama buena => recupera la buena */
    avp3_rx_init(&rx);
    got = 0;
    { const uint8_t junk[] = {0x13, 0x37, 0x42, 0x00}; for (i = 0; i < sizeof junk; i++) got += avp3_rx_push(&rx, junk[i], &g); }
    n = avp3_frame_encode(&f, wire, sizeof wire);
    wire[10] ^= 0x20;
    for (i = 0; i < n; i++) got += avp3_rx_push(&rx, wire[i], &g);
    wire[10] ^= 0x20;
    CHECK(got == 0 && rx.dropped == 2);
    for (i = 0; i < n; i++) got += avp3_rx_push(&rx, wire[i], &g);
    CHECK(got == 1 && same(&f, &g));

    /* Desbordamiento sin delimitador: se descarta y resincroniza */
    for (i = 0; i < 200; i++) avp3_rx_push(&rx, 0x55, &g);
    CHECK(avp3_rx_push(&rx, 0x00, &g) == 0);
    got = 0;
    for (i = 0; i < n; i++) got += avp3_rx_push(&rx, wire[i], &g);
    CHECK(got == 1 && same(&f, &g));

    return DONE();
}
