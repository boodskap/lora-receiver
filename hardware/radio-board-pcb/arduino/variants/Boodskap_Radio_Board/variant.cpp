// Our own radio board (RAK4630 module) for Seeed's nRF52 package. Made from Seeed's variant of the XIAO nRF52840.
// The licence of Seeed's package applies to this file (LGPL 2.1).
#include "variant.h"
#include "wiring_constants.h"
#include "wiring_digital.h"
#include "nrf.h"

const uint32_t g_ADigitalPinMap[] =
{
     2,  // D0: P0.02, the free analog pin
    47,  // D1: P1.15, radio DIO1 (inside the module)
    38,  // D2: P1.06, radio reset (inside)
    46,  // D3: P1.14, radio busy (inside)
    42,  // D4: P1.10, radio select (inside)
    36,  // D5: P1.04, leads nowhere: the module switches its antenna itself
    15,  // D6: P0.15
    16,  // D7: P0.16
    43,  // D8: P1.11, radio clock (inside)
    45,  // D9: P1.13, radio data out (inside)
    44,  // D10: P1.12, radio data in (inside)
    26,  // 11: P0.26, the red light
    26,  // 12: the same light, "blue" in the sketches
    26,  // 13: the same light, "green" in the sketches
    14,  // 14: P0.14, LOW = measure the battery
    33,  // 15: P1.01, leads nowhere
    33,  // 16: leads nowhere
    34,  // 17: P1.02, leads nowhere
    33,  // 18: leads nowhere
    33,  // 19: leads nowhere
    33,  // 20: leads nowhere
    33,  // 21: leads nowhere
    13,  // 22: P0.13, LOW = charge with 98 mA instead of 49 mA
    17,  // 23: P0.17, LOW while charging
    33,  // 24: leads nowhere
    33,  // 25: leads nowhere
    33,  // 26: leads nowhere
    33,  // 27: leads nowhere
    33,  // 28: leads nowhere
    33,  // 29: leads nowhere
     9,  // 30: P0.09, leads nowhere
    10,  // 31: P0.10, leads nowhere
    31,  // 32: P0.31, battery voltage
};

void initVariant()
{
    // Power for the antenna switch inside the module (P1.05). Without it the radio hears and sends next to nothing.
    // It stays on, also in sleep.
    nrf_gpio_cfg_output(37);
    nrf_gpio_pin_set(37);

    // HIGH until the program measures the battery, as on the XIAO
    pinMode(VBAT_ENABLE, OUTPUT);
    digitalWrite(VBAT_ENABLE, HIGH);

    // Low charging current
    pinMode(PIN_CHARGING_CURRENT, INPUT);

    pinMode(LED_RED, OUTPUT);
    digitalWrite(LED_RED, HIGH);
}
