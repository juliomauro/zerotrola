/*
 * SPDX-FileCopyrightText: 2026 Julio Mauro
 *
 * SPDX-License-Identifier: MIT
 *
 * Folder-based music library. One directory == one "album"; tracks play in the
 * natural order of their filenames (01, 02, ... 10, 11 -- never 1, 10, 11, 2),
 * so an album's original running order is preserved by design.
 */

#pragma once

#include <string>
#include <vector>

namespace model {

struct Entry {
    std::string name;  // display name (basename)
    std::string path;  // absolute path
    bool is_dir = false;
};

class Library {
public:
    explicit Library(std::string root);

    const std::string& root() const;

    // Lists a directory: sub-directories first, then playable audio files, each
    // group sorted with natural order. Non-audio files are omitted. A missing or
    // unreadable directory yields an empty list.
    std::vector<Entry> list(const std::string& dir) const;

    // True if path has a supported audio extension (case-insensitive).
    static bool is_audio(const std::string& path);

    // Natural, case-insensitive comparison (numeric runs compared by value).
    static bool natural_less(const std::string& a, const std::string& b);

private:
    std::string root_;
};

}  // namespace model
