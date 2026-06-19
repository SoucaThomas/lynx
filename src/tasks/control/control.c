#include "control.h"
#include "mahony.h"
#include "pid.h"

#include "FreeRTOS.h"
#include "semphr.h"
#include "task.h"

#include "drivers/imu/imu.h"
#include "drivers/mixer/mixer.h"
#include "shared_state.h"

// Float math + libm (atan2f/asinf) needs more headroom than the minimal stack.
#define CONTROL_STACK_WORDS (configMINIMAL_STACK_SIZE * 2)
#define CONTROL_PRIORITY    (tskIDLE_PRIORITY + 6)

#define DPS_TO_RADS 0.0174532925f // π/180
#define NOMINAL_DT  (1.0f / 200.0f)

// Full-stick body-rate setpoints (rad/s). Stick ±1 commands these.
#define MAX_ROLL_RATE  3.5f // ~200 °/s
#define MAX_PITCH_RATE 1.75f
#define MAX_YAW_RATE   1.0f

#define RATE_KP        0.30f
#define RATE_KI        0.0f
#define RATE_KD        0.0f
#define RATE_I_LIMIT   0.3f
#define RATE_OUT_LIMIT 1.0f

// Debug-only loop counter so a low-priority task can report the achieved rate.
static volatile uint32_t loops;
uint32_t control_loop_count(void) { return loops; }

static void control_task(void *arg) {
    (void)arg;

    mahony_t ahrs;
    mahony_init(&ahrs);
    TickType_t prev_ts = 0;
    bool have_prev = false;

    pid_t pid_roll, pid_pitch, pid_yaw;
    pid_init(&pid_roll, RATE_KP, RATE_KI, RATE_KD, RATE_I_LIMIT, RATE_OUT_LIMIT);
    pid_init(&pid_pitch, RATE_KP, RATE_KI, RATE_KD, RATE_I_LIMIT, RATE_OUT_LIMIT);
    pid_init(&pid_yaw, RATE_KP, RATE_KI, RATE_KD, RATE_I_LIMIT, RATE_OUT_LIMIT);

    for (;;) {
        xSemaphoreTake(g_state.imu_data_ready, portMAX_DELAY);

        imu_sample_t s;
        xSemaphoreTake(g_state.imu_sample_mutex, portMAX_DELAY);
        s = g_state.imu_sample;
        xSemaphoreGive(g_state.imu_sample_mutex);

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

        // Surface output. DISARMED → neutral; ARMED → rate-stabilized
        rc_cmd_t cmd = ss_get_rc_cmd();
        arm_state_t arm;
        failsafe_mode_t fs;
        ss_get_arm_fs(&arm, &fs);

        control_surface_t surf = {0};
        if (arm != ARM_ARMED) {
            pid_reset(&pid_roll);
            pid_reset(&pid_pitch);
            pid_reset(&pid_yaw);
            // surf stays all-zero → neutral surfaces, throttle min.
        } else {
            surf.throttle = cmd.throttle;
            surf.aileron = pid_update(&pid_roll, cmd.roll * MAX_ROLL_RATE, est.roll_rate_rads, dt);
            surf.elevator =
                pid_update(&pid_pitch, cmd.pitch * MAX_PITCH_RATE, est.pitch_rate_rads, dt);
            surf.rudder = pid_update(&pid_yaw, cmd.yaw * MAX_YAW_RATE, est.yaw_rate_rads, dt);
        }
        mixer_write(&surf);

        loops++;
    }
}

void control_start(void) {
    BaseType_t ok =
        xTaskCreate(control_task, "control", CONTROL_STACK_WORDS, NULL, CONTROL_PRIORITY, NULL);
    configASSERT(ok == pdPASS);
    (void)ok; // configASSERT compiles out under NDEBUG
}
