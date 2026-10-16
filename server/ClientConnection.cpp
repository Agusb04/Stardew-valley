#include "ClientConnection.h"

ClientConnection::ClientConnection(Socket&& socket, Queue<std::unique_ptr<Command>>& command_queue,
                                   CommandFactory& factory):
        socket(std::move(socket)),
        snapshotsQueue(),
        receiver(this->socket, command_queue, factory),
        sender(this->socket, snapshotsQueue) {}

void ClientConnection::start() {
    receiver.start();
    sender.start();
}

void ClientConnection::stop() {
    receiver.stop();
    sender.stop();

    snapshotsQueue.close();
    try {
        socket.shutdown(SHUT_RDWR);
    } catch (const std::exception& e) {
        std::cerr << "Error shutting down socket: " << e.what() << std::endl;
    }
}

void ClientConnection::join() {
    receiver.join();
    sender.join();
}

bool ClientConnection::is_alive() const { return receiver.is_alive() || sender.is_alive(); }

ClientConnection::~ClientConnection() {
    stop();
    join();
    socket.close();
}