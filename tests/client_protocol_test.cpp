// Tests de serialización: ClientProtocol <-> ServerProtocol y parseo de comandos.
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
#include "tests/support/TestData.h"
#include "tests/support/WirePair.h"
#include "tests/test_config.h"

namespace {

constexpr const char* LOCALHOST = "127.0.0.1";
constexpr uint16_t CLIENT_ID = 1;
constexpr uint16_t RECIPIENT_CLIENT_ID = 33;

// Secuencia usada por el test del factory: incluye SELECT_SLOT y omite algunos comandos.
void sendFactoryRequests(ClientProtocol& client) {
    client.sendMoveCommand(static_cast<uint8_t>(Direction::DOWN), true);
    client.sendFaceDirection(static_cast<uint8_t>(Direction::RIGHT));
    client.sendPlaceDecoration(3, 10, 20);
    client.sendInteractChest(7, 1, 2, 3, 0);
    client.sendCheat(1, 2, 50);
    client.sendSelectSlot(2);
    client.sendInteractNPC(static_cast<uint8_t>(PointOfInterest::MARKET_MARNIE));
    client.sendUseTool(static_cast<uint8_t>(Tools::PICKAXE));
    client.sendPlantCrop(static_cast<uint8_t>(CropSpecies::STRAWBERRY));
    client.sendHarvestCrop();
    client.sendAttack(static_cast<uint8_t>(Direction::LEFT));
    client.sendCollectAnimalProduct();
    client.sendChatBroadcast("Hola mundo!");
    client.sendChatPrivate("Pedrito123", "Hola Pedro!");
    client.sendGiveGift(RECIPIENT_CLIENT_ID, 2, 1);
    client.sendRespondGift(1223, false);
    client.sendDonateBundleItem(static_cast<uint8_t>(BundleId::CROPS), 4, 20);
    client.sendDonateMoney(1234900);
    client.sendAcceptEndDay();
    client.sendChatCommand("Auto");
}

std::vector<GameOperation> expectedFactoryOperations() {
    return {GameOperation::MOVE,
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
}

}  // namespace


TEST(ClientProtocolTest, CreateGameResponseRoundTrip) {
    auto pair = test_support::WirePair::make();
    LobbyResponseMessage(LobbyOperation::CREATE_GAME, test_support::createdResponse())
            .send(pair.server);

    const auto msg = test_support::receiveAs<LobbyResponseMsg>(pair.client);
    EXPECT_EQ(msg.operation, LobbyOperation::CREATE_GAME);
    EXPECT_TRUE(msg.ok());
    EXPECT_EQ(msg.gameId, 7);
    EXPECT_EQ(msg.inviteCode, "ABC234");
    EXPECT_EQ(msg.sessionToken, "token-alice");
    EXPECT_EQ(msg.maxPlayers, 3);
    EXPECT_EQ(msg.playerId, 5);
}

TEST(ClientProtocolTest, JoinGameResponseHasNoInviteCode) {
    auto pair = test_support::WirePair::make();
    LobbyResponseMessage(LobbyOperation::JOIN_GAME, test_support::joinedResponse())
            .send(pair.server);

    const auto msg = test_support::receiveAs<LobbyResponseMsg>(pair.client);
    EXPECT_EQ(msg.operation, LobbyOperation::JOIN_GAME);
    EXPECT_TRUE(msg.ok());
    EXPECT_EQ(msg.gameId, 7);
    // Regresión de H3: el código de invitación sólo viaja en CREATE_GAME.
    EXPECT_FALSE(msg.inviteCode.has_value());
    EXPECT_EQ(msg.sessionToken, "token-bob");
    EXPECT_EQ(msg.playerId, 6);
}

TEST(ClientProtocolTest, ErrorAndGameListResponsesRoundTrip) {
    auto pair = test_support::WirePair::make();
    const LobbyCommandResponse full{false,        GameResultCode::GAME_FULL,
                                    "lleno",      std::nullopt,
                                    std::nullopt, std::nullopt,
                                    std::nullopt};
    LobbyResponseMessage(LobbyOperation::JOIN_GAME, full).send(pair.server);
    LobbyResponseMessage(LobbyOperation::LIST_GAMES,
                         LobbyCommandResponse{true, GameResultCode::OK, "OK", std::nullopt,
                                              std::vector<GameInfo>{test_support::sampleGame()},
                                              std::nullopt, std::nullopt})
            .send(pair.server);

    const auto error = test_support::receiveAs<LobbyResponseMsg>(pair.client);
    EXPECT_EQ(error.operation, LobbyOperation::JOIN_GAME);
    EXPECT_EQ(error.code, GameResultCode::GAME_FULL);
    EXPECT_FALSE(error.playerId.has_value());

    const auto listed = test_support::receiveAs<LobbyResponseMsg>(pair.client);
    ASSERT_EQ(listed.games.size(), 1u);
    const GameInfo& game = listed.games[0];
    EXPECT_EQ(game.id, 7);
    EXPECT_EQ(game.gameName, "granja");
    EXPECT_EQ(game.ownerName, "alice");
    EXPECT_TRUE(game.isMultiplayer);
    EXPECT_EQ(game.maxPlayers, 4);
    EXPECT_EQ(game.currentPlayers, 2);
    EXPECT_EQ(game.mapId, "granja-1");
    EXPECT_FALSE(listed.playerId.has_value());
}

TEST(ClientProtocolTest, SnapshotHeaderAndPlayersRoundTrip) {
    auto pair = test_support::WirePair::make();
    const Snapshot sent = test_support::simpleSnapshot();
    pair.server.sendSnapshot(sent);

    const Snapshot received = test_support::receiveAs<SnapshotMsg>(pair.client).snapshot;
    EXPECT_EQ(received.tickId, 99u);
    EXPECT_EQ(received.dayNumber, 3);
    EXPECT_EQ(received.hour, 14);
    EXPECT_EQ(received.minute, 30);
    EXPECT_TRUE(received.isDayEnding);
    EXPECT_EQ(received.mapId, "granja-1");
    ASSERT_EQ(received.communityCenter.bundles.size(), 1u);
    EXPECT_EQ(received.communityCenter.bundles[0].required, 12u);

    ASSERT_EQ(received.players.size(), 1u);
    const PlayerDTO& player = received.players[0];
    EXPECT_EQ(player.name, "alice");
    EXPECT_EQ(player.gold, 500u);
    EXPECT_EQ(player.selectedSlot, 3);
    EXPECT_EQ(player.appearance.skinIndex, 7);
    EXPECT_EQ(player.appearance.hairColorIndex, 4);
    EXPECT_EQ(player.appearance.accessoryIndex, 12);
    EXPECT_EQ(player.zone, static_cast<uint8_t>(MapZone::DUNGEON));
    EXPECT_EQ(player.dungeonLevel, 4);
    ASSERT_EQ(player.inventory.size(), 1u);
    EXPECT_EQ(player.inventory[0].itemId, 9);
}

TEST(ClientProtocolTest, SnapshotEntitiesAndItemsRoundTrip) {
    auto pair = test_support::WirePair::make();
    pair.server.sendSnapshot(test_support::simpleSnapshot());

    const Snapshot received = test_support::receiveAs<SnapshotMsg>(pair.client).snapshot;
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
    auto pair = test_support::WirePair::make();

    pair.server.sendNotifications({Notification{NotificationType::MILK_READY,
                                                Position{10.0f, 20.0f}, 3, MapZone::DUNGEON, 4}});
    pair.server.sendChat(ChatDTO{4, "bob", "hola", true});
    pair.server.sendGiftOffer(GiftOfferDTO{77, 4, "bob", 12, 2, 1});
    pair.server.sendGiftResult(
            GiftResultDTO{77, 4, 5, 12, 2, 1, GiftResultStatus::ACCEPTED, "gracias"});

    const auto notifications = test_support::receiveAs<NotificationsMsg>(pair.client).notifications;
    ASSERT_EQ(notifications.size(), 1u);
    EXPECT_EQ(notifications[0].type, NotificationType::MILK_READY);
    EXPECT_EQ(notifications[0].position.x, 10.0f);
    EXPECT_EQ(notifications[0].quantity, 3);
    EXPECT_EQ(notifications[0].zone, MapZone::DUNGEON);
    EXPECT_EQ(notifications[0].dungeonLevel, 4);

    const auto chat = test_support::receiveAs<ChatMsg>(pair.client).chat;
    EXPECT_EQ(chat.senderName, "bob");
    EXPECT_EQ(chat.text, "hola");
    EXPECT_TRUE(chat.isPrivate);

    const auto offer = test_support::receiveAs<GiftOfferMsg>(pair.client).offer;
    EXPECT_EQ(offer.giftId, 77u);
    EXPECT_EQ(offer.senderName, "bob");

    const auto result = test_support::receiveAs<GiftResultMsg>(pair.client).result;
    EXPECT_EQ(result.recipientId, 5);
    EXPECT_EQ(result.status, GiftResultStatus::ACCEPTED);
    EXPECT_EQ(result.message, "gracias");
}


TEST(ClientProtocolTest, LobbyRequestsAreParsedByServerFactory) {
    auto pair = test_support::WirePair::make();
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
    auto pair = test_support::WirePair::make();
    const GameCommandFactory factory;
    sendFactoryRequests(pair.client);

    const auto expected = expectedFactoryOperations();
    for (std::size_t i = 0; i < expected.size(); ++i) {
        const auto operation = static_cast<GameOperation>(pair.server.receiveByte());
        ASSERT_EQ(operation, expected[i]) << "desincronizado antes del comando #" << i;
        ASSERT_NE(factory.createCommand(CLIENT_ID, operation, pair.server), nullptr)
                << "payload inválido en el comando #" << i;
    }
}

TEST(ClientProtocolTest, LobbyFactoryAcceptsStringsAtTheLimit) {
    auto pair = test_support::WirePair::make();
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
        auto pair = test_support::WirePair::make();
        pair.client.sendCreateGame("granja", tooLongName, 4);
        const auto operation = static_cast<LobbyOperation>(pair.server.receiveByte());
        EXPECT_THROW(factory.createCommand(1, operation, pair.server), std::length_error);
    }
    {
        auto pair = test_support::WirePair::make();
        pair.client.sendCreateGame(tooLongGame, "alice", 4);
        const auto operation = static_cast<LobbyOperation>(pair.server.receiveByte());
        EXPECT_THROW(factory.createCommand(1, operation, pair.server), std::length_error);
    }
    {
        auto pair = test_support::WirePair::make();
        pair.client.sendJoinGame(tooLongCode, "bob", "token");
        const auto operation = static_cast<LobbyOperation>(pair.server.receiveByte());
        EXPECT_THROW(factory.createCommand(1, operation, pair.server), std::length_error);
    }
    {
        auto pair = test_support::WirePair::make();
        pair.client.sendJoinGame("ABC234", "bob", tooLongToken);
        const auto operation = static_cast<LobbyOperation>(pair.server.receiveByte());
        EXPECT_THROW(factory.createCommand(1, operation, pair.server), std::length_error);
    }
}


TEST(ClientProtocolTest, LobbyFactoryAcceptsValidUtf8AndRejectsInvalidBytes) {
    const LobbyCommandFactory factory;

    {
        auto pair = test_support::WirePair::make();
        pair.client.sendCreateGame("granja ñandú", "Jos\xc3\xa9 \xe6\x97\xa5", 4);  // UTF-8 válido
        const auto operation = static_cast<LobbyOperation>(pair.server.receiveByte());
        EXPECT_NE(factory.createCommand(1, operation, pair.server), nullptr);
    }
    for (const char* invalid: {"Jos\xe9", "A\xff", "\xc3", "\xc0\xaf", "\xed\xa0\x80"}) {
        auto pair = test_support::WirePair::make();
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
        auto pair = test_support::WirePair::make();
        pair.client.sendCreateGame("granja", "al\nice", 4);
        const auto operation = static_cast<LobbyOperation>(pair.server.receiveByte());
        EXPECT_THROW(factory.createCommand(1, operation, pair.server), std::invalid_argument);
    }
    {
        auto pair = test_support::WirePair::make();
        pair.client.sendJoinGame("ABC234", std::string("bo\0b", 4), "token");
        const auto operation = static_cast<LobbyOperation>(pair.server.receiveByte());
        EXPECT_THROW(factory.createCommand(1, operation, pair.server), std::invalid_argument);
    }
}

TEST(ClientProtocolTest, DayEndMessagesRoundTrip) {
    auto pair = test_support::WirePair::make();

    pair.server.sendEndDayOk();
    pair.server.sendDayEnded(4);

    test_support::receiveAs<EndDayOkMsg>(pair.client);
    EXPECT_EQ(test_support::receiveAs<DayEndedMsg>(pair.client).dayNumber, 4);
}


TEST(GameCommandFactoryTest, ParsesSelectSlotOperation) {
    auto pair = test_support::WirePair::make();
    GameCommandFactory factory;
    constexpr uint16_t CLIENT_ID = 1;

    pair.client.sendByte(static_cast<uint8_t>(GameOperation::SELECT_SLOT));
    pair.client.sendByte(5);

    const auto command = factory.createCommand(CLIENT_ID, GameOperation::SELECT_SLOT, pair.server);
    ASSERT_NE(command, nullptr);
    EXPECT_EQ(command->getClientId(), CLIENT_ID);
}

// Decisión explícita: los antiguos códigos de compra/venta de animales (0x35/0x36) ya no están en
// GameOperation. El comercio se hace por chat con el NPC, así que el factory debe rechazarlos.
TEST(GameCommandFactoryTest, AnimalTradeOpcodesAreDeliberatelyUnregistered) {
    auto pair = test_support::WirePair::make();
    const GameCommandFactory factory;

    for (const uint8_t opcode: {0x35, 0x36}) {
        const auto operation = static_cast<GameOperation>(opcode);
        EXPECT_EQ(factory.createCommand(1, operation, pair.server), nullptr)
                << "el opcode " << static_cast<int>(opcode) << " no debería tener comando";
    }
}


TEST(ClientProtocolTest, SavedGamesCarryCompletedFlagAndElapsedTime) {
    auto pair = test_support::WirePair::make();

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

    const auto msg = test_support::receiveAs<LobbyResponseMsg>(pair.client);
    ASSERT_EQ(msg.savedGames.size(), 1u);
    EXPECT_TRUE(msg.savedGames[0].completed);
    EXPECT_EQ(msg.savedGames[0].elapsedSeconds, 12345u);
}
