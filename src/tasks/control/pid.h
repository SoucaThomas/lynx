#ifndef PID_H
#define PID_H

#include <stdbool.h>

typedef struct {
    float kp, ki, kd;
    float i_sum;     // integral accumulator
    float i_limit;   // |i_sum| clamp — anti-windup
    float out_limit; // |output| clamp
    float prev_meas; // last measurement, for the derivative
    bool have_prev;
} pid_t;

void pid_init(pid_t *p, float kp, float ki, float kd, float i_limit, float out_limit);

void pid_reset(pid_t *p);

float pid_update(pid_t *p, float setpoint, float measurement, float dt);

#endif // PID_H
