#ifndef CLOCK_H
#define CLOCK_H

/* Bring the system clock up to 96 MHz off the 25 MHz HSE crystal (PLL), set the
 * flash wait states required at that speed, and update libopencm3's cached bus
 * frequencies. Call once, before any peripheral or the scheduler is started. */
void clock_init(void);

#endif // CLOCK_H
