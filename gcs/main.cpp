#include <cstring>
#include <memory>

#include "raylib.h"

#include "whisker/whisker.hpp"

#include "app.hpp"
#include "link.hpp"
#include "render_raylib.hpp"
#include "ui/ui.hpp"

int main(int argc, char **argv) {
    using namespace Whisker;

    // Open the real link if --serial <port> is given; otherwise simulate.
    const char *serial_path = nullptr;
    for (int i = 1; i < argc; i++)
        if (std::strcmp(argv[i], "--serial") == 0 && i + 1 < argc)
            serial_path = argv[++i];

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

    while (!WindowShouldClose()) {
        set_theme(gcs::theme_for(state.theme));

        // Pump the link: read telemetry in, push the latest control out.
        double now = GetTime();
        link->poll(now, state.tel);
        state.link_state = link->state();
        state.pkt_rate = link->packet_rate();
        state.crc_fails = link->crc_fails();
        state.link_name = link->name();

        gcs::Control c;
        c.throttle = state.throttle;
        c.arm = state.armed;
        c.mode = (std::uint8_t)state.flight_mode;
        // roll/pitch/yaw come from the PS5 controller (issue #3); a steady-rate
        // sender replaces this per-frame send in issue #4.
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

    CloseWindow();
    return 0;
}
