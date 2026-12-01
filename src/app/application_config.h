/*
 * SPDX-FileCopyrightText: 2026 Julio Mauro
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <string>

namespace app {

struct ApplicationConfig {
    bool dark_mode = true;          // dark theme is the default
    std::string music_dir;          // empty = platform default ($HOME/Music)
    int screen_off_seconds = 20;    // 0 = never auto-off
    int brightness = 60;            // 1..100
};

bool load_application_config(const std::string& path,
                             ApplicationConfig& config,
                             std::string& error);
bool save_application_config(const std::string& path,
                             const ApplicationConfig& config,
                             std::string& error);

} // namespace app
