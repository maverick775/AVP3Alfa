#include "avp3_frame.h"
#include "avp3_cobs.h"
#include "avp3_crc16.h"

size_t avp3_frame_encode(const avp3_frame_t *f, uint8_t *wire, size_t wire_cap)
{
    uint8_t raw[AVP3_FRAME_MAX];
    size_t n, i, enc;
    uint16_t crc;
    if (f->len > AVP3_PAYLOAD_MAX || (f->flags & AVP3_FLAG_RESERVED)) return 0;
    raw[0] = f->ver;
    raw[1] = f->type;
    raw[2] = f->flags;
    raw[3] = f->link_seq;
    raw[4] = f->link_ack;
    raw[5] = (uint8_t)(f->sess & 0xFFu);
    raw[6] = (uint8_t)(f->sess >> 8);
    raw[7] = f->len;
    for (i = 0; i < f->len; i++) raw[AVP3_HDR_LEN + i] = f->payload[i];
    n = AVP3_HDR_LEN + f->len;
    crc = avp3_crc16(raw, n);
    raw[n++] = (uint8_t)(crc & 0xFFu);
    raw[n++] = (uint8_t)(crc >> 8);
    if (wire_cap < 2) return 0;
    enc = avp3_cobs_encode(raw, n, wire, wire_cap - 1);
    if (enc == 0) return 0;
    wire[enc++] = 0x00;
    return enc;
}

avp3_frame_status_t avp3_frame_decode(const uint8_t *wire, size_t wire_len, avp3_frame_t *out)
{
    uint8_t raw[AVP3_FRAME_MAX];
    size_t n, i;
    uint16_t crc_rx;
    n = avp3_cobs_decode(wire, wire_len, raw, sizeof raw);
    if (n == 0) return AVP3_FRAME_ERR_COBS;
    if (n < AVP3_HDR_LEN + AVP3_CRC_LEN) return AVP3_FRAME_ERR_SHORT;
    if (raw[7] > AVP3_PAYLOAD_MAX || n != (size_t)AVP3_HDR_LEN + raw[7] + AVP3_CRC_LEN)
        return AVP3_FRAME_ERR_LEN;
    crc_rx = (uint16_t)(raw[n - 2] | ((uint16_t)raw[n - 1] << 8));
    if (avp3_crc16(raw, n - AVP3_CRC_LEN) != crc_rx) return AVP3_FRAME_ERR_CRC;
    if (raw[2] & AVP3_FLAG_RESERVED) return AVP3_FRAME_ERR_RESERVED;
    if (raw[0] != AVP3_PROTO_VER_DEV) return AVP3_FRAME_ERR_VERSION;
    out->ver = raw[0];
    out->type = raw[1];
    out->flags = raw[2];
    out->link_seq = raw[3];
    out->link_ack = raw[4];
    out->sess = (uint16_t)(raw[5] | ((uint16_t)raw[6] << 8));
    out->len = raw[7];
    for (i = 0; i < out->len; i++) out->payload[i] = raw[AVP3_HDR_LEN + i];
    return AVP3_FRAME_OK;
}

void avp3_rx_init(avp3_rx_t *rx)
{
    rx->n = 0;
    rx->overflow = 0;
    rx->dropped = 0;
}

int avp3_rx_push(avp3_rx_t *rx, uint8_t byte, avp3_frame_t *out)
{
    if (byte != 0x00) {
        if (rx->n < sizeof rx->buf) rx->buf[rx->n++] = byte;
        else rx->overflow = 1;
        return 0;
    }
    /* Delimitador: procesar lo acumulado y reiniciar siempre. */
    {
        int ok = 0;
        if (rx->n > 0) {
            if (!rx->overflow && avp3_frame_decode(rx->buf, rx->n, out) == AVP3_FRAME_OK) ok = 1;
            else rx->dropped++;
        }
        rx->n = 0;
        rx->overflow = 0;
        return ok;
    }
}
