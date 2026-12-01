/*
 * SPDX-FileCopyrightText: 2026 Julio Mauro
 *
 * SPDX-License-Identifier: MIT
 */

#include "audio_engine.h"

#include "miniaudio.h"

namespace model {

struct AudioEngine::Impl {
    ma_engine engine{};
    bool engine_ok = false;

    ma_sound sound{};
    bool sound_ok = false;

    float volume = 0.8F;
};

AudioEngine::AudioEngine() : impl_(std::make_unique<Impl>()) {}

AudioEngine::~AudioEngine() {
    if (impl_->sound_ok) {
        ma_sound_uninit(&impl_->sound);
    }
    if (impl_->engine_ok) {
        ma_engine_uninit(&impl_->engine);
    }
}

bool AudioEngine::init() {
    if (impl_->engine_ok) {
        return true;
    }
    if (ma_engine_init(nullptr, &impl_->engine) != MA_SUCCESS) {
        return false;
    }
    impl_->engine_ok = true;
    ma_engine_set_volume(&impl_->engine, impl_->volume);
    return true;
}

bool AudioEngine::load(const std::string& path) {
    if (!impl_->engine_ok && !init()) {
        return false;
    }
    if (impl_->sound_ok) {
        ma_sound_uninit(&impl_->sound);
        impl_->sound_ok = false;
    }

    const ma_uint32 flags = MA_SOUND_FLAG_STREAM;
    if (ma_sound_init_from_file(&impl_->engine, path.c_str(), flags, nullptr, nullptr,
                                &impl_->sound) != MA_SUCCESS) {
        return false;
    }
    impl_->sound_ok = true;
    return true;
}

void AudioEngine::play() {
    if (impl_->sound_ok) {
        ma_sound_start(&impl_->sound);
    }
}

void AudioEngine::pause() {
    if (impl_->sound_ok) {
        ma_sound_stop(&impl_->sound);  // keeps the cursor where it is
    }
}

void AudioEngine::toggle() {
    if (is_playing()) {
        pause();
    } else {
        play();
    }
}

void AudioEngine::stop() {
    if (impl_->sound_ok) {
        ma_sound_stop(&impl_->sound);
        ma_sound_seek_to_pcm_frame(&impl_->sound, 0);
    }
}

bool AudioEngine::is_playing() const {
    return impl_->sound_ok && ma_sound_is_playing(&impl_->sound);
}

bool AudioEngine::has_track() const {
    return impl_->sound_ok;
}

void AudioEngine::set_volume(float value) {
    if (value < 0.0F) {
        value = 0.0F;
    }
    if (value > 1.0F) {
        value = 1.0F;
    }
    impl_->volume = value;
    if (impl_->engine_ok) {
        ma_engine_set_volume(&impl_->engine, impl_->volume);
    }
}

float AudioEngine::volume() const {
    return impl_->volume;
}

double AudioEngine::position_seconds() const {
    float cursor = 0.0F;
    if (impl_->sound_ok) {
        ma_sound_get_cursor_in_seconds(&impl_->sound, &cursor);
    }
    return cursor;
}

double AudioEngine::duration_seconds() const {
    float length = 0.0F;
    if (impl_->sound_ok) {
        ma_sound_get_length_in_seconds(&impl_->sound, &length);
    }
    return length;
}

void AudioEngine::seek_seconds(double seconds) {
    if (!impl_->sound_ok) {
        return;
    }
    if (seconds < 0.0) {
        seconds = 0.0;
    }
    ma_uint32 sample_rate = 0;
    ma_sound_get_data_format(&impl_->sound, nullptr, nullptr, &sample_rate, nullptr, 0);
    if (sample_rate == 0) {
        sample_rate = ma_engine_get_sample_rate(&impl_->engine);
    }
    const auto frame = static_cast<ma_uint64>(seconds * sample_rate);
    ma_sound_seek_to_pcm_frame(&impl_->sound, frame);
}

bool AudioEngine::finished() const {
    return impl_->sound_ok && ma_sound_at_end(&impl_->sound);
}

}  // namespace model
