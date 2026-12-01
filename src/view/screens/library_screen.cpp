/*
 * SPDX-FileCopyrightText: 2026 Julio Mauro
 *
 * SPDX-License-Identifier: MIT
 */

#include "library_screen.h"

#include "asset_manager.h"
#include "theme.h"

#include <string>

namespace screen {

LibraryScreen::LibraryScreen(viewmodel::BaseViewModel& view_model, app::AssetManager& assets)
    : BaseScreen(view_model, assets) {
    init();
}

void LibraryScreen::build_content(lv_obj_t* content) {
    row_font_ = assets().load_standard_font(14, app::StandardFontWeight::Regular);

    list_ = lv_obj_create(content);
    lv_obj_remove_style_all(list_);
    lv_obj_set_size(list_, LV_PCT(100), LV_PCT(100));
    lv_obj_set_flex_flow(list_, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_all(list_, 4, 0);
    lv_obj_set_style_pad_row(list_, 2, 0);
    lv_obj_set_scroll_dir(list_, LV_DIR_VER);
    lv_obj_set_scrollbar_mode(list_, LV_SCROLLBAR_MODE_ACTIVE);

    rebuild_list();

    lv_subject_add_observer_obj(view_model().list_version_subject(), list_changed_cb, list_, this);
    lv_subject_add_observer_obj(view_model().selected_subject(), selection_changed_cb, list_, this);
}

void LibraryScreen::rebuild_list() {
    if (!list_) {
        return;
    }
    lv_obj_clean(list_);
    rows_.clear();

    const auto& entries = view_model().entries();
    const auto colors = view::palette(view_model().is_dark_mode());

    if (entries.empty()) {
        auto* empty = lv_label_create(list_);
        lv_label_set_text(empty, "Empty folder");
        lv_obj_set_style_text_font(empty, row_font_ ? row_font_ : &lv_font_montserrat_14, 0);
        lv_obj_set_style_text_color(empty, colors.text_disabled, 0);
        return;
    }

    rows_.reserve(entries.size());
    for (const auto& entry : entries) {
        auto* row = lv_label_create(list_);
        const std::string icon = entry.is_dir ? LV_SYMBOL_DIRECTORY : LV_SYMBOL_AUDIO;
        lv_label_set_text(row, (icon + "  " + entry.name).c_str());
        lv_label_set_long_mode(row, LV_LABEL_LONG_DOT);
        lv_obj_set_width(row, LV_PCT(100));
        lv_obj_set_style_text_font(row, row_font_ ? row_font_ : &lv_font_montserrat_14, 0);
        lv_obj_set_style_text_color(row, colors.text, 0);
        lv_obj_set_style_pad_ver(row, 2, 0);
        lv_obj_set_style_pad_hor(row, 4, 0);
        lv_obj_set_style_radius(row, 4, 0);
        lv_obj_set_style_bg_color(row, colors.primary, 0);
        lv_obj_set_style_bg_opa(row, LV_OPA_TRANSP, 0);
        rows_.push_back(row);
    }

    update_highlight();
}

void LibraryScreen::update_highlight() {
    if (rows_.empty()) {
        return;
    }
    const int selected = view_model().selected_index();
    for (int i = 0; i < static_cast<int>(rows_.size()); ++i) {
        lv_obj_set_style_bg_opa(rows_[i], i == selected ? LV_OPA_40 : LV_OPA_TRANSP, 0);
    }
    if (selected >= 0 && selected < static_cast<int>(rows_.size())) {
        lv_obj_scroll_to_view(rows_[selected], LV_ANIM_ON);
    }
}

void LibraryScreen::list_changed_cb(lv_observer_t* observer, lv_subject_t* subject) {
    LV_UNUSED(subject);
    auto* self = static_cast<LibraryScreen*>(lv_observer_get_user_data(observer));
    if (self) {
        self->rebuild_list();
    }
}

void LibraryScreen::selection_changed_cb(lv_observer_t* observer, lv_subject_t* subject) {
    LV_UNUSED(subject);
    auto* self = static_cast<LibraryScreen*>(lv_observer_get_user_data(observer));
    if (self) {
        self->update_highlight();
    }
}

} // namespace screen
