/*
 * SPDX-FileCopyrightText: 2026 Julio Mauro
 *
 * SPDX-License-Identifier: MIT
 *
 * Zerotrola player view model. Owns the audio engine and the folder-based
 * library, exposes player/navigation state as LVGL subjects, and offers the
 * actions the screens and the key controller call. `tick()` is driven by an
 * LVGL timer to advance the position, auto-play the next track, and blank the
 * screen after a period of inactivity.
 */

#pragma once

#include "subjects.h"
#include "base_model.h"
#include "audio_engine.h"
#include "library.h"
#include "playlists.h"

#include "lvgl.h"

#include <random>
#include <string>
#include <vector>

namespace viewmodel {

class BaseViewModel {
public:
    BaseViewModel();
    ~BaseViewModel();

    BaseViewModel(const BaseViewModel&) = delete;
    BaseViewModel& operator=(const BaseViewModel&) = delete;

    // --- Subjects consumed by the UI ---
    lv_subject_t* title_subject();          // string: current location (title bar)
    lv_subject_t* dark_mode_subject();      // bool
    lv_subject_t* current_page_subject();   // int (model::AppPage)
    lv_subject_t* quit_requested_subject(); // bool

    lv_subject_t* now_playing_subject();    // string: current track display name (tag title)
    lv_subject_t* artist_subject();         // string: track artist
    lv_subject_t* album_subject();          // string: track album
    lv_subject_t* cover_version_subject();  // int: bumps when the cover art changes
    lv_subject_t* position_subject();       // int seconds
    lv_subject_t* duration_subject();       // int seconds
    lv_subject_t* playing_subject();        // bool
    lv_subject_t* volume_subject();         // int 0..100
    lv_subject_t* muted_subject();          // bool
    lv_subject_t* screen_off_subject();     // bool
    lv_subject_t* repeat_subject();         // int: 0 off, 1 all, 2 one
    lv_subject_t* shuffle_subject();        // bool
    lv_subject_t* list_version_subject();   // int: bumps when the entry list changes
    lv_subject_t* selected_subject();       // int: highlighted row index
    lv_subject_t* home_selected_subject();      // int: highlighted home-menu index
    lv_subject_t* settings_selected_subject();  // int: highlighted settings row
    lv_subject_t* settings_version_subject();   // int: bumps when a setting changes
    lv_subject_t* picker_selected_subject();    // int: highlighted folder-picker row
    lv_subject_t* picker_version_subject();     // int: bumps when the picker list changes
    lv_subject_t* playlist_selected_subject();  // int: highlighted playlist row
    lv_subject_t* playlist_version_subject();   // int: bumps when the playlist list changes
    lv_subject_t* add_selected_subject();       // int: highlighted add-to-playlist row
    lv_subject_t* add_version_subject();        // int: bumps when the add list changes
    lv_subject_t* text_entry_subject();         // string: the text being typed
    lv_subject_t* favorite_subject();           // bool: current track is in Favorites
    lv_subject_t* queue_selected_subject();     // int: highlighted queue row
    lv_subject_t* queue_version_subject();      // int: bumps when the queue view changes
    lv_subject_t* toast_subject();              // int: bumps to request a transient toast
    const std::string& toast_message() const;   // text of the last requested toast
    int toast_tone() const;                     // 0 default, 1 success, 2 warning

    // --- Theme / page ---
    bool is_dark_mode() const;
    void set_dark_mode(bool enabled);
    void toggle_dark_mode();

    model::AppPage current_page() const;
    void show_home_page();
    void show_library_page();
    void show_now_playing_page();
    void show_settings_page();
    void show_about_page();
    void show_help_page();
    void toggle_now_playing();   // Tab: jump to Now Playing and back
    void request_quit();

    // --- Home menu ---
    int home_count() const;
    const char* home_label(int index) const;
    void home_move(int delta);
    void home_activate();

    // --- Settings ---
    int settings_count() const;
    std::string settings_text(int index) const;  // e.g. "Theme: Dark"
    void settings_move(int delta);
    void settings_adjust(int delta);
    void settings_activate();  // Enter: folder row opens the picker, others step the value

    // --- Folder picker (choose the music library directory) ---
    void open_folder_picker();                  // start browsing at the current root
    const std::string& picker_dir() const;      // directory currently shown
    int picker_count() const;
    std::string picker_entry_text(int index) const;
    void picker_move(int delta);
    void picker_activate();                      // confirm / go up / enter a subfolder
    void picker_cancel();                        // back to Settings without changing

    // --- Configuration (applied from saved settings) ---
    void set_music_root(const std::string& path);
    void set_screen_off_seconds(int seconds);
    void set_brightness(int level);
    int screen_off_seconds() const;
    int brightness() const;
    const std::string& music_root() const;
    const std::string& configured_music_dir() const;

    // --- Library / navigation ---
    const std::vector<model::Entry>& entries() const;
    int selected_index() const;
    void move_selection(int delta);
    void activate_selection();  // enter folder, or play file and queue the folder
    void go_up();               // to parent folder (stops at the library root)

    // --- Playback ---
    void toggle_play();
    void next_track();
    void prev_track();
    void seek_relative(int seconds);
    void volume_up();
    void volume_down();
    void toggle_mute();

    // --- Playback modes ---
    void cycle_repeat();        // off -> all -> one -> off
    void toggle_shuffle();      // randomize the current folder's play order
    int repeat_mode() const;    // 0 off, 1 all, 2 one
    bool shuffle() const;
    void play_surprise();       // play a random track from anywhere in the library

    // --- Playlists & favorites (Phase C) ---
    void open_playlists();                  // Home -> Playlists page (reloads from disk)
    int playlist_count() const;
    std::string playlist_label(int index) const;   // e.g. "Favorites (12)"
    void playlist_move(int delta);
    void playlist_activate();               // play the selected playlist
    void playlist_back();                   // -> Home

    void toggle_favorite();                 // add/remove the current track in Favorites
    bool is_favorite() const;

    // Up-next queue (press Enter on Now Playing). Lists the current playback
    // order; Enter jumps to the selected track.
    void open_queue();
    int queue_count() const;                // tracks in the current play order
    std::string queue_label(int pos) const; // display name at play-order position
    bool queue_is_current(int pos) const;   // true for the track playing now
    void queue_move(int delta);
    void queue_activate();                  // play the selected track
    void queue_back();                      // -> Now Playing

    // Add-to-playlist flow (press P in Library on a song/folder, or in Now Playing).
    void add_from_library();                // queue the selected entry (song or whole album)
    void add_current_track();               // queue the currently playing track
    int add_count() const;                  // 1 ("+ New playlist") + playlists
    std::string add_label(int index) const;
    void add_move(int delta);
    void add_activate();                    // new-playlist -> text entry; else add & return
    void add_back();

    // Text entry (new playlist name), driven by the key controller.
    const std::string& text_entry_value() const;
    void text_entry_char(char c);
    void text_entry_backspace();
    void text_entry_confirm();
    void text_entry_cancel();

    // Cover art of the current track (embedded, folder image, or logo fallback),
    // or nullptr if nothing could be loaded.
    const lv_image_dsc_t* cover_image() const;

    // Path to the Zerotrola logo used as the last-resort cover.
    void set_logo_cover_path(std::string path);

    // The Zerotrola logo decoded for display (About screen); nullptr if missing.
    const lv_image_dsc_t* logo_image();

    // --- Screen power ---
    bool is_screen_off() const;
    void toggle_screen();
    void note_activity();  // wake the screen and reset the idle timer

    // Called ~4x/second by the app's LVGL timer.
    void tick();

private:
    void open_dir(const std::string& dir, int select_index);
    void refresh_entries();
    void rebuild_play_order();  // sync play_order_/order_pos_ to queue_ and shuffle_
    void refresh_picker(const std::string& dir, int select_index);
    void play_track_list(const std::vector<std::string>& paths, const std::string& title);
    std::vector<std::string> collect_library_selection() const;  // song, or a folder's tracks
    void update_favorite_state();  // refresh favorite_subject_ for the current track
    void notify(const std::string& message, int tone = 0);  // request a transient toast
    void return_to_now_playing();  // enter Now Playing without changing return_page_
    void open_add_to_playlist(std::vector<std::string> paths, model::AppPage return_page);
    void play_queue_index(int index);
    void load_tags_and_cover(const std::string& path, const std::string& name);
    bool decode_cover(const uint8_t* data, std::size_t len);
    void apply_volume();
    void set_screen_off(bool off);
    std::string resolve_root() const;

    model::BaseModel model_;
    model::AudioEngine engine_;
    model::Library library_;
    model::PlaylistStore playlists_;

    std::string current_dir_;
    std::vector<model::Entry> entries_;
    std::vector<std::string> queue_;        // audio file paths of current folder, in order
    std::vector<std::string> queue_names_;  // matching display names
    int queue_index_ = -1;
    int selected_ = 0;
    std::vector<int> play_order_;           // traversal order into queue_ (identity, or shuffled)
    int order_pos_ = 0;                     // position of queue_index_ within play_order_
    int repeat_mode_ = 0;                   // 0 off, 1 all, 2 one
    bool shuffle_ = false;
    std::mt19937 rng_{std::random_device{}()};

    int volume_pct_ = 70;
    int volume_before_mute_ = 70;
    int screen_off_seconds_ = 20;
    int brightness_ = 60;
    int home_selected_ = 0;
    int settings_selected_ = 0;
    std::string picker_dir_;                    // folder shown by the folder picker
    std::vector<std::string> picker_dirs_;      // sub-directory paths in picker_dir_
    int picker_selected_ = 0;
    int playlist_selected_ = 0;
    int add_selected_ = 0;
    std::vector<std::string> pending_add_paths_;   // tracks waiting to be added to a playlist
    std::string text_buffer_;                      // new-playlist name being typed
    model::AppPage add_return_page_ = model::AppPage::Library;
    model::AppPage return_page_ = model::AppPage::Home;
    bool engine_started_ = false;

    std::string logo_cover_path_;
    std::string configured_music_dir_;    // explicit folder from settings ("" = default)
    std::vector<uint8_t> cover_pixels_;   // decoded BGR888 pixels backing cover_dsc_
    lv_image_dsc_t cover_dsc_{};
    bool has_cover_ = false;
    std::vector<uint8_t> logo_pixels_;
    lv_image_dsc_t logo_dsc_{};
    bool logo_loaded_ = false;
    bool logo_ok_ = false;

    uint32_t last_activity_tick_ = 0;

    reactive::StringSubject<96> title_subject_;
    reactive::BoolSubject dark_mode_subject_;
    reactive::IntSubject current_page_subject_;
    reactive::BoolSubject quit_requested_subject_;
    reactive::StringSubject<128> now_playing_subject_;
    reactive::StringSubject<96> artist_subject_;
    reactive::StringSubject<96> album_subject_;
    reactive::IntSubject cover_version_subject_;
    reactive::IntSubject position_subject_;
    reactive::IntSubject duration_subject_;
    reactive::BoolSubject playing_subject_;
    reactive::IntSubject volume_subject_;
    reactive::BoolSubject muted_subject_;
    reactive::BoolSubject screen_off_subject_;
    reactive::IntSubject repeat_subject_;
    reactive::BoolSubject shuffle_subject_;
    reactive::IntSubject list_version_subject_;
    reactive::IntSubject selected_subject_;
    reactive::IntSubject home_selected_subject_;
    reactive::IntSubject settings_selected_subject_;
    reactive::IntSubject settings_version_subject_;
    reactive::IntSubject picker_selected_subject_;
    reactive::IntSubject picker_version_subject_;
    reactive::IntSubject playlist_selected_subject_;
    reactive::IntSubject playlist_version_subject_;
    reactive::IntSubject add_selected_subject_;
    reactive::IntSubject add_version_subject_;
    reactive::StringSubject<64> text_entry_subject_;
    reactive::BoolSubject favorite_subject_;
    reactive::IntSubject toast_subject_;
    std::string toast_message_;
    int toast_tone_ = 0;
    reactive::IntSubject queue_selected_subject_;
    reactive::IntSubject queue_version_subject_;
    int queue_selected_ = 0;
};

} // namespace viewmodel
