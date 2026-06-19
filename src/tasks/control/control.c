#include "control.h"
#include "mahony.h"

#include "FreeRTOS.h"
#include "semphr.h"
#include "task.h"

#include "drivers/imu/imu.h" // scale constants
#include "shared_state.h"

// Float math + libm (atan2f/asinf) needs more headroom than the minimal stack.
#define CONTROL_STACK_WORDS (configMINIMAL_STACK_SIZE * 2)
#define CONTROL_PRIORITY    (tskIDLE_PRIORITY + 6)

#define DPS_TO_RADS 0.0174532925f // π/180
#define NOMINAL_DT  (1.0f / 200.0f)

// Debug-only loop counter so a low-priority task can report the achieved rate.
static volatile uint32_t loops;
uint32_t control_loop_count(void) { return loops; }

static void control_task(void *arg) {
    (void)arg;

    mahony_t ahrs;
    mahony_init(&ahrs);
    TickType_t prev_ts = 0;
    bool have_prev = false;

    for (;;) {
        xSemaphoreTake(g_state.imu_data_ready, portMAX_DELAY);

        imu_sample_t s;
        xSemaphoreTake(g_state.imu_sample_mutex, portMAX_DELAY);
        s = g_state.imu_sample;
        xSemaphoreGive(g_state.imu_sample_mutex);

        // Raw counts → physical units (scale constants from imu.h).
        float gx = (float)s.gx / MPU6500_GYRO_LSB_PER_DPS * DPS_TO_RADS;
        float gy = (float)s.gy / MPU6500_GYRO_LSB_PER_DPS * DPS_TO_RADS;
        float gz = (float)s.gz / MPU6500_GYRO_LSB_PER_DPS * DPS_TO_RADS;
        float ax = (float)s.ax / MPU6500_ACCEL_LSB_PER_G;
        float ay = (float)s.ay / MPU6500_ACCEL_LSB_PER_G;
        float az = (float)s.az / MPU6500_ACCEL_LSB_PER_G;

        // dt from the sample timestamps (tick = 1 ms); nominal on the first
        // cycle, and guard against two samples landing in the same tick.
        float dt = NOMINAL_DT;
        if (have_prev) {
            dt = (float)(s.timestamp - prev_ts) / (float)configTICK_RATE_HZ;
            if (dt <= 0.0f) {
                dt = NOMINAL_DT;
            }
        }
        prev_ts = s.timestamp;
        have_prev = true;

        mahony_update(&ahrs, gx, gy, gz, ax, ay, az, dt);

        state_est_t est;
        mahony_to_euler(&ahrs, &est.roll_rad, &est.pitch_rad, &est.yaw_rad);
        est.roll_rate_rads = gx; // body rates straight from the gyro
        est.pitch_rate_rads = gy;
        est.yaw_rate_rads = gz;
        ss_set_state_est(&est);

        // TODO: rate/attitude PID → mixer → pwm_write_surfaces().
        loops++;
    }
}

void control_start(void) {
    BaseType_t ok =
        xTaskCreate(control_task, "control", CONTROL_STACK_WORDS, NULL, CONTROL_PRIORITY, NULL);
    configASSERT(ok == pdPASS);
    (void)ok; // configASSERT compiles out under NDEBUG
}
