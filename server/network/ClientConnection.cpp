#include "ClientConnection.h"

#include <iostream>
#include <utility>

#include "ClientRegistry.h"
#include "server/lobby/Lobby.h"
#include "server/lobby/commands/LobbyCommandFactory.h"

namespace {
constexpr unsigned int OUTGOING_QUEUE_CAPACITY = 256;
}

ClientConnection::ClientConnection(Socket&& socket,
                                   Queue<std::unique_ptr<GameCommand>>& command_queue,
                                   const GameCommandFactory& game_factory,
                                   const LobbyCommandFactory& lobby_command_factory, Lobby& lobby,
                                   ClientRegistry& client_registry, uint16_t client_id,
                                   std::function<void(uint16_t)> on_disconnect):
        protocol(std::move(socket)),
        outgoingQueue(std::make_shared<OutgoingQueue>(OUTGOING_QUEUE_CAPACITY)),
        clientRegistry(client_registry),
        receiver(protocol, command_queue, *outgoingQueue, game_factory, lobby_command_factory,
                 lobby, client_id, [this]() { stop(); }),
        sender(protocol, *outgoingQueue, [this]() { stop(); }),
        clientId(client_id),
        onDisconnect(std::move(on_disconnect)) {}

void ClientConnection::start() {
    clientRegistry.add(clientId, outgoingQueue);
    receiver.start();
    sender.start();
}

void ClientConnection::stop() {
    // Idempotente: Queue::close() tira excepción si se cierra dos veces.
    if (stopped.exchange(true)) {
        return;
    }
    clientRegistry.remove(clientId);
    receiver.stop();
    sender.stop();

    outgoingQueue->close();  // despierta al Sender bloqueado en pop()
    try {
        protocol.shutdown();  // despierta al Receiver bloqueado en recv()
    } catch (const std::exception& e) {
        std::cerr << "Error shutting down socket: " << e.what() << std::endl;
    }

    if (onDisconnect) {
        onDisconnect(clientId);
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
