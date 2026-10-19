#pragma once

#include <cstdint>
#include <string>

#include "common/constants/MapZone.h"
#include "common/constants/PointOfInterest.h"

struct MapPosition {
    float x{0.0f};
    float y{0.0f};
    MapZone zone{MapZone::FARM};
    uint8_t dungeonLevel{0};  // 0 = Superficie | 1 a 10 = Niveles de la Mazmorra

    bool operator==(const MapPosition& other) const {
        return zone == other.zone && dungeonLevel == other.dungeonLevel && x == other.x &&
               y == other.y;
    }
};