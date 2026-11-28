#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "common/map/MapData.h"

class MapValidator {
public:

    static std::vector<std::string> validate(const WorldMap& map, std::size_t maxPlayers);
};
