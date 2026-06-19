#include "mahony.h"

#include <math.h>

// Filter gains (Madgwick's Mahony reference defaults). Kp drives the
// accelerometer→attitude correction; Ki integrates out steady gyro bias.
// twoKi is 0 during bring-up to avoid integral windup — raise it once roll/pitch
// track cleanly and the gyro bias is worth removing.
#define TWO_KP (2.0f * 0.5f)
#define TWO_KI (2.0f * 0.0f)

void mahony_init(mahony_t *m) {
    m->q0 = 1.0f;
    m->q1 = 0.0f;
    m->q2 = 0.0f;
    m->q3 = 0.0f;
    m->ifb_x = 0.0f;
    m->ifb_y = 0.0f;
    m->ifb_z = 0.0f;
}

void mahony_update(mahony_t *m, float gx, float gy, float gz, float ax, float ay, float az,
                   float dt) {
    float q0 = m->q0, q1 = m->q1, q2 = m->q2, q3 = m->q3;

    // Only apply the accel correction for a real measurement (avoids 0/0).
    if (!(ax == 0.0f && ay == 0.0f && az == 0.0f)) {
        float recip = 1.0f / sqrtf(ax * ax + ay * ay + az * az);
        ax *= recip;
        ay *= recip;
        az *= recip;

        // Estimated gravity direction (halved) from the current quaternion.
        float halfvx = q1 * q3 - q0 * q2;
        float halfvy = q0 * q1 + q2 * q3;
        float halfvz = q0 * q0 - 0.5f + q3 * q3;

        // Error = measured gravity × estimated gravity (cross product).
        float halfex = ay * halfvz - az * halfvy;
        float halfey = az * halfvx - ax * halfvz;
        float halfez = ax * halfvy - ay * halfvx;

        if (TWO_KI > 0.0f) {
            m->ifb_x += TWO_KI * halfex * dt;
            m->ifb_y += TWO_KI * halfey * dt;
            m->ifb_z += TWO_KI * halfez * dt;
            gx += m->ifb_x;
            gy += m->ifb_y;
            gz += m->ifb_z;
        }

        gx += TWO_KP * halfex;
        gy += TWO_KP * halfey;
        gz += TWO_KP * halfez;
    }

    // Integrate the quaternion: q += 0.5 * q ⊗ omega * dt.
    gx *= 0.5f * dt;
    gy *= 0.5f * dt;
    gz *= 0.5f * dt;
    float qa = q0, qb = q1, qc = q2;
    q0 += -qb * gx - qc * gy - q3 * gz;
    q1 += qa * gx + qc * gz - q3 * gy;
    q2 += qa * gy - qb * gz + q3 * gx;
    q3 += qa * gz + qb * gy - qc * gx;

    // Renormalise the quaternion.
    float recip = 1.0f / sqrtf(q0 * q0 + q1 * q1 + q2 * q2 + q3 * q3);
    m->q0 = q0 * recip;
    m->q1 = q1 * recip;
    m->q2 = q2 * recip;
    m->q3 = q3 * recip;
}

void mahony_to_euler(const mahony_t *m, float *roll, float *pitch, float *yaw) {
    float q0 = m->q0, q1 = m->q1, q2 = m->q2, q3 = m->q3;

    *roll = atan2f(2.0f * (q0 * q1 + q2 * q3), 1.0f - 2.0f * (q1 * q1 + q2 * q2));

    // Clamp before asinf — float error can push the argument just past ±1.
    float sp = 2.0f * (q0 * q2 - q3 * q1);
    if (sp > 1.0f) {
        sp = 1.0f;
    } else if (sp < -1.0f) {
        sp = -1.0f;
    }
    *pitch = asinf(sp);

    *yaw = atan2f(2.0f * (q0 * q3 + q1 * q2), 1.0f - 2.0f * (q2 * q2 + q3 * q3));
}
