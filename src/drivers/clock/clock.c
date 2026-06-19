#include "clock.h"

#include <libopencm3/cm3/dwt.h>
#include <libopencm3/stm32/flash.h>
#include <libopencm3/stm32/rcc.h>

void clock_init(void) {
    // Enable HSE and wait
    rcc_osc_on(RCC_HSE);
    rcc_wait_for_osc_ready(RCC_HSE);

    // Configure PLL
    rcc_set_main_pll_hse(25, 192, 2, 4, 0);
    // PLLM=25, PLLN=192, PLLP=2 (div 2), PLLQ=4

    // Flash latency MUST be raised before the core runs at 96 MHz: flash can't
    // be read reliably above 30 MHz with 0 wait states, so fetching the next
    // instruction after the sysclk switch would fault. 3 WS covers 90-100 MHz
    // at 2.7-3.6V (RM0383 Table 6). Enable prefetch + I/D caches while here.
    flash_prefetch_enable();
    flash_set_ws(FLASH_ACR_LATENCY_3WS);
    flash_dcache_enable();
    flash_icache_enable();

    rcc_set_hpre(RCC_CFGR_HPRE_NODIV);
    rcc_set_ppre1(RCC_CFGR_PPRE_DIV2);
    rcc_set_ppre2(RCC_CFGR_PPRE_NODIV);

    // Enable PLL and switch
    rcc_osc_on(RCC_PLL);
    rcc_wait_for_osc_ready(RCC_PLL);
    rcc_set_sysclk_source(RCC_CFGR_SW_PLL);
    rcc_wait_for_sysclk_status(RCC_PLL);

    rcc_ahb_frequency = 96000000;
    rcc_apb1_frequency = 48000000;
    rcc_apb2_frequency = 96000000;

    // DWT cycle counter
    dwt_enable_cycle_counter();
}

void delay_ms(uint32_t ms) {
    uint32_t cycles = ms * (rcc_ahb_frequency / 1000u);
    uint32_t start = dwt_read_cycle_counter();
    while ((dwt_read_cycle_counter() - start) < cycles) {
    }
}

void delay_us(uint32_t us) {
    uint32_t cycles = us * (rcc_ahb_frequency / 1000000u);
    uint32_t start = dwt_read_cycle_counter();
    while ((dwt_read_cycle_counter() - start) < cycles) {
    }
}
