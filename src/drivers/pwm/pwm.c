#include "pwm.h"

#include <libopencm3/stm32/gpio.h>
#include <libopencm3/stm32/rcc.h>
#include <libopencm3/stm32/timer.h>

#define PWM_PRESCALER (96u - 1u)
#define PWM_PERIOD    (20000u - 1u)

static const struct {
    uint32_t timer;
    enum tim_oc_id oc;
} ch_map[PWM_CHANNEL_COUNT] = {
    [PWM_THROTTLE] = {TIM2, TIM_OC1},  [PWM_AILERON_L] = {TIM2, TIM_OC2},
    [PWM_AILERON_R] = {TIM2, TIM_OC3}, [PWM_ELEVATOR] = {TIM2, TIM_OC4},
    [PWM_RUDDER] = {TIM3, TIM_OC1},
};

static void timer_base_setup(uint32_t timer) {
    timer_set_mode(timer, TIM_CR1_CKD_CK_INT, TIM_CR1_CMS_EDGE, TIM_CR1_DIR_UP);
    timer_set_prescaler(timer, PWM_PRESCALER);
    timer_set_period(timer, PWM_PERIOD);
    timer_enable_preload(timer); // buffer ARR
}

static void channel_setup(uint32_t timer, enum tim_oc_id oc) {
    timer_set_oc_mode(timer, oc, TIM_OCM_PWM1);
    timer_enable_oc_preload(timer, oc); // glitch-free CCR updates at the frame edge
    timer_set_oc_value(timer, oc, PWM_NEUTRAL_US);
    timer_enable_oc_output(timer, oc);
}

void pwm_init(void) {
    rcc_periph_clock_enable(RCC_GPIOA);
    rcc_periph_clock_enable(RCC_TIM2);
    rcc_periph_clock_enable(RCC_TIM3);

    // PA0–PA3 → TIM2 (AF1); PA6 → TIM3 (AF2).
    gpio_mode_setup(GPIOA, GPIO_MODE_AF, GPIO_PUPD_NONE, GPIO0 | GPIO1 | GPIO2 | GPIO3 | GPIO6);
    gpio_set_af(GPIOA, GPIO_AF1, GPIO0 | GPIO1 | GPIO2 | GPIO3);
    gpio_set_af(GPIOA, GPIO_AF2, GPIO6);

    timer_base_setup(TIM2);
    timer_base_setup(TIM3);

    for (int i = 0; i < PWM_CHANNEL_COUNT; i++) {
        channel_setup(ch_map[i].timer, ch_map[i].oc);
    }

    // Force an update event so the preloaded PSC/ARR/CCR load now. Without this
    // the reset ARR (0xFFFFFFFF on TIM2) keeps the new 50 Hz period from taking
    // effect for ~44 s, and no PWM comes out.
    timer_generate_event(TIM2, TIM_EGR_UG);
    timer_generate_event(TIM3, TIM_EGR_UG);

    timer_enable_counter(TIM2);
    timer_enable_counter(TIM3);

    // Safe startup: throttle at minimum, surfaces centered.
    pwm_set_us(PWM_THROTTLE, PWM_MIN_US);
    pwm_set_us(PWM_AILERON_L, PWM_NEUTRAL_US);
    pwm_set_us(PWM_AILERON_R, PWM_NEUTRAL_US);
    pwm_set_us(PWM_ELEVATOR, PWM_NEUTRAL_US);
    pwm_set_us(PWM_RUDDER, PWM_NEUTRAL_US);
}

void pwm_set_us(pwm_channel_t ch, uint16_t us) {
    if (ch >= PWM_CHANNEL_COUNT) {
        return;
    }
    if (us < PWM_MIN_US) {
        us = PWM_MIN_US;
    } else if (us > PWM_MAX_US) {
        us = PWM_MAX_US;
    }
    timer_set_oc_value(ch_map[ch].timer, ch_map[ch].oc, us);
}
