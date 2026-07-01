#include <cstring>
#include <memory>

#include "raylib.h"

#include "whisker/whisker.hpp"

#include "app.hpp"
#include "config/config.hpp"
#include "controller.hpp"
#include "link.hpp"
#include "render_raylib.hpp"
#include "ui/ui.hpp"

int main(int argc, char **argv) {
    using namespace Whisker;

    gcs::Config file_cfg = gcs::default_config();
    gcs::load_config(file_cfg);

    const char *serial_path = nullptr;
    for (int i = 1; i < argc; i++)
        if (std::strcmp(argv[i], "--serial") == 0 && i + 1 < argc)
            serial_path = argv[++i];
    if (!serial_path && !file_cfg.general.serial_port.empty())
        serial_path = file_cfg.general.serial_port.c_str();

    std::unique_ptr<gcs::Link> link;
    if (serial_path) {
        auto sl = std::make_unique<gcs::SerialLink>(serial_path);
        if (sl->ok())
            link = std::move(sl);
        else
            TraceLog(LOG_WARNING, "serial open failed (%s) — using simulator", serial_path);
    }
    if (!link)
        link = std::make_unique<gcs::SimLink>();

    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT);
    InitWindow(1200, 780, "Lynx Ground Station");
    SetTargetFPS(120);

    RaylibRender render;

    gcs::AppState state;
    state.themes = gcs::load_themes();
    state.serial_port = file_cfg.general.serial_port;
    state.telem_rate = file_cfg.general.telemetry_rate;

    // Point the port dropdown at the saved port if it's currently present.
    {
        auto ports = gcs::list_serial_ports();
        for (int i = 0; i < (int)ports.size(); i++)
            if (ports[i] == state.serial_port)
                state.port_sel = i;
    }

    for (int i = 0; i < (int)state.themes.size(); i++)
        if (state.themes[i].name == file_cfg.general.theme)
            state.theme = i;
    gcs::ControllerConfig cfg = file_cfg.controller;
    gcs::Gamepad pad;
    double last_now = -1;
    bool prev_pad = false;

    while (!WindowShouldClose()) {
        if (!state.themes.empty())
            set_theme(state.themes[state.theme].theme);

        double now = GetTime();
        float dt = last_now < 0 ? 0.0f : (float)(now - last_now);
        last_now = now;

        // Read the controller
        pad.read(cfg, dt);
        state.pad_present = pad.present;
        state.ctl_roll = pad.roll;
        state.ctl_pitch = pad.pitch;
        state.ctl_yaw = pad.yaw;
        if (prev_pad && !pad.present)
            state.armed = false; // controller unplugged mid-flight → disarm
        prev_pad = pad.present;
        if (pad.present) {
            state.throttle = pad.throttle; // drives the UI slider too
            if (pad.mode_cycle)
                state.flight_mode = (state.flight_mode + 1) % 3;
            if (pad.arm)
                state.armed = !state.armed; // TODO(#5): route via on-screen confirm
            if (pad.kill) {
                state.killed = true; // latched
                state.armed = false;
            }
        }

        // Pump the link: read telemetry in, push the latest control out.
        link->poll(now, state.tel);
        state.link_state = link->state();
        state.pkt_rate = link->packet_rate();
        state.crc_fails = link->crc_fails();
        state.link_name = link->name();

        gcs::Control c;
        c.roll = state.ctl_roll;
        c.pitch = state.ctl_pitch;
        c.yaw = state.ctl_yaw;
        c.throttle = state.throttle;
        c.arm = state.armed;
        c.kill = state.killed;
        c.mode = (std::uint8_t)state.flight_mode;
        // A steady-rate sender replaces this per-frame send in issue #4.
        link->send(c);

        g_mouse = Vec2{GetMousePosition().x, GetMousePosition().y};
        g_mouse_down = IsMouseButtonDown(MOUSE_BUTTON_LEFT);
        g_time = (float)GetTime();
        for (int cp = GetCharPressed(); cp != 0; cp = GetCharPressed())
            input_char(cp);
        if (IsKeyPressed(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE))
            input_backspace();
        if (IsKeyPressed(KEY_LEFT) || IsKeyPressedRepeat(KEY_LEFT))
            input_left();
        if (IsKeyPressed(KEY_RIGHT) || IsKeyPressedRepeat(KEY_RIGHT))
            input_right();
        if (IsKeyPressed(KEY_DELETE) || IsKeyPressedRepeat(KEY_DELETE))
            input_delete();
        if (IsKeyPressed(KEY_ESCAPE))
            blur();

        Frame f;
        g_frame = &f;
        g_current = nullptr;

        Node *root = Box({.axis = Axis::Column,
                          .padding = Edges{16, 16, 16, 16},
                          .grow = 1,
                          .color = theme().bg},
                         [&] { gcs::render_ui(state); });

        Rect screen{0, 0, (float)GetScreenWidth(), (float)GetScreenHeight()};
        root->measure_auto();
        root->layout(screen);
        layout_overlays();
        update_hover(root, g_mouse);
        update_drag(root, g_mouse, g_mouse_down);

        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            Vec2 m{GetMousePosition().x, GetMousePosition().y};
            g_focus_consumed = false;
            if (!dispatch_overlays(m))
                root->dispatch_click(m);
            if (!g_focus_consumed)
                blur();
        }

        BeginDrawing();
        ClearBackground(::Color{theme().bg.r, theme().bg.g, theme().bg.b, 255});
        root->paint(render);
        paint_overlays(render, screen);
        EndDrawing();

        input_clear();
    }

    if (!state.themes.empty())
        file_cfg.general.theme = state.themes[state.theme].name;
    file_cfg.general.serial_port = state.serial_port;
    file_cfg.general.telemetry_rate = state.telem_rate;
    file_cfg.controller = cfg;
    gcs::save_config(file_cfg);

    CloseWindow();
    return 0;
}
