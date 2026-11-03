#ifndef CLIENT_REGISTRY_H
#define CLIENT_REGISTRY_H

#include <cstdint>
#include <memory>
#include <mutex>
#include <unordered_map>

#include "server/network/SenderMessages/OutGoingMessages.h"

class ClientRegistry {
private:
    std::mutex registryMtx;
    std::unordered_map<uint16_t, std::shared_ptr<OutgoingQueue>> outgoingQueues;

public:
    void add(uint16_t clientId, std::shared_ptr<OutgoingQueue> outgoingQueue);
    void remove(uint16_t clientId);
    bool send(uint16_t clientId, std::unique_ptr<OutGoingMessage> message);
};

#endif
