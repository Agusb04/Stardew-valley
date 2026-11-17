#pragma once

#include <cstdint>

#include "common/map/MapData.h"

enum class LayerId : uint8_t {
    GROUND,    // el suelo
    OBJECTS,   // los objetos que están encima del suelo
    COLLISION  // por dónde se puede caminar (0 libre, 1 bloqueado)
};

// Devuelve la capa pedida de una zona. Hay dos versiones: una para poder modificar la zona y otra
inline Layer& layerOf(Zone& zone, LayerId id) {
    switch (id) {
        case LayerId::GROUND:
            return zone.ground;
        case LayerId::OBJECTS:
            return zone.objects;
        case LayerId::COLLISION:
            return zone.collision;
    }
    return zone.ground;  // no se llega acá; el compilador lo pide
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
    return zone.ground;  // no se llega acá; el compilador lo pide
}
