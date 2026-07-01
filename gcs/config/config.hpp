#pragma once

#include <string>

#include "controller.hpp"

namespace gcs {

struct GeneralConfig {
    std::string theme = "dark";
    std::string serial_port;
    int telemetry_rate = 1;
};

struct Config {
    GeneralConfig general;
    ControllerConfig controller;
};

Config default_config();

bool load_config(Config &cfg);
void save_config(const Config &cfg);

const char *config_path();

} // namespace gcs
