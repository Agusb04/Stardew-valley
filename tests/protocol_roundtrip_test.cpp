#include <unistd.h>

#include <cstdint>
#include <stdexcept>
#include <string>
#include <utility>
#include <variant>
#include <vector>

#include "client/network/ClientProtocol.h"
#include "common/GameOperation.h"
#include "common/constants/lobby/GameResultCode.h"
#include "common/constants/lobby/LobbyOperation.h"
#include "common/constants/model/BundleId.h"
#include "common/constants/model/CropSpecies.h"
#include "common/constants/model/Direction.h"
#include "common/constants/model/EntityType.h"
#include "common/constants/model/MapZone.h"
#include "common/constants/model/NotificationType.h"
#include "common/constants/model/PointOfInterest.h"
#include "common/constants/model/Tools.h"
#include "common/messages/ChatDTO.h"
#include "common/messages/GiftDTO.h"
#include "common/networking/socket.h"
#include "common/notifications/Notification.h"
#include "common/protocolo/ServerOperation.h"
#include "common/snapshots/ChestDTO.h"
#include "common/snapshots/EntityDTO.h"
#include "common/snapshots/Snapshot.h"
#include "gtest/gtest.h"
#include "server/commands/GameCommandFactory.h"
#include "server/lobby/commands/LobbyCommandFactory.h"
#include "server/protocol/ServerProtocol.h"

namespace {

// socketpair evita puertos fijos: cada test es independiente y se puede correr con ctest -j.
struct WirePair {
    ServerProtocol server;
    ClientProtocol client;

    static WirePair make() {
        // Puerto distinto por proceso y por test: se puede correr con ctest -j sin colisiones.
        static std::uint16_t next = static_cast<std::uint16_t>(34600 + ::getpid() % 500);
        const std::string port = std::to_string(next++);
        Socket listener(port.c_str());
        Socket clientSocket("127.0.0.1", port.c_str());
        Socket serverSocket = listener.accept();
        return WirePair{ServerProtocol(std::move(serverSocket)),
                        ClientProtocol(std::move(clientSocket))};
    }
};

Snapshot richSnapshot() {
    Snapshot snapshot;
    snapshot.tickId = 777;
    snapshot.dayNumber = 12;
    snapshot.hour = 19;
    snapshot.minute = 37;
    snapshot.isDayEnding = true;
    snapshot.isGameWon = false;
    snapshot.mapId = "mundo_prueba";

    snapshot.communityCenter.bundles.push_back({1, true, 3, 3});
    snapshot.communityCenter.bundles.push_back({2, false, 2, 5, {{401, 5, 2, 1}}});
    snapshot.communityCenter.allCompleted = false;

    PlayerDTO player;
    player.id = 5;
    player.name = "alice";
    player.x = 1234;
    player.y = 567;
    player.direction = 2;
    player.state = 1;
    player.hp = 88;
    player.maxHp = 100;
    player.energy = 45;
    player.maxEnergy = 100;
    player.gold = 99999;
    player.selectedSlot = 3;
    player.inventory.push_back({501, 7, 3, 2});
    player.inventory.push_back({12, 50, 1, 5});
    player.appearance = {1, 2, 3, 4, 5, 6, 7};
    player.zone = static_cast<uint8_t>(MapZone::FARM);
    player.dungeonLevel = 3;
    player.sleeping = 1;
    snapshot.players.push_back(player);

    EntityDTO decoration;
    decoration.id = 9;
    decoration.entityType = static_cast<uint8_t>(EntityType::DECORATION);
    decoration.x = 100;
    decoration.y = 200;
    decoration.subType = static_cast<uint16_t>(515);  // ids de muebles no caben en un uint8_t
    decoration.state = 0;
    decoration.zone = static_cast<uint8_t>(MapZone::FARM);
    snapshot.entities.push_back(decoration);

    EntityDTO chest;
    chest.id = 10;
    chest.entityType = static_cast<uint8_t>(EntityType::CHEST);
    chest.x = 300;
    chest.y = 400;
    chest.subType = static_cast<uint16_t>(501);
    chest.state = 1;
    chest.zone = static_cast<uint8_t>(MapZone::CABIN);
    snapshot.entities.push_back(chest);

    GroundItemDTO ground;
    ground.item = {77, 4, 2, 0};
    ground.x = 321;
    ground.y = 654;
    ground.zone = static_cast<uint8_t>(MapZone::DUNGEON);
    ground.dungeonLevel = 7;
    snapshot.items.push_back(ground);

    ChestDTO held;
    held.chestId = 31;
    held.items.push_back({501, 9, 1, 0});
    held.items.push_back({80, 2, 4, 7});
    snapshot.chests.push_back(held);
    return snapshot;
}

}  // namespace

TEST(ProtocolRoundTripTest, AllServerMessagesKeepTheirFields) {
    WirePair wire = WirePair::make();
    const Snapshot sent = richSnapshot();

    wire.server.sendSnapshot(sent);
    wire.server.sendEndDayOk();
    wire.server.sendDayEnded(4242);
    // Los helpers sendGameCreated/etc. son del handshake y no llevan el prefijo de operación;
    // acá se arma el mensaje LOBBY_RESPONSE completo como lo envía el Sender.
    wire.server.sendByte(static_cast<uint8_t>(ServerOperation::LOBBY_RESPONSE));
    wire.server.sendByte(static_cast<uint8_t>(LobbyOperation::CREATE_GAME));
    wire.server.sendByte(static_cast<uint8_t>(GameResultCode::OK));
    wire.server.sendU16(77);
    wire.server.sendString("ABC123");
    wire.server.sendString("token-secreto");
    wire.server.sendByte(4);
    wire.server.sendU16(9);
    wire.server.sendNotifications(
            {Notification(NotificationType::MILK_READY, {10.5F, 20.25F}, 3, MapZone::FARM, 4)});
    wire.server.sendChat({4, "bob", "hola", true});
    wire.server.sendGiftOffer({77, 4, "bob", 12, 2, 1});
    wire.server.sendGiftResult({77, 4, 5, 12, 2, 1, GiftResultStatus::REJECTED, "no gracias"});

    const auto snapshot = std::get<SnapshotMsg>(wire.client.receiveMessage()).snapshot;
    EXPECT_EQ(snapshot.tickId, sent.tickId);
    EXPECT_EQ(snapshot.dayNumber, sent.dayNumber);
    EXPECT_EQ(snapshot.hour, sent.hour);
    EXPECT_EQ(snapshot.minute, sent.minute);
    EXPECT_TRUE(snapshot.isDayEnding);
    EXPECT_FALSE(snapshot.isGameWon);
    EXPECT_EQ(snapshot.mapId, sent.mapId);
    ASSERT_EQ(snapshot.communityCenter.bundles.size(), 2u);
    EXPECT_EQ(snapshot.communityCenter.bundles[1].required, 5u);
    ASSERT_EQ(snapshot.communityCenter.bundles[1].requirements.size(), 1u);
    const auto& requirement = snapshot.communityCenter.bundles[1].requirements.front();
    EXPECT_EQ(requirement.itemId, 401);
    EXPECT_EQ(requirement.required, 5);
    EXPECT_EQ(requirement.donated, 2);
    EXPECT_EQ(requirement.minimumQuality, 1);
    ASSERT_EQ(snapshot.players.size(), 1u);
    const PlayerDTO& player = snapshot.players[0];
    EXPECT_EQ(player.name, "alice");
    EXPECT_EQ(player.x, 1234);
    EXPECT_EQ(player.y, 567);
    EXPECT_EQ(player.hp, 88);
    EXPECT_EQ(player.gold, 99999u);
    EXPECT_EQ(player.selectedSlot, 3);
    ASSERT_EQ(player.inventory.size(), 2u);
    EXPECT_EQ(player.inventory[0].itemId, 501);
    EXPECT_EQ(player.inventory[1].count, 50);
    EXPECT_EQ(player.appearance.shirtIndex, 4);
    EXPECT_EQ(player.sleeping, 1);
    ASSERT_EQ(snapshot.entities.size(), 2u);
    EXPECT_EQ(snapshot.entities[0].subType, 515);  // regresión: antes se truncaba a uint8_t
    EXPECT_EQ(snapshot.entities[0].zone, static_cast<uint8_t>(MapZone::FARM));
    EXPECT_EQ(snapshot.entities[1].entityType, static_cast<uint8_t>(EntityType::CHEST));
    EXPECT_EQ(snapshot.entities[1].zone, static_cast<uint8_t>(MapZone::CABIN));
    ASSERT_EQ(snapshot.items.size(), 1u);
    EXPECT_EQ(snapshot.items[0].dungeonLevel, 7);
    ASSERT_EQ(snapshot.chests.size(), 1u);
    EXPECT_EQ(snapshot.chests[0].chestId, 31);
    ASSERT_EQ(snapshot.chests[0].items.size(), 2u);
    EXPECT_EQ(snapshot.chests[0].items[1].quality, 4);

    EXPECT_TRUE(std::holds_alternative<EndDayOkMsg>(wire.client.receiveMessage()));
    EXPECT_EQ(std::get<DayEndedMsg>(wire.client.receiveMessage()).dayNumber, 4242);

    const auto created = std::get<LobbyResponseMsg>(wire.client.receiveMessage());
    EXPECT_TRUE(created.ok());
    EXPECT_EQ(created.gameId, 77);
    EXPECT_EQ(created.inviteCode, "ABC123");
    EXPECT_EQ(created.sessionToken, "token-secreto");
    EXPECT_EQ(created.maxPlayers, 4);
    EXPECT_EQ(created.playerId, 9);

    const auto notifications = std::get<NotificationsMsg>(wire.client.receiveMessage());
    ASSERT_EQ(notifications.notifications.size(), 1u);
    const Notification& notification = notifications.notifications[0];
    EXPECT_EQ(notification.type, NotificationType::MILK_READY);
    EXPECT_FLOAT_EQ(notification.position.x, 10.5F);  // regresión: antes llegaba 1050
    EXPECT_FLOAT_EQ(notification.position.y, 20.25F);
    EXPECT_EQ(notification.quantity, 3);
    EXPECT_EQ(notification.zone, MapZone::FARM);
    EXPECT_EQ(notification.dungeonLevel, 4);

    const auto chat = std::get<ChatMsg>(wire.client.receiveMessage()).chat;
    EXPECT_EQ(chat.senderId, 4);
    EXPECT_EQ(chat.senderName, "bob");
    EXPECT_EQ(chat.text, "hola");
    EXPECT_TRUE(chat.isPrivate);

    const auto offer = std::get<GiftOfferMsg>(wire.client.receiveMessage()).offer;
    EXPECT_EQ(offer.giftId, 77u);
    EXPECT_EQ(offer.senderName, "bob");
    EXPECT_EQ(offer.itemId, 12);
    EXPECT_EQ(offer.quantity, 2);
    EXPECT_EQ(offer.quality, 1);

    const auto result = std::get<GiftResultMsg>(wire.client.receiveMessage()).result;
    EXPECT_EQ(result.recipientId, 5);
    EXPECT_EQ(result.status, GiftResultStatus::REJECTED);
    EXPECT_EQ(result.message, "no gracias");
}

TEST(ProtocolRoundTripTest, EveryRegisteredGameOperationParses) {
    WirePair wire = WirePair::make();
    const GameCommandFactory factory;

    wire.client.sendMoveCommand(static_cast<uint8_t>(Direction::DOWN), true);
    wire.client.sendFaceDirection(static_cast<uint8_t>(Direction::RIGHT));
    wire.client.sendRespawn();
    wire.client.sendDropItem(2, 3);
    wire.client.sendPlaceDecoration(3, 10, 20);
    wire.client.sendMoveDecoration(11, static_cast<uint8_t>(EntityType::CHEST), 30, 40);
    wire.client.sendPickupObject(12, static_cast<uint8_t>(EntityType::DECORATION));
    wire.client.sendInteractChest(7, 1, 2, 3, 0);
    wire.client.sendInteractNPC(static_cast<uint8_t>(PointOfInterest::MARKET_MARNIE));
    wire.client.sendUseTool(static_cast<uint8_t>(Tools::PICKAXE));
    wire.client.sendPlantCrop(static_cast<uint8_t>(CropSpecies::STRAWBERRY));
    wire.client.sendHarvestCrop();
    wire.client.sendAttack(static_cast<uint8_t>(Direction::LEFT));
    wire.client.sendCollectAnimalProduct();
    wire.client.sendChatCommand("/consultar_catalogo");
    wire.client.sendChatBroadcast("Hola mundo!");
    wire.client.sendChatPrivate("Pedrito", "Hola Pedro!");
    wire.client.sendGiveGift(33, 2, 1);
    wire.client.sendRespondGift(1223, false);
    wire.client.sendDonateBundleItem(static_cast<uint8_t>(BundleId::CROPS), 4, 20);
    wire.client.sendDonateMoney(1234900);
    wire.client.sendAcceptEndDay();
    wire.client.sendSleep(true);
    wire.client.sendCheat(1, 2, 50);

    // BUY_ANIMAL y SELL_ANIMAL no tienen comando registrado: el comercio de animales va por chat.
    const std::vector<GameOperation> expected = {GameOperation::MOVE,
                                                 GameOperation::FACE_DIRECTION,
                                                 GameOperation::RESPAWN,
                                                 GameOperation::DROP_ITEM,
                                                 GameOperation::PLACE_DECORATION,
                                                 GameOperation::MOVE_DECORATION,
                                                 GameOperation::PICKUP_OBJECT,
                                                 GameOperation::INTERACT_CHEST,
                                                 GameOperation::INTERACT_NPC,
                                                 GameOperation::USE_TOOL,
                                                 GameOperation::PLANT_CROP,
                                                 GameOperation::HARVEST_CROP,
                                                 GameOperation::ATTACK,
                                                 GameOperation::COLLECT_ANIMAL_PRODUCT,
                                                 GameOperation::CHAT_COMMAND,
                                                 GameOperation::CHAT_BROADCAST,
                                                 GameOperation::CHAT_PRIVATE,
                                                 GameOperation::GIVE_GIFT,
                                                 GameOperation::RESPOND_GIFT,
                                                 GameOperation::DONATE_BUNDLE_ITEM,
                                                 GameOperation::DONATE_MONEY,
                                                 GameOperation::ACCEPT_END_DAY,
                                                 GameOperation::SLEEP,
                                                 GameOperation::CHEAT_CODE};

    for (std::size_t i = 0; i < expected.size(); ++i) {
        const auto operation = static_cast<GameOperation>(wire.server.receiveByte());
        ASSERT_EQ(operation, expected[i]) << "desincronizado antes del comando #" << i;
        EXPECT_NE(factory.createCommand(1, operation, wire.server), nullptr)
                << "payload inválido en " << static_cast<int>(operation);
    }
}

TEST(ProtocolRoundTripTest, EveryLobbyOperationParses) {
    WirePair wire = WirePair::make();
    const LobbyCommandFactory factory;

    wire.client.sendListGames();
    wire.client.sendListSavedGames();
    wire.client.sendCreateGame("granja", "alice", 4);
    wire.client.sendJoinGame("ABC234", "bob", "token-bob");
    wire.client.sendConvertToMultiplayer(4);
    wire.client.sendQuitGame();

    const std::vector<LobbyOperation> expected = {LobbyOperation::LIST_GAMES,
                                                  LobbyOperation::LIST_SAVED_GAMES,
                                                  LobbyOperation::CREATE_GAME,
                                                  LobbyOperation::JOIN_GAME,
                                                  LobbyOperation::CONVERT_TO_MULTIPLAYER,
                                                  LobbyOperation::QUIT_GAME};

    for (std::size_t i = 0; i < expected.size(); ++i) {
        const auto operation = static_cast<LobbyOperation>(wire.server.receiveByte());
        ASSERT_EQ(operation, expected[i]) << "desincronizado antes del pedido #" << i;
        EXPECT_NE(factory.createCommand(1, operation, wire.server), nullptr)
                << "payload inválido en " << static_cast<int>(operation);
    }
}
