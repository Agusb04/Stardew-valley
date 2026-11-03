#include "ClientRegistry.h"

#include <memory>
#include <utility>

void ClientRegistry::add(uint16_t clientId, std::shared_ptr<OutgoingQueue> outgoingQueue) {
    std::lock_guard<std::mutex> lock(registryMtx);
    outgoingQueues[clientId] = std::move(outgoingQueue);
}

void ClientRegistry::remove(uint16_t clientId) {
    std::lock_guard<std::mutex> lock(registryMtx);
    outgoingQueues.erase(clientId);
}

bool ClientRegistry::send(uint16_t clientId, std::unique_ptr<OutGoingMessage> message) {
    std::shared_ptr<OutgoingQueue> outgoingQueue;
    {
        std::lock_guard<std::mutex> lock(registryMtx);

        auto it = outgoingQueues.find(clientId);
        if (it == outgoingQueues.end()) {
            return false;
        }
        outgoingQueue = it->second;
    }

    try {
        return outgoingQueue->try_push(std::move(message));
    } catch (const ClosedQueue&) {
        std::lock_guard<std::mutex> lock(registryMtx);
        auto it = outgoingQueues.find(clientId);
        if (it != outgoingQueues.end() && it->second == outgoingQueue) {
            outgoingQueues.erase(it);
        }
        return false;
    }
}
