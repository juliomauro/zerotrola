/*
 * SPDX-FileCopyrightText: 2026 Julio Mauro
 *
 * SPDX-License-Identifier: MIT
 */

#include "playlists.h"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>

namespace fs = std::filesystem;

namespace model {

PlaylistStore::PlaylistStore(std::string dir) : dir_(std::move(dir)) {}

std::vector<std::string> PlaylistStore::read_m3u(const std::string& file) {
    std::vector<std::string> tracks;
    std::ifstream in(file);
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (line.empty() || line.front() == '#') {
            continue;
        }
        tracks.push_back(line);
    }
    return tracks;
}

bool PlaylistStore::write_m3u(const std::string& file, const std::vector<std::string>& tracks) {
    std::error_code ec;
    fs::create_directories(fs::path(file).parent_path(), ec);
    std::ofstream out(file, std::ios::trunc);
    if (!out) {
        return false;
    }
    out << "#EXTM3U\n";
    for (const auto& track : tracks) {
        out << track << "\n";
    }
    return static_cast<bool>(out);
}

std::string PlaylistStore::sanitize(const std::string& name) {
    std::string out;
    for (char c : name) {
        if (c == '/' || c == '\\' || c == ':' || c == '\0') {
            c = '_';
        }
        out.push_back(c);
    }
    // Trim surrounding whitespace.
    const auto first = out.find_first_not_of(" \t");
    const auto last = out.find_last_not_of(" \t");
    if (first == std::string::npos) {
        return "";
    }
    return out.substr(first, last - first + 1);
}

void PlaylistStore::reload() {
    playlists_.clear();

    std::error_code ec;
    fs::create_directories(dir_, ec);

    for (fs::directory_iterator it(dir_, fs::directory_options::skip_permission_denied, ec), end;
         it != end; it.increment(ec)) {
        if (ec) {
            break;
        }
        if (!it->is_regular_file()) {
            continue;
        }
        const fs::path& p = it->path();
        if (p.extension() != ".m3u") {
            continue;
        }
        Playlist pl;
        pl.name = p.stem().string();
        pl.path = p.string();
        pl.tracks = read_m3u(pl.path);
        playlists_.push_back(std::move(pl));
    }

    // Ensure Favorites always exists.
    if (find(kFavoritesName) == nullptr) {
        Playlist fav;
        fav.name = kFavoritesName;
        fav.path = (fs::path(dir_) / (std::string(kFavoritesName) + ".m3u")).string();
        write_m3u(fav.path, fav.tracks);
        playlists_.push_back(std::move(fav));
    }

    // Favorites first, then alphabetical (case-insensitive).
    std::sort(playlists_.begin(), playlists_.end(), [](const Playlist& a, const Playlist& b) {
        if ((a.name == kFavoritesName) != (b.name == kFavoritesName)) {
            return a.name == kFavoritesName;
        }
        return std::lexicographical_compare(
            a.name.begin(), a.name.end(), b.name.begin(), b.name.end(),
            [](char x, char y) { return std::tolower(x) < std::tolower(y); });
    });
}

Playlist* PlaylistStore::find(const std::string& name) {
    for (auto& pl : playlists_) {
        if (pl.name == name) {
            return &pl;
        }
    }
    return nullptr;
}

const Playlist* PlaylistStore::find(const std::string& name) const {
    for (const auto& pl : playlists_) {
        if (pl.name == name) {
            return &pl;
        }
    }
    return nullptr;
}

bool PlaylistStore::create(const std::string& name) {
    const std::string clean = sanitize(name);
    if (clean.empty() || find(clean) != nullptr) {
        return false;
    }
    Playlist pl;
    pl.name = clean;
    pl.path = (fs::path(dir_) / (clean + ".m3u")).string();
    if (!write_m3u(pl.path, pl.tracks)) {
        return false;
    }
    playlists_.push_back(std::move(pl));
    reload();  // re-sort
    return true;
}

int PlaylistStore::add_tracks(const std::string& name, const std::vector<std::string>& paths) {
    Playlist* pl = find(name);
    if (pl == nullptr) {
        if (!create(name)) {
            return 0;
        }
        pl = find(name);
        if (pl == nullptr) {
            return 0;
        }
    }
    int added = 0;
    for (const auto& path : paths) {
        if (std::find(pl->tracks.begin(), pl->tracks.end(), path) == pl->tracks.end()) {
            pl->tracks.push_back(path);
            ++added;
        }
    }
    if (added > 0) {
        write_m3u(pl->path, pl->tracks);
    }
    return added;
}

bool PlaylistStore::toggle_track(const std::string& name, const std::string& path, bool& added) {
    Playlist* pl = find(name);
    if (pl == nullptr) {
        if (!create(name)) {
            return false;
        }
        pl = find(name);
        if (pl == nullptr) {
            return false;
        }
    }
    auto it = std::find(pl->tracks.begin(), pl->tracks.end(), path);
    if (it == pl->tracks.end()) {
        pl->tracks.push_back(path);
        added = true;
    } else {
        pl->tracks.erase(it);
        added = false;
    }
    return write_m3u(pl->path, pl->tracks);
}

bool PlaylistStore::contains(const std::string& name, const std::string& path) const {
    const Playlist* pl = find(name);
    if (pl == nullptr) {
        return false;
    }
    return std::find(pl->tracks.begin(), pl->tracks.end(), path) != pl->tracks.end();
}

}  // namespace model
