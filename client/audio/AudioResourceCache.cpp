#include "client/audio/AudioResourceCache.h"

#include <filesystem>
#include <iostream>
#include <string>
#include <utility>

Mix_Music* AudioResourceCache::loadMusic(const std::string& path) {
    const auto found = musicCache.find(path);
    if (found != musicCache.end()) {
        return found->second.get();
    }

    if (!std::filesystem::exists(path)) {
        std::cerr << "Música no encontrada: " << path
                  << ". Copiá el archivo en esa ruta para habilitarla." << std::endl;
        return nullptr;
    }

    MusicPtr music(Mix_LoadMUS(path.c_str()));
    if (music == nullptr) {
        std::cerr << "No se pudo cargar la música '" << path << "': " << Mix_GetError()
                  << std::endl;
        return nullptr;
    }

    return musicCache.emplace(path, std::move(music)).first->second.get();
}

Mix_Chunk* AudioResourceCache::loadSound(const std::string& path) {
    const auto found = soundCache.find(path);
    if (found != soundCache.end()) {
        return found->second.get();
    }

    if (!std::filesystem::exists(path)) {
        std::cerr << "Efecto de sonido no encontrado: " << path << std::endl;
        return nullptr;
    }

    SoundPtr sound(Mix_LoadWAV(path.c_str()));
    if (sound == nullptr) {
        std::cerr << "No se pudo cargar el efecto '" << path << "': " << Mix_GetError()
                  << std::endl;
        return nullptr;
    }

    return soundCache.emplace(path, std::move(sound)).first->second.get();
}
