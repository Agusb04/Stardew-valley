#include "common/constants/model/PointOfInterest.h"
#include "gtest/gtest.h"
#include "server/model/gameWorld.h"
#include "tests/test_config.h"

TEST(GameWorldIntegrationTest, AddPlayerSpawnsAtBedAndRegistersInMap) {
    const GameConfig config = makeTestConfig();
    GameWorld world(config);

    ASSERT_TRUE(world.addPlayer(1, "player-one"));

    const Player* player = world.getPlayer(1);
    ASSERT_NE(player, nullptr);
    const MapPosition bed = world.getGameMap().getPoiPosition(PointOfInterest::PLAYER_BED);
    EXPECT_EQ(player->getMapPosition(), bed);
    ASSERT_EQ(world.getGameMap().getAllPlayerPositions().count(1), 1u);
    EXPECT_EQ(world.getGameMap().getAllPlayerPositions().at(1), bed);
}

TEST(GameWorldIntegrationTest, RemovePlayerRemovesFromMap) {
    const GameConfig config = makeTestConfig();
    GameWorld world(config);
    ASSERT_TRUE(world.addPlayer(1, "player-one"));

    world.removePlayer(1);

    EXPECT_EQ(world.getPlayer(1), nullptr);
    EXPECT_EQ(world.getGameMap().getAllPlayerPositions().count(1), 0u);
}
