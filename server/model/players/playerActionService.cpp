#include "server/model/players/playerActionService.h"

#include <algorithm>
#include <cmath>

#include "common/constants/model/DungeonLimits.h"
#include "common/constants/model/ItemId.h"
#include "server/constants/model/TileGrid.h"
#include "server/model/dungeon/dungeon.h"
#include "server/model/entities/enemy.h"
#include "server/model/entities/orc.h"
#include "server/model/entities/player.h"
#include "server/model/entities/vampire.h"
#include "server/model/farming/farm.h"
#include "server/model/items/groundItemService.h"
#include "server/model/items/itemFactory.h"
#include "server/model/map/gameMap.h"
#include "server/model/players/playerService.h"

namespace {

constexpr float ATTACK_RADIUS = 3.0f;

float distanceBetween(const Position& a, const Position& b) {
    return std::hypot(a.x - b.x, a.y - b.y);
}

MapPosition interactionTarget(const Player& player) {
    const MapPosition current = player.getMapPosition();
    return {TileGrid::adjacent(current.position, player.getFacingDirection()), current.zone,
            current.dungeonLevel};
}

Enemy* nearestEnemy(const DungeonLevel& level, const Position& origin) {
    Enemy* nearest = nullptr;
    float nearestDistance = ATTACK_RADIUS;

    for (auto& enemy: level.getEnemies()) {
        if (enemy->getIsDead() || enemy->getIsImmortal()) {
            continue;
        }
        const float distance = distanceBetween(enemy->getPosition(), origin);
        if (distance <= nearestDistance) {
            nearest = enemy.get();
            nearestDistance = distance;
        }
    }
    return nearest;
}

}  // namespace

PlayerActionService::PlayerActionService(const GameConfig& config, PlayerService& playerService,
                                         Farm& farm, Dungeon& dungeon,
                                         GroundItemService& groundItems,
                                         CommunityCenter& communityCenter, std::mt19937& rng):
        config(config),
        playerService(playerService),
        farm(farm),
        dungeon(dungeon),
        groundItems(groundItems),
        communityCenter(communityCenter),
        rng(rng) {}

bool PlayerActionService::plantCrop(uint16_t playerId, CropSpecies species) {
    Player* player = playerService.getPlayer(playerId);
    if (player == nullptr || player->getIsUnconscious() ||
        player->getMapPosition().zone != MapZone::FARM) {
        return false;
    }

    const auto seed = ItemFactory::createSeed(species);
    if (!seed.has_value() || !player->hasItemQuantity(seed->item.id, 1)) {
        return false;
    }

    // Se descuenta la semilla antes de plantar para no dar cultivos gratis si
    // el tile no esta arado u ocupado. Si falla, se devuelve.
    if (!player->removeItemById(seed->item.id, 1)) {
        return false;
    }

    const MapPosition target = interactionTarget(*player);
    if (!playerService.getMap().isPositionWalkable(target) ||
        !farm.plant(target.position.x, target.position.y, species)) {
        player->addItem(*seed);
        return false;
    }

    player->consumeEnergy(config.player.action_energy_cost);
    return true;
}

bool PlayerActionService::useTool(uint16_t playerId, Tools tool) {
    Player* player = playerService.getPlayer(playerId);
    if (player == nullptr || player->getIsUnconscious()) {
        return false;
    }

    const MapPosition mapPosition = player->getMapPosition();
    const MapPosition target = interactionTarget(*player);

    // Duración de cada strip de acción del editor (10/13/5 frames a 20 Hz).
    switch (tool) {
        case Tools::PICKAXE:
            player->markAction(PlayerState::MINING, 0.50F);
            break;
        case Tools::SHOVEL:
            player->markAction(PlayerState::DIGGING, 0.65F);
            break;
        case Tools::WATERING_CAN:
            player->markAction(PlayerState::WATERING, 0.40F);
            break;
        default:
            break;
    }

    switch (tool) {
        case Tools::SHOVEL: {
            if (mapPosition.zone != MapZone::FARM ||
                !playerService.getMap().isPositionWalkable(target) ||
                !farm.till(target.position.x, target.position.y)) {
                return false;
            }
            player->consumeEnergy(config.player.action_energy_cost);
            return true;
        }
        case Tools::WATERING_CAN: {
            if (mapPosition.zone != MapZone::FARM ||
                !playerService.getMap().isPositionWalkable(target) ||
                !farm.water(target.position.x, target.position.y)) {
                return false;
            }
            player->consumeEnergy(config.player.action_energy_cost);
            return true;
        }
        case Tools::PICKAXE: {
            if (mapPosition.zone != MapZone::DUNGEON ||
                mapPosition.dungeonLevel < DUNGEON_MIN_LEVEL ||
                mapPosition.dungeonLevel > DUNGEON_MAX_LEVEL) {
                return false;
            }

            if (!playerService.getMap().isPositionWalkable(target)) {
                return false;
            }

            RockNode* rock =
                    dungeon.getLevel(mapPosition.dungeonLevel).findUnminedRockAt(target.position);
            if (rock == nullptr) {
                return false;
            }

            const MiningResult result = rock->hit(player->getEffectivenessMultiplier(), rng);
            player->consumeEnergy(config.player.action_energy_cost);

            if (result.triggeredOrcHorde) {
                dungeon.getLevel(mapPosition.dungeonLevel).spawnOrcHorde(rock->getPosition());
            }

            // Un golpe válido cuenta como acción aunque todavía no rompa la roca
            // o el mineral se destruya. Solo se crea un ítem al obtenerlo.
            if (!result.success) {
                return true;
            }

            const auto stack = ItemFactory::createFromMining(result);
            if (!stack.has_value()) {
                return true;
            }

            if (!player->addItem(*stack)) {
                groundItems.drop(*stack, MapPosition{rock->getPosition(), mapPosition.zone,
                                                     mapPosition.dungeonLevel});
            }
            return true;
        }
        default:
            return false;
    }
}

bool PlayerActionService::harvestCrop(uint16_t playerId) {
    Player* player = playerService.getPlayer(playerId);
    if (player == nullptr || player->getIsUnconscious() ||
        player->getMapPosition().zone != MapZone::FARM) {
        return false;
    }

    const MapPosition target = interactionTarget(*player);
    if (!playerService.getMap().isPositionWalkable(target)) {
        return false;
    }

    const auto harvest = farm.harvest(target.position.x, target.position.y);
    if (!harvest.has_value()) {
        return false;
    }

    const auto stack = ItemFactory::createFromHarvest(*harvest);
    if (!stack.has_value()) {
        return false;
    }

    if (!player->addItem(*stack)) {
        groundItems.drop(*stack, target);
    }
    player->consumeEnergy(config.player.action_energy_cost);
    return true;
}

bool PlayerActionService::collectAnimalProduct(uint16_t playerId) {
    Player* player = playerService.getPlayer(playerId);
    if (player == nullptr || player->getIsUnconscious()) {
        return false;
    }

    const MapPosition target = interactionTarget(*player);
    const bool frontWalkable = playerService.getMap().isPositionWalkable(target);

    // La recolección genérica conserva el ítem, su calidad y su cantidad.
    const auto collectGround = [this, player](const MapPosition& cell) -> std::optional<bool> {
        const auto dropped = groundItems.takeAt(cell);
        if (!dropped.has_value()) {
            return std::nullopt;
        }
        if (player->addItem(dropped->stack)) {
            return true;
        }
        groundItems.drop(dropped->stack, dropped->position);
        return false;
    };

    if (frontWalkable) {
        if (const auto collected = collectGround(target); collected.has_value()) {
            return *collected;
        }
    }
    // Si el ítem cayó a los pies del jugador (por ejemplo, frente a una pared).
    if (const auto collected = collectGround(player->getMapPosition()); collected.has_value()) {
        return *collected;
    }

    // Solo la producción directa de los animales pertenece a la granja.
    if (!frontWalkable || target.zone != MapZone::FARM) {
        return false;
    }
    std::optional<AnimalProduct> product = farm.collectAnimalProductAt(target.position);
    if (!product.has_value()) {
        product = farm.pickUpDroppedProductAt(target.position);
    }
    if (!product.has_value()) {
        return false;
    }

    const auto stack = ItemFactory::createFromAnimal(*product);
    if (!stack.has_value()) {
        return false;
    }

    if (!player->addItem(*stack)) {
        groundItems.drop(*stack, MapPosition{product->position, MapZone::FARM, 0});
    }
    player->consumeEnergy(config.player.action_energy_cost);
    return true;
}

PlayerActionService::AttackResult PlayerActionService::attack(uint16_t playerId,
                                                              Direction direction) {
    Player* player = playerService.getPlayer(playerId);
    if (player == nullptr || player->getIsUnconscious()) {
        return {};
    }

    player->setFacingDirection(direction);
    player->markAttacking();

    const MapPosition mapPosition = player->getMapPosition();
    if (mapPosition.zone != MapZone::DUNGEON || mapPosition.dungeonLevel < DUNGEON_MIN_LEVEL ||
        mapPosition.dungeonLevel > DUNGEON_MAX_LEVEL) {
        return {};
    }

    Enemy* target = nearestEnemy(dungeon.getLevel(mapPosition.dungeonLevel), mapPosition.position);
    if (target == nullptr) {
        return {};
    }

    player->consumeEnergy(config.player.action_energy_cost);
    target->takeDamage(player->getWeaponDamage() * player->getEffectivenessMultiplier());

    AttackResult result{true, std::nullopt};
    if (target->getIsDead()) {
        player->addGoldenCoins(target->calculateGoldDrop());
        if (target->shouldDropSilver()) {
            const auto silver =
                    ItemFactory::createFromCatalog(static_cast<uint16_t>(ItemId::SILVER));
            if (silver.has_value()) {
                const ItemStack stack{*silver, 1};
                if (!player->addItem(stack)) {
                    groundItems.drop(stack, MapPosition{target->getPosition(), mapPosition.zone,
                                                        mapPosition.dungeonLevel});
                }
            }
        }
        result.bundleEvent = registerEnemyDefeat(*target, mapPosition.dungeonLevel);
    }

    return result;
}

BundleEvent PlayerActionService::registerEnemyDefeat(const Enemy& enemy, uint8_t dungeonLevel) {
    switch (enemy.getType()) {
        case EnemyType::SKELETON:
            return communityCenter.registerSkeletonKill(dungeonLevel);
        case EnemyType::ORC:
            return communityCenter.registerOrcKill(static_cast<const Orc&>(enemy).getHordeId());
        case EnemyType::VAMPIRE_MALE:
        case EnemyType::VAMPIRE_FEMALE: {
            const auto& vampire = static_cast<const Vampire&>(enemy);
            return communityCenter.registerVampireKill(dungeonLevel, enemy.getId(),
                                                       vampire.getPartnerId(), enemy.getType());
        }
        default:
            return BundleEvent{};
    }
}
