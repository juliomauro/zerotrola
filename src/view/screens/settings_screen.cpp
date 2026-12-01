/*
 * SPDX-FileCopyrightText: 2026 Julio Mauro
 *
 * SPDX-License-Identifier: MIT
 */

#include "settings_screen.h"

#include "asset_manager.h"
#include "theme.h"

namespace screen {

SettingsScreen::SettingsScreen(viewmodel::BaseViewModel& view_model, app::AssetManager& assets)
    : BaseScreen(view_model, assets) {
    init();
}

void SettingsScreen::build_content(lv_obj_t* content) {
    const auto colors = view::palette(view_model().is_dark_mode());

    auto* list = lv_obj_create(content);
    lv_obj_remove_style_all(list);
    lv_obj_set_size(list, LV_PCT(100), LV_PCT(100));
    lv_obj_set_flex_flow(list, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_all(list, 8, 0);
    lv_obj_set_style_pad_row(list, 4, 0);
    lv_obj_set_scroll_dir(list, LV_DIR_VER);
    lv_obj_set_scrollbar_mode(list, LV_SCROLLBAR_MODE_ACTIVE);

    const lv_font_t* font = assets().load_standard_font(15, app::StandardFontWeight::Regular);
    for (int i = 0; i < view_model().settings_count(); ++i) {
        auto* row = lv_label_create(list);
        lv_label_set_long_mode(row, LV_LABEL_LONG_DOT);
        lv_obj_set_width(row, LV_PCT(100));
        lv_obj_set_style_text_font(row, font ? font : &lv_font_montserrat_14, 0);
        lv_obj_set_style_text_color(row, colors.text, 0);
        lv_obj_set_style_pad_ver(row, 3, 0);
        lv_obj_set_style_pad_hor(row, 6, 0);
        lv_obj_set_style_radius(row, 4, 0);
        lv_obj_set_style_bg_color(row, colors.primary, 0);
        lv_obj_set_style_bg_opa(row, LV_OPA_TRANSP, 0);
        rows_.push_back(row);
    }

    refresh();
    lv_subject_add_observer_obj(view_model().settings_selected_subject(), refresh_cb, list, this);
    lv_subject_add_observer_obj(view_model().settings_version_subject(), refresh_cb, list, this);
}

void SettingsScreen::refresh() {
    const int selected = lv_subject_get_int(view_model().settings_selected_subject());
    for (int i = 0; i < static_cast<int>(rows_.size()); ++i) {
        lv_label_set_text(rows_[i], view_model().settings_text(i).c_str());
        lv_obj_set_style_bg_opa(rows_[i], i == selected ? LV_OPA_40 : LV_OPA_TRANSP, 0);
    }
    if (selected >= 0 && selected < static_cast<int>(rows_.size())) {
        lv_obj_scroll_to_view(rows_[selected], LV_ANIM_ON);
    }
}

void SettingsScreen::refresh_cb(lv_observer_t* observer, lv_subject_t* subject) {
    LV_UNUSED(subject);
    auto* self = static_cast<SettingsScreen*>(lv_observer_get_user_data(observer));
    if (self) {
        self->refresh();
    }
}

} // namespace screen
