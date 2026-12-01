/*
 * SPDX-FileCopyrightText: 2026 Julio Mauro
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "base_screen.h"

#include <vector>

namespace screen {

class HomeScreen : public BaseScreen {
public:
    HomeScreen(viewmodel::BaseViewModel& view_model, app::AssetManager& assets);

protected:
    void build_content(lv_obj_t* content) override;

private:
    void update_highlight();
    static void selection_cb(lv_observer_t* observer, lv_subject_t* subject);

    std::vector<lv_obj_t*> rows_;  // the selectable row containers (from make_menu_row)
};

} // namespace screen
