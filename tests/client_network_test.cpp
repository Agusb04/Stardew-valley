#include <algorithm>
#include <cctype>
#include <chrono>
#include <filesystem>
#include <functional>
#include <memory>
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
#include "common/constants/model/PointOfInterest.h"
#include "common/constants/model/Tools.h"
#include "common/networking/socket.h"
#include "gtest/gtest.h"
#include "server/commands/GameCommandFactory.h"
#include "server/infrastructure/persistence/SaveStore.h"
#include "server/lobby/Lobby.h"
#include "server/lobby/commands/LobbyCommandFactory.h"
#include "server/model/map/worldMapCatalog.h"
#include "server/network/ClientConnection.h"
#include "server/network/NetworkLimits.h"
#include "server/network/SenderMessages/LobbyResponseMessage.h"
#include "server/network/acceptor_thread.h"
#include "server/protocol/ServerProtocol.h"
#include "tests/test_config.h"
namespace {

constexpr const char* PAIR_PORT = "34568";
constexpr const char* SERVER_PORT = "34569";
constexpr const char* LOCALHOST = "127.0.0.1";
constexpr auto WAIT_TIMEOUT = std::chrono::seconds(5);

// Par de protocolos conectados entre sí: el "servidor" y el "cliente".
struct ProtocolPair {
    ServerProtocol server;
    ClientProtocol client;

    static ProtocolPair make() {
        Socket listener(PAIR_PORT);
        Socket clientSocket(LOCALHOST, PAIR_PORT);
        Socket serverSocket = listener.accept();
        return ProtocolPair{ServerProtocol(std::move(serverSocket)),
                            ClientProtocol(std::move(clientSocket))};
    }
};

template <typename T>
T receiveAs(ClientProtocol& client) {
    ServerMessage message = client.receiveMessage();
    const T* value = std::get_if<T>(&message);
    if (value == nullptr) {
        throw std::runtime_error("Tipo de mensaje inesperado");
    }
    return *value;
}

// Espera (con timeout) a que llegue un mensaje del tipo T que cumpla el predicado.
template <typename T>
std::optional<T> waitFor(NetworkClient& client, const std::function<bool(const T&)>& accept = {}) {
    const auto deadline = std::chrono::steady_clock::now() + WAIT_TIMEOUT;
    while (std::chrono::steady_clock::now() < deadline) {
        auto message = client.tryPopMessage();
        if (!message.has_value()) {
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
            continue;
        }
        if (const T* value = std::get_if<T>(&*message)) {
            if (!accept || accept(*value)) {
                return *value;
            }
        }
    }
    return std::nullopt;
}

}  // namespace

TEST(ClientProtocolTest, LobbyResponsesRoundTrip) {
    ProtocolPair pair = ProtocolPair::make();

    const LobbyCommandResponse created{true,
                                       GameResultCode::OK,
                                       "OK",
                                       uint16_t{7},
                                       std::nullopt,
                                       std::string("ABC234"),
                                       std::string("token-alice"),
                                       uint8_t{3},
                                       uint16_t{5}};
    LobbyResponseMessage(LobbyOperation::CREATE_GAME, created).send(pair.server);

    const LobbyCommandResponse joined{
            true,         GameResultCode::OK,       "OK",         uint16_t{7}, std::nullopt,
            std::nullopt, std::string("token-bob"), std::nullopt, uint16_t{6}};
    LobbyResponseMessage(LobbyOperation::JOIN_GAME, joined).send(pair.server);

    const LobbyCommandResponse full{false,        GameResultCode::GAME_FULL,
                                    "lleno",      std::nullopt,
                                    std::nullopt, std::nullopt,
                                    std::nullopt};
    LobbyResponseMessage(LobbyOperation::JOIN_GAME, full).send(pair.server);

    GameInfo info;
    info.id = 7;
    info.gameName = "granja";
    info.ownerName = "alice";
    info.isMultiplayer = true;
    info.maxPlayers = 4;
    info.currentPlayers = 2;
    info.mapId = "granja-1";
    LobbyResponseMessage(
            LobbyOperation::LIST_GAMES,
            LobbyCommandResponse{true, GameResultCode::OK, "OK", std::nullopt,
                                 std::vector<GameInfo>{info}, std::nullopt, std::nullopt})
            .send(pair.server);

    const auto createdMsg = receiveAs<LobbyResponseMsg>(pair.client);
    EXPECT_EQ(createdMsg.operation, LobbyOperation::CREATE_GAME);
    EXPECT_TRUE(createdMsg.ok());
    EXPECT_EQ(createdMsg.gameId, 7);
    EXPECT_EQ(createdMsg.inviteCode, "ABC234");
    EXPECT_EQ(createdMsg.sessionToken, "token-alice");
    EXPECT_EQ(createdMsg.maxPlayers, 3);
    EXPECT_EQ(createdMsg.playerId, 5);

    // Regresión de H3: un JOIN_GAME exitoso no lleva el código de invitación (solo el de CREATE).
    const auto joinedMsg = receiveAs<LobbyResponseMsg>(pair.client);
    EXPECT_EQ(joinedMsg.operation, LobbyOperation::JOIN_GAME);
    EXPECT_TRUE(joinedMsg.ok());
    EXPECT_EQ(joinedMsg.gameId, 7);
    EXPECT_FALSE(joinedMsg.inviteCode.has_value());
    EXPECT_EQ(joinedMsg.sessionToken, "token-bob");
    EXPECT_EQ(joinedMsg.playerId, 6);

    const auto errorMsg = receiveAs<LobbyResponseMsg>(pair.client);
    EXPECT_EQ(errorMsg.operation, LobbyOperation::JOIN_GAME);
    EXPECT_EQ(errorMsg.code, GameResultCode::GAME_FULL);
    EXPECT_FALSE(errorMsg.playerId.has_value());


    const auto listMsg = receiveAs<LobbyResponseMsg>(pair.client);
    ASSERT_EQ(listMsg.games.size(), 1u);
    EXPECT_EQ(listMsg.games[0].id, 7);
    EXPECT_EQ(listMsg.games[0].gameName, "granja");
    EXPECT_EQ(listMsg.games[0].ownerName, "alice");
    EXPECT_TRUE(listMsg.games[0].isMultiplayer);
    EXPECT_EQ(listMsg.games[0].maxPlayers, 4);
    EXPECT_EQ(listMsg.games[0].currentPlayers, 2);
    EXPECT_EQ(listMsg.games[0].mapId, "granja-1");
    EXPECT_FALSE(listMsg.playerId.has_value());
}

TEST(ClientProtocolTest, SnapshotRoundTrip) {
    ProtocolPair pair = ProtocolPair::make();

    Snapshot snapshot;
    snapshot.tickId = 99;
    snapshot.dayNumber = 3;
    snapshot.hour = 14;
    snapshot.minute = 30;
    snapshot.isDayEnding = true;
    snapshot.mapId = "granja-1";
    snapshot.communityCenter.bundles.push_back(BundleProgressDTO{2, true, 10, 12});
    snapshot.communityCenter.allCompleted = false;

    PlayerDTO player;
    player.id = 5;
    player.name = "alice";
    player.x = 120;
    player.y = 340;
    player.direction = 2;
    player.state = 1;
    player.hp = 80;
    player.maxHp = 100;
    player.energy = 200;
    player.maxEnergy = 270;
    player.gold = 500;
    player.selectedSlot = 3;
    player.inventory.push_back(ItemDTO{9, 4, 2});
    player.appearance = CharacterAppearance{7, 8, 4, 9, 10, 11, 12};
    player.zone = static_cast<uint8_t>(MapZone::DUNGEON);
    player.dungeonLevel = 4;
    snapshot.players.push_back(player);
    EntityDTO entity{11, 3, 50, 60, 1, 2};
    entity.zone = static_cast<uint8_t>(MapZone::DUNGEON);
    entity.dungeonLevel = 4;
    snapshot.entities.push_back(entity);
    snapshot.items.push_back(
            GroundItemDTO{ItemDTO{21, 5, 2}, 70, 80, static_cast<uint8_t>(MapZone::FARM), 0});

    pair.server.sendSnapshot(snapshot);
    const auto received = receiveAs<SnapshotMsg>(pair.client).snapshot;

    EXPECT_EQ(received.tickId, 99u);
    EXPECT_EQ(received.dayNumber, 3);
    EXPECT_EQ(received.hour, 14);
    EXPECT_EQ(received.minute, 30);
    EXPECT_TRUE(received.isDayEnding);
    EXPECT_EQ(received.mapId, "granja-1");
    ASSERT_EQ(received.communityCenter.bundles.size(), 1u);
    EXPECT_EQ(received.communityCenter.bundles[0].required, 12u);
    ASSERT_EQ(received.players.size(), 1u);
    EXPECT_EQ(received.players[0].name, "alice");
    EXPECT_EQ(received.players[0].gold, 500u);
    EXPECT_EQ(received.players[0].selectedSlot, 3);
    EXPECT_EQ(received.players[0].appearance.skinIndex, 7);
    EXPECT_EQ(received.players[0].appearance.hairColorIndex, 4);
    EXPECT_EQ(received.players[0].appearance.accessoryIndex, 12);
    EXPECT_EQ(received.players[0].zone, static_cast<uint8_t>(MapZone::DUNGEON));
    EXPECT_EQ(received.players[0].dungeonLevel, 4);
    ASSERT_EQ(received.players[0].inventory.size(), 1u);
    EXPECT_EQ(received.players[0].inventory[0].itemId, 9);
    ASSERT_EQ(received.entities.size(), 1u);
    EXPECT_EQ(received.entities[0].x, 50);
    EXPECT_EQ(received.entities[0].zone, static_cast<uint8_t>(MapZone::DUNGEON));
    EXPECT_EQ(received.entities[0].dungeonLevel, 4);
    ASSERT_EQ(received.items.size(), 1u);
    EXPECT_EQ(received.items[0].item.itemId, 21);
    EXPECT_EQ(received.items[0].x, 70);
    EXPECT_EQ(received.items[0].zone, static_cast<uint8_t>(MapZone::FARM));
}

TEST(ClientProtocolTest, NotificationsChatAndGiftsRoundTrip) {
    ProtocolPair pair = ProtocolPair::make();

    pair.server.sendNotifications({Notification{NotificationType::MILK_READY,
                                                Position{10.0f, 20.0f}, 3, MapZone::DUNGEON, 4}});
    pair.server.sendChat(ChatDTO{4, "bob", "hola", true});
    pair.server.sendGiftOffer(GiftOfferDTO{77, 4, "bob", 12, 2, 1});
    pair.server.sendGiftResult(
            GiftResultDTO{77, 4, 5, 12, 2, 1, GiftResultStatus::ACCEPTED, "gracias"});

    const auto notifications = receiveAs<NotificationsMsg>(pair.client).notifications;
    ASSERT_EQ(notifications.size(), 1u);
    EXPECT_EQ(notifications[0].type, NotificationType::MILK_READY);
    EXPECT_EQ(notifications[0].position.x, 10.0f);
    EXPECT_EQ(notifications[0].quantity, 3);
    EXPECT_EQ(notifications[0].zone, MapZone::DUNGEON);
    EXPECT_EQ(notifications[0].dungeonLevel, 4);

    const auto chat = receiveAs<ChatMsg>(pair.client).chat;
    EXPECT_EQ(chat.senderName, "bob");
    EXPECT_EQ(chat.text, "hola");
    EXPECT_TRUE(chat.isPrivate);

    const auto offer = receiveAs<GiftOfferMsg>(pair.client).offer;
    EXPECT_EQ(offer.giftId, 77u);
    EXPECT_EQ(offer.senderName, "bob");

    const auto result = receiveAs<GiftResultMsg>(pair.client).result;
    EXPECT_EQ(result.recipientId, 5);
    EXPECT_EQ(result.status, GiftResultStatus::ACCEPTED);
    EXPECT_EQ(result.message, "gracias");
}

TEST(ClientProtocolTest, LobbyRequestsAreParsedByServerFactory) {
    ProtocolPair pair = ProtocolPair::make();
    const LobbyCommandFactory factory;
    constexpr uint16_t CLIENT_ID = 1;

    pair.client.sendListGames();
    pair.client.sendListSavedGames();
    pair.client.sendCreateGame("granja", "alice", 4);
    pair.client.sendJoinGame("ABC234", "bob", "token-bob");
    for (int i = 0; i < 4; ++i) {
        const auto operation = static_cast<LobbyOperation>(pair.server.receiveByte());
        EXPECT_NE(factory.createCommand(CLIENT_ID, operation, pair.server), nullptr);
    }
}

TEST(ClientProtocolTest, GameRequestsAreParsedByGameFactory) {
    ProtocolPair pair = ProtocolPair::make();
    const GameCommandFactory factory;
    constexpr uint16_t CLIENT_ID = 1;
    constexpr uint16_t RECIPIENT_CLIENT_ID = 33;
    pair.client.sendMoveCommand(static_cast<uint8_t>(Direction::DOWN), true);
    pair.client.sendFaceDirection(static_cast<uint8_t>(Direction::RIGHT));
    pair.client.sendPlaceDecoration(3, 10, 20);
    pair.client.sendInteractChest(7, 1, 2, 3, 0);
    pair.client.sendCheat(1, 2, 50);
    pair.client.sendSelectSlot(2);
    pair.client.sendInteractNPC(static_cast<uint8_t>(PointOfInterest::MARKET_MARNIE));
    pair.client.sendUseTool(static_cast<uint8_t>(Tools::PICKAXE));
    pair.client.sendPlantCrop(static_cast<uint8_t>(CropSpecies::STRAWBERRY));
    pair.client.sendHarvestCrop();
    pair.client.sendAttack(static_cast<uint8_t>(Direction::LEFT));
    pair.client.sendCollectAnimalProduct();
    pair.client.sendChatBroadcast("Hola mundo!");
    pair.client.sendChatPrivate("Pedrito123", "Hola Pedro!");
    pair.client.sendGiveGift(RECIPIENT_CLIENT_ID, 2, 1);
    pair.client.sendRespondGift(1223, false);
    pair.client.sendDonateBundleItem(static_cast<uint8_t>(BundleId::CROPS), 4, 20);
    pair.client.sendDonateMoney(1234900);
    pair.client.sendAcceptEndDay();
    pair.client.sendChatCommand("Auto");

    const std::vector<GameOperation> expected = {GameOperation::MOVE,
                                                 GameOperation::FACE_DIRECTION,
                                                 GameOperation::PLACE_DECORATION,
                                                 GameOperation::INTERACT_CHEST,
                                                 GameOperation::CHEAT_CODE,
                                                 GameOperation::SELECT_SLOT,
                                                 GameOperation::INTERACT_NPC,
                                                 GameOperation::USE_TOOL,
                                                 GameOperation::PLANT_CROP,
                                                 GameOperation::HARVEST_CROP,
                                                 GameOperation::ATTACK,
                                                 GameOperation::COLLECT_ANIMAL_PRODUCT,
                                                 GameOperation::CHAT_BROADCAST,
                                                 GameOperation::CHAT_PRIVATE,
                                                 GameOperation::GIVE_GIFT,
                                                 GameOperation::RESPOND_GIFT,
                                                 GameOperation::DONATE_BUNDLE_ITEM,
                                                 GameOperation::DONATE_MONEY,
                                                 GameOperation::ACCEPT_END_DAY,
                                                 GameOperation::CHAT_COMMAND};

    for (std::size_t i = 0; i < expected.size(); ++i) {
        const auto operation = static_cast<GameOperation>(pair.server.receiveByte());
        ASSERT_EQ(operation, expected[i]) << "desincronizado antes del comando #" << i;
        ASSERT_NE(factory.createCommand(CLIENT_ID, operation, pair.server), nullptr)
                << "payload inválido en el comando #" << i;
    }
}
TEST(ClientProtocolTest, LobbyFactoryAcceptsStringsAtTheLimit) {
    ProtocolPair pair = ProtocolPair::make();
    const LobbyCommandFactory factory;

    pair.client.sendCreateGame(std::string(ProtocolLimits::MAX_GAME_NAME_LENGTH, 'g'),
                               std::string(ProtocolLimits::MAX_PLAYER_NAME_LENGTH, 'p'), 4);

    const auto operation = static_cast<LobbyOperation>(pair.server.receiveByte());
    EXPECT_NE(factory.createCommand(1, operation, pair.server), nullptr);
}

TEST(ClientProtocolTest, LobbyFactoryRejectsOversizedStrings) {
    const LobbyCommandFactory factory;
    const std::string tooLongName(ProtocolLimits::MAX_PLAYER_NAME_LENGTH + 1, 'a');
    const std::string tooLongGame(ProtocolLimits::MAX_GAME_NAME_LENGTH + 1, 'g');
    const std::string tooLongCode(ProtocolLimits::MAX_INVITE_CODE_LENGTH + 1, 'C');
    const std::string tooLongToken(ProtocolLimits::MAX_SESSION_TOKEN_LENGTH + 1, 't');

    {
        ProtocolPair pair = ProtocolPair::make();
        pair.client.sendCreateGame("granja", tooLongName, 4);
        const auto operation = static_cast<LobbyOperation>(pair.server.receiveByte());
        EXPECT_THROW(factory.createCommand(1, operation, pair.server), std::length_error);
    }
    {
        ProtocolPair pair = ProtocolPair::make();
        pair.client.sendCreateGame(tooLongGame, "alice", 4);
        const auto operation = static_cast<LobbyOperation>(pair.server.receiveByte());
        EXPECT_THROW(factory.createCommand(1, operation, pair.server), std::length_error);
    }
    {
        ProtocolPair pair = ProtocolPair::make();
        pair.client.sendJoinGame(tooLongCode, "bob", "token");
        const auto operation = static_cast<LobbyOperation>(pair.server.receiveByte());
        EXPECT_THROW(factory.createCommand(1, operation, pair.server), std::length_error);
    }
    {
        ProtocolPair pair = ProtocolPair::make();
        pair.client.sendJoinGame("ABC234", "bob", tooLongToken);
        const auto operation = static_cast<LobbyOperation>(pair.server.receiveByte());
        EXPECT_THROW(factory.createCommand(1, operation, pair.server), std::length_error);
    }
}

TEST(ClientProtocolTest, LobbyFactoryAcceptsValidUtf8AndRejectsInvalidBytes) {
    const LobbyCommandFactory factory;

    {
        ProtocolPair pair = ProtocolPair::make();
        pair.client.sendCreateGame("granja ñandú", "Jos\xc3\xa9 \xe6\x97\xa5", 4);  // UTF-8 válido
        const auto operation = static_cast<LobbyOperation>(pair.server.receiveByte());
        EXPECT_NE(factory.createCommand(1, operation, pair.server), nullptr);
    }
    for (const char* invalid: {"Jos\xe9", "A\xff", "\xc3", "\xc0\xaf", "\xed\xa0\x80"}) {
        ProtocolPair pair = ProtocolPair::make();
        pair.client.sendCreateGame("granja", invalid,
                                   4);  // Latin-1, truncado, sobrelargo, sustituto
        const auto operation = static_cast<LobbyOperation>(pair.server.receiveByte());
        EXPECT_THROW(factory.createCommand(1, operation, pair.server), std::invalid_argument)
                << invalid;
    }
}

TEST(ClientProtocolTest, LobbyFactoryRejectsControlCharacters) {
    const LobbyCommandFactory factory;

    {
        ProtocolPair pair = ProtocolPair::make();
        pair.client.sendCreateGame("granja", "al\nice", 4);
        const auto operation = static_cast<LobbyOperation>(pair.server.receiveByte());
        EXPECT_THROW(factory.createCommand(1, operation, pair.server), std::invalid_argument);
    }
    {
        ProtocolPair pair = ProtocolPair::make();
        pair.client.sendJoinGame("ABC234", std::string("bo\0b", 4), "token");
        const auto operation = static_cast<LobbyOperation>(pair.server.receiveByte());
        EXPECT_THROW(factory.createCommand(1, operation, pair.server), std::invalid_argument);
    }
}

// Servidor real (lobby + aceptador) escuchando en SERVER_PORT durante la vida del objeto.
class TestServer {
private:
    GameConfig config = makeTestConfig();
    Lobby lobby{config, /*autoStartGameLoops=*/true};
    GameCommandFactory commandFactory;
    LobbyCommandFactory lobbyCommandFactory;
    uint16_t nextClientId = 1;
    AcceptorThread acceptor{SERVER_PORT, [this](Socket&& peer) {
                                return std::make_unique<ClientConnection>(
                                        std::move(peer), commandFactory, lobbyCommandFactory, lobby,
                                        nextClientId++);
                            }};

public:
    TestServer() { acceptor.start(); }
    ~TestServer() {
        acceptor.stop();
        acceptor.join();
        lobby.stopAll();
    }

    uint16_t configuredMaxPlayers() const { return config.game.max_players; }
};

LobbyResponseMsg createGameAs(NetworkClient& client, const std::string& playerName,
                              uint8_t maxPlayers = 4) {
    client.createGame("granja", playerName, maxPlayers);
    const auto created = waitFor<LobbyResponseMsg>(client);
    EXPECT_TRUE(created.has_value());
    return created.value_or(LobbyResponseMsg{});
}

TEST(NetworkClientTest, VictorySnapshotReachesClientWithNewerTick) {
    TestServer server;

    NetworkClient alice(LOCALHOST, SERVER_PORT);
    const auto created = createGameAs(alice, "alice", 1);
    ASSERT_TRUE(created.ok());

    const auto before = waitFor<SnapshotMsg>(
            alice, [](const SnapshotMsg& msg) { return !msg.snapshot.players.empty(); });
    ASSERT_TRUE(before.has_value());
    EXPECT_FALSE(before->snapshot.isGameWon);

    alice.cheat(static_cast<uint8_t>(CheatCode::COMPLETE_ALL_BUNDLES), 0, 0);

    const auto won = waitFor<SnapshotMsg>(
            alice, [](const SnapshotMsg& msg) { return msg.snapshot.isGameWon; });
    ASSERT_TRUE(won.has_value());
    // ClientState descarta snapshots con tickId menor o igual al último aplicado.
    EXPECT_GT(won->snapshot.tickId, before->snapshot.tickId);
}

TEST(NetworkClientTest, ConnectsCreatesListsAndJoinsAgainstRealServer) {
    TestServer server;

    NetworkClient alice(LOCALHOST, SERVER_PORT);
    const auto created = createGameAs(alice, "alice");
    EXPECT_EQ(created.operation, LobbyOperation::CREATE_GAME);
    ASSERT_TRUE(created.ok());
    ASSERT_TRUE(created.gameId.has_value());
    ASSERT_TRUE(created.inviteCode.has_value());
    EXPECT_FALSE(created.inviteCode->empty());
    ASSERT_TRUE(created.sessionToken.has_value());
    EXPECT_FALSE(created.sessionToken->empty());
    EXPECT_EQ(created.maxPlayers, 4);
    ASSERT_TRUE(created.playerId.has_value());

    // Después de crear, el servidor empieza a mandar snapshots con el jugador.
    const auto snapshot = waitFor<SnapshotMsg>(
            alice, [](const SnapshotMsg& msg) { return !msg.snapshot.players.empty(); });
    ASSERT_TRUE(snapshot.has_value());
    EXPECT_EQ(snapshot->snapshot.players.size(), 1u);
    EXPECT_EQ(snapshot->snapshot.players[0].id, *created.playerId);
    EXPECT_EQ(snapshot->snapshot.players[0].name, "alice");

    NetworkClient bob(LOCALHOST, SERVER_PORT);
    bob.listGames();
    const auto listed = waitFor<LobbyResponseMsg>(bob);
    ASSERT_TRUE(listed.has_value());
    EXPECT_EQ(listed->operation, LobbyOperation::LIST_GAMES);
    ASSERT_EQ(listed->games.size(), 1u);
    EXPECT_EQ(listed->games[0].id, *created.gameId);

    // Se une con el código de invitación; el código no distingue mayúsculas.
    std::string lowerCode = *created.inviteCode;
    std::transform(lowerCode.begin(), lowerCode.end(), lowerCode.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    bob.joinGame(lowerCode, "bob");
    const auto joined = waitFor<LobbyResponseMsg>(bob);
    ASSERT_TRUE(joined.has_value());
    EXPECT_EQ(joined->operation, LobbyOperation::JOIN_GAME);
    ASSERT_TRUE(joined->ok());
    EXPECT_EQ(joined->gameId, created.gameId);
    EXPECT_TRUE(joined->sessionToken.has_value());
    ASSERT_TRUE(joined->playerId.has_value());

    // Tras el join el stream sigue sincronizado: llegan snapshots con 2 jugadores.
    const auto twoPlayers = waitFor<SnapshotMsg>(
            bob, [](const SnapshotMsg& msg) { return msg.snapshot.players.size() == 2; });
    ASSERT_TRUE(twoPlayers.has_value());
    EXPECT_NE(*created.playerId, *joined->playerId);
    const auto& players = twoPlayers->snapshot.players;
    const auto bobIt = std::find_if(players.begin(), players.end(),
                                    [](const PlayerDTO& p) { return p.name == "bob"; });
    ASSERT_NE(bobIt, players.end());
    EXPECT_EQ(bobIt->id, *joined->playerId);


    const auto aliceIt = std::find_if(players.begin(), players.end(),
                                      [](const PlayerDTO& p) { return p.name == "alice"; });
    ASSERT_NE(aliceIt, players.end());
    EXPECT_EQ(aliceIt->id, *created.playerId);
}

TEST(NetworkClientTest, MoveCommandMovesThePlayerOnTheServer) {
    TestServer server;

    NetworkClient alice(LOCALHOST, SERVER_PORT);
    ASSERT_TRUE(createGameAs(alice, "alice").ok());

    const auto before = waitFor<SnapshotMsg>(
            alice, [](const SnapshotMsg& msg) { return msg.snapshot.players.size() == 1; });
    ASSERT_TRUE(before.has_value());
    const uint16_t startY = before->snapshot.players[0].y;

    // Cada comando avanza 0.25 celdas (5 celdas/s * 0.05 s) y el DTO trunca la posición:
    // hacen falta unos cuantos comandos para que el entero cambie.
    for (int i = 0; i < 4; ++i) {
        alice.move(static_cast<uint8_t>(Direction::DOWN));
    }

    const auto after = waitFor<SnapshotMsg>(alice, [startY](const SnapshotMsg& msg) {
        return !msg.snapshot.players.empty() && msg.snapshot.players[0].y > startY;
    });
    ASSERT_TRUE(after.has_value()) << "el jugador no se movió después de MOVE";
}
TEST(NetworkClientTest, JoiningWithAnUnknownInviteCodeIsRejected) {
    TestServer server;
    NetworkClient alice(LOCALHOST, SERVER_PORT);
    ASSERT_TRUE(createGameAs(alice, "alice").ok());

    NetworkClient carol(LOCALHOST, SERVER_PORT);
    carol.joinGame("ZZZZZZ", "carol");
    const auto rejected = waitFor<LobbyResponseMsg>(carol);
    ASSERT_TRUE(rejected.has_value());
    EXPECT_EQ(rejected->code, GameResultCode::INVALID_INVITE_CODE);

    // Adivinar el ID numérico de la partida ya no sirve para unirse.
    carol.joinGame("1", "carol");
    const auto byId = waitFor<LobbyResponseMsg>(carol);
    ASSERT_TRUE(byId.has_value());
    EXPECT_EQ(byId->code, GameResultCode::INVALID_INVITE_CODE);
}

TEST(NetworkClientTest, ClientCannotExceedTheServerMaxPlayers) {
    TestServer server;
    NetworkClient alice(LOCALHOST, SERVER_PORT);
    const auto created = createGameAs(alice, "alice", /*maxPlayers=*/255);
    ASSERT_TRUE(created.ok());
    // La respuesta le informa al cliente el tamaño efectivo, ya acotado.
    EXPECT_EQ(created.maxPlayers, server.configuredMaxPlayers());

    NetworkClient bob(LOCALHOST, SERVER_PORT);
    bob.listGames();
    const auto listed = waitFor<LobbyResponseMsg>(bob);
    ASSERT_TRUE(listed.has_value());
    ASSERT_EQ(listed->games.size(), 1u);
    EXPECT_EQ(listed->games[0].maxPlayers, server.configuredMaxPlayers());
}

TEST(NetworkClientTest, ReconnectingRequiresTheSessionToken) {
    TestServer server;
    NetworkClient alice(LOCALHOST, SERVER_PORT);
    const auto created = createGameAs(alice, "alice");
    ASSERT_TRUE(created.ok());

    std::string bobToken;
    {
        NetworkClient bob(LOCALHOST, SERVER_PORT);
        bob.joinGame(*created.inviteCode, "bob");
        const auto joined = waitFor<LobbyResponseMsg>(bob);
        ASSERT_TRUE(joined.has_value() && joined->ok());
        ASSERT_TRUE(joined->sessionToken.has_value());
        bobToken = *joined->sessionToken;
    }  // bob se desconecta

    // Un impostor que conoce el nombre pero no el token no puede heredar el estado de bob.
    // Mientras el servidor procesa la desconexión de bob la respuesta es INVALID_OPERATION.
    GameResultCode impostorResult = GameResultCode::INVALID_OPERATION;
    const auto deadline = std::chrono::steady_clock::now() + WAIT_TIMEOUT;
    while (impostorResult == GameResultCode::INVALID_OPERATION &&
           std::chrono::steady_clock::now() < deadline) {
        NetworkClient impostor(LOCALHOST, SERVER_PORT);
        impostor.joinGame(*created.inviteCode, "bob", "adivinando");
        const auto response = waitFor<LobbyResponseMsg>(impostor);
        ASSERT_TRUE(response.has_value());
        impostorResult = response->code;
        if (impostorResult == GameResultCode::INVALID_OPERATION) {
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
    }
    EXPECT_EQ(impostorResult, GameResultCode::INVALID_SESSION);

    NetworkClient bobAgain(LOCALHOST, SERVER_PORT);
    bobAgain.joinGame(*created.inviteCode, "bob", bobToken);
    const auto rejoined = waitFor<LobbyResponseMsg>(bobAgain);
    ASSERT_TRUE(rejoined.has_value());
    EXPECT_EQ(rejoined->code, GameResultCode::OK);
}

TEST(NetworkClientTest, ReportsConnectionLossWhenServerDisappears) {
    Socket listener(SERVER_PORT);
    NetworkClient client(LOCALHOST, SERVER_PORT);
    {
        Socket accepted = listener.accept();
        accepted.shutdown(2);
    }

    const auto closed = waitFor<ConnectionClosedMsg>(client);
    EXPECT_TRUE(closed.has_value());
}

TEST(NetworkClientTest, ConnectionToClosedPortThrows) {
    EXPECT_ANY_THROW(NetworkClient(LOCALHOST, "34571"));
}

// ---------------------------------------------------------------- Notificaciones por zona (L5)

namespace {

std::vector<Notification> drainNotifications(OutgoingQueue& queue) {
    // Pasa los mensajes salientes por el protocolo real y los lee del lado del cliente.
    ProtocolPair pair = ProtocolPair::make();
    std::vector<Notification> received;
    std::unique_ptr<OutGoingMessage> message;
    while (queue.try_pop(message)) {
        message->send(pair.server);
        const auto notifications = receiveAs<NotificationsMsg>(pair.client).notifications;
        received.insert(received.end(), notifications.begin(), notifications.end());
    }
    return received;
}

}  // namespace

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

    bool zoneChanged = false;
    gameLoop.withGameWorld([&](GameWorld& world) {
        // Los jugadores arrancan en la cabaña: se los ubica en la zona que prueba cada caso.
        const bool farmerInFarm = world.changePlayerZone(
                FARMER_ID, MapPosition{Position{3.0f, 10.0f}, MapZone::FARM, 0});
        zoneChanged = world.changePlayerZone(
                              MINER_ID, MapPosition{Position{10.0f, 10.0f}, MapZone::DUNGEON, 3}) &&
                      farmerInFarm;
        world.queueNotification(
                Notification{NotificationType::WATER_NEEDED, Position{1.0f, 1.0f}, 0});
        world.queueNotification(Notification{NotificationType::MILK_READY, Position{2.0f, 2.0f}, 1,
                                             MapZone::DUNGEON, 3});
        world.queueNotification(Notification{NotificationType::EGGS_READY, Position{3.0f, 3.0f}, 1,
                                             MapZone::DUNGEON, 4});
    });
    ASSERT_TRUE(zoneChanged);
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
    TestServer server;

    NetworkClient alice(LOCALHOST, SERVER_PORT);
    const auto created = createGameAs(alice, "alice");
    ASSERT_TRUE(created.ok());

    // No se puede dejar una partida en la que no se está.
    NetworkClient stranger(LOCALHOST, SERVER_PORT);
    stranger.quitGame();
    const auto notInGame = waitFor<LobbyResponseMsg>(stranger);
    ASSERT_TRUE(notInGame.has_value());
    EXPECT_EQ(notInGame->operation, LobbyOperation::QUIT_GAME);
    EXPECT_EQ(notInGame->code, GameResultCode::INVALID_OPERATION);

    alice.convertToMultiplayer(4);
    const auto converted = waitFor<LobbyResponseMsg>(alice);
    ASSERT_TRUE(converted.has_value());
    EXPECT_EQ(converted->operation, LobbyOperation::CONVERT_TO_MULTIPLAYER);
    EXPECT_TRUE(converted->ok());

    stranger.listGames();
    const auto listed = waitFor<LobbyResponseMsg>(stranger);
    ASSERT_TRUE(listed.has_value());
    ASSERT_EQ(listed->games.size(), 1u);
    EXPECT_TRUE(listed->games[0].isMultiplayer);

    // Alice se va de la partida y el stream sigue sincronizado: puede crear otra.
    alice.quitGame();
    const auto quit = waitFor<LobbyResponseMsg>(alice);
    ASSERT_TRUE(quit.has_value());
    EXPECT_EQ(quit->operation, LobbyOperation::QUIT_GAME);
    EXPECT_TRUE(quit->ok());

    alice.createGame("otra", "alice", 4);
    const auto second = waitFor<LobbyResponseMsg>(alice, [](const LobbyResponseMsg& msg) {
        return msg.operation == LobbyOperation::CREATE_GAME;
    });
    ASSERT_TRUE(second.has_value());
    EXPECT_TRUE(second->ok());
}

TEST(ClientProtocolTest, DayEndMessagesRoundTrip) {
    ProtocolPair pair = ProtocolPair::make();

    pair.server.sendEndDayOk();
    pair.server.sendDayEnded(4);

    receiveAs<EndDayOkMsg>(pair.client);
    EXPECT_EQ(receiveAs<DayEndedMsg>(pair.client).dayNumber, 4);
}

TEST(GameCommandFactoryTest, ParsesSelectSlotOperation) {
    ProtocolPair pair = ProtocolPair::make();
    GameCommandFactory factory;
    constexpr uint16_t CLIENT_ID = 1;

    pair.client.sendByte(static_cast<uint8_t>(GameOperation::SELECT_SLOT));
    pair.client.sendByte(5);

    const auto command = factory.createCommand(CLIENT_ID, GameOperation::SELECT_SLOT, pair.server);
    ASSERT_NE(command, nullptr);
    EXPECT_EQ(command->getClientId(), CLIENT_ID);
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
    AcceptorThread acceptor(SERVER_PORT, [&](Socket&& peer) {
        return std::make_unique<ClientConnection>(std::move(peer), commandFactory,
                                                  lobbyCommandFactory, lobby, nextId++);
    });
    acceptor.start();

    NetworkClient alice(LOCALHOST, SERVER_PORT);
    const auto created = createGameAs(alice, "alice", 1);
    ASSERT_TRUE(created.ok());
    ASSERT_TRUE(created.inviteCode.has_value());
    ASSERT_TRUE(created.sessionToken.has_value());
    const std::string code = *created.inviteCode;
    const std::string token = *created.sessionToken;

    alice.convertToMultiplayer(4);
    const auto converted = waitFor<LobbyResponseMsg>(alice);
    ASSERT_TRUE(converted.has_value());
    EXPECT_TRUE(converted->ok());

    alice.quitGame();
    const auto quit = waitFor<LobbyResponseMsg>(alice);
    ASSERT_TRUE(quit.has_value());
    EXPECT_TRUE(quit->ok());

    NetworkClient returning(LOCALHOST, SERVER_PORT);
    returning.joinGame(code, "alice", token);
    const auto rejoined = waitFor<LobbyResponseMsg>(returning);
    ASSERT_TRUE(rejoined.has_value()) << "no llegó respuesta de JOIN_GAME al reingresar";
    EXPECT_EQ(rejoined->operation, LobbyOperation::JOIN_GAME);
    EXPECT_EQ(rejoined->code, GameResultCode::OK) << "reingreso rechazado";

    acceptor.stop();
    acceptor.join();
    lobby.stopAll();
    std::filesystem::remove_all(saveDir);
}

TEST(ClientProtocolTest, SavedGamesCarryCompletedFlagAndElapsedTime) {
    ProtocolPair pair = ProtocolPair::make();

    SavedGameInfo game;
    game.inviteCode = "ABC123";
    game.gameName = "granja";
    game.playerName = "ana";
    game.appearance = CharacterAppearance{1, 2, 3, 4, 5, 6, 7};
    game.isMultiplayer = false;
    game.maxPlayers = 1;
    game.day = 9;
    game.completed = true;
    game.elapsedSeconds = 12345;

    const LobbyCommandResponse response{true,         GameResultCode::OK,
                                        "OK",         std::nullopt,
                                        std::nullopt, std::nullopt,
                                        std::nullopt, std::nullopt,
                                        std::nullopt, std::vector<SavedGameInfo>{game}};
    LobbyResponseMessage(LobbyOperation::LIST_SAVED_GAMES, response).send(pair.server);

    const auto msg = receiveAs<LobbyResponseMsg>(pair.client);
    ASSERT_EQ(msg.savedGames.size(), 1u);
    EXPECT_TRUE(msg.savedGames[0].completed);
    EXPECT_EQ(msg.savedGames[0].elapsedSeconds, 12345u);
}
