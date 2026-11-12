#include <string>
#include <vector>

#include "gtest/gtest.h"
#include "server/model/gameWorld.h"
#include "server/model/social/chatService.h"
#include "tests/test_config.h"

TEST(ChatServiceTest, ParsesBroadcastMessage) {
    const auto parsed = ChatService::parse("hola a todos");

    ASSERT_TRUE(parsed.has_value());
    EXPECT_FALSE(parsed->isPrivate);
    EXPECT_EQ(parsed->body, "hola a todos");
}

TEST(ChatServiceTest, ParsesPrivateMessage) {
    const auto parsed = ChatService::parse("@ana hola");

    ASSERT_TRUE(parsed.has_value());
    EXPECT_TRUE(parsed->isPrivate);
    EXPECT_EQ(parsed->target, "ana");
    EXPECT_EQ(parsed->body, "hola");
}

TEST(ChatServiceTest, TrimsPrivateMessage) {
    const auto parsed = ChatService::parse("  @ana   hola  ");

    ASSERT_TRUE(parsed.has_value());
    EXPECT_TRUE(parsed->isPrivate);
    EXPECT_EQ(parsed->target, "ana");
    EXPECT_EQ(parsed->body, "hola");
}

TEST(ChatServiceTest, RejectsPrivateMessageWithoutBody) {
    EXPECT_FALSE(ChatService::parse("@ana").has_value());
}

TEST(ChatServiceTest, RejectsEmptyMessage) { EXPECT_FALSE(ChatService::parse("   ").has_value()); }

TEST(ChatServiceTest, EnqueuesBroadcast) {
    ChatService service;

    ASSERT_TRUE(service.addBroadcast(1, "juan", "hola"));
    const std::vector<PendingChat> pending = service.takePending();

    ASSERT_EQ(pending.size(), 1u);
    EXPECT_EQ(pending[0].dto.senderId, 1);
    EXPECT_EQ(pending[0].dto.senderName, "juan");
    EXPECT_EQ(pending[0].dto.text, "hola");
    EXPECT_FALSE(pending[0].dto.isPrivate);
    EXPECT_FALSE(pending[0].recipientId.has_value());
}

TEST(ChatServiceTest, EnqueuesPrivateMessage) {
    ChatService service;

    ASSERT_TRUE(service.addPrivate(1, "juan", 2, "hola"));
    const std::vector<PendingChat> pending = service.takePending();

    ASSERT_EQ(pending.size(), 1u);
    EXPECT_TRUE(pending[0].dto.isPrivate);
    ASSERT_TRUE(pending[0].recipientId.has_value());
    EXPECT_EQ(*pending[0].recipientId, 2);
}

TEST(ChatServiceTest, TruncatesLongMessages) {
    ChatService service;
    const std::string longText(ChatService::MAX_MESSAGE_LENGTH + 20, 'a');

    ASSERT_TRUE(service.addBroadcast(1, "juan", longText));
    const std::vector<PendingChat> pending = service.takePending();

    ASSERT_EQ(pending.size(), 1u);
    EXPECT_EQ(pending[0].dto.text.size(), ChatService::MAX_MESSAGE_LENGTH);
}

TEST(ChatWorldTest, BroadcastsChatFromConnectedPlayer) {
    const GameConfig config = makeTestConfig();
    GameWorld world(config);
    ASSERT_TRUE(world.addPlayer(1, "juan"));
    ASSERT_TRUE(world.addPlayer(2, "ana"));

    ASSERT_TRUE(world.sendChat(1, "hola"));

    const std::vector<PendingChat> pending = world.takePendingChats();
    ASSERT_EQ(pending.size(), 1u);
    EXPECT_FALSE(pending[0].dto.isPrivate);
    EXPECT_EQ(pending[0].dto.senderId, 1);
    EXPECT_EQ(pending[0].dto.senderName, "juan");
    EXPECT_EQ(pending[0].dto.text, "hola");
}

TEST(ChatWorldTest, RoutesPrivateChatByUsername) {
    const GameConfig config = makeTestConfig();
    GameWorld world(config);
    ASSERT_TRUE(world.addPlayer(1, "juan"));
    ASSERT_TRUE(world.addPlayer(2, "ana"));

    ASSERT_TRUE(world.sendChat(1, "@ana hola"));

    const std::vector<PendingChat> pending = world.takePendingChats();
    ASSERT_EQ(pending.size(), 1u);
    EXPECT_TRUE(pending[0].dto.isPrivate);
    ASSERT_TRUE(pending[0].recipientId.has_value());
    EXPECT_EQ(*pending[0].recipientId, 2);
    EXPECT_EQ(pending[0].dto.text, "hola");
}

TEST(ChatWorldTest, IgnoresPrivateChatToUnknownPlayer) {
    const GameConfig config = makeTestConfig();
    GameWorld world(config);
    ASSERT_TRUE(world.addPlayer(1, "juan"));

    EXPECT_FALSE(world.sendChat(1, "@nadie hola"));
    EXPECT_TRUE(world.takePendingChats().empty());
}

TEST(ChatWorldTest, IgnoresChatFromDisconnectedPlayer) {
    const GameConfig config = makeTestConfig();
    GameWorld world(config);
    ASSERT_TRUE(world.addPlayer(1, "juan"));
    ASSERT_TRUE(world.addPlayer(2, "ana"));
    world.disconnectPlayer(1);

    EXPECT_FALSE(world.sendChat(1, "hola"));
    EXPECT_TRUE(world.takePendingChats().empty());
}

TEST(ChatWorldTest, SupportsExplicitPrivateChat) {
    const GameConfig config = makeTestConfig();
    GameWorld world(config);
    ASSERT_TRUE(world.addPlayer(1, "juan"));
    ASSERT_TRUE(world.addPlayer(2, "ana"));

    ASSERT_TRUE(world.sendPrivateChat(1, "ana", "hola"));

    const std::vector<PendingChat> pending = world.takePendingChats();
    ASSERT_EQ(pending.size(), 1u);
    EXPECT_TRUE(pending[0].dto.isPrivate);
    ASSERT_TRUE(pending[0].recipientId.has_value());
    EXPECT_EQ(*pending[0].recipientId, 2);
}
