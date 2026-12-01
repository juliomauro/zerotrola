/*
 * SPDX-FileCopyrightText: 2026 Julio Mauro
 *
 * SPDX-License-Identifier: MIT
 */

#include "navbar.h"

#include "asset_manager.h"
#include "bindings.h"
#include "theme.h"
#include "ui_const.h"

namespace view::widgets {

NavBar::NavBar(lv_obj_t* parent, viewmodel::BaseViewModel& view_model, app::AssetManager& assets)
    : BaseWidgets(parent), view_model_(view_model), assets_(assets) {}

NavBar::~NavBar() {
    if (page_observer_) {
        lv_observer_remove(page_observer_);
        page_observer_ = nullptr;
    }
    if (theme_observer_) {
        lv_observer_remove(theme_observer_);
        theme_observer_ = nullptr;
    }
}

void NavBar::build() {
    if (core_obj_) {
        return;
    }

    core_obj_ = lv_obj_create(parent_);
    lv_obj_remove_style_all(core_obj_);
    lv_obj_set_size(core_obj_, LV_PCT(100), kNavBarHeight);
    lv_obj_align(core_obj_, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_obj_clear_flag(core_obj_, LV_OBJ_FLAG_SCROLLABLE);
    reactive::bind_theme(core_obj_, view_model_.dark_mode_subject(), reactive::ThemeRole::Bar);

    hint_label_ = lv_label_create(core_obj_);
    lv_label_set_long_mode(hint_label_, LV_LABEL_LONG_DOT);
    lv_obj_set_width(hint_label_, LV_PCT(96));
    lv_obj_set_style_text_align(hint_label_, LV_TEXT_ALIGN_CENTER, 0);
    const lv_font_t* font = assets_.load_standard_font(11, app::StandardFontWeight::Regular);
    lv_obj_set_style_text_font(hint_label_, font ? font : &lv_font_montserrat_12, 0);
    lv_obj_set_height(hint_label_, lv_font_get_line_height(font ? font : &lv_font_montserrat_12));
    lv_obj_center(hint_label_);

    page_observer_ = lv_subject_add_observer_obj(view_model_.current_page_subject(),
                                                 refresh_cb, core_obj_, this);
    theme_observer_ = lv_subject_add_observer_obj(view_model_.dark_mode_subject(),
                                                  refresh_cb, core_obj_, this);
    update_hints();
}

void NavBar::update_hints() {
    if (!hint_label_) {
        return;
    }

    const bool now_playing = view_model_.current_page() == model::AppPage::NowPlaying;
    const char* text = now_playing
        ? "Space play    W/E track    Z/C seek    Tab list"
        : "F/X move    Enter open    ESC back";
    lv_label_set_text(hint_label_, text);

    const auto colors = view::palette(view_model_.is_dark_mode());
    lv_obj_set_style_text_color(hint_label_, colors.text_secondary, 0);
}

void NavBar::refresh_cb(lv_observer_t* observer, lv_subject_t* subject) {
    LV_UNUSED(subject);
    auto* nav_bar = static_cast<NavBar*>(lv_observer_get_user_data(observer));
    if (nav_bar) {
        nav_bar->update_hints();
    }
}

} // namespace view::widgets
