#include "client/audio/AudioManager.h"

#include <SDL.h>

#include <algorithm>
#include <array>
#include <filesystem>
#include <iostream>
#include <string>

namespace {
constexpr int AUDIO_FREQUENCY = 44100;
constexpr int AUDIO_CHANNELS = 2;
constexpr int AUDIO_CHUNK_SIZE = 2048;
}  // namespace

AudioManager::AudioManager(const AudioConfig& config):
        musicVolume(config.music_volume), soundVolume(config.sound_volume) {
    if ((SDL_WasInit(SDL_INIT_AUDIO) & SDL_INIT_AUDIO) == 0) {
        if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) {
            std::cerr << "No se pudo inicializar SDL audio: " << SDL_GetError() << std::endl;
            return;
        }
        initializedAudioSubsystem = true;
    }

    if (Mix_OpenAudio(AUDIO_FREQUENCY, MIX_DEFAULT_FORMAT, AUDIO_CHANNELS, AUDIO_CHUNK_SIZE) != 0) {
        std::cerr << "No se pudo inicializar SDL_mixer: " << Mix_GetError() << std::endl;
        if (initializedAudioSubsystem) {
            SDL_QuitSubSystem(SDL_INIT_AUDIO);
            initializedAudioSubsystem = false;
        }
        return;
    }

    available = true;
    setMusicVolume(musicVolume);
    setSoundVolume(soundVolume);
}

AudioManager::~AudioManager() {
    stopMusic();

    for (auto& [path, music]: musicCache) {
        static_cast<void>(path);
        Mix_FreeMusic(music);
    }
    for (auto& [path, sound]: soundCache) {
        static_cast<void>(path);
        Mix_FreeChunk(sound);
    }

    if (available) {
        Mix_CloseAudio();
    }
    if (initializedAudioSubsystem) {
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
    }
}

void AudioManager::playMusic(MusicTrack track) {
    if (!available) {
        return;
    }

    std::string path;
    switch (track) {
        case MusicTrack::STARTUP:
            path = startupMusicPath();
            break;
    }

    if (path.empty()) {
        std::cerr << "Música de inicio no encontrada. Copiá startup.ogg, startup.mp3 o "
                     "startup.wav en assets/Audio/Music/."
                  << std::endl;
        return;
    }

    Mix_Music* music = loadMusic(path);
    if (music == nullptr) {
        return;
    }

    if (Mix_PlayMusic(music, -1) != 0) {
        std::cerr << "No se pudo reproducir la música '" << path << "': " << Mix_GetError()
                  << std::endl;
    }
}

void AudioManager::stopMusic() {
    if (available && Mix_PlayingMusic() != 0) {
        Mix_HaltMusic();
    }
}

void AudioManager::playSound(const std::string& path) {
    if (!available) {
        return;
    }

    Mix_Chunk* sound = loadSound(path);
    if (sound == nullptr) {
        return;
    }

    if (Mix_PlayChannel(-1, sound, 0) == -1) {
        std::cerr << "No se pudo reproducir el efecto '" << path << "': " << Mix_GetError()
                  << std::endl;
    }
}

void AudioManager::playUiClick() { playSound("assets/Audio/SFX/selector_click.wav"); }

void AudioManager::setMusicVolume(std::uint8_t volume) {
    musicVolume = std::min<std::uint8_t>(volume, 100);
    if (available) {
        Mix_VolumeMusic(toMixerVolume(musicVolume));
    }
}

void AudioManager::setSoundVolume(std::uint8_t volume) {
    soundVolume = std::min<std::uint8_t>(volume, 100);
    if (available) {
        Mix_Volume(-1, toMixerVolume(soundVolume));
    }
}

std::string AudioManager::startupMusicPath() {
    constexpr std::array<const char*, 3> candidates = {"assets/Audio/Music/startup.ogg",
                                                       "assets/Audio/Music/startup.mp3",
                                                       "assets/Audio/Music/startup.wav"};

    for (const char* path: candidates) {
        if (std::filesystem::exists(path)) {
            return path;
        }
    }
    return {};
}

Mix_Music* AudioManager::loadMusic(const std::string& path) {
    const auto found = musicCache.find(path);
    if (found != musicCache.end()) {
        return found->second;
    }

    if (!std::filesystem::exists(path)) {
        std::cerr << "Música no encontrada: " << path
                  << ". Copiá el archivo en esa ruta para habilitarla." << std::endl;
        return nullptr;
    }

    Mix_Music* music = Mix_LoadMUS(path.c_str());
    if (music == nullptr) {
        std::cerr << "No se pudo cargar la música '" << path << "': " << Mix_GetError()
                  << std::endl;
        return nullptr;
    }

    musicCache.emplace(path, music);
    return music;
}

Mix_Chunk* AudioManager::loadSound(const std::string& path) {
    const auto found = soundCache.find(path);
    if (found != soundCache.end()) {
        return found->second;
    }

    if (!std::filesystem::exists(path)) {
        std::cerr << "Efecto de sonido no encontrado: " << path << std::endl;
        return nullptr;
    }

    Mix_Chunk* sound = Mix_LoadWAV(path.c_str());
    if (sound == nullptr) {
        std::cerr << "No se pudo cargar el efecto '" << path << "': " << Mix_GetError()
                  << std::endl;
        return nullptr;
    }

    soundCache.emplace(path, sound);
    return sound;
}

int AudioManager::toMixerVolume(std::uint8_t volume) {
    return static_cast<int>(volume) * MIX_MAX_VOLUME / 100;
}
