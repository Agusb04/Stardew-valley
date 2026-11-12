#include <cstdint>
#include <string>
#include <vector>

#include "common/constants/model/MapZone.h"
#include "common/constants/model/Position.h"
#include "common/items/ItemId.h"
#include "gtest/gtest.h"
#include "server/model/entities/player.h"
#include "server/model/gameWorld.h"
#include "server/model/items/itemFactory.h"
#include "server/model/social/giftService.h"
#include "tests/test_config.h"

namespace {

constexpr uint8_t GIFT_SLOT = 4;

ItemStack makeStack(ItemId itemId, uint8_t quantity) {
    const auto item = ItemFactory::createFromCatalog(static_cast<uint16_t>(itemId));
    return ItemStack{item.value(), quantity};
}

Player makePlayer(uint16_t id, const std::string& name) {
    const PlayerConfig config;
    return Player(id, name, Position{0.0f, 0.0f}, 0, config);
}

uint32_t takeGiftId(GiftService& service) {
    const std::vector<PendingGiftOffer> offers = service.takePendingOffers();
    return offers.empty() ? 0 : offers.front().offer.giftId;
}

}  // namespace

TEST(GiftServiceTest, OfferMovesItemToEscrow) {
    GiftService service;
    Player sender = makePlayer(1, "juan");
    Player recipient = makePlayer(2, "ana");
    ASSERT_TRUE(sender.addItem(makeStack(ItemId::STRAWBERRY, 5)));

    ASSERT_TRUE(service.offer(sender, recipient, GIFT_SLOT, 2));

    EXPECT_EQ(sender.countItem(static_cast<uint16_t>(ItemId::STRAWBERRY)), 3u);
    EXPECT_EQ(recipient.countItem(static_cast<uint16_t>(ItemId::STRAWBERRY)), 0u);

    const std::vector<PendingGiftOffer> offers = service.takePendingOffers();
    ASSERT_EQ(offers.size(), 1u);
    EXPECT_EQ(offers[0].targetId, 2);
    EXPECT_EQ(offers[0].offer.senderId, 1);
    EXPECT_EQ(offers[0].offer.itemId, static_cast<uint16_t>(ItemId::STRAWBERRY));
    EXPECT_EQ(offers[0].offer.quantity, 2);
}

TEST(GiftServiceTest, AcceptTransfersItemAtomically) {
    GiftService service;
    Player sender = makePlayer(1, "juan");
    Player recipient = makePlayer(2, "ana");
    ASSERT_TRUE(sender.addItem(makeStack(ItemId::STRAWBERRY, 5)));
    ASSERT_TRUE(service.offer(sender, recipient, GIFT_SLOT, 2));
    const uint32_t giftId = takeGiftId(service);

    ASSERT_TRUE(service.respond(recipient, sender, giftId, true));

    EXPECT_EQ(sender.countItem(static_cast<uint16_t>(ItemId::STRAWBERRY)), 3u);
    EXPECT_EQ(recipient.countItem(static_cast<uint16_t>(ItemId::STRAWBERRY)), 2u);

    const std::vector<PendingGiftResult> results = service.takePendingResults();
    ASSERT_EQ(results.size(), 2u);
    for (const auto& pending: results) {
        EXPECT_EQ(pending.result.status, GiftResultStatus::ACCEPTED);
    }
}

TEST(GiftServiceTest, RejectReturnsItemToSender) {
    GiftService service;
    Player sender = makePlayer(1, "juan");
    Player recipient = makePlayer(2, "ana");
    ASSERT_TRUE(sender.addItem(makeStack(ItemId::STRAWBERRY, 5)));
    ASSERT_TRUE(service.offer(sender, recipient, GIFT_SLOT, 2));
    const uint32_t giftId = takeGiftId(service);

    ASSERT_TRUE(service.respond(recipient, sender, giftId, false));

    EXPECT_EQ(sender.countItem(static_cast<uint16_t>(ItemId::STRAWBERRY)), 5u);
    EXPECT_EQ(recipient.countItem(static_cast<uint16_t>(ItemId::STRAWBERRY)), 0u);

    const std::vector<PendingGiftResult> results = service.takePendingResults();
    ASSERT_EQ(results.size(), 2u);
    for (const auto& pending: results) {
        EXPECT_EQ(pending.result.status, GiftResultStatus::REJECTED);
    }
}

TEST(GiftServiceTest, CannotGiftProtectedTool) {
    GiftService service;
    Player sender = makePlayer(1, "juan");
    Player recipient = makePlayer(2, "ana");

    EXPECT_FALSE(service.offer(sender, recipient, 0, 1));
    EXPECT_TRUE(sender.isHoldingTool(0));
    EXPECT_TRUE(service.takePendingOffers().empty());

    const std::vector<PendingGiftResult> results = service.takePendingResults();
    ASSERT_EQ(results.size(), 1u);
    EXPECT_EQ(results[0].targetId, 1);
    EXPECT_EQ(results[0].result.senderId, 1);
    EXPECT_EQ(results[0].result.recipientId, 2);
    EXPECT_EQ(results[0].result.status, GiftResultStatus::FAILED);
    EXPECT_EQ(results[0].result.message, "Ese ítem no se puede regalar");
}

TEST(GiftServiceTest, CannotGiftBed) {
    GiftService service;
    Player sender = makePlayer(1, "juan");
    Player recipient = makePlayer(2, "ana");
    ASSERT_TRUE(sender.addItem(makeStack(ItemId::BED, 1)));

    EXPECT_FALSE(service.offer(sender, recipient, GIFT_SLOT, 1));
    EXPECT_EQ(sender.countItem(static_cast<uint16_t>(ItemId::BED)), 1u);

    const std::vector<PendingGiftResult> results = service.takePendingResults();
    ASSERT_EQ(results.size(), 1u);
    EXPECT_EQ(results[0].targetId, 1);
    EXPECT_EQ(results[0].result.itemId, static_cast<uint16_t>(ItemId::BED));
    EXPECT_EQ(results[0].result.status, GiftResultStatus::FAILED);
    EXPECT_EQ(results[0].result.message, "Ese ítem no se puede regalar");
}

TEST(GiftServiceTest, CannotOfferToFullRecipient) {
    GiftService service;
    Player sender = makePlayer(1, "juan");
    Player recipient = makePlayer(2, "ana");
    ASSERT_TRUE(sender.addItem(makeStack(ItemId::POTATO, 1)));

    for (uint8_t i = 0; i < 5; ++i) {
        ASSERT_TRUE(recipient.addItem(makeStack(ItemId::STRAWBERRY, ItemStack::MAX_STACK)));
    }

    EXPECT_FALSE(service.offer(sender, recipient, GIFT_SLOT, 1));
    EXPECT_EQ(sender.countItem(static_cast<uint16_t>(ItemId::POTATO)), 1u);

    const std::vector<PendingGiftResult> results = service.takePendingResults();
    ASSERT_EQ(results.size(), 1u);
    EXPECT_EQ(results[0].targetId, 1);
    EXPECT_EQ(results[0].result.itemId, static_cast<uint16_t>(ItemId::POTATO));
    EXPECT_EQ(results[0].result.status, GiftResultStatus::FAILED);
    EXPECT_EQ(results[0].result.message, "El inventario del destinatario está lleno");
}

TEST(GiftServiceTest, CannotOfferToSelf) {
    GiftService service;
    Player sender = makePlayer(1, "juan");
    ASSERT_TRUE(sender.addItem(makeStack(ItemId::STRAWBERRY, 1)));

    EXPECT_FALSE(service.offer(sender, sender, GIFT_SLOT, 1));
    EXPECT_EQ(sender.countItem(static_cast<uint16_t>(ItemId::STRAWBERRY)), 1u);

    const std::vector<PendingGiftResult> results = service.takePendingResults();
    ASSERT_EQ(results.size(), 1u);
    EXPECT_EQ(results[0].targetId, 1);
    EXPECT_EQ(results[0].result.senderId, 1);
    EXPECT_EQ(results[0].result.recipientId, 1);
    EXPECT_EQ(results[0].result.status, GiftResultStatus::FAILED);
    EXPECT_EQ(results[0].result.message, "No podés regalarte a vos mismo");
}

TEST(GiftServiceTest, OnlyRecipientCanRespond) {
    GiftService service;
    Player sender = makePlayer(1, "juan");
    Player recipient = makePlayer(2, "ana");
    Player other = makePlayer(3, "otro");
    ASSERT_TRUE(sender.addItem(makeStack(ItemId::STRAWBERRY, 1)));
    ASSERT_TRUE(service.offer(sender, recipient, GIFT_SLOT, 1));
    const uint32_t giftId = takeGiftId(service);

    EXPECT_FALSE(service.respond(other, sender, giftId, true));
    EXPECT_EQ(recipient.countItem(static_cast<uint16_t>(ItemId::STRAWBERRY)), 0u);
}

TEST(GiftServiceTest, CancelReturnsEscrowToSender) {
    GiftService service;
    Player sender = makePlayer(1, "juan");
    Player recipient = makePlayer(2, "ana");
    ASSERT_TRUE(sender.addItem(makeStack(ItemId::STRAWBERRY, 5)));
    ASSERT_TRUE(service.offer(sender, recipient, GIFT_SLOT, 2));

    service.cancelFor(2, [&](uint16_t id) -> Player* {
        if (id == 1) {
            return &sender;
        }
        if (id == 2) {
            return &recipient;
        }
        return nullptr;
    });

    EXPECT_EQ(sender.countItem(static_cast<uint16_t>(ItemId::STRAWBERRY)), 5u);
    EXPECT_TRUE(service.takePendingOffers().empty());

    const std::vector<PendingGiftResult> results = service.takePendingResults();
    ASSERT_EQ(results.size(), 2u);
    for (const auto& pending: results) {
        EXPECT_EQ(pending.result.status, GiftResultStatus::FAILED);
    }
}

TEST(GiftServiceTest, OrphansItemWhenSenderCannotReceiveItBack) {
    GiftService service;
    Player sender = makePlayer(1, "juan");
    Player recipient = makePlayer(2, "ana");
    ASSERT_TRUE(sender.addItem(makeStack(ItemId::STRAWBERRY, 5)));
    ASSERT_TRUE(service.offer(sender, recipient, GIFT_SLOT, 5));
    const uint32_t giftId = takeGiftId(service);

    for (uint8_t i = 0; i < 5; ++i) {
        ASSERT_TRUE(sender.addItem(makeStack(ItemId::POTATO, ItemStack::MAX_STACK)));
    }

    ASSERT_TRUE(service.respond(recipient, sender, giftId, false));

    EXPECT_EQ(sender.countItem(static_cast<uint16_t>(ItemId::STRAWBERRY)), 0u);
    const std::vector<OrphanedGiftItem> orphans = service.takeOrphanedItems();
    ASSERT_EQ(orphans.size(), 1u);
    EXPECT_EQ(orphans[0].stack.item.id, static_cast<uint16_t>(ItemId::STRAWBERRY));
    EXPECT_EQ(orphans[0].stack.quantity, 5);
}

TEST(GiftWorldTest, OffersAndAcceptsGiftBetweenNearbyPlayers) {
    const GameConfig config = makeTestConfig();
    GameWorld world(config);
    ASSERT_TRUE(world.addPlayer(1, "juan"));
    ASSERT_TRUE(world.addPlayer(2, "ana"));

    Player* sender = world.getPlayer(1);
    Player* recipient = world.getPlayer(2);
    ASSERT_NE(sender, nullptr);
    ASSERT_NE(recipient, nullptr);
    ASSERT_TRUE(sender->addItem(makeStack(ItemId::STRAWBERRY, 3)));

    ASSERT_TRUE(world.offerGift(1, 2, GIFT_SLOT, 2));

    const std::vector<PendingGiftOffer> offers = world.takePendingGiftOffers();
    ASSERT_EQ(offers.size(), 1u);
    EXPECT_EQ(offers[0].targetId, 2);
    EXPECT_EQ(sender->countItem(static_cast<uint16_t>(ItemId::STRAWBERRY)), 1u);

    ASSERT_TRUE(world.respondToGift(2, offers[0].offer.giftId, true));

    EXPECT_EQ(recipient->countItem(static_cast<uint16_t>(ItemId::STRAWBERRY)), 2u);
    EXPECT_EQ(sender->countItem(static_cast<uint16_t>(ItemId::STRAWBERRY)), 1u);

    const std::vector<PendingGiftResult> results = world.takePendingGiftResults();
    ASSERT_EQ(results.size(), 2u);
    for (const auto& pending: results) {
        EXPECT_EQ(pending.result.status, GiftResultStatus::ACCEPTED);
    }
}

TEST(GiftWorldTest, RequiresProximity) {
    const GameConfig config = makeTestConfig();
    GameWorld world(config);
    ASSERT_TRUE(world.addPlayer(1, "juan"));
    ASSERT_TRUE(world.addPlayer(2, "ana"));

    Player* sender = world.getPlayer(1);
    ASSERT_NE(sender, nullptr);
    ASSERT_TRUE(sender->addItem(makeStack(ItemId::STRAWBERRY, 3)));
    ASSERT_TRUE(world.changePlayerZone(2, {{10.0f, 20.0f}, MapZone::DUNGEON, 1}));

    EXPECT_FALSE(world.offerGift(1, 2, GIFT_SLOT, 1));
    EXPECT_EQ(sender->countItem(static_cast<uint16_t>(ItemId::STRAWBERRY)), 3u);

    const std::vector<PendingGiftResult> results = world.takePendingGiftResults();
    ASSERT_EQ(results.size(), 1u);
    EXPECT_EQ(results[0].targetId, 1);
    EXPECT_EQ(results[0].result.itemId, static_cast<uint16_t>(ItemId::STRAWBERRY));
    EXPECT_EQ(results[0].result.quantity, 1);
    EXPECT_EQ(results[0].result.status, GiftResultStatus::FAILED);
    EXPECT_EQ(results[0].result.message, "El jugador está demasiado lejos");
}

TEST(GiftWorldTest, CannotGiftToDisconnectedRecipient) {
    const GameConfig config = makeTestConfig();
    GameWorld world(config);
    ASSERT_TRUE(world.addPlayer(1, "juan"));
    ASSERT_TRUE(world.addPlayer(2, "ana"));

    Player* sender = world.getPlayer(1);
    ASSERT_NE(sender, nullptr);
    ASSERT_TRUE(sender->addItem(makeStack(ItemId::STRAWBERRY, 3)));
    world.disconnectPlayer(2);

    EXPECT_FALSE(world.offerGift(1, 2, GIFT_SLOT, 1));
    EXPECT_EQ(sender->countItem(static_cast<uint16_t>(ItemId::STRAWBERRY)), 3u);

    const std::vector<PendingGiftResult> results = world.takePendingGiftResults();
    ASSERT_EQ(results.size(), 1u);
    EXPECT_EQ(results[0].targetId, 1);
    EXPECT_EQ(results[0].result.senderId, 1);
    EXPECT_EQ(results[0].result.recipientId, 2);
    EXPECT_EQ(results[0].result.itemId, static_cast<uint16_t>(ItemId::STRAWBERRY));
    EXPECT_EQ(results[0].result.status, GiftResultStatus::FAILED);
    EXPECT_EQ(results[0].result.message, "Jugador no disponible");
}

TEST(GiftWorldTest, CannotGiftInitialTool) {
    const GameConfig config = makeTestConfig();
    GameWorld world(config);
    ASSERT_TRUE(world.addPlayer(1, "juan"));
    ASSERT_TRUE(world.addPlayer(2, "ana"));

    EXPECT_FALSE(world.offerGift(1, 2, 0, 1));
    EXPECT_TRUE(world.getPlayer(1)->isHoldingTool(0));

    const std::vector<PendingGiftResult> results = world.takePendingGiftResults();
    ASSERT_EQ(results.size(), 1u);
    EXPECT_EQ(results[0].targetId, 1);
    EXPECT_EQ(results[0].result.status, GiftResultStatus::FAILED);
    EXPECT_EQ(results[0].result.message, "Ese ítem no se puede regalar");
}

TEST(GiftWorldTest, DropsOrphanedGiftWhenSenderIsFull) {
    const GameConfig config = makeTestConfig();
    GameWorld world(config);
    ASSERT_TRUE(world.addPlayer(1, "juan"));
    ASSERT_TRUE(world.addPlayer(2, "ana"));

    Player* sender = world.getPlayer(1);
    ASSERT_NE(sender, nullptr);
    ASSERT_TRUE(sender->addItem(makeStack(ItemId::STRAWBERRY, 5)));
    ASSERT_TRUE(world.offerGift(1, 2, GIFT_SLOT, 5));

    const std::vector<PendingGiftOffer> offers = world.takePendingGiftOffers();
    ASSERT_EQ(offers.size(), 1u);

    for (uint8_t i = 0; i < 5; ++i) {
        ASSERT_TRUE(sender->addItem(makeStack(ItemId::POTATO, ItemStack::MAX_STACK)));
    }

    ASSERT_TRUE(world.respondToGift(2, offers[0].offer.giftId, false));

    EXPECT_EQ(sender->countItem(static_cast<uint16_t>(ItemId::STRAWBERRY)), 0u);
    const std::vector<GroundItem>& groundItems = world.getGroundItems();
    ASSERT_FALSE(groundItems.empty());
    EXPECT_EQ(groundItems.front().stack.item.id, static_cast<uint16_t>(ItemId::STRAWBERRY));
    EXPECT_EQ(groundItems.front().stack.quantity, 5);
}

TEST(GiftWorldTest, DisconnectCancelsPendingGift) {
    const GameConfig config = makeTestConfig();
    GameWorld world(config);
    ASSERT_TRUE(world.addPlayer(1, "juan"));
    ASSERT_TRUE(world.addPlayer(2, "ana"));

    Player* sender = world.getPlayer(1);
    ASSERT_NE(sender, nullptr);
    ASSERT_TRUE(sender->addItem(makeStack(ItemId::STRAWBERRY, 3)));
    ASSERT_TRUE(world.offerGift(1, 2, GIFT_SLOT, 2));

    world.disconnectPlayer(2);
    world.cancelGiftsFor(2);

    EXPECT_EQ(sender->countItem(static_cast<uint16_t>(ItemId::STRAWBERRY)), 3u);
    EXPECT_TRUE(world.takePendingGiftOffers().empty());
    EXPECT_FALSE(world.takePendingGiftResults().empty());
}
