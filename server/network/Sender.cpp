#include "Sender.h"

#include <iostream>
#include <memory>

Sender::Sender(ServerProtocol& protocol, OutgoingQueue& outgoingQueue):
        protocol(protocol), outgoingQueue(outgoingQueue) {}

void Sender::sendMessage() {
    std::unique_ptr<OutGoingMessage> message =
            outgoingQueue.pop();  // bloquea; ClosedQueue al cerrar
    message->send(protocol);
}

void Sender::run() {
    while (should_keep_running()) {
        try {
            sendMessage();
        } catch (const ClosedQueue& e) {
            std::cerr << "Outgoing queue is closed. Stopping sender." << std::endl;
            break;
        } catch (const std::exception& e) {
            std::cerr << "Error sending message: " << e.what() << std::endl;
            break;
        }
    }
}
