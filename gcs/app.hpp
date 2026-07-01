#pragma once

#include <string>
#include <vector>

#include "whisker/whisker.hpp"

#include "link.hpp"
#include "themes/themes.hpp"

namespace gcs {

enum class Page { Flight, Settings };

struct AppState {
    Page page = Page::Flight;

    // Live link + telemetry (main.cpp polls the Link each frame into here).
    Telemetry tel;
    LinkState link_state = LinkState::Disconnected;
    float pkt_rate = 0;     // Hz
    unsigned crc_fails = 0; // bad-CRC frames seen on the link
    const char *link_name = "—";

    // Appearance - themes loaded from ~/.config/lynx/themes; `theme` indexes it.
    std::vector<LoadedTheme> themes;
    int theme = 0;
    bool theme_menu_open = false;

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
    int port_sel = 0; // dropdown index into list_serial_ports()
    bool port_menu_open = false;
    int telem_rate = 1;     // 0 = 25 Hz, 1 = 50 Hz, 2 = 100 Hz
    float deadzone = 0.08f; // stick deadzone, 0..0.3
    bool invert_pitch = false;
};

} // namespace gcs
