#pragma once

#include <cstdint>
#include <optional>
#include <vector>

#include "common/map/MapData.h"

struct WorldRect {
    int32_t x;
    int32_t y;
    int32_t width;
    int32_t height;
};

struct Seam {
    MapZone first;
    MapZone second;
    int32_t fromX;
    int32_t fromY;
    int32_t toX;
    int32_t toY;
    int32_t openings;
    int32_t mismatches;
};

bool isWalkableCell(const Zone& zone, int32_t x, int32_t y);

std::optional<WorldRect> placedRect(const WorldMap& map, MapZone zone);

std::vector<Seam> findSeams(const WorldMap& map);
