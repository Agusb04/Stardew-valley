#include "client/audio/AudioManager.h"

#include <SDL_mixer.h>

#include <algorithm>
#include <cstdint>
#include <iostream>
#include <memory>
#include <string>

#include "client/audio/AudioCatalog.h"
#include "client/audio/AudioDevice.h"
#include "client/audio/AudioResourceCache.h"

struct AudioManager::Impl {
    // Reverse destruction order: resources are freed before the device closes.
    AudioDevice device;
    AudioResourceCache resources;
};

AudioManager::AudioManager(const AudioConfig& config):
        impl(std::make_unique<Impl>()),
        musicVolume(config.music_volume),
        soundVolume(config.sound_volume) {
    if (isAvailable()) {
        setMusicVolume(musicVolume);
        setSoundVolume(soundVolume);
    }
}

AudioManager::~AudioManager() { impl->device.haltPlayback(); }

bool AudioManager::isAvailable() const { return impl->device.isAvailable(); }

void AudioManager::playMusic(MusicTrack track) {
    if (!isAvailable()) {
        return;
    }

    const std::string path = AudioCatalog::musicPath(track);
    if (path.empty()) {
        std::cerr << "Música no encontrada para la pista solicitada en assets/Audio/Music/."
                  << std::endl;
        return;
    }

    Mix_Music* music = impl->resources.loadMusic(path);
    if (music == nullptr) {
        return;
    }

    if (Mix_PlayMusic(music, -1) != 0) {
        std::cerr << "No se pudo reproducir la música '" << path << "': " << Mix_GetError()
                  << std::endl;
    }
}

void AudioManager::stopMusic() {
    if (isAvailable() && Mix_PlayingMusic() != 0) {
        Mix_HaltMusic();
    }
}

void AudioManager::playSound(SoundEffect effect) {
    playSound(AudioCatalog::soundEffectPath(effect));
}

void AudioManager::playSound(const std::string& path) {
    if (!isAvailable()) {
        return;
    }

    Mix_Chunk* sound = impl->resources.loadSound(path);
    if (sound == nullptr) {
        return;
    }

    if (Mix_PlayChannel(-1, sound, 0) == -1) {
        std::cerr << "No se pudo reproducir el efecto '" << path << "': " << Mix_GetError()
                  << std::endl;
    }
}

void AudioManager::playUiClick() { playSound(SoundEffect::UI_CLICK); }

void AudioManager::setMusicVolume(std::uint8_t volume) {
    musicVolume = std::min<std::uint8_t>(volume, 100);
    if (isAvailable()) {
        Mix_VolumeMusic(toMixerVolume(musicVolume));
    }
}

void AudioManager::setSoundVolume(std::uint8_t volume) {
    soundVolume = std::min<std::uint8_t>(volume, 100);
    if (isAvailable()) {
        Mix_Volume(-1, toMixerVolume(soundVolume));
    }
}

int AudioManager::toMixerVolume(std::uint8_t volume) {
    return static_cast<int>(volume) * MIX_MAX_VOLUME / 100;
}
