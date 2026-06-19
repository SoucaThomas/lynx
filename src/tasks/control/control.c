#include "control.h"

#include "FreeRTOS.h"
#include "semphr.h"
#include "task.h"

#include "shared_state.h"

#define CONTROL_STACK_WORDS configMINIMAL_STACK_SIZE
#define CONTROL_PRIORITY    (tskIDLE_PRIORITY + 6)

// Debug-only loop counter so a low-priority task can report the achieved rate.
static volatile uint32_t loops;
uint32_t control_loop_count(void) { return loops; }

static void control_task(void *arg) {
    (void)arg;
    for (;;) {
        xSemaphoreTake(g_state.imu_data_ready, portMAX_DELAY);

        imu_sample_t s;
        xSemaphoreTake(g_state.imu_sample_mutex, portMAX_DELAY);
        s = g_state.imu_sample;
        xSemaphoreGive(g_state.imu_sample_mutex);

        (void)s; // TODO: scale → Mahony filter → ss_set_state_est()
                 // TODO: rate/attitude PID → mixer → pwm_write_surfaces()
        loops++;
    }
}

void control_start(void) {
    BaseType_t ok =
        xTaskCreate(control_task, "control", CONTROL_STACK_WORDS, NULL, CONTROL_PRIORITY, NULL);
    configASSERT(ok == pdPASS);
    (void)ok;
}
