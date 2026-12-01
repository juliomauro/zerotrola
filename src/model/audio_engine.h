/*
 * SPDX-FileCopyrightText: 2026 Julio Mauro
 *
 * SPDX-License-Identifier: MIT
 *
 * Zerotrola audio engine: thin RAII wrapper around miniaudio's high-level
 * ma_engine/ma_sound API. Decodes MP3/FLAC/WAV, streams from disk, and exposes
 * play/pause/seek/volume plus position/duration/finished queries for the UI.
 */

#pragma once

#include <memory>
#include <string>

namespace model {

class AudioEngine {
public:
    AudioEngine();
    ~AudioEngine();

    AudioEngine(const AudioEngine&) = delete;
    AudioEngine& operator=(const AudioEngine&) = delete;

    // Brings up the audio device. Safe to call more than once. Returns false if
    // the backend could not be initialised (e.g. no audio device).
    bool init();

    // Loads a file as the current track (streamed). Replaces any previous track.
    // Does not start playback. Returns false if the file could not be opened.
    bool load(const std::string& path);

    void play();
    void pause();
    void toggle();
    void stop();  // stop and rewind to the start of the current track

    bool is_playing() const;
    bool has_track() const;

    void set_volume(float value);  // clamped to [0, 1]
    float volume() const;

    double position_seconds() const;
    double duration_seconds() const;
    void seek_seconds(double seconds);

    // True once the current track has played through to the end (and is not
    // looping). The UI polls this to auto-advance the queue.
    bool finished() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}  // namespace model
