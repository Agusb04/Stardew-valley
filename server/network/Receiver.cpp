#include "Receiver.h"

#include <iostream>
#include <utility>

Receiver::Receiver(Socket& socket, Queue<std::unique_ptr<GameCommand>>& command_queue,
                   const GameCommandFactory& factory, uint16_t client_id):
        command_queue(command_queue),
        factory(factory),
        client_id(client_id),
        protocol(socket) {}

void Receiver::run() {
    while (should_keep_running()) {
        try {
            std::unique_ptr<GameCommand> command = factory.getCommand(client_id, protocol);
            if (!command) {
                // Opcode desconocido: el cliente quedó desincronizado, lo cortamos.
                std::cerr << "Unknown operation from client " << client_id
                          << ". Stopping receiver." << std::endl;
                break;
            }
            command_queue.push(std::move(command));
        } catch (const ClosedQueue& e) {
            std::cerr << "Command queue is closed. Stopping receiver." << std::endl;
            break;
        } catch (const std::exception& e) {
            std::cerr << "Error receiving command: " << e.what() << std::endl;
            break;
        }
    }
}