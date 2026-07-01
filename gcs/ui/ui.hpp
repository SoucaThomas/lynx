#pragma once

#include <algorithm>
#include <cstdarg>
#include <cstdio>
#include <string>
#include <vector>

#include "whisker/whisker.hpp"

#include "app.hpp"

namespace gcs {

// printf into a std::string, for short readout labels.
inline std::string fmt(const char *f, ...) {
    char buf[96];
    va_list ap;
    va_start(ap, f);
    std::vsnprintf(buf, sizeof(buf), f, ap);
    va_end(ap);
    return std::string(buf);
}

inline void Title(const char *text) {
    using namespace Whisker;
    Box({.basis = 32, .grow = 0}, [&] { Text(text, {.size = 24, .color = theme().text}); });
}

// A small label above a widget, used to caption the controls below.
inline void FieldLabel(const char *text) {
    using namespace Whisker;
    Box({.basis = 16, .grow = 0}, [&] { Text(text, {.size = 13, .color = theme().text_muted}); });
}

inline void FlightScreen(AppState &s) {
    using namespace Whisker;
    bool live = s.link_state == LinkState::Connected;
    std::string roll = live ? fmt("%.1f°", s.tel.roll_deg) : "—";
    std::string pitch = live ? fmt("%.1f°", s.tel.pitch_deg) : "—";
    std::string head = live ? fmt("%.0f°", s.tel.yaw_deg) : "—";
    std::string batt = live ? fmt("%.2f V", s.tel.batt_v) : "—";

    Box({.axis = Axis::Column, .gap = 16, .grow = 1}, [&] {
        Title("Flight");

        // Live telemetry from the FC (placeholder dashes until the link is up).
        Box({.axis = Axis::Row, .gap = 14, .basis = 92, .grow = 0}, [&] {
            Stat("ROLL", roll.c_str());
            Stat("PITCH", pitch.c_str());
            Stat("HEADING", head.c_str());
            Stat("BATTERY", batt.c_str());
        });

        // Control inputs the GUI owns and will push to the vehicle.
        Section("CONTROL", [&] {
            FieldLabel("Throttle");
            Slider(s.throttle, 0.0f, 1.0f);

            Box({.axis = Axis::Row, .basis = 30, .grow = 0}, [&] {
                Box({.justify = Justify::Center, .grow = 1}, [&] {
                    Box({.basis = 16, .grow = 0},
                        [&] { Text("Armed", {.size = 14, .color = theme().text}); });
                });
                Switch(s.armed);
            });

            const char *modes[] = {"MANUAL", "STABILIZE", "AUTO"};
            TabBar(s.flight_mode, modes, 3);
        });

        Section("CONTROLLER", [&] {
            FieldLabel(s.pad_present ? "Gamepad connected" : "No gamepad — UI/keyboard fallback");
            auto stick = [&](const char *name, float v01) {
                Box({.axis = Axis::Row, .gap = 12, .basis = 22, .grow = 0}, [&] {
                    Box({.justify = Justify::Center, .basis = 74, .grow = 0}, [&] {
                        Box({.basis = 14, .grow = 0},
                            [&] { Text(name, {.size = 12, .color = theme().text_muted}); });
                    });
                    Box({.justify = Justify::Center, .grow = 1}, [&] { Progress(v01); });
                });
            };
            stick("ROLL", (s.ctl_roll + 1.0f) / 2.0f);
            stick("PITCH", (s.ctl_pitch + 1.0f) / 2.0f);
            stick("YAW", (s.ctl_yaw + 1.0f) / 2.0f);
            stick("THROTTLE", s.throttle);
        });

        // Link status reflects the live connection state.
        std::string status =
            fmt("%s · %.0f Hz · seq %u", s.link_name, s.pkt_rate, (unsigned)s.tel.seq);
        switch (s.link_state) {
        case LinkState::Connected:
            Alert("Link up", status.c_str(), theme().success);
            break;
        case LinkState::Stale:
            Alert("Link stale", "No telemetry for >0.5 s — check the radio.", theme().danger);
            break;
        case LinkState::Connecting:
            Alert("Connecting", "Port open, waiting for telemetry…", theme().warning);
            break;
        case LinkState::Disconnected:
            Alert("No link", "Running on the simulator (no serial port).", theme().warning);
            break;
        }
    });
}

inline void SettingsScreen(AppState &s) {
    using namespace Whisker;
    Box({.axis = Axis::Column, .gap = 16, .grow = 1}, [&] {
        Title("Settings");

        Section("APPEARANCE", [&] {
            Box({.axis = Axis::Row, .gap = 16, .basis = 36, .grow = 0}, [&] {
                Box({.justify = Justify::Center, .basis = 140, .grow = 0}, [&] {
                    Box({.basis = 16, .grow = 0},
                        [&] { Text("Theme", {.size = 14, .color = theme().text}); });
                });
                std::vector<const char *> names;
                for (const LoadedTheme &t : s.themes)
                    names.push_back(t.name.c_str());
                Dropdown(s.theme_menu_open, s.theme, names.data(), (int)names.size());
            });
        });

        Section("LINK", [&] {
            FieldLabel("Serial port");
            std::vector<std::string> ports = list_serial_ports();
            // Keep the saved port visible even if it's unplugged right now.
            if (!s.serial_port.empty() &&
                std::find(ports.begin(), ports.end(), s.serial_port) == ports.end())
                ports.insert(ports.begin(), s.serial_port);
            if (ports.empty()) {
                FieldLabel("(no serial ports detected)");
            } else {
                if (s.port_sel >= (int)ports.size())
                    s.port_sel = 0;
                std::vector<const char *> names;
                for (const std::string &p : ports)
                    names.push_back(p.c_str());
                Dropdown(s.port_menu_open, s.port_sel, names.data(), (int)names.size());
                s.serial_port = ports[s.port_sel];
            }

            Box({.basis = 6, .grow = 0}, [&] {}); // spacer
            FieldLabel("Telemetry rate");
            Box({.axis = Axis::Row, .gap = 24, .basis = 28, .grow = 0}, [&] {
                Radio(s.telem_rate, 0, "25 Hz");
                Radio(s.telem_rate, 1, "50 Hz");
                Radio(s.telem_rate, 2, "100 Hz");
            });
        });

        Section("CONTROLLER", [&] {
            FieldLabel("Stick deadzone");
            Slider(s.deadzone, 0.0f, 0.3f);
            Checkbox(s.invert_pitch, "Invert pitch axis");
        });
    });
}

struct NavItem {
    const char *label;
    Page page;
};

inline constexpr NavItem kNav[] = {
    {"Flight", Page::Flight},
    {"Settings", Page::Settings},
};

inline void Sidebar(AppState &s) {
    using namespace Whisker;
    Box({.axis = Axis::Column,
         .gap = 8,
         .padding = Edges{18, 18, 18, 18},
         .basis = 200,
         .grow = 0,
         .color = theme().surface,
         .radius = theme().radius,
         .border = theme().border,
         .border_width = 1},
        [&] {
            Box({.basis = 26, .grow = 0}, [&] {
                Text("LYNX", {.size = 20,
                              .color = theme().text,
                              .weight = FontWeight::Bold,
                              .tracking = 2.0f});
            });
            Box({.basis = 12, .grow = 0}, [&] {}); // spacer

            for (const NavItem &n : kNav) {
                bool on = s.page == n.page;
                Box({.axis = Axis::Row,
                     .padding = Edges{12, 0, 12, 0},
                     .basis = 38,
                     .grow = 0,
                     .color = on ? theme().surface_alt : Whisker::Color{0, 0, 0, 0},
                     .radius = 8,
                     .hover_color = theme().surface_alt,
                     .on_click = [&s, p = n.page] { s.page = p; }},
                    [&] {
                        Box({.justify = Justify::Center, .grow = 1}, [&] {
                            Box({.basis = 16, .grow = 0}, [&] {
                                Text(n.label,
                                     {.size = 14, .color = on ? theme().text : theme().text_muted});
                            });
                        });
                    });
            }
        });
}

inline void render_ui(AppState &s) {
    using namespace Whisker;
    Box({.axis = Axis::Row, .gap = 16, .grow = 1}, [&] {
        Sidebar(s);
        Box({.axis = Axis::Column, .grow = 1}, [&] {
            switch (s.page) {
            case Page::Flight:
                FlightScreen(s);
                break;
            case Page::Settings:
                SettingsScreen(s);
                break;
            }
        });
    });
}

} // namespace gcs
