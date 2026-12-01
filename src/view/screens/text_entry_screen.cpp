/*
 * SPDX-FileCopyrightText: 2026 Julio Mauro
 *
 * SPDX-License-Identifier: MIT
 */

#include "text_entry_screen.h"

#include "asset_manager.h"
#include "theme.h"

#include <string>

namespace screen {

TextEntryScreen::TextEntryScreen(viewmodel::BaseViewModel& view_model, app::AssetManager& assets)
    : BaseScreen(view_model, assets) {
    init();
}

void TextEntryScreen::build_content(lv_obj_t* content) {
    const auto colors = view::palette(view_model().is_dark_mode());

    auto* column = lv_obj_create(content);
    lv_obj_remove_style_all(column);
    lv_obj_set_size(column, LV_PCT(100), LV_PCT(100));
    lv_obj_set_flex_flow(column, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(column, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    lv_obj_set_style_pad_all(column, 10, 0);
    lv_obj_set_style_pad_row(column, 8, 0);
    lv_obj_clear_flag(column, LV_OBJ_FLAG_SCROLLABLE);

    auto* prompt = lv_label_create(column);
    lv_label_set_text(prompt, "New playlist name");
    const lv_font_t* small = assets().load_standard_font(12, app::StandardFontWeight::Regular);
    lv_obj_set_style_text_font(prompt, small ? small : &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(prompt, colors.text_secondary, 0);

    // The field box holding the typed value.
    auto* field = lv_obj_create(column);
    lv_obj_remove_style_all(field);
    lv_obj_set_width(field, LV_PCT(100));
    lv_obj_set_height(field, LV_SIZE_CONTENT);
    lv_obj_set_style_pad_all(field, 8, 0);
    lv_obj_set_style_radius(field, 6, 0);
    lv_obj_set_style_border_width(field, 2, 0);
    lv_obj_set_style_border_color(field, colors.primary, 0);
    lv_obj_set_style_bg_color(field, colors.button, 0);
    lv_obj_set_style_bg_opa(field, LV_OPA_COVER, 0);
    lv_obj_clear_flag(field, LV_OBJ_FLAG_SCROLLABLE);

    value_label_ = lv_label_create(field);
    lv_label_set_long_mode(value_label_, LV_LABEL_LONG_DOT);
    lv_obj_set_width(value_label_, LV_PCT(100));
    const lv_font_t* font = assets().load_standard_font(18);
    lv_obj_set_style_text_font(value_label_, font ? font : &lv_font_montserrat_18, 0);
    lv_obj_set_style_text_color(value_label_, colors.text, 0);

    auto* hint = lv_label_create(column);
    lv_label_set_text(hint, "Type a name    Enter save    ESC back");
    lv_obj_set_style_text_font(hint, small ? small : &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(hint, colors.text_disabled, 0);

    refresh();
    lv_subject_add_observer_obj(view_model().text_entry_subject(), refresh_cb, value_label_, this);
}

void TextEntryScreen::refresh() {
    const std::string value = view_model().text_entry_value();
    lv_label_set_text(value_label_, (value + "_").c_str());  // trailing caret
}

void TextEntryScreen::refresh_cb(lv_observer_t* observer, lv_subject_t* subject) {
    LV_UNUSED(subject);
    auto* self = static_cast<TextEntryScreen*>(lv_observer_get_user_data(observer));
    if (self) {
        self->refresh();
    }
}

} // namespace screen
