/*
 * Lynx FC startup / vector table for the STM32F411CEU6 (Cortex-M4F).
 *
 * This is a from-scratch startup: we own the vector table and reset handler
 * rather than linking libopencm3's lib/cm3/vector.c. Because nothing in the
 * firmware references libopencm3's `vector_table`/`reset_handler` symbols, the
 * linker never extracts that archive member, so there is no duplicate-symbol
 * clash even though we still link libopencm3 for peripheral access.
 *
 * Handler symbol names match libopencm3's generated convention exactly
 * (`<irq>_isr`, plus the Cortex core names `sv_call_handler` etc.). That means:
 *   - A libopencm3-style driver ISR, e.g. `void spi1_isr(void) {...}`, links
 *     straight into the table by overriding the weak default below.
 *   - FreeRTOSConfig.h maps the kernel handlers onto the core names:
 *         #define vPortSVCHandler    sv_call_handler
 *         #define xPortPendSVHandler pend_sv_handler
 *         #define xPortSysTickHandler sys_tick_handler
 *     so the ARM_CM4F port provides the strong definitions that override the
 *     weak placeholders here.
 *
 * The IRQ list and its ordering are generated from libopencm3's
 * include/libopencm3/stm32/f4/irq.json, which is the authoritative F4 NVIC
 * layout (matching RM0383 Table 38 for the slots the F411 implements). Slots
 * for peripherals absent on the F411 are retained so NVIC_*_IRQ indices stay
 * correct; they point at default_isr and never fire.
 *
 * Datasheet references:
 *   - RM0383 (STM32F411 RM), Table 38 "Vector table" — IRQ numbers/positions.
 *   - PM0214 (STM32 Cortex-M4 Programming Manual) 4.6.1 — CPACR/FPU enable.
 *
 * DO NOT EDIT the IRQ declaration block or table body by hand: regenerate from
 * irq.json (see scripts note in the repo) to keep both lists in lockstep.
 */

#include <stdint.h>

/* Linker-script symbols (see linker/stm32f411xe.ld). */
extern uint32_t _data_loadaddr, _data, _edata, _ebss, _stack;

/* Application entry point. */
int main(void);

#define WEAK_DEFAULT __attribute__((weak, alias("default_isr")))

void reset_handler(void);
void default_isr(void);

/* --- Cortex-M4 core exception handlers (libopencm3 names) ----------------- */
void nmi_handler(void) WEAK_DEFAULT;
void hard_fault_handler(void) WEAK_DEFAULT;
void mem_manage_handler(void) WEAK_DEFAULT;
void bus_fault_handler(void) WEAK_DEFAULT;
void usage_fault_handler(void) WEAK_DEFAULT;
void sv_call_handler(void) WEAK_DEFAULT; /* -> vPortSVCHandler */
void debug_monitor_handler(void) WEAK_DEFAULT;
void pend_sv_handler(void) WEAK_DEFAULT;  /* -> xPortPendSVHandler */
void sys_tick_handler(void) WEAK_DEFAULT; /* -> xPortSysTickHandler */

/* --- STM32F4 maskable interrupt handlers (generated from irq.json) -------- */
void nvic_wwdg_isr(void) WEAK_DEFAULT;
void pvd_isr(void) WEAK_DEFAULT;
void tamp_stamp_isr(void) WEAK_DEFAULT;
void rtc_wkup_isr(void) WEAK_DEFAULT;
void flash_isr(void) WEAK_DEFAULT;
void rcc_isr(void) WEAK_DEFAULT;
void exti0_isr(void) WEAK_DEFAULT;
void exti1_isr(void) WEAK_DEFAULT;
void exti2_isr(void) WEAK_DEFAULT;
void exti3_isr(void) WEAK_DEFAULT;
void exti4_isr(void) WEAK_DEFAULT;
void dma1_stream0_isr(void) WEAK_DEFAULT;
void dma1_stream1_isr(void) WEAK_DEFAULT;
void dma1_stream2_isr(void) WEAK_DEFAULT;
void dma1_stream3_isr(void) WEAK_DEFAULT;
void dma1_stream4_isr(void) WEAK_DEFAULT;
void dma1_stream5_isr(void) WEAK_DEFAULT;
void dma1_stream6_isr(void) WEAK_DEFAULT;
void adc_isr(void) WEAK_DEFAULT;
void can1_tx_isr(void) WEAK_DEFAULT;  /* not on F411 */
void can1_rx0_isr(void) WEAK_DEFAULT; /* not on F411 */
void can1_rx1_isr(void) WEAK_DEFAULT; /* not on F411 */
void can1_sce_isr(void) WEAK_DEFAULT; /* not on F411 */
void exti9_5_isr(void) WEAK_DEFAULT;
void tim1_brk_tim9_isr(void) WEAK_DEFAULT;
void tim1_up_tim10_isr(void) WEAK_DEFAULT;
void tim1_trg_com_tim11_isr(void) WEAK_DEFAULT;
void tim1_cc_isr(void) WEAK_DEFAULT;
void tim2_isr(void) WEAK_DEFAULT;
void tim3_isr(void) WEAK_DEFAULT;
void tim4_isr(void) WEAK_DEFAULT;
void i2c1_ev_isr(void) WEAK_DEFAULT;
void i2c1_er_isr(void) WEAK_DEFAULT;
void i2c2_ev_isr(void) WEAK_DEFAULT;
void i2c2_er_isr(void) WEAK_DEFAULT;
void spi1_isr(void) WEAK_DEFAULT;
void spi2_isr(void) WEAK_DEFAULT;
void usart1_isr(void) WEAK_DEFAULT;
void usart2_isr(void) WEAK_DEFAULT;
void usart3_isr(void) WEAK_DEFAULT; /* not on F411 */
void exti15_10_isr(void) WEAK_DEFAULT;
void rtc_alarm_isr(void) WEAK_DEFAULT;
void usb_fs_wkup_isr(void) WEAK_DEFAULT;
void tim8_brk_tim12_isr(void) WEAK_DEFAULT;     /* not on F411 */
void tim8_up_tim13_isr(void) WEAK_DEFAULT;      /* not on F411 */
void tim8_trg_com_tim14_isr(void) WEAK_DEFAULT; /* not on F411 */
void tim8_cc_isr(void) WEAK_DEFAULT;            /* not on F411 */
void dma1_stream7_isr(void) WEAK_DEFAULT;
void fsmc_isr(void) WEAK_DEFAULT; /* not on F411 */
void sdio_isr(void) WEAK_DEFAULT;
void tim5_isr(void) WEAK_DEFAULT;
void spi3_isr(void) WEAK_DEFAULT;
void uart4_isr(void) WEAK_DEFAULT;    /* not on F411 */
void uart5_isr(void) WEAK_DEFAULT;    /* not on F411 */
void tim6_dac_isr(void) WEAK_DEFAULT; /* not on F411 */
void tim7_isr(void) WEAK_DEFAULT;     /* not on F411 */
void dma2_stream0_isr(void) WEAK_DEFAULT;
void dma2_stream1_isr(void) WEAK_DEFAULT;
void dma2_stream2_isr(void) WEAK_DEFAULT;
void dma2_stream3_isr(void) WEAK_DEFAULT;
void dma2_stream4_isr(void) WEAK_DEFAULT;
void eth_isr(void) WEAK_DEFAULT;      /* not on F411 */
void eth_wkup_isr(void) WEAK_DEFAULT; /* not on F411 */
void can2_tx_isr(void) WEAK_DEFAULT;  /* not on F411 */
void can2_rx0_isr(void) WEAK_DEFAULT; /* not on F411 */
void can2_rx1_isr(void) WEAK_DEFAULT; /* not on F411 */
void can2_sce_isr(void) WEAK_DEFAULT; /* not on F411 */
void otg_fs_isr(void) WEAK_DEFAULT;
void dma2_stream5_isr(void) WEAK_DEFAULT;
void dma2_stream6_isr(void) WEAK_DEFAULT;
void dma2_stream7_isr(void) WEAK_DEFAULT;
void usart6_isr(void) WEAK_DEFAULT;
void i2c3_ev_isr(void) WEAK_DEFAULT;
void i2c3_er_isr(void) WEAK_DEFAULT;
void otg_hs_ep1_out_isr(void) WEAK_DEFAULT; /* not on F411 */
void otg_hs_ep1_in_isr(void) WEAK_DEFAULT;  /* not on F411 */
void otg_hs_wkup_isr(void) WEAK_DEFAULT;    /* not on F411 */
void otg_hs_isr(void) WEAK_DEFAULT;         /* not on F411 */
void dcmi_isr(void) WEAK_DEFAULT;           /* not on F411 */
void cryp_isr(void) WEAK_DEFAULT;           /* not on F411 */
void hash_rng_isr(void) WEAK_DEFAULT;       /* not on F411 */
void fpu_isr(void) WEAK_DEFAULT;
void uart7_isr(void) WEAK_DEFAULT; /* not on F411 */
void uart8_isr(void) WEAK_DEFAULT; /* not on F411 */
void spi4_isr(void) WEAK_DEFAULT;
void spi5_isr(void) WEAK_DEFAULT;
void spi6_isr(void) WEAK_DEFAULT;        /* not on F411 */
void sai1_isr(void) WEAK_DEFAULT;        /* not on F411 */
void lcd_tft_isr(void) WEAK_DEFAULT;     /* not on F411 */
void lcd_tft_err_isr(void) WEAK_DEFAULT; /* not on F411 */
void dma2d_isr(void) WEAK_DEFAULT;       /* not on F411 */

#define IRQ_COUNT 91u

typedef void (*vector_entry_t)(void);

/* Layout per ARMv7-M: initial SP, reset, then the system exceptions at their
 * fixed offsets, followed by the device IRQ array. */
typedef struct {
    uint32_t *initial_sp;
    vector_entry_t reset;
    vector_entry_t nmi;
    vector_entry_t hard_fault;
    vector_entry_t mem_manage; /* offset 0x10 */
    vector_entry_t bus_fault;
    vector_entry_t usage_fault;
    vector_entry_t reserved_x1c[4];
    vector_entry_t sv_call; /* offset 0x2c */
    vector_entry_t debug_monitor;
    vector_entry_t reserved_x34;
    vector_entry_t pend_sv;
    vector_entry_t systick;        /* offset 0x3c */
    vector_entry_t irq[IRQ_COUNT]; /* offset 0x40 onward */
} vector_table_t;

__attribute__((section(".vectors"), used)) vector_table_t vector_table = {
    .initial_sp = &_stack,
    .reset = reset_handler,
    .nmi = nmi_handler,
    .hard_fault = hard_fault_handler,
    .mem_manage = mem_manage_handler,
    .bus_fault = bus_fault_handler,
    .usage_fault = usage_fault_handler,
    .sv_call = sv_call_handler,
    .debug_monitor = debug_monitor_handler,
    .pend_sv = pend_sv_handler,
    .systick = sys_tick_handler,
    .irq =
        {
            nvic_wwdg_isr,
            pvd_isr,
            tamp_stamp_isr,
            rtc_wkup_isr,
            flash_isr,
            rcc_isr,
            exti0_isr,
            exti1_isr,
            exti2_isr,
            exti3_isr,
            exti4_isr,
            dma1_stream0_isr,
            dma1_stream1_isr,
            dma1_stream2_isr,
            dma1_stream3_isr,
            dma1_stream4_isr,
            dma1_stream5_isr,
            dma1_stream6_isr,
            adc_isr,
            can1_tx_isr,
            can1_rx0_isr,
            can1_rx1_isr,
            can1_sce_isr,
            exti9_5_isr,
            tim1_brk_tim9_isr,
            tim1_up_tim10_isr,
            tim1_trg_com_tim11_isr,
            tim1_cc_isr,
            tim2_isr,
            tim3_isr,
            tim4_isr,
            i2c1_ev_isr,
            i2c1_er_isr,
            i2c2_ev_isr,
            i2c2_er_isr,
            spi1_isr,
            spi2_isr,
            usart1_isr,
            usart2_isr,
            usart3_isr,
            exti15_10_isr,
            rtc_alarm_isr,
            usb_fs_wkup_isr,
            tim8_brk_tim12_isr,
            tim8_up_tim13_isr,
            tim8_trg_com_tim14_isr,
            tim8_cc_isr,
            dma1_stream7_isr,
            fsmc_isr,
            sdio_isr,
            tim5_isr,
            spi3_isr,
            uart4_isr,
            uart5_isr,
            tim6_dac_isr,
            tim7_isr,
            dma2_stream0_isr,
            dma2_stream1_isr,
            dma2_stream2_isr,
            dma2_stream3_isr,
            dma2_stream4_isr,
            eth_isr,
            eth_wkup_isr,
            can2_tx_isr,
            can2_rx0_isr,
            can2_rx1_isr,
            can2_sce_isr,
            otg_fs_isr,
            dma2_stream5_isr,
            dma2_stream6_isr,
            dma2_stream7_isr,
            usart6_isr,
            i2c3_ev_isr,
            i2c3_er_isr,
            otg_hs_ep1_out_isr,
            otg_hs_ep1_in_isr,
            otg_hs_wkup_isr,
            otg_hs_isr,
            dcmi_isr,
            cryp_isr,
            hash_rng_isr,
            fpu_isr,
            uart7_isr,
            uart8_isr,
            spi4_isr,
            spi5_isr,
            spi6_isr,
            sai1_isr,
            lcd_tft_isr,
            lcd_tft_err_isr,
            dma2d_isr,
        },
};

/* Default handler: park here so a fault/unexpected IRQ is trivially caught
 * under the debugger instead of running off into undefined behaviour. */
void default_isr(void) {
    while (1) {
        __asm__ volatile("bkpt 0");
    }
}

/*
 * Reset handler. Runs from the reset vector with the MSP already loaded from
 * vector_table.initial_sp by the core. Must establish the C runtime before any
 * C code that touches globals or the FPU executes.
 */
void reset_handler(void) {
    /* Copy initialised data from its FLASH load address into SRAM. */
    uint32_t *src = &_data_loadaddr;
    uint32_t *dst = &_data;
    while (dst < &_edata) {
        *dst++ = *src++;
    }

    /* Zero the .bss segment. */
    while (dst < &_ebss) {
        *dst++ = 0;
    }

    /*
     * Enable the FPU before any floating-point instruction executes. We build
     * with -mfloat-abi=hard, so the compiler may emit FP ops anywhere; the
     * coprocessor must be powered on first or that traps as a UsageFault.
     * Grant full (CP10/CP11) access via CPACR. PM0214 §4.6.1: CPACR is at
     * 0xE000ED88, bits [23:20] = 0b1111 for full access to CP10 and CP11.
     */
    volatile uint32_t *const CPACR = (volatile uint32_t *)0xE000ED88U;
    *CPACR |= (0xFU << 20);
    __asm__ volatile("dsb");
    __asm__ volatile("isb");

    (void)main();

    /* main() should never return; trap if it does. */
    while (1) {
        __asm__ volatile("bkpt 0");
    }
}
