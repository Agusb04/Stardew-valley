#include <memory>
#include <set>
#include <string>

#include "gtest/gtest.h"
#include "server/gameLoop.h"
#include "server/gameMode.h"
#include "server/gameState.h"
#include "server/lobby/Lobby.h"
#include "tests/test_config.h"

namespace {

constexpr uint16_t ALICE_ID = 1;
constexpr uint16_t BOB_ID = 2;
constexpr uint16_t ALICE_RECONNECTED_ID = 3;

}  // namespace

TEST(LobbyStateTest, CreateGameStartsActiveAndSinglePlayer) {
    const GameConfig config = makeTestConfig();
    Lobby lobby(config);

    const CreateGameResult created = lobby.createGame(ALICE_ID, "alice", "farm", 4);
    ASSERT_EQ(created.code, GameResultCode::OK);

    std::shared_ptr<GameLoop> game = lobby.getGameLoop(created.gameId);
    ASSERT_NE(game, nullptr);
    EXPECT_EQ(game->getState(), GameState::ACTIVE);
    EXPECT_EQ(game->getMode(), GameMode::SINGLE_PLAYER);
    EXPECT_TRUE(game->isPlayerConnected(ALICE_ID));
}

TEST(LobbyStateTest, SecondConnectedPlayerSwitchesToMultiplayer) {
    const GameConfig config = makeTestConfig();
    Lobby lobby(config);

    const CreateGameResult created = lobby.createGame(ALICE_ID, "alice", "farm", 4);
    ASSERT_EQ(created.code, GameResultCode::OK);

    ASSERT_EQ(lobby.joinGame(created.inviteCode, BOB_ID, "bob").code, GameResultCode::OK);

    std::shared_ptr<GameLoop> game = lobby.getGameLoop(created.gameId);
    ASSERT_NE(game, nullptr);
    EXPECT_EQ(game->getMode(), GameMode::MULTIPLAYER);
    EXPECT_EQ(game->getConnectedPlayerCount(), 2u);
}

TEST(LobbyStateTest, DisconnectedPlayerDoesNotBlockDayAdvance) {
    const GameConfig config = makeTestConfig();
    Lobby lobby(config);

    const CreateGameResult created = lobby.createGame(ALICE_ID, "alice", "farm", 4);
    ASSERT_EQ(created.code, GameResultCode::OK);
    ASSERT_EQ(lobby.joinGame(created.inviteCode, BOB_ID, "bob").code, GameResultCode::OK);

    std::shared_ptr<GameLoop> game = lobby.getGameLoop(created.gameId);
    ASSERT_NE(game, nullptr);
    ASSERT_TRUE(
            game->withPlayer(ALICE_ID, [](Player& player) { player.setReadyForNextDay(true); }));

    const uint32_t dayBeforeDisconnect = game->getCurrentDay();
    game->onPlayerDisconnected(BOB_ID);
    lobby.removePlayer(BOB_ID);
    EXPECT_EQ(game->getState(), GameState::ACTIVE);

    game->updateTick(0.0f);
    game->updateTick(0.0f);
    EXPECT_EQ(game->getCurrentDay(), dayBeforeDisconnect + 1);
}

TEST(LobbyStateTest, PlayerCannotCreateTwoGames) {
    const GameConfig config = makeTestConfig();
    Lobby lobby(config);

    ASSERT_EQ(lobby.createGame(ALICE_ID, "alice", "first", 4).code, GameResultCode::OK);
    EXPECT_EQ(lobby.createGame(ALICE_ID, "alice", "second", 4).code,
              GameResultCode::GAME_CREATION_FAILED);
}

TEST(LobbyStateTest, PlayerCannotJoinTwoGames) {
    const GameConfig config = makeTestConfig();
    Lobby lobby(config);

    const CreateGameResult aliceGame = lobby.createGame(ALICE_ID, "alice", "first", 4);
    ASSERT_EQ(aliceGame.code, GameResultCode::OK);
    const CreateGameResult bobGame = lobby.createGame(BOB_ID, "bob", "second", 4);
    ASSERT_EQ(bobGame.code, GameResultCode::OK);

    EXPECT_EQ(lobby.joinGame(bobGame.inviteCode, ALICE_ID, "alice").code,
              GameResultCode::INVALID_OPERATION);
}

TEST(LobbyStateTest, MakeSnapshotsIncludesOnlyConnectedPlayers) {
    const GameConfig config = makeTestConfig();
    Lobby lobby(config);

    const CreateGameResult created = lobby.createGame(ALICE_ID, "alice", "farm", 4);
    ASSERT_EQ(created.code, GameResultCode::OK);
    ASSERT_EQ(lobby.joinGame(created.inviteCode, BOB_ID, "bob").code, GameResultCode::OK);

    std::shared_ptr<GameLoop> game = lobby.getGameLoop(created.gameId);
    ASSERT_NE(game, nullptr);
    game->onPlayerDisconnected(BOB_ID);
    lobby.removePlayer(BOB_ID);

    const auto snapshots = game->makeSnapshots();
    ASSERT_EQ(snapshots.size(), 1u);
    EXPECT_EQ(snapshots.front().first, ALICE_ID);
    ASSERT_EQ(snapshots.front().second.players.size(), 1u);
    EXPECT_EQ(snapshots.front().second.players.front().id, ALICE_ID);
    EXPECT_FALSE(snapshots.front().second.players.front().inventory.empty());
}

TEST(LobbyStateTest, ReconnectingWithSameClientIdResumesGame) {
    const GameConfig config = makeTestConfig();
    Lobby lobby(config);

    const CreateGameResult created = lobby.createGame(ALICE_ID, "alice", "farm", 4);
    ASSERT_EQ(created.code, GameResultCode::OK);

    std::shared_ptr<GameLoop> game = lobby.getGameLoop(created.gameId);
    ASSERT_NE(game, nullptr);
    game->onPlayerDisconnected(ALICE_ID);
    lobby.removePlayer(ALICE_ID);
    ASSERT_EQ(game->getState(), GameState::PAUSED);

    ASSERT_EQ(lobby.joinGame(created.inviteCode, ALICE_ID, "alice", created.sessionToken).code,
              GameResultCode::OK);
    EXPECT_EQ(game->getState(), GameState::ACTIVE);
    EXPECT_TRUE(game->isPlayerConnected(ALICE_ID));
    EXPECT_TRUE(game->getPlayerCopy(ALICE_ID).has_value());
}

TEST(LobbyStateTest, LastDisconnectPausesAndReconnectingSamePlayerResumes) {
    const GameConfig config = makeTestConfig();
    Lobby lobby(config);

    const CreateGameResult created = lobby.createGame(ALICE_ID, "alice", "farm", 4);
    ASSERT_EQ(created.code, GameResultCode::OK);

    std::shared_ptr<GameLoop> game = lobby.getGameLoop(created.gameId);
    ASSERT_NE(game, nullptr);
    MapPosition position;
    float health = 0.0f;
    float energy = 0.0f;
    ASSERT_TRUE(game->withPlayer(ALICE_ID, [&](Player& player) {
        player.takeDamage(30.0f);
        player.consumeEnergy(20.0f);
        position = player.getMapPosition();
        health = player.getHealth();
        energy = player.getEnergy();
    }));

    ASSERT_EQ(lobby.joinGame(created.inviteCode, BOB_ID, "bob").code, GameResultCode::OK);
    game->onPlayerDisconnected(BOB_ID);
    lobby.removePlayer(BOB_ID);
    EXPECT_EQ(game->getState(), GameState::ACTIVE);

    game->onPlayerDisconnected(ALICE_ID);
    lobby.removePlayer(ALICE_ID);
    EXPECT_EQ(game->getState(), GameState::PAUSED);
    EXPECT_FALSE(game->hasConnectedPlayers());
    EXPECT_TRUE(game->getPlayerCopy(ALICE_ID).has_value());
    ASSERT_TRUE(game->getLastSnapshot().has_value());

    const uint32_t pausedDay = game->getCurrentDay();
    game->updateTick(1000000.0f);
    EXPECT_EQ(game->getCurrentDay(), pausedDay);

    ASSERT_EQ(
            lobby.joinGame(created.inviteCode, ALICE_RECONNECTED_ID, "alice", created.sessionToken)
                    .code,
            GameResultCode::OK);
    EXPECT_EQ(game->getState(), GameState::ACTIVE);
    EXPECT_FALSE(game->getPlayerCopy(ALICE_ID).has_value());

    const std::optional<Player> reconnected = game->getPlayerCopy(ALICE_RECONNECTED_ID);
    ASSERT_TRUE(reconnected.has_value());
    EXPECT_FLOAT_EQ(reconnected->getHealth(), health);
    EXPECT_FLOAT_EQ(reconnected->getEnergy(), energy);
    EXPECT_EQ(reconnected->getMapPosition(), position);
}

TEST(LobbyStateTest, LastPlayerLeavingStopsTheGameLoop) {
    const GameConfig config = makeTestConfig();
    Lobby lobby(config, /*autoStartGameLoops=*/true);

    const CreateGameResult created = lobby.createGame(ALICE_ID, "alice", "farm", 4);
    ASSERT_EQ(created.code, GameResultCode::OK);

    std::shared_ptr<GameLoop> game = lobby.getGameLoop(created.gameId);
    ASSERT_NE(game, nullptr);
    ASSERT_TRUE(game->is_alive());

    EXPECT_EQ(lobby.quitGame(ALICE_ID), GameResultCode::OK);
    EXPECT_FALSE(game->is_alive());
    EXPECT_EQ(game->getState(), GameState::PAUSED);
    EXPECT_TRUE(game->getPlayerCopy(ALICE_ID).has_value());
}

TEST(LobbyStateTest, ReconnectingRestartsTheGameLoop) {
    const GameConfig config = makeTestConfig();
    Lobby lobby(config, /*autoStartGameLoops=*/true);

    const CreateGameResult created = lobby.createGame(ALICE_ID, "alice", "farm", 4);
    ASSERT_EQ(created.code, GameResultCode::OK);
    std::shared_ptr<GameLoop> game = lobby.getGameLoop(created.gameId);
    ASSERT_NE(game, nullptr);
    ASSERT_EQ(lobby.quitGame(ALICE_ID), GameResultCode::OK);
    ASSERT_FALSE(game->is_alive());

    const JoinGameResult rejoined =
            lobby.joinGame(created.inviteCode, ALICE_RECONNECTED_ID, "alice", created.sessionToken);
    ASSERT_EQ(rejoined.code, GameResultCode::OK);
    EXPECT_TRUE(game->is_alive());
    EXPECT_EQ(game->getState(), GameState::ACTIVE);
    EXPECT_TRUE(game->isPlayerConnected(ALICE_RECONNECTED_ID));
}

TEST(LobbyStateTest, GameWithConnectedPlayersKeepsTheLoopAlive) {
    const GameConfig config = makeTestConfig();
    Lobby lobby(config, /*autoStartGameLoops=*/true);

    const CreateGameResult created = lobby.createGame(ALICE_ID, "alice", "farm", 4);
    ASSERT_EQ(created.code, GameResultCode::OK);
    ASSERT_EQ(lobby.joinGame(created.inviteCode, BOB_ID, "bob").code, GameResultCode::OK);

    std::shared_ptr<GameLoop> game = lobby.getGameLoop(created.gameId);
    ASSERT_NE(game, nullptr);
    ASSERT_TRUE(game->is_alive());

    EXPECT_EQ(lobby.quitGame(ALICE_ID), GameResultCode::OK);
    EXPECT_TRUE(game->is_alive());
    EXPECT_EQ(game->getState(), GameState::ACTIVE);
    EXPECT_TRUE(game->isPlayerConnected(BOB_ID));

    EXPECT_EQ(lobby.quitGame(BOB_ID), GameResultCode::OK);
    EXPECT_FALSE(game->is_alive());
    EXPECT_EQ(game->getState(), GameState::PAUSED);
}

TEST(LobbyStateTest, PausedGameRejectsUnknownPlayer) {
    const GameConfig config = makeTestConfig();
    Lobby lobby(config);

    const CreateGameResult created = lobby.createGame(ALICE_ID, "alice", "farm", 4);
    ASSERT_EQ(created.code, GameResultCode::OK);
    std::shared_ptr<GameLoop> game = lobby.getGameLoop(created.gameId);
    ASSERT_NE(game, nullptr);
    game->onPlayerDisconnected(ALICE_ID);
    lobby.removePlayer(ALICE_ID);
    ASSERT_EQ(game->getState(), GameState::PAUSED);

    EXPECT_EQ(lobby.joinGame(created.inviteCode, BOB_ID, "bob").code,
              GameResultCode::INVALID_OPERATION);
    EXPECT_EQ(game->getState(), GameState::PAUSED);
}

TEST(LobbyStateTest, FinishedGameRejectsReconnection) {
    const GameConfig config = makeTestConfig();
    Lobby lobby(config);

    const CreateGameResult created = lobby.createGame(ALICE_ID, "alice", "farm", 4);
    ASSERT_EQ(created.code, GameResultCode::OK);

    std::shared_ptr<GameLoop> game = lobby.getGameLoop(created.gameId);
    ASSERT_NE(game, nullptr);
    game->finish();
    game->onPlayerDisconnected(ALICE_ID);
    lobby.removePlayer(ALICE_ID);

    EXPECT_EQ(
            lobby.joinGame(created.inviteCode, ALICE_RECONNECTED_ID, "alice", created.sessionToken)
                    .code,
            GameResultCode::INVALID_OPERATION);
    EXPECT_EQ(game->getState(), GameState::FINISHED);
}

TEST(LobbyStateTest, CreateAndJoinPropagateAppearanceAndMapId) {
    const GameConfig config = makeTestConfig();
    Lobby lobby(config);

    const CharacterAppearance aliceAppearance{1, 2, 3, 4, 5, 6};
    const CreateGameResult created =
            lobby.createGame(ALICE_ID, "alice", "farm", 4, aliceAppearance, "mapa-granja");
    ASSERT_EQ(created.code, GameResultCode::OK);

    std::shared_ptr<GameLoop> game = lobby.getGameLoop(created.gameId);
    ASSERT_NE(game, nullptr);
    const std::optional<Player> alice = game->getPlayerCopy(ALICE_ID);
    ASSERT_TRUE(alice.has_value());
    EXPECT_EQ(alice->getAppearance().shirtIndex, 3);
    EXPECT_EQ(game->toGameInfo().mapId, "mapa-granja");
    game->withConstGameWorld(
            [&](const GameWorld& world) { EXPECT_EQ(world.makeSnapshot().mapId, "mapa-granja"); });

    const CharacterAppearance bobAppearance{7, 8, 9, 10, 11, 12};
    ASSERT_EQ(lobby.joinGame(created.inviteCode, BOB_ID, "bob", {}, bobAppearance).code,
              GameResultCode::OK);
    const std::optional<Player> bob = game->getPlayerCopy(BOB_ID);
    ASSERT_TRUE(bob.has_value());
    EXPECT_EQ(bob->getAppearance().skinIndex, 7);
    EXPECT_EQ(bob->getAppearance().accessoryIndex, 12);
}

// ------------------------------------------------------------------------- H7: límites

TEST(LobbyLimitsTest, CreateGameFailsWhenTheGameLimitIsReached) {
    const GameConfig config = makeTestConfig();
    LobbyLimits limits;
    limits.maxGames = 2;
    Lobby lobby(config, false, limits);

    EXPECT_EQ(lobby.createGame(1, "alice", "a", 4).code, GameResultCode::OK);
    EXPECT_EQ(lobby.createGame(2, "bob", "b", 4).code, GameResultCode::OK);
    EXPECT_EQ(lobby.createGame(3, "carol", "c", 4).code, GameResultCode::GAME_CREATION_FAILED);
    EXPECT_EQ(lobby.getListGames().size(), 2u);
}

TEST(LobbyLimitsTest, GameIdsAreUniqueAndNeverZero) {
    const GameConfig config = makeTestConfig();
    Lobby lobby(config);

    std::set<uint16_t> ids;
    for (uint16_t player = 1; player <= 20; ++player) {
        const CreateGameResult created =
                lobby.createGame(player, "p" + std::to_string(player), "g", 2);
        ASSERT_EQ(created.code, GameResultCode::OK);
        EXPECT_NE(created.gameId, 0);
        EXPECT_TRUE(ids.insert(created.gameId).second);
    }
}

TEST(LobbyLimitsTest, AbandonedGameIsKeptCountsTowardTheLimitAndAllowsReconnecting) {
    const GameConfig config = makeTestConfig();
    LobbyLimits limits;
    limits.maxGames = 1;
    Lobby lobby(config, false, limits);

    const CreateGameResult first = lobby.createGame(ALICE_ID, "alice", "farm", 4);
    ASSERT_EQ(first.code, GameResultCode::OK);
    ASSERT_EQ(lobby.quitGame(ALICE_ID), GameResultCode::OK);

    // Sin jugadores conectados la partida no se borra: ocupa lugar y se puede retomar.
    EXPECT_NE(lobby.getGameLoop(first.gameId), nullptr);
    EXPECT_EQ(lobby.createGame(BOB_ID, "bob", "farm2", 4).code,
              GameResultCode::GAME_CREATION_FAILED);
    EXPECT_EQ(lobby.joinGame(first.inviteCode, ALICE_RECONNECTED_ID, "alice", first.sessionToken)
                      .code,
              GameResultCode::OK);
}
