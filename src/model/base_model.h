/*
 * SPDX-FileCopyrightText: 2026 Julio Mauro
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

namespace model {

enum class AppPage {
    Home         = 0,
    Library      = 1,
    NowPlaying   = 2,
    Settings     = 3,
    About        = 4,
    Help         = 5,
    FolderPicker = 6,
    Playlists    = 7,
    AddToPlaylist = 8,
    TextEntry    = 9,
    Queue        = 10,
};

class BaseModel {
public:
    const char* app_title() const;

    bool dark_mode() const;
    void set_dark_mode(bool enabled);
    void toggle_dark_mode();

    AppPage current_page() const;
    void set_current_page(AppPage page);

private:
    bool dark_mode_ = true;
    AppPage current_page_ = AppPage::Home;
};

} // namespace model
