#pragma once

#include <cstdint>
#include <unordered_map>
#include <vector>

#include "server/model/map/mapTypes.h"

class GameMap {
private:
    std::unordered_map<PointOfInterest, MapPosition> pointsOfInterest;

    std::unordered_map<uint16_t, MapPosition> playerPositions;

    void initializeDefaultPois();

public:
    GameMap();

    // Actualización de ubicación en tiempo real
    void updatePlayerPosition(uint16_t playerId, const MapPosition& newPos);
    void removePlayer(uint16_t playerId);

    // Consultas para la renderización del Mapa general (Multiplayer)
    const std::unordered_map<uint16_t, MapPosition>& getAllPlayerPositions() const;
    MapPosition getPoiPosition(PointOfInterest poi) const;

    // Validaciones espaciales y colisiones
    static bool isPositionWalkable(const MapPosition& pos);

    // Método estático utilitario para comprobar rangos de interacción (ej. interacciones con
    // comerciantes o cofres)
    static bool isInInteractionRange(const MapPosition& pos1, const MapPosition& pos2,
                                     float maxDistance);
};
