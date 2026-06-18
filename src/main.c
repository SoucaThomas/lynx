#include <libopencm3/stm32/gpio.h>
#include <libopencm3/stm32/rcc.h>

static void delay(volatile uint32_t loops) {
    while (loops--) {
        __asm__ volatile("nop");
    }
}

int main(void) {
    rcc_clock_setup_pll(&rcc_hse_25mhz_3v3[RCC_CLOCK_3V3_96MHZ]);

    rcc_periph_clock_enable(RCC_GPIOC);
    gpio_mode_setup(GPIOC, GPIO_MODE_OUTPUT, GPIO_PUPD_NONE, GPIO13);

    for (;;) {
        gpio_toggle(GPIOC, GPIO13);
        delay(3000000);
    }

    return 0;
}
