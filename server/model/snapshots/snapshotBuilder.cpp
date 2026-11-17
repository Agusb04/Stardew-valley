#include "server/model/snapshots/snapshotBuilder.h"

#include <utility>

#include "common/constants/model/DungeonLimits.h"
#include "common/constants/model/EntityType.h"
#include "common/constants/model/PlayerState.h"
#include "server/model/items/itemFactory.h"

namespace {

uint16_t toU16(float value) {
    if (value < 0.0f || value > 65536.0f) {
        return static_cast<uint16_t>(0);
    }
    return static_cast<uint16_t>(value);
}

PlayerState playerStateOf(const Player& player) {
    if (player.getIsUnconscious()) {
        return PlayerState::UNCONSCIOUS;
    }
    if (player.getHealth() <= player.getMaxHealth() * 0.2f) {
        return PlayerState::WEAKENED;
    }
    if (player.getEnergy() <= player.getMaxEnergy() * 0.1f) {
        return PlayerState::TIRED;
    }
    return PlayerState::NORMAL;
}

}  // namespace

SnapshotBuilder::SnapshotBuilder(SnapshotContext context): context(std::move(context)) {}

Snapshot SnapshotBuilder::build(std::optional<uint16_t> viewerId, bool includeDisconnected) const {
    Snapshot snapshot;
    snapshot.tickId = context.tickId;
    snapshot.dayNumber = context.dayNumber;
    snapshot.hour = context.hour;
    snapshot.minute = context.minute;
    snapshot.mapId = context.mapId;
    snapshot.isDayEnding = context.isDayEnding;
    snapshot.isGameWon = context.isGameWon;
    snapshot.communityCenter = context.communityCenter.toDTO();

    snapshot.players.reserve(context.players.size());
    for (const auto& [id, player]: context.players) {
        if (!includeDisconnected && context.connectedPlayers.count(id) == 0) {
            continue;
        }

        PlayerDTO dto;
        dto.id = id;
        dto.name = player.getName();
        dto.x = toU16(player.getPosition().x);
        dto.y = toU16(player.getPosition().y);
        dto.direction = static_cast<uint8_t>(player.getFacingDirection());
        dto.state = static_cast<uint8_t>(playerStateOf(player));
        dto.hp = toU16(player.getHealth());
        dto.maxHp = toU16(player.getMaxHealth());
        dto.energy = toU16(player.getEnergy());
        dto.maxEnergy = toU16(player.getMaxEnergy());
        dto.gold = player.getGoldenCoins();
        dto.selectedSlot = player.getSelectedSlot();
        dto.appearance = player.getAppearance();
        dto.zone = static_cast<uint8_t>(player.getMapPosition().zone);
        dto.dungeonLevel = player.getMapPosition().dungeonLevel;

        if (!viewerId.has_value() || *viewerId == id) {
            for (uint8_t slot = 0; slot < INVENTORY_CAPACITY; slot++) {
                const auto stack = player.getInventorySlot(slot);
                if (!stack.has_value()) {
                    continue;
                }
                dto.inventory.push_back(ItemDTO{stack->item.id, stack->quantity,
                                                static_cast<uint8_t>(stack->item.quality)});
            }
        }

        snapshot.players.push_back(std::move(dto));
    }

    const auto appendGroundItem = [&snapshot](const ItemStack& stack, const MapPosition& where) {
        GroundItemDTO dto;
        dto.item = ItemDTO{stack.item.id, stack.quantity, static_cast<uint8_t>(stack.item.quality)};
        dto.x = toU16(where.position.x);
        dto.y = toU16(where.position.y);
        dto.zone = static_cast<uint8_t>(where.zone);
        dto.dungeonLevel = where.dungeonLevel;
        snapshot.items.push_back(std::move(dto));
    };

    for (const auto& [key, tile]: context.farm.getTiles()) {
        (void)key;
        const Crop* crop = tile.getCrop();
        if (crop == nullptr) {
            continue;
        }
        EntityDTO dto;
        dto.id = crop->getId();
        dto.entityType = static_cast<uint8_t>(EntityType::CROP);
        dto.x = toU16(tile.getPosition().x);
        dto.y = toU16(tile.getPosition().y);
        dto.subType = static_cast<uint8_t>(crop->getSpecies());
        dto.state = static_cast<uint8_t>(crop->getState());
        dto.zone = static_cast<uint8_t>(MapZone::FARM);
        snapshot.entities.push_back(dto);
    }

    for (const FarmAnimal& animal: context.farm.getAnimals()) {
        EntityDTO dto;
        dto.id = animal.getId();
        dto.entityType = static_cast<uint8_t>(EntityType::ANIMAL);
        dto.x = toU16(animal.getPosition().x);
        dto.y = toU16(animal.getPosition().y);
        dto.subType = static_cast<uint8_t>(animal.getType());
        dto.state = animal.isProductReady() ? 1 : 0;
        dto.zone = static_cast<uint8_t>(MapZone::FARM);
        snapshot.entities.push_back(dto);
    }

    for (uint8_t level = DUNGEON_MIN_LEVEL; level <= DUNGEON_MAX_LEVEL; ++level) {
        const DungeonLevel& dungeonLevel = context.dungeon.getLevel(level);
        for (const RockNode& rock: dungeonLevel.getRocks()) {
            EntityDTO dto;
            dto.id = rock.getId();
            dto.entityType = static_cast<uint8_t>(EntityType::ROCK);
            dto.x = toU16(rock.getPosition().x);
            dto.y = toU16(rock.getPosition().y);
            dto.subType = static_cast<uint8_t>(rock.getMineralType());
            dto.state = rock.getIsMined() ? 1 : 0;
            dto.zone = static_cast<uint8_t>(MapZone::DUNGEON);
            dto.dungeonLevel = level;
            snapshot.entities.push_back(dto);
        }
        for (const auto& enemy: dungeonLevel.getEnemies()) {
            EntityDTO dto;
            dto.id = enemy->getId();
            dto.entityType = static_cast<uint8_t>(EntityType::ENEMY);
            dto.x = toU16(enemy->getPosition().x);
            dto.y = toU16(enemy->getPosition().y);
            dto.subType = static_cast<uint8_t>(enemy->getType());
            dto.state = enemy->getIsDead() ? 1 : 0;
            dto.zone = static_cast<uint8_t>(MapZone::DUNGEON);
            dto.dungeonLevel = level;
            snapshot.entities.push_back(dto);
        }
    }

    for (const Chest& chest: context.chests) {
        EntityDTO dto;
        dto.id = chest.getId();
        dto.entityType = static_cast<uint8_t>(EntityType::CHEST);
        dto.x = toU16(chest.getPosition().x);
        dto.y = toU16(chest.getPosition().y);
        dto.zone = static_cast<uint8_t>(MapZone::FARM);
        snapshot.entities.push_back(dto);
    }
    for (const PlacedDecoration& decoration: context.decorations) {
        EntityDTO dto;
        dto.id = decoration.id;
        dto.entityType = static_cast<uint8_t>(EntityType::DECORATION);
        dto.x = toU16(decoration.position.x);
        dto.y = toU16(decoration.position.y);
        dto.subType = static_cast<uint8_t>(decoration.itemId);
        dto.zone = static_cast<uint8_t>(MapZone::FARM);
        snapshot.entities.push_back(dto);
    }

    for (const GroundItem& ground: context.groundItems) {
        appendGroundItem(ground.stack, ground.position);
    }
    for (const AnimalProduct& product: context.farm.getDroppedProducts()) {
        const auto stack = ItemFactory::createFromAnimal(product);
        if (stack.has_value()) {
            appendGroundItem(*stack, MapPosition{product.position, MapZone::FARM, 0});
        }
    }

    return snapshot;
}
