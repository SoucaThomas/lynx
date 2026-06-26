#include "raylib.h"

#include "whisker/whisker.hpp"

#include "app.hpp"
#include "render_raylib.hpp"
#include "ui/ui.hpp"

int main() {
    using namespace Whisker;

    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT);
    InitWindow(1200, 780, "Lynx Ground Station");
    SetTargetFPS(120);

    RaylibRender render;

    gcs::AppState state;

    while (!WindowShouldClose()) {
        set_theme(gcs::theme_for(state.theme));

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
