#include "server/model/world/worldObjectService.h"

#include <algorithm>
#include <cmath>
#include <unordered_map>
#include <utility>
#include <vector>

#include "common/constants/model/ItemType.h"
#include "common/constants/model/RotatableItem.h"
#include "common/map/FurnitureCatalog.h"
#include "common/map/ZoneCatalog.h"
#include "server/contracts/persistence/SaveError.h"
#include "server/model/items/ItemCatalog.h"
#include "server/model/persistence/ItemConversion.h"
#include "server/model/players/playerService.h"

namespace {

constexpr float PLAYER_RADIUS = 0.2F;

struct Footprint {
    float left;
    float right;
    float top;
    float bottom;

    bool contains(const Position& point, float margin = 0.0F) const {
        return point.x > left - margin && point.x < right + margin && point.y > top - margin &&
               point.y < bottom + margin;
    }

    bool overlaps(const Footprint& other) const {
        return left < other.right && right > other.left && top < other.bottom && bottom > other.top;
    }
};

Footprint footprint(uint16_t itemId, const Position& position, bool flipped = false) {
    // 16 px por celda. La estatua tiene 64 px opacos de ancho y el pozo 20.
    // Los muebles altos sólo bloquean su base, para poder caminar por detrás.
    float halfWidth = 0.5F;
    float depth = 1.0F;
    switch (static_cast<ItemId>(itemId)) {
        case ItemId::STATUE:
            halfWidth = 2.0F;
            break;
        case ItemId::WELL:
            halfWidth = 0.625F;
            break;
        default:
            break;
    }
    if (const FurnitureDef* furniture = findFurniture(itemId)) {
        // Los muebles de Robin ocupan el ancho de su sprite; girados 90 grados la base cambia.
        const FurnitureBase base = furnitureBase(*furniture, flipped);
        halfWidth = static_cast<float>(base.width) / 2.0F;
        depth = static_cast<float>(base.depth);
    }
    return {position.x - halfWidth, position.x + halfWidth, position.y + 0.5F - depth,
            position.y + 0.5F};
}

// Intersección de un segmento con el rectángulo expandido por el radio del jugador.
// También cubre desplazamientos largos sin atravesar el objeto de un solo paso.
bool intersectsAxis(float start, float delta, float low, float high, float& enter, float& leave) {
    if (std::abs(delta) < 0.00001F) {
        return start > low && start < high;
    }
    const float a = (low - start) / delta;
    const float b = (high - start) / delta;
    enter = std::max(enter, std::min(a, b));
    leave = std::min(leave, std::max(a, b));
    return enter < leave;
}

bool blocksStep(const Footprint& area, MapZone zone, const MapPosition& from,
                const MapPosition& to) {
    if (to.zone != zone || to.dungeonLevel != 0) {
        return false;
    }
    if (from.zone != zone || from.dungeonLevel != 0) {
        return area.contains(to.position, PLAYER_RADIUS);
    }
    // Un guardado anterior puede tener al jugador dentro de un mueble. Dejarlo salir,
    // sin permitirle volver a entrar una vez que está fuera.
    if (area.contains(from.position, PLAYER_RADIUS)) {
        return false;
    }
    float enter = 0.0F;
    float leave = 1.0F;
    return intersectsAxis(from.position.x, to.position.x - from.position.x,
                          area.left - PLAYER_RADIUS, area.right + PLAYER_RADIUS, enter, leave) &&
           intersectsAxis(from.position.y, to.position.y - from.position.y,
                          area.top - PLAYER_RADIUS, area.bottom + PLAYER_RADIUS, enter, leave);
}

// La base del objeto entra entera en la zona.
bool fitsInZone(const Footprint& area, const Position& position, const Zone& zone) {
    return std::isfinite(position.x) && std::isfinite(position.y) && area.left >= 0.0F &&
           area.top >= 0.0F && area.right <= static_cast<float>(zone.width) &&
           area.bottom <= static_cast<float>(zone.height);
}

// Verificar todas las celdas que ocupa la base, no sólo la celda del ancla.
bool coversOnlyWalkableCells(const Footprint& area, const GameMap& map, MapZone zone) {
    for (int32_t y = static_cast<int32_t>(std::floor(area.top));
         static_cast<float>(y) < area.bottom; ++y) {
        for (int32_t x = static_cast<int32_t>(std::floor(area.left));
             static_cast<float>(x) < area.right; ++x) {
            if (!map.isPositionWalkable(
                        {{static_cast<float>(x) + 0.5F, static_cast<float>(y) + 0.5F}, zone, 0})) {
                return false;
            }
        }
    }
    return true;
}

bool overlapsOtherObjects(const Footprint& area, uint16_t itemId, MapZone zone, uint16_t ignoredId,
                          const std::vector<PlacedDecoration>& decorations,
                          const std::vector<Chest>& chests) {
    const bool isChest = itemId == static_cast<uint16_t>(ItemId::CHEST);
    const bool overlapsDecoration =
            std::any_of(decorations.begin(), decorations.end(), [&](const PlacedDecoration& deco) {
                return deco.zone == zone && (isChest || deco.id != ignoredId) &&
                       area.overlaps(footprint(deco.itemId, deco.position, deco.flipped));
            });
    return overlapsDecoration || std::any_of(chests.begin(), chests.end(), [&](const Chest& chest) {
               return chest.getZone() == zone && (!isChest || chest.getId() != ignoredId) &&
                      area.overlaps(
                              footprint(static_cast<uint16_t>(ItemId::CHEST), chest.getPosition()));
           });
}

bool coversAnyPlayer(const Footprint& area, MapZone zone,
                     const std::unordered_map<uint16_t, Player>& players) {
    return std::any_of(players.begin(), players.end(), [&](const auto& entry) {
        const MapPosition& where = entry.second.getMapPosition();
        return where.zone == zone && area.contains(where.position, PLAYER_RADIUS);
    });
}

bool coversAnyBed(const Footprint& area, MapZone zone, const std::vector<MapPosition>& beds) {
    return std::any_of(beds.begin(), beds.end(), [&](const MapPosition& bed) {
        return bed.zone == zone && area.contains(bed.position, PLAYER_RADIUS);
    });
}

// Reservar el marcador y los puntos de llegada de puertas/escaleras.
bool coversDoorOrArrival(const Footprint& area, MapZone zone, const Zone& data,
                         const GameMap& map) {
    return std::any_of(data.markers.begin(), data.markers.end(), [&](const Marker& marker) {
        if (!marker.destination.has_value()) {
            return false;
        }
        const auto arrival =
                map.arrivalPoint(marker.destination->zone, marker.destination->level, zone, 0);
        const Position door{static_cast<float>(marker.x) + 0.5F,
                            static_cast<float>(marker.y) + 0.5F};
        const Position front{static_cast<float>(arrivalX(marker)) + 0.5F,
                             static_cast<float>(arrivalY(zone, marker)) + 0.5F};
        return area.contains(door, PLAYER_RADIUS) || area.contains(front, PLAYER_RADIUS) ||
               (arrival.has_value() && area.contains(arrival->position, PLAYER_RADIUS));
    });
}

}  // namespace

WorldObjectService::WorldObjectService(PlayerService& players): players(players) {}

bool WorldObjectService::blocksMovement(const MapPosition& from, const MapPosition& to) const {
    return std::any_of(decorations.begin(), decorations.end(),
                       [&](const PlacedDecoration& deco) {
                           return blocksStep(footprint(deco.itemId, deco.position, deco.flipped),
                                             deco.zone, from, to);
                       }) ||
           std::any_of(chests.begin(), chests.end(), [&](const Chest& chest) {
               return blocksStep(
                       footprint(static_cast<uint16_t>(ItemId::CHEST), chest.getPosition()),
                       chest.getZone(), from, to);
           });
}

bool WorldObjectService::canPlaceObject(uint16_t itemId, const Position& position, MapZone zone,
                                        uint16_t ignoredId, bool flipped) const {
    const Footprint area = footprint(itemId, position, flipped);
    const GameMap& map = players.getMap();
    const Zone* data = map.getWorld().findZone(zone, 0);
    if (data == nullptr || !fitsInZone(area, position, *data)) {
        return false;
    }
    return coversOnlyWalkableCells(area, map, zone) &&
           !overlapsOtherObjects(area, itemId, zone, ignoredId, decorations, chests) &&
           !coversAnyPlayer(area, zone, players.getPlayers()) &&
           !coversAnyBed(area, zone, map.getPlayerBeds()) &&
           !coversDoorOrArrival(area, zone, *data, map);
}

uint16_t WorldObjectService::addChest(const Position& position, MapZone zone) {
    const uint16_t id = nextChestId++;
    chests.emplace_back(id, position, zone);
    return id;
}

bool WorldObjectService::interactWithChest(uint16_t playerId, uint16_t chestId, uint8_t playerSlot,
                                           uint8_t chestSlot, uint8_t quantity, bool deposit) {
    if (quantity == 0) {
        return false;
    }
    const auto chestIt = std::find_if(chests.begin(), chests.end(), [chestId](const Chest& chest) {
        return chest.getId() == chestId;
    });
    if (chestIt == chests.end()) {
        return false;
    }

    Chest& chest = *chestIt;
    bool result = false;
    players.withPlayer(playerId, [&](Player& player) {
        if (deposit) {
            const auto stack = player.getInventorySlot(playerSlot);
            // Las herramientas no se pueden sacar del inventario: depositarlas las duplicaría.
            if (!stack.has_value() || stack->item.isTool || stack->quantity < quantity) {
                return;
            }
            ItemStack moved = *stack;
            moved.quantity = quantity;
            if (!chest.addItem(moved)) {
                return;
            }
            result = player.removeItem(playerSlot, quantity);
            return;
        }

        const auto stack = chest.getSlot(chestSlot);
        if (!stack.has_value() || stack->quantity < quantity) {
            return;
        }
        ItemStack moved = *stack;
        moved.quantity = quantity;
        if (!player.addItem(moved)) {
            return;
        }
        result = chest.removeItem(chestSlot, quantity);
    });
    return result;
}

bool WorldObjectService::placeDecoration(uint16_t playerId, uint8_t slot, const Position& position,
                                         MapZone zone) {
    bool result = false;
    players.withPlayer(playerId, [&](Player& player) {
        const auto stack = player.getInventorySlot(slot);
        if (!stack.has_value()) {
            return;
        }
        const auto* definition =
                ItemCatalog::getInstance().getDefinition(static_cast<ItemId>(stack->item.id));
        if (definition == nullptr || definition->type != ItemType::DECORATION) {
            return;
        }

        decorations.push_back(PlacedDecoration{nextDecorationId++, stack->item.id, position, zone});
        result = player.removeItem(slot, 1);
    });
    return result;
}

bool WorldObjectService::moveDecoration(uint16_t decorationId, const Position& position) {
    const auto it = std::find_if(decorations.begin(), decorations.end(),
                                 [decorationId](const PlacedDecoration& decoration) {
                                     return decoration.id == decorationId;
                                 });
    if (it == decorations.end()) {
        return false;
    }
    it->position = position;
    return true;
}

bool WorldObjectService::rotateDecoration(uint16_t decorationId, MapZone zone) {
    const auto it =
            std::find_if(decorations.begin(), decorations.end(),
                         [decorationId, zone](const PlacedDecoration& decoration) {
                             return decoration.id == decorationId && decoration.zone == zone;
                         });
    if (it == decorations.end() || !isRotatableDecoration(it->itemId)) {
        return false;
    }
    const bool flipped = !it->flipped;
    // Un mueble girado ocupa otra base: si ahora no entra, no se gira.
    if (findFurniture(it->itemId) != nullptr &&
        !canPlaceObject(it->itemId, it->position, zone, it->id, flipped)) {
        return false;
    }
    it->flipped = flipped;
    return true;
}

bool WorldObjectService::moveChest(uint16_t chestId, const Position& position) {
    const auto it = std::find_if(chests.begin(), chests.end(), [chestId](const Chest& chest) {
        return chest.getId() == chestId;
    });
    if (it == chests.end()) {
        return false;
    }
    it->setPosition(position);
    return true;
}

bool WorldObjectService::removeChest(uint16_t chestId) {
    const auto it = std::find_if(chests.begin(), chests.end(), [chestId](const Chest& chest) {
        return chest.getId() == chestId;
    });
    if (it == chests.end()) {
        return false;
    }
    chests.erase(it);
    return true;
}

bool WorldObjectService::removeDecoration(uint16_t decorationId) {
    const auto it = std::find_if(decorations.begin(), decorations.end(),
                                 [decorationId](const PlacedDecoration& decoration) {
                                     return decoration.id == decorationId;
                                 });
    if (it == decorations.end()) {
        return false;
    }
    decorations.erase(it);
    return true;
}

void WorldObjectService::collectPlacedObjects(std::vector<PlacedObjectSave>& out) const {
    out.reserve(out.size() + chests.size() + decorations.size());
    std::transform(chests.begin(), chests.end(), std::back_inserter(out),
                   [](const Chest& chest) -> PlacedObjectSave {
                       PlacedObjectSave object{chest.getId(),
                                               static_cast<uint16_t>(ItemId::CHEST),
                                               chest.getPosition().x,
                                               chest.getPosition().y,
                                               static_cast<uint8_t>(chest.getZone()),
                                               false,
                                               {}};
                       for (uint8_t slot = 0; slot < chest.getCapacity(); ++slot) {
                           const auto item = chest.getSlot(slot);
                           if (item.has_value()) {
                               InventorySlotSave saved{};
                               saved.slot = slot;
                               saved.item = ItemConversion::toSave(*item);
                               object.items.push_back(std::move(saved));
                           }
                       }
                       return object;
                   });
    std::transform(decorations.begin(), decorations.end(), std::back_inserter(out),
                   [](const PlacedDecoration& decoration) -> PlacedObjectSave {
                       return {decoration.id,
                               decoration.itemId,
                               decoration.position.x,
                               decoration.position.y,
                               static_cast<uint8_t>(decoration.zone),
                               decoration.flipped,
                               {}};
                   });
}

void WorldObjectService::restore(const std::vector<PlacedObjectSave>& objects) {
    chests.clear();
    decorations.clear();
    nextChestId = 1;
    nextDecorationId = 1;
    for (const PlacedObjectSave& object: objects) {
        if (object.id == 0 || object.itemId == 0) {
            throw SaveError("Guardado inválido: objeto colocado sin id o ítem");
        }
        if (object.itemId == static_cast<uint16_t>(ItemId::CHEST)) {
            chests.emplace_back(object.id, Position{object.x, object.y},
                                static_cast<MapZone>(object.zone));
            Chest& restoredChest = chests.back();
            for (const InventorySlotSave& slot: object.items) {
                if (slot.slot >= restoredChest.getCapacity()) {
                    throw SaveError("Guardado inválido: slot de cofre fuera de rango");
                }
                if (!restoredChest.setSlot(slot.slot, ItemConversion::fromSave(slot.item))) {
                    throw SaveError("Guardado inválido: no se pudo restaurar el cofre");
                }
            }
            nextChestId = std::max(nextChestId, static_cast<uint16_t>(object.id + 1u));
        } else {
            decorations.push_back(
                    PlacedDecoration{object.id, object.itemId, Position{object.x, object.y},
                                     static_cast<MapZone>(object.zone), object.flipped});
            nextDecorationId = std::max(nextDecorationId, static_cast<uint16_t>(object.id + 1u));
        }
    }
}
