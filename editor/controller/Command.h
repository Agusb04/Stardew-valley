#pragma once

#include <cstdint>

#include "common/map/MapData.h"

using ZoneId = Destination;

enum class LayerId : uint8_t { GROUND, OBJECTS, COLLISION };

inline Layer& layerOf(Zone& zone, LayerId id) {
    switch (id) {
        case LayerId::GROUND:
            return zone.ground;
        case LayerId::OBJECTS:
            return zone.objects;
        case LayerId::COLLISION:
            return zone.collision;
    }
    return zone.ground;
}

inline const Layer& layerOf(const Zone& zone, LayerId id) {
    switch (id) {
        case LayerId::GROUND:
            return zone.ground;
        case LayerId::OBJECTS:
            return zone.objects;
        case LayerId::COLLISION:
            return zone.collision;
    }
    return zone.ground;
}

class Command {
public:
    virtual ~Command() = default;

    virtual void apply(WorldMap& map) = 0;
    virtual void revert(WorldMap& map) = 0;
    virtual ZoneId zoneId() const = 0;
};
