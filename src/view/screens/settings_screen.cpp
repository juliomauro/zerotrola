/*
 * SPDX-FileCopyrightText: 2026 Julio Mauro
 *
 * SPDX-License-Identifier: MIT
 */

#include "settings_screen.h"

#include "asset_manager.h"
#include "menu_row.h"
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
        auto* row = view::widgets::make_menu_row(
            list, font ? font : &lv_font_montserrat_14, colors, nullptr, view_model().settings_text(i).c_str());
        rows_.push_back(row);
    }

    refresh();
    lv_subject_add_observer_obj(view_model().settings_selected_subject(), refresh_cb, list, this);
    lv_subject_add_observer_obj(view_model().settings_version_subject(), refresh_cb, list, this);
}

void SettingsScreen::refresh() {
    const auto colors = view::palette(view_model().is_dark_mode());
    const int selected = lv_subject_get_int(view_model().settings_selected_subject());
    for (int i = 0; i < static_cast<int>(rows_.size()); ++i) {
        lv_obj_t* label = lv_obj_get_child(rows_[i], 1);  // caret is child 0, text is child 1
        if (label != nullptr) {
            lv_label_set_text(label, view_model().settings_text(i).c_str());
        }
        view::widgets::set_menu_row_selected(rows_[i], i == selected, colors);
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
