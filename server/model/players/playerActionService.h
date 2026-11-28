#pragma once

#include <cstdint>
#include <optional>
#include <random>

#include "common/config/game_config.h"
#include "common/constants/model/CropSpecies.h"
#include "common/constants/model/Direction.h"
#include "common/constants/model/Tools.h"
#include "server/model/community/communityCenter.h"

class Dungeon;
class Enemy;
class Farm;
class GroundItemService;
class Player;
struct MapPosition;
class PlayerService;

class PlayerActionService {
public:
    struct AttackResult {
        bool success{false};
        std::optional<BundleEvent> bundleEvent;
    };

    PlayerActionService(const GameConfig& config, PlayerService& playerService, Farm& farm,
                        Dungeon& dungeon, GroundItemService& groundItems,
                        CommunityCenter& communityCenter, std::mt19937& rng);

    bool plantCrop(uint16_t playerId, CropSpecies species);
    bool useTool(uint16_t playerId, Tools tool);
    bool harvestCrop(uint16_t playerId);
    bool collectAnimalProduct(uint16_t playerId);
    AttackResult attack(uint16_t playerId, Direction direction);

private:
    const GameConfig& config;
    PlayerService& playerService;
    Farm& farm;
    Dungeon& dungeon;
    GroundItemService& groundItems;
    CommunityCenter& communityCenter;
    std::mt19937& rng;

    BundleEvent registerEnemyDefeat(const Enemy& enemy, uint8_t dungeonLevel);
    bool useFarmTool(Player& player, Tools tool, const MapPosition& target);
    bool usePickaxe(Player& player, const MapPosition& target);
};
