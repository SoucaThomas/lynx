#include "tasks/blink.h"

#include "FreeRTOS.h"
#include "semphr.h"
#include "task.h"

#include "drivers/led/led.h"
#include "drivers/uart/uart.h"
#include "shared_state.h"
#include "tasks/control/control.h"

// 1 Hz heartbeat: toggle every 500 ms.
#define BLINK_PERIOD_MS   500
#define BLINK_STACK_WORDS configMINIMAL_STACK_SIZE
#define BLINK_PRIORITY    (tskIDLE_PRIORITY + 1)

#define DEG_PER_RAD 57.2957795f

static void blink_task(void *arg) {
    (void)arg;
    // Fixed-cadence wake so jitter in the toggle doesn't accumulate.
    TickType_t last_wake = xTaskGetTickCount();
    uint32_t prev = 0; // control-loop count at the previous print
    for (;;) {
        led_toggle();

        // Bring-up telemetry: the attitude estimate task_control publishes.
        // Read here (low priority) so UART stays out of task_control (§5.2).
        // printu has no %f, so report whole degrees.
        uint32_t now = control_loop_count();
        state_est_t est = ss_get_state_est();
        printu("rpy %d %d %d deg  ctrl %u Hz\n", (int)(est.roll_rad * DEG_PER_RAD),
               (int)(est.pitch_rad * DEG_PER_RAD), (int)(est.yaw_rad * DEG_PER_RAD),
               (now - prev) * 2); // 500 ms period → ×2
        prev = now;

        vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(BLINK_PERIOD_MS));
    }
}

void blink_start(void) {
    BaseType_t ok = xTaskCreate(blink_task, "blink", BLINK_STACK_WORDS, NULL, BLINK_PRIORITY, NULL);
    configASSERT(ok == pdPASS);
    (void)ok; // configASSERT compiles out under NDEBUG
}
