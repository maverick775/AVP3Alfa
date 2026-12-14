/*
 * Trama del bridge — docs/bridge/especificacion.md §3.3 (v0.2).
 * Campos de ancho fijo, little-endian. No se transmiten structs de C:
 * la (de)serialización es explícita byte a byte.
 */
#ifndef AVP3_FRAME_H
#define AVP3_FRAME_H
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif

#define AVP3_PROTO_VER_DEV     0x00u  /* v0.2: desarrollo */
#define AVP3_HDR_LEN           8u
#define AVP3_CRC_LEN           2u
#define AVP3_PAYLOAD_MAX       48u
#define AVP3_FRAME_MAX         (AVP3_HDR_LEN + AVP3_PAYLOAD_MAX + AVP3_CRC_LEN)   /* 58 */
#define AVP3_WIRE_MAX          60u    /* 58 + 1 COBS + 1 delimitador */

#define AVP3_FLAG_REL          0x01u
#define AVP3_FLAG_RETX         0x02u
#define AVP3_FLAG_RESERVED     0xFCu

/* Códigos de tipo (§3.6). La especificación manda; esto es un espejo. */
enum {
    AVP3_T_HELLO = 0x01, AVP3_T_HELLO_ACK = 0x02, AVP3_T_HEARTBEAT = 0x03,
    AVP3_T_ACK = 0x04, AVP3_T_NACK = 0x05,
    AVP3_T_EVT_ALARM_STATE = 0x10, AVP3_T_EVT_SUPPLY = 0x11, AVP3_T_EVT_BOOT = 0x12,
    AVP3_T_EVT_FAULT = 0x13, AVP3_T_EVT_ACCEPTED = 0x18,
    AVP3_T_CMD_ALARM_SET = 0x20, AVP3_T_CMD_LOCAL_MODE = 0x21,
    AVP3_T_CMD_STATUS_GET = 0x22, AVP3_T_CMD_DIAG_GET = 0x23,
    AVP3_T_CFG_BEGIN = 0x30, AVP3_T_CFG_CHUNK = 0x31, AVP3_T_CFG_COMMIT = 0x32,
    AVP3_T_CFG_ABORT = 0x33, AVP3_T_CFG_INFO_GET = 0x34,
    AVP3_T_RSP = 0x40
};

typedef struct {
    uint8_t  ver;
    uint8_t  type;
    uint8_t  flags;
    uint8_t  link_seq;
    uint8_t  link_ack;
    uint16_t sess;
    uint8_t  len;
    uint8_t  payload[AVP3_PAYLOAD_MAX];
} avp3_frame_t;

typedef enum {
    AVP3_FRAME_OK = 0,
    AVP3_FRAME_ERR_COBS,
    AVP3_FRAME_ERR_SHORT,
    AVP3_FRAME_ERR_LEN,
    AVP3_FRAME_ERR_CRC,
    AVP3_FRAME_ERR_RESERVED,
    AVP3_FRAME_ERR_VERSION
} avp3_frame_status_t;

/* Serializa + CRC + COBS + 0x00. Devuelve bytes en línea (≤ AVP3_WIRE_MAX) o 0. */
size_t avp3_frame_encode(const avp3_frame_t *f, uint8_t *wire, size_t wire_cap);

/* Decodifica una trama recibida SIN el 0x00 final. No valida la longitud
 * esperada por tipo (eso es de la capa de mensajes: NACK(BAD_LENGTH)). */
avp3_frame_status_t avp3_frame_decode(const uint8_t *wire, size_t wire_len, avp3_frame_t *out);

/* Receptor incremental: acumula hasta 0x00 y resincroniza tras cualquier error. */
typedef struct {
    uint8_t buf[AVP3_WIRE_MAX];
    uint8_t n;
    uint8_t overflow;
    uint16_t dropped;   /* tramas descartadas (contador de diagnóstico) */
} avp3_rx_t;

void avp3_rx_init(avp3_rx_t *rx);
/* Devuelve 1 si `out` contiene una trama válida, 0 en otro caso. */
int avp3_rx_push(avp3_rx_t *rx, uint8_t byte, avp3_frame_t *out);

#ifdef __cplusplus
}
#endif
#endif
