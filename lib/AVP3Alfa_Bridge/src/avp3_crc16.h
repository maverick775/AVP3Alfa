#ifndef AVP3_CRC16_H
#define AVP3_CRC16_H
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif

/* CRC-16/CCITT-FALSE: poly 0x1021, init 0xFFFF, sin reflexión, xorout 0.
 * Valor de verificación: "123456789" -> 0x29B1.
 * Detecta corrupción accidental; NO autentica (AGENTS.md). */
#define AVP3_CRC16_INIT 0xFFFFu
uint16_t avp3_crc16_update(uint16_t crc, const uint8_t *data, size_t len);
uint16_t avp3_crc16(const uint8_t *data, size_t len);

#ifdef __cplusplus
}
#endif
#endif
