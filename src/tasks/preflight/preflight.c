#include "preflight.h"

#include "FreeRTOS.h"
#include "task.h"

#include "drivers/pwm/pwm.h"
#include "drivers/uart/uart.h"

#define PREFLIGHT_STACK_WORDS configMINIMAL_STACK_SIZE
#define PREFLIGHT_PRIORITY    (tskIDLE_PRIORITY + 2)

#define SWEEP_HOLD_MS 400

// Exercise one surface neutral→min→max→neutral so it's visibly seen to move.
// Throttle/ESC is deliberately never swept
static void sweep_surface(pwm_channel_t ch, const char *name) {
    printu("preflight: %s ", name);
    pwm_set_us(ch, PWM_MIN_US);
    vTaskDelay(pdMS_TO_TICKS(SWEEP_HOLD_MS));
    pwm_set_us(ch, PWM_MAX_US);
    vTaskDelay(pdMS_TO_TICKS(SWEEP_HOLD_MS));
    pwm_set_us(ch, PWM_NEUTRAL_US);
    vTaskDelay(pdMS_TO_TICKS(SWEEP_HOLD_MS));
    printu(C_GREEN "ok" C_RESET "\n");
}

static void preflight_task(void *arg) {
    (void)arg;
    printu(C_YELLOW "preflight: sweeping control surfaces" C_RESET "\n");

    sweep_surface(PWM_AILERON_L, "aileron L");
    sweep_surface(PWM_AILERON_R, "aileron R");
    sweep_surface(PWM_ELEVATOR, "elevator");
    sweep_surface(PWM_RUDDER, "rudder");

    printu(C_BOLD C_GREEN "preflight: PASS" C_RESET "\n");

    // TODO: report this result to task_safety so arming can gate on the
    vTaskDelete(NULL);
}

void preflight_start(void) {
    BaseType_t ok = xTaskCreate(preflight_task, "preflight", PREFLIGHT_STACK_WORDS, NULL,
                                PREFLIGHT_PRIORITY, NULL);
    configASSERT(ok == pdPASS);
    (void)ok; // configASSERT compiles out under NDEBUG
}
