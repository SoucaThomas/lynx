#include "FreeRTOS.h"
#include "drivers/imu/imu.h"
#include "task.h"

#include "drivers/clock/clock.h"
#include "drivers/led/led.h"
#include "tasks/blink.h"

int main(void) {
    clock_init();
    led_init();

    if (imu_init() != IMU_OK) {
        for (;;)
            __asm__ volatile("bkpt 0");
    }

    blink_start();

    vTaskStartScheduler();

    // Only reached if the kernel couldn't allocate the idle/timer task.
    for (;;) {
        __asm__ volatile("bkpt 0");
    }
}
