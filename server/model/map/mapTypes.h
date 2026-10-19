#pragma once

#include <cstdint>
#include <string>

enum class MapZone : uint8_t {
    FARM,         // Granja (casa, cultivos, animales)
    TOWN_MARKET,  // Mercado (Marnie, Clint, Pierre, Robin)
    COMMUNITY_CENTER,
    DUNGEON  // Mazmorra (niveles 1 a 10)
};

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

enum class PointOfInterest : uint8_t {
    FARM_HOUSE,
    PLAYER_BED,
    MARKET_PIERRE,
    MARKET_CLINT,
    MARKET_MARNIE,
    MARKET_ROBIN,
    COMMUNITY_CENTER_ENTRANCE,
    DUNGEON_ENTRANCE
};