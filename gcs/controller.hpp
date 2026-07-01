#pragma once

#include "raylib.h"

namespace gcs {

enum class Action { Arm, Kill, ModeCycle, ActionCount };

enum class FlightAxis { Roll, Pitch, Yaw, Throttle, AxisCount };

struct AxisMap {
    int source = 0;
    bool invert = false;
};

struct ControllerConfig {
    int button_for[(int)Action::ActionCount]{};

    AxisMap axis_for[(int)FlightAxis::AxisCount]{};

    float deadzone = 0.08f;     // 0..0.3
    float expo = 0.0f;          // 0..1, extra sensitivity near center
    float throttle_rate = 0.5f; // integrated throttle: full travel per second
};

inline ControllerConfig default_ps5() {
    ControllerConfig c;
    c.axis_for[(int)FlightAxis::Roll] = {GAMEPAD_AXIS_RIGHT_X, false};
    c.axis_for[(int)FlightAxis::Pitch] = {GAMEPAD_AXIS_RIGHT_Y, true}; // up = nose up
    c.axis_for[(int)FlightAxis::Yaw] = {GAMEPAD_AXIS_LEFT_X, false};
    c.axis_for[(int)FlightAxis::Throttle] = {GAMEPAD_AXIS_LEFT_Y, true};   // up = more
    c.button_for[(int)Action::Arm] = GAMEPAD_BUTTON_MIDDLE_RIGHT;          // Options
    c.button_for[(int)Action::Kill] = GAMEPAD_BUTTON_RIGHT_FACE_UP;        // Triangle
    c.button_for[(int)Action::ModeCycle] = GAMEPAD_BUTTON_RIGHT_FACE_LEFT; // Square
    return c;
}

inline float shape_axis(float x, float dz, float expo) {
    float a = x < 0 ? -x : x;
    if (a <= dz)
        return 0.0f;
    float s = x < 0 ? -1.0f : 1.0f;
    float t = (a - dz) / (1.0f - dz);
    return s * ((1.0f - expo) * t + expo * t * t * t);
}

inline float clamp01(float v) { return v < 0 ? 0 : (v > 1 ? 1 : v); }

struct Gamepad {
    float roll = 0, pitch = 0, yaw = 0, throttle = 0;
    bool arm = false, kill = false, mode_cycle = false;
    bool present = false;

    void read(const ControllerConfig &cfg, float dt) {
        present = IsGamepadAvailable(0);
        if (!present) {
            roll = pitch = yaw = 0;
            arm = kill = mode_cycle = false;
            return;
        }

        auto axis = [&](FlightAxis a) {
            const AxisMap &m = cfg.axis_for[(int)a];
            float v = GetGamepadAxisMovement(0, m.source);
            return m.invert ? -v : v;
        };

        roll = shape_axis(axis(FlightAxis::Roll), cfg.deadzone, cfg.expo);
        pitch = shape_axis(axis(FlightAxis::Pitch), cfg.deadzone, cfg.expo);
        yaw = shape_axis(axis(FlightAxis::Yaw), cfg.deadzone, cfg.expo);

        float t = shape_axis(axis(FlightAxis::Throttle), cfg.deadzone, 0.0f);
        throttle = clamp01(throttle + t * cfg.throttle_rate * dt);

        arm = IsGamepadButtonPressed(0, cfg.button_for[(int)Action::Arm]);
        kill = IsGamepadButtonPressed(0, cfg.button_for[(int)Action::Kill]);
        mode_cycle = IsGamepadButtonPressed(0, cfg.button_for[(int)Action::ModeCycle]);
    }
};

} // namespace gcs
