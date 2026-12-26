/* El contrato de ModemService (F2) aún no tiene implementación: aquí solo se comprueba que compila. */
#include "avp3_modem.h"
#include "check.h"

int main(void)
{
    CHECK(AVP3_SMS_SUBMITTED == 0 && AVP3_SMS_P_ALARM == 0);
    CHECK(AVP3_PHONE_MAX == 1 + 15 + 1);
    return DONE();
}
