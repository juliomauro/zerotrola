/*
 * SPDX-FileCopyrightText: 2026 Julio Mauro
 *
 * SPDX-License-Identifier: MIT
 *
 * Minimal, dependency-free audio tag reader. Pulls title/artist/album and the
 * embedded cover art out of FLAC (Vorbis comments + PICTURE block) and MP3
 * (ID3v2.3/2.4 TIT2/TPE1/TALB + APIC) files, reading only the header region so
 * it never loads the whole track. Cover is the raw encoded image (JPEG/PNG).
 */

#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace model {

struct TrackTags {
    std::string title;
    std::string artist;
    std::string album;
    std::vector<uint8_t> cover;  // encoded image bytes, empty if none

    bool has_title() const { return !title.empty(); }
    bool has_cover() const { return !cover.empty(); }
};

TrackTags read_tags(const std::string& path);

}  // namespace model
