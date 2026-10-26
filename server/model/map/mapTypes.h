#pragma once

#include <cstdint>
#include <string>

#include "common/constants/model/MapZone.h"
#include "common/constants/model/PointOfInterest.h"
#include "common/constants/model/Position.h"

struct MapPosition {
    Position position{0.0f, 0.0f};
    MapZone zone{MapZone::FARM};
    uint8_t dungeonLevel{0};  // 0 = Superficie | 1 a 10 = Niveles de la Mazmorra

    bool operator==(const MapPosition& other) const {
        return zone == other.zone && dungeonLevel == other.dungeonLevel &&
               position.x == other.position.x && position.y == other.position.y;
    }
};
