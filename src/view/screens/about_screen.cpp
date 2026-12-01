/*
 * SPDX-FileCopyrightText: 2026 Julio Mauro
 *
 * SPDX-License-Identifier: MIT
 */

#include "about_screen.h"

#include "asset_manager.h"
#include "theme.h"

#ifndef ZEROTROLA_VERSION
#define ZEROTROLA_VERSION "dev"
#endif

namespace screen {

AboutScreen::AboutScreen(viewmodel::BaseViewModel& view_model, app::AssetManager& assets)
    : BaseScreen(view_model, assets) {
    init();
}

void AboutScreen::build_content(lv_obj_t* content) {
    const auto colors = view::palette(view_model().is_dark_mode());
    const lv_image_dsc_t* logo = view_model().logo_image();

    auto* row = lv_obj_create(content);
    lv_obj_remove_style_all(row);
    lv_obj_set_size(row, LV_PCT(100), LV_PCT(100));
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_all(row, 8, 0);
    lv_obj_set_style_pad_column(row, 10, 0);
    lv_obj_clear_flag(row, LV_OBJ_FLAG_SCROLLABLE);

    if (logo != nullptr) {
        auto* image = lv_image_create(row);
        lv_image_set_src(image, logo);
        lv_obj_set_style_radius(image, 6, 0);
        lv_obj_set_style_clip_corner(image, true, 0);
    }

    auto* column = lv_obj_create(row);
    lv_obj_remove_style_all(column);
    lv_obj_set_height(column, LV_PCT(100));
    lv_obj_set_flex_grow(column, 1);
    lv_obj_set_style_min_width(column, 0, 0);
    lv_obj_set_flex_flow(column, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(column, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    lv_obj_set_style_pad_row(column, 2, 0);
    lv_obj_clear_flag(column, LV_OBJ_FLAG_SCROLLABLE);

    const lv_font_t* title_font = assets().load_standard_font(18);
    const lv_font_t* text_font = assets().load_standard_font(11, app::StandardFontWeight::Regular);

    const auto add_line = [&](const char* text, const lv_font_t* font, lv_color_t color, bool scroll) {
        auto* label = lv_label_create(column);
        lv_label_set_text(label, text);
        lv_obj_set_width(label, LV_PCT(100));
        lv_label_set_long_mode(label, scroll ? LV_LABEL_LONG_SCROLL_CIRCULAR : LV_LABEL_LONG_DOT);
        lv_obj_set_style_text_font(label, font, 0);
        lv_obj_set_style_text_color(label, color, 0);
    };

    add_line("Zerotrola", title_font ? title_font : &lv_font_montserrat_18, colors.primary, false);
    add_line("Music player for Cardputer Zero", text_font ? text_font : &lv_font_montserrat_12,
             colors.text, false);
    add_line("Version " ZEROTROLA_VERSION, text_font ? text_font : &lv_font_montserrat_12,
             colors.text, false);
    add_line("Developer: Oruam Oliuj", text_font ? text_font : &lv_font_montserrat_12, colors.text,
             false);
    add_line("github.com/juliomauro/zerotrola", text_font ? text_font : &lv_font_montserrat_12,
             colors.text_disabled, true);
}

} // namespace screen
