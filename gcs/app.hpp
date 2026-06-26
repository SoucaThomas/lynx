#pragma once

#include "whisker/whisker.hpp"

namespace gcs {

enum class Page { Flight, Settings };

struct AppState {
    Page page = Page::Flight;
};

inline const Whisker::Theme &theme_default() {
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

} // namespace gcs
