#include "server/model/world/worldProgressionService.h"

#include <algorithm>
#include <array>
#include <cmath>

#include "common/constants/model/DungeonLimits.h"
#include "common/constants/model/MapZone.h"
#include "common/constants/model/NotificationType.h"
#include "common/constants/model/PointOfInterest.h"
#include "common/notifications/Notification.h"
#include "server/constants/model/TileGrid.h"
#include "server/model/community/communityCenterService.h"
#include "server/model/dungeon/dungeon.h"
#include "server/model/entities/player.h"
#include "server/model/farming/farm.h"
#include "server/model/map/gameMap.h"
#include "server/model/merchants/npcInteractionService.h"
#include "server/model/notifications/notificationBus.h"
#include "server/model/players/playerService.h"
#include "server/model/world/worldClock.h"

namespace {

constexpr float BED_INTERACTION_RADIUS = 5.0f;
constexpr float ENEMY_ATTACK_RANGE = 1.5f;
constexpr float ENEMY_DETECTION_RANGE = 6.0f;
constexpr float SKULL_PROJECTILE_SPEED = 5.0F;  // celdas por segundo (llama azul)
// Enunciado: la llama verde hace el doble de daño pero viaja a la mitad de velocidad.
constexpr float GREEN_FLAME_SPEED_FACTOR = 0.5F;
constexpr float SKULL_PROJECTILE_HIT_RADIUS = 0.35F;
constexpr float SKULL_PROJECTILE_MAX_STEP = 0.125F;
constexpr float VAMPIRE_BLOOD_RADIUS = 5.0f;
// Enunciado: vida <= 20% deja al jugador gravemente herido.
constexpr float GRAVE_INJURY_HEALTH_RATIO = 0.2f;

bool isSkull(EnemyType type) {
    return type == EnemyType::SKULL_BLUE_FLAME || type == EnemyType::SKULL_GREEN_FLAME;
}

Direction randomDirection(std::mt19937& rng) {
    constexpr std::array<Direction, 4> directions{Direction::UP, Direction::DOWN, Direction::LEFT,
                                                  Direction::RIGHT};
    std::uniform_int_distribution<std::size_t> distribution(0, directions.size() - 1);
    return directions[distribution(rng)];
}

Position targetInDirection(const Position& origin, Direction direction) {
    switch (direction) {
        case Direction::UP:
            return {origin.x, origin.y - 1.0F};
        case Direction::DOWN:
            return {origin.x, origin.y + 1.0F};
        case Direction::LEFT:
            return {origin.x - 1.0F, origin.y};
        case Direction::RIGHT:
            return {origin.x + 1.0F, origin.y};
    }
    return origin;
}

float distanceBetween(const Position& a, const Position& b) {
    return std::hypot(a.x - b.x, a.y - b.y);
}

}  // namespace

WorldProgressionService::WorldProgressionService(WorldClock& clock, PlayerService& players,
                                                 GameMap& gameMap, Farm& farm, Dungeon& dungeon,
                                                 NpcInteractionService& npcInteractions,
                                                 CommunityCenterService& communityCenterService,
                                                 NotificationBus& notifications):
        clock(clock),
        players(players),
        gameMap(gameMap),
        farm(farm),
        dungeon(dungeon),
        npcInteractions(npcInteractions),
        communityCenterService(communityCenterService),
        notifications(notifications) {}

bool WorldProgressionService::checkAllPlayersReady(bool unconsciousCountsAsReady) const {
    bool hasConnectedPlayer = false;

    for (const auto& [id, player]: players.getPlayers()) {
        if (!players.isPlayerConnected(id)) {
            continue;
        }
        hasConnectedPlayer = true;
        const bool countsAsReady = player.isReadyForNextDay() ||
                                   (unconsciousCountsAsReady && player.getIsUnconscious());
        if (!countsAsReady) {
            return false;
        }
    }
    return hasConnectedPlayer;
}

bool WorldProgressionService::setSleeping(uint16_t playerId, bool sleeping) {
    Player* player = players.getPlayer(playerId);
    if (player == nullptr || !players.isPlayerConnected(playerId)) {
        return false;
    }
    if (!sleeping) {
        player->setReadyForNextDay(false);
        return true;
    }
    if (player->getIsUnconscious() ||
        !GameMap::isInInteractionRange(player->getMapPosition(), players.bedOf(*player),
                                       BED_INTERACTION_RADIUS)) {
        return false;
    }
    player->setReadyForNextDay(true);
    return true;
}

bool WorldProgressionService::advanceToNextDay() {
    bool allBundlesCompleted = false;

    clock.advanceToNextDay();
    const uint32_t day = clock.getCurrentDay();

    npcInteractions.setDay(day);
    communityCenterService.onDayAdvanced(day);

    farm.advanceDay();
    dungeon.resetSpawns();

    players.forEachPlayer([this, &allBundlesCompleted](uint16_t id, const Player& player) {
        if (player.getMapPosition().zone == MapZone::DUNGEON) {
            allBundlesCompleted |= handleBundleEvent(
                    BundleId::COMBAT,
                    communityCenterService.getCommunityCenter().leaveDungeonLevel(id));
        }
    });

    players.forEachPlayer([this](uint16_t id, Player& player) {
        const MapPosition bed = players.bedOf(player);
        // Solo recupera el 100% si confirmó que quiere terminar el día, estaba consciente y en la
        // cama antes de terminar el día.
        const bool sleptInBed =
                player.isReadyForNextDay() && !player.getIsUnconscious() &&
                GameMap::isInInteractionRange(player.getMapPosition(), bed, BED_INTERACTION_RADIUS);
        player.startNewDay(sleptInBed);
        player.setMapPosition(bed);
        gameMap.updatePlayerPosition(id, bed);
    });

    return allBundlesCompleted;
}

WorldProgressionService::ZoneChangeResult WorldProgressionService::changePlayerZone(
        uint16_t playerId, const MapPosition& destination) {
    ZoneChangeResult result;
    Player* player = players.getPlayer(playerId);
    if (player == nullptr || !gameMap.isPositionWalkable(destination)) {
        return result;
    }

    const MapPosition previous = player->getMapPosition();
    const bool wasInDungeon = previous.zone == MapZone::DUNGEON;
    const bool entersDungeon = destination.zone == MapZone::DUNGEON;
    const bool changesDungeonLevel =
            wasInDungeon && (!entersDungeon || destination.dungeonLevel != previous.dungeonLevel);

    const bool entersNewDungeonLevel =
            entersDungeon && (!wasInDungeon || destination.dungeonLevel != previous.dungeonLevel);
    if (entersNewDungeonLevel && destination.dungeonLevel >= DUNGEON_MIN_LEVEL &&
        destination.dungeonLevel <= DUNGEON_MAX_LEVEL) {
        // El enunciado permite que los puntos de spawn cambien cada vez que se ingresa a un nivel
        // (desde afuera o desde otro nivel). Se regenera todo al azar: rocas, enemigos, cofre y
        // trampas, en vez de reponer lo que había. Solo se toca el nivel de entrada para no
        // alterar a otros jugadores que sigan en los demás niveles. Si ya hay alguien adentro de
        // ese nivel no se regenera: le borraría el nivel en plena partida.
        bool levelOccupied = false;
        players.forEachPlayer([&](uint16_t id, const Player& other) {
            const MapPosition& where = other.getMapPosition();
            levelOccupied = levelOccupied || (id != playerId && players.isPlayerConnected(id) &&
                                              where.zone == MapZone::DUNGEON &&
                                              where.dungeonLevel == destination.dungeonLevel);
        });
        if (!levelOccupied) {
            dungeon.getLevel(destination.dungeonLevel).populateSpawns();
        }
    }

    if (changesDungeonLevel) {
        result.allBundlesCompleted |= handleBundleEvent(
                BundleId::COMBAT,
                communityCenterService.getCommunityCenter().leaveDungeonLevel(playerId));
    }

    player->setMapPosition(destination);
    gameMap.updatePlayerPosition(playerId, destination);

    if (entersNewDungeonLevel) {
        communityCenterService.getCommunityCenter().enterDungeonLevel(
                playerId, destination.dungeonLevel, levelHasSkull(destination.dungeonLevel));
    }

    result.success = true;
    return result;
}

void WorldProgressionService::applyEnemyDamage(Player& target, float damage, uint8_t level) {
    target.takeDamage(damage);
    if (damage > 0.0F) {
        communityCenterService.getCommunityCenter().registerPlayerDamage(target.getId());
        if (target.getIsUnconscious() ||
            target.getHealth() <= target.getMaxHealth() * GRAVE_INJURY_HEALTH_RATIO) {
            dungeon.getLevel(level).notifyBloodAt(target.getPosition(), VAMPIRE_BLOOD_RADIUS);
            notifications.push(Notification{NotificationType::BLOOD, target.getPosition(), 1,
                                            MapZone::DUNGEON, level});
        }
    }
}

void WorldProgressionService::advanceProjectiles(DungeonLevel& dungeonLevel, uint8_t level,
                                                 float deltaTime) {
    if (deltaTime <= 0.0F) {
        return;
    }
    dungeonLevel.updateProjectiles([&](SkullProjectile& projectile) {
        const auto hitsPlayer = [&]() {
            Player* hit = nullptr;
            float closest = SKULL_PROJECTILE_HIT_RADIUS;
            players.forEachPlayer([&](uint16_t id, Player& player) {
                const MapPosition& where = player.getMapPosition();
                if (!players.isPlayerConnected(id) || player.getIsUnconscious() ||
                    where.zone != MapZone::DUNGEON || where.dungeonLevel != level) {
                    return;
                }
                const float distance = distanceBetween(projectile.position, where.position);
                if (distance <= closest) {
                    closest = distance;
                    hit = &player;
                }
            });
            if (hit == nullptr) {
                return false;
            }
            applyEnemyDamage(*hit, projectile.damage, level);
            return true;
        };
        if (hitsPlayer()) {
            return true;
        }
        const float speed =
                SKULL_PROJECTILE_SPEED *
                (projectile.type == EnemyType::SKULL_GREEN_FLAME ? GREEN_FLAME_SPEED_FACTOR : 1.0F);
        float travel = std::min(speed * deltaTime, projectile.remainingDistance);
        // Subpasos para detectar paredes y jugadores incluso con un tick largo.
        while (travel > 0.0F) {
            const float step = std::min(travel, SKULL_PROJECTILE_MAX_STEP);
            const Position next{projectile.position.x + projectile.direction.x * step,
                                projectile.position.y + projectile.direction.y * step};
            if (!gameMap.isPositionWalkable({next, MapZone::DUNGEON, level}) ||
                dungeonLevel.findUnminedRockAt(next) != nullptr) {
                return true;
            }
            projectile.position = next;
            projectile.remainingDistance -= step;
            travel -= step;
            if (hitsPlayer()) {
                return true;
            }
        }
        return projectile.remainingDistance <= 0.0F;
    });
}

void WorldProgressionService::updateTraps(DungeonLevel& dungeonLevel, uint8_t level,
                                          float deltaTime) {
    if (deltaTime <= 0.0F) {
        return;
    }
    dungeonLevel.forEachTrap([&](DungeonTrap& trap) {
        trap.advance(deltaTime);
        if (trap.state() != DungeonTrapState::ACTIVE) {
            return;
        }
        players.forEachPlayer([&](uint16_t id, Player& player) {
            const auto& where = player.getMapPosition();
            if (!players.isPlayerConnected(id) || player.getIsUnconscious() ||
                where.zone != MapZone::DUNGEON || where.dungeonLevel != level ||
                !TileGrid::sameTile(where.position, trap.position)) {
                return;
            }
            if (trap.hitPlayers.insert(id).second) {
                const float damage = trap.type == DungeonTrapType::SPIKES ? 10.0F : 15.0F;
                applyEnemyDamage(player, damage, level);
            }
        });
    });
}

Player* WorldProgressionService::findNearestTarget(const Enemy& enemy, uint8_t level,
                                                   float& distance) {
    // Busca el jugador consciente y conectado mas cercano en este nivel.
    Player* nearest = nullptr;
    distance = 0.0f;
    players.forEachPlayer([&](uint16_t id, Player& player) {
        if (!players.isPlayerConnected(id) || player.getIsUnconscious()) {
            return;
        }
        const MapPosition& position = player.getMapPosition();
        if (position.zone != MapZone::DUNGEON || position.dungeonLevel != level) {
            return;
        }

        const float candidate = distanceBetween(enemy.getPosition(), position.position);
        if (candidate <= ENEMY_DETECTION_RANGE && (nearest == nullptr || candidate < distance)) {
            nearest = &player;
            distance = candidate;
        }
    });
    return nearest;
}

bool WorldProgressionService::canEnemyMoveTo(const Enemy& enemy, const Position& next,
                                             uint8_t level, DungeonLevel& dungeonLevel) {
    // Las calaveras vuelan: no les importan ni las paredes ni las rocas, pero no pueden salirse de
    // los límites del nivel. El resto de los enemigos respeta la colisión.
    if (isSkull(enemy.getType())) {
        const Zone* zone = gameMap.getWorld().findZone(MapZone::DUNGEON, level);
        if (zone == nullptr) {
            return false;
        }
        const TileGrid::Index cell = TileGrid::toIndex(next);
        return cell.x >= 0 && cell.y >= 0 && cell.x < zone->width && cell.y < zone->height;
    }
    const MapPosition from{enemy.getPosition(), MapZone::DUNGEON, level};
    return gameMap.isPositionWalkable({next, MapZone::DUNGEON, level}) &&
           gameMap.isStepClear(from, next) && dungeonLevel.findUnminedRockAt(next) == nullptr;
}

bool WorldProgressionService::tryWanderDirection(Enemy& enemy, Direction direction, uint8_t level,
                                                 DungeonLevel& dungeonLevel, float deltaTime) {
    const Position goal = targetInDirection(enemy.getPosition(), direction);
    const Position next = enemy.stepTowards(goal, deltaTime * 0.5F);
    if (!canEnemyMoveTo(enemy, next, level, dungeonLevel)) {
        return false;
    }
    enemy.setPosition(next);
    patrolDirections[enemy.getId()] = direction;
    return true;
}

void WorldProgressionService::wander(Enemy& enemy, uint8_t level, DungeonLevel& dungeonLevel,
                                     float deltaTime) {
    auto directionIt = patrolDirections.find(enemy.getId());
    if (directionIt == patrolDirections.end()) {
        directionIt = patrolDirections.emplace(enemy.getId(), randomDirection(patrolRng)).first;
    }
    if (tryWanderDirection(enemy, directionIt->second, level, dungeonLevel, deltaTime)) {
        return;
    }

    // Elegir otra dirección caminable en orden aleatorio; si no hay ninguna, descartar la
    // dirección guardada para volver a elegirla después.
    std::array<Direction, 4> candidates{Direction::UP, Direction::DOWN, Direction::LEFT,
                                        Direction::RIGHT};
    std::shuffle(candidates.begin(), candidates.end(), patrolRng);
    const bool moved = std::any_of(candidates.begin(), candidates.end(), [&](Direction candidate) {
        return tryWanderDirection(enemy, candidate, level, dungeonLevel, deltaTime);
    });
    if (!moved) {
        patrolDirections.erase(enemy.getId());
    }
}

void WorldProgressionService::patrol(Enemy& enemy, uint8_t level, DungeonLevel& dungeonLevel,
                                     float deltaTime) {
    // Se mantiene la patrulla horizontal original siempre que la celda lo permita. Solo si ambos
    // sentidos están bloqueados (pasillos de una celda de ancho) se busca otra dirección caminable
    // para no quedarse quieto.
    const Position patrolNext = enemy.patrolStep(deltaTime);
    if (canEnemyMoveTo(enemy, patrolNext, level, dungeonLevel)) {
        enemy.setPosition(patrolNext);
        return;
    }
    enemy.reversePatrol();
    const Position reversedNext = enemy.patrolStep(deltaTime);
    if (canEnemyMoveTo(enemy, reversedNext, level, dungeonLevel)) {
        enemy.setPosition(reversedNext);
        return;
    }
    wander(enemy, level, dungeonLevel, deltaTime);
}

void WorldProgressionService::moveEnemy(Enemy& enemy, const Player* target, uint8_t level,
                                        DungeonLevel& dungeonLevel, float deltaTime) {
    if (target != nullptr) {
        const Position next = enemy.stepTowards(target->getPosition(), deltaTime);
        if (canEnemyMoveTo(enemy, next, level, dungeonLevel)) {
            enemy.setPosition(next);
            enemy.resetPatrolOrigin();
            return;
        }
    }
    patrol(enemy, level, dungeonLevel, deltaTime);
}

void WorldProgressionService::updateEnemy(Enemy& enemy, uint8_t level, DungeonLevel& dungeonLevel,
                                          float deltaTime) {
    float nearestDistance = 0.0f;
    Player* target = findNearestTarget(enemy, level, nearestDistance);

    // Las calaveras conservan su movimiento, pero atacan a distancia.
    const bool ranged = isSkull(enemy.getType());
    if (ranged && target != nullptr && enemy.canAttack() &&
        dungeonLevel.launchSkullProjectile(enemy, target->getPosition(), ENEMY_DETECTION_RANGE)) {
        enemy.resetAttackCooldown();
    }

    if (target == nullptr || nearestDistance > ENEMY_ATTACK_RANGE) {
        moveEnemy(enemy, target, level, dungeonLevel, deltaTime);
        return;
    }

    if (!ranged && enemy.canAttack()) {
        applyEnemyDamage(*target, enemy.getAttackDamage(), level);
        enemy.resetAttackCooldown();
    }
}

void WorldProgressionService::updateEnemyCombat(float deltaTime) {
    for (uint8_t level = DUNGEON_MIN_LEVEL; level <= DUNGEON_MAX_LEVEL; ++level) {
        DungeonLevel& dungeonLevel = dungeon.getLevel(level);
        advanceProjectiles(dungeonLevel, level, deltaTime);
        updateTraps(dungeonLevel, level, deltaTime);

        for (auto& enemy: dungeonLevel.getEnemies()) {
            if (!enemy->getIsDead()) {
                updateEnemy(*enemy, level, dungeonLevel, deltaTime);
            }
        }
    }
}

bool WorldProgressionService::levelHasSkull(uint8_t dungeonLevel) const {
    if (dungeonLevel < DUNGEON_MIN_LEVEL || dungeonLevel > DUNGEON_MAX_LEVEL) {
        return false;
    }
    const auto& enemies = dungeon.getLevel(dungeonLevel).getEnemies();
    return std::any_of(enemies.begin(), enemies.end(), [](const auto& enemy) {
        return !enemy->getIsDead() && isSkull(enemy->getType());
    });
}

bool WorldProgressionService::handleBundleEvent(BundleId id, const BundleEvent& event) {
    return communityCenterService.handleBundleEvent(id, event);
}
