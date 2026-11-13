#pragma once

#include <array>
#include <cstdint>
#include <string_view>

namespace SaveFormat {

inline constexpr std::uint32_t SCHEMA_VERSION = 1;
inline constexpr std::string_view ROOT_DIRECTORY = "saves";
inline constexpr std::string_view MAIN_FILE = "game.save";

struct ComponentFile {
    std::string_view key;
    std::string_view fileName;
};

// El archivo principal contiene metadatos de la partida y referencias a estos archivos.
// El contenido de cada componente se completa en la card que serializa/restaura el estado.
inline constexpr std::array<ComponentFile, 5> COMPONENT_FILES{{
        {"players", "players.save"},
        {"farm", "farm.save"},
        {"dungeon", "dungeon.save"},
        {"community", "community.save"},
        {"merchants", "merchants.save"},
}};

}  // namespace SaveFormat
