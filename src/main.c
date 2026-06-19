#include "FreeRTOS.h"
#include "task.h"

#include "banner.h"
#include "drivers/clock/clock.h"
#include "drivers/imu/imu.h"
#include "drivers/led/led.h"
#include "drivers/nrf24/nrf24.h"
#include "drivers/pwm/pwm.h"
#include "drivers/uart/uart.h"
#include "shared_state.h"
#include "tasks/control/control.h"
#include "tasks/imu/imu_sampler.h"
#include "tasks/preflight/preflight.h"
#include "tasks/radio/radio.h"
#include "tasks/safety/safety.h"

#include <libopencm3/stm32/rcc.h>

// The single definition of the global state the extern in shared_state.h refers to
shared_state_t g_state;

// Print why the MCU last reset, then clear the flags. IWDG here means something
// hung long enough that task_safety stopped kicking the watchdog.
static void print_reset_cause(void) {
    uint32_t csr = RCC_CSR;
    if (csr & RCC_CSR_IWDGRSTF) {
        printu(C_RED "reset: IWDG (a task hung)" C_RESET "\n");
    } else if (csr & RCC_CSR_SFTRSTF) {
        printu("reset: software\n");
    } else if (csr & RCC_CSR_PINRSTF) {
        printu("reset: pin/power\n");
    } else {
        printu("reset: 0x%x\n", (unsigned)(csr >> 24));
    }
    RCC_CSR |= RCC_CSR_RMVF; // clear for next boot
}

int main(void) {
    clock_init();
    led_init();
    uart_init();
    delay_ms(2000);
    pwm_init(); // early: drives throttle to minimum, surfaces neutral
    print_banner();
    print_reset_cause();

    if (imu_init() != IMU_OK) {
        printu(C_RED "imu init failed" C_RESET "\n");
        uart_flush();
        for (;;)
            __asm__ volatile("bkpt 0");
    }

    // Must run before the sampler owns the bus and while the board is still.
    printu(C_YELLOW "calibrating gyro — hold still" C_RESET "\n");
    imu_calibrate_gyro();
    printu(C_GREEN "gyro calibrated" C_RESET "\n");

    // Radio bring-up: STATUS register is the nRF24's WHO_AM_I.
    nrf24_status_t nrf = nrf24_init();
    printu("nrf24 STATUS 0x%x %s\n", nrf24_read_reg(NRF24_REG_STATUS),
           nrf == NRF24_OK ? C_GREEN "(ok)" C_RESET : C_RED "(BAD, expect 0xe)" C_RESET);

    shared_state_init();

    task_imu_sampler_start();
    control_start();
    radio_start();  // nRF24 RX: decode control frames → rc_cmd
    safety_start(); // arm state, failsafe ladder, IWDG, motor kill
    // preflight_start();  // TEMP (step 15): control now owns the surfaces (it
    // writes neutral when DISARMED), which overrides the preflight sweep.
    // Re-enable under proper arm-state gating (DISARMED=preflight, ARMED=control).

    vTaskStartScheduler();

    // Only reached if the kernel couldn't allocate the idle/timer task.
    for (;;) {
        __asm__ volatile("bkpt 0");
    }
}
