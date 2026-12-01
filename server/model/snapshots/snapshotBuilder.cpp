#include "server/model/snapshots/snapshotBuilder.h"

#include <algorithm>
#include <utility>

#include "common/constants/model/DungeonLimits.h"
#include "common/constants/model/EntityType.h"
#include "common/constants/model/MapZone.h"
#include "common/constants/model/MineralType.h"
#include "common/constants/model/PlayerState.h"
#include "common/snapshots/PositionScale.h"
#include "server/model/items/itemFactory.h"

namespace {

// Bit que se suma al estado del enemigo cuando un vampiro está en frenesí (el cliente lo tiñe).
constexpr uint8_t ENEMY_FRENZY_STATE_BIT = 0x10;

bool isFrenzied(const Enemy& enemy) { return !enemy.getIsDead() && enemy.getIsInFrenzy(); }

uint16_t toU16(float value) {
    if (value < 0.0f || value > 65536.0f) {
        return static_cast<uint16_t>(0);
    }
    return static_cast<uint16_t>(value);
}

uint16_t toPosition(float cells) { return PositionScale::toCenti(cells); }

EntityDTO makeEntity(uint16_t id, EntityType type, const Position& position, uint16_t subType,
                     uint8_t state, MapZone zone, uint8_t dungeonLevel = 0) {
    EntityDTO dto;
    dto.id = id;
    dto.entityType = static_cast<uint8_t>(type);
    dto.x = toPosition(position.x);
    dto.y = toPosition(position.y);
    dto.subType = subType;
    dto.state = state;
    dto.zone = static_cast<uint8_t>(zone);
    dto.dungeonLevel = dungeonLevel;
    return dto;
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

ItemDTO makeItemDTO(const ItemStack& stack, uint8_t slot = 0) {
    ItemDTO item{stack.item.id, stack.quantity, static_cast<uint8_t>(stack.item.quality)};
    item.slot = slot;
    return item;
}

void appendGroundItem(Snapshot& snapshot, const ItemStack& stack, const MapPosition& where) {
    GroundItemDTO dto;
    dto.item = makeItemDTO(stack);
    dto.x = toPosition(where.position.x);
    dto.y = toPosition(where.position.y);
    dto.zone = static_cast<uint8_t>(where.zone);
    dto.dungeonLevel = where.dungeonLevel;
    snapshot.items.push_back(std::move(dto));
}

PlayerDTO makePlayerDTO(uint16_t id, const Player& player) {
    PlayerDTO dto;
    dto.id = id;
    dto.name = player.getName();
    dto.x = toPosition(player.getPosition().x);
    dto.y = toPosition(player.getPosition().y);
    dto.direction = static_cast<uint8_t>(player.getFacingDirection());
    dto.state = player.hasAction() ? static_cast<uint8_t>(player.getActionState()) :
                                     static_cast<uint8_t>(playerStateOf(player));
    dto.hp = toU16(player.getHealth());
    dto.maxHp = toU16(player.getMaxHealth());
    dto.energy = toU16(player.getEnergy());
    dto.maxEnergy = toU16(player.getMaxEnergy());
    dto.gold = player.getGoldenCoins();
    dto.selectedSlot = player.getSelectedSlot();
    if (const auto held = player.getInventorySlot(dto.selectedSlot); held.has_value()) {
        dto.heldItemId = held->item.id;
    }
    dto.appearance = player.getAppearance();
    dto.zone = static_cast<uint8_t>(player.getMapPosition().zone);
    dto.dungeonLevel = player.getMapPosition().dungeonLevel;
    dto.sleeping = player.isReadyForNextDay() ? 1 : 0;
    return dto;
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
    snapshot.cheatsEnabled = context.cheatsEnabled;
    snapshot.communityCenter = context.communityCenter.toDTO();

    appendPlayers(snapshot, viewerId, includeDisconnected);
    appendFarm(snapshot);
    appendDungeon(snapshot);
    appendChests(snapshot);
    appendDecorations(snapshot);
    appendGroundItems(snapshot);
    return snapshot;
}

void SnapshotBuilder::appendPlayers(Snapshot& snapshot, std::optional<uint16_t> viewerId,
                                    bool includeDisconnected) const {
    snapshot.players.reserve(context.players.size());
    for (const auto& [id, player]: context.players) {
        if (!includeDisconnected && context.connectedPlayers.count(id) == 0) {
            continue;
        }

        PlayerDTO dto = makePlayerDTO(id, player);
        if (!viewerId.has_value() || *viewerId == id) {
            for (uint8_t slot = 0; slot < INVENTORY_CAPACITY; slot++) {
                const auto stack = player.getInventorySlot(slot);
                if (stack.has_value()) {
                    dto.inventory.push_back(makeItemDTO(*stack, slot));
                }
            }
        }
        snapshot.players.push_back(std::move(dto));
    }
}

void SnapshotBuilder::appendFarm(Snapshot& snapshot) const {
    for (const auto& [key, tile]: context.farm.getTiles()) {
        (void)key;
        // El tile guarda la esquina de su celda; el cliente dibuja y ubica por el centro.
        const Position tileCenter{tile.getPosition().x + 0.5F, tile.getPosition().y + 0.5F};
        if (tile.getSoilState() == SoilState::TILLED) {
            // Un id estable por celda: la tierra arada no tiene id propio.
            const uint16_t soilId =
                    static_cast<uint16_t>(static_cast<uint32_t>(tile.getPosition().x) * 31U +
                                          static_cast<uint32_t>(tile.getPosition().y) * 1031U);
            snapshot.entities.push_back(makeEntity(soilId, EntityType::SOIL, tileCenter,
                                                   tile.isWatered() ? 1 : 0, 0, MapZone::FARM));
        }
        const Crop* crop = tile.getCrop();
        if (crop == nullptr) {
            continue;
        }
        snapshot.entities.push_back(makeEntity(crop->getId(), EntityType::CROP, tileCenter,
                                               static_cast<uint8_t>(crop->getSpecies()),
                                               static_cast<uint8_t>(crop->getState()),
                                               MapZone::FARM));
    }

    for (const FarmAnimal& animal: context.farm.getAnimals()) {
        snapshot.entities.push_back(makeEntity(animal.getId(), EntityType::ANIMAL,
                                               animal.getPosition(),
                                               static_cast<uint8_t>(animal.getType()),
                                               animal.isProductReady() ? 1 : 0, MapZone::FARM));
    }
}

void SnapshotBuilder::appendDungeon(Snapshot& snapshot) const {
    for (uint8_t level = DUNGEON_MIN_LEVEL; level <= DUNGEON_MAX_LEVEL; ++level) {
        const DungeonLevel& dungeonLevel = context.dungeon.getLevel(level);
        for (const RockNode& rock: dungeonLevel.getRocks()) {
            snapshot.entities.push_back(
                    makeEntity(rock.getId(), EntityType::ROCK, rock.getPosition(),
                               static_cast<uint8_t>(rock.getMineralType()),
                               rock.getIsMined() ? 255 : rock.getVisualStage(ROCK_VISUAL_STAGES),
                               MapZone::DUNGEON, level));
        }
        for (const auto& enemy: dungeonLevel.getEnemies()) {
            snapshot.entities.push_back(makeEntity(
                    enemy->getId(), EntityType::ENEMY, enemy->getPosition(),
                    static_cast<uint8_t>(enemy->getType()),
                    static_cast<uint8_t>((enemy->getIsDead() ? 1 : (enemy->isAttacking() ? 2 : 0)) |
                                         (isFrenzied(*enemy) ? ENEMY_FRENZY_STATE_BIT : 0)),
                    MapZone::DUNGEON, level));
        }
        for (const auto& chest: dungeonLevel.getTreasures()) {
            snapshot.entities.push_back(makeEntity(chest.id, EntityType::DUNGEON_CHEST,
                                                   chest.position, 0, chest.gold == 0 ? 1 : 0,
                                                   MapZone::DUNGEON, level));
        }
        for (const auto& trap: dungeonLevel.getTraps()) {
            snapshot.entities.push_back(makeEntity(trap.id, EntityType::DUNGEON_TRAP, trap.position,
                                                   static_cast<uint8_t>(trap.type),
                                                   static_cast<uint8_t>(trap.state()),
                                                   MapZone::DUNGEON, level));
        }
        for (const SkullProjectile& projectile: dungeonLevel.getProjectiles()) {
            snapshot.entities.push_back(
                    makeEntity(projectile.id, EntityType::PROJECTILE, projectile.position,
                               static_cast<uint8_t>(projectile.type), 0, MapZone::DUNGEON, level));
        }
    }
}

void SnapshotBuilder::appendChests(Snapshot& snapshot) const {
    for (const Chest& chest: context.chests) {
        snapshot.entities.push_back(makeEntity(chest.getId(), EntityType::CHEST,
                                               chest.getPosition(), 0, 0, chest.getZone()));

        ChestDTO chestDTO;
        chestDTO.chestId = chest.getId();
        for (uint8_t slot = 0; slot < chest.getCapacity(); ++slot) {
            const auto stack = chest.getSlot(slot);
            if (stack.has_value()) {
                chestDTO.items.push_back(makeItemDTO(*stack, slot));
            }
        }
        snapshot.chests.push_back(std::move(chestDTO));
    }
}

void SnapshotBuilder::appendDecorations(Snapshot& snapshot) const {
    for (const PlacedDecoration& decoration: context.decorations) {
        snapshot.entities.push_back(makeEntity(decoration.id, EntityType::DECORATION,
                                               decoration.position,
                                               static_cast<uint16_t>(decoration.itemId),
                                               decoration.flipped ? 1 : 0, decoration.zone));
    }
}

void SnapshotBuilder::appendGroundItems(Snapshot& snapshot) const {
    for (const GroundItem& ground: context.groundItems) {
        appendGroundItem(snapshot, ground.stack, ground.position);
    }
    for (const AnimalProduct& product: context.farm.getDroppedProducts()) {
        const auto stack = ItemFactory::createFromAnimal(product);
        if (stack.has_value()) {
            appendGroundItem(snapshot, *stack, MapPosition{product.position, MapZone::FARM, 0});
        }
    }
}
