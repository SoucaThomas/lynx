#include "themes/themes.hpp"

#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <fstream>

#include <nlohmann/json.hpp>

namespace Whisker {
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(Color, r, g, b, a)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(Theme, bg, surface, surface_alt, text, text_muted,
                                                accent, success, warning, danger, border, rule, gap,
                                                pad, radius)
} // namespace Whisker

namespace gcs {

using json = nlohmann::json;

const char *themes_dir() {
    static std::string path = [] {
        const char *home = std::getenv("HOME");
        return (home ? std::string(home) : ".") + "/.config/lynx/themes";
    }();
    return path.c_str();
}

static Whisker::Theme builtin_dark() {
    Whisker::Theme t;
    t.bg = {13, 17, 23};
    t.surface = {22, 27, 34};
    t.surface_alt = {33, 39, 48};
    t.text = {230, 237, 243};
    t.text_muted = {125, 133, 144};
    t.accent = {56, 139, 253};
    t.success = {63, 185, 80};
    t.warning = {210, 153, 34};
    t.danger = {248, 81, 73};
    t.border = {44, 52, 62};
    t.rule = {44, 52, 62};
    t.radius = 10;
    return t;
}

std::vector<LoadedTheme> load_themes() {
    namespace fs = std::filesystem;
    std::error_code ec;
    fs::create_directories(themes_dir(), ec);

    std::vector<LoadedTheme> out;
    for (const auto &e : fs::directory_iterator(themes_dir(), ec)) {
        if (e.path().extension() != ".json")
            continue;
        std::ifstream f(e.path());
        if (!f)
            continue;
        try {
            out.push_back({e.path().stem().string(), json::parse(f).get<Whisker::Theme>()});
        } catch (...) {
            // skip an unparseable theme file rather than fail the whole load
        }
    }

    if (out.empty()) {
        auto seed = [&](const char *name, const Whisker::Theme &t) {
            std::ofstream f(std::string(themes_dir()) + "/" + name + ".json");
            if (f)
                f << json(t).dump(2) << '\n';
            out.push_back({name, t});
        };
        seed("dark", builtin_dark());
        seed("light", Whisker::Theme{});
    }

    std::sort(out.begin(), out.end(),
              [](const LoadedTheme &a, const LoadedTheme &b) { return a.name < b.name; });
    return out;
}

} // namespace gcs
