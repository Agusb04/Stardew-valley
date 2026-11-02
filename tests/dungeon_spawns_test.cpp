#include "gtest/gtest.h"
#include "server/model/dungeon/dungeon.h"

TEST(DungeonSpawnsTest, EmptyConfigProducesNoSpawnsAndDoesNotThrow) {
    const GameConfig config;
    Dungeon dungeon(config);

    EXPECT_TRUE(dungeon.getLevel(1).getRocks().empty());
    EXPECT_TRUE(dungeon.getLevel(1).getEnemies().empty());
    EXPECT_NO_THROW(dungeon.resetSpawns());
}
