/*
 * AVP3_MEGA — esqueleto del núcleo local de alarma (ATmega2560).
 *
 * Estado: PROPUESTA [DIS], gate G3. NO es firmware de campo.
 * Propósito inmediato: medir SRAM estática y min_ever de pila SIN software
 * celular (línea base DB-8 [PROP-LB]: min_ever >= 600 B, .data+.bss <= 6116 B).
 *
 * Reglas (AGENTS.md): sin new/malloc/String; cadenas en Flash; sin esperas
 * indefinidas; la alarma local nunca espera al Pico.
 *
 * Contenido pendiente, por migrar con clasificación (docs/referencia/herencia.md):
 *   RF 433 MHz (RCSwitch, INT0), sirena y salidas, política de admisión/rearme,
 *   tabla RF persistente (ADR-001), repetidor (pin 13), LED de estado (DB-5).
 */
#include <avp3_bridge.h>

// Puerto del bridge: Serial1 o Serial2 (docs/bridge/especificacion.md §3.2).
// Serial3 también está libre (corrección C-01, v0.3). Baudrate [PEND] B-02.
#define AVP3_BRIDGE_PORT Serial1
#define AVP3_BRIDGE_BAUD 38400UL

static avp3_rx_t g_rx;
static avp3_frame_t g_in;

// ---- Marca de agua de pila (stack painting) ----
extern uint8_t __heap_start;
extern uint8_t *__brkval;
static const uint8_t STACK_CANARY = 0xC5;

static void stack_paint(void) __attribute__((naked, used, section(".init3")));
static void stack_paint(void)
{
    uint8_t *p = &__heap_start;
    while (p < (uint8_t *)SP) { *p++ = STACK_CANARY; }
}

// Bytes nunca tocados entre el fin del heap/.bss y la pila = min_ever.
uint16_t avp3_stack_min_ever(void)
{
    const uint8_t *p = __brkval ? __brkval : &__heap_start;
    uint16_t n = 0;
    while (p < (const uint8_t *)SP && *p == STACK_CANARY) { p++; n++; }
    return n;
}

void setup()
{
    AVP3_BRIDGE_PORT.begin(AVP3_BRIDGE_BAUD);
    avp3_rx_init(&g_rx);
}

void loop()
{
    // Lazo cooperativo: cada tarea avanza y retorna. Nada bloquea.
    while (AVP3_BRIDGE_PORT.available() > 0) {
        if (avp3_rx_push(&g_rx, (uint8_t)AVP3_BRIDGE_PORT.read(), &g_in)) {
            // TODO(G3): despachar por tipo; validar longitud esperada -> NACK(BAD_LENGTH).
        }
    }
    // TODO(G3): rf_poll(); alarm_tick(); outputs_tick(); eeprom_tick(); bridge_tx_tick();
}
