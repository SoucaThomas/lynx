#pragma once

#include <string>
#include <vector>

#include "whisker/theme.hpp"

namespace gcs {

struct LoadedTheme {
    std::string name;
    Whisker::Theme theme;
};

std::vector<LoadedTheme> load_themes();

const char *themes_dir();

} // namespace gcs
