/*
 * SPDX-FileCopyrightText: 2026 Julio Mauro
 *
 * SPDX-License-Identifier: MIT
 */

#include "metadata.h"

#include <cstring>
#include <fstream>

namespace model {
namespace {

constexpr uint32_t kMaxBlock = 16u * 1024 * 1024;  // cap any single block/tag we read

uint32_t be32(const uint8_t* p) {
    return (static_cast<uint32_t>(p[0]) << 24) | (static_cast<uint32_t>(p[1]) << 16) |
           (static_cast<uint32_t>(p[2]) << 8) | p[3];
}
uint32_t be24(const uint8_t* p) {
    return (static_cast<uint32_t>(p[0]) << 16) | (static_cast<uint32_t>(p[1]) << 8) | p[2];
}
uint32_t le32(const uint8_t* p) {
    return p[0] | (static_cast<uint32_t>(p[1]) << 8) | (static_cast<uint32_t>(p[2]) << 16) |
           (static_cast<uint32_t>(p[3]) << 24);
}
uint32_t synchsafe32(const uint8_t* p) {
    return ((p[0] & 0x7Fu) << 21) | ((p[1] & 0x7Fu) << 14) | ((p[2] & 0x7Fu) << 7) | (p[3] & 0x7Fu);
}

std::string to_upper(std::string s) {
    for (auto& c : s) {
        if (c >= 'a' && c <= 'z') {
            c = static_cast<char>(c - 32);
        }
    }
    return s;
}

std::string trim(std::string s) {
    while (!s.empty()) {
        const char c = s.back();
        if (c == '\0' || c == ' ' || c == '\r' || c == '\n' || c == '\t') {
            s.pop_back();
        } else {
            break;
        }
    }
    std::size_t begin = 0;
    while (begin < s.size() && (s[begin] == ' ' || s[begin] == '\0')) {
        ++begin;
    }
    return s.substr(begin);
}

std::string latin1_to_utf8(const uint8_t* p, std::size_t n) {
    std::string out;
    out.reserve(n);
    for (std::size_t i = 0; i < n; ++i) {
        const uint8_t c = p[i];
        if (c == 0) {
            break;
        }
        if (c < 0x80) {
            out.push_back(static_cast<char>(c));
        } else {
            out.push_back(static_cast<char>(0xC0 | (c >> 6)));
            out.push_back(static_cast<char>(0x80 | (c & 0x3F)));
        }
    }
    return out;
}

std::string utf16_to_utf8(const uint8_t* p, std::size_t n, bool big_endian) {
    std::string out;
    for (std::size_t i = 0; i + 1 < n; i += 2) {
        const uint16_t c = big_endian ? static_cast<uint16_t>((p[i] << 8) | p[i + 1])
                                      : static_cast<uint16_t>(p[i] | (p[i + 1] << 8));
        if (c == 0) {
            break;
        }
        if (c < 0x80) {
            out.push_back(static_cast<char>(c));
        } else if (c < 0x800) {
            out.push_back(static_cast<char>(0xC0 | (c >> 6)));
            out.push_back(static_cast<char>(0x80 | (c & 0x3F)));
        } else {
            out.push_back(static_cast<char>(0xE0 | (c >> 12)));
            out.push_back(static_cast<char>(0x80 | ((c >> 6) & 0x3F)));
            out.push_back(static_cast<char>(0x80 | (c & 0x3F)));
        }
    }
    return out;
}

// Decodes an ID3v2 text frame body (first byte is the encoding).
std::string decode_id3_text(const uint8_t* p, std::size_t n) {
    if (n == 0) {
        return {};
    }
    const uint8_t enc = p[0];
    ++p;
    --n;
    switch (enc) {
        case 0:
            return latin1_to_utf8(p, n);
        case 1: {
            bool big_endian = false;
            std::size_t off = 0;
            if (n >= 2) {
                if (p[0] == 0xFE && p[1] == 0xFF) {
                    big_endian = true;
                    off = 2;
                } else if (p[0] == 0xFF && p[1] == 0xFE) {
                    off = 2;
                }
            }
            return utf16_to_utf8(p + off, n - off, big_endian);
        }
        case 2:
            return utf16_to_utf8(p, n, true);
        case 3:
        default:
            return std::string(reinterpret_cast<const char*>(p), n);
    }
}

void maybe_take_cover(TrackTags& tags, const uint8_t* data, std::size_t len, uint32_t picture_type) {
    if (len == 0) {
        return;
    }
    // Keep the first cover we find, but let a front-cover (type 3) override it.
    if (tags.cover.empty() || picture_type == 3) {
        tags.cover.assign(data, data + len);
    }
}

// ---- FLAC ----

void parse_vorbis_comment(const std::vector<uint8_t>& d, TrackTags& tags) {
    std::size_t pos = 0;
    if (d.size() < 8) {
        return;
    }
    const uint32_t vendor_len = le32(&d[pos]);
    pos += 4;
    if (pos + vendor_len > d.size()) {
        return;
    }
    pos += vendor_len;
    if (pos + 4 > d.size()) {
        return;
    }
    const uint32_t count = le32(&d[pos]);
    pos += 4;
    for (uint32_t i = 0; i < count; ++i) {
        if (pos + 4 > d.size()) {
            break;
        }
        const uint32_t clen = le32(&d[pos]);
        pos += 4;
        if (clen > d.size() || pos + clen > d.size()) {
            break;
        }
        const std::string comment(reinterpret_cast<const char*>(&d[pos]), clen);
        pos += clen;
        const auto eq = comment.find('=');
        if (eq == std::string::npos) {
            continue;
        }
        const std::string key = to_upper(comment.substr(0, eq));
        const std::string value = comment.substr(eq + 1);
        if (key == "TITLE" && tags.title.empty()) {
            tags.title = value;
        } else if (key == "ARTIST" && tags.artist.empty()) {
            tags.artist = value;
        } else if (key == "ALBUM" && tags.album.empty()) {
            tags.album = value;
        }
    }
}

void parse_flac_picture(const std::vector<uint8_t>& d, TrackTags& tags) {
    std::size_t pos = 0;
    if (d.size() < 8) {
        return;
    }
    const uint32_t picture_type = be32(&d[pos]);
    pos += 4;
    const uint32_t mime_len = be32(&d[pos]);
    pos += 4;
    if (pos + mime_len + 4 > d.size()) {
        return;
    }
    pos += mime_len;
    const uint32_t desc_len = be32(&d[pos]);
    pos += 4;
    if (pos + desc_len + 20 > d.size()) {
        return;
    }
    pos += desc_len;
    pos += 16;  // width, height, depth, colors
    const uint32_t data_len = be32(&d[pos]);
    pos += 4;
    if (pos + data_len > d.size()) {
        return;
    }
    maybe_take_cover(tags, &d[pos], data_len, picture_type);
}

bool read_flac(std::ifstream& file, TrackTags& tags) {
    file.seekg(0);
    char magic[4];
    file.read(magic, 4);
    if (file.gcount() != 4 || std::memcmp(magic, "fLaC", 4) != 0) {
        return false;
    }
    while (file) {
        uint8_t header[4];
        file.read(reinterpret_cast<char*>(header), 4);
        if (file.gcount() != 4) {
            break;
        }
        const bool last = (header[0] & 0x80) != 0;
        const uint8_t type = header[0] & 0x7F;
        const uint32_t len = be24(&header[1]);

        if (len > kMaxBlock) {
            file.seekg(len, std::ios::cur);
        } else {
            std::vector<uint8_t> data(len);
            if (len > 0) {
                file.read(reinterpret_cast<char*>(data.data()), len);
                if (static_cast<uint32_t>(file.gcount()) != len) {
                    break;
                }
            }
            if (type == 4) {
                parse_vorbis_comment(data, tags);
            } else if (type == 6) {
                parse_flac_picture(data, tags);
            }
        }
        if (last) {
            break;
        }
    }
    return true;
}

// ---- ID3v2 (MP3) ----

void parse_apic(const uint8_t* d, std::size_t n, TrackTags& tags) {
    if (n < 4) {
        return;
    }
    std::size_t pos = 0;
    const uint8_t enc = d[pos++];

    // MIME type: null-terminated Latin-1.
    std::size_t mime_end = pos;
    while (mime_end < n && d[mime_end] != 0) {
        ++mime_end;
    }
    if (mime_end >= n) {
        return;
    }
    pos = mime_end + 1;
    if (pos >= n) {
        return;
    }
    const uint8_t picture_type = d[pos++];

    // Description: null-terminated; terminator is 2 bytes for UTF-16 encodings.
    if (enc == 1 || enc == 2) {
        while (pos + 1 < n && !(d[pos] == 0 && d[pos + 1] == 0)) {
            pos += 2;
        }
        pos += 2;
    } else {
        while (pos < n && d[pos] != 0) {
            ++pos;
        }
        pos += 1;
    }
    if (pos >= n) {
        return;
    }
    maybe_take_cover(tags, d + pos, n - pos, picture_type);
}

bool read_id3v2(std::ifstream& file, TrackTags& tags) {
    file.seekg(0);
    uint8_t head[10];
    file.read(reinterpret_cast<char*>(head), 10);
    if (file.gcount() != 10 || head[0] != 'I' || head[1] != 'D' || head[2] != '3') {
        return false;
    }
    const uint8_t major = head[3];
    const uint32_t size = synchsafe32(&head[6]);
    if (size == 0 || size > 64u * 1024 * 1024) {
        return false;
    }

    std::vector<uint8_t> body(size);
    file.read(reinterpret_cast<char*>(body.data()), size);
    if (static_cast<uint32_t>(file.gcount()) != size) {
        body.resize(static_cast<std::size_t>(file.gcount()));
    }

    std::size_t pos = 0;
    while (pos + 10 <= body.size()) {
        if (body[pos] == 0) {
            break;  // padding
        }
        char id[5] = {0};
        std::memcpy(id, &body[pos], 4);
        const uint32_t fsize = (major == 4) ? synchsafe32(&body[pos + 4]) : be32(&body[pos + 4]);
        pos += 10;
        if (fsize == 0 || pos + fsize > body.size()) {
            break;
        }
        const uint8_t* fd = &body[pos];
        const std::string fid(id);
        if (fid == "TIT2" && tags.title.empty()) {
            tags.title = trim(decode_id3_text(fd, fsize));
        } else if (fid == "TPE1" && tags.artist.empty()) {
            tags.artist = trim(decode_id3_text(fd, fsize));
        } else if (fid == "TALB" && tags.album.empty()) {
            tags.album = trim(decode_id3_text(fd, fsize));
        } else if (fid == "APIC") {
            parse_apic(fd, fsize, tags);
        }
        pos += fsize;
    }
    return true;
}

}  // namespace

TrackTags read_tags(const std::string& path) {
    TrackTags tags;
    std::ifstream file(path, std::ios::binary);
    if (!file) {
        return tags;
    }

    char magic[4] = {0};
    file.read(magic, 4);
    const std::streamsize got = file.gcount();

    if (got >= 3 && magic[0] == 'I' && magic[1] == 'D' && magic[2] == '3') {
        read_id3v2(file, tags);
    } else if (got == 4 && std::memcmp(magic, "fLaC", 4) == 0) {
        read_flac(file, tags);
    }
    return tags;
}

}  // namespace model
