#pragma once

#include <string>

#include "whisker/whisker.hpp"

#include "link.hpp"

namespace gcs {

enum class Page { Flight, Settings };

struct AppState {
    Page page = Page::Flight;

    // Live link + telemetry (main.cpp polls the Link each frame into here).
    Telemetry tel;
    LinkState link_state = LinkState::Disconnected;
    float pkt_rate = 0;       // Hz
    unsigned crc_fails = 0;   // bad-CRC frames seen on the link
    const char *link_name = "—";

    // Appearance
    int theme = 0;                // index into kThemeNames / theme_for()
    bool theme_menu_open = false; // theme dropdown open/closed state

    // Flight controls — GUI-owned, will feed the radio link once it's wired.
    float throttle = 0.0f; // 0..1
    bool armed = false;
    bool killed = false; // kill latched (controller Triangle or link failsafe)
    int flight_mode = 0; // 0 MANUAL, 1 STABILIZE, 2 AUTO

    // Controller outputs (main.cpp owns the Gamepad; these mirror it for the UI).
    float ctl_roll = 0, ctl_pitch = 0, ctl_yaw = 0; // -1..1
    bool pad_present = false;

    // Settings
    std::string serial_port = "/dev/tty.usbserial";
    int telem_rate = 1;     // 0 = 25 Hz, 1 = 50 Hz, 2 = 100 Hz
    float deadzone = 0.08f; // stick deadzone, 0..0.3
    bool invert_pitch = false;
};

// A dark "cockpit" palette.
inline const Whisker::Theme &theme_dark() {
    using namespace Whisker;
    static Theme t = [] {
        Theme th;
        th.bg = {13, 17, 23};      // near-black slate
        th.surface = {22, 27, 34}; // panels
        th.surface_alt = {33, 39, 48};
        th.text = {230, 237, 243};
        th.text_muted = {125, 133, 144};
        th.accent = {56, 139, 253}; // blue
        th.success = {63, 185, 80}; // green
        th.warning = {210, 153, 34};
        th.danger = {248, 81, 73}; // red
        th.border = {44, 52, 62};
        th.rule = {44, 52, 62};
        th.radius = 10;
        return th;
    }();
    return t;
}

inline const Whisker::Theme &theme_light() {
    using namespace Whisker;
    static Theme t = [] { return Theme{}; }();
    return t;
}

inline constexpr const char *kThemeNames[] = {"Dark", "Light"};
inline constexpr int kThemeCount = 2;

inline const Whisker::Theme &theme_for(int index) {
    switch (index) {
    case 1:
        return theme_light();
    default:
        return theme_dark();
    }
}

} // namespace gcs
