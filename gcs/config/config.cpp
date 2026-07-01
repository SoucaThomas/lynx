#include "config/config.hpp"

#include <cstdlib>
#include <filesystem>
#include <fstream>

#include <nlohmann/json.hpp>

namespace gcs {

using json = nlohmann::json;

const char *config_path() {
    static std::string path = [] {
        const char *home = std::getenv("HOME");
        std::string dir = (home ? home : ".") + std::string("/.config/lynx");
        std::error_code ec;
        std::filesystem::create_directories(dir, ec);
        return dir + "/gcs.json";
    }();
    return path.c_str();
}

Config default_config() {
    Config c;
    c.controller = default_ps5();
    return c;
}

void to_json(json &j, const AxisMap &a) { j = json{{"source", a.source}, {"invert", a.invert}}; }
void from_json(const json &j, AxisMap &a) {
    a.source = j.value("source", a.source);
    a.invert = j.value("invert", a.invert);
}

void to_json(json &j, const ControllerConfig &c) {
    j["deadzone"] = c.deadzone;
    j["expo"] = c.expo;
    j["throttle_rate"] = c.throttle_rate;
    for (int i = 0; i < (int)Action::ActionCount; i++)
        j["button_for"].push_back(c.button_for[i]);
    for (int i = 0; i < (int)FlightAxis::AxisCount; i++)
        j["axis_for"].push_back(c.axis_for[i]);
}
void from_json(const json &j, ControllerConfig &c) {
    c.deadzone = j.value("deadzone", c.deadzone);
    c.expo = j.value("expo", c.expo);
    c.throttle_rate = j.value("throttle_rate", c.throttle_rate);
    if (auto it = j.find("button_for"); it != j.end() && it->is_array())
        for (int i = 0; i < (int)Action::ActionCount && i < (int)it->size(); i++)
            c.button_for[i] = it->at(i).get<int>();
    if (auto it = j.find("axis_for"); it != j.end() && it->is_array())
        for (int i = 0; i < (int)FlightAxis::AxisCount && i < (int)it->size(); i++)
            it->at(i).get_to(c.axis_for[i]);
}

void to_json(json &j, const GeneralConfig &g) {
    j = json{
        {"theme", g.theme}, {"serial_port", g.serial_port}, {"telemetry_rate", g.telemetry_rate}};
}
void from_json(const json &j, GeneralConfig &g) {
    g.theme = j.value("theme", g.theme);
    g.serial_port = j.value("serial_port", g.serial_port);
    g.telemetry_rate = j.value("telemetry_rate", g.telemetry_rate);
}

void to_json(json &j, const Config &c) {
    j = json{{"general", c.general}, {"controller", c.controller}};
}
void from_json(const json &j, Config &c) {
    if (j.contains("general"))
        j.at("general").get_to(c.general);
    if (j.contains("controller"))
        j.at("controller").get_to(c.controller);
}

bool load_config(Config &cfg) {
    std::ifstream f(config_path());
    if (!f)
        return false;
    try {
        cfg = json::parse(f).get<Config>();
        return true;
    } catch (...) {
        cfg = default_config();
        return false;
    }
}

void save_config(const Config &cfg) {
    std::ofstream f(config_path());
    if (f)
        f << json(cfg).dump(2) << '\n';
}

} // namespace gcs
