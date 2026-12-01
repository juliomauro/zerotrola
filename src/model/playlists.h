/*
 * SPDX-FileCopyrightText: 2026 Julio Mauro
 *
 * SPDX-License-Identifier: MIT
 *
 * Simple on-disk playlists. Each playlist is an .m3u file (one absolute track
 * path per line, blank lines and lines starting with '#' ignored) kept in a
 * single directory. "Favorites" is a reserved playlist that always exists.
 */

#pragma once

#include <string>
#include <vector>

namespace model {

struct Playlist {
    std::string name;                 // display name (file stem)
    std::string path;                 // absolute .m3u path
    std::vector<std::string> tracks;  // absolute audio file paths
};

inline constexpr const char* kFavoritesName = "Favorites";

class PlaylistStore {
public:
    explicit PlaylistStore(std::string dir);

    // (Re)scan the directory; ensures the Favorites playlist exists and sorts
    // playlists with Favorites first, then the rest alphabetically.
    void reload();

    const std::vector<Playlist>& all() const { return playlists_; }

    // Create an empty playlist (no-op if one with that name already exists).
    bool create(const std::string& name);

    // Append tracks to a playlist (creating it if needed), skipping duplicates.
    // Returns the number of tracks actually added.
    int add_tracks(const std::string& name, const std::vector<std::string>& paths);

    // Toggle a single track in a playlist: adds it if absent, removes it if
    // present. `added` reports which happened. Used for the Favorites toggle.
    bool toggle_track(const std::string& name, const std::string& path, bool& added);

    // True if the track is already in the named playlist (in memory).
    bool contains(const std::string& name, const std::string& path) const;

private:
    Playlist* find(const std::string& name);
    const Playlist* find(const std::string& name) const;
    static std::vector<std::string> read_m3u(const std::string& file);
    static bool write_m3u(const std::string& file, const std::vector<std::string>& tracks);
    static std::string sanitize(const std::string& name);  // filename-safe stem

    std::string dir_;
    std::vector<Playlist> playlists_;
};

}  // namespace model
