#include "server/model/map/gameMap.h"

#include <unordered_map>

GameMap::GameMap() { initializeDefaultPois(); }
// por ahora harcodeadas mas adelante GameMap leera las posiciones directamente desde el archivo de
// Configuracion/Mapa(.tom o formato editor)
void GameMap::initializeDefaultPois() {
    pointsOfInterest[PointOfInterest::FARM_HOUSE] = {{100.0f, 100.0f}, MapZone::FARM, 0};
    pointsOfInterest[PointOfInterest::PLAYER_BED] = {{105.0f, 105.0f}, MapZone::FARM, 0};

    pointsOfInterest[PointOfInterest::MARKET_PIERRE] = {{200.0f, 300.0f}, MapZone::TOWN_MARKET, 0};
    pointsOfInterest[PointOfInterest::MARKET_CLINT] = {{250.0f, 300.0f}, MapZone::TOWN_MARKET, 0};
    pointsOfInterest[PointOfInterest::MARKET_MARNIE] = {{200.0f, 350.0f}, MapZone::TOWN_MARKET, 0};
    pointsOfInterest[PointOfInterest::MARKET_ROBIN] = {{250.0f, 350.0f}, MapZone::TOWN_MARKET, 0};

    pointsOfInterest[PointOfInterest::COMMUNITY_CENTER_ENTRANCE] = {
            {400.0f, 150.0f}, MapZone::COMMUNITY_CENTER, 0};

    pointsOfInterest[PointOfInterest::DUNGEON_ENTRANCE] = {{50.0f, 50.0f}, MapZone::DUNGEON, 1};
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
    return {{0.0f, 0.0f}, MapZone::FARM, 1};
}

bool GameMap::isPositionWalkable(const MapPosition& pos) {
    if (pos.position.x < 0.0f || pos.position.y < 0.0f) {
        return false;
    }

    switch (pos.zone) {
        case MapZone::FARM:
            return pos.position.x <= 1000.0f && pos.position.y <= 1000.0f;
        case MapZone::TOWN_MARKET:
            return pos.position.x <= 800.0f && pos.position.y <= 800.0f;
        case MapZone::COMMUNITY_CENTER:
            return pos.position.x <= 600.0f && pos.position.y <= 600.0f;
        case MapZone::DUNGEON:
            return pos.position.x <= 500.0f && pos.position.y <= 500.0f &&
                   (pos.dungeonLevel >= 1 && pos.dungeonLevel <= 10);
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
