#include "safety.h"

#include "FreeRTOS.h"
#include "semphr.h"
#include "task.h"

#include "drivers/iwdg/iwdg.h"
#include "drivers/pwm/pwm.h"
#include "drivers/uart/uart.h"
#include "shared_state.h"

#define SAFETY_STACK_WORDS (configMINIMAL_STACK_SIZE * 2) // printu headroom
#define SAFETY_PRIORITY    (tskIDLE_PRIORITY + 5)
#define SAFETY_PERIOD_MS   20 // 50 Hz

// Failsafe ladder thresholds
#define FS_HOLD_MS 500u
#define FS_RTL_MS  2000u
#define FS_LAND_MS 10000u

// Arm state machine.
#define ARM_HOLD_MS    1000u // ARMING → ARMED dwell with no fault
#define PREARM_LINK_MS 500u  // RC packet fresher than this
#define PREARM_IMU_MS  100u  // IMU sample fresher than this
#define THROTTLE_ZERO  0.05f // stick-down threshold for arming

static const char *const FS_NAMES[] = {"NORMAL", "HOLD", "RTL", "LAND"};
static const char *const ARM_NAMES[] = {"DISARMED", "ARMING", "ARMED"};

static failsafe_mode_t failsafe_from_age(uint32_t age_ms) {
    if (age_ms >= FS_LAND_MS) {
        return FS_LAND;
    }
    if (age_ms >= FS_RTL_MS) {
        return FS_RTL;
    }
    if (age_ms >= FS_HOLD_MS) {
        return FS_HOLD;
    }
    return FS_NORMAL;
}

static void safety_task(void *arg) {
    (void)arg;

    iwdg_init(); // start watching now that the slow boot init is done

    TickType_t last_wake = xTaskGetTickCount();
    TickType_t arming_since = 0;
    arm_state_t arm = ARM_DISARMED;
    failsafe_mode_t prev_fs = FS_NORMAL;
    arm_state_t prev_arm = ARM_DISARMED;

    for (;;) {
        TickType_t now = xTaskGetTickCount();

        // Freshness by subtraction so it survives the 32-bit tick rollover
        uint32_t pkt_age = (uint32_t)(now - g_state.last_pkt_tick);
        failsafe_mode_t fs = failsafe_from_age(pkt_age);
        // TODO: battery low → FS_RTL / FS_LAND once the ADC + divider exist.

        rc_cmd_t cmd = ss_get_rc_cmd();

        xSemaphoreTake(g_state.imu_sample_mutex, portMAX_DELAY);
        TickType_t imu_ts = g_state.imu_sample.timestamp;
        xSemaphoreGive(g_state.imu_sample_mutex);

        bool link_ok = pkt_age < PREARM_LINK_MS;
        bool imu_ok = (uint32_t)(now - imu_ts) < PREARM_IMU_MS;
        bool prearm_ok = link_ok && imu_ok; // TODO: && battery_ok

        // Arm state machine. Kill switch is an unconditional disarm.
        if (cmd.kill) {
            arm = ARM_DISARMED;
        } else {
            switch (arm) {
            case ARM_DISARMED:
                if (cmd.armed && cmd.throttle < THROTTLE_ZERO && prearm_ok) {
                    arm = ARM_ARMING;
                    arming_since = now;
                }
                break;
            case ARM_ARMING:
                if (!cmd.armed || !prearm_ok) {
                    arm = ARM_DISARMED;
                } else if ((uint32_t)(now - arming_since) >= ARM_HOLD_MS) {
                    arm = ARM_ARMED;
                }
                break;
            case ARM_ARMED:
                if (!cmd.armed || fs == FS_LAND) {
                    arm = ARM_DISARMED;
                }
                break;
            }
        }

        // Motor kill: throttle is only live when ARMED and not in a LAND failsafe.
        if (arm != ARM_ARMED || fs == FS_LAND) {
            pwm_set_us(PWM_THROTTLE, PWM_MIN_US);
        }

        ss_set_arm_fs(arm, fs);

        // Bring-up: announce transitions (remove before tuning flights).
        if (fs != prev_fs) {
            printu("FAILSAFE -> %s\n", FS_NAMES[fs]);
            prev_fs = fs;
        }
        if (arm != prev_arm) {
            printu("ARM -> %s\n", ARM_NAMES[arm]);
            prev_arm = arm;
        }

        iwdg_kick(); // every iteration — a hang here resets the MCU (<1 s)
        vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(SAFETY_PERIOD_MS));
    }
}

void safety_start(void) {
    BaseType_t ok =
        xTaskCreate(safety_task, "safety", SAFETY_STACK_WORDS, NULL, SAFETY_PRIORITY, NULL);
    configASSERT(ok == pdPASS);
    (void)ok; // configASSERT compiles out under NDEBUG
}
