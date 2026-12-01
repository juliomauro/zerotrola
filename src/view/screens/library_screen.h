/*
 * SPDX-FileCopyrightText: 2026 Julio Mauro
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "base_screen.h"

#include <vector>

namespace screen {

class LibraryScreen : public BaseScreen {
public:
    LibraryScreen(viewmodel::BaseViewModel& view_model, app::AssetManager& assets);

protected:
    void build_content(lv_obj_t* content) override;

private:
    void rebuild_list();
    void update_highlight();
    static void list_changed_cb(lv_observer_t* observer, lv_subject_t* subject);
    static void selection_changed_cb(lv_observer_t* observer, lv_subject_t* subject);

    lv_obj_t* list_{nullptr};
    std::vector<lv_obj_t*> rows_;
    const lv_font_t* row_font_{nullptr};
};

} // namespace screen
