#include "FreeRTOS.h"
#include "task.h"

#include "drivers/clock/clock.h"
#include "drivers/imu/imu.h"
#include "drivers/led/led.h"
#include "drivers/uart/uart.h"
#include "shared_state.h"
#include "tasks/blink.h"
#include "tasks/control/control.h"
#include "tasks/imu/imu_sampler.h"

// The single definition of the global state the extern in shared_state.h refers to
shared_state_t g_state;

int main(void) {
    clock_init();
    led_init();
    uart_init();
    printu(C_BOLD C_GREEN "lynx boot" C_RESET "\n");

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

    shared_state_init();

    blink_start();
    task_imu_sampler_start();
    control_start();

    vTaskStartScheduler();

    // Only reached if the kernel couldn't allocate the idle/timer task.
    for (;;) {
        __asm__ volatile("bkpt 0");
    }
}
