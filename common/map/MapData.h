#pragma once
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "common/constants/model/DungeonLimits.h"
#include "common/constants/model/MapZone.h"

enum class MarkerType : uint8_t { CABIN, BED, NPC, DOOR, STAIRS };

enum class NpcType : uint8_t { MARNIE, CLINT, PIERRE, ROBIN };

struct Destination {
    MapZone zone;
    uint8_t level = 0;
};

struct Marker {
    MarkerType type;
    int32_t x;
    int32_t y;
    std::optional<Destination> destination;
    std::optional<NpcType> npc;
};

inline int32_t arrivalX(const Marker& marker) { return marker.x; }
inline int32_t arrivalY(const Marker& marker) { return marker.y + 1; }

struct PlacedSprite {
    std::string sprite;
    int32_t x;
    int32_t y;
    int32_t width;
    int32_t height;
};

struct Layer {
    std::vector<uint16_t> cells;
};

struct Zone {
    std::string name;
    MapZone type;
    int32_t width;
    int32_t height;
    Layer ground;
    Layer objects;
    Layer collision;
    std::vector<Marker> markers;

    std::vector<PlacedSprite> sprites;

    size_t index(int32_t x, int32_t y) const {
        return static_cast<size_t>(y) * static_cast<size_t>(width) + static_cast<size_t>(x);
    }
};

struct Placement {
    MapZone zone;
    int32_t x;
    int32_t y;
};

struct WorldMap {
    std::string name;

    std::vector<Zone> zones;
    std::vector<Zone> dungeon;

    std::vector<Placement> layout;

    const Zone* findZone(MapZone type, uint8_t level) const {
        if (type == MapZone::DUNGEON) {
            if (level < DUNGEON_MIN_LEVEL || level > dungeon.size()) {
                return nullptr;
            }
            return &dungeon[static_cast<size_t>(level) - 1];
        }
        if (level != 0) {
            return nullptr;
        }
        for (const Zone& zone: zones) {
            // cppcheck-suppress useStlAlgorithm
            if (zone.type == type) {
                return &zone;
            }
        }
        return nullptr;
    }

    Zone* findZone(MapZone type, uint8_t level) {
        return const_cast<Zone*>(std::as_const(*this).findZone(type, level));
    }

    const Placement* findPlacement(MapZone type) const {
        for (const Placement& placement: layout) {
            // cppcheck-suppress useStlAlgorithm
            if (placement.zone == type) {
                return &placement;
            }
        }
        return nullptr;
    }

    Placement* findPlacement(MapZone type) {
        return const_cast<Placement*>(std::as_const(*this).findPlacement(type));
    }
};
