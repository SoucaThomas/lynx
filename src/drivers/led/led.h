#ifndef LED_H
#define LED_H

#include <libopencm3/stm32/gpio.h>

#define LED_PORT GPIOC
#define LED_PIN  GPIO13

void led_init(void);
void led_toggle(void);

#endif // LED_H