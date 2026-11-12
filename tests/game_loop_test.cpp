#include <chrono>
#include <cstdint>
#include <future>
#include <memory>
#include <string>
#include <thread>

#include "common/commands/GameCommand.h"
#include "common/config/game_config.h"
#include "common/constants/lobby/GameResultCode.h"
#include "common/queue.h"
#include "gtest/gtest.h"
#include "server/gameLoop.h"
#include "server/lobby/Lobby.h"
#include "server/model/gameWorld.h"
#include "server/network/SenderMessages/OutGoingMessages.h"
#include "tests/test_config.h"

namespace {

class RoutingProbeCommand final: public GameCommand {
private:
    uint16_t expectedPlayerId;
    uint16_t unexpectedPlayerId;
    std::promise<bool>& result;

public:
    RoutingProbeCommand(uint16_t clientId, uint16_t expectedPlayerId, uint16_t unexpectedPlayerId,
                        std::promise<bool>& result):
            GameCommand(clientId),
            expectedPlayerId(expectedPlayerId),
            unexpectedPlayerId(unexpectedPlayerId),
            result(result) {}

    void execute(GameWorld& world) override {
        const bool routedToExpectedGame = world.getPlayer(expectedPlayerId) != nullptr;
        const bool routedAwayFromOtherGame = world.getPlayer(unexpectedPlayerId) == nullptr;
        result.set_value(routedToExpectedGame && routedAwayFromOtherGame);
    }
};

class CountingCommand final: public GameCommand {
private:
    int& counter;

public:
    CountingCommand(uint16_t clientId, int& counter): GameCommand(clientId), counter(counter) {}

    void execute(GameWorld&) override { ++counter; }
};

}  // namespace

TEST(GameLoopTest, RoutesCommandOnlyToPlayersGame) {
    constexpr uint16_t FIRST_PLAYER_ID = 10;
    constexpr uint16_t SECOND_PLAYER_ID = 20;

    const GameConfig config = makeTestConfig();
    GameInfo info;
    info.id = 1;
    info.gameName = "test-game";
    info.ownerName = "player-one";
    info.maxPlayers = 4;

    GameLoop gameLoop(config, info);
    ASSERT_TRUE(gameLoop.addPlayer(FIRST_PLAYER_ID, "player-one"));

    ASSERT_TRUE(gameLoop.withPlayer(FIRST_PLAYER_ID,
                                    [](Player& player) { player.setReadyForNextDay(true); }));

    std::promise<bool> routingResult;
    std::future<bool> routingFuture = routingResult.get_future();

    gameLoop.pushCommand(std::make_unique<RoutingProbeCommand>(FIRST_PLAYER_ID, FIRST_PLAYER_ID,
                                                               SECOND_PLAYER_ID, routingResult));

    gameLoop.start();

    const std::future_status status = routingFuture.wait_for(std::chrono::milliseconds(500));

    gameLoop.stop();
    gameLoop.join();

    ASSERT_EQ(status, std::future_status::ready);
    EXPECT_TRUE(routingFuture.get());
}

TEST(GameLoopTest, SendsSnapshotsToConnectedPlayers) {
    constexpr uint16_t PLAYER_ID = 30;

    const GameConfig config = makeTestConfig();
    GameInfo info;
    info.id = 1;
    info.gameName = "test-game";
    info.ownerName = "player-one";
    info.maxPlayers = 4;

    auto outgoingQueue = std::make_shared<OutgoingQueue>();
    GameLoop gameLoop(config, info);
    ASSERT_TRUE(gameLoop.addPlayer(PLAYER_ID, "player-one", outgoingQueue));

    gameLoop.start();

    std::unique_ptr<OutGoingMessage> message;
    bool received = false;
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(500);
    while (!received && std::chrono::steady_clock::now() < deadline) {
        received = outgoingQueue->try_pop(message);
        if (!received) {
            std::this_thread::sleep_for(std::chrono::milliseconds(2));
        }
    }

    gameLoop.stop();
    gameLoop.join();

    EXPECT_TRUE(received);
    EXPECT_NE(message, nullptr);
}

TEST(GameLoopTest, StopsLoopWhenGameFinishes) {
    constexpr uint16_t PLAYER_ID = 35;

    const GameConfig config = makeTestConfig();
    GameInfo info;
    info.id = 1;
    info.gameName = "test-game";
    info.ownerName = "player-one";
    info.maxPlayers = 4;

    GameLoop gameLoop(config, info);
    ASSERT_TRUE(gameLoop.addPlayer(PLAYER_ID, "player-one"));

    gameLoop.start();
    gameLoop.finish();

    const auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(500);
    while (gameLoop.is_alive() && std::chrono::steady_clock::now() < deadline) {
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }

    EXPECT_FALSE(gameLoop.is_alive());
    EXPECT_EQ(gameLoop.getState(), GameState::FINISHED);
    gameLoop.join();
}

TEST(GameLoopTest, LimitsCommandsProcessedPerTick) {
    constexpr uint16_t PLAYER_ID = 36;
    constexpr int COMMAND_COUNT = 300;

    const GameConfig config = makeTestConfig();
    GameInfo info;
    info.id = 1;
    info.gameName = "test-game";
    info.ownerName = "player-one";
    info.maxPlayers = 4;

    GameLoop gameLoop(config, info);
    ASSERT_TRUE(gameLoop.addPlayer(PLAYER_ID, "player-one"));

    int executed = 0;
    for (int i = 0; i < COMMAND_COUNT; ++i) {
        ASSERT_TRUE(gameLoop.pushCommand(std::make_unique<CountingCommand>(PLAYER_ID, executed)));
    }

    ASSERT_TRUE(gameLoop.processPendingCommands());
    EXPECT_GT(executed, 0);
    EXPECT_LT(executed, COMMAND_COUNT);

    ASSERT_TRUE(gameLoop.processPendingCommands());
    EXPECT_EQ(executed, COMMAND_COUNT);
}

TEST(GameLoopTest, CanRestartAfterStopping) {
    constexpr uint16_t PLAYER_ID = 40;
    constexpr uint16_t OTHER_PLAYER_ID = 41;

    const GameConfig config = makeTestConfig();
    GameInfo info;
    info.id = 1;
    info.gameName = "test-game";
    info.ownerName = "player-one";
    info.maxPlayers = 4;

    GameLoop gameLoop(config, info);
    ASSERT_TRUE(gameLoop.addPlayer(PLAYER_ID, "player-one"));
    gameLoop.start();
    gameLoop.stop();
    gameLoop.join();
    ASSERT_FALSE(gameLoop.is_alive());

    std::promise<bool> routingResult;
    std::future<bool> routingFuture = routingResult.get_future();
    ASSERT_TRUE(gameLoop.pushCommand(std::make_unique<RoutingProbeCommand>(
            PLAYER_ID, PLAYER_ID, OTHER_PLAYER_ID, routingResult)));

    gameLoop.start();
    const std::future_status status = routingFuture.wait_for(std::chrono::milliseconds(500));
    gameLoop.stop();
    gameLoop.join();

    ASSERT_EQ(status, std::future_status::ready);
    EXPECT_TRUE(routingFuture.get());
}

TEST(GameLoopTest, AllowsAndDeniesJoiningBasedOnRules) {
    const GameConfig config = makeTestConfig();
    GameInfo info;
    info.id = 1;
    info.gameName = "test-game";
    info.ownerName = "owner";
    info.maxPlayers = 2;

    GameLoop gameLoop(config, info);
    ASSERT_TRUE(gameLoop.addPlayer(1, "owner"));

    // Exceeds max players
    EXPECT_EQ(gameLoop.joinPlayer(2, "player-two"), GameResultCode::OK);
    EXPECT_EQ(gameLoop.joinPlayer(3, "player-three"), GameResultCode::GAME_FULL);

    // Reconnecting connected player is invalid
    EXPECT_EQ(gameLoop.joinPlayer(4, "owner"), GameResultCode::INVALID_OPERATION);

    // Disconnecting and reconnecting works only with the player's session token
    const std::string ownerToken = gameLoop.getSessionToken("owner");
    ASSERT_FALSE(ownerToken.empty());
    gameLoop.onPlayerDisconnected(1);
    EXPECT_EQ(gameLoop.joinPlayer(5, "owner"), GameResultCode::INVALID_SESSION);
    EXPECT_EQ(gameLoop.joinPlayer(5, "owner", "not-the-token"), GameResultCode::INVALID_SESSION);
    EXPECT_EQ(gameLoop.joinPlayer(5, "owner", ownerToken), GameResultCode::OK);

    // Finished game rejects join
    gameLoop.finish();
    EXPECT_EQ(gameLoop.joinPlayer(6, "someone-else"), GameResultCode::INVALID_OPERATION);
}
