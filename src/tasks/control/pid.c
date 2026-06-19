#include "pid.h"

static float clampf(float v, float lim) {
    if (v > lim) {
        return lim;
    }
    if (v < -lim) {
        return -lim;
    }
    return v;
}

void pid_init(pid_t *p, float kp, float ki, float kd, float i_limit, float out_limit) {
    p->kp = kp;
    p->ki = ki;
    p->kd = kd;
    p->i_limit = i_limit;
    p->out_limit = out_limit;
    p->i_sum = 0.0f;
    p->prev_meas = 0.0f;
    p->have_prev = false;
}

void pid_reset(pid_t *p) {
    p->i_sum = 0.0f;
    p->have_prev = false;
}

float pid_update(pid_t *p, float setpoint, float measurement, float dt) {
    float error = setpoint - measurement;

    // Integral with anti-windup clamp.
    p->i_sum = clampf(p->i_sum + error * dt, p->i_limit);

    // Derivative on the measurement (negated)
    float deriv = 0.0f;
    if (p->have_prev && dt > 0.0f) {
        deriv = -(measurement - p->prev_meas) / dt;
    }
    p->prev_meas = measurement;
    p->have_prev = true;

    float out = p->kp * error + p->ki * p->i_sum + p->kd * deriv;
    return clampf(out, p->out_limit);
}
