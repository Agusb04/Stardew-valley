#pragma once

#include "common/constants/model/BundleId.h"

class Farm;
class GameConfig;
class GameMap;
class GroundItemService;
class PlayerService;
struct ItemStack;

// Entrega las recompensas de los bundles completados. No decide cuándo se
// entregan (eso lo hace CommunityCenterService) ni maneja el reward del mercado.
class BundleRewardService {
private:
    const GameConfig& config;
    PlayerService& players;
    Farm& farm;
    GameMap& map;
    GroundItemService& groundItems;

    void giveItemToAll(const ItemStack& stack);
    void giveGoldToAll(uint32_t amount);
    void giveAnimalReward();

public:
    BundleRewardService(const GameConfig& config, PlayerService& players, Farm& farm, GameMap& map,
                        GroundItemService& groundItems);

    void apply(BundleId id);
};
