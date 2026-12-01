/*
 * SPDX-FileCopyrightText: 2026 Julio Mauro
 *
 * SPDX-License-Identifier: MIT
 */

#include "folder_picker_screen.h"

#include "asset_manager.h"
#include "theme.h"

namespace screen {

FolderPickerScreen::FolderPickerScreen(viewmodel::BaseViewModel& view_model, app::AssetManager& assets)
    : BaseScreen(view_model, assets) {
    init();
}

void FolderPickerScreen::build_content(lv_obj_t* content) {
    const auto colors = view::palette(view_model().is_dark_mode());

    auto* column = lv_obj_create(content);
    lv_obj_remove_style_all(column);
    lv_obj_set_size(column, LV_PCT(100), LV_PCT(100));
    lv_obj_set_flex_flow(column, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_all(column, 8, 0);
    lv_obj_set_style_pad_row(column, 4, 0);
    lv_obj_clear_flag(column, LV_OBJ_FLAG_SCROLLABLE);

    path_label_ = lv_label_create(column);
    lv_label_set_long_mode(path_label_, LV_LABEL_LONG_SCROLL_CIRCULAR);
    lv_obj_set_width(path_label_, LV_PCT(100));
    const lv_font_t* path_font = assets().load_standard_font(11, app::StandardFontWeight::Regular);
    lv_obj_set_style_text_font(path_label_, path_font ? path_font : &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(path_label_, colors.text_secondary, 0);

    list_ = lv_obj_create(column);
    lv_obj_remove_style_all(list_);
    lv_obj_set_width(list_, LV_PCT(100));
    lv_obj_set_flex_grow(list_, 1);
    lv_obj_set_flex_flow(list_, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(list_, 3, 0);
    lv_obj_set_scroll_dir(list_, LV_DIR_VER);
    lv_obj_set_scrollbar_mode(list_, LV_SCROLLBAR_MODE_ACTIVE);

    rebuild_rows();
    lv_subject_add_observer_obj(view_model().picker_version_subject(), rebuild_cb, list_, this);
    lv_subject_add_observer_obj(view_model().picker_selected_subject(), highlight_cb, list_, this);
}

void FolderPickerScreen::rebuild_rows() {
    const auto colors = view::palette(view_model().is_dark_mode());

    lv_label_set_text(path_label_, view_model().picker_dir().c_str());

    lv_obj_clean(list_);
    rows_.clear();

    const lv_font_t* font = assets().load_standard_font(14, app::StandardFontWeight::Regular);
    const int count = view_model().picker_count();
    for (int i = 0; i < count; ++i) {
        auto* row = lv_label_create(list_);
        lv_label_set_text(row, view_model().picker_entry_text(i).c_str());
        lv_label_set_long_mode(row, LV_LABEL_LONG_DOT);
        lv_obj_set_width(row, LV_PCT(100));
        lv_obj_set_style_text_font(row, font ? font : &lv_font_montserrat_14, 0);
        lv_obj_set_style_text_color(row, i == 0 ? colors.primary : colors.text, 0);
        lv_obj_set_style_pad_ver(row, 3, 0);
        lv_obj_set_style_pad_hor(row, 6, 0);
        lv_obj_set_style_radius(row, 4, 0);
        lv_obj_set_style_bg_color(row, colors.primary, 0);
        lv_obj_set_style_bg_opa(row, LV_OPA_TRANSP, 0);
        rows_.push_back(row);
    }

    refresh_highlight();
}

void FolderPickerScreen::refresh_highlight() {
    const int selected = lv_subject_get_int(view_model().picker_selected_subject());
    for (int i = 0; i < static_cast<int>(rows_.size()); ++i) {
        lv_obj_set_style_bg_opa(rows_[i], i == selected ? LV_OPA_40 : LV_OPA_TRANSP, 0);
    }
    if (selected >= 0 && selected < static_cast<int>(rows_.size())) {
        lv_obj_scroll_to_view(rows_[selected], LV_ANIM_ON);
    }
}

void FolderPickerScreen::rebuild_cb(lv_observer_t* observer, lv_subject_t* subject) {
    LV_UNUSED(subject);
    auto* self = static_cast<FolderPickerScreen*>(lv_observer_get_user_data(observer));
    if (self) {
        self->rebuild_rows();
    }
}

void FolderPickerScreen::highlight_cb(lv_observer_t* observer, lv_subject_t* subject) {
    LV_UNUSED(subject);
    auto* self = static_cast<FolderPickerScreen*>(lv_observer_get_user_data(observer));
    if (self) {
        self->refresh_highlight();
    }
}

} // namespace screen
