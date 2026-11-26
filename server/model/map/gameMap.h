#pragma once

#include <cstdint>
#include <memory>
#include <optional>
#include <unordered_map>
#include <vector>

#include "common/constants/model/Position.h"
#include "common/map/MapData.h"
#include "server/model/map/mapTypes.h"

// El mapa de UNA partida. Se arma a partir de un WorldMap (el archivo que genera el editor) y
// responde tres preguntas: ¿se puede caminar por acá?, ¿a dónde lleva este paso? (otra zona vecina,
// una puerta o una escalera) y ¿dónde están los puntos de interés (cama, comerciantes...)?
//
// Unidades: una unidad de posición es una celda del mapa (ver TileGrid::TILE_SIZE). La celda
// (x, y) del editor ocupa las posiciones [x, x + 1) y [y, y + 1).
class GameMap {
public:
    // Resultado de un paso de movimiento válido.
    struct Step {
        MapPosition destination;
        // true si el paso cruzó una puerta o una escalera: cambia de zona (o de nivel) y el jugador
        // aparece frente a la puerta de llegada. Es false si se movió dentro de la zona o cruzó
        // caminando el borde hacia una zona exterior vecina.
        bool throughPortal{false};
    };

    // El mundo es compartido y de solo lectura: varias partidas pueden usar el mismo.
    explicit GameMap(std::shared_ptr<const WorldMap> world);

    // Actualización de ubicación en tiempo real
    void updatePlayerPosition(uint16_t playerId, const MapPosition& newPos);
    void removePlayer(uint16_t playerId);

    // Consultas para la renderización del Mapa general (Multiplayer)
    const std::unordered_map<uint16_t, MapPosition>& getAllPlayerPositions() const;
    MapPosition getPoiPosition(PointOfInterest poi) const;
    // Dónde se para cada jugador frente a su cama: una por cada cama de la cabaña, en el orden en
    // que las puso el editor. Nunca está vacía.
    const std::vector<MapPosition>& getPlayerBeds() const { return playerBeds; }

    const WorldMap& getWorld() const { return *world; }

    // La posición cae dentro de una zona que existe y la celda no está bloqueada.
    bool isPositionWalkable(const MapPosition& pos) const;
    // Chequea el paso con un margen hacia adelante para que el sprite no invada la celda de pared.
    bool isStepClear(const MapPosition& from, const Position& next) const;

    // Resuelve un paso de `from` a la posición `next` (en coordenadas de la zona de `from`):
    //  - dentro de la zona: válido si la celda no está bloqueada;
    //  - sobre una puerta o escalera: lleva a la zona de destino, frente a la puerta que vuelve;
    //  - fuera del borde de una zona exterior: pasa a la zona exterior vecina del mapa mundi si la
    //    celda de enfrente se puede caminar;
    //  - en cualquier otro caso devuelve nullopt (el paso no se hace).
    std::optional<Step> resolveStep(const MapPosition& from, const Position& next) const;

    // Dónde aparece quien llega a la zona (toZone, toLevel) viniendo de (fromZone, fromLevel):
    // frente a la puerta o escalera de la zona de destino que vuelve a la de origen. nullopt si no
    // existe.
    std::optional<MapPosition> arrivalPoint(MapZone fromZone, uint8_t fromLevel, MapZone toZone,
                                            uint8_t toLevel) const;

    // Método estático utilitario para comprobar rangos de interacción (ej. interacciones con
    // comerciantes o cofres)
    static bool isInInteractionRange(const MapPosition& pos1, const MapPosition& pos2,
                                     float maxDistance);

private:
    std::shared_ptr<const WorldMap> world;
    std::unordered_map<PointOfInterest, MapPosition> pointsOfInterest;
    std::vector<MapPosition> playerBeds;
    std::unordered_map<uint16_t, MapPosition> playerPositions;

    void buildPointsOfInterest();
};
