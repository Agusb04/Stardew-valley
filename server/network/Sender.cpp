#include "Sender.h"

#include <iostream>
#include <memory>
#include <utility>

Sender::Sender(ServerProtocol& protocol, std::shared_ptr<OutgoingQueue> outgoingQueue,
               std::function<void()> onFinished):
        protocol(protocol),
        outgoingQueue(std::move(outgoingQueue)),
        onFinished(std::move(onFinished)) {}

void Sender::sendMessage() {
    std::unique_ptr<OutGoingMessage> message =
            outgoingQueue->pop();  
    message->send(protocol);
}

void Sender::run() {
    while (should_keep_running()) {
        try {
            sendMessage();
        } catch (const ClosedQueue&) {
            break;  
        } catch (const ConnectionClosedError&) {
            break; 
        } catch (const std::exception& e) {
            std::cerr << "Error sending message: " << e.what() << std::endl;
            break;
        }
    }

    if (onFinished) {
        onFinished();
    }
}
