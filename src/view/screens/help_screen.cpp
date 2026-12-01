/*
 * SPDX-FileCopyrightText: 2026 Julio Mauro
 *
 * SPDX-License-Identifier: MIT
 */

#include "help_screen.h"

#include "asset_manager.h"
#include "theme.h"

namespace screen {
namespace {

struct HelpItem {
    const char* key;     // nullptr marks a section header
    const char* action;
};

constexpr HelpItem kItems[] = {
    {nullptr, "Navigation"},
    {"F / X", "Move up / down"},
    {"Enter / C", "Open / select"},
    {"Z / ESC", "Back one level"},
    {"Tab", "Now Playing <-> back"},
    {"Enter", "Up Next queue (in player)"},
    {nullptr, "Playback (any screen)"},
    {"Space / Q", "Play / pause"},
    {"W / E", "Previous / next track"},
    {"A", "Mute"},
    {"S / D", "Volume down / up"},
    {"Z / C", "Seek -/+ 10s (player)"},
    {"R", "Repeat: off / all / one"},
    {"T", "Shuffle on / off"},
    {nullptr, "Shortcut keys 4-8 (under the screen)"},
    {"4 / 5 / 6", "Previous / play / next"},
    {"7", "Favorite the track"},
    {"8", "Open the Up Next queue"},
    {nullptr, "Playlists & favorites"},
    {"P", "Add song/album to a playlist"},
    {"G", "Favorite the current track"},
    {nullptr, "System"},
    {"Backspace", "Screen on / off"},
    {"Help", "This screen"},
    {"Hold ESC", "Quit Zerotrola"},
    {"PrtSc", "Screenshot"},
};

}  // namespace

HelpScreen::HelpScreen(viewmodel::BaseViewModel& view_model, app::AssetManager& assets)
    : BaseScreen(view_model, assets) {
    init();
}

void HelpScreen::build_content(lv_obj_t* content) {
    const auto colors = view::palette(view_model().is_dark_mode());

    auto* list = lv_obj_create(content);
    lv_obj_remove_style_all(list);
    lv_obj_set_size(list, LV_PCT(100), LV_PCT(100));
    lv_obj_set_flex_flow(list, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_all(list, 8, 0);
    lv_obj_set_style_pad_row(list, 2, 0);
    lv_obj_set_scroll_dir(list, LV_DIR_VER);
    lv_obj_set_scrollbar_mode(list, LV_SCROLLBAR_MODE_ACTIVE);

    const lv_font_t* key_font = assets().load_standard_font(13);
    const lv_font_t* action_font = assets().load_standard_font(13, app::StandardFontWeight::Regular);
    const lv_font_t* header_font = assets().load_standard_font(12);

    for (const auto& item : kItems) {
        if (item.key == nullptr) {
            auto* header = lv_label_create(list);
            lv_label_set_text(header, item.action);
            lv_obj_set_style_text_font(header, header_font ? header_font : &lv_font_montserrat_12, 0);
            lv_obj_set_style_text_color(header, colors.primary, 0);
            lv_obj_set_style_pad_top(header, 4, 0);
            continue;
        }

        auto* row = lv_obj_create(list);
        lv_obj_remove_style_all(row);
        lv_obj_set_width(row, LV_PCT(100));
        lv_obj_set_height(row, LV_SIZE_CONTENT);
        lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
        lv_obj_set_flex_align(row, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
        lv_obj_clear_flag(row, LV_OBJ_FLAG_SCROLLABLE);

        auto* key = lv_label_create(row);
        lv_label_set_text(key, item.key);
        lv_obj_set_width(key, 96);
        lv_obj_set_style_text_font(key, key_font ? key_font : &lv_font_montserrat_14, 0);
        lv_obj_set_style_text_color(key, colors.text, 0);

        auto* action = lv_label_create(row);
        lv_label_set_text(action, item.action);
        lv_obj_set_flex_grow(action, 1);
        lv_obj_set_style_min_width(action, 0, 0);
        lv_obj_set_style_text_font(action, action_font ? action_font : &lv_font_montserrat_12, 0);
        lv_obj_set_style_text_color(action, colors.text_secondary, 0);
    }
}

} // namespace screen
