#include "ui/game/GameWorldQueries.h"

#include <memory>
#include <utility>

#include "client/game/ClientState.h"
#include "common/constants/model/EntityType.h"
#include "common/constants/model/PointOfInterest.h"
#include "common/snapshots/PositionScale.h"
#include "render/Camera.h"
#include "render/MapRenderer.h"

namespace GameWorldQueries {

std::optional<std::pair<uint16_t, uint16_t>> screenToTile(const QPoint& pos, const Camera& camera,
                                                          const ClientState* state,
                                                          int viewportWidth, int viewportHeight) {
    if (state == nullptr || state->ownPlayer() == nullptr) {
        return std::nullopt;
    }
    const float tile = static_cast<float>(MapRenderer::CELL_PX);
    const int x = static_cast<int>(std::floor((pos.x() - viewportWidth / 2) / tile + camera.x));
    const int y = static_cast<int>(std::floor((pos.y() - viewportHeight / 2) / tile + camera.y));
    if (x < 0 || y < 0) {
        return std::nullopt;
    }
    return std::make_pair(static_cast<uint16_t>(x), static_cast<uint16_t>(y));
}

bool bedAt(const ClientState* state, const std::shared_ptr<const WorldMap>& world, uint16_t x,
           uint16_t y) {
    const PlayerDTO* self = state != nullptr ? state->ownPlayer() : nullptr;
    if (self == nullptr || world == nullptr) {
        return false;
    }
    const Zone* zone = world->findZone(static_cast<MapZone>(self->zone), self->dungeonLevel);
    if (zone == nullptr) {
        return false;
    }
    // La cama ocupa más de una celda en el sprite: se acepta un margen de una celda.
    return std::any_of(zone->markers.begin(), zone->markers.end(), [x, y](const Marker& marker) {
        return marker.type == MarkerType::BED &&
               std::abs(marker.x - static_cast<int32_t>(x)) <= 1 &&
               std::abs(marker.y - static_cast<int32_t>(y)) <= 1;
    });
}

const EntityDTO* decorationAt(const ClientState* state, uint16_t x, uint16_t y) {
    const PlayerDTO* self = state != nullptr ? state->ownPlayer() : nullptr;
    if (self == nullptr) {
        return nullptr;
    }
    // Con varios muebles cerca gana el más próximo a la celda, no el primero de la lista.
    const EntityDTO* best = nullptr;
    int32_t bestDistance = 0;
    for (const EntityDTO& entity: state->current().entities) {
        if ((entity.entityType != static_cast<uint8_t>(EntityType::DECORATION) &&
             entity.entityType != static_cast<uint8_t>(EntityType::CHEST)) ||
            entity.zone != self->zone || entity.dungeonLevel != self->dungeonLevel) {
            continue;
        }
        const int32_t ex = static_cast<int32_t>(PositionScale::toCells(entity.x));
        const int32_t ey = static_cast<int32_t>(PositionScale::toCells(entity.y));
        const int32_t dx = ex - static_cast<int32_t>(x);
        const int32_t dy = ey - static_cast<int32_t>(y);
        if (std::abs(dx) > 1 || std::abs(dy) > 1) {
            continue;
        }
        const int32_t distance = dx * dx + dy * dy;
        if (best == nullptr || distance < bestDistance) {
            best = &entity;
            bestDistance = distance;
        }
    }
    return best;
}

std::optional<uint8_t> npcPoiAt(const ClientState* state,
                                const std::shared_ptr<const WorldMap>& world, uint16_t x,
                                uint16_t y) {
    const PlayerDTO* self = state != nullptr ? state->ownPlayer() : nullptr;
    if (self == nullptr || world == nullptr) {
        return std::nullopt;
    }
    const Zone* zone = world->findZone(static_cast<MapZone>(self->zone), self->dungeonLevel);
    if (zone == nullptr) {
        return std::nullopt;
    }
    for (const Marker& marker: zone->markers) {
        if (marker.type != MarkerType::NPC || !marker.npc.has_value() ||
            std::abs(marker.x - static_cast<int32_t>(x)) > 1 ||
            std::abs(marker.y - static_cast<int32_t>(y)) > 1) {
            continue;
        }
        switch (*marker.npc) {
            case NpcType::PIERRE:
                return static_cast<uint8_t>(PointOfInterest::MARKET_PIERRE);
            case NpcType::CLINT:
                return static_cast<uint8_t>(PointOfInterest::MARKET_CLINT);
            case NpcType::MARNIE:
                return static_cast<uint8_t>(PointOfInterest::MARKET_MARNIE);
            case NpcType::ROBIN:
                return static_cast<uint8_t>(PointOfInterest::MARKET_ROBIN);
        }
    }
    return std::nullopt;
}

}  // namespace GameWorldQueries
