#include "tasks/blink.h"

#include "FreeRTOS.h"
#include "task.h"

#include "drivers/led/led.h"

// 1 Hz heartbeat: toggle every 500 ms.
#define BLINK_PERIOD_MS   500
#define BLINK_STACK_WORDS configMINIMAL_STACK_SIZE
#define BLINK_PRIORITY    (tskIDLE_PRIORITY + 1)

static void blink_task(void *arg) {
    (void)arg;
    // Fixed-cadence wake so jitter in the toggle doesn't accumulate.
    TickType_t last_wake = xTaskGetTickCount();
    for (;;) {
        led_toggle();
        vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(BLINK_PERIOD_MS));
    }
}

void blink_start(void) {
    BaseType_t ok = xTaskCreate(blink_task, "blink", BLINK_STACK_WORDS, NULL, BLINK_PRIORITY, NULL);
    configASSERT(ok == pdPASS);
    (void)ok; // configASSERT compiles out under NDEBUG
}
