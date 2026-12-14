#ifndef AVP3_COBS_H
#define AVP3_COBS_H
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif

/* Peor caso de salida COBS para n bytes de entrada (sin el delimitador 0x00). */
#define AVP3_COBS_MAX_ENCODED(n) ((n) + ((n) / 254u) + 1u)

/* Codifica `len` bytes. Devuelve los bytes escritos (sin delimitador) o 0 si
 * `out_cap` no alcanza. No escribe el 0x00 final: lo añade quien transmite. */
size_t avp3_cobs_encode(const uint8_t *in, size_t len, uint8_t *out, size_t out_cap);

/* Decodifica `len` bytes (sin el 0x00 final). Devuelve los bytes escritos o 0
 * si la entrada es inválida (contiene 0x00, código desbordado) o no cabe. */
size_t avp3_cobs_decode(const uint8_t *in, size_t len, uint8_t *out, size_t out_cap);

#ifdef __cplusplus
}
#endif
#endif
