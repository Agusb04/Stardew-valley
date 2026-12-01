#include <cstdint>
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
#include "common/protocolo/ServerOperation.h"
#include "gtest/gtest.h"
#include "server/commands/GameCommandFactory.h"
#include "server/lobby/commands/LobbyCommandFactory.h"
#include "server/protocol/ServerProtocol.h"
#include "tests/support/ProtocolRequests.h"
#include "tests/support/TestData.h"
#include "tests/support/WirePair.h"

namespace {

// Los helpers sendGameCreated/etc. no llevan el prefijo: acá se arma el mensaje completo.
void sendCreatedLobbyResponse(test_support::WirePair& wire) {
    wire.server.sendByte(static_cast<uint8_t>(ServerOperation::LOBBY_RESPONSE));
    wire.server.sendByte(static_cast<uint8_t>(LobbyOperation::CREATE_GAME));
    wire.server.sendByte(static_cast<uint8_t>(GameResultCode::OK));
    wire.server.sendU16(77);
    wire.server.sendString("ABC123");
    wire.server.sendString("token-secreto");
    wire.server.sendByte(4);
    wire.server.sendU16(9);
}

}  // namespace

TEST(ProtocolRoundTripTest, SnapshotHeaderKeepsItsFields) {
    auto wire = test_support::WirePair::make();
    const Snapshot sent = test_support::richSnapshot();
    wire.server.sendSnapshot(sent);

    const Snapshot snapshot = test_support::receiveAs<SnapshotMsg>(wire.client).snapshot;
    EXPECT_EQ(snapshot.tickId, sent.tickId);
    EXPECT_EQ(snapshot.dayNumber, sent.dayNumber);
    EXPECT_EQ(snapshot.hour, sent.hour);
    EXPECT_EQ(snapshot.minute, sent.minute);
    EXPECT_TRUE(snapshot.isDayEnding);
    EXPECT_FALSE(snapshot.isGameWon);
    EXPECT_TRUE(snapshot.cheatsEnabled);
    EXPECT_EQ(snapshot.mapId, sent.mapId);
    ASSERT_EQ(snapshot.communityCenter.bundles.size(), 2u);
    EXPECT_EQ(snapshot.communityCenter.bundles[1].required, 5u);
}

TEST(ProtocolRoundTripTest, SnapshotPlayerKeepsInventoryAndAppearance) {
    auto wire = test_support::WirePair::make();
    wire.server.sendSnapshot(test_support::richSnapshot());

    const Snapshot snapshot = test_support::receiveAs<SnapshotMsg>(wire.client).snapshot;
    ASSERT_EQ(snapshot.players.size(), 1u);
    const PlayerDTO& player = snapshot.players[0];
    EXPECT_EQ(player.name, "alice");
    EXPECT_EQ(player.x, 1234);
    EXPECT_EQ(player.y, 567);
    EXPECT_EQ(player.hp, 88);
    EXPECT_EQ(player.gold, 99999u);
    EXPECT_EQ(player.selectedSlot, 3);
    EXPECT_EQ(player.sleeping, 1);
    ASSERT_EQ(player.inventory.size(), 2u);
    EXPECT_EQ(player.inventory[0].itemId, 501);
    EXPECT_EQ(player.inventory[1].count, 50);
    EXPECT_EQ(player.appearance.shirtIndex, 4);
}

TEST(ProtocolRoundTripTest, SnapshotEntitiesItemsAndChestsKeepTheirFields) {
    auto wire = test_support::WirePair::make();
    wire.server.sendSnapshot(test_support::richSnapshot());

    const Snapshot snapshot = test_support::receiveAs<SnapshotMsg>(wire.client).snapshot;
    ASSERT_EQ(snapshot.communityCenter.bundles.size(), 2u);
    ASSERT_EQ(snapshot.communityCenter.bundles[1].requirements.size(), 1u);
    const auto& requirement = snapshot.communityCenter.bundles[1].requirements.front();
    EXPECT_EQ(requirement.itemId, 401);
    EXPECT_EQ(requirement.donated, 2);

    ASSERT_EQ(snapshot.entities.size(), 2u);
    EXPECT_EQ(snapshot.entities[0].subType, 515);  // regresión: antes se truncaba a uint8_t
    EXPECT_EQ(snapshot.entities[1].entityType, static_cast<uint8_t>(EntityType::CHEST));
    ASSERT_EQ(snapshot.items.size(), 1u);
    EXPECT_EQ(snapshot.items[0].dungeonLevel, 7);
    ASSERT_EQ(snapshot.chests.size(), 1u);
    EXPECT_EQ(snapshot.chests[0].chestId, 31);
    ASSERT_EQ(snapshot.chests[0].items.size(), 2u);
    EXPECT_EQ(snapshot.chests[0].items[1].quality, 4);
}

TEST(ProtocolRoundTripTest, DayEndMessagesKeepTheirDay) {
    auto wire = test_support::WirePair::make();
    wire.server.sendEndDayOk();
    wire.server.sendDayEnded(4242);

    EXPECT_TRUE(std::holds_alternative<EndDayOkMsg>(wire.client.receiveMessage()));
    EXPECT_EQ(test_support::receiveAs<DayEndedMsg>(wire.client).dayNumber, 4242);
}

TEST(ProtocolRoundTripTest, LobbyResponseKeepsEveryField) {
    auto wire = test_support::WirePair::make();
    sendCreatedLobbyResponse(wire);

    const LobbyResponseMsg created = test_support::receiveAs<LobbyResponseMsg>(wire.client);
    EXPECT_TRUE(created.ok());
    EXPECT_EQ(created.gameId, 77);
    EXPECT_EQ(created.inviteCode, "ABC123");
    EXPECT_EQ(created.sessionToken, "token-secreto");
    EXPECT_EQ(created.maxPlayers, 4);
    EXPECT_EQ(created.playerId, 9);
}

TEST(ProtocolRoundTripTest, NotificationsKeepPositions) {
    auto wire = test_support::WirePair::make();
    wire.server.sendNotifications(
            {Notification(NotificationType::MILK_READY, {10.5F, 20.25F}, 3, MapZone::FARM, 4)});

    const auto notifications = test_support::receiveAs<NotificationsMsg>(wire.client).notifications;
    ASSERT_EQ(notifications.size(), 1u);
    EXPECT_EQ(notifications[0].type, NotificationType::MILK_READY);
    EXPECT_FLOAT_EQ(notifications[0].position.x, 10.5F);  // regresión: antes llegaba 1050
    EXPECT_FLOAT_EQ(notifications[0].position.y, 20.25F);
    EXPECT_EQ(notifications[0].quantity, 3);
    EXPECT_EQ(notifications[0].zone, MapZone::FARM);
    EXPECT_EQ(notifications[0].dungeonLevel, 4);
}

TEST(ProtocolRoundTripTest, ChatAndGiftsKeepTheirFields) {
    auto wire = test_support::WirePair::make();
    wire.server.sendChat({4, "bob", "hola", true});
    wire.server.sendGiftOffer({77, 4, "bob", 12, 2, 1});
    wire.server.sendGiftResult({77, 4, 5, 12, 2, 1, GiftResultStatus::REJECTED, "no gracias"});

    const ChatDTO chat = test_support::receiveAs<ChatMsg>(wire.client).chat;
    EXPECT_EQ(chat.senderId, 4);
    EXPECT_EQ(chat.senderName, "bob");
    EXPECT_EQ(chat.text, "hola");
    EXPECT_TRUE(chat.isPrivate);

    const GiftOfferDTO offer = test_support::receiveAs<GiftOfferMsg>(wire.client).offer;
    EXPECT_EQ(offer.giftId, 77u);
    EXPECT_EQ(offer.senderName, "bob");
    EXPECT_EQ(offer.itemId, 12);
    EXPECT_EQ(offer.quantity, 2);
    EXPECT_EQ(offer.quality, 1);

    const GiftResultDTO result = test_support::receiveAs<GiftResultMsg>(wire.client).result;
    EXPECT_EQ(result.recipientId, 5);
    EXPECT_EQ(result.status, GiftResultStatus::REJECTED);
    EXPECT_EQ(result.message, "no gracias");
}

TEST(ProtocolRoundTripTest, EveryRegisteredGameOperationParses) {
    auto wire = test_support::WirePair::make();
    const GameCommandFactory factory;
    test_support::sendEveryGameRequest(wire.client);

    const auto expected = test_support::expectedGameOperations();
    for (std::size_t i = 0; i < expected.size(); ++i) {
        const auto operation = static_cast<GameOperation>(wire.server.receiveByte());
        ASSERT_EQ(operation, expected[i]) << "desincronizado antes del comando #" << i;
        EXPECT_NE(factory.createCommand(1, operation, wire.server), nullptr)
                << "payload inválido en " << static_cast<int>(operation);
    }
}

TEST(ProtocolRoundTripTest, EveryLobbyOperationParses) {
    auto wire = test_support::WirePair::make();
    const LobbyCommandFactory factory;
    test_support::sendEveryLobbyRequest(wire.client);

    const auto expected = test_support::expectedLobbyOperations();
    for (std::size_t i = 0; i < expected.size(); ++i) {
        const auto operation = static_cast<LobbyOperation>(wire.server.receiveByte());
        ASSERT_EQ(operation, expected[i]) << "desincronizado antes del pedido #" << i;
        EXPECT_NE(factory.createCommand(1, operation, wire.server), nullptr)
                << "payload inválido en " << static_cast<int>(operation);
    }
}
