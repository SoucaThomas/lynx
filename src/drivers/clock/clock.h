#ifndef CLOCK_H
#define CLOCK_H

#include <stdint.h>

/* Bring the system clock up to 96 MHz off the 25 MHz HSE crystal (PLL), set the
 * flash wait states required at that speed, and update libopencm3's cached bus
 * frequencies. Call once, before any peripheral or the scheduler is started. */
void clock_init(void);

/* Blocking busy-wait for `ms` milliseconds using the DWT cycle counter. Works
 * before the scheduler/SysTick run; not for use inside tasks (use vTaskDelay). */
void delay_ms(uint32_t ms);
void delay_us(uint32_t us);

#endif // CLOCK_H
