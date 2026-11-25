#include "server/model/world/worldProgressionService.h"

#include <algorithm>
#include <cmath>

#include "common/constants/model/DungeonLimits.h"
#include "common/constants/model/PointOfInterest.h"
#include "server/model/community/communityCenterService.h"
#include "server/model/dungeon/dungeon.h"
#include "server/model/entities/player.h"
#include "server/model/farming/farm.h"
#include "server/model/map/gameMap.h"
#include "server/model/merchants/npcInteractionService.h"
#include "server/model/players/playerService.h"
#include "server/model/world/worldClock.h"

namespace {

constexpr float BED_INTERACTION_RADIUS = 5.0f;
constexpr float ENEMY_ATTACK_RANGE = 1.5f;
constexpr float ENEMY_DETECTION_RANGE = 6.0f;
constexpr float VAMPIRE_BLOOD_RADIUS = 5.0f;
// Enunciado: vida <= 20% deja al jugador gravemente herido.
constexpr float GRAVE_INJURY_HEALTH_RATIO = 0.2f;

float distanceBetween(const Position& a, const Position& b) {
    return std::hypot(a.x - b.x, a.y - b.y);
}

}  // namespace

WorldProgressionService::WorldProgressionService(WorldClock& clock, PlayerService& players,
                                                 GameMap& gameMap, Farm& farm, Dungeon& dungeon,
                                                 NpcInteractionService& npcInteractions,
                                                 CommunityCenterService& communityCenterService):
        clock(clock),
        players(players),
        gameMap(gameMap),
        farm(farm),
        dungeon(dungeon),
        npcInteractions(npcInteractions),
        communityCenterService(communityCenterService) {}

bool WorldProgressionService::checkAllPlayersReady() const {
    bool hasConnectedPlayer = false;

    for (const auto& [id, player]: players.getPlayers()) {
        if (!players.isPlayerConnected(id)) {
            continue;
        }
        hasConnectedPlayer = true;
        if (!player.isReadyForNextDay() && !player.getIsUnconscious()) {
            return false;
        }
    }
    return hasConnectedPlayer;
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

    const MapPosition bed = gameMap.getPoiPosition(PointOfInterest::PLAYER_BED);
    players.forEachPlayer([this, &bed](uint16_t id, Player& player) {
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

    if (changesDungeonLevel) {
        result.allBundlesCompleted |= handleBundleEvent(
                BundleId::COMBAT,
                communityCenterService.getCommunityCenter().leaveDungeonLevel(playerId));
    }

    player->setMapPosition(destination);
    gameMap.updatePlayerPosition(playerId, destination);

    if (entersDungeon && (!wasInDungeon || destination.dungeonLevel != previous.dungeonLevel)) {
        communityCenterService.getCommunityCenter().enterDungeonLevel(
                playerId, destination.dungeonLevel, levelHasSkull(destination.dungeonLevel));
    }

    result.success = true;
    return result;
}

void WorldProgressionService::updateEnemyCombat(float deltaTime) {
    for (uint8_t level = DUNGEON_MIN_LEVEL; level <= DUNGEON_MAX_LEVEL; ++level) {
        DungeonLevel& dungeonLevel = dungeon.getLevel(level);

        for (auto& enemy: dungeonLevel.getEnemies()) {
            if (enemy->getIsDead()) {
                continue;
            }

            // Busca el jugador consciente y conectado mas cercano en este nivel.
            Player* target = nullptr;
            float nearestDistance = 0.0f;
            players.forEachPlayer([&](uint16_t id, Player& player) {
                if (!players.isPlayerConnected(id) || player.getIsUnconscious()) {
                    return;
                }
                const MapPosition& position = player.getMapPosition();
                if (position.zone != MapZone::DUNGEON || position.dungeonLevel != level) {
                    return;
                }

                const float distance = distanceBetween(enemy->getPosition(), position.position);
                if (distance <= ENEMY_DETECTION_RANGE &&
                    (target == nullptr || distance < nearestDistance)) {
                    target = &player;
                    nearestDistance = distance;
                }
            });

            const MapPosition from{enemy->getPosition(), MapZone::DUNGEON, level};
            const auto canMoveTo = [&](const Position& next) {
                return gameMap.isPositionWalkable({next, MapZone::DUNGEON, level}) &&
                       gameMap.isStepClear(from, next);
            };

            if (target == nullptr || nearestDistance > ENEMY_ATTACK_RANGE) {
                if (target != nullptr) {
                    const Position next = enemy->stepTowards(target->getPosition(), deltaTime);
                    if (canMoveTo(next)) {
                        enemy->setPosition(next);
                        enemy->resetPatrolOrigin();
                        continue;
                    }
                }

                // Sin objetivo cercano o con la persecución bloqueada, patrulla en horizontal.
                const Position next = enemy->patrolStep(deltaTime);
                if (canMoveTo(next) && dungeonLevel.findUnminedRockAt(next) == nullptr) {
                    enemy->setPosition(next);
                } else {
                    enemy->reversePatrol();
                }
                continue;
            }

            if (enemy->canAttack()) {
                const float damage = enemy->getAttackDamage();
                target->takeDamage(damage);
                if (damage > 0.0f) {
                    communityCenterService.getCommunityCenter().registerPlayerDamage(
                            target->getId());
                    if (target->getIsUnconscious() ||
                        target->getHealth() <= target->getMaxHealth() * GRAVE_INJURY_HEALTH_RATIO) {
                        dungeon.getLevel(level).notifyBloodAt(target->getPosition(),
                                                              VAMPIRE_BLOOD_RADIUS);
                    }
                }
                enemy->resetAttackCooldown();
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
        return !enemy->getIsDead() && (enemy->getType() == EnemyType::SKULL_BLUE_FLAME ||
                                       enemy->getType() == EnemyType::SKULL_GREEN_FLAME);
    });
}

bool WorldProgressionService::handleBundleEvent(BundleId id, const BundleEvent& event) {
    return communityCenterService.handleBundleEvent(id, event);
}
