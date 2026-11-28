#pragma once

#include <filesystem>

#include "common/map/MapData.h"

class MapSerializer {
public:

    static constexpr int FORMAT_VERSION = 2;

    static WorldMap load(const std::filesystem::path& path);
    static void save(const WorldMap& map, const std::filesystem::path& path);
};
