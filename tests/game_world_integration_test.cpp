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

TEST(GameWorldIntegrationTest, MovePlayerUpdatesPlayerAndMap) {
    const GameConfig config = makeTestConfig();
    GameWorld world(config);
    ASSERT_TRUE(world.addPlayer(1, "player-one"));
    const MapPosition before = world.getPlayer(1)->getMapPosition();

    ASSERT_TRUE(world.movePlayer(1, 1.0f, 0.0f, 1.0f));

    const MapPosition after = world.getPlayer(1)->getMapPosition();
    EXPECT_GT(after.position.x, before.position.x);
    EXPECT_EQ(after.zone, before.zone);
    EXPECT_EQ(after.dungeonLevel, before.dungeonLevel);
    EXPECT_EQ(world.getGameMap().getAllPlayerPositions().at(1), after);
}

TEST(GameWorldIntegrationTest, MovePlayerRejectsNonWalkablePosition) {
    const GameConfig config = makeTestConfig();
    GameWorld world(config);
    ASSERT_TRUE(world.addPlayer(1, "player-one"));
    const MapPosition before = world.getPlayer(1)->getMapPosition();

    ASSERT_FALSE(world.movePlayer(1, 1.0f, 0.0f, 1000.0f));

    EXPECT_EQ(world.getPlayer(1)->getMapPosition(), before);
    EXPECT_EQ(world.getGameMap().getAllPlayerPositions().at(1), before);
}

TEST(GameWorldIntegrationTest, ChangePlayerZoneUpdatesPlayerAndMap) {
    const GameConfig config = makeTestConfig();
    GameWorld world(config);
    ASSERT_TRUE(world.addPlayer(1, "player-one"));
    const MapPosition dungeon{{10.0f, 20.0f}, MapZone::DUNGEON, 3};

    ASSERT_TRUE(world.changePlayerZone(1, dungeon));

    EXPECT_EQ(world.getPlayer(1)->getMapPosition(), dungeon);
    EXPECT_EQ(world.getGameMap().getAllPlayerPositions().at(1), dungeon);
}

TEST(GameWorldIntegrationTest, ClockAdvancesInSeconds) {
    const GameConfig config = makeTestConfig();
    GameWorld world(config);
    ASSERT_TRUE(world.addPlayer(1, "player-one"));
    const float secondsPerHour = config.game.day_duration_seconds() / GAME_HOURS_PER_DAY;

    EXPECT_EQ(world.getHour(), 6);
    EXPECT_EQ(world.getMinute(), 0);

    world.updateTick(secondsPerHour);
    EXPECT_EQ(world.getHour(), 7);
    EXPECT_EQ(world.getMinute(), 0);

    world.updateTick(secondsPerHour / 2.0f);
    EXPECT_EQ(world.getHour(), 7);
    EXPECT_EQ(world.getMinute(), 30);
}

namespace {

class NoOpCommand final: public GameCommand {
public:
    explicit NoOpCommand(uint16_t clientId): GameCommand(clientId) {}
    void execute(GameWorld&) override {}
};

}  // namespace

TEST(GameWorldIntegrationTest, DayChangeAdvancesFarmAndReturnsPlayersToBed) {
    const GameConfig config = makeTestConfig();
    GameWorld world(config);
    ASSERT_TRUE(world.addPlayer(1, "player-one"));
    ASSERT_TRUE(world.getFarm().till(10.0f, 10.0f));
    ASSERT_TRUE(world.getFarm().plant(10.0f, 10.0f, CropSpecies::PUMPKIN));
    ASSERT_TRUE(world.getFarm().water(10.0f, 10.0f));
    ASSERT_TRUE(world.changePlayerZone(1, {{10.0f, 20.0f}, MapZone::DUNGEON, 3}));
    world.getPlayer(1)->setReadyForNextDay(true);

    world.updateTick(0.016f);

    EXPECT_EQ(world.getCurrentDay(), 2u);
    EXPECT_EQ(world.getHour(), 6);
    const auto& tiles = world.getFarm().getTiles();
    ASSERT_EQ(tiles.size(), 1u);
    const FarmTile& tile = tiles.begin()->second;
    ASSERT_TRUE(tile.hasCrop());
    EXPECT_EQ(tile.getCrop()->getState(), CropState::GROWING);
    const MapPosition bed = world.getGameMap().getPoiPosition(PointOfInterest::PLAYER_BED);
    EXPECT_EQ(world.getPlayer(1)->getMapPosition(), bed);
    EXPECT_EQ(world.getGameMap().getAllPlayerPositions().at(1), bed);
}

TEST(GameWorldIntegrationTest, ExecuteGameCommandReturnsTrueForValidPlayer) {
    const GameConfig config = makeTestConfig();
    GameWorld world(config);
    ASSERT_TRUE(world.addPlayer(1, "player-one"));
    world.getPlayer(1)->setReadyForNextDay(true);
    NoOpCommand command(1);

    EXPECT_TRUE(world.executeGameCommand(1, command));
    EXPECT_FALSE(world.executeGameCommand(2, command));
}
