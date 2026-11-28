#include "server/model/world/worldObjectService.h"

#include <algorithm>
#include <vector>

#include "common/constants/model/ItemType.h"
#include "server/contracts/persistence/SaveError.h"
#include "server/model/items/ItemCatalog.h"
#include "server/model/players/playerService.h"

WorldObjectService::WorldObjectService(PlayerService& players): players(players) {}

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
                       return {chest.getId(), static_cast<uint16_t>(ItemId::CHEST),
                               chest.getPosition().x, chest.getPosition().y,
                               static_cast<uint8_t>(chest.getZone())};
                   });
    std::transform(decorations.begin(), decorations.end(), std::back_inserter(out),
                   [](const PlacedDecoration& decoration) -> PlacedObjectSave {
                       return {decoration.id, decoration.itemId, decoration.position.x,
                               decoration.position.y, static_cast<uint8_t>(decoration.zone)};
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
            nextChestId = std::max(nextChestId, static_cast<uint16_t>(object.id + 1u));
        } else {
            decorations.push_back(PlacedDecoration{object.id, object.itemId,
                                                   Position{object.x, object.y},
                                                   static_cast<MapZone>(object.zone)});
            nextDecorationId = std::max(nextDecorationId, static_cast<uint16_t>(object.id + 1u));
        }
    }
}
