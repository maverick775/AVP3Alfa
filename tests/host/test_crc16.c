#include "avp3_crc16.h"
#include "check.h"
int main(void)
{
    const uint8_t v[] = "123456789";
    CHECK(avp3_crc16(v, 9) == 0x29B1);                 /* valor de verificación del catálogo CRC */
    CHECK(avp3_crc16(v, 0) == 0xFFFF);
    CHECK(avp3_crc16_update(avp3_crc16(v, 4), v + 4, 5) == 0x29B1); /* incremental */
    return DONE();
}
