/*
 * SPDX-FileCopyrightText: 2026 Julio Mauro
 *
 * SPDX-License-Identifier: MIT
 */

#include "home_screen.h"

#include "asset_manager.h"
#include "theme.h"

namespace screen {

HomeScreen::HomeScreen(viewmodel::BaseViewModel& view_model, app::AssetManager& assets)
    : BaseScreen(view_model, assets) {
    init();
}

void HomeScreen::build_content(lv_obj_t* content) {
    const auto colors = view::palette(view_model().is_dark_mode());

    auto* list = lv_obj_create(content);
    lv_obj_remove_style_all(list);
    lv_obj_set_size(list, LV_PCT(100), LV_PCT(100));
    lv_obj_set_flex_flow(list, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(list, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_all(list, 5, 0);
    lv_obj_set_style_pad_row(list, 4, 0);
    lv_obj_set_scroll_dir(list, LV_DIR_VER);
    lv_obj_set_scrollbar_mode(list, LV_SCROLLBAR_MODE_ACTIVE);

    const lv_font_t* font = assets().load_standard_font(16);
    for (int i = 0; i < view_model().home_count(); ++i) {
        auto* row = lv_label_create(list);
        lv_label_set_text(row, view_model().home_label(i));
        lv_obj_set_style_text_font(row, font ? font : &lv_font_montserrat_16, 0);
        lv_obj_set_style_text_color(row, colors.text, 0);
        lv_obj_set_style_pad_ver(row, 3, 0);
        lv_obj_set_style_pad_hor(row, 16, 0);
        lv_obj_set_style_radius(row, 6, 0);
        lv_obj_set_style_bg_color(row, colors.primary, 0);
        lv_obj_set_style_bg_opa(row, LV_OPA_TRANSP, 0);
        rows_.push_back(row);
    }

    update_highlight();
    lv_subject_add_observer_obj(view_model().home_selected_subject(), selection_cb, list, this);
}

void HomeScreen::update_highlight() {
    const int selected = lv_subject_get_int(view_model().home_selected_subject());
    for (int i = 0; i < static_cast<int>(rows_.size()); ++i) {
        lv_obj_set_style_bg_opa(rows_[i], i == selected ? LV_OPA_40 : LV_OPA_TRANSP, 0);
    }
    if (selected >= 0 && selected < static_cast<int>(rows_.size())) {
        lv_obj_scroll_to_view(rows_[selected], LV_ANIM_ON);
    }
}

void HomeScreen::selection_cb(lv_observer_t* observer, lv_subject_t* subject) {
    LV_UNUSED(subject);
    auto* self = static_cast<HomeScreen*>(lv_observer_get_user_data(observer));
    if (self) {
        self->update_highlight();
    }
}

} // namespace screen
