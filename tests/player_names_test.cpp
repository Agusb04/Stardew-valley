#include "gtest/gtest.h"
#include "server/model/gameWorld.h"

TEST(PlayerNameTest, SecondPlayerWithTheSameNameIsRejected) {
    const GameConfig config;
    GameWorld world(config);

    ASSERT_TRUE(world.addPlayer(1, "alice"));
    EXPECT_FALSE(world.addPlayer(2, "alice"));
    EXPECT_TRUE(world.addPlayer(3, "bob"));

    ASSERT_TRUE(world.findPlayerByName("alice").has_value());
    EXPECT_EQ(*world.findPlayerByName("alice"), 1);
    ASSERT_TRUE(world.findPlayerByName("bob").has_value());
    EXPECT_EQ(*world.findPlayerByName("bob"), 3);
    EXPECT_FALSE(world.findPlayerByName("carol").has_value());
}

TEST(PlayerNameTest, NamesAreComparedExactly) {
    const GameConfig config;
    GameWorld world(config);

    ASSERT_TRUE(world.addPlayer(1, "alice"));
    EXPECT_TRUE(world.addPlayer(2, "Alice"));
    EXPECT_EQ(world.findPlayerByName("alice"), 1);
    EXPECT_EQ(world.findPlayerByName("Alice"), 2);
}

TEST(PlayerNameTest, RejectedDuplicateDoesNotConsumeAPlayerSlot) {
    const GameConfig config;
    GameWorld world(config);

    ASSERT_TRUE(world.addPlayer(1, "alice"));
    EXPECT_FALSE(world.addPlayer(2, "alice"));

    for (uint16_t id = 3; id <= config.game.max_players; ++id) {
        EXPECT_TRUE(world.addPlayer(id, "player" + std::to_string(id)));
    }
}
