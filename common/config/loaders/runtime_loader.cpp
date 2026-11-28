#include "common/config/loaders/runtime_loader.h"

#include <cstdint>
#include <stdexcept>
#include <string>
#include <utility>

#include "common/config/parsing/toml_reader.h"

namespace config_detail {

void load_audio(const toml::table& root, GameConfig& config) {
    const toml::table& audio = require_table(root, "audio");

    config.audio.sound_volume = checked_uint8(require_integer(audio, "sound_volume", "[audio]"),
                                              "audio.sound_volume", 0, 100);
    config.audio.music_volume = checked_uint8(require_integer(audio, "music_volume", "[audio]"),
                                              "audio.music_volume", 0, 100);
}

// Sección opcional: si falta, se usa la carpeta por defecto.
void load_persistence(const toml::table& root, GameConfig& config) {
    if (root.get("persistence") == nullptr) {
        return;
    }
    const toml::table& persistence = require_table(root, "persistence");
    std::string save_dir = require_string(persistence, "save_dir", "[persistence]");
    if (save_dir.empty()) {
        throw std::runtime_error("persistence.save_dir no puede estar vacío");
    }
    config.persistence.save_dir = std::move(save_dir);
}

// Sección opcional: si falta, se usan la carpeta y el mundo por defecto.
void load_maps(const toml::table& root, GameConfig& config) {
    if (root.get("maps") == nullptr) {
        return;
    }
    const toml::table& maps = require_table(root, "maps");
    std::string dir = require_string(maps, "dir", "[maps]");
    std::string default_map = require_string(maps, "default_map", "[maps]");
    if (dir.empty()) {
        throw std::runtime_error("maps.dir no puede estar vacío");
    }
    if (default_map.empty()) {
        throw std::runtime_error("maps.default_map no puede estar vacío");
    }
    config.maps.dir = std::move(dir);
    config.maps.default_map = std::move(default_map);
}

}  // namespace config_detail
