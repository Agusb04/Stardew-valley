#include "placedObjectService.h"

#include <algorithm>

#include "common/constants/model/EntityType.h"
#include "common/constants/model/ItemId.h"
#include "common/constants/model/ItemType.h"
#include "common/constants/model/QualityLevel.h"
#include "server/constants/model/TileGrid.h"
#include "server/model/entities/chest.h"
#include "server/model/entities/player.h"
#include "server/model/farming/farm.h"
#include "server/model/items/itemFactory.h"
#include "server/model/map/gameMap.h"
#include "server/model/players/playerService.h"
#include "server/model/world/worldObjectService.h"

PlacedObjectService::PlacedObjectService(PlayerService& players, WorldObjectService& objects,
                                         const GameMap& map, Farm& farm):
        players(players), objects(objects), map(map), farm(farm) {}

bool PlacedObjectService::place(uint16_t playerId, uint8_t slot, const Position& position) {
    Player* player = players.getPlayer(playerId);
    if (player == nullptr || player->getIsUnconscious()) {
        return false;
    }
    const auto stack = player->getInventorySlot(slot);
    if (!stack.has_value()) {
        return false;
    }

    const MapZone zone = player->getMapPosition().zone;
    const bool canDecorateZone = zone == MapZone::FARM || zone == MapZone::CABIN;

    if (stack->item.type == ItemType::CHEST) {
        const MapPosition target{position, zone, 0};
        const bool occupied =
                std::any_of(objects.getChests().begin(), objects.getChests().end(),
                            [&](const Chest& chest) {
                                return chest.getZone() == zone &&
                                       TileGrid::sameTile(chest.getPosition(), position);
                            }) ||
                std::any_of(objects.getDecorations().begin(), objects.getDecorations().end(),
                            [&](const PlacedDecoration& decoration) {
                                return decoration.zone == zone &&
                                       TileGrid::sameTile(decoration.position, position);
                            });
        if (!canDecorateZone || !map.isPositionWalkable(target) || occupied) {
            return false;
        }
        objects.addChest(position, zone);
        return player->removeItem(slot, 1);
    }

    if (stack->item.type != ItemType::ANIMAL) {
        return canDecorateZone ? objects.placeDecoration(playerId, slot, position, zone) : false;
    }

    const AnimalType type = static_cast<ItemId>(stack->item.id) == ItemId::COW ?
                                    AnimalType::COW :
                                    AnimalType::CHICKEN;
    const Position center{position.x + 0.5F, position.y + 0.5F};
    const MapPosition target{center, MapZone::FARM, 0};
    if (player->getMapPosition().zone != MapZone::FARM || !map.isPositionWalkable(target) ||
        !farm.addAnimal(type, center)) {
        return false;
    }
    return player->removeItem(slot, 1);
}

bool PlacedObjectService::move(uint16_t playerId, uint16_t objectId, uint8_t objectType,
                               const Position& position) {
    Player* player = players.getPlayer(playerId);
    if (player == nullptr || player->getIsUnconscious()) {
        return false;
    }
    const MapZone zone = player->getMapPosition().zone;
    if (zone != MapZone::FARM && zone != MapZone::CABIN) {
        return false;
    }
    const MapPosition target{position, zone, 0};
    if (!map.isPositionWalkable(target)) {
        return false;
    }

    const auto& decorations = objects.getDecorations();
    const auto& chests = objects.getChests();
    const auto occupied = [&](uint16_t ignoreId, bool ignoreChest) {
        const bool chestBusy =
                ignoreChest ? false :
                              std::any_of(chests.begin(), chests.end(), [&](const Chest& chest) {
                                  return chest.getId() != ignoreId && chest.getZone() == zone &&
                                         TileGrid::sameTile(chest.getPosition(), position);
                              });
        return chestBusy ||
               std::any_of(decorations.begin(), decorations.end(), [&](const PlacedDecoration& d) {
                   return d.id != ignoreId && d.zone == zone &&
                          TileGrid::sameTile(d.position, position);
               });
    };

    const EntityType type = static_cast<EntityType>(objectType);
    if (type == EntityType::CHEST) {
        const auto it =
                std::find_if(chests.begin(), chests.end(), [objectId, zone](const Chest& c) {
                    return c.getId() == objectId && c.getZone() == zone;
                });
        if (it == chests.end() || occupied(objectId, true)) {
            return false;
        }
        return objects.moveChest(objectId, position);
    }
    if (type != EntityType::DECORATION) {
        return false;
    }
    const auto it = std::find_if(decorations.begin(), decorations.end(),
                                 [objectId, zone](const PlacedDecoration& decoration) {
                                     return decoration.id == objectId && decoration.zone == zone;
                                 });
    if (it == decorations.end() || occupied(objectId, false)) {
        return false;
    }
    return objects.moveDecoration(objectId, position);
}

bool PlacedObjectService::pickup(uint16_t playerId, uint16_t objectId, uint8_t objectType) {
    Player* player = players.getPlayer(playerId);
    if (player == nullptr || player->getIsUnconscious()) {
        return false;
    }
    const MapZone zone = player->getMapPosition().zone;
    if (zone != MapZone::FARM && zone != MapZone::CABIN) {
        return false;
    }

    const EntityType type = static_cast<EntityType>(objectType);
    uint16_t itemId = 0;
    if (type == EntityType::CHEST) {
        const auto& chests = objects.getChests();
        const auto it =
                std::find_if(chests.begin(), chests.end(), [objectId, zone](const Chest& c) {
                    return c.getId() == objectId && c.getZone() == zone;
                });
        if (it == chests.end() || !it->isEmpty()) {
            return false;
        }
        itemId = static_cast<uint16_t>(ItemId::CHEST);
    } else if (type == EntityType::DECORATION) {
        const auto& decorations = objects.getDecorations();
        const auto it =
                std::find_if(decorations.begin(), decorations.end(),
                             [objectId, zone](const PlacedDecoration& decoration) {
                                 return decoration.id == objectId && decoration.zone == zone;
                             });
        if (it == decorations.end()) {
            return false;
        }
        itemId = it->itemId;
    } else {
        return false;
    }

    const auto item = ItemFactory::createFromCatalog(itemId, QualityLevel::BASE);
    if (!item.has_value()) {
        return false;
    }
    const ItemStack stack{*item, 1};
    if (!player->canAddItem(stack)) {
        return false;
    }
    const bool removed = type == EntityType::CHEST ? objects.removeChest(objectId) :
                                                     objects.removeDecoration(objectId);
    return removed && player->addItem(stack);
}
