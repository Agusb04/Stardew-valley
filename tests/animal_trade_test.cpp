#include <algorithm>

#include "common/constants/model/AnimalType.h"
#include "common/constants/model/PointOfInterest.h"
#include "gtest/gtest.h"
#include "server/model/gameWorld.h"
#include "tests/test_config.h"

namespace {

std::size_t countAnimals(const GameWorld& world, AnimalType type) {
    return static_cast<std::size_t>(
            std::count_if(world.getFarm().getAnimals().begin(), world.getFarm().getAnimals().end(),
                          [type](const FarmAnimal& animal) { return animal.getType() == type; }));
}

}  // namespace

TEST(AnimalTradeTest, MarnieSellsARealCowAndBuysItBack) {
    const GameConfig config = makeTestConfig();
    GameWorld world(config);
    ASSERT_TRUE(world.addPlayer(1, "alice"));
    Player* player = world.getPlayer(1);
    world.applyCheat(1, CheatCode::ADD_GOLD, 0, 1000);
    player->setMapPosition(world.getGameMap().getPoiPosition(PointOfInterest::MARKET_MARNIE));

    ASSERT_TRUE(world.interactWithNpc(1, PointOfInterest::MARKET_MARNIE));
    ASSERT_TRUE(world.sendNpcChat(1, "/comprar vacas 1"));
    ASSERT_EQ(countAnimals(world, AnimalType::COW), 1);
    EXPECT_FALSE(world.takePendingChats().empty());

    const uint32_t goldAfterBuy = player->getGoldenCoins();
    ASSERT_TRUE(world.sendNpcChat(1, "/vender vacas 1"));
    EXPECT_EQ(countAnimals(world, AnimalType::COW), 0);
    EXPECT_GT(player->getGoldenCoins(), goldAfterBuy);
}

TEST(AnimalTradeTest, BuyingMoreThanTheFarmCapIsRejected) {
    const GameConfig config = makeTestConfig();
    GameWorld world(config);
    ASSERT_TRUE(world.addPlayer(1, "alice"));
    world.applyCheat(1, CheatCode::ADD_GOLD, 0, 10000);
    world.getPlayer(1)->setMapPosition(
            world.getGameMap().getPoiPosition(PointOfInterest::MARKET_MARNIE));

    ASSERT_TRUE(world.interactWithNpc(1, PointOfInterest::MARKET_MARNIE));
    const auto cap = config.animals.at(AnimalType::COW).max_per_farm;
    world.sendNpcChat(1, "/comprar vacas " + std::to_string(cap + 1));
    EXPECT_EQ(countAnimals(world, AnimalType::COW), 0);
    const auto chats = world.takePendingChats();
    ASSERT_FALSE(chats.empty());
    EXPECT_NE(chats.back().dto.text.find("No caben"), std::string::npos);
}
