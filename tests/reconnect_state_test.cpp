#include "common/constants/model/BundleId.h"
#include "gtest/gtest.h"
#include "server/model/gameWorld.h"
#include "server/model/social/chatService.h"
#include "server/model/social/giftService.h"

TEST(ReconnectStateTest, DungeonAttemptFollowsTheNewPlayerId) {
    const GameConfig config;
    GameWorld world(config);
    ASSERT_TRUE(world.addPlayer(10, "alice"));
    world.getCommunityCenter().enterDungeonLevel(10, 3, true);
    world.disconnectPlayer(10);

    ASSERT_TRUE(world.reconnectPlayer(10, 20));
    world.getCommunityCenter().leaveDungeonLevel(20);

    EXPECT_EQ(world.getCommunityCenter().getBundle(BundleId::COMBAT).progress, 1);
}

TEST(ReconnectStateTest, FailedReconnectDoesNotMoveTheDungeonAttempt) {
    const GameConfig config;
    GameWorld world(config);
    world.getCommunityCenter().enterDungeonLevel(10, 3, true);

    EXPECT_FALSE(world.reconnectPlayer(99, 20));
    world.getCommunityCenter().leaveDungeonLevel(10);

    EXPECT_EQ(world.getCommunityCenter().getBundle(BundleId::COMBAT).progress, 1);
}

TEST(ReconnectStateTest, PendingPrivateChatIsRemapped) {
    ChatService chat;
    ASSERT_TRUE(chat.addPrivate(1, "bob", 10, "recuerdos"));
    ASSERT_TRUE(chat.addPrivate(10, "alice", 2, "hola"));

    chat.remapPlayerId(10, 20);
    const std::vector<PendingChat> pending = chat.takePending();

    ASSERT_EQ(pending.size(), 2);
    EXPECT_EQ(pending[0].recipientId, 20);
    EXPECT_EQ(pending[0].dto.senderId, 1);
    EXPECT_EQ(pending[1].dto.senderId, 20);
    EXPECT_EQ(pending[1].recipientId, 2);
}

TEST(ReconnectStateTest, PendingGiftIdsAreRemapped) {
    GiftService gifts;
    gifts.enqueueOfferFailure(1, 10, nullptr, GiftOfferError::INTERNAL_ERROR);
    gifts.enqueueOfferFailure(10, 2, nullptr, GiftOfferError::INTERNAL_ERROR);

    gifts.remapPlayerId(10, 20);
    const std::vector<PendingGiftResult> results = gifts.takePendingResults();

    // enqueueOfferFailure encola el resultado para el emisor (targetId == senderId).
    ASSERT_EQ(results.size(), 2);
    EXPECT_EQ(results[0].targetId, 1);
    EXPECT_EQ(results[0].result.senderId, 1);
    EXPECT_EQ(results[0].result.recipientId, 20);

    EXPECT_EQ(results[1].targetId, 20);
    EXPECT_EQ(results[1].result.senderId, 20);
    EXPECT_EQ(results[1].result.recipientId, 2);
}
