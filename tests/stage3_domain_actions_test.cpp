#include <cstdint>

#include "common/constants/model/CropSpecies.h"
#include "common/constants/model/ItemType.h"
#include "common/constants/model/MapZone.h"
#include "common/constants/model/MineralType.h"
#include "common/constants/model/TileGrid.h"
#include "common/constants/model/Tools.h"
#include "common/items/ItemId.h"
#include "gtest/gtest.h"
#include "server/model/farming/farm.h"
#include "server/model/gameWorld.h"
#include "server/model/items/itemFactory.h"
#include "tests/test_config.h"

TEST(Stage3DomainActionsTest, CropWithoutEnoughWaterDoesNotDieAndDoesNotGrow) {
    GameConfig config = makeTestConfig();
    Farm farm(config);

    ASSERT_TRUE(farm.till(0.0f, 0.0f));
    ASSERT_TRUE(farm.plant(0.0f, 0.0f, CropSpecies::PUMPKIN));

    farm.advanceDay();

    const auto& tiles = farm.getTiles();
    ASSERT_EQ(tiles.size(), 1u);
    const Crop* crop = tiles.begin()->second.getCrop();
    ASSERT_NE(crop, nullptr);
    EXPECT_EQ(crop->getState(), CropState::SEEDED);
}

TEST(Stage3DomainActionsTest, PlantingConsumesOneSeedAndEnergyOnlyOnSuccess) {
    GameConfig config = makeTestConfig();
    GameWorld world(config);
    ASSERT_TRUE(world.addPlayer(1, "farmer"));

    Player* player = world.getPlayer(1);
    ASSERT_NE(player, nullptr);

    const auto seeds = ItemFactory::createSeed(CropSpecies::PUMPKIN, 2);
    ASSERT_TRUE(seeds.has_value());
    ASSERT_TRUE(player->addItem(*seeds));

    ASSERT_TRUE(world.useTool(1, Tools::SHOVEL));

    const float energyBeforePlant = player->getEnergy();
    ASSERT_TRUE(world.plantCrop(1, CropSpecies::PUMPKIN));

    EXPECT_EQ(player->countItem(static_cast<uint16_t>(ItemId::PUMPKIN_SEED)), 1u);
    EXPECT_FLOAT_EQ(player->getEnergy(), energyBeforePlant - config.player.action_energy_cost);

    const float energyBeforeFailedPlant = player->getEnergy();
    ASSERT_FALSE(world.plantCrop(1, CropSpecies::PUMPKIN));

    EXPECT_EQ(player->countItem(static_cast<uint16_t>(ItemId::PUMPKIN_SEED)), 1u);
    EXPECT_FLOAT_EQ(player->getEnergy(), energyBeforeFailedPlant);
}

TEST(Stage3DomainActionsTest, EveryValidPickaxeSwingConsumesEnergyEvenBeforeRockBreaks) {
    GameConfig config = makeTestConfig();
    GameWorld world(config);
    ASSERT_TRUE(world.addPlayer(1, "miner"));

    auto& level = world.getDungeon().getLevel(1);
    auto& rocks = level.getRocks();
    rocks.clear();

    MaterialConfig coalConfig = config.materials.at(MineralType::COAL);
    coalConfig.required_hits = 2;
    coalConfig.break_probability = 0.0f;
    coalConfig.orc_horde_probability = 0.0f;

    const Position playerPosition{10.0f, 10.0f};
    const Position rockPosition{10.0f, 11.0f};
    rocks.emplace_back(999, MineralType::COAL, rockPosition, coalConfig);

    ASSERT_TRUE(world.changePlayerZone(1, {playerPosition, MapZone::DUNGEON, 1}));
    Player* player = world.getPlayer(1);
    ASSERT_NE(player, nullptr);

    const float energyBefore = player->getEnergy();

    EXPECT_TRUE(world.useTool(1, Tools::PICKAXE));
    EXPECT_FLOAT_EQ(player->getEnergy(), energyBefore - config.player.action_energy_cost);
    EXPECT_EQ(player->countItem(static_cast<uint16_t>(ItemId::COAL)), 0u);
    EXPECT_FALSE(rocks.front().getIsMined());

    EXPECT_TRUE(world.useTool(1, Tools::PICKAXE));
    EXPECT_FLOAT_EQ(player->getEnergy(), energyBefore - (2.0f * config.player.action_energy_cost));
    EXPECT_EQ(player->countItem(static_cast<uint16_t>(ItemId::COAL)), 1u);
    EXPECT_TRUE(rocks.front().getIsMined());
}

TEST(Stage3DomainActionsTest, SilverMiningCanSpawnAnOrcHorde) {
    GameConfig config = makeTestConfig();
    GameWorld world(config);
    ASSERT_TRUE(world.addPlayer(1, "miner"));

    auto& level = world.getDungeon().getLevel(1);
    auto& rocks = level.getRocks();
    rocks.clear();

    MaterialConfig silverConfig = config.materials.at(MineralType::SILVER);
    silverConfig.required_hits = 1;
    silverConfig.break_probability = 0.0f;
    silverConfig.orc_horde_probability = 1.0f;

    const Position playerPosition{10.0f, 10.0f};
    const Position rockPosition{10.0f, 11.0f};
    rocks.emplace_back(1000, MineralType::SILVER, rockPosition, silverConfig);
    ASSERT_TRUE(world.changePlayerZone(1, {playerPosition, MapZone::DUNGEON, 1}));

    const std::size_t enemiesBefore = level.getEnemies().size();

    ASSERT_TRUE(world.useTool(1, Tools::PICKAXE));

    const std::size_t spawned = level.getEnemies().size() - enemiesBefore;
    EXPECT_GE(spawned, 3u);
    EXPECT_LE(spawned, 6u);
}

TEST(Stage3DomainActionsTest, CowMilkMustBeCollectedAndConsumesEnergy) {
    GameConfig config = makeTestConfig();
    GameWorld world(config);
    ASSERT_TRUE(world.addPlayer(1, "rancher"));

    Player* player = world.getPlayer(1);
    ASSERT_NE(player, nullptr);
    const Position playerPosition = player->getPosition();
    const Position targetPosition =
            TileGrid::adjacent(playerPosition, player->getFacingDirection());

    ASSERT_TRUE(world.getFarm().addAnimal(AnimalType::COW, targetPosition));
    world.getFarm().advanceDay();
    world.getFarm().advanceDay();

    const float energyBefore = player->getEnergy();
    ASSERT_TRUE(world.collectAnimalProduct(1));

    EXPECT_EQ(player->countItem(static_cast<uint16_t>(ItemId::MILK)), 1u);
    EXPECT_FLOAT_EQ(player->getEnergy(), energyBefore - config.player.action_energy_cost);
}

TEST(Stage3DomainActionsTest, ChickenDropsOneEggPerDayAndPlayerCanPickItUp) {
    GameConfig config = makeTestConfig();
    GameWorld world(config);
    ASSERT_TRUE(world.addPlayer(1, "rancher"));

    Player* player = world.getPlayer(1);
    ASSERT_NE(player, nullptr);
    const Position playerPosition = player->getPosition();
    const Position targetPosition =
            TileGrid::adjacent(playerPosition, player->getFacingDirection());

    ASSERT_TRUE(world.getFarm().addAnimal(AnimalType::CHICKEN, targetPosition));
    world.getFarm().advanceDay();

    ASSERT_EQ(world.getFarm().getDroppedProducts().size(), 1u);
    EXPECT_EQ(world.getFarm().getDroppedProducts().front().quantity, 1u);

    const float energyBefore = player->getEnergy();
    ASSERT_TRUE(world.collectAnimalProduct(1));

    EXPECT_EQ(player->countItem(static_cast<uint16_t>(ItemId::EGG)), 1u);
    EXPECT_FLOAT_EQ(player->getEnergy(), energyBefore - config.player.action_energy_cost);
}

TEST(Stage3DomainActionsTest, FarmingActionsUseTheTileImmediatelyInFrontOfPlayer) {
    GameConfig config = makeTestConfig();
    GameWorld world(config);
    ASSERT_TRUE(world.addPlayer(1, "farmer"));

    Player* player = world.getPlayer(1);
    ASSERT_NE(player, nullptr);
    const Position currentTile = TileGrid::origin(player->getPosition());
    const Position targetTile = TileGrid::adjacent(player->getPosition(), Direction::DOWN);

    ASSERT_TRUE(world.useTool(1, Tools::SHOVEL));

    const auto& tiles = world.getFarm().getTiles();
    ASSERT_EQ(tiles.size(), 1u);
    EXPECT_EQ(tiles.begin()->second.getPosition(), targetTile);
    EXPECT_FALSE(TileGrid::sameTile(tiles.begin()->second.getPosition(), currentTile));

    const auto seeds = ItemFactory::createSeed(CropSpecies::PUMPKIN);
    ASSERT_TRUE(seeds.has_value());
    ASSERT_TRUE(player->addItem(*seeds));
    ASSERT_TRUE(world.plantCrop(1, CropSpecies::PUMPKIN));
    ASSERT_TRUE(world.useTool(1, Tools::WATERING_CAN));

    ASSERT_TRUE(tiles.begin()->second.hasCrop());
    EXPECT_EQ(tiles.begin()->second.getPosition(), targetTile);
}

TEST(Stage3DomainActionsTest, PickaxeOnlyHitsTheRockOnTheFacingTile) {
    GameConfig config = makeTestConfig();
    GameWorld world(config);
    ASSERT_TRUE(world.addPlayer(1, "miner"));

    auto& level = world.getDungeon().getLevel(1);
    auto& rocks = level.getRocks();
    rocks.clear();

    MaterialConfig coalConfig = config.materials.at(MineralType::COAL);
    coalConfig.required_hits = 1;
    coalConfig.break_probability = 0.0f;
    coalConfig.orc_horde_probability = 0.0f;

    const Position playerPosition{10.0f, 10.0f};
    rocks.emplace_back(2000, MineralType::COAL, playerPosition, coalConfig);
    ASSERT_TRUE(world.changePlayerZone(1, {playerPosition, MapZone::DUNGEON, 1}));

    Player* player = world.getPlayer(1);
    ASSERT_NE(player, nullptr);
    const float energyBefore = player->getEnergy();

    EXPECT_FALSE(world.useTool(1, Tools::PICKAXE));
    EXPECT_FLOAT_EQ(player->getEnergy(), energyBefore);
    EXPECT_FALSE(rocks.front().getIsMined());

    const Position targetTile = TileGrid::adjacent(playerPosition, Direction::DOWN);
    rocks.emplace_back(2001, MineralType::COAL, targetTile, coalConfig);

    EXPECT_TRUE(world.useTool(1, Tools::PICKAXE));
    EXPECT_FALSE(rocks.front().getIsMined());
    EXPECT_TRUE(rocks.back().getIsMined());
}

TEST(Stage3DomainActionsTest, AnimalCollectionUsesOnlyTheFacingTile) {
    GameConfig config = makeTestConfig();
    GameWorld world(config);
    ASSERT_TRUE(world.addPlayer(1, "rancher"));

    Player* player = world.getPlayer(1);
    ASSERT_NE(player, nullptr);
    const Position currentTile = TileGrid::origin(player->getPosition());
    const Position targetTile =
            TileGrid::adjacent(player->getPosition(), player->getFacingDirection());

    ASSERT_TRUE(world.getFarm().addAnimal(AnimalType::COW, currentTile));
    ASSERT_TRUE(world.getFarm().addAnimal(AnimalType::COW, targetTile));
    world.getFarm().advanceDay();
    world.getFarm().advanceDay();

    ASSERT_TRUE(world.collectAnimalProduct(1));

    const auto& animals = world.getFarm().getAnimals();
    ASSERT_EQ(animals.size(), 2u);
    EXPECT_TRUE(animals.front().isProductReady());
    EXPECT_FALSE(animals.back().isProductReady());
}
