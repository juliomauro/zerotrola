/*
 * SPDX-FileCopyrightText: 2026 Julio Mauro
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "base_screen.h"

namespace screen {

// Scrollable reference of every key Zerotrola uses, reachable from the Home
// menu (replaces the old always-on hint bar).
class HelpScreen : public BaseScreen {
public:
    HelpScreen(viewmodel::BaseViewModel& view_model, app::AssetManager& assets);

protected:
    void build_content(lv_obj_t* content) override;
};

} // namespace screen
