#ifndef MIXER_H
#define MIXER_H

#include "shared_state.h"

// Map normalized control surfaces (aileron/elevator/rudder -1..1, throttle
// 0..1) to the five PWM channels and write them out. Applies per-servo reversal
// flags, throw limits, and the aileron differential (right = -aileron).
void mixer_write(const control_surface_t *s);

#endif // MIXER_H
