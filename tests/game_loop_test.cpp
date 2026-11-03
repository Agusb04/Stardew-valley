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
#include "server/network/ClientRegistry.h"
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

}  // namespace

TEST(GameLoopTest, RoutesCommandOnlyToPlayersGame) {
    constexpr uint16_t FIRST_PLAYER_ID = 10;
    constexpr uint16_t SECOND_PLAYER_ID = 20;

    const GameConfig config = makeTestConfig();
    Lobby lobby(config);
    const CreateGameResult created =
            lobby.createGame(FIRST_PLAYER_ID, "player-one", "test-game", 4);
    ASSERT_EQ(created.code, GameResultCode::OK);

    GameWorld* gameWorld = lobby.getGame(created.gameId);
    ASSERT_NE(gameWorld, nullptr);
    ASSERT_NE(gameWorld->getPlayer(FIRST_PLAYER_ID), nullptr);
    gameWorld->getPlayer(FIRST_PLAYER_ID)->setReadyForNextDay(true);

    Queue<std::unique_ptr<GameCommand>> commandQueue;
    ClientRegistry clientRegistry;
    GameLoop gameLoop(lobby, commandQueue, clientRegistry);

    std::promise<bool> routingResult;
    std::future<bool> routingFuture = routingResult.get_future();

    commandQueue.push(std::make_unique<RoutingProbeCommand>(FIRST_PLAYER_ID, FIRST_PLAYER_ID,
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
    Lobby lobby(config);
    const CreateGameResult created = lobby.createGame(PLAYER_ID, "player-one", "test-game", 4);
    ASSERT_EQ(created.code, GameResultCode::OK);

    Queue<std::unique_ptr<GameCommand>> commandQueue;
    ClientRegistry clientRegistry;
    auto outgoingQueue = std::make_shared<OutgoingQueue>();
    clientRegistry.add(PLAYER_ID, outgoingQueue);

    GameLoop gameLoop(lobby, commandQueue, clientRegistry);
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
    commandQueue.close();
    gameLoop.join();

    EXPECT_TRUE(received);
    EXPECT_NE(message, nullptr);
}
