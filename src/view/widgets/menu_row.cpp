/*
 * SPDX-FileCopyrightText: 2026 Julio Mauro
 *
 * SPDX-License-Identifier: MIT
 */

#include "menu_row.h"

namespace view::widgets {

lv_obj_t* make_menu_row(lv_obj_t* parent,
                        const lv_font_t* text_font,
                        const ThemePalette& colors,
                        const char* icon,
                        const char* text) {
    auto* row = lv_obj_create(parent);
    lv_obj_remove_style_all(row);
    lv_obj_set_width(row, LV_PCT(100));
    lv_obj_set_height(row, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_ver(row, 4, 0);
    lv_obj_set_style_pad_hor(row, 6, 0);
    lv_obj_set_style_pad_column(row, 7, 0);
    lv_obj_set_style_radius(row, 6, 0);
    lv_obj_set_style_border_color(row, colors.primary, 0);
    lv_obj_set_style_border_width(row, 0, 0);
    lv_obj_set_style_bg_color(row, colors.primary, 0);
    lv_obj_set_style_bg_opa(row, LV_OPA_TRANSP, 0);
    lv_obj_clear_flag(row, LV_OBJ_FLAG_SCROLLABLE);

    auto* caret = lv_label_create(row);  // child 0
    lv_label_set_text(caret, "");
    lv_obj_set_width(caret, 10);
    lv_obj_set_style_text_font(caret, &lv_font_montserrat_16, 0);
    lv_obj_set_style_text_color(caret, colors.accent, 0);

    if (icon != nullptr) {
        auto* icon_label = lv_label_create(row);
        lv_label_set_text(icon_label, icon);
        lv_obj_set_style_text_font(icon_label, &lv_font_montserrat_16, 0);
        lv_obj_set_style_text_color(icon_label, colors.primary, 0);
    }

    auto* label = lv_label_create(row);
    lv_label_set_text(label, text);
    lv_label_set_long_mode(label, LV_LABEL_LONG_DOT);
    lv_obj_set_flex_grow(label, 1);
    lv_obj_set_style_min_width(label, 0, 0);
    lv_obj_set_style_text_font(label, text_font ? text_font : &lv_font_montserrat_16, 0);
    lv_obj_set_style_text_color(label, colors.text, 0);

    return row;
}

void set_menu_row_selected(lv_obj_t* row, bool selected, const ThemePalette& colors) {
    LV_UNUSED(colors);
    lv_obj_set_style_bg_opa(row, selected ? LV_OPA_30 : LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(row, selected ? 2 : 0, 0);
    lv_obj_t* caret = lv_obj_get_child(row, 0);
    if (caret != nullptr) {
        lv_label_set_text(caret, selected ? LV_SYMBOL_RIGHT : "");
    }
}

} // namespace view::widgets
