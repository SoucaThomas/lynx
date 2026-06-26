#pragma once

#include "whisker/whisker.hpp"

#include "app.hpp"

namespace gcs {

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
    Box({.axis = Axis::Column, .gap = 16, .grow = 1}, [&] {
        Title("Flight");

        // Telemetry readouts — placeholders until the radio link is wired up.
        Box({.axis = Axis::Row, .gap = 14, .basis = 92, .grow = 0}, [&] {
            Stat("ROLL", "—");
            Stat("PITCH", "—");
            Stat("HEADING", "—");
            Stat("BATTERY", "—");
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

        Alert("No link", "Telemetry appears here once the radio is connected.", theme().warning);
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
                Dropdown(s.theme_menu_open, s.theme, kThemeNames, kThemeCount);
            });
        });

        Section("LINK", [&] {
            FieldLabel("Serial port");
            TextInput(s.serial_port, "/dev/tty.usbserial-…");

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
