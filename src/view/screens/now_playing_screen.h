/*
 * SPDX-FileCopyrightText: 2026 Julio Mauro
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "base_screen.h"

namespace screen {

class NowPlayingScreen : public BaseScreen {
public:
    NowPlayingScreen(viewmodel::BaseViewModel& view_model, app::AssetManager& assets);

protected:
    void build_content(lv_obj_t* content) override;

private:
    void update_progress();
    void update_state();
    void update_meta();
    void update_cover();
    static void progress_cb(lv_observer_t* observer, lv_subject_t* subject);
    static void state_cb(lv_observer_t* observer, lv_subject_t* subject);
    static void meta_cb(lv_observer_t* observer, lv_subject_t* subject);
    static void cover_cb(lv_observer_t* observer, lv_subject_t* subject);

    lv_obj_t* art_box_{nullptr};
    lv_obj_t* cover_img_{nullptr};
    lv_obj_t* placeholder_{nullptr};
    lv_obj_t* title_label_{nullptr};
    lv_obj_t* meta_label_{nullptr};
    lv_obj_t* bar_{nullptr};
    lv_obj_t* time_label_{nullptr};
    lv_obj_t* state_label_{nullptr};
};

} // namespace screen
