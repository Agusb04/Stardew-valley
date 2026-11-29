#pragma once

#include <cstdint>
#include <random>
#include <unordered_map>

#include "common/constants/model/BundleId.h"
#include "common/constants/model/Direction.h"

struct BundleEvent;
struct Position;
struct MapPosition;
class CommunityCenterService;
class Dungeon;
class DungeonLevel;
class Enemy;
class Player;
class Farm;
class GameMap;
class NpcInteractionService;
class NotificationBus;
class PlayerService;
class WorldClock;

class WorldProgressionService {
public:
    struct ZoneChangeResult {
        bool success{false};
        bool allBundlesCompleted{false};
    };

    WorldProgressionService(WorldClock& clock, PlayerService& players, GameMap& gameMap, Farm& farm,
                            Dungeon& dungeon, NpcInteractionService& npcInteractions,
                            CommunityCenterService& communityCenterService,
                            NotificationBus& notifications);

    bool checkAllPlayersReady(bool unconsciousCountsAsReady) const;
    // Acuesta o levanta al jugador. Solo se puede acostar consciente y cerca de su cama.
    bool setSleeping(uint16_t playerId, bool sleeping);
    bool advanceToNextDay();
    ZoneChangeResult changePlayerZone(uint16_t playerId, const MapPosition& destination);
    void updateEnemyCombat(float deltaTime);

private:
    WorldClock& clock;
    PlayerService& players;
    GameMap& gameMap;
    Farm& farm;
    Dungeon& dungeon;
    NpcInteractionService& npcInteractions;
    CommunityCenterService& communityCenterService;
    NotificationBus& notifications;

    // Dirección de patrulla persistida por enemigo y generador para elegir nuevas direcciones.
    std::unordered_map<uint16_t, Direction> patrolDirections;
    std::mt19937 patrolRng{std::random_device{}()};

    void applyEnemyDamage(Player& target, float damage, uint8_t level);
    void updateEnemy(Enemy& enemy, uint8_t level, DungeonLevel& dungeonLevel, float deltaTime);
    Player* findNearestTarget(const Enemy& enemy, uint8_t level, float& distance);
    bool canEnemyMoveTo(const Enemy& enemy, const Position& next, uint8_t level,
                        DungeonLevel& dungeonLevel);
    void moveEnemy(Enemy& enemy, const Player* target, uint8_t level, DungeonLevel& dungeonLevel,
                   float deltaTime);
    void patrol(Enemy& enemy, uint8_t level, DungeonLevel& dungeonLevel, float deltaTime);
    void wander(Enemy& enemy, uint8_t level, DungeonLevel& dungeonLevel, float deltaTime);
    bool tryWanderDirection(Enemy& enemy, Direction direction, uint8_t level,
                            DungeonLevel& dungeonLevel, float deltaTime);
    void updateTraps(DungeonLevel& dungeonLevel, uint8_t level, float deltaTime);
    void advanceProjectiles(DungeonLevel& dungeonLevel, uint8_t level, float deltaTime);
    bool levelHasSkull(uint8_t dungeonLevel) const;
    bool handleBundleEvent(BundleId id, const BundleEvent& event);
};
