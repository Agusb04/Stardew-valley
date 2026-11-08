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
    EXPECT_EQ(world.getPlayer(1)->getFacingDirection(), Direction::RIGHT);
    EXPECT_EQ(after.zone, before.zone);
    EXPECT_EQ(after.dungeonLevel, before.dungeonLevel);
    EXPECT_EQ(world.getGameMap().getAllPlayerPositions().at(1), after);
}


TEST(GameWorldIntegrationTest, SnapshotPublishesPlayerFacingDirection) {
    const GameConfig config = makeTestConfig();
    GameWorld world(config);
    ASSERT_TRUE(world.addPlayer(1, "player-one"));

    ASSERT_TRUE(world.movePlayer(1, -1.0f, 0.0f, 0.01f));

    const Snapshot snapshot = world.makeSnapshot();
    ASSERT_EQ(snapshot.players.size(), 1u);
    EXPECT_EQ(snapshot.players.front().direction, static_cast<uint8_t>(Direction::LEFT));
}

TEST(GameWorldIntegrationTest, LowEnergyStillHalvesContinuousMovementSpeed) {
    const GameConfig config = makeTestConfig();
    GameWorld world(config);
    ASSERT_TRUE(world.addPlayer(1, "player-one"));

    Player* player = world.getPlayer(1);
    ASSERT_NE(player, nullptr);
    player->setEnergy(player->getMaxEnergy() * 0.1f);
    const Position before = player->getPosition();

    ASSERT_TRUE(world.movePlayer(1, 1.0f, 0.0f, 0.01f));

    const float expectedDistance = config.player.movement_speed * 0.5f * 0.01f;
    EXPECT_FLOAT_EQ(player->getPosition().x - before.x, expectedDistance);
    EXPECT_FLOAT_EQ(player->getPosition().y, before.y);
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

TEST(GameWorldIntegrationTest, MovePlayerRejectsNegativeCoordinates) {
    const GameConfig config = makeTestConfig();
    GameWorld world(config);
    ASSERT_TRUE(world.addPlayer(1, "player-one"));
    const MapPosition before = world.getPlayer(1)->getMapPosition();

    ASSERT_FALSE(world.movePlayer(1, -1.0f, 0.0f, 1000000.0f));

    EXPECT_EQ(world.getPlayer(1)->getMapPosition(), before);
    EXPECT_EQ(world.getGameMap().getAllPlayerPositions().at(1), before);
}

TEST(GameWorldIntegrationTest, ChangePlayerZoneRejectsNegativePosition) {
    const GameConfig config = makeTestConfig();
    GameWorld world(config);
    ASSERT_TRUE(world.addPlayer(1, "player-one"));
    const MapPosition before = world.getPlayer(1)->getMapPosition();

    EXPECT_FALSE(world.changePlayerZone(1, {{-1.0f, 20.0f}, MapZone::FARM, 0}));

    EXPECT_EQ(world.getPlayer(1)->getMapPosition(), before);
    EXPECT_EQ(world.getGameMap().getAllPlayerPositions().at(1), before);
}

TEST(GameWorldIntegrationTest, DayEndsWhenTimeLimitIsReached) {
    const GameConfig config = makeTestConfig();
    GameWorld world(config);
    ASSERT_TRUE(world.addPlayer(1, "player-one"));
    ASSERT_FALSE(world.getPlayer(1)->isReadyForNextDay());

    world.updateTick(config.game.day_duration_seconds());

    EXPECT_EQ(world.getCurrentDay(), 2u);
    EXPECT_EQ(world.getHour(), 6);
    EXPECT_EQ(world.getMinute(), 0);
    const MapPosition bed = world.getGameMap().getPoiPosition(PointOfInterest::PLAYER_BED);
    EXPECT_EQ(world.getPlayer(1)->getMapPosition(), bed);
}

TEST(GameWorldIntegrationTest, DayChangeRecoveryDependsOnSleepingInBed) {
    const GameConfig config = makeTestConfig();
    GameWorld world(config);
    ASSERT_TRUE(world.addPlayer(1, "slept-in-bed"));
    ASSERT_TRUE(world.addPlayer(2, "in-dungeon"));
    ASSERT_TRUE(world.changePlayerZone(2, {{10.0f, 20.0f}, MapZone::DUNGEON, 3}));

    Player* inBed = world.getPlayer(1);
    Player* inDungeon = world.getPlayer(2);
    inBed->takeDamage(90.0f);
    inBed->consumeEnergy(90.0f);
    inDungeon->takeDamage(90.0f);
    inDungeon->consumeEnergy(90.0f);
    inBed->setReadyForNextDay(true);
    inDungeon->setReadyForNextDay(true);

    world.updateTick(0.016f);

    EXPECT_EQ(world.getCurrentDay(), 2u);
    EXPECT_FLOAT_EQ(inBed->getHealth(), inBed->getMaxHealth());
    EXPECT_FLOAT_EQ(inBed->getEnergy(), inBed->getMaxEnergy());
    EXPECT_FLOAT_EQ(inDungeon->getHealth(), inDungeon->getMaxHealth() * 0.5f);
    EXPECT_FLOAT_EQ(inDungeon->getEnergy(), inDungeon->getMaxEnergy() * 0.5f);
}
