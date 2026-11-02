#include "ClientRegistry.h"

#include <memory>
#include <utility>

void ClientRegistry::add(uint16_t clientId, OutgoingQueue& outgoingQueue) {
    std::lock_guard<std::mutex> lock(registryMtx);
    outgoingQueues[clientId] = &outgoingQueue;
}

void ClientRegistry::remove(uint16_t clientId) {
    std::lock_guard<std::mutex> lock(registryMtx);
    outgoingQueues.erase(clientId);
}

bool ClientRegistry::send(uint16_t clientId, std::unique_ptr<OutGoingMessage> message) {
    std::lock_guard<std::mutex> lock(registryMtx);

    auto it = outgoingQueues.find(clientId);
    if (it == outgoingQueues.end()) {
        return false;
    }

    try {
        return it->second->try_push(std::move(message));
    } catch (const ClosedQueue&) {
        outgoingQueues.erase(it);
        return false;
    }
}
