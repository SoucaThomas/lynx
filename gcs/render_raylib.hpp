#pragma once

#include <string>
#include <string_view>
#include <vector>

#include "raylib.h"

#include "whisker/whisker.hpp"

struct RaylibRender : Whisker::Render {
    Font sans;

    RaylibRender() {
        std::vector<int> cps;
        for (int c = 32; c <= 126; c++)
            cps.push_back(c);
        // – — … · ▾ ✓ ✕ × › ‹ − ● ○ ° ▴ ▾ →
        for (int e : {0x2013, 0x2014, 0x2026, 0x00b7, 0x25be, 0x2713, 0x2715, 0x00d7, 0x203a,
                      0x2039, 0x2212, 0x25cf, 0x25cb, 0x00b0, 0x25b4, 0x2192})
            cps.push_back(e);
        sans = LoadFontEx("/System/Library/Fonts/SFNS.ttf", 80, cps.data(), (int)cps.size());
        SetTextureFilter(sans.texture, TEXTURE_FILTER_BILINEAR);
    }

    static float roundness(Whisker::Rect r, float radius) {
        float rmin = (r.w < r.h) ? r.w : r.h;
        if (radius <= 0 || rmin <= 0)
            return 0.0f;
        float v = (2.0f * radius) / rmin;
        return v > 1.0f ? 1.0f : v;
    }

    void draw_rect(Whisker::Rect r, Whisker::Color c, float radius) override {
        ::Color rc{c.r, c.g, c.b, c.a};
        if (radius <= 0.5f) {
            DrawRectangle((int)r.x, (int)r.y, (int)r.w, (int)r.h, rc);
            return;
        }
        DrawRectangleRounded(::Rectangle{r.x, r.y, r.w, r.h}, roundness(r, radius), 16, rc);
    }
    void draw_gradient(Whisker::Rect r, Whisker::Color a, Whisker::Color b,
                       bool vertical) override {
        ::Color ca{a.r, a.g, a.b, a.a}, cb{b.r, b.g, b.b, b.a};
        if (vertical)
            DrawRectangleGradientV((int)r.x, (int)r.y, (int)r.w, (int)r.h, ca, cb);
        else
            DrawRectangleGradientH((int)r.x, (int)r.y, (int)r.w, (int)r.h, ca, cb);
    }
    void draw_border(Whisker::Rect r, Whisker::Color c, float radius, float width) override {
        DrawRectangleRoundedLinesEx(::Rectangle{r.x, r.y, r.w, r.h}, roundness(r, radius), 16,
                                    width, ::Color{c.r, c.g, c.b, c.a});
    }
    void draw_text(Whisker::Rect r, std::string_view text, const Whisker::TextStyle &s) override {
        std::string str(text);
        float spacing = s.tracking;
        float x = r.x;
        if (s.center) {
            Vector2 m = MeasureTextEx(sans, str.c_str(), s.size, spacing);
            x = r.x + (r.w - m.x) / 2.0f;
        }
        float y = r.y + (r.h - s.size) / 2.0f;
        DrawTextEx(sans, str.c_str(), Vector2{x, y}, s.size, spacing,
                   ::Color{s.color.r, s.color.g, s.color.b, s.color.a});
    }
    Whisker::Size measure_text(std::string_view text, const Whisker::TextStyle &s) override {
        Vector2 m = MeasureTextEx(sans, std::string(text).c_str(), s.size, s.tracking);
        return {m.x, m.y};
    }
    void push_clip(Whisker::Rect r) override {
        BeginScissorMode((int)r.x, (int)r.y, (int)r.w, (int)r.h);
    }
    void pop_clip() override { EndScissorMode(); }
};
