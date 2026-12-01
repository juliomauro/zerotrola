/*
 * SPDX-FileCopyrightText: 2026 Julio Mauro
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "base_screen.h"

#include <vector>

namespace screen {

// "Up Next": the current playback order, with the playing track marked.
// Enter jumps to the selected track.
class QueueScreen : public BaseScreen {
public:
    QueueScreen(viewmodel::BaseViewModel& view_model, app::AssetManager& assets);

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
