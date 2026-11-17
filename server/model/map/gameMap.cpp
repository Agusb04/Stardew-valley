#include "server/model/map/gameMap.h"

#include <stdexcept>
#include <unordered_map>

#include "common/constants/model/DungeonLimits.h"
#include "common/constants/model/MapLayout.h"

GameMap::GameMap() { initializeDefaultPois(); }
// Posiciones provisorias (ver MapLayout): más adelante GameMap las leerá de un archivo de mapa.
void GameMap::initializeDefaultPois() {
    pointsOfInterest[PointOfInterest::FARM_HOUSE] = {MapLayout::FARM_HOUSE, MapZone::FARM, 0};
    pointsOfInterest[PointOfInterest::PLAYER_BED] = {MapLayout::PLAYER_BED, MapZone::FARM, 0};

    pointsOfInterest[PointOfInterest::MARKET_PIERRE] = {MapLayout::MARKET_PIERRE,
                                                        MapZone::TOWN_MARKET, 0};
    pointsOfInterest[PointOfInterest::MARKET_CLINT] = {MapLayout::MARKET_CLINT,
                                                       MapZone::TOWN_MARKET, 0};
    pointsOfInterest[PointOfInterest::MARKET_MARNIE] = {MapLayout::MARKET_MARNIE,
                                                        MapZone::TOWN_MARKET, 0};
    pointsOfInterest[PointOfInterest::MARKET_ROBIN] = {MapLayout::MARKET_ROBIN,
                                                       MapZone::TOWN_MARKET, 0};

    pointsOfInterest[PointOfInterest::COMMUNITY_CENTER_ENTRANCE] = {
            MapLayout::COMMUNITY_CENTER_ENTRANCE, MapZone::COMMUNITY_CENTER, 0};

    pointsOfInterest[PointOfInterest::DUNGEON_ENTRANCE] = {MapLayout::DUNGEON_ENTRANCE,
                                                           MapZone::DUNGEON, DUNGEON_MIN_LEVEL};
}

void GameMap::updatePlayerPosition(uint16_t playerId, const MapPosition& newPos) {
    playerPositions[playerId] = newPos;
}

void GameMap::removePlayer(uint16_t playerId) { playerPositions.erase(playerId); }

const std::unordered_map<uint16_t, MapPosition>& GameMap::getAllPlayerPositions() const {
    return playerPositions;
}

MapPosition GameMap::getPoiPosition(PointOfInterest poi) const {
    auto it = pointsOfInterest.find(poi);
    if (it != pointsOfInterest.end()) {
        return it->second;
    }
    // Todos los POI se registran en initializeDefaultPois: llegar acá es un error de programación
    // y no conviene ocultarlo devolviendo una posición cualquiera.
    throw std::out_of_range("Punto de interés no registrado en el mapa");
}

bool GameMap::isPositionWalkable(const MapPosition& pos) {
    if (pos.position.x < 0.0f || pos.position.y < 0.0f) {
        return false;
    }

    switch (pos.zone) {
        case MapZone::FARM:
            return pos.position.x <= MapLayout::FARM_SIZE && pos.position.y <= MapLayout::FARM_SIZE;
        case MapZone::TOWN_MARKET:
            return pos.position.x <= MapLayout::TOWN_MARKET_SIZE &&
                   pos.position.y <= MapLayout::TOWN_MARKET_SIZE;
        case MapZone::COMMUNITY_CENTER:
            return pos.position.x <= MapLayout::COMMUNITY_CENTER_SIZE &&
                   pos.position.y <= MapLayout::COMMUNITY_CENTER_SIZE;
        case MapZone::DUNGEON:
            return pos.position.x <= MapLayout::DUNGEON_SIZE &&
                   pos.position.y <= MapLayout::DUNGEON_SIZE &&
                   (pos.dungeonLevel >= DUNGEON_MIN_LEVEL && pos.dungeonLevel <= DUNGEON_MAX_LEVEL);
        case MapZone::CABIN:
        case MapZone::PIERRE_LAND:
        case MapZone::CLINT_LAND:
        case MapZone::MARNIE_LAND:
        case MapZone::ROBIN_LAND:
        case MapZone::COMMUNITY_CENTER_LAND:
        case MapZone::DUNGEON_LAND:
        case MapZone::PIERRE_SHOP:
        case MapZone::CLINT_SHOP:
        case MapZone::MARNIE_SHOP:
        case MapZone::ROBIN_SHOP:
            // Provisorio: el servidor todavía no usa las zonas del mapa mundi del editor.
            return false;
    }
    return false;
}

bool GameMap::isInInteractionRange(const MapPosition& pos1, const MapPosition& pos2,
                                   float maxDistance) {
    // Solo se puede interactuar si están en la misma zona y nivel de mazmorra
    if (pos1.zone != pos2.zone || pos1.dungeonLevel != pos2.dungeonLevel) {
        return false;
    }

    float dx = pos2.position.x - pos1.position.x;
    float dy = pos2.position.y - pos1.position.y;
    return (dx * dx + dy * dy) <= (maxDistance * maxDistance);
}
