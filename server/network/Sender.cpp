#include "Sender.h"

#include <iostream>

Sender::Sender(ServerProtocol& protocol, OutgoingQueue& outgoingQueue):
        protocol(protocol), outgoingQueue(outgoingQueue) {}

void Sender::send_message() {
    std::unique_ptr<OutgoingMessage> message = outgoingQueue.pop();  // bloquea; ClosedQueue al cerrar
    message->send(protocol);
}

void Sender::run() {
    while (should_keep_running()) {
        try {
            send_message();
        } catch (const ClosedQueue& e) {
            std::cerr << "Outgoing queue is closed. Stopping sender." << std::endl;
            break;
        } catch (const std::exception& e) {
            std::cerr << "Error sending message: " << e.what() << std::endl;
            break;
        }
    }
}