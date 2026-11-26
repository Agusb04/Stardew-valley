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

    const std::string path = musicPath(track);
    if (path.empty()) {
        std::cerr << "Música no encontrada para la pista solicitada en assets/Audio/Music/."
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

void AudioManager::playSound(SoundEffect effect) { playSound(soundEffectPath(effect)); }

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

void AudioManager::playUiClick() { playSound(SoundEffect::UI_CLICK); }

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

std::string AudioManager::musicPath(MusicTrack track) {
    std::array<const char*, 4> candidates{};

    switch (track) {
        case MusicTrack::STARTUP:
            candidates = {"assets/Audio/Music/startup_new.mp3", "assets/Audio/Music/startup.ogg",
                          "assets/Audio/Music/startup.mp3", "assets/Audio/Music/startup.wav"};
            break;
        case MusicTrack::STARTUP_INDIO:
            candidates = {"assets/Audio/Music/startup_indio.mp3",
                          "assets/Audio/Music/startup_new.mp3", "assets/Audio/Music/startup.ogg"};
            break;
        case MusicTrack::TOWN:
            candidates = {"assets/Audio/Music/town.ogg", "assets/Audio/Music/town.mp3",
                          "assets/Audio/Music/town.wav"};
            break;
        case MusicTrack::DUNGEON:
            candidates = {"assets/Audio/Music/dungeon.ogg", "assets/Audio/Music/dungeon.mp3",
                          "assets/Audio/Music/dungeon.wav"};
            break;
        case MusicTrack::GENERAL:
            candidates = {"assets/Audio/Music/general.ogg", "assets/Audio/Music/general.mp3",
                          "assets/Audio/Music/general.wav"};
            break;
        case MusicTrack::TOWN_INDIO:
            candidates = {"assets/Audio/Music/town_indio.mp3", "assets/Audio/Music/town.mp3",
                          "assets/Audio/Music/town.ogg"};
            break;
        case MusicTrack::GENERAL_INDIO:
            candidates = {"assets/Audio/Music/general_indio.mp3", "assets/Audio/Music/general.mp3",
                          "assets/Audio/Music/general.ogg"};
            break;
    }

    for (const char* path: candidates) {
        if (path != nullptr && std::filesystem::exists(path)) {
            return path;
        }
    }
    return {};
}

const char* AudioManager::soundEffectPath(SoundEffect effect) {
    switch (effect) {
        case SoundEffect::UI_CLICK:
            return "assets/Audio/SFX/selector_click.wav";
        case SoundEffect::SELECT_SLOT:
            return "assets/Audio/SFX/select_slot.wav";
        case SoundEffect::TOOL_USE:
            return "assets/Audio/SFX/tool_use.wav";
        case SoundEffect::WATERING_CAN:
            return "assets/Audio/SFX/watering_can.wav";
        case SoundEffect::PLANT_CROP:
            return "assets/Audio/SFX/plant_crop.wav";
        case SoundEffect::HARVEST_CROP:
            return "assets/Audio/SFX/harvest_crop.wav";
        case SoundEffect::ATTACK:
            return "assets/Audio/SFX/attack.wav";
        case SoundEffect::COLLECT_ANIMAL_PRODUCT:
            return "assets/Audio/SFX/collect_animal_product.wav";
        case SoundEffect::NPC_INTERACT:
            return "assets/Audio/SFX/npc_interact.wav";
        case SoundEffect::CHEST_OPEN:
            return "assets/Audio/SFX/chest_open.wav";
        case SoundEffect::PLACE_DECORATION:
            return "assets/Audio/SFX/place_decoration.wav";
        case SoundEffect::GIFT:
            return "assets/Audio/SFX/gift.wav";
        case SoundEffect::DONATE:
            return "assets/Audio/SFX/donate.wav";
        case SoundEffect::END_DAY:
            return "assets/Audio/SFX/end_day.wav";
    }

    return "";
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
