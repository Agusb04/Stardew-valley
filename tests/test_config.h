#pragma once

#include <algorithm>
#include <filesystem>
#include <iterator>
#include <stdexcept>
#include <string>

#include "common/config/config_loader.h"
#include "common/config/game_config.h"

inline GameConfig makeTestConfig() {
    static constexpr const char* CANDIDATES[] = {"config/game.toml", "../config/game.toml",
                                                 "../../config/game.toml"};

    const auto* const end = std::end(CANDIDATES);
    const auto* const found = std::find_if(std::begin(CANDIDATES), end, [](const char* path) {
        return std::filesystem::exists(path);
    });

    if (found == end) {
        throw std::runtime_error("No se encontró config/game.toml para los tests");
    }
    GameConfig config = ConfigLoader::load(*found);
#ifdef TALLER_SOURCE_DIR
    // Los tests leen el mundo de ejemplo directamente del repo (sin depender de la carpeta build).
    config.maps.dir = std::string(TALLER_SOURCE_DIR) + "/common/map";
#endif
    return config;
}
