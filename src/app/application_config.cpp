/*
 * SPDX-FileCopyrightText: 2026 Julio Mauro
 *
 * SPDX-License-Identifier: MIT
 */

#include "application_config.h"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>

namespace app {
namespace {

std::string trim(std::string value) {
    const auto not_space = [](unsigned char c) { return std::isspace(c) == 0; };
    value.erase(value.begin(), std::find_if(value.begin(), value.end(), not_space));
    value.erase(std::find_if(value.rbegin(), value.rend(), not_space).base(), value.end());
    return value;
}

std::string lowercase(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return value;
}

bool parse_bool(const std::string& value) {
    const std::string n = lowercase(trim(value));
    return n == "yes" || n == "true" || n == "1";
}

int clamp_int(int value, int lo, int hi) {
    if (value < lo) {
        return lo;
    }
    if (value > hi) {
        return hi;
    }
    return value;
}

}  // namespace

bool load_application_config(const std::string& path,
                             ApplicationConfig& config,
                             std::string& error) {
    error.clear();
    std::ifstream input(path);
    if (!input) {
        error = "could not open file";
        return false;
    }

    std::string section;
    std::string line;
    while (std::getline(input, line)) {
        line = trim(line);
        if (line.empty() || line.front() == '#' || line.front() == ';') {
            continue;
        }
        if (line.front() == '[' && line.back() == ']') {
            section = lowercase(trim(line.substr(1, line.size() - 2)));
            continue;
        }
        const auto sep = line.find('=');
        if (sep == std::string::npos || section != "application") {
            continue;
        }
        const std::string key = lowercase(trim(line.substr(0, sep)));
        const std::string value = trim(line.substr(sep + 1));

        if (key == "dark_mode") {
            config.dark_mode = parse_bool(value);
        } else if (key == "music_dir") {
            config.music_dir = value;
        } else if (key == "screen_off_seconds") {
            try {
                config.screen_off_seconds = clamp_int(std::stoi(value), 0, 3600);
            } catch (...) {
            }
        } else if (key == "brightness") {
            try {
                config.brightness = clamp_int(std::stoi(value), 1, 100);
            } catch (...) {
            }
        }
    }
    return true;
}

bool save_application_config(const std::string& path,
                             const ApplicationConfig& config,
                             std::string& error) {
    error.clear();

    const std::filesystem::path config_path(path);
    const auto parent = config_path.parent_path();
    if (!parent.empty()) {
        std::error_code ec;
        std::filesystem::create_directories(parent, ec);
        if (ec) {
            error = "could not create parent directory: " + ec.message();
            return false;
        }
    }

    std::ofstream output(path, std::ios::trunc);
    if (!output) {
        error = "could not open file for writing";
        return false;
    }
    output << "[application]\n";
    output << "dark_mode=" << (config.dark_mode ? "yes" : "no") << '\n';
    output << "music_dir=" << config.music_dir << '\n';
    output << "screen_off_seconds=" << clamp_int(config.screen_off_seconds, 0, 3600) << '\n';
    output << "brightness=" << clamp_int(config.brightness, 1, 100) << '\n';
    if (!output) {
        error = "failed while writing file";
        return false;
    }
    return true;
}

} // namespace app
