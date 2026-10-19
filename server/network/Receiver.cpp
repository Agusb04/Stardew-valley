#include "Receiver.h"

Receiver::Receiver(Socket& socket, Queue<std::unique_ptr<Command>>& command_queue,
                   CommandFactory& factory):
        socket(socket), command_queue(command_queue), factory(factory) {}

Receiver::run() {
    while (should_keep_running()) {
        try {
            std::unique_ptr<Command> command = factory.create_command(socket);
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

Receiver::stop() { Thread::stop(); }
