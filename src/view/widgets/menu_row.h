/*
 * SPDX-FileCopyrightText: 2026 Julio Mauro
 *
 * SPDX-License-Identifier: MIT
 *
 * Shared "menu row" look used by every list screen (Home, Settings, Library,
 * Folder Picker): a left-aligned row with an optional icon and a leading orange
 * caret, highlighted with a teal rounded box when selected.
 */

#pragma once

#include "theme.h"
#include "lvgl.h"

namespace view::widgets {

// Builds a selectable row under `parent`: [caret][icon?][label]. The caret is
// always child 0 so set_menu_row_selected() can find it. Returns the row box.
lv_obj_t* make_menu_row(lv_obj_t* parent,
                        const lv_font_t* text_font,
                        const ThemePalette& colors,
                        const char* icon,   // nullptr for no icon
                        const char* text);

// Toggles the selected look (box fill + border + caret) on a row from above.
void set_menu_row_selected(lv_obj_t* row, bool selected, const ThemePalette& colors);

} // namespace view::widgets
