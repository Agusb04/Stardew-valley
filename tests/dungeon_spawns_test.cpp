#include "gtest/gtest.h"
#include "server/model/dungeon/dungeon.h"
#include "server/model/gameWorld.h"

TEST(DungeonSpawnsTest, EmptyConfigProducesNoSpawnsAndDoesNotThrow) {
    const GameConfig config;
    Dungeon dungeon(config);

    EXPECT_TRUE(dungeon.getLevel(1).getRocks().empty());
    EXPECT_TRUE(dungeon.getLevel(1).getEnemies().empty());
    EXPECT_NO_THROW(dungeon.resetSpawns());
}

TEST(GameWorldEmptyConfigTest, ConstructsAndUpdatesWithoutThrowing) {
    const GameConfig config;
    GameWorld world(config);

    EXPECT_TRUE(world.getDungeon().getLevel(1).getRocks().empty());
    EXPECT_TRUE(world.getDungeon().getLevel(1).getEnemies().empty());
    EXPECT_NO_THROW(world.addPlayer(1, "player-one"));
    EXPECT_NO_THROW(world.updateTick(0.016f));
}
