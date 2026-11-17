#include <algorithm>

#include "common/constants/model/AnimalType.h"
#include "common/constants/model/CropSpecies.h"
#include "common/constants/model/DungeonLimits.h"
#include "common/constants/model/MapZone.h"
#include "gtest/gtest.h"
#include "server/model/gameWorld.h"
#include "tests/test_config.h"

namespace {

const FarmTile* findTileWithCrop(const Farm& farm) {
    const auto& tiles = farm.getTiles();
    const auto it = std::find_if(tiles.begin(), tiles.end(),
                                 [](const auto& entry) { return entry.second.hasCrop(); });
    return it == tiles.end() ? nullptr : &it->second;
}

}  // namespace

TEST(CheatTest, SetHealthClampsToThePlayerMaximum) {
    const GameConfig config;
    GameWorld world(config);
    ASSERT_TRUE(world.addPlayer(1, "alice"));
    Player* player = world.getPlayer(1);

    world.applyCheat(1, CheatCode::SET_HEALTH, 0, 250);

    EXPECT_FLOAT_EQ(player->getHealth(), player->getMaxHealth());
}

TEST(CheatTest, SetEnergyChangesTheCurrentValue) {
    const GameConfig config;
    GameWorld world(config);
    ASSERT_TRUE(world.addPlayer(1, "alice"));
    Player* player = world.getPlayer(1);

    world.applyCheat(1, CheatCode::SET_ENERGY, 0, 7);

    EXPECT_FLOAT_EQ(player->getEnergy(), 7.0F);
}

TEST(CheatTest, AddGoldCanAddAndSubtract) {
    const GameConfig config;
    GameWorld world(config);
    ASSERT_TRUE(world.addPlayer(1, "alice"));
    Player* player = world.getPlayer(1);
    const uint32_t initialGold = player->getGoldenCoins();
    world.applyCheat(1, CheatCode::ADD_GOLD, 0, 100);
    ASSERT_EQ(player->getGoldenCoins(), initialGold + 100u);

    world.applyCheat(1, CheatCode::ADD_GOLD, 0, -30);

    EXPECT_EQ(player->getGoldenCoins(), initialGold + 70u);
}

TEST(CheatTest, CompleteBundleMarksItAsDone) {
    const GameConfig config;
    GameWorld world(config);
    ASSERT_TRUE(world.addPlayer(1, "alice"));

    world.applyCheat(1, CheatCode::COMPLETE_BUNDLE, static_cast<uint8_t>(BundleId::METALS), 0);

    EXPECT_TRUE(world.getCommunityCenter().isCompleted(BundleId::METALS));
    EXPECT_FALSE(world.getCommunityCenter().isCompleted(BundleId::CROPS));
}

TEST(CheatTest, CompleteAllBundlesFinishesTheGame) {
    const GameConfig config = makeTestConfig();
    GameWorld world(config);
    ASSERT_TRUE(world.addPlayer(1, "alice"));

    world.applyCheat(1, CheatCode::COMPLETE_ALL_BUNDLES, 0, 0);

    EXPECT_TRUE(world.getCommunityCenter().allCompleted());
    EXPECT_EQ(world.getState(), GameState::FINISHED);
}

TEST(CheatTest, NextDungeonLevelMovesThePlayerOneLevelDown) {
    const GameConfig config;
    GameWorld world(config);
    ASSERT_TRUE(world.addPlayer(1, "alice"));
    world.getPlayer(1)->setMapPosition({{10.0F, 10.0F}, MapZone::DUNGEON, DUNGEON_MIN_LEVEL});

    world.applyCheat(1, CheatCode::NEXT_DUNGEON_LEVEL, 0, 0);

    EXPECT_EQ(world.getPlayer(1)->getMapPosition().dungeonLevel, DUNGEON_MIN_LEVEL + 1);
}

TEST(CheatTest, CareAllCropsWatersEveryPlantedTile) {
    const GameConfig config = makeTestConfig();
    GameWorld world(config);
    ASSERT_TRUE(world.addPlayer(1, "alice"));
    Farm& farm = world.getFarm();
    ASSERT_TRUE(farm.till(10.0F, 10.0F));
    ASSERT_TRUE(farm.plant(10.0F, 10.0F, CropSpecies::POTATO));
    const FarmTile* tile = findTileWithCrop(farm);
    ASSERT_NE(tile, nullptr);

    world.applyCheat(1, CheatCode::CARE_ALL_CROPS, 0, 0);

    EXPECT_FALSE(tile->needsWater());
}

TEST(CheatTest, CareAllAnimalsCollectsTheirProducts) {
    const GameConfig config = makeTestConfig();
    GameWorld world(config);
    ASSERT_TRUE(world.addPlayer(1, "alice"));
    Farm& farm = world.getFarm();
    ASSERT_TRUE(farm.addAnimal(AnimalType::CHICKEN, {10.0F, 10.0F}));

    world.applyCheat(1, CheatCode::CARE_ALL_ANIMALS, 0, 0);

    EXPECT_FALSE(farm.getDroppedProducts().empty());
}
