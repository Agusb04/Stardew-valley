#include "Receiver.h"

#include <iostream>
#include <memory>
#include <utility>

Receiver::Receiver(ServerProtocol& _protocol, Queue<std::unique_ptr<GameCommand>>& _commandQueue,
                   const GameCommandFactory& factory, uint16_t _clientId):
        commandQueue(_commandQueue), factory(factory), clientId(_clientId), protocol(_protocol) {}

void Receiver::run() {
    while (should_keep_running()) {
        try {
            std::unique_ptr<GameCommand> command = factory.getCommand(clientId, protocol);
            if (!command) {
                // Opcode desconocido: el cliente quedó desincronizado, lo cortamos.
                std::cerr << "Unknown operation from client " << clientId << ". Stopping receiver."
                          << std::endl;
                break;
            }
            commandQueue.push(std::move(command));
        } catch (const ClosedQueue& e) {
            std::cerr << "Command queue is closed. Stopping receiver." << std::endl;
            break;
        } catch (const std::exception& e) {
            std::cerr << "Error receiving command: " << e.what() << std::endl;
            break;
        }
    }
}
