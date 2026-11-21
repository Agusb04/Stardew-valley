#pragma once

#include <filesystem>

#include "common/map/MapData.h"

// Lee y escribe un WorldMap en formato TOML. Misma forma que ConfigLoader: si el archivo no
// existe, está mal formado o le falta algún dato, load() tira std::runtime_error.
class MapSerializer {
public:
    // Versión del formato del archivo (clave `format`). Los mundos guardados con otra versión se
    // rechazan: no hay migración.
    static constexpr int FORMAT_VERSION = 2;

    static WorldMap load(const std::filesystem::path& path);
    static void save(const WorldMap& map, const std::filesystem::path& path);
};
