/*
 * SPDX-FileCopyrightText: 2026 Julio Mauro
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "asset_manager.h"
#include "base_screen.h"
#include "base_viewmodel.h"
#include "toast.h"
#include "lvgl.h"

#include <memory>

namespace app {

class ScreenManager {
public:
    ScreenManager(viewmodel::BaseViewModel& view_model, AssetManager& assets);
    ~ScreenManager();

    ScreenManager(const ScreenManager&) = delete;
    ScreenManager& operator=(const ScreenManager&) = delete;

    void start();
    void show_home_screen();
    void show_library_screen();
    void show_now_playing_screen();
    void show_settings_screen();
    void show_about_screen();
    void show_help_screen();
    void show_folder_picker_screen();
    void show_playlists_screen();
    void show_add_to_playlist_screen();
    void show_text_entry_screen();
    void show_queue_screen();
    void request_page(model::AppPage page);
    void flush_requested_page();
    lv_obj_t* current_screen() const;

private:
    void load_screen(std::unique_ptr<screen::BaseScreen> next_screen);
    static void toast_observer(lv_observer_t* observer, lv_subject_t* subject);

    viewmodel::BaseViewModel& view_model_;
    AssetManager& assets_;
    std::unique_ptr<screen::BaseScreen> current_screen_;
    std::unique_ptr<view::widgets::Toast> toast_;
    lv_observer_t* page_observer_ = nullptr;
    lv_observer_t* toast_observer_ = nullptr;
    model::AppPage requested_page_ = model::AppPage::Home;
    model::AppPage loaded_page_ = model::AppPage::Home;
    bool has_loaded_page_ = false;
    bool page_switch_scheduled_ = false;
};

} // namespace app
