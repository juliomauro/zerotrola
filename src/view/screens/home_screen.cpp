/*
 * SPDX-FileCopyrightText: 2026 Julio Mauro
 *
 * SPDX-License-Identifier: MIT
 */

#include "home_screen.h"

#include "asset_manager.h"
#include "menu_row.h"
#include "theme.h"

namespace screen {
namespace {

// Icons per Home entry (built-in Montserrat symbol glyphs), matching the order
// of kHomeEntries in the view model.
const char* home_icon(int index) {
    switch (index) {
        case 0: return LV_SYMBOL_DIRECTORY;  // Music Library
        case 1: return LV_SYMBOL_SHUFFLE;    // Surprise me
        case 2: return LV_SYMBOL_SETTINGS;   // Settings
        case 3: return LV_SYMBOL_KEYBOARD;   // Help
        case 4: return LV_SYMBOL_FILE;       // About
        default: return LV_SYMBOL_RIGHT;
    }
}

}  // namespace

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
    lv_obj_set_style_pad_row(list, 3, 0);
    lv_obj_set_scroll_dir(list, LV_DIR_VER);
    lv_obj_set_scrollbar_mode(list, LV_SCROLLBAR_MODE_ACTIVE);

    const lv_font_t* font = assets().load_standard_font(16);
    const lv_font_t* text_font = font ? font : &lv_font_montserrat_16;
    for (int i = 0; i < view_model().home_count(); ++i) {
        auto* row = view::widgets::make_menu_row(
            list, text_font, colors, home_icon(i), view_model().home_label(i));
        rows_.push_back(row);
    }

    update_highlight();
    lv_subject_add_observer_obj(view_model().home_selected_subject(), selection_cb, list, this);
}

void HomeScreen::update_highlight() {
    const auto colors = view::palette(view_model().is_dark_mode());
    const int selected = lv_subject_get_int(view_model().home_selected_subject());
    for (int i = 0; i < static_cast<int>(rows_.size()); ++i) {
        view::widgets::set_menu_row_selected(rows_[i], i == selected, colors);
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
