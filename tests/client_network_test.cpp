// Tests de integración contra un servidor real en hilos.
#include <algorithm>
#include <cctype>
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <thread>
#include <utility>
#include <variant>
#include <vector>

#include "client/network/ClientProtocol.h"
#include "client/network/NetworkClient.h"
#include "common/GameOperation.h"
#include "common/constants/lobby/ProtocolLimits.h"
#include "common/constants/model/BundleId.h"
#include "common/constants/model/ChatMode.h"
#include "common/constants/model/CheatCode.h"
#include "common/constants/model/CropSpecies.h"
#include "common/constants/model/Direction.h"
#include "common/constants/model/ItemType.h"
#include "common/constants/model/PointOfInterest.h"
#include "common/constants/model/QualityLevel.h"
#include "common/constants/model/Tools.h"
#include "common/networking/socket.h"
#include "gtest/gtest.h"
#include "server/commands/GameCommandFactory.h"
#include "server/gameState.h"
#include "server/infrastructure/persistence/SaveCodec.h"
#include "server/infrastructure/persistence/SaveStore.h"
#include "server/lobby/Lobby.h"
#include "server/lobby/commands/LobbyCommandFactory.h"
#include "server/model/entities/item.h"
#include "server/model/entities/player.h"
#include "server/model/gameWorld.h"
#include "server/model/map/worldMapCatalog.h"
#include "server/network/ClientConnection.h"
#include "server/network/NetworkLimits.h"
#include "server/network/SenderMessages/LobbyResponseMessage.h"
#include "server/network/acceptor_thread.h"
#include "server/protocol/ServerProtocol.h"
#include "tests/support/TestServer.h"
#include "tests/support/WirePair.h"
#include "tests/test_config.h"
namespace {

constexpr const char* LOCALHOST = "127.0.0.1";

std::vector<Notification> drainNotifications(OutgoingQueue& queue) {
    auto pair = test_support::WirePair::make();
    std::vector<Notification> received;
    std::unique_ptr<OutGoingMessage> message;
    while (queue.try_pop(message)) {
        message->send(pair.server);
        const auto notifications =
                test_support::receiveAs<NotificationsMsg>(pair.client).notifications;
        received.insert(received.end(), notifications.begin(), notifications.end());
    }
    return received;
}

LobbyResponseMsg createGameAs(NetworkClient& client, const std::string& playerName,
                              uint8_t maxPlayers = 4) {
    client.createGame("granja", playerName, maxPlayers);
    const auto created = test_support::waitFor<LobbyResponseMsg>(client);
    return created.value_or(LobbyResponseMsg{});
}

}  // namespace


TEST(NetworkClientTest, VictorySnapshotReachesClientWithNewerTick) {
    test_support::TestServer server;

    NetworkClient alice(LOCALHOST, server.listeningPort());
    const auto created = createGameAs(alice, "alice", 1);
    ASSERT_TRUE(created.ok());

    const auto before = test_support::waitFor<SnapshotMsg>(
            alice, [](const SnapshotMsg& msg) { return !msg.snapshot.players.empty(); });
    ASSERT_TRUE(before.has_value());
    EXPECT_FALSE(before->snapshot.isGameWon);

    alice.cheat(static_cast<uint8_t>(CheatCode::COMPLETE_ALL_BUNDLES), 0, 0);

    const auto won = test_support::waitFor<SnapshotMsg>(
            alice, [](const SnapshotMsg& msg) { return msg.snapshot.isGameWon; });
    ASSERT_TRUE(won.has_value());
    // ClientState descarta snapshots con tickId menor o igual al último aplicado.
    EXPECT_GT(won->snapshot.tickId, before->snapshot.tickId);
}


TEST(NetworkClientTest, CreatedGameResponseIsComplete) {
    test_support::TestServer server;
    NetworkClient alice(LOCALHOST, server.listeningPort());
    const LobbyResponseMsg created = createGameAs(alice, "alice");

    EXPECT_EQ(created.operation, LobbyOperation::CREATE_GAME);
    ASSERT_TRUE(created.ok());
    ASSERT_TRUE(created.gameId.has_value());
    ASSERT_TRUE(created.inviteCode.has_value());
    EXPECT_FALSE(created.inviteCode->empty());
    ASSERT_TRUE(created.sessionToken.has_value());
    EXPECT_FALSE(created.sessionToken->empty());
    EXPECT_EQ(created.maxPlayers, 4);
    EXPECT_TRUE(created.playerId.has_value());
}

TEST(NetworkClientTest, CreatedGameAppearsInTheList) {
    test_support::TestServer server;
    NetworkClient alice(LOCALHOST, server.listeningPort());
    const auto created = createGameAs(alice, "alice");
    ASSERT_TRUE(created.ok());

    NetworkClient bob(LOCALHOST, server.listeningPort());
    bob.listGames();
    const auto listed = test_support::waitFor<LobbyResponseMsg>(bob);
    ASSERT_TRUE(listed.has_value());
    ASSERT_EQ(listed->games.size(), 1u);
    EXPECT_EQ(listed->games[0].id, created.gameId);
    EXPECT_EQ(listed->games[0].gameName, "granja");
}

TEST(NetworkClientTest, JoiningWithInviteCodeStreamsBothPlayers) {
    test_support::TestServer server;
    NetworkClient alice(LOCALHOST, server.listeningPort());
    const auto created = createGameAs(alice, "alice");
    ASSERT_TRUE(created.ok());

    NetworkClient bob(LOCALHOST, server.listeningPort());
    std::string lowerCode = *created.inviteCode;
    std::transform(lowerCode.begin(), lowerCode.end(), lowerCode.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    bob.joinGame(lowerCode, "bob");
    const auto joined = test_support::waitFor<LobbyResponseMsg>(bob);
    ASSERT_TRUE(joined.has_value() && joined->ok());
    EXPECT_EQ(joined->gameId, created.gameId);
    EXPECT_TRUE(joined->sessionToken.has_value());
    ASSERT_TRUE(joined->playerId.has_value());
    EXPECT_NE(created.playerId, joined->playerId);

    const auto twoPlayers = test_support::waitFor<SnapshotMsg>(
            bob, [](const SnapshotMsg& msg) { return msg.snapshot.players.size() == 2; });
    ASSERT_TRUE(twoPlayers.has_value());
    for (const auto& [name, id]:
         {std::pair{"alice", *created.playerId}, std::pair{"bob", *joined->playerId}}) {
        const auto& players = twoPlayers->snapshot.players;
        const auto it = std::find_if(players.begin(), players.end(),
                                     [&](const PlayerDTO& p) { return p.name == name; });
        ASSERT_NE(it, players.end()) << "falta el jugador " << name;
        EXPECT_EQ(it->id, id);
    }
}

TEST(NetworkClientTest, MoveCommandMovesThePlayerOnTheServer) {
    test_support::TestServer server;

    NetworkClient alice(LOCALHOST, server.listeningPort());
    ASSERT_TRUE(createGameAs(alice, "alice").ok());

    const auto before = test_support::waitFor<SnapshotMsg>(
            alice, [](const SnapshotMsg& msg) { return msg.snapshot.players.size() == 1; });
    ASSERT_TRUE(before.has_value());
    const uint16_t startY = before->snapshot.players[0].y;

    // Cada comando avanza 0.25 celdas (5 celdas/s * 0.05 s) y el DTO trunca la posición:
    // hacen falta unos cuantos comandos para que el entero cambie.
    for (int i = 0; i < 4; ++i) {
        alice.move(static_cast<uint8_t>(Direction::DOWN));
    }

    const auto after = test_support::waitFor<SnapshotMsg>(alice, [startY](const SnapshotMsg& msg) {
        return !msg.snapshot.players.empty() && msg.snapshot.players[0].y > startY;
    });
    ASSERT_TRUE(after.has_value()) << "el jugador no se movió después de MOVE";
}

TEST(NetworkClientTest, JoiningWithAnUnknownInviteCodeIsRejected) {
    test_support::TestServer server;
    NetworkClient alice(LOCALHOST, server.listeningPort());
    ASSERT_TRUE(createGameAs(alice, "alice").ok());

    NetworkClient carol(LOCALHOST, server.listeningPort());
    carol.joinGame("ZZZZZZ", "carol");
    const auto rejected = test_support::waitFor<LobbyResponseMsg>(carol);
    ASSERT_TRUE(rejected.has_value());
    EXPECT_EQ(rejected->code, GameResultCode::INVALID_INVITE_CODE);

    // Adivinar el ID numérico de la partida ya no sirve para unirse.
    carol.joinGame("1", "carol");
    const auto byId = test_support::waitFor<LobbyResponseMsg>(carol);
    ASSERT_TRUE(byId.has_value());
    EXPECT_EQ(byId->code, GameResultCode::INVALID_INVITE_CODE);
}


TEST(NetworkClientTest, ClientCannotExceedTheServerMaxPlayers) {
    test_support::TestServer server;
    NetworkClient alice(LOCALHOST, server.listeningPort());
    const auto created = createGameAs(alice, "alice", /*maxPlayers=*/255);
    ASSERT_TRUE(created.ok());
    // La respuesta le informa al cliente el tamaño efectivo, ya acotado.
    EXPECT_EQ(created.maxPlayers, server.configuredMaxPlayers());

    NetworkClient bob(LOCALHOST, server.listeningPort());
    bob.listGames();
    const auto listed = test_support::waitFor<LobbyResponseMsg>(bob);
    ASSERT_TRUE(listed.has_value());
    ASSERT_EQ(listed->games.size(), 1u);
    EXPECT_EQ(listed->games[0].maxPlayers, server.configuredMaxPlayers());
}


TEST(NetworkClientTest, ReconnectingRequiresTheSessionToken) {
    test_support::TestServer server;
    NetworkClient alice(LOCALHOST, server.listeningPort());
    const auto created = createGameAs(alice, "alice");
    ASSERT_TRUE(created.ok());

    std::string bobToken;
    {
        NetworkClient bob(LOCALHOST, server.listeningPort());
        bob.joinGame(*created.inviteCode, "bob");
        const auto joined = test_support::waitFor<LobbyResponseMsg>(bob);
        ASSERT_TRUE(joined.has_value() && joined->ok());
        ASSERT_TRUE(joined->sessionToken.has_value());
        bobToken = *joined->sessionToken;
    }  // bob se desconecta

    // Un impostor que conoce el nombre pero no el token no puede heredar el estado de bob.
    // Mientras el servidor procesa la desconexión de bob la respuesta es INVALID_OPERATION.
    GameResultCode impostorResult = GameResultCode::INVALID_OPERATION;
    const auto deadline = std::chrono::steady_clock::now() + test_support::WAIT_TIMEOUT;
    while (impostorResult == GameResultCode::INVALID_OPERATION &&
           std::chrono::steady_clock::now() < deadline) {
        NetworkClient impostor(LOCALHOST, server.listeningPort());
        impostor.joinGame(*created.inviteCode, "bob", "adivinando");
        const auto response = test_support::waitFor<LobbyResponseMsg>(impostor);
        ASSERT_TRUE(response.has_value());
        impostorResult = response->code;
        if (impostorResult == GameResultCode::INVALID_OPERATION) {
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
    }
    EXPECT_EQ(impostorResult, GameResultCode::INVALID_SESSION);

    NetworkClient bobAgain(LOCALHOST, server.listeningPort());
    bobAgain.joinGame(*created.inviteCode, "bob", bobToken);
    const auto rejoined = test_support::waitFor<LobbyResponseMsg>(bobAgain);
    ASSERT_TRUE(rejoined.has_value());
    EXPECT_EQ(rejoined->code, GameResultCode::OK);
}


TEST(NetworkClientTest, ReportsConnectionLossWhenServerDisappears) {
    const std::string port = test_support::nextServerPort();
    Socket listener(port.c_str());
    NetworkClient client(LOCALHOST, port);
    {
        Socket accepted = listener.accept();
        accepted.shutdown(2);
    }

    const auto closed = test_support::waitFor<ConnectionClosedMsg>(client);
    EXPECT_TRUE(closed.has_value());
}


TEST(NetworkClientTest, ConnectionToClosedPortThrows) {
    EXPECT_ANY_THROW(NetworkClient(LOCALHOST, "34571"));
}


bool placePlayersAndQueueNotifications(GameLoop& gameLoop) {
    bool zoneChanged = false;
    gameLoop.withGameWorld([&](GameWorld& world) {
        // Los jugadores arrancan en la cabaña: se los ubica en la zona que prueba cada caso.
        const bool farmerInFarm =
                world.changePlayerZone(1, MapPosition{Position{3.0f, 10.0f}, MapZone::FARM, 0});
        zoneChanged = world.changePlayerZone(
                              2, MapPosition{Position{10.0f, 10.0f}, MapZone::DUNGEON, 3}) &&
                      farmerInFarm;
        world.queueNotification(
                Notification{NotificationType::WATER_NEEDED, Position{1.0f, 1.0f}, 0});
        world.queueNotification(Notification{NotificationType::MILK_READY, Position{2.0f, 2.0f}, 1,
                                             MapZone::DUNGEON, 3});
        world.queueNotification(Notification{NotificationType::EGGS_READY, Position{3.0f, 3.0f}, 1,
                                             MapZone::DUNGEON, 4});
    });
    return zoneChanged;
}

TEST(NotificationZoneTest, PlayersOnlyReceiveNotificationsFromTheirZoneAndLevel) {
    constexpr uint16_t FARMER_ID = 1;
    constexpr uint16_t MINER_ID = 2;

    const GameConfig config = makeTestConfig();
    WorldMapCatalog catalog(config.maps, config.game.max_players);
    const std::shared_ptr<const WorldMap> world = catalog.get("");
    GameInfo info;
    info.id = 1;
    info.gameName = "zonas";
    info.ownerName = "farmer";
    info.maxPlayers = 4;
    GameLoop gameLoop(config, info, world);

    auto farmerQueue = std::make_shared<OutgoingQueue>();
    auto minerQueue = std::make_shared<OutgoingQueue>();
    ASSERT_TRUE(gameLoop.addPlayer(FARMER_ID, "farmer", farmerQueue));
    ASSERT_EQ(gameLoop.joinPlayer(MINER_ID, "miner", {}, minerQueue), GameResultCode::OK);

    ASSERT_TRUE(placePlayersAndQueueNotifications(gameLoop));
    gameLoop.sendNotifications();

    const auto farmerGot = drainNotifications(*farmerQueue);
    ASSERT_EQ(farmerGot.size(), 1u);
    EXPECT_EQ(farmerGot[0].type, NotificationType::WATER_NEEDED);
    EXPECT_EQ(farmerGot[0].zone, MapZone::FARM);

    // El que está en la mazmorra nivel 3 no ve la granja ni el nivel 4.
    const auto minerGot = drainNotifications(*minerQueue);
    ASSERT_EQ(minerGot.size(), 1u);
    EXPECT_EQ(minerGot[0].type, NotificationType::MILK_READY);
    EXPECT_EQ(minerGot[0].zone, MapZone::DUNGEON);
    EXPECT_EQ(minerGot[0].dungeonLevel, 3);
}


TEST(NetworkClientTest, QuitAndConvertWorkOverTheWire) {
    test_support::TestServer server;

    NetworkClient alice(LOCALHOST, server.listeningPort());
    const auto created = createGameAs(alice, "alice");
    ASSERT_TRUE(created.ok());

    // No se puede dejar una partida en la que no se está.
    NetworkClient stranger(LOCALHOST, server.listeningPort());
    stranger.quitGame();
    const auto notInGame = test_support::waitFor<LobbyResponseMsg>(stranger);
    ASSERT_TRUE(notInGame.has_value());
    EXPECT_EQ(notInGame->operation, LobbyOperation::QUIT_GAME);
    EXPECT_EQ(notInGame->code, GameResultCode::INVALID_OPERATION);

    alice.convertToMultiplayer(4);
    const auto converted = test_support::waitFor<LobbyResponseMsg>(alice);
    ASSERT_TRUE(converted.has_value());
    EXPECT_EQ(converted->operation, LobbyOperation::CONVERT_TO_MULTIPLAYER);
    EXPECT_TRUE(converted->ok());

    stranger.listGames();
    const auto listed = test_support::waitFor<LobbyResponseMsg>(stranger);
    ASSERT_TRUE(listed.has_value());
    ASSERT_EQ(listed->games.size(), 1u);
    EXPECT_TRUE(listed->games[0].isMultiplayer);

    // Alice se va de la partida y el stream sigue sincronizado: puede crear otra.
    alice.quitGame();
    const auto quit = test_support::waitFor<LobbyResponseMsg>(alice);
    ASSERT_TRUE(quit.has_value());
    EXPECT_EQ(quit->operation, LobbyOperation::QUIT_GAME);
    EXPECT_TRUE(quit->ok());

    alice.createGame("otra", "alice", 4);
    const auto second =
            test_support::waitFor<LobbyResponseMsg>(alice, [](const LobbyResponseMsg& msg) {
                return msg.operation == LobbyOperation::CREATE_GAME;
            });
    ASSERT_TRUE(second.has_value());
    EXPECT_TRUE(second->ok());
}


TEST(NetworkClientTest, ConvertedSinglePlayerCanBeJoinedAgainAfterQuit) {
    const std::string saveDir = "/tmp/opencode/taller_rejoin_saves";
    std::filesystem::remove_all(saveDir);
    GameConfig config = makeTestConfig();
    config.persistence.save_dir = saveDir;
    SaveStore store(saveDir);
    Lobby lobby{config, true, LobbyLimits{}, &store};
    GameCommandFactory commandFactory;
    LobbyCommandFactory lobbyCommandFactory;
    uint16_t nextId = 1;
    const std::string port = test_support::nextServerPort();
    AcceptorThread acceptor(port, [&](Socket&& peer) {
        return std::make_unique<ClientConnection>(std::move(peer), commandFactory,
                                                  lobbyCommandFactory, lobby, nextId++);
    });
    acceptor.start();

    NetworkClient alice(LOCALHOST, port);
    const auto created = createGameAs(alice, "alice", 1);
    ASSERT_TRUE(created.ok());
    ASSERT_TRUE(created.inviteCode.has_value());
    ASSERT_TRUE(created.sessionToken.has_value());
    const std::string code = *created.inviteCode;
    const std::string token = *created.sessionToken;

    alice.convertToMultiplayer(4);
    const auto converted = test_support::waitFor<LobbyResponseMsg>(alice);
    ASSERT_TRUE(converted.has_value());
    EXPECT_TRUE(converted->ok());

    alice.quitGame();
    const auto quit = test_support::waitFor<LobbyResponseMsg>(alice);
    ASSERT_TRUE(quit.has_value());
    EXPECT_TRUE(quit->ok());

    NetworkClient returning(LOCALHOST, port);
    returning.joinGame(code, "alice", token);
    const auto rejoined = test_support::waitFor<LobbyResponseMsg>(returning);
    ASSERT_TRUE(rejoined.has_value()) << "no llegó respuesta de JOIN_GAME al reingresar";
    EXPECT_EQ(rejoined->operation, LobbyOperation::JOIN_GAME);
    EXPECT_EQ(rejoined->code, GameResultCode::OK) << "reingreso rechazado";

    acceptor.stop();
    acceptor.join();
    lobby.stopAll();
    std::filesystem::remove_all(saveDir);
}

TEST(GameWorldSaveTest, ChestContentsSurviveCaptureAndRestore) {
    const GameConfig config = makeTestConfig();
    WorldMapCatalog catalog(config.maps, config.game.max_players);
    const std::shared_ptr<const WorldMap> worldMap = catalog.get("");
    GameInfo info;
    info.id = 1;
    info.gameName = "cofre";
    info.ownerName = "alice";
    info.maxPlayers = 4;

    GameWorld world(config, GameMode::SINGLE_PLAYER, info, worldMap);
    ASSERT_TRUE(world.addPlayer(1, "alice"));

    ItemStack stack{};
    stack.item = Item{42, "prueba", ItemType::CROP, false, QualityLevel::BASE};
    stack.quantity = 3;
    ASSERT_TRUE(world.withPlayer(1, [&](Player& player) { return player.addItem(stack); }));
    uint8_t itemSlot = 255;
    world.withPlayer(1, [&](const Player& player) {
        for (uint8_t i = 0; i < 9; ++i) {
            const auto s = player.getInventorySlot(i);
            if (s.has_value() && s->item.id == 42) {
                itemSlot = i;
                break;
            }
        }
    });
    ASSERT_NE(itemSlot, 255);

    const uint16_t chestId = world.addChest(Position{3.0f, 3.0f});
    ASSERT_TRUE(world.interactWithChest(1, chestId, itemSlot, 0, 3, true));
    ASSERT_FALSE(world.getChests().empty());
    const auto before = world.getChests()[0].getSlot(0);
    ASSERT_TRUE(before.has_value());
    EXPECT_EQ(before->quantity, 3);

    const SaveData save = world.captureState();
    const toml::table table = SaveCodec::encode(save);
    const SaveData decoded = SaveCodec::decode(table);

    GameWorld restored(config, GameMode::SINGLE_PLAYER, info, worldMap);
    restored.restoreState(decoded);

    ASSERT_EQ(restored.getChests().size(), 1);
    const auto after = restored.getChests()[0].getSlot(0);
    ASSERT_TRUE(after.has_value());
    EXPECT_EQ(after->item.id, 42);
    EXPECT_EQ(after->quantity, 3);
}

TEST(GameWorldTest, SinglePlayerUnconsciousnessEndsTheDayAutomatically) {
    const GameConfig config = makeTestConfig();
    WorldMapCatalog catalog(config.maps, config.game.max_players);
    const std::shared_ptr<const WorldMap> worldMap = catalog.get("");
    GameInfo info;
    info.id = 1;
    info.gameName = "desmayo";
    info.ownerName = "solo";
    info.maxPlayers = 1;

    GameWorld world(config, GameMode::SINGLE_PLAYER, info, worldMap);
    ASSERT_TRUE(world.addPlayer(1, "solo"));

    world.withPlayer(1, [](Player& player) { player.consumeEnergy(100000.0f); });
    ASSERT_TRUE(world.getPlayer(1)->getIsUnconscious());

    world.updateTick(0.01f);
    EXPECT_EQ(world.getState(), GameState::DAY_ENDING);

    world.updateTick(0.01f);
    EXPECT_EQ(world.getCurrentDay(), 2);
}
