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
    socket.shutdown(SHUT_RDWR);
}

void ClientConnection::join() {
    receiver.join();
    sender.join();
}

ClientConnection::~ClientConnection() {
    stop();
    join();
    socket.close();
}