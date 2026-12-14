#include "avp3_crc16.h"

/* Bit a bit, sin tabla: ahorra 512 B de Flash en la MEGA. Si el perfilado
 * lo exige, se sustituye por una tabla en PROGMEM sin cambiar la interfaz. */
uint16_t avp3_crc16_update(uint16_t crc, const uint8_t *data, size_t len)
{
    size_t i;
    uint8_t b;
    for (i = 0; i < len; i++) {
        crc ^= (uint16_t)((uint16_t)data[i] << 8);
        for (b = 0; b < 8; b++)
            crc = (crc & 0x8000u) ? (uint16_t)((crc << 1) ^ 0x1021u) : (uint16_t)(crc << 1);
    }
    return crc;
}

uint16_t avp3_crc16(const uint8_t *data, size_t len)
{
    return avp3_crc16_update(AVP3_CRC16_INIT, data, len);
}
