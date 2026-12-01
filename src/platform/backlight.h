/*
 * SPDX-FileCopyrightText: 2026 Julio Mauro
 *
 * SPDX-License-Identifier: MIT
 *
 * Screen backlight control. On the Cardputer Zero the panel backlight is
 * dimmed through sysfs `brightness` (writable by the video group), which lets
 * playback continue with the screen off to save battery. No-ops on the desktop
 * simulator.
 */

#pragma once

namespace platform {

// Sets the "on" brightness level (1..100) and applies it immediately.
void set_on_brightness(int level);

// Turns the backlight on (to the configured level) or off (0). No-op on desktop.
void set_screen_on(bool on);

// True if a controllable backlight was found (always false on desktop).
bool backlight_available();

}  // namespace platform
