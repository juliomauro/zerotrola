/*
 * SPDX-FileCopyrightText: 2026 Julio Mauro
 *
 * SPDX-License-Identifier: MIT
 */

#include "base_viewmodel.h"

#include "backlight.h"
#include "metadata.h"
#include "stb_image.h"

#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <utility>

namespace fs = std::filesystem;

namespace viewmodel {
namespace {

constexpr int kVolumeStep = 5;

struct HomeEntry {
    const char* label;
    model::AppPage page;
};
constexpr HomeEntry kHomeEntries[] = {
    {"Music Library", model::AppPage::Library},
    {"Playlists", model::AppPage::Playlists},
    {"Surprise me", model::AppPage::NowPlaying},  // special-cased: plays a random track
    {"Settings", model::AppPage::Settings},
    {"Help", model::AppPage::Help},
    {"About", model::AppPage::About},
};
constexpr int kHomeCount = static_cast<int>(sizeof(kHomeEntries) / sizeof(kHomeEntries[0]));

constexpr int kScreenOffOptions[] = {0, 10, 20, 30, 60};
constexpr int kScreenOffCount = 5;

int page_to_int(model::AppPage page) {
    return static_cast<int>(page);
}

std::string default_music_root() {
    if (const char* override_dir = std::getenv("ZEROTROLA_MUSIC_DIR")) {
        if (override_dir[0] != '\0') {
            return override_dir;
        }
    }
    if (const char* home = std::getenv("HOME")) {
        if (home[0] != '\0') {
            return (fs::path(home) / "Music").string();
        }
    }
    return ".";
}

std::string playlists_dir() {
    if (const char* xdg = std::getenv("XDG_CONFIG_HOME")) {
        if (xdg[0] != '\0') {
            return (fs::path(xdg) / "zerotrola" / "playlists").string();
        }
    }
    if (const char* home = std::getenv("HOME")) {
        if (home[0] != '\0') {
            return (fs::path(home) / ".config" / "zerotrola" / "playlists").string();
        }
    }
    return "playlists";
}

std::vector<uint8_t> read_file(const std::string& path) {
    std::ifstream file(path, std::ios::binary | std::ios::ate);
    if (!file) {
        return {};
    }
    const std::streamoff size = file.tellg();
    if (size <= 0 || size > 32 * 1024 * 1024) {
        return {};
    }
    std::vector<uint8_t> data(static_cast<std::size_t>(size));
    file.seekg(0);
    file.read(reinterpret_cast<char*>(data.data()), size);
    if (file.gcount() != size) {
        return {};
    }
    return data;
}

bool decode_image(const uint8_t* data, std::size_t len, int target,
                  std::vector<uint8_t>& out, lv_image_dsc_t& dsc) {
    if (data == nullptr || len == 0) {
        return false;
    }
    int w = 0;
    int h = 0;
    int channels = 0;
    stbi_uc* pixels = stbi_load_from_memory(data, static_cast<int>(len), &w, &h, &channels, 3);
    if (pixels == nullptr || w <= 0 || h <= 0) {
        if (pixels != nullptr) {
            stbi_image_free(pixels);
        }
        return false;
    }
    int ow = w;
    int oh = h;
    if (w > target || h > target) {
        if (w >= h) {
            ow = target;
            oh = h * target / w;
        } else {
            oh = target;
            ow = w * target / h;
        }
    }
    if (ow < 1) {
        ow = 1;
    }
    if (oh < 1) {
        oh = 1;
    }
    out.resize(static_cast<std::size_t>(ow) * oh * 3);
    for (int y = 0; y < oh; ++y) {
        const int sy = y * h / oh;
        for (int x = 0; x < ow; ++x) {
            const int sx = x * w / ow;
            const stbi_uc* src = pixels + (static_cast<std::size_t>(sy) * w + sx) * 3;
            uint8_t* dst = out.data() + (static_cast<std::size_t>(y) * ow + x) * 3;
            dst[0] = src[2];  // B
            dst[1] = src[1];  // G
            dst[2] = src[0];  // R
        }
    }
    stbi_image_free(pixels);
    dsc = {};
    dsc.header.magic = LV_IMAGE_HEADER_MAGIC;
    dsc.header.cf = LV_COLOR_FORMAT_RGB888;
    dsc.header.w = static_cast<uint32_t>(ow);
    dsc.header.h = static_cast<uint32_t>(oh);
    dsc.header.stride = static_cast<uint32_t>(ow * 3);
    dsc.data = out.data();
    dsc.data_size = static_cast<uint32_t>(out.size());
    return true;
}

}  // namespace

BaseViewModel::BaseViewModel()
    : library_(default_music_root()),
      playlists_(playlists_dir()),
      title_subject_(model_.app_title()),
      dark_mode_subject_(model_.dark_mode()),
      current_page_subject_(page_to_int(model_.current_page())),
      quit_requested_subject_(false),
      now_playing_subject_("Nothing playing"),
      artist_subject_(""),
      album_subject_(""),
      cover_version_subject_(0),
      position_subject_(0),
      duration_subject_(0),
      playing_subject_(false),
      volume_subject_(volume_pct_),
      muted_subject_(false),
      screen_off_subject_(false),
      repeat_subject_(0),
      shuffle_subject_(false),
      list_version_subject_(0),
      selected_subject_(0),
      home_selected_subject_(0),
      settings_selected_subject_(0),
      settings_version_subject_(0),
      picker_selected_subject_(0),
      picker_version_subject_(0),
      playlist_selected_subject_(0),
      playlist_version_subject_(0),
      add_selected_subject_(0),
      add_version_subject_(0),
      text_entry_subject_(""),
      favorite_subject_(false),
      toast_subject_(0),
      queue_selected_subject_(0),
      queue_version_subject_(0) {
    last_activity_tick_ = lv_tick_get();
    open_dir(library_.root(), 0);
}

BaseViewModel::~BaseViewModel() = default;

// --- Subjects ---
lv_subject_t* BaseViewModel::title_subject() { return title_subject_.native(); }
lv_subject_t* BaseViewModel::dark_mode_subject() { return dark_mode_subject_.native(); }
lv_subject_t* BaseViewModel::current_page_subject() { return current_page_subject_.native(); }
lv_subject_t* BaseViewModel::quit_requested_subject() { return quit_requested_subject_.native(); }
lv_subject_t* BaseViewModel::now_playing_subject() { return now_playing_subject_.native(); }
lv_subject_t* BaseViewModel::artist_subject() { return artist_subject_.native(); }
lv_subject_t* BaseViewModel::album_subject() { return album_subject_.native(); }
lv_subject_t* BaseViewModel::cover_version_subject() { return cover_version_subject_.native(); }
lv_subject_t* BaseViewModel::position_subject() { return position_subject_.native(); }
lv_subject_t* BaseViewModel::duration_subject() { return duration_subject_.native(); }
lv_subject_t* BaseViewModel::playing_subject() { return playing_subject_.native(); }
lv_subject_t* BaseViewModel::volume_subject() { return volume_subject_.native(); }
lv_subject_t* BaseViewModel::muted_subject() { return muted_subject_.native(); }
lv_subject_t* BaseViewModel::screen_off_subject() { return screen_off_subject_.native(); }
lv_subject_t* BaseViewModel::repeat_subject() { return repeat_subject_.native(); }
lv_subject_t* BaseViewModel::shuffle_subject() { return shuffle_subject_.native(); }
lv_subject_t* BaseViewModel::list_version_subject() { return list_version_subject_.native(); }
lv_subject_t* BaseViewModel::selected_subject() { return selected_subject_.native(); }
lv_subject_t* BaseViewModel::home_selected_subject() { return home_selected_subject_.native(); }
lv_subject_t* BaseViewModel::settings_selected_subject() { return settings_selected_subject_.native(); }
lv_subject_t* BaseViewModel::settings_version_subject() { return settings_version_subject_.native(); }
lv_subject_t* BaseViewModel::picker_selected_subject() { return picker_selected_subject_.native(); }
lv_subject_t* BaseViewModel::picker_version_subject() { return picker_version_subject_.native(); }
lv_subject_t* BaseViewModel::playlist_selected_subject() { return playlist_selected_subject_.native(); }
lv_subject_t* BaseViewModel::playlist_version_subject() { return playlist_version_subject_.native(); }
lv_subject_t* BaseViewModel::add_selected_subject() { return add_selected_subject_.native(); }
lv_subject_t* BaseViewModel::add_version_subject() { return add_version_subject_.native(); }
lv_subject_t* BaseViewModel::text_entry_subject() { return text_entry_subject_.native(); }
lv_subject_t* BaseViewModel::favorite_subject() { return favorite_subject_.native(); }
lv_subject_t* BaseViewModel::queue_selected_subject() { return queue_selected_subject_.native(); }
lv_subject_t* BaseViewModel::queue_version_subject() { return queue_version_subject_.native(); }
lv_subject_t* BaseViewModel::toast_subject() { return toast_subject_.native(); }
const std::string& BaseViewModel::toast_message() const { return toast_message_; }
int BaseViewModel::toast_tone() const { return toast_tone_; }

void BaseViewModel::notify(const std::string& message, int tone) {
    toast_message_ = message;
    toast_tone_ = tone;
    toast_subject_.set(toast_subject_.value() + 1);
}

// --- Theme / page ---
bool BaseViewModel::is_dark_mode() const { return model_.dark_mode(); }

void BaseViewModel::set_dark_mode(bool enabled) {
    model_.set_dark_mode(enabled);
    dark_mode_subject_.set(model_.dark_mode());
}

void BaseViewModel::toggle_dark_mode() {
    model_.toggle_dark_mode();
    dark_mode_subject_.set(model_.dark_mode());
}

model::AppPage BaseViewModel::current_page() const { return model_.current_page(); }

void BaseViewModel::show_library_page() {
    model_.set_current_page(model::AppPage::Library);
    current_page_subject_.set(page_to_int(model_.current_page()));
}

void BaseViewModel::show_now_playing_page() {
    // Only a menu page is a valid "back" target. Never record a player sub-view
    // (Queue) or the player/entry flows, or Tab/ESC would trap the user bouncing
    // between Now Playing and that sub-view instead of reaching the library.
    switch (model_.current_page()) {
        case model::AppPage::NowPlaying:
        case model::AppPage::Queue:
        case model::AppPage::AddToPlaylist:
        case model::AppPage::TextEntry:
            break;
        default:
            return_page_ = model_.current_page();
            break;
    }
    model_.set_current_page(model::AppPage::NowPlaying);
    current_page_subject_.set(page_to_int(model_.current_page()));
}

void BaseViewModel::show_home_page() {
    title_subject_.set(model_.app_title());  // clear any leftover folder name in the title bar
    model_.set_current_page(model::AppPage::Home);
    current_page_subject_.set(page_to_int(model_.current_page()));
}

void BaseViewModel::show_settings_page() {
    model_.set_current_page(model::AppPage::Settings);
    current_page_subject_.set(page_to_int(model_.current_page()));
}

void BaseViewModel::show_about_page() {
    model_.set_current_page(model::AppPage::About);
    current_page_subject_.set(page_to_int(model_.current_page()));
}

void BaseViewModel::show_help_page() {
    model_.set_current_page(model::AppPage::Help);
    current_page_subject_.set(page_to_int(model_.current_page()));
}

void BaseViewModel::toggle_now_playing() {
    if (model_.current_page() == model::AppPage::NowPlaying) {
        model_.set_current_page(return_page_);
        current_page_subject_.set(page_to_int(model_.current_page()));
    } else {
        show_now_playing_page();
    }
}

int BaseViewModel::home_count() const {
    return kHomeCount;
}

const char* BaseViewModel::home_label(int index) const {
    if (index < 0 || index >= kHomeCount) {
        return "";
    }
    return kHomeEntries[index].label;
}

void BaseViewModel::home_move(int delta) {
    home_selected_ = std::clamp(home_selected_ + delta, 0, kHomeCount - 1);
    home_selected_subject_.set(home_selected_);
}

void BaseViewModel::home_activate() {
    if (home_selected_ < 0 || home_selected_ >= kHomeCount) {
        return;
    }
    const char* label = kHomeEntries[home_selected_].label;
    if (std::string(label) == "Surprise me") {
        play_surprise();
        return;
    }
    const model::AppPage page = kHomeEntries[home_selected_].page;
    if (page == model::AppPage::Library) {
        open_dir(library_.root(), 0);
        show_library_page();
    } else if (page == model::AppPage::Playlists) {
        open_playlists();
    } else if (page == model::AppPage::Settings) {
        show_settings_page();
    } else if (page == model::AppPage::Help) {
        show_help_page();
    } else if (page == model::AppPage::About) {
        show_about_page();
    }
}

void BaseViewModel::request_quit() { quit_requested_subject_.set(true); }

void BaseViewModel::set_music_root(const std::string& path) {
    if (path.empty()) {
        return;
    }
    configured_music_dir_ = path;
    library_ = model::Library(path);
    open_dir(library_.root(), 0);
}

void BaseViewModel::set_screen_off_seconds(int seconds) {
    screen_off_seconds_ = seconds < 0 ? 0 : seconds;
}

void BaseViewModel::set_brightness(int level) {
    if (level < 1) {
        level = 1;
    }
    if (level > 100) {
        level = 100;
    }
    brightness_ = level;
    platform::set_on_brightness(brightness_);
}

int BaseViewModel::screen_off_seconds() const { return screen_off_seconds_; }
int BaseViewModel::brightness() const { return brightness_; }
const std::string& BaseViewModel::music_root() const { return library_.root(); }
const std::string& BaseViewModel::configured_music_dir() const { return configured_music_dir_; }

int BaseViewModel::settings_count() const { return 4; }

std::string BaseViewModel::settings_text(int index) const {
    switch (index) {
        case 0:
            return std::string("Theme: ") + (model_.dark_mode() ? "Dark" : "Light");
        case 1:
            return std::string("Screen off: ") +
                   (screen_off_seconds_ == 0 ? "Never" : std::to_string(screen_off_seconds_) + "s");
        case 2:
            return std::string("Brightness: ") + std::to_string(brightness_) + "%";
        case 3: {
            std::string dir = library_.root();
            const auto slash = dir.find_last_of('/');
            if (slash != std::string::npos && slash + 1 < dir.size()) {
                dir = dir.substr(slash + 1);
            }
            return std::string("Folder: ") + dir;
        }
        default:
            return "";
    }
}

void BaseViewModel::settings_move(int delta) {
    settings_selected_ = std::clamp(settings_selected_ + delta, 0, settings_count() - 1);
    settings_selected_subject_.set(settings_selected_);
}

void BaseViewModel::settings_adjust(int delta) {
    switch (settings_selected_) {
        case 0:
            toggle_dark_mode();
            break;
        case 1: {
            int idx = 0;
            for (int i = 0; i < kScreenOffCount; ++i) {
                if (kScreenOffOptions[i] == screen_off_seconds_) {
                    idx = i;
                    break;
                }
            }
            idx = std::clamp(idx + (delta > 0 ? 1 : -1), 0, kScreenOffCount - 1);
            screen_off_seconds_ = kScreenOffOptions[idx];
            break;
        }
        case 2:
            set_brightness(brightness_ + (delta > 0 ? 10 : -10));
            break;
        default:
            return;  // folder row is not adjusted with left/right; Enter opens the picker
    }
    settings_version_subject_.set(settings_version_subject_.value() + 1);
}

void BaseViewModel::settings_activate() {
    if (settings_selected_ == 3) {
        open_folder_picker();
    } else {
        settings_adjust(1);
    }
}

// --- Folder picker ---
void BaseViewModel::refresh_picker(const std::string& dir, int select_index) {
    picker_dir_ = dir;
    picker_dirs_.clear();

    std::error_code ec;
    std::vector<std::string> names;
    for (fs::directory_iterator it(dir, fs::directory_options::skip_permission_denied, ec), end;
         it != end; it.increment(ec)) {
        if (ec) {
            break;
        }
        std::error_code is_dir_ec;
        if (!it->is_directory(is_dir_ec) || is_dir_ec) {
            continue;
        }
        const std::string name = it->path().filename().string();
        if (!name.empty() && name.front() == '.') {
            continue;  // skip hidden folders
        }
        names.push_back(name);
    }
    std::sort(names.begin(), names.end(), model::Library::natural_less);
    for (const auto& name : names) {
        picker_dirs_.push_back((fs::path(dir) / name).string());
    }

    const int count = picker_count();
    picker_selected_ = count == 0 ? 0 : std::clamp(select_index, 0, count - 1);
    picker_selected_subject_.set(picker_selected_);
    picker_version_subject_.set(picker_version_subject_.value() + 1);
}

void BaseViewModel::open_folder_picker() {
    refresh_picker(library_.root(), 0);
    model_.set_current_page(model::AppPage::FolderPicker);
    current_page_subject_.set(page_to_int(model_.current_page()));
}

const std::string& BaseViewModel::picker_dir() const { return picker_dir_; }

// Row layout: [0] confirm, [1] parent ("..") when one exists, then sub-folders.
int BaseViewModel::picker_count() const {
    const bool has_parent = fs::path(picker_dir_).has_parent_path() &&
                            fs::path(picker_dir_).parent_path() != picker_dir_;
    return 1 + (has_parent ? 1 : 0) + static_cast<int>(picker_dirs_.size());
}

std::string BaseViewModel::picker_entry_text(int index) const {
    if (index == 0) {
        return std::string(LV_SYMBOL_OK) + " Use this folder";
    }
    const bool has_parent = fs::path(picker_dir_).has_parent_path() &&
                            fs::path(picker_dir_).parent_path() != picker_dir_;
    int subdir_base = 1;
    if (has_parent) {
        if (index == 1) {
            return std::string(LV_SYMBOL_UP) + " ..";
        }
        subdir_base = 2;
    }
    const int dir_index = index - subdir_base;
    if (dir_index < 0 || dir_index >= static_cast<int>(picker_dirs_.size())) {
        return "";
    }
    return std::string(LV_SYMBOL_DIRECTORY) + " " +
           fs::path(picker_dirs_[dir_index]).filename().string();
}

void BaseViewModel::picker_move(int delta) {
    const int count = picker_count();
    if (count == 0) {
        return;
    }
    picker_selected_ = std::clamp(picker_selected_ + delta, 0, count - 1);
    picker_selected_subject_.set(picker_selected_);
}

void BaseViewModel::picker_activate() {
    if (picker_selected_ == 0) {
        // Confirm: adopt this folder as the library root and persist it.
        set_music_root(picker_dir_);
        settings_version_subject_.set(settings_version_subject_.value() + 1);
        show_settings_page();
        return;
    }
    const bool has_parent = fs::path(picker_dir_).has_parent_path() &&
                            fs::path(picker_dir_).parent_path() != picker_dir_;
    int subdir_base = 1;
    if (has_parent) {
        if (picker_selected_ == 1) {
            refresh_picker(fs::path(picker_dir_).parent_path().string(), 0);
            return;
        }
        subdir_base = 2;
    }
    const int dir_index = picker_selected_ - subdir_base;
    if (dir_index >= 0 && dir_index < static_cast<int>(picker_dirs_.size())) {
        refresh_picker(picker_dirs_[dir_index], 0);
    }
}

void BaseViewModel::picker_cancel() { show_settings_page(); }

// --- Library / navigation ---
const std::vector<model::Entry>& BaseViewModel::entries() const { return entries_; }

int BaseViewModel::selected_index() const { return selected_; }

void BaseViewModel::refresh_entries() {
    entries_ = library_.list(current_dir_);
    queue_.clear();
    queue_names_.clear();
    for (const auto& entry : entries_) {
        if (!entry.is_dir) {
            queue_.push_back(entry.path);
            queue_names_.push_back(entry.name);
        }
    }
}

void BaseViewModel::rebuild_play_order() {
    const int n = static_cast<int>(queue_.size());
    play_order_.resize(n);
    for (int i = 0; i < n; ++i) {
        play_order_[i] = i;
    }
    if (shuffle_ && n > 1) {
        std::shuffle(play_order_.begin(), play_order_.end(), rng_);
    }
    // Point order_pos_ at wherever the current track landed (or the start).
    order_pos_ = 0;
    for (int i = 0; i < n; ++i) {
        if (play_order_[i] == queue_index_) {
            order_pos_ = i;
            break;
        }
    }
}

void BaseViewModel::open_dir(const std::string& dir, int select_index) {
    current_dir_ = dir;
    refresh_entries();
    rebuild_play_order();

    const int count = static_cast<int>(entries_.size());
    selected_ = count == 0 ? 0 : std::clamp(select_index, 0, count - 1);
    selected_subject_.set(selected_);

    // Title bar shows the folder name, or the app name at the library root.
    if (current_dir_ == library_.root()) {
        title_subject_.set(model_.app_title());
    } else {
        const std::string name = fs::path(current_dir_).filename().string();
        title_subject_.set(name.empty() ? model_.app_title() : name.c_str());
    }

    list_version_subject_.set(list_version_subject_.value() + 1);
}

void BaseViewModel::move_selection(int delta) {
    const int count = static_cast<int>(entries_.size());
    if (count == 0) {
        return;
    }
    selected_ = std::clamp(selected_ + delta, 0, count - 1);
    selected_subject_.set(selected_);
}

void BaseViewModel::activate_selection() {
    if (entries_.empty() || selected_ < 0 || selected_ >= static_cast<int>(entries_.size())) {
        return;
    }
    const auto& entry = entries_[selected_];
    if (entry.is_dir) {
        open_dir(entry.path, 0);
        return;
    }
    const int num_dirs = static_cast<int>(entries_.size() - queue_.size());
    const int queue_index = selected_ - num_dirs;
    play_queue_index(queue_index);
    show_now_playing_page();
}

void BaseViewModel::go_up() {
    if (current_dir_ == library_.root()) {
        show_home_page();  // at the top of the library, ESC/back returns to the home menu
        return;
    }
    const fs::path parent = fs::path(current_dir_).parent_path();
    if (parent.empty()) {
        show_home_page();
        return;
    }
    open_dir(parent.string(), 0);
}

// --- Playback ---
void BaseViewModel::play_queue_index(int index) {
    if (index < 0 || index >= static_cast<int>(queue_.size())) {
        return;
    }
    queue_index_ = index;
    if (static_cast<int>(play_order_.size()) != static_cast<int>(queue_.size())) {
        rebuild_play_order();
    }
    for (int i = 0; i < static_cast<int>(play_order_.size()); ++i) {
        if (play_order_[i] == index) {
            order_pos_ = i;
            break;
        }
    }
    if (!engine_.load(queue_[index])) {
        now_playing_subject_.set("Cannot open track");
        playing_subject_.set(false);
        return;
    }
    apply_volume();
    engine_.play();

    load_tags_and_cover(queue_[index], queue_names_[index]);
    position_subject_.set(0);
    duration_subject_.set(static_cast<int>(engine_.duration_seconds()));
    playing_subject_.set(true);
    update_favorite_state();
}

void BaseViewModel::toggle_play() {
    if (!engine_.has_track()) {
        if (!queue_.empty()) {
            play_queue_index(queue_index_ < 0 ? 0 : queue_index_);
        }
        return;
    }
    engine_.toggle();
    playing_subject_.set(engine_.is_playing());
}

void BaseViewModel::next_track() {
    if (queue_.empty()) {
        return;
    }
    int pos = order_pos_ + 1;
    if (pos >= static_cast<int>(play_order_.size())) {
        if (repeat_mode_ == 1) {  // repeat all: wrap to the start of the order
            pos = 0;
        } else {                  // off / one: stop at the end of the folder
            engine_.stop();
            playing_subject_.set(false);
            return;
        }
    }
    play_queue_index(play_order_[pos]);
}

void BaseViewModel::prev_track() {
    if (queue_.empty()) {
        return;
    }
    // Within the first 3 seconds go to the previous track, otherwise restart.
    if (engine_.position_seconds() > 3.0 || order_pos_ <= 0) {
        engine_.seek_seconds(0);
        position_subject_.set(0);
        return;
    }
    play_queue_index(play_order_[order_pos_ - 1]);
}

void BaseViewModel::cycle_repeat() {
    repeat_mode_ = (repeat_mode_ + 1) % 3;
    repeat_subject_.set(repeat_mode_);
}

void BaseViewModel::toggle_shuffle() {
    shuffle_ = !shuffle_;
    shuffle_subject_.set(shuffle_);
    rebuild_play_order();  // keeps the current track, re-orders the rest
}

int BaseViewModel::repeat_mode() const { return repeat_mode_; }
bool BaseViewModel::shuffle() const { return shuffle_; }

void BaseViewModel::play_surprise() {
    // Collect every playable file under the library root, then pick one.
    std::vector<std::string> all;
    std::error_code ec;
    for (fs::recursive_directory_iterator it(library_.root(),
                                             fs::directory_options::skip_permission_denied, ec), end;
         it != end; it.increment(ec)) {
        if (ec) {
            break;
        }
        std::error_code fe;
        if (it->is_regular_file(fe) && !fe && model::Library::is_audio(it->path().string())) {
            all.push_back(it->path().string());
        }
    }
    if (all.empty()) {
        return;
    }
    std::uniform_int_distribution<std::size_t> dist(0, all.size() - 1);
    const std::string pick = all[dist(rng_)];

    // Open its folder as the queue so the album keeps playing afterwards.
    open_dir(fs::path(pick).parent_path().string(), 0);
    int idx = 0;
    for (int i = 0; i < static_cast<int>(queue_.size()); ++i) {
        if (queue_[i] == pick) {
            idx = i;
            break;
        }
    }
    play_queue_index(idx);
    show_now_playing_page();
}

// --- Playlists & favorites (Phase C) ---
void BaseViewModel::play_track_list(const std::vector<std::string>& paths, const std::string& title) {
    if (paths.empty()) {
        return;
    }
    current_dir_.clear();   // not a folder-backed queue
    entries_.clear();
    queue_ = paths;
    queue_names_.clear();
    for (const auto& p : paths) {
        queue_names_.push_back(fs::path(p).filename().string());
    }
    queue_index_ = -1;
    rebuild_play_order();
    title_subject_.set(title.c_str());
    play_queue_index(0);
    show_now_playing_page();
}

std::vector<std::string> BaseViewModel::collect_library_selection() const {
    std::vector<std::string> out;
    if (entries_.empty() || selected_ < 0 || selected_ >= static_cast<int>(entries_.size())) {
        return out;
    }
    const auto& entry = entries_[selected_];
    if (entry.is_dir) {
        for (const auto& e : library_.list(entry.path)) {
            if (!e.is_dir) {
                out.push_back(e.path);
            }
        }
    } else {
        out.push_back(entry.path);
    }
    return out;
}

void BaseViewModel::update_favorite_state() {
    const bool fav = queue_index_ >= 0 && queue_index_ < static_cast<int>(queue_.size()) &&
                     playlists_.contains(model::kFavoritesName, queue_[queue_index_]);
    favorite_subject_.set(fav);
}

void BaseViewModel::open_playlists() {
    playlists_.reload();
    title_subject_.set("Playlists");
    playlist_selected_ = 0;
    playlist_selected_subject_.set(0);
    playlist_version_subject_.set(playlist_version_subject_.value() + 1);
    model_.set_current_page(model::AppPage::Playlists);
    current_page_subject_.set(page_to_int(model_.current_page()));
}

int BaseViewModel::playlist_count() const {
    return static_cast<int>(playlists_.all().size());
}

std::string BaseViewModel::playlist_label(int index) const {
    const auto& all = playlists_.all();
    if (index < 0 || index >= static_cast<int>(all.size())) {
        return "";
    }
    return all[index].name + " (" + std::to_string(all[index].tracks.size()) + ")";
}

void BaseViewModel::playlist_move(int delta) {
    const int count = playlist_count();
    if (count == 0) {
        return;
    }
    playlist_selected_ = std::clamp(playlist_selected_ + delta, 0, count - 1);
    playlist_selected_subject_.set(playlist_selected_);
}

void BaseViewModel::playlist_activate() {
    const auto& all = playlists_.all();
    if (playlist_selected_ < 0 || playlist_selected_ >= static_cast<int>(all.size())) {
        return;
    }
    const auto& pl = all[playlist_selected_];
    std::vector<std::string> tracks;
    for (const auto& t : pl.tracks) {
        std::error_code ec;
        if (fs::is_regular_file(t, ec)) {
            tracks.push_back(t);
        }
    }
    return_page_ = model::AppPage::Playlists;
    play_track_list(tracks, pl.name);
}

void BaseViewModel::playlist_back() { show_home_page(); }

void BaseViewModel::toggle_favorite() {
    if (queue_index_ < 0 || queue_index_ >= static_cast<int>(queue_.size())) {
        notify("Nothing playing", 2);
        return;
    }
    bool added = false;
    playlists_.toggle_track(model::kFavoritesName, queue_[queue_index_], added);
    favorite_subject_.set(added);
    notify(added ? LV_SYMBOL_OK " Added to Favorites" : "Removed from Favorites", added ? 1 : 0);
}

bool BaseViewModel::is_favorite() const { return favorite_subject_.value(); }

void BaseViewModel::open_queue() {
    if (queue_.empty()) {
        notify("Nothing playing", 2);
        return;
    }
    title_subject_.set("Up Next");
    // Start on the track playing now so the context is clear.
    queue_selected_ = (order_pos_ >= 0 && order_pos_ < static_cast<int>(play_order_.size()))
                          ? order_pos_
                          : 0;
    queue_selected_subject_.set(queue_selected_);
    queue_version_subject_.set(queue_version_subject_.value() + 1);
    model_.set_current_page(model::AppPage::Queue);
    current_page_subject_.set(page_to_int(model_.current_page()));
}

int BaseViewModel::queue_count() const { return static_cast<int>(play_order_.size()); }

std::string BaseViewModel::queue_label(int pos) const {
    if (pos < 0 || pos >= static_cast<int>(play_order_.size())) {
        return "";
    }
    const int idx = play_order_[pos];
    if (idx < 0 || idx >= static_cast<int>(queue_names_.size())) {
        return "";
    }
    return queue_names_[idx];
}

bool BaseViewModel::queue_is_current(int pos) const { return pos == order_pos_; }

void BaseViewModel::queue_move(int delta) {
    const int count = queue_count();
    if (count == 0) {
        return;
    }
    queue_selected_ = std::clamp(queue_selected_ + delta, 0, count - 1);
    queue_selected_subject_.set(queue_selected_);
}

void BaseViewModel::queue_activate() {
    if (queue_selected_ < 0 || queue_selected_ >= static_cast<int>(play_order_.size())) {
        return;
    }
    play_queue_index(play_order_[queue_selected_]);
    return_to_now_playing();
}

void BaseViewModel::queue_back() { return_to_now_playing(); }

void BaseViewModel::return_to_now_playing() {
    // Queue is a sub-view of Now Playing, so go straight there WITHOUT running
    // show_now_playing_page() (which would record Queue as return_page_ and trap
    // the user bouncing between Now Playing and Queue).
    model_.set_current_page(model::AppPage::NowPlaying);
    current_page_subject_.set(page_to_int(model_.current_page()));
}

void BaseViewModel::open_add_to_playlist(std::vector<std::string> paths, model::AppPage return_page) {
    if (paths.empty()) {
        return;
    }
    pending_add_paths_ = std::move(paths);
    add_return_page_ = return_page;
    playlists_.reload();
    add_selected_ = 0;
    add_selected_subject_.set(0);
    add_version_subject_.set(add_version_subject_.value() + 1);
    model_.set_current_page(model::AppPage::AddToPlaylist);
    current_page_subject_.set(page_to_int(model_.current_page()));
}

void BaseViewModel::add_from_library() {
    open_add_to_playlist(collect_library_selection(), model::AppPage::Library);
}

void BaseViewModel::add_current_track() {
    if (queue_index_ < 0 || queue_index_ >= static_cast<int>(queue_.size())) {
        return;
    }
    open_add_to_playlist({queue_[queue_index_]}, model::AppPage::NowPlaying);
}

int BaseViewModel::add_count() const {
    return 1 + static_cast<int>(playlists_.all().size());  // row 0 = "+ New playlist"
}

std::string BaseViewModel::add_label(int index) const {
    if (index == 0) {
        return std::string(LV_SYMBOL_PLUS) + " New playlist";
    }
    const auto& all = playlists_.all();
    const int i = index - 1;
    if (i < 0 || i >= static_cast<int>(all.size())) {
        return "";
    }
    return all[i].name;
}

void BaseViewModel::add_move(int delta) {
    const int count = add_count();
    add_selected_ = std::clamp(add_selected_ + delta, 0, count - 1);
    add_selected_subject_.set(add_selected_);
}

void BaseViewModel::add_activate() {
    if (add_selected_ == 0) {
        // New playlist: go type a name (pending paths are kept).
        text_buffer_.clear();
        text_entry_subject_.set("");
        model_.set_current_page(model::AppPage::TextEntry);
        current_page_subject_.set(page_to_int(model_.current_page()));
        return;
    }
    const auto& all = playlists_.all();
    const int i = add_selected_ - 1;
    if (i >= 0 && i < static_cast<int>(all.size())) {
        const std::string name = all[i].name;
        const int added = playlists_.add_tracks(name, pending_add_paths_);
        update_favorite_state();
        if (added > 0) {
            notify(LV_SYMBOL_OK " " + std::to_string(added) +
                       (added == 1 ? " track -> " : " tracks -> ") + name,
                   1);
        } else {
            notify("Already in " + name, 2);
        }
    }
    model_.set_current_page(add_return_page_);
    current_page_subject_.set(page_to_int(model_.current_page()));
}

void BaseViewModel::add_back() {
    model_.set_current_page(add_return_page_);
    current_page_subject_.set(page_to_int(model_.current_page()));
}

const std::string& BaseViewModel::text_entry_value() const { return text_buffer_; }

void BaseViewModel::text_entry_char(char c) {
    if (text_buffer_.size() < 48) {
        text_buffer_.push_back(c);
        text_entry_subject_.set(text_buffer_.c_str());
    }
}

void BaseViewModel::text_entry_backspace() {
    if (!text_buffer_.empty()) {
        text_buffer_.pop_back();
        text_entry_subject_.set(text_buffer_.c_str());
    }
}

void BaseViewModel::text_entry_confirm() {
    if (text_buffer_.empty()) {
        return;
    }
    playlists_.create(text_buffer_);
    const int added = playlists_.add_tracks(text_buffer_, pending_add_paths_);
    update_favorite_state();
    notify(LV_SYMBOL_OK " Created " + text_buffer_ + " (" + std::to_string(added) + ")", 1);
    model_.set_current_page(add_return_page_);
    current_page_subject_.set(page_to_int(model_.current_page()));
}

void BaseViewModel::text_entry_cancel() {
    model_.set_current_page(model::AppPage::AddToPlaylist);
    current_page_subject_.set(page_to_int(model_.current_page()));
}

void BaseViewModel::seek_relative(int seconds) {
    if (!engine_.has_track()) {
        return;
    }
    double target = engine_.position_seconds() + seconds;
    if (target < 0.0) {
        target = 0.0;
    }
    engine_.seek_seconds(target);
    position_subject_.set(static_cast<int>(target));
}

void BaseViewModel::apply_volume() {
    const int effective = muted_subject_.value() ? 0 : volume_pct_;
    engine_.set_volume(static_cast<float>(effective) / 100.0F);
}

void BaseViewModel::volume_up() {
    muted_subject_.set(false);
    volume_pct_ = std::min(100, volume_pct_ + kVolumeStep);
    volume_subject_.set(volume_pct_);
    apply_volume();
}

void BaseViewModel::volume_down() {
    muted_subject_.set(false);
    volume_pct_ = std::max(0, volume_pct_ - kVolumeStep);
    volume_subject_.set(volume_pct_);
    apply_volume();
}

void BaseViewModel::toggle_mute() {
    muted_subject_.set(!muted_subject_.value());
    apply_volume();
}

const lv_image_dsc_t* BaseViewModel::cover_image() const {
    return has_cover_ ? &cover_dsc_ : nullptr;
}

void BaseViewModel::load_tags_and_cover(const std::string& path, const std::string& name) {
    const model::TrackTags tags = model::read_tags(path);

    // Display title: the tag's title, or the filename without its extension.
    std::string title = tags.title;
    if (title.empty()) {
        title = name;
        const auto dot = title.find_last_of('.');
        if (dot != std::string::npos) {
            title = title.substr(0, dot);
        }
    }
    now_playing_subject_.set(title.c_str());
    artist_subject_.set(tags.artist.c_str());
    album_subject_.set(tags.album.c_str());

    // Cover art, in order of preference: embedded art, then a folder image next
    // to the track, then the Zerotrola logo. Falls back to a placeholder icon
    // (has_cover_ stays false) only if even the logo cannot be loaded.
    has_cover_ = false;
    cover_pixels_.clear();

    bool ok = !tags.cover.empty() && decode_cover(tags.cover.data(), tags.cover.size());

    if (!ok) {
        const fs::path dir = fs::path(path).parent_path();
        for (const char* file_name :
             {"folder.jpg", "cover.jpg", "folder.png", "cover.png", "Folder.jpg", "Cover.jpg"}) {
            const std::vector<uint8_t> bytes = read_file((dir / file_name).string());
            if (!bytes.empty() && decode_cover(bytes.data(), bytes.size())) {
                ok = true;
                break;
            }
        }
    }

    if (!ok && !logo_cover_path_.empty()) {
        const std::vector<uint8_t> bytes = read_file(logo_cover_path_);
        if (!bytes.empty()) {
            decode_cover(bytes.data(), bytes.size());
        }
    }

    cover_version_subject_.set(cover_version_subject_.value() + 1);
}

void BaseViewModel::set_logo_cover_path(std::string path) {
    logo_cover_path_ = std::move(path);
}

bool BaseViewModel::decode_cover(const uint8_t* data, std::size_t len) {
    if (decode_image(data, len, 118, cover_pixels_, cover_dsc_)) {
        has_cover_ = true;
        return true;
    }
    return false;
}

const lv_image_dsc_t* BaseViewModel::logo_image() {
    if (!logo_loaded_) {
        logo_loaded_ = true;
        if (!logo_cover_path_.empty()) {
            const std::vector<uint8_t> bytes = read_file(logo_cover_path_);
            if (!bytes.empty()) {
                logo_ok_ = decode_image(bytes.data(), bytes.size(), 86, logo_pixels_, logo_dsc_);
            }
        }
    }
    return logo_ok_ ? &logo_dsc_ : nullptr;
}

// --- Screen power ---
void BaseViewModel::set_screen_off(bool off) {
    if (screen_off_subject_.value() == off) {
        return;
    }
    screen_off_subject_.set(off);
    platform::set_screen_on(!off);
}

bool BaseViewModel::is_screen_off() const {
    return screen_off_subject_.value();
}

void BaseViewModel::toggle_screen() {
    set_screen_off(!screen_off_subject_.value());
}

void BaseViewModel::note_activity() {
    last_activity_tick_ = lv_tick_get();
    if (screen_off_subject_.value()) {
        set_screen_off(false);
    }
}

void BaseViewModel::tick() {
    if (engine_.has_track()) {
        position_subject_.set(static_cast<int>(engine_.position_seconds()));
        if (duration_subject_.value() <= 0) {
            const int duration = static_cast<int>(engine_.duration_seconds());
            if (duration > 0) {
                duration_subject_.set(duration);
            }
        }
        const bool playing = engine_.is_playing();
        if (playing_subject_.value() != playing) {
            playing_subject_.set(playing);
        }
        if (engine_.finished()) {
            if (repeat_mode_ == 2) {  // repeat one: replay the same track
                play_queue_index(queue_index_);
            } else {
                next_track();
            }
        }
    }

    const bool playing = playing_subject_.value();
    if (playing && screen_off_seconds_ > 0 && !screen_off_subject_.value() &&
        lv_tick_elaps(last_activity_tick_) > static_cast<uint32_t>(screen_off_seconds_) * 1000u) {
        set_screen_off(true);
    }
}

std::string BaseViewModel::resolve_root() const {
    return default_music_root();
}

} // namespace viewmodel
