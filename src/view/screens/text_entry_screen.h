/*
 * SPDX-FileCopyrightText: 2026 Julio Mauro
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "base_screen.h"

namespace screen {

// Simple on-screen text field for naming a new playlist. Typing is handled by
// the key controller; this screen just shows the current value.
class TextEntryScreen : public BaseScreen {
public:
    TextEntryScreen(viewmodel::BaseViewModel& view_model, app::AssetManager& assets);

protected:
    void build_content(lv_obj_t* content) override;

private:
    void refresh();
    static void refresh_cb(lv_observer_t* observer, lv_subject_t* subject);

    lv_obj_t* value_label_{nullptr};
};

} // namespace screen
