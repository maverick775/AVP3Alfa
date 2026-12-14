#include "avp3_cobs.h"

size_t avp3_cobs_encode(const uint8_t *in, size_t len, uint8_t *out, size_t out_cap)
{
    size_t r = 0, w = 1, code_pos = 0;
    uint8_t code = 1;
    if (out_cap == 0) return 0;
    while (r < len) {
        if (in[r] == 0) {
            out[code_pos] = code;
            code = 1;
            code_pos = w++;
            if (w > out_cap) return 0;
        } else {
            if (w >= out_cap) return 0;
            out[w++] = in[r];
            code++;
            if (code == 0xFF) {
                out[code_pos] = code;
                code = 1;
                code_pos = w++;
                if (w > out_cap) return 0;
            }
        }
        r++;
    }
    out[code_pos] = code;
    return w;
}

size_t avp3_cobs_decode(const uint8_t *in, size_t len, uint8_t *out, size_t out_cap)
{
    size_t r = 0, w = 0;
    while (r < len) {
        uint8_t code = in[r++];
        uint8_t i;
        if (code == 0) return 0;
        for (i = 1; i < code; i++) {
            if (r >= len || in[r] == 0 || w >= out_cap) return 0;
            out[w++] = in[r++];
        }
        if (code != 0xFF && r < len) {
            if (w >= out_cap) return 0;
            out[w++] = 0;
        }
    }
    return w;
}
