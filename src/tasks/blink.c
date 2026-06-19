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

static void blink_task(void *arg) {
    (void)arg;
    // Fixed-cadence wake so jitter in the toggle doesn't accumulate.
    TickType_t last_wake = xTaskGetTickCount();
    uint32_t prev = 0; // control-loop count at the previous print
    for (;;) {
        led_toggle();

        uint32_t now = control_loop_count();
        imu_sample_t s;
        xSemaphoreTake(g_state.imu_sample_mutex, portMAX_DELAY);
        s = g_state.imu_sample;
        xSemaphoreGive(g_state.imu_sample_mutex);
        printu("ctrl %u Hz  acc %d %d %d  gyr %d %d %d\n", (now - prev) * 2, // 500 ms period → ×2
               s.ax, s.ay, s.az, s.gx, s.gy, s.gz);
        prev = now;

        vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(BLINK_PERIOD_MS));
    }
}

void blink_start(void) {
    BaseType_t ok = xTaskCreate(blink_task, "blink", BLINK_STACK_WORDS, NULL, BLINK_PRIORITY, NULL);
    configASSERT(ok == pdPASS);
    (void)ok; // configASSERT compiles out under NDEBUG
}
