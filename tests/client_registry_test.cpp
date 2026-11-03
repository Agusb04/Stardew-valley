#include <memory>

#include "common/queue.h"
#include "gtest/gtest.h"
#include "server/network/ClientRegistry.h"
#include "server/network/SenderMessages/OutGoingMessages.h"

namespace {

class RegistryProbeMessage final: public OutGoingMessage {
public:
    void send(ServerProtocol&) const override {}
};

}  // namespace

TEST(ClientRegistryTest, SendsMessageToRegisteredClient) {
    ClientRegistry registry;
    auto outgoingQueue = std::make_shared<OutgoingQueue>();
    registry.add(1, outgoingQueue);

    EXPECT_TRUE(registry.send(1, std::make_unique<RegistryProbeMessage>()));

    std::unique_ptr<OutGoingMessage> message;
    EXPECT_TRUE(outgoingQueue->try_pop(message));
    EXPECT_NE(message, nullptr);
}

TEST(ClientRegistryTest, RejectsUnknownClient) {
    ClientRegistry registry;
    EXPECT_FALSE(registry.send(1, std::make_unique<RegistryProbeMessage>()));
}

TEST(ClientRegistryTest, RemovedClientIsNoLongerReachable) {
    ClientRegistry registry;
    auto outgoingQueue = std::make_shared<OutgoingQueue>();
    registry.add(1, outgoingQueue);
    registry.remove(1);

    EXPECT_FALSE(registry.send(1, std::make_unique<RegistryProbeMessage>()));
}

TEST(ClientRegistryTest, ClosedQueueIsRejectedAndUnregistered) {
    ClientRegistry registry;
    auto outgoingQueue = std::make_shared<OutgoingQueue>();
    registry.add(1, outgoingQueue);
    outgoingQueue->close();

    EXPECT_FALSE(registry.send(1, std::make_unique<RegistryProbeMessage>()));
    EXPECT_FALSE(registry.send(1, std::make_unique<RegistryProbeMessage>()));
}
