#include "mixer.h"

#include "drivers/pwm/pwm.h"

// Per-servo direction: +1 normal, -1 reversed. Flip during bench setup so each
// surface deflects the correct way for its horn/linkage install
#define REV_AILERON_L (+1.0f)
#define REV_AILERON_R (+1.0f)
#define REV_ELEVATOR  (+1.0f)
#define REV_RUDDER    (+1.0f)

// Fractional throw limit per surface (1.0 = full ±500 µs). Scale down to keep
// servos off their mechanical stops or to reduce control authority.
#define THROW_AILERON  (1.0f)
#define THROW_ELEVATOR (1.0f)
#define THROW_RUDDER   (1.0f)

static float clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }

// Bipolar surface command (-1..1) → 1000..2000 µs around neutral.
static uint16_t surface_us(float v, float rev, float throw_limit) {
    v = clampf(v * rev * throw_limit, -1.0f, 1.0f);
    return (uint16_t)(PWM_NEUTRAL_US + v * 500.0f);
}

void mixer_write(const control_surface_t *s) {
    // Throttle 0..1 → 1000..2000 µs (unipolar, no reversal).
    float thr = clampf(s->throttle, 0.0f, 1.0f);
    pwm_set_us(PWM_THROTTLE, (uint16_t)(PWM_MIN_US + thr * 1000.0f));

    // Aileron differential: the right servo is mechanically inverted.
    pwm_set_us(PWM_AILERON_L, surface_us(s->aileron, REV_AILERON_L, THROW_AILERON));
    pwm_set_us(PWM_AILERON_R, surface_us(-s->aileron, REV_AILERON_R, THROW_AILERON));
    pwm_set_us(PWM_ELEVATOR, surface_us(s->elevator, REV_ELEVATOR, THROW_ELEVATOR));
    pwm_set_us(PWM_RUDDER, surface_us(s->rudder, REV_RUDDER, THROW_RUDDER));
}
