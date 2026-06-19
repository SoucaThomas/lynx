#include "iwdg.h"

#include <libopencm3/stm32/iwdg.h>

#define IWDG_TIMEOUT_MS 500

void iwdg_init(void) {
    iwdg_set_period_ms(IWDG_TIMEOUT_MS);
    iwdg_start(); // once started it cannot be stopped
}

void iwdg_kick(void) { iwdg_reset(); }
