#ifndef PWM_H
#define PWM_H

#include <stdint.h>

typedef enum {
    PWM_THROTTLE = 0, // TIM2_CH1  PA0  (ESC)
    PWM_AILERON_L,    // TIM2_CH2  PA1
    PWM_AILERON_R,    // TIM2_CH3  PA2
    PWM_ELEVATOR,     // TIM2_CH4  PA3
    PWM_RUDDER,       // TIM3_CH1  PA6
    PWM_CHANNEL_COUNT
} pwm_channel_t;

#define PWM_MIN_US     1000u
#define PWM_NEUTRAL_US 1500u
#define PWM_MAX_US     2000u

void pwm_init(void);

void pwm_set_us(pwm_channel_t ch, uint16_t us);

#endif // PWM_H
