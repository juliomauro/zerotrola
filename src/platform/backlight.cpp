/*
 * SPDX-FileCopyrightText: 2026 Julio Mauro
 *
 * SPDX-License-Identifier: MIT
 */

#include "backlight.h"

#if USE_DESKTOP

namespace platform {
void set_on_brightness(int /*level*/) {}
void set_screen_on(bool /*on*/) {}
bool backlight_available() { return false; }
}  // namespace platform

#else

#include <cstdio>

namespace platform {
namespace {

constexpr const char* kBrightness = "/sys/class/backlight/backlight/brightness";
constexpr const char* kMaxBrightness = "/sys/class/backlight/backlight/max_brightness";

int configured_level = -1;  // the "on" brightness, set from config/settings

int read_int(const char* path) {
    std::FILE* file = std::fopen(path, "r");
    if (file == nullptr) {
        return -1;
    }
    int value = -1;
    if (std::fscanf(file, "%d", &value) != 1) {
        value = -1;
    }
    std::fclose(file);
    return value;
}

bool write_int(const char* path, int value) {
    std::FILE* file = std::fopen(path, "w");
    if (file == nullptr) {
        return false;
    }
    const bool ok = std::fprintf(file, "%d", value) > 0;
    std::fclose(file);
    return ok;
}

int on_level() {
    if (configured_level >= 1) {
        return configured_level;
    }
    const int max = read_int(kMaxBrightness);
    return max > 0 ? max : 100;
}

}  // namespace

void set_on_brightness(int level) {
    if (level < 1) {
        level = 1;
    }
    if (level > 100) {
        level = 100;
    }
    configured_level = level;
    write_int(kBrightness, level);
}

void set_screen_on(bool on) {
    write_int(kBrightness, on ? on_level() : 0);
}

bool backlight_available() {
    return read_int(kBrightness) >= 0;
}

}  // namespace platform

#endif
