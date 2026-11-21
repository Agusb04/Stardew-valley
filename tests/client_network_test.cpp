#include <algorithm>
#include <cctype>
#include <chrono>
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
#include "common/constants/model/BundleId.h"
#include "common/constants/model/CheatCode.h"
#include "common/constants/model/CropSpecies.h"
#include "common/constants/model/Direction.h"
#include "common/constants/model/PointOfInterest.h"
#include "common/constants/model/Tools.h"
#include "common/networking/socket.h"
#include "gtest/gtest.h"
#include "server/commands/GameCommandFactory.h"
#include "server/lobby/Lobby.h"
#include "server/lobby/commands/LobbyCommandFactory.h"
#include "server/network/ClientConnection.h"
#include "server/network/NetworkLimits.h"
#include "server/network/SenderMessages/LobbyResponseMessage.h"
#include "server/network/acceptor_thread.h"
#include "server/protocol/ServerProtocol.h"
#include "tests/test_config.h"
namespace {

constexpr const char* PAIR_PORT = "34568";
constexpr const char* LOCALHOST = "127.0.0.1";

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
    player.appearance = CharacterAppearance{7, 8, 9, 10, 11, 12};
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
    pair.client.sendCreateGame("granja", "alice", 4);
    pair.client.sendJoinGame("ABC234", "bob", "token-bob");
    for (int i = 0; i < 3; ++i) {
        const auto operation = static_cast<LobbyOperation>(pair.server.receiveByte());
        EXPECT_NE(factory.createCommand(CLIENT_ID, operation, pair.server), nullptr);
    }
}

TEST(ClientProtocolTest, GameRequestsAreParsedByGameFactory) {
    ProtocolPair pair = ProtocolPair::make();
    const GameCommandFactory factory;
    constexpr uint16_t CLIENT_ID = 1;
    constexpr uint16_t RECIPIENT_CLIENT_ID = 33;
    pair.client.sendMoveCommand(static_cast<uint8_t>(Direction::DOWN));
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

TEST(ClientProtocolTest, DayEndMessagesRoundTrip) {
    ProtocolPair pair = ProtocolPair::make();

    pair.server.sendEndDayOk();
    pair.server.sendDayEnded(4);

    receiveAs<EndDayOkMsg>(pair.client);
    EXPECT_EQ(receiveAs<DayEndedMsg>(pair.client).dayNumber, 4);
}
