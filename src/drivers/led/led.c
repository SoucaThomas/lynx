#include "led.h"
#include "libopencm3/stm32/f4/gpio.h"
#include "libopencm3/stm32/f4/rcc.h"

void led_init(void) {
    rcc_periph_clock_enable(RCC_GPIOC);
    gpio_mode_setup(LED_PORT, GPIO_MODE_OUTPUT, GPIO_PUPD_NONE, LED_PIN);
    gpio_set(LED_PORT, LED_PIN); /* active-low: off at boot */
}

void led_toggle(void) { gpio_toggle(LED_PORT, LED_PIN); }