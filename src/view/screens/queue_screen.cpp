/*
 * SPDX-FileCopyrightText: 2026 Julio Mauro
 *
 * SPDX-License-Identifier: MIT
 */

#include "queue_screen.h"

#include "asset_manager.h"
#include "menu_row.h"
#include "theme.h"

namespace screen {

QueueScreen::QueueScreen(viewmodel::BaseViewModel& view_model, app::AssetManager& assets)
    : BaseScreen(view_model, assets) {
    init();
}

void QueueScreen::build_content(lv_obj_t* content) {
    list_ = lv_obj_create(content);
    lv_obj_remove_style_all(list_);
    lv_obj_set_size(list_, LV_PCT(100), LV_PCT(100));
    lv_obj_set_flex_flow(list_, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_all(list_, 5, 0);
    lv_obj_set_style_pad_row(list_, 3, 0);
    lv_obj_set_scroll_dir(list_, LV_DIR_VER);
    lv_obj_set_scrollbar_mode(list_, LV_SCROLLBAR_MODE_ACTIVE);

    rebuild_rows();
    lv_subject_add_observer_obj(view_model().queue_version_subject(), rebuild_cb, list_, this);
    lv_subject_add_observer_obj(view_model().queue_selected_subject(), highlight_cb, list_, this);
}

void QueueScreen::rebuild_rows() {
    const auto colors = view::palette(view_model().is_dark_mode());
    lv_obj_clean(list_);
    rows_.clear();

    const lv_font_t* font = assets().load_standard_font(16);
    const lv_font_t* row_font = font ? font : &lv_font_montserrat_16;
    const int count = view_model().queue_count();
    for (int i = 0; i < count; ++i) {
        // The track playing now gets a play glyph; everything else a note.
        const char* icon = view_model().queue_is_current(i) ? LV_SYMBOL_PLAY : LV_SYMBOL_AUDIO;
        auto* row = view::widgets::make_menu_row(
            list_, row_font, colors, icon, view_model().queue_label(i).c_str());
        rows_.push_back(row);
    }
    refresh_highlight();
}

void QueueScreen::refresh_highlight() {
    const auto colors = view::palette(view_model().is_dark_mode());
    const int selected = lv_subject_get_int(view_model().queue_selected_subject());
    for (int i = 0; i < static_cast<int>(rows_.size()); ++i) {
        view::widgets::set_menu_row_selected(rows_[i], i == selected, colors);
    }
    if (selected >= 0 && selected < static_cast<int>(rows_.size())) {
        lv_obj_scroll_to_view(rows_[selected], LV_ANIM_ON);
    }
}

void QueueScreen::rebuild_cb(lv_observer_t* observer, lv_subject_t* subject) {
    LV_UNUSED(subject);
    auto* self = static_cast<QueueScreen*>(lv_observer_get_user_data(observer));
    if (self) {
        self->rebuild_rows();
    }
}

void QueueScreen::highlight_cb(lv_observer_t* observer, lv_subject_t* subject) {
    LV_UNUSED(subject);
    auto* self = static_cast<QueueScreen*>(lv_observer_get_user_data(observer));
    if (self) {
        self->refresh_highlight();
    }
}

} // namespace screen
