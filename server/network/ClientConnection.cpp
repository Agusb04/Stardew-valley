#include "ClientConnection.h"

#include <iostream>
#include <utility>

ClientConnection::ClientConnection(Socket&& socket,
                                   Queue<std::unique_ptr<GameCommand>>& command_queue,
                                   const GameCommandFactory& factory, uint16_t client_id):
        protocol(std::move(socket)),
        outgoingQueue(),
        receiver(protocol, command_queue, factory, client_id),
        sender(protocol, outgoingQueue) {}

void ClientConnection::start() {
    receiver.start();
    sender.start();
}

void ClientConnection::stop() {
    // Idempotente: Queue::close() tira excepción si se cierra dos veces.
    if (stopped.exchange(true)) {
        return;
    }
    receiver.stop();
    sender.stop();

    outgoingQueue.close();  // despierta al Sender bloqueado en pop()
    try {
        protocol.shutdown();  // despierta al Receiver bloqueado en recv()
    } catch (const std::exception& e) {
        std::cerr << "Error shutting down socket: " << e.what() << std::endl;
    }
}

void ClientConnection::join() {
    receiver.join();
    sender.join();
}

// Si cualquiera de los dos hilos murió, la conexión se considera muerta:
// el destructor (stop + join) destraba y junta al otro.
bool ClientConnection::is_alive() const { return receiver.is_alive() && sender.is_alive(); }

ClientConnection::~ClientConnection() {
    stop();
    join();
    protocol.close();
}
