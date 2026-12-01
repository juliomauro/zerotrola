/*
 * SPDX-FileCopyrightText: 2026 Julio Mauro
 *
 * SPDX-License-Identifier: MIT
 */

#include "app.h"

#include "application_config.h"
#include "asset_manager.h"
#include "backlight.h"
#include "logger.h"
#include "linux_input.h"
#include "screenshot_service.h"
#include "screen_manager.h"
#include "base_viewmodel.h"
#include "theme.h"

#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <memory>
#include <string>

#if USE_DESKTOP
#include "desktop_simulator_frame.h"
#endif

#if !USE_DESKTOP
#if APP_USE_DRM
#include "src/drivers/display/drm/lv_linux_drm.h"
#else
#include "src/drivers/display/fb/lv_linux_fbdev.h"
#endif
#endif

#ifndef APP_FRAMEBUFFER_DEVICE
#define APP_FRAMEBUFFER_DEVICE "/dev/fb0"
#endif

#ifndef APP_DRM_DEVICE
#define APP_DRM_DEVICE "/dev/dri/card0"
#endif

#ifndef APP_DRM_CONNECTOR_ID
#define APP_DRM_CONNECTOR_ID -1
#endif

#ifndef APP_CONFIG_FILE
#define APP_CONFIG_FILE "zerotrola.conf"
#endif

namespace app {
namespace {

void quit_requested_observer(lv_observer_t* observer, lv_subject_t* subject) {
    auto* running = static_cast<bool*>(lv_observer_get_user_data(observer));
    if (running && lv_subject_get_int(subject)) {
        *running = false;
    }
}

struct SettingsPersistence {
    viewmodel::BaseViewModel* view_model;
    std::string config_path;
};

std::string writable_config_path() {
#if USE_DESKTOP
    // Write to the user config dir so desktop runs never overwrite the repo file.
    if (const char* home = std::getenv("HOME")) {
        const std::filesystem::path root(home);
        if (!root.empty() && root.is_absolute()) {
            return (root / ".config" / "zerotrola" / "zerotrola.conf").string();
        }
    }
    return APP_CONFIG_FILE;
#else
    if (const char* xdg_config_home = std::getenv("XDG_CONFIG_HOME")) {
        const std::filesystem::path root(xdg_config_home);
        if (!root.empty() && root.is_absolute()) {
            return (root / "zerotrola" / "zerotrola.conf").string();
        }
    }
    if (const char* home = std::getenv("HOME")) {
        const std::filesystem::path root(home);
        if (!root.empty() && root.is_absolute()) {
            return (root / ".config" / "zerotrola" / "zerotrola.conf").string();
        }
    }
    return APP_CONFIG_FILE;
#endif
}

void persist_settings_observer(lv_observer_t* observer, lv_subject_t* subject) {
    LV_UNUSED(subject);
    auto* persistence = static_cast<SettingsPersistence*>(lv_observer_get_user_data(observer));
    if (persistence == nullptr || persistence->view_model == nullptr) {
        return;
    }
    ApplicationConfig config;
    config.dark_mode = persistence->view_model->is_dark_mode();
    config.music_dir = persistence->view_model->configured_music_dir();
    config.screen_off_seconds = persistence->view_model->screen_off_seconds();
    config.brightness = persistence->view_model->brightness();
    std::string error;
    if (!save_application_config(persistence->config_path, config, error)) {
        LOG_WARN("failed to save config {}: {}", persistence->config_path, error);
    }
}

// Maps every key to a player action using the Cardputer Zero layout:
//   F/X = up/down, Z/C = left/right (back/open, or seek), Space/Q = play/pause,
//   W/E = prev/next, A = mute, S/D = volume, Tab = switch view, ` = screen off.
class PlayerController {
public:
    explicit PlayerController(viewmodel::BaseViewModel& view_model)
        : view_model_(view_model) {
        platform::set_global_key_listener(global_key_listener, this);
    }

    ~PlayerController() {
        platform::clear_global_key_listener(global_key_listener, this);
    }

private:
    static uint32_t to_lower(uint32_t key) {
        return (key >= 'A' && key <= 'Z') ? key + 32 : key;
    }

    bool handle_key(uint32_t key, bool long_pressed) {
        if (key == platform::kKeyPrintScreen) {
            if (!long_pressed) {
                const auto result = platform::screenshot::capture_active_screen();
                LOG_INFO("screenshot: {}", result.success ? result.path : result.error);
            }
            return true;
        }

        if (key == platform::kKeyHelp) {
            if (!long_pressed) {
                if (view_model_.current_page() == model::AppPage::Help) {
                    view_model_.show_home_page();
                } else {
                    view_model_.show_help_page();
                }
            }
            return true;
        }

        // Hold ESC anywhere to quit.
        if (key == LV_KEY_ESC && long_pressed) {
            view_model_.request_quit();
            return true;
        }
        if (long_pressed) {
            return false;
        }

        // When the screen is off, the first key press only wakes it and is
        // otherwise swallowed, so waking never skips a track or stops playback.
        const bool was_off = view_model_.is_screen_off();
        view_model_.note_activity();
        if (was_off) {
            return true;
        }

        const model::AppPage page = view_model_.current_page();
        const uint32_t k = to_lower(key);

        // The text-entry screen captures the whole keyboard.
        if (page == model::AppPage::TextEntry) {
            if (key == LV_KEY_ENTER) { view_model_.text_entry_confirm(); return true; }
            if (key == LV_KEY_ESC) { view_model_.text_entry_cancel(); return true; }
            if (key == LV_KEY_BACKSPACE) { view_model_.text_entry_backspace(); return true; }
            if (k == ' ' || (k >= 'a' && k <= 'z') || (k >= '0' && k <= '9') || k == '-') {
                view_model_.text_entry_char(static_cast<char>(k));
            }
            return true;
        }

        // Playback controls work on every page.
        switch (k) {
            case '\t': view_model_.toggle_now_playing(); return true;
            case ' ':
            case 'q': view_model_.toggle_play(); return true;
            case 'w': view_model_.prev_track(); return true;
            case 'e': view_model_.next_track(); return true;
            case 'a': view_model_.toggle_mute(); return true;
            case 's': view_model_.volume_down(); return true;
            case 'd': view_model_.volume_up(); return true;
            case 'r': view_model_.cycle_repeat(); return true;
            case 't': view_model_.toggle_shuffle(); return true;
            // Media shortcuts on the number row: prev / play / next / fav / queue.
            case '4': view_model_.prev_track(); return true;
            case '5': view_model_.toggle_play(); return true;
            case '6': view_model_.next_track(); return true;
            case '7': view_model_.toggle_favorite(); return true;
            case '8': view_model_.open_queue(); return true;
            case LV_KEY_BACKSPACE: view_model_.toggle_screen(); return true;
            default: break;
        }

        // Directional keys: F/X = up/down, Z/C = left/right.
        const bool up = (k == 'f' || key == LV_KEY_UP);
        const bool down = (k == 'x' || key == LV_KEY_DOWN);
        const bool left = (k == 'z' || key == LV_KEY_LEFT);
        const bool right = (k == 'c' || key == LV_KEY_RIGHT);
        const bool enter = (key == LV_KEY_ENTER);
        const bool esc = (key == LV_KEY_ESC);

        switch (page) {
            case model::AppPage::Home:
                if (up) { view_model_.home_move(-1); return true; }
                if (down) { view_model_.home_move(1); return true; }
                if (enter || right) { view_model_.home_activate(); return true; }
                break;
            case model::AppPage::Library:
                if (k == 'p') { view_model_.add_from_library(); return true; }
                if (up) { view_model_.move_selection(-1); return true; }
                if (down) { view_model_.move_selection(1); return true; }
                if (enter || right) { view_model_.activate_selection(); return true; }
                if (left || esc) { view_model_.go_up(); return true; }
                break;
            case model::AppPage::NowPlaying:
                if (k == 'p') { view_model_.add_current_track(); return true; }
                if (k == 'g') { view_model_.toggle_favorite(); return true; }
                if (enter) { view_model_.open_queue(); return true; }
                if (left) { view_model_.seek_relative(-10); return true; }
                if (right) { view_model_.seek_relative(10); return true; }
                if (esc) { view_model_.toggle_now_playing(); return true; }
                break;
            case model::AppPage::Queue:
                if (up) { view_model_.queue_move(-1); return true; }
                if (down) { view_model_.queue_move(1); return true; }
                if (enter || right) { view_model_.queue_activate(); return true; }
                if (left || esc) { view_model_.queue_back(); return true; }
                break;
            case model::AppPage::Playlists:
                if (up) { view_model_.playlist_move(-1); return true; }
                if (down) { view_model_.playlist_move(1); return true; }
                if (enter || right) { view_model_.playlist_activate(); return true; }
                if (left || esc) { view_model_.playlist_back(); return true; }
                break;
            case model::AppPage::AddToPlaylist:
                if (up) { view_model_.add_move(-1); return true; }
                if (down) { view_model_.add_move(1); return true; }
                if (enter || right) { view_model_.add_activate(); return true; }
                if (esc || left) { view_model_.add_back(); return true; }
                break;
            case model::AppPage::TextEntry:
                break;  // handled above
            case model::AppPage::Settings:
                if (up) { view_model_.settings_move(-1); return true; }
                if (down) { view_model_.settings_move(1); return true; }
                if (left) { view_model_.settings_adjust(-1); return true; }
                if (right) { view_model_.settings_adjust(1); return true; }
                if (enter) { view_model_.settings_activate(); return true; }
                if (esc) { view_model_.show_home_page(); return true; }
                break;
            case model::AppPage::FolderPicker:
                if (up) { view_model_.picker_move(-1); return true; }
                if (down) { view_model_.picker_move(1); return true; }
                if (enter || right) { view_model_.picker_activate(); return true; }
                if (esc) { view_model_.picker_cancel(); return true; }
                break;
            case model::AppPage::Help:
            case model::AppPage::About:
                if (esc) { view_model_.show_home_page(); return true; }
                break;
        }
        return false;
    }

    static bool global_key_listener(uint32_t key, const char*, bool long_pressed, void* user_data) {
        auto* controller = static_cast<PlayerController*>(user_data);
        return controller && controller->handle_key(key, long_pressed);
    }

    viewmodel::BaseViewModel& view_model_;
};

void tick_timer_cb(lv_timer_t* timer) {
    auto* view_model = static_cast<viewmodel::BaseViewModel*>(lv_timer_get_user_data(timer));
    if (view_model) {
        view_model->tick();
    }
}

#if !USE_DESKTOP
lv_display_t* init_device_display() {
#if APP_USE_DRM
    auto* display = lv_linux_drm_create();
    if (!display) {
        return nullptr;
    }
    if (lv_linux_drm_set_file(display, APP_DRM_DEVICE, APP_DRM_CONNECTOR_ID) != LV_RESULT_OK) {
        lv_display_delete(display);
        return nullptr;
    }
    platform::init_key_input(display);
    return display;
#else
    auto* display = lv_linux_fbdev_create();
    if (!display) {
        return nullptr;
    }
    if (lv_linux_fbdev_set_file(display, APP_FRAMEBUFFER_DEVICE) != LV_RESULT_OK) {
        lv_display_delete(display);
        return nullptr;
    }
    platform::init_key_input(display);
    return display;
#endif
}
#endif

} // namespace

int Application::run() {
    logger::Logger::init();
    logger::Logger::set_tag("zerotrola");

    lv_init();

    AssetManager assets;
    for (const auto& root : assets.roots()) {
        LOG_INFO("asset root: {}", root.string());
    }

    viewmodel::BaseViewModel view_model;
    view_model.set_logo_cover_path(assets.resolve("images/zerotrola_splash.png").string());
    const std::string user_config_path = writable_config_path();
    std::string loaded_config_path = APP_CONFIG_FILE;
    if (user_config_path != APP_CONFIG_FILE) {
        std::error_code filesystem_error;
        if (std::filesystem::is_regular_file(user_config_path, filesystem_error)) {
            loaded_config_path = user_config_path;
        }
    }

    ApplicationConfig config;
    std::string config_error;
    load_application_config(loaded_config_path, config, config_error);
    view_model.set_dark_mode(config.dark_mode);
    if (!config.music_dir.empty()) {
        view_model.set_music_root(config.music_dir);
    }
    view_model.set_screen_off_seconds(config.screen_off_seconds);
    view_model.set_brightness(config.brightness);

#if USE_DESKTOP
    DesktopSimulatorFrame simulator_frame(assets);
    auto* display = simulator_frame.display();
#else
    auto* display = init_device_display();
#endif
    if (!display) {
        LOG_ERROR("failed to initialize display");
        return 1;
    }

    auto* standard_font = assets.load_standard_font(14);
    view::apply_lvgl_theme(display,
                           view_model.is_dark_mode(),
                           standard_font ? standard_font : LV_FONT_DEFAULT);

#if USE_DESKTOP
    simulator_frame.bind_dark_mode(view_model.dark_mode_subject());
#endif

    ScreenManager screen_manager(view_model, assets);
    screen_manager.start();
    screen_manager.show_home_screen();
    PlayerController controller(view_model);

    SettingsPersistence settings_persistence{&view_model, user_config_path};
    auto* settings_observer = lv_subject_add_observer(view_model.settings_version_subject(),
                                                      persist_settings_observer,
                                                      &settings_persistence);

    bool running = true;
    auto* quit_observer = lv_subject_add_observer(view_model.quit_requested_subject(),
                                                  quit_requested_observer,
                                                  &running);

    auto* tick_timer = lv_timer_create(tick_timer_cb, 250, &view_model);

    LOG_INFO("Zerotrola started at {}x{}", lv_display_get_horizontal_resolution(display),
             lv_display_get_vertical_resolution(display));
    while (running
#if USE_DESKTOP
           && simulator_frame.process_events()
#endif
    ) {
        lv_timer_handler();
        lv_delay_ms(5);
    }

    if (tick_timer) {
        lv_timer_delete(tick_timer);
    }
    if (quit_observer) {
        lv_observer_remove(quit_observer);
    }
    if (settings_observer) {
        lv_observer_remove(settings_observer);
    }

    return 0;
}

} // namespace app
