#include "server/model/map/gameMap.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>

#include "common/map/WorldLayout.h"
#include "common/map/ZoneCatalog.h"
#include "server/constants/model/TileGrid.h"

namespace {

// El centro de la celda: así la posición cae siempre dentro de la celda aunque haya error de
// redondeo, y la distancia entre dos puntos de interés es la de sus celdas.
Position cellCenter(int32_t x, int32_t y) {
    return {static_cast<float>(x) + 0.5f, static_cast<float>(y) + 0.5f};
}

bool isPortal(const Marker& marker) {
    return (marker.type == MarkerType::DOOR || marker.type == MarkerType::STAIRS) &&
           marker.destination.has_value();
}

const Marker* portalAt(const Zone& zone, int32_t x, int32_t y) {
    const auto it =
            std::find_if(zone.markers.begin(), zone.markers.end(), [&](const Marker& marker) {
                return isPortal(marker) && marker.x == x && marker.y == y;
            });
    return it != zone.markers.end() ? &*it : nullptr;
}

const Zone& requireZone(const WorldMap& world, MapZone type, uint8_t level) {
    const Zone* zone = world.findZone(type, level);
    if (zone == nullptr) {
        throw std::runtime_error("El mapa no tiene la zona " + zoneLabel(type, level));
    }
    return *zone;
}

const Marker& requireMarker(const Zone& zone, MarkerType type, std::optional<NpcType> npc) {
    const auto it =
            std::find_if(zone.markers.begin(), zone.markers.end(), [&](const Marker& marker) {
                return marker.type == type && (!npc.has_value() || marker.npc == npc);
            });
    if (it != zone.markers.end()) {
        return *it;
    }
    throw std::runtime_error("La zona '" + zone.name + "' no tiene el marcador que usa el juego");
}

MapPosition centerOf(const Zone& zone, const Marker& marker) {
    return {cellCenter(marker.x, marker.y), zone.type, 0};
}

// La celda de enfrente del marcador (donde aparece quien llega por ahí o se para a usarlo).
MapPosition frontOf(const Zone& zone, const Marker& marker) {
    return {cellCenter(arrivalX(marker), arrivalY(zone.type, marker)), zone.type, 0};
}

}  // namespace

GameMap::GameMap(std::shared_ptr<const WorldMap> world): world(std::move(world)) {
    if (this->world == nullptr) {
        throw std::invalid_argument("GameMap necesita un mundo");
    }
    buildPointsOfInterest();
}

// Los puntos de interés salen de los marcadores que dejó el editor. El validador del mapa ya
// comprobó que existen; si falta alguno acá es un mapa que no pasó por el validador.
void GameMap::buildPointsOfInterest() {
    const Zone& farm = requireZone(*world, MapZone::FARM, 0);
    const Zone& cabin = requireZone(*world, MapZone::CABIN, 0);
    const Zone& communityCenter = requireZone(*world, MapZone::COMMUNITY_CENTER, 0);
    const Zone& dungeonLand = requireZone(*world, MapZone::DUNGEON_LAND, 0);

    // La casa de la granja es la puerta de la cabaña, vista desde afuera.
    pointsOfInterest[PointOfInterest::FARM_HOUSE] =
            frontOf(farm, requireMarker(farm, MarkerType::DOOR, std::nullopt));
    // Donde aparecen los jugadores y donde se despiertan: frente a la primera cama de la cabaña.
    pointsOfInterest[PointOfInterest::PLAYER_BED] =
            frontOf(cabin, requireMarker(cabin, MarkerType::BED, std::nullopt));
    for (const Marker& marker: cabin.markers) {
        if (marker.type == MarkerType::BED) {
            playerBeds.push_back(frontOf(cabin, marker));
        }
    }

    const auto addMerchant = [this](PointOfInterest poi, MapZone shopZone, NpcType npc) {
        const Zone& shop = requireZone(*world, shopZone, 0);
        pointsOfInterest[poi] = centerOf(shop, requireMarker(shop, MarkerType::NPC, npc));
    };
    addMerchant(PointOfInterest::MARKET_PIERRE, MapZone::PIERRE_SHOP, NpcType::PIERRE);
    addMerchant(PointOfInterest::MARKET_CLINT, MapZone::CLINT_SHOP, NpcType::CLINT);
    addMerchant(PointOfInterest::MARKET_MARNIE, MapZone::MARNIE_SHOP, NpcType::MARNIE);
    addMerchant(PointOfInterest::MARKET_ROBIN, MapZone::ROBIN_SHOP, NpcType::ROBIN);

    pointsOfInterest[PointOfInterest::COMMUNITY_CENTER_ENTRANCE] = centerOf(
            communityCenter, requireMarker(communityCenter, MarkerType::DOOR, std::nullopt));
    pointsOfInterest[PointOfInterest::DUNGEON_ENTRANCE] =
            frontOf(dungeonLand, requireMarker(dungeonLand, MarkerType::DOOR, std::nullopt));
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
    // Todos los POI se registran en buildPointsOfInterest: llegar acá es un error de programación
    // y no conviene ocultarlo devolviendo una posición cualquiera.
    throw std::out_of_range("Punto de interés no registrado en el mapa");
}

bool GameMap::isPositionWalkable(const MapPosition& pos) const {
    const Zone* zone = world->findZone(pos.zone, pos.dungeonLevel);
    if (zone == nullptr) {
        return false;
    }
    const TileGrid::Index cell = TileGrid::toIndex(pos.position);
    return isWalkableCell(*zone, cell.x, cell.y);
}

bool GameMap::isStepClear(const MapPosition& from, const Position& next) const {
    const Zone* zone = world->findZone(from.zone, from.dungeonLevel);
    if (zone == nullptr) {
        return false;
    }
    const float dx = next.x - from.position.x;
    const float dy = next.y - from.position.y;
    const float length = std::hypot(dx, dy);
    constexpr float MARGIN = 0.35F;
    const Position probe = length > 0.001F ? Position{next.x + dx / length * MARGIN,
                                                      next.y + dy / length * MARGIN} :
                                             next;
    const TileGrid::Index cell = TileGrid::toIndex(probe);
    if (cell.x < 0 || cell.y < 0 || cell.x >= zone->width || cell.y >= zone->height) {
        // El margen se sale de la zona: se permite llegar al borde y es resolveStep el que decide
        // si se cruza a la zona vecina.
        return true;
    }
    // Las puertas y escaleras viven en celdas bloqueadas: el margen no debe impedir llegar a
    // ellas, si no el jugador nunca puede entrar o salir de una zona.
    if (portalAt(*zone, cell.x, cell.y) != nullptr) {
        return true;
    }
    return isWalkableCell(*zone, cell.x, cell.y);
}

std::optional<GameMap::Step> GameMap::resolveStep(const MapPosition& from,
                                                  const Position& next) const {
    const Zone* zone = world->findZone(from.zone, from.dungeonLevel);
    if (zone == nullptr) {
        return std::nullopt;
    }

    const TileGrid::Index cell = TileGrid::toIndex(next);
    const bool insideZone =
            cell.x >= 0 && cell.y >= 0 && cell.x < zone->width && cell.y < zone->height;

    if (insideZone) {
        // Las puertas y escaleras están en celdas bloqueadas (son parte del edificio): se usan
        // caminando contra ellas, así que se miran antes que la colisión.
        if (const Marker* portal = portalAt(*zone, cell.x, cell.y)) {
            const Destination& to = *portal->destination;
            const std::optional<MapPosition> arrival =
                    arrivalPoint(from.zone, from.dungeonLevel, to.zone, to.level);
            if (!arrival.has_value()) {
                return std::nullopt;
            }
            return Step{*arrival, true};
        }
        if (!isStepClear(from, next)) {
            return std::nullopt;
        }
        return Step{MapPosition{next, from.zone, from.dungeonLevel}, false};
    }

    // Salió del borde de la zona: solo las zonas exteriores están colocadas en el mapa mundi y se
    // pasa de una a otra caminando. En un interior o en la mazmorra el borde es una pared.
    const Placement* here = world->findPlacement(from.zone);
    if (here == nullptr || from.dungeonLevel != 0) {
        return std::nullopt;
    }
    const int32_t worldX = here->x + cell.x;
    const int32_t worldY = here->y + cell.y;
    for (const Placement& other: world->layout) {
        const Zone* neighbour = world->findZone(other.zone, 0);
        if (neighbour == nullptr || other.zone == from.zone) {
            continue;
        }
        const int32_t localX = worldX - other.x;
        const int32_t localY = worldY - other.y;
        if (localX < 0 || localY < 0 || localX >= neighbour->width || localY >= neighbour->height) {
            continue;
        }
        if (!isWalkableCell(*neighbour, localX, localY)) {
            return std::nullopt;
        }
        const Position local{next.x + static_cast<float>(here->x - other.x),
                             next.y + static_cast<float>(here->y - other.y)};
        return Step{MapPosition{local, other.zone, 0}, false};
    }
    return std::nullopt;
}

// El destino de una puerta o escalera es una zona (y un nivel); el jugador aparece frente al
// marcador de esa zona que vuelve a la de origen. Es la regla de llegada del editor (arrivalX y
// arrivalY): así editor, validador y servidor hablan de lo mismo.
std::optional<MapPosition> GameMap::arrivalPoint(MapZone fromZone, uint8_t fromLevel,
                                                 MapZone toZone, uint8_t toLevel) const {
    const Zone* target = world->findZone(toZone, toLevel);
    if (target == nullptr) {
        return std::nullopt;
    }
    // Es la misma regla que usa el validador (isReturnMarker): al salir de la mazmorra, de
    // cualquier nivel, se llega a la puerta de entrada de la mazmorra, sin importar el nivel.
    const bool dungeonExit = fromZone == MapZone::DUNGEON && toZone != MapZone::DUNGEON;
    const auto it =
            std::find_if(target->markers.begin(), target->markers.end(), [&](const Marker& back) {
                return isPortal(back) && back.destination->zone == fromZone &&
                       (dungeonExit || back.destination->level == fromLevel);
            });
    if (it != target->markers.end()) {
        MapPosition arrival = frontOf(*target, *it);
        arrival.dungeonLevel = toLevel;
        // Llegar un poco más lejos evita aparecer pegado al marcador de retorno. Se prueba una
        // celda más abajo y, si da a la pared, los costados; si ninguna sirve, se mantiene la
        // celda de enfrente de siempre.
        const Position candidates[] = {
                {arrival.position.x, arrival.position.y + static_cast<float>(arrivalStep(toZone))},
                {arrival.position.x - 1.0F, arrival.position.y},
                {arrival.position.x + 1.0F, arrival.position.y},
        };
        for (const Position& candidate: candidates) {
            // cppcheck-suppress useStlAlgorithm
            if (isPositionWalkable({candidate, arrival.zone, toLevel})) {
                arrival.position = candidate;
                break;
            }
        }
        return arrival;
    }
    return std::nullopt;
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
