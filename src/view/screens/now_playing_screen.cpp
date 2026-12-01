/*
 * SPDX-FileCopyrightText: 2026 Julio Mauro
 *
 * SPDX-License-Identifier: MIT
 */

#include "now_playing_screen.h"

#include "asset_manager.h"
#include "theme.h"

#include "src/misc/cache/instance/lv_image_cache.h"

#include <cstdio>
#include <string>

namespace screen {
namespace {

std::string mmss(int seconds) {
    if (seconds < 0) {
        seconds = 0;
    }
    char buffer[16];
    std::snprintf(buffer, sizeof(buffer), "%d:%02d", seconds / 60, seconds % 60);
    return buffer;
}

void set_hidden(lv_obj_t* obj, bool hidden) {
    if (hidden) {
        lv_obj_add_flag(obj, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_remove_flag(obj, LV_OBJ_FLAG_HIDDEN);
    }
}

}  // namespace

NowPlayingScreen::NowPlayingScreen(viewmodel::BaseViewModel& view_model, app::AssetManager& assets)
    : BaseScreen(view_model, assets) {
    init();
}

void NowPlayingScreen::build_content(lv_obj_t* content) {
    const auto colors = view::palette(view_model().is_dark_mode());

    auto* row = lv_obj_create(content);
    lv_obj_remove_style_all(row);
    lv_obj_set_size(row, LV_PCT(100), LV_PCT(100));
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_all(row, 10, 0);
    lv_obj_set_style_pad_column(row, 12, 0);
    lv_obj_clear_flag(row, LV_OBJ_FLAG_SCROLLABLE);

    // --- Cover art box (left) ---
    art_box_ = lv_obj_create(row);
    lv_obj_remove_style_all(art_box_);
    lv_obj_set_size(art_box_, 118, 118);
    lv_obj_set_style_radius(art_box_, 6, 0);
    lv_obj_set_style_clip_corner(art_box_, true, 0);
    lv_obj_set_style_bg_opa(art_box_, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(art_box_, colors.button, 0);
    lv_obj_set_style_border_width(art_box_, 1, 0);
    lv_obj_set_style_border_color(art_box_, colors.border, 0);
    lv_obj_clear_flag(art_box_, LV_OBJ_FLAG_SCROLLABLE);

    placeholder_ = lv_label_create(art_box_);
    lv_label_set_text(placeholder_, LV_SYMBOL_AUDIO);
    lv_obj_set_style_text_font(placeholder_, &lv_font_montserrat_28, 0);
    lv_obj_set_style_text_color(placeholder_, colors.text_disabled, 0);
    lv_obj_center(placeholder_);

    cover_img_ = lv_image_create(art_box_);
    lv_obj_center(cover_img_);
    lv_obj_add_flag(cover_img_, LV_OBJ_FLAG_HIDDEN);

    // --- Info column (right) ---
    auto* col = lv_obj_create(row);
    lv_obj_remove_style_all(col);
    lv_obj_set_height(col, LV_PCT(100));
    lv_obj_set_flex_grow(col, 1);
    lv_obj_set_style_min_width(col, 0, 0);
    lv_obj_set_flex_flow(col, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(col, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    lv_obj_set_style_pad_row(col, 7, 0);
    lv_obj_clear_flag(col, LV_OBJ_FLAG_SCROLLABLE);

    title_label_ = lv_label_create(col);
    lv_label_bind_text(title_label_, view_model().now_playing_subject(), nullptr);
    lv_label_set_long_mode(title_label_, LV_LABEL_LONG_SCROLL_CIRCULAR);
    lv_obj_set_width(title_label_, LV_PCT(100));
    const lv_font_t* title_font = assets().load_standard_font(18);
    lv_obj_set_style_text_font(title_label_, title_font ? title_font : &lv_font_montserrat_18, 0);
    lv_obj_set_style_text_color(title_label_, colors.text, 0);

    meta_label_ = lv_label_create(col);
    lv_label_set_long_mode(meta_label_, LV_LABEL_LONG_SCROLL_CIRCULAR);
    lv_obj_set_width(meta_label_, LV_PCT(100));
    const lv_font_t* small_font = assets().load_standard_font(13, app::StandardFontWeight::Regular);
    lv_obj_set_style_text_font(meta_label_, small_font ? small_font : &lv_font_montserrat_12, 0);
    lv_obj_set_height(meta_label_, lv_font_get_line_height(small_font ? small_font : &lv_font_montserrat_12));
    lv_obj_set_style_text_color(meta_label_, colors.text_secondary, 0);

    bar_ = lv_bar_create(col);
    lv_obj_set_size(bar_, LV_PCT(100), 6);
    lv_bar_set_range(bar_, 0, 1);
    lv_bar_set_value(bar_, 0, LV_ANIM_OFF);
    lv_obj_set_style_bg_color(bar_, colors.border, LV_PART_MAIN);
    lv_obj_set_style_bg_color(bar_, colors.primary, LV_PART_INDICATOR);

    time_label_ = lv_label_create(col);
    lv_obj_set_style_text_font(time_label_, small_font ? small_font : &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(time_label_, colors.text_secondary, 0);

    state_label_ = lv_label_create(col);
    lv_obj_set_style_text_font(state_label_, small_font ? small_font : &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(state_label_, colors.primary, 0);

    update_meta();
    update_cover();
    update_progress();
    update_state();

    lv_subject_add_observer_obj(view_model().position_subject(), progress_cb, title_label_, this);
    lv_subject_add_observer_obj(view_model().duration_subject(), progress_cb, title_label_, this);
    lv_subject_add_observer_obj(view_model().playing_subject(), state_cb, title_label_, this);
    lv_subject_add_observer_obj(view_model().volume_subject(), state_cb, title_label_, this);
    lv_subject_add_observer_obj(view_model().muted_subject(), state_cb, title_label_, this);
    lv_subject_add_observer_obj(view_model().repeat_subject(), state_cb, title_label_, this);
    lv_subject_add_observer_obj(view_model().shuffle_subject(), state_cb, title_label_, this);
    lv_subject_add_observer_obj(view_model().favorite_subject(), state_cb, title_label_, this);
    lv_subject_add_observer_obj(view_model().artist_subject(), meta_cb, title_label_, this);
    lv_subject_add_observer_obj(view_model().album_subject(), meta_cb, title_label_, this);
    lv_subject_add_observer_obj(view_model().cover_version_subject(), cover_cb, title_label_, this);
}

void NowPlayingScreen::update_progress() {
    const int position = lv_subject_get_int(view_model().position_subject());
    const int duration = lv_subject_get_int(view_model().duration_subject());

    lv_bar_set_range(bar_, 0, duration > 0 ? duration : 1);
    lv_bar_set_value(bar_, position, LV_ANIM_OFF);

    const std::string text = mmss(position) + " / " + mmss(duration);
    lv_label_set_text(time_label_, text.c_str());
}

void NowPlayingScreen::update_state() {
    const bool playing = lv_subject_get_int(view_model().playing_subject()) != 0;
    const bool muted = lv_subject_get_int(view_model().muted_subject()) != 0;
    const int volume = lv_subject_get_int(view_model().volume_subject());

    std::string text = playing ? LV_SYMBOL_PLAY : LV_SYMBOL_PAUSE;
    text += "    ";
    if (muted) {
        text += std::string(LV_SYMBOL_MUTE) + " muted";
    } else {
        char vol[16];
        std::snprintf(vol, sizeof(vol), "%s %d%%", LV_SYMBOL_VOLUME_MAX, volume);
        text += vol;
    }

    const int repeat = lv_subject_get_int(view_model().repeat_subject());
    const bool shuffle = lv_subject_get_int(view_model().shuffle_subject()) != 0;
    if (repeat == 1) {
        text += std::string("   ") + LV_SYMBOL_LOOP;
    } else if (repeat == 2) {
        text += std::string("   ") + LV_SYMBOL_LOOP + "1";
    }
    if (shuffle) {
        text += std::string("   ") + LV_SYMBOL_SHUFFLE;
    }
    if (lv_subject_get_int(view_model().favorite_subject()) != 0) {
        text += "   " LV_SYMBOL_OK " Fav";
    }

    lv_label_set_text(state_label_, text.c_str());
}

void NowPlayingScreen::update_meta() {
    const char* artist = lv_subject_get_string(view_model().artist_subject());
    const char* album = lv_subject_get_string(view_model().album_subject());

    std::string text;
    if (artist != nullptr && artist[0] != '\0') {
        text = artist;
    }
    if (album != nullptr && album[0] != '\0') {
        if (!text.empty()) {
            text += " - ";
        }
        text += album;
    }
    lv_label_set_text(meta_label_, text.c_str());
}

void NowPlayingScreen::update_cover() {
    const lv_image_dsc_t* dsc = view_model().cover_image();
    if (dsc != nullptr) {
        lv_image_cache_drop(dsc);  // buffer is reused per track; drop any stale cached decode
        lv_image_set_src(cover_img_, dsc);
        set_hidden(cover_img_, false);
        set_hidden(placeholder_, true);
        lv_obj_invalidate(cover_img_);
    } else {
        set_hidden(cover_img_, true);
        set_hidden(placeholder_, false);
    }
}

void NowPlayingScreen::progress_cb(lv_observer_t* observer, lv_subject_t* subject) {
    LV_UNUSED(subject);
    auto* self = static_cast<NowPlayingScreen*>(lv_observer_get_user_data(observer));
    if (self) {
        self->update_progress();
    }
}

void NowPlayingScreen::state_cb(lv_observer_t* observer, lv_subject_t* subject) {
    LV_UNUSED(subject);
    auto* self = static_cast<NowPlayingScreen*>(lv_observer_get_user_data(observer));
    if (self) {
        self->update_state();
    }
}

void NowPlayingScreen::meta_cb(lv_observer_t* observer, lv_subject_t* subject) {
    LV_UNUSED(subject);
    auto* self = static_cast<NowPlayingScreen*>(lv_observer_get_user_data(observer));
    if (self) {
        self->update_meta();
    }
}

void NowPlayingScreen::cover_cb(lv_observer_t* observer, lv_subject_t* subject) {
    LV_UNUSED(subject);
    auto* self = static_cast<NowPlayingScreen*>(lv_observer_get_user_data(observer));
    if (self) {
        self->update_cover();
    }
}

} // namespace screen
