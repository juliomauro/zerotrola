/*
 * SPDX-FileCopyrightText: 2026 Julio Mauro
 *
 * SPDX-License-Identifier: MIT
 */

#include "screen_manager.h"

#include "about_screen.h"
#include "add_to_playlist_screen.h"
#include "folder_picker_screen.h"
#include "help_screen.h"
#include "home_screen.h"
#include "library_screen.h"
#include "now_playing_screen.h"
#include "playlists_screen.h"
#include "queue_screen.h"
#include "settings_screen.h"
#include "text_entry_screen.h"

namespace app {
namespace {

void flush_requested_page_async(void* user_data) {
    auto* manager = static_cast<ScreenManager*>(user_data);
    if (manager) {
        manager->flush_requested_page();
    }
}

void current_page_observer(lv_observer_t* observer, lv_subject_t* subject) {
    auto* manager = static_cast<ScreenManager*>(lv_observer_get_target(observer));
    if (!manager) {
        return;
    }

    manager->request_page(static_cast<model::AppPage>(lv_subject_get_int(subject)));
}

} // namespace

ScreenManager::ScreenManager(viewmodel::BaseViewModel& view_model, AssetManager& assets)
    : view_model_(view_model), assets_(assets) {}

ScreenManager::~ScreenManager() {
    lv_async_call_cancel(flush_requested_page_async, this);

    if (page_observer_) {
        lv_observer_remove(page_observer_);
        page_observer_ = nullptr;
    }
    if (toast_observer_) {
        lv_observer_remove(toast_observer_);
        toast_observer_ = nullptr;
    }
    toast_.reset();
}

void ScreenManager::start() {
    if (page_observer_) {
        return;
    }

    page_observer_ = lv_subject_add_observer_with_target(view_model_.current_page_subject(),
                                                         current_page_observer,
                                                         this,
                                                         nullptr);

    // A single toast overlay lives on the top layer so it floats above every
    // screen and survives page switches.
    toast_ = std::make_unique<view::widgets::Toast>(lv_layer_top(), view_model_, assets_);
    toast_->build();
    toast_observer_ = lv_subject_add_observer_with_target(view_model_.toast_subject(),
                                                          toast_observer,
                                                          this,
                                                          nullptr);
}

void ScreenManager::toast_observer(lv_observer_t* observer, lv_subject_t* subject) {
    LV_UNUSED(subject);
    auto* manager = static_cast<ScreenManager*>(lv_observer_get_target(observer));
    if (!manager || !manager->toast_) {
        return;
    }
    // Fires once on registration with an empty message; nothing to show then.
    if (manager->view_model_.toast_message().empty()) {
        return;
    }
    using view::widgets::ToastTone;
    ToastTone tone = ToastTone::Default;
    switch (manager->view_model_.toast_tone()) {
        case 1: tone = ToastTone::Success; break;
        case 2: tone = ToastTone::Warning; break;
        case 3: tone = ToastTone::Error; break;
        default: break;
    }
    manager->toast_->show(manager->view_model_.toast_message(), tone);
}

void ScreenManager::show_library_screen() {
    load_screen(std::make_unique<screen::LibraryScreen>(view_model_, assets_));
    loaded_page_ = model::AppPage::Library;
    has_loaded_page_ = true;
}

void ScreenManager::show_now_playing_screen() {
    load_screen(std::make_unique<screen::NowPlayingScreen>(view_model_, assets_));
    loaded_page_ = model::AppPage::NowPlaying;
    has_loaded_page_ = true;
}

void ScreenManager::show_home_screen() {
    load_screen(std::make_unique<screen::HomeScreen>(view_model_, assets_));
    loaded_page_ = model::AppPage::Home;
    has_loaded_page_ = true;
}

void ScreenManager::show_settings_screen() {
    load_screen(std::make_unique<screen::SettingsScreen>(view_model_, assets_));
    loaded_page_ = model::AppPage::Settings;
    has_loaded_page_ = true;
}

void ScreenManager::show_about_screen() {
    load_screen(std::make_unique<screen::AboutScreen>(view_model_, assets_));
    loaded_page_ = model::AppPage::About;
    has_loaded_page_ = true;
}

void ScreenManager::show_help_screen() {
    load_screen(std::make_unique<screen::HelpScreen>(view_model_, assets_));
    loaded_page_ = model::AppPage::Help;
    has_loaded_page_ = true;
}

void ScreenManager::show_folder_picker_screen() {
    load_screen(std::make_unique<screen::FolderPickerScreen>(view_model_, assets_));
    loaded_page_ = model::AppPage::FolderPicker;
    has_loaded_page_ = true;
}

void ScreenManager::show_playlists_screen() {
    load_screen(std::make_unique<screen::PlaylistsScreen>(view_model_, assets_));
    loaded_page_ = model::AppPage::Playlists;
    has_loaded_page_ = true;
}

void ScreenManager::show_add_to_playlist_screen() {
    load_screen(std::make_unique<screen::AddToPlaylistScreen>(view_model_, assets_));
    loaded_page_ = model::AppPage::AddToPlaylist;
    has_loaded_page_ = true;
}

void ScreenManager::show_text_entry_screen() {
    load_screen(std::make_unique<screen::TextEntryScreen>(view_model_, assets_));
    loaded_page_ = model::AppPage::TextEntry;
    has_loaded_page_ = true;
}

void ScreenManager::show_queue_screen() {
    load_screen(std::make_unique<screen::QueueScreen>(view_model_, assets_));
    loaded_page_ = model::AppPage::Queue;
    has_loaded_page_ = true;
}

void ScreenManager::request_page(model::AppPage page) {
    requested_page_ = page;

    if (page_switch_scheduled_) {
        return;
    }

    page_switch_scheduled_ = lv_async_call(flush_requested_page_async, this) == LV_RESULT_OK;
}

void ScreenManager::flush_requested_page() {
    page_switch_scheduled_ = false;

    if (has_loaded_page_ && requested_page_ == loaded_page_) {
        return;
    }

    switch (requested_page_) {
        case model::AppPage::NowPlaying:
            show_now_playing_screen();
            break;
        case model::AppPage::Library:
            show_library_screen();
            break;
        case model::AppPage::Settings:
            show_settings_screen();
            break;
        case model::AppPage::About:
            show_about_screen();
            break;
        case model::AppPage::Help:
            show_help_screen();
            break;
        case model::AppPage::FolderPicker:
            show_folder_picker_screen();
            break;
        case model::AppPage::Playlists:
            show_playlists_screen();
            break;
        case model::AppPage::AddToPlaylist:
            show_add_to_playlist_screen();
            break;
        case model::AppPage::TextEntry:
            show_text_entry_screen();
            break;
        case model::AppPage::Queue:
            show_queue_screen();
            break;
        case model::AppPage::Home:
        default:
            show_home_screen();
            break;
    }
}

lv_obj_t* ScreenManager::current_screen() const {
    return current_screen_ ? current_screen_->root() : nullptr;
}

void ScreenManager::load_screen(std::unique_ptr<screen::BaseScreen> next_screen) {
    if (!next_screen || !next_screen->root()) {
        return;
    }

    lv_screen_load(next_screen->root());
    current_screen_ = std::move(next_screen);
}

} // namespace app
