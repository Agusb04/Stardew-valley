#include <algorithm>
#include <chrono>
#include <cstdint>
#include <memory>
#include <string>
#include <utility>

#include "common/commands/GameCommand.h"
#include "common/commands/movement/MoveCommand.h"
#include "common/constants/lobby/GameResultCode.h"
#include "common/constants/model/MovementLimits.h"
#include "gtest/gtest.h"
#include "server/gameLoop.h"
#include "server/lobby/Lobby.h"
#include "server/model/gameWorld.h"
#include "server/network/NetworkLimits.h"
#include "server/network/RateLimiter.h"
#include "tests/test_config.h"

namespace {

using std::chrono::milliseconds;
using std::chrono::seconds;

constexpr uint16_t ALICE_ID = 1;
constexpr uint16_t BOB_ID = 2;
constexpr uint16_t IMPOSTOR_ID = 3;

class NoopCommand final: public GameCommand {
public:
    explicit NoopCommand(uint16_t clientId): GameCommand(clientId) {}
    void execute(GameWorld&) override {}
};

GameInfo makeInfo(uint8_t maxPlayers) {
    GameInfo info;
    info.id = 1;
    info.gameName = "test";
    info.ownerName = "owner";
    info.maxPlayers = maxPlayers;
    return info;
}

}  // namespace

// ---------------------------------------------------------------- RateLimiter

TEST(RateLimiterTest, AllowsABurstUpToCapacityThenRejects) {
    const auto start = RateLimiter::Clock::now();
    RateLimiter limiter(5.0, 10.0, start);

    for (int i = 0; i < 5; ++i) {
        EXPECT_TRUE(limiter.allow(start)) << "operación " << i;
    }
    EXPECT_FALSE(limiter.allow(start));
}

TEST(RateLimiterTest, RefillsOverTime) {
    const auto start = RateLimiter::Clock::now();
    RateLimiter limiter(2.0, 10.0, start);
    ASSERT_TRUE(limiter.allow(start));
    ASSERT_TRUE(limiter.allow(start));
    ASSERT_FALSE(limiter.allow(start));

    // 100 ms a 10 por segundo = 1 token.
    EXPECT_TRUE(limiter.allow(start + milliseconds(100)));
    EXPECT_FALSE(limiter.allow(start + milliseconds(100)));
}

TEST(RateLimiterTest, NeverAccumulatesMoreThanCapacity) {
    const auto start = RateLimiter::Clock::now();
    RateLimiter limiter(3.0, 100.0, start);

    const auto later = start + seconds(60);
    EXPECT_TRUE(limiter.allow(later));
    EXPECT_TRUE(limiter.allow(later));
    EXPECT_TRUE(limiter.allow(later));
    EXPECT_FALSE(limiter.allow(later));
}

TEST(RateLimiterTest, SustainedRateBelowTheLimitIsNeverRejected) {
    const auto start = RateLimiter::Clock::now();
    RateLimiter limiter(NetworkLimits::COMMAND_BURST, NetworkLimits::COMMANDS_PER_SECOND, start);

    // 60 comandos por segundo (un cliente que mueve a 60 Hz) es la mitad del límite.
    for (int i = 0; i < 600; ++i) {
        EXPECT_TRUE(limiter.allow(start + milliseconds(i * 1000 / 60)));
    }
}

// ----------------------------------------------------------------- Command queue

TEST(GameLoopSecurityTest, CommandQueueIsBounded) {
    const GameConfig config = makeTestConfig();
    GameLoop gameLoop(config, makeInfo(4));  // sin start(): nadie consume la cola

    for (std::size_t i = 0; i < NetworkLimits::MAX_PENDING_COMMANDS; ++i) {
        ASSERT_TRUE(gameLoop.pushCommand(std::make_unique<NoopCommand>(ALICE_ID))) << i;
    }
    EXPECT_FALSE(gameLoop.pushCommand(std::make_unique<NoopCommand>(ALICE_ID)));
}

// ----------------------------------------------------------------------- Lobby

TEST(LobbySecurityTest, MaxPlayersIsClampedToTheServerLimit) {
    const GameConfig config = makeTestConfig();
    Lobby lobby(config);

    const CreateGameResult tooMany = lobby.createGame(ALICE_ID, "alice", "farm", 255);
    ASSERT_EQ(tooMany.code, GameResultCode::OK);
    EXPECT_EQ(lobby.getGameLoop(tooMany.gameId)->getMaxPlayers(), config.game.max_players);

    const CreateGameResult none = lobby.createGame(BOB_ID, "bob", "farm", 0);
    ASSERT_EQ(none.code, GameResultCode::OK);
    EXPECT_EQ(lobby.getGameLoop(none.gameId)->getMaxPlayers(), 1);

    const CreateGameResult fewer = lobby.createGame(IMPOSTOR_ID, "carol", "farm", 2);
    ASSERT_EQ(fewer.code, GameResultCode::OK);
    EXPECT_EQ(lobby.getGameLoop(fewer.gameId)->getMaxPlayers(), 2);
}

TEST(LobbySecurityTest, EachGameGetsAUniqueHardToGuessInviteCode) {
    const GameConfig config = makeTestConfig();
    Lobby lobby(config);

    const CreateGameResult first = lobby.createGame(ALICE_ID, "alice", "a", 4);
    const CreateGameResult second = lobby.createGame(BOB_ID, "bob", "b", 4);
    ASSERT_EQ(first.code, GameResultCode::OK);
    ASSERT_EQ(second.code, GameResultCode::OK);

    EXPECT_EQ(first.inviteCode.size(), 6u);
    EXPECT_NE(first.inviteCode, second.inviteCode);
    // El código no es el ID secuencial de la partida.
    EXPECT_NE(first.inviteCode, std::to_string(first.gameId));
}

TEST(LobbySecurityTest, JoinRequiresAValidInviteCodeAndIgnoresCase) {
    const GameConfig config = makeTestConfig();
    Lobby lobby(config);
    const CreateGameResult created = lobby.createGame(ALICE_ID, "alice", "farm", 4);
    ASSERT_EQ(created.code, GameResultCode::OK);

    EXPECT_EQ(lobby.joinGame("NOPE00", BOB_ID, "bob").code, GameResultCode::INVALID_INVITE_CODE);
    EXPECT_EQ(lobby.joinGame(std::to_string(created.gameId), BOB_ID, "bob").code,
              GameResultCode::INVALID_INVITE_CODE);

    std::string lower = created.inviteCode;
    std::transform(lower.begin(), lower.end(), lower.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    const JoinGameResult joined = lobby.joinGame(lower, BOB_ID, "bob");
    EXPECT_EQ(joined.code, GameResultCode::OK);
    EXPECT_EQ(joined.gameId, created.gameId);
    EXPECT_FALSE(joined.sessionToken.empty());
}

TEST(LobbySecurityTest, SessionTokensAreUniquePerPlayer) {
    const GameConfig config = makeTestConfig();
    Lobby lobby(config);
    const CreateGameResult created = lobby.createGame(ALICE_ID, "alice", "farm", 4);
    const JoinGameResult joined = lobby.joinGame(created.inviteCode, BOB_ID, "bob");

    EXPECT_FALSE(created.sessionToken.empty());
    EXPECT_NE(created.sessionToken, joined.sessionToken);
}

TEST(LobbySecurityTest, ReconnectingByNameRequiresTheSessionToken) {
    const GameConfig config = makeTestConfig();
    Lobby lobby(config);
    const CreateGameResult created = lobby.createGame(ALICE_ID, "alice", "farm", 4);
    ASSERT_EQ(created.code, GameResultCode::OK);

    std::shared_ptr<GameLoop> game = lobby.getGameLoop(created.gameId);
    game->onPlayerDisconnected(ALICE_ID);
    lobby.removePlayer(ALICE_ID);

    // Un impostor que solo conoce el nombre no hereda el estado.
    EXPECT_EQ(lobby.joinGame(created.inviteCode, IMPOSTOR_ID, "alice").code,
              GameResultCode::INVALID_SESSION);
    EXPECT_EQ(lobby.joinGame(created.inviteCode, IMPOSTOR_ID, "alice", "token-falso").code,
              GameResultCode::INVALID_SESSION);
    EXPECT_FALSE(game->isPlayerConnected(IMPOSTOR_ID));

    // El dueño real, con su token, sí.
    const JoinGameResult back =
            lobby.joinGame(created.inviteCode, IMPOSTOR_ID, "alice", created.sessionToken);
    EXPECT_EQ(back.code, GameResultCode::OK);
    EXPECT_EQ(back.sessionToken, created.sessionToken);
    EXPECT_TRUE(game->isPlayerConnected(IMPOSTOR_ID));
}

// ---------------------------------------------------------------------- Movement

namespace {

float playerX(const GameWorld& world, uint16_t id) {
    return world.getPlayer(id)->getMapPosition().position.x;
}

}  // namespace

TEST(MovementLimitTest, ABurstOfMoveCommandsIsCappedByTheMovementBudget) {
    const GameConfig config = makeTestConfig();
    GameWorld world(config, GameMode::SINGLE_PLAYER, makeInfo(4));
    ASSERT_TRUE(world.addPlayer(ALICE_ID, "alice"));

    const float startX = playerX(world, ALICE_ID);
    const float speed = world.getPlayer(ALICE_ID)->getMovementSpeed() *
                        world.getPlayer(ALICE_ID)->getSpeedMultiplier();

    MoveCommand move(ALICE_ID, Direction::RIGHT);
    for (int i = 0; i < 1000; ++i) {
        move.execute(world);
    }

    const float moved = playerX(world, ALICE_ID) - startX;
    EXPECT_GT(moved, 0.0f);
    // Sin ticks de por medio, no puede avanzar más que el tope del presupuesto.
    EXPECT_LE(moved, speed * MovementLimits::BUDGET_CAP_SECONDS + 0.01f);
}

TEST(MovementLimitTest, SustainedMovementNeverExceedsThePlayerSpeed) {
    const GameConfig config = makeTestConfig();
    GameWorld world(config, GameMode::SINGLE_PLAYER, makeInfo(4));
    ASSERT_TRUE(world.addPlayer(ALICE_ID, "alice"));

    const float startX = playerX(world, ALICE_ID);
    const float speed = world.getPlayer(ALICE_ID)->getMovementSpeed() *
                        world.getPlayer(ALICE_ID)->getSpeedMultiplier();

    // Medio segundo simulado: 10 ticks de 50 ms con 10 comandos de movimiento cada uno.
    constexpr float TICK_SECONDS = 0.05f;
    constexpr int TICKS = 10;
    MoveCommand move(ALICE_ID, Direction::RIGHT);
    for (int tick = 0; tick < TICKS; ++tick) {
        world.updateTick(TICK_SECONDS);
        for (int i = 0; i < 10; ++i) {
            move.execute(world);
        }
    }

    const float moved = playerX(world, ALICE_ID) - startX;
    const float maxAllowed =
            speed * (TICK_SECONDS * TICKS + MovementLimits::BUDGET_CAP_SECONDS) + 0.01f;
    EXPECT_GT(moved, 0.0f);
    EXPECT_LE(moved, maxAllowed);
}

TEST(MovementLimitTest, ANormalClientStillMovesAtFullSpeed) {
    const GameConfig config = makeTestConfig();
    GameWorld world(config, GameMode::SINGLE_PLAYER, makeInfo(4));
    ASSERT_TRUE(world.addPlayer(ALICE_ID, "alice"));

    const float startX = playerX(world, ALICE_ID);
    const float speed = world.getPlayer(ALICE_ID)->getMovementSpeed() *
                        world.getPlayer(ALICE_ID)->getSpeedMultiplier();

    // Un comando por paso (20 por segundo), como mandaría un cliente con la tecla apretada.
    constexpr int STEPS = 10;
    MoveCommand move(ALICE_ID, Direction::RIGHT);
    for (int step = 0; step < STEPS; ++step) {
        world.updateTick(MovementLimits::COMMAND_STEP_SECONDS);
        move.execute(world);
    }

    const float moved = playerX(world, ALICE_ID) - startX;
    EXPECT_NEAR(moved, speed * MovementLimits::COMMAND_STEP_SECONDS * STEPS, 0.01f);
}
