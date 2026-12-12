#include "placedObjectService.h"

#include <algorithm>
#include <cmath>

#include "common/constants/model/EntityType.h"
#include "common/constants/model/ItemId.h"
#include "common/constants/model/ItemType.h"
#include "common/constants/model/QualityLevel.h"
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

    if (stack->item.type == ItemType::CHEST || stack->item.type == ItemType::DECORATION) {
        const Position center{std::floor(position.x) + 0.5F, std::floor(position.y) + 0.5F};
        if (!canDecorateZone || !objects.canPlaceObject(stack->item.id, center, zone)) {
            return false;
        }
        if (stack->item.type == ItemType::CHEST) {
            objects.addChest(center, zone);
            return player->removeItem(slot, 1);
        }
        return objects.placeDecoration(playerId, slot, center, zone);
    }
    if (stack->item.type != ItemType::ANIMAL) {
        return false;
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
    const Player* player = players.getPlayer(playerId);
    if (player == nullptr || player->getIsUnconscious()) {
        return false;
    }
    const MapZone zone = player->getMapPosition().zone;
    if (zone != MapZone::FARM && zone != MapZone::CABIN) {
        return false;
    }
    const Position center{std::floor(position.x) + 0.5F, std::floor(position.y) + 0.5F};
    const auto& decorations = objects.getDecorations();
    const auto& chests = objects.getChests();

    const EntityType type = static_cast<EntityType>(objectType);
    if (type == EntityType::CHEST) {
        const auto it =
                std::find_if(chests.begin(), chests.end(), [objectId, zone](const Chest& c) {
                    return c.getId() == objectId && c.getZone() == zone;
                });
        if (it == chests.end() ||
            !objects.canPlaceObject(static_cast<uint16_t>(ItemId::CHEST), center, zone, objectId)) {
            return false;
        }
        return objects.moveChest(objectId, center);
    }
    if (type != EntityType::DECORATION) {
        return false;
    }
    const auto it = std::find_if(decorations.begin(), decorations.end(),
                                 [objectId, zone](const PlacedDecoration& decoration) {
                                     return decoration.id == objectId && decoration.zone == zone;
                                 });
    if (it == decorations.end() ||
        !objects.canPlaceObject(it->itemId, center, zone, objectId, it->flipped)) {
        return false;
    }
    return objects.moveDecoration(objectId, center);
}

bool PlacedObjectService::rotate(uint16_t playerId, uint16_t objectId) {
    const Player* player = players.getPlayer(playerId);
    if (player == nullptr || player->getIsUnconscious()) {
        return false;
    }
    const MapZone zone = player->getMapPosition().zone;
    if (zone != MapZone::FARM && zone != MapZone::CABIN) {
        return false;
    }
    return objects.rotateDecoration(objectId, zone);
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
