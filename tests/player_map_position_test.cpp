#include <cstdint>

#include "gtest/gtest.h"
#include "server/model/entities/player.h"

namespace {

constexpr uint16_t TEST_PLAYER_ID = 1;

Player makePlayer() {
    const PlayerConfig config;
    return Player(TEST_PLAYER_ID, "tester", Position{10.0f, 20.0f}, 0, config);
}

}  // namespace

TEST(PlayerMapPositionTest, StartsInFarmAtStartingPosition) {
    Player player = makePlayer();

    const MapPosition position = player.getMapPosition();

    EXPECT_EQ(position.zone, MapZone::FARM);
    EXPECT_EQ(position.dungeonLevel, 0);
    EXPECT_EQ(position.position, (Position{10.0f, 20.0f}));
    EXPECT_EQ(player.getPosition(), (Position{10.0f, 20.0f}));
    EXPECT_FLOAT_EQ(player.getMovementSpeed(), 100.0f);
}

TEST(PlayerMapPositionTest, SetMapPositionUpdatesZoneAndPosition) {
    Player player = makePlayer();
    const MapPosition destination{{1.0f, 2.0f}, MapZone::DUNGEON, 3};

    player.setMapPosition(destination);

    EXPECT_EQ(player.getMapPosition(), destination);
    EXPECT_EQ(player.getPosition(), destination.position);
}
