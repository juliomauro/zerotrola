/*
 * SPDX-FileCopyrightText: 2026 Julio Mauro
 *
 * SPDX-License-Identifier: MIT
 */

#include "library.h"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <utility>

namespace fs = std::filesystem;

namespace model {
namespace {

char lower(char c) {
    return static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
}

bool is_digit(char c) {
    return std::isdigit(static_cast<unsigned char>(c)) != 0;
}

std::string ext_lower(const std::string& path) {
    const auto dot = path.find_last_of('.');
    if (dot == std::string::npos) {
        return {};
    }
    std::string e = path.substr(dot + 1);
    for (auto& c : e) {
        c = lower(c);
    }
    return e;
}

}  // namespace

Library::Library(std::string root) : root_(std::move(root)) {}

const std::string& Library::root() const {
    return root_;
}

bool Library::is_audio(const std::string& path) {
    const std::string e = ext_lower(path);
    return e == "mp3" || e == "flac" || e == "wav" || e == "ogg" || e == "m4a" ||
           e == "aac" || e == "opus";
}

bool Library::natural_less(const std::string& a, const std::string& b) {
    std::size_t i = 0;
    std::size_t j = 0;
    const std::size_t na = a.size();
    const std::size_t nb = b.size();

    while (i < na && j < nb) {
        const char ca = a[i];
        const char cb = b[j];

        if (is_digit(ca) && is_digit(cb)) {
            // Compare two numeric runs by value, ignoring leading zeros.
            std::size_t si = i;
            std::size_t sj = j;
            while (i < na && is_digit(a[i])) {
                ++i;
            }
            while (j < nb && is_digit(b[j])) {
                ++j;
            }
            std::size_t ai = si;
            std::size_t bj = sj;
            while (ai < i && a[ai] == '0') {
                ++ai;
            }
            while (bj < j && b[bj] == '0') {
                ++bj;
            }
            const std::size_t len_a = i - ai;
            const std::size_t len_b = j - bj;
            if (len_a != len_b) {
                return len_a < len_b;
            }
            const int cmp = a.compare(ai, len_a, b, bj, len_b);
            if (cmp != 0) {
                return cmp < 0;
            }
            // Equal numeric value: shorter original run (more leading zeros) first.
            if ((i - si) != (j - sj)) {
                return (i - si) < (j - sj);
            }
        } else {
            const char la = lower(ca);
            const char lb = lower(cb);
            if (la != lb) {
                return la < lb;
            }
            ++i;
            ++j;
        }
    }
    return (na - i) < (nb - j);
}

std::vector<Entry> Library::list(const std::string& dir) const {
    std::vector<Entry> dirs;
    std::vector<Entry> files;

    std::error_code ec;
    fs::directory_iterator it(dir, fs::directory_options::skip_permission_denied, ec);
    if (ec) {
        return {};
    }

    for (const auto& de : it) {
        std::error_code is_dir_ec;
        const bool directory = de.is_directory(is_dir_ec);
        const std::string path = de.path().string();
        const std::string name = de.path().filename().string();

        if (name.empty() || name[0] == '.') {
            continue;  // skip hidden entries
        }

        if (directory) {
            dirs.push_back(Entry{name, path, true});
        } else if (is_audio(path)) {
            files.push_back(Entry{name, path, false});
        }
    }

    const auto by_name = [](const Entry& x, const Entry& y) {
        return natural_less(x.name, y.name);
    };
    std::sort(dirs.begin(), dirs.end(), by_name);
    std::sort(files.begin(), files.end(), by_name);

    dirs.insert(dirs.end(), files.begin(), files.end());
    return dirs;
}

}  // namespace model
