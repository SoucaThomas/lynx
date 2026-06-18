#ifndef SHARED_STATE_H
#define SHARED_STATE_H

#include "FreeRTOS.h"
#include "queue.h"
#include "semphr.h"
#include <stdbool.h>
#include <stdint.h>

// ─── Arm State ───────────────────────────────────────────────────────────────
typedef enum {
    ARM_DISARMED = 0,
    ARM_ARMING, // waiting for pre arm checks
    ARM_ARMED,
} arm_state_t;

// ─── Failsafe Modes ──────────────────────────────────────────────────────────
typedef enum {
    FS_NORMAL = 0,
    FS_HOLD, // maintain altitude, dir
    FS_RTL,  // return to land position
    FS_LAND, // descend
} failsafe_mode_t;

// ─── Flight Modes ────────────────────────────────────────────────────────────
typedef enum {
    FM_MANUAL = 0,
    FM_GUIDED,
    FM_CIRCLE,
    FM_AUTO,
} fm_mode_t;

// ─── Rc Command ──────────────────────────────────────────────────────────────
typedef struct {
    float throttle; // 0.0 - 1.0
    float roll;     // -1.0 - 1.0
    float pitch;    // -1.0 - 1.0
    float yaw;      // -1.0 - 1.0

    bool armed; // arm switch position
    bool kill;  // kill switch

    uint8_t seq; // rolling seq number

    fm_mode_t mode;
} rc_cmd_t;

// ─── Attitude / rate estimate ────────────────────────────────────────────────
typedef struct {
    float roll_rad;
    float pitch_rad;
    float yaw_rad;
    float roll_rate_rads;
    float pitch_rate_rads;
    float yaw_rate_rads;
} state_est_t;

// ─── Raw Imu Sample ──────────────────────────────────────────────────────────
typedef struct {
    int16_t ax, ay, az; // raw acceleration
    int16_t gx, gy, gz; // raw gyro
    uint32_t timestamp;
} imu_sample_t;

// ─── Navigation Sensors ──────────────────────────────────────────────────────
typedef struct {
    float lat_deg;
    float lon_deg;
    float alt_m;
    float vel_n_ms;
    float vel_e_ms;
    float vel_d_ms;
    bool fix_valid;
    uint8_t num_sats;
} gps_data_t;

typedef struct {
    float heading; // 0-360, magnatic
    bool valid;
} mag_dat_t;

typedef struct {
    float pressure_pa;
    float temp_c;
    float alt_m; // altitude relative to bood
    bool valid;
} baro_dat_t;

// ─── Output ──────────────────────────────────────────────────────────────────
typedef struct {
    float throttle; //  0.0 - +1.0
    float aileron;  // -1.0 - +1.0
    float elevator; // -1.0 - +1.0
    float rudder;   // -1.0 - +1.0
    float flaps;    //  0.0 - +1.0
} control_surface_t;

// ─── Log Record ──────────────────────────────────────────────────────────────
typedef enum {
    LOG_CONTROL = 0,
    LOG_RADIO,
    LOG_SAFETY,
    LOG_NAV,
    LOG_EVENT,
} log_type_t;

typedef struct {
    uint32_t timestamp_ms;
    log_type_t type;

    union {
        struct {
            imu_sample_t imu;
            state_est_t est;
            control_surface_t control_surface;
        } control;
        struct {
            rc_cmd_t cmd;
            uint8_t rssi;
        } radio;
        struct {
            failsafe_mode_t mode;
            arm_state_t arm;
            uint16_t batt_mv;
        } safety;
        struct {
            gps_data_t gps;
            baro_dat_t baro;
        } nav;
        struct {
            char msg[32];
        } event;
    };
} log_record_t;

#define LOG_QUEUE_DEPTH 64

// ─── Share State ─────────────────────────────────────────────────────────────
typedef struct {
    // ─── Rc / Radio ──────────────────────────────────────────────────────
    rc_cmd_t rc_cmd;
    SemaphoreHandle_t rc_cmd_mutex;
    TickType_t last_pkt_tick;

    // ─── Attitude Estimate ───────────────────────────────────────────────
    state_est_t est;
    SemaphoreHandle_t est_mutex;

    // ─── Imu Raw Sampe ───────────────────────────────────────────────────
    imu_sample_t imu_sample;
    SemaphoreHandle_t imu_sample_mutex;
    SemaphoreHandle_t imu_data_ready;

    // ─── Navigation ──────────────────────────────────────────────────────
    gps_data_t gps;
    mag_dat_t mag;
    baro_dat_t baro;
    SemaphoreHandle_t nav_mutex;

    // ─── Control Surface ─────────────────────────────────────────────────
    control_surface_t control_surface;
    SemaphoreHandle_t control_surface_mutex;

    // ─── Battery ─────────────────────────────────────────────────────────
    uint16_t batt_mv;

    // ─── Arm / Failsafe State ────────────────────────────────────────────
    arm_state_t arm_state;
    failsafe_mode_t failsafe_mode;
    SemaphoreHandle_t arm_fs_mutex;

    // ─── Logging Queue ───────────────────────────────────────────────────
    SemaphoreHandle_t log_queue;
} shared_state_t;

// Single global instance - in main.c externed everywhere else
extern shared_state_t g_state;

// ─── Inline Helpers ──────────────────────────────────────────────────────────
// Safe rc_cmd read (any task)
static inline rc_cmd_t ss_get_rc_cmd(void) {
    rc_cmd_t cmd;
    xSemaphoreTake(g_state.rc_cmd_mutex, portMAX_DELAY);
    cmd = g_state.rc_cmd;
    xSemaphoreGive(g_state.rc_cmd_mutex);
    return cmd;
}

// Safe rc_cmd write (Radio task only)
static inline void ss_set_rc_cmd(const rc_cmd_t *cmd) {
    xSemaphoreTake(g_state.rc_cmd_mutex, portMAX_DELAY);
    g_state.rc_cmd = *cmd;
    xSemaphoreGive(g_state.rc_cmd_mutex);
}

// Safe state_est read
static inline state_est_t ss_get_state_est(void) {
    state_est_t est;
    xSemaphoreTake(g_state.est_mutex, portMAX_DELAY);
    est = g_state.est;
    xSemaphoreGive(g_state.est_mutex);
    return est;
}

// Safe state_est write (Control task only)
static inline void ss_set_state_est(const state_est_t *est) {
    xSemaphoreTake(g_state.est_mutex, portMAX_DELAY);
    g_state.est = *est;
    xSemaphoreGive(g_state.est_mutex);
}

// Safe arm/failsafe read
static inline void ss_get_arm_fs(arm_state_t *arm, failsafe_mode_t *fs) {
    xSemaphoreTake(g_state.arm_fs_mutex, portMAX_DELAY);
    *arm = g_state.arm_state;
    *fs = g_state.failsafe_mode;
    xSemaphoreGive(g_state.arm_fs_mutex);
}

// Safe arm/failsafe write
static inline void ss_set_arm_fs(arm_state_t arm, failsafe_mode_t fs) {
    xSemaphoreTake(g_state.arm_fs_mutex, portMAX_DELAY);
    g_state.arm_state = arm;
    g_state.failsafe_mode = fs;
    xSemaphoreGive(g_state.arm_fs_mutex);
}

// Non-blocking log push (safe from any task, including ISR via FromISR)
static inline void ss_log_push(const log_record_t *rec) { xQueueSend(g_state.log_queue, rec, 0); }

static inline void shared_state_init(void) {
    // Mutexes
    g_state.rc_cmd_mutex = xSemaphoreCreateMutex();
    g_state.est_mutex = xSemaphoreCreateMutex();
    g_state.imu_sample_mutex = xSemaphoreCreateMutex();
    g_state.nav_mutex = xSemaphoreCreateMutex();
    g_state.control_surface_mutex = xSemaphoreCreateMutex();
    g_state.arm_fs_mutex = xSemaphoreCreateMutex();
    g_state.imu_data_ready = xSemaphoreCreateBinary();

    // Log
    g_state.log_queue = xQueueCreate(LOG_QUEUE_DEPTH, sizeof(log_record_t));

    // Sanity check
    configASSERT(g_state.rc_cmd_mutex);
    configASSERT(g_state.est_mutex);
    configASSERT(g_state.imu_sample_mutex);
    configASSERT(g_state.nav_mutex);
    configASSERT(g_state.control_surface_mutex);
    configASSERT(g_state.arm_fs_mutex);
    configASSERT(g_state.imu_data_ready);
    configASSERT(g_state.log_queue);

    // Initial state
    g_state.arm_state = ARM_DISARMED;
    g_state.failsafe_mode = FS_NORMAL;
    g_state.batt_mv = 0;
    g_state.last_pkt_tick = 0;
}

#endif // SHARED_STATE_H
