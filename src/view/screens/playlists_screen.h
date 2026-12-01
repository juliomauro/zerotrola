/*
 * SPDX-FileCopyrightText: 2026 Julio Mauro
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "base_screen.h"

#include <vector>

namespace screen {

// Lists the saved playlists (Favorites first). Enter plays the selected one.
class PlaylistsScreen : public BaseScreen {
public:
    PlaylistsScreen(viewmodel::BaseViewModel& view_model, app::AssetManager& assets);

protected:
    void build_content(lv_obj_t* content) override;

private:
    void rebuild_rows();
    void refresh_highlight();
    static void rebuild_cb(lv_observer_t* observer, lv_subject_t* subject);
    static void highlight_cb(lv_observer_t* observer, lv_subject_t* subject);

    lv_obj_t* list_{nullptr};
    std::vector<lv_obj_t*> rows_;
};

} // namespace screen
