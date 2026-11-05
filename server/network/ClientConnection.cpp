#include "ClientConnection.h"

#include <iostream>
#include <utility>

#include "server/lobby/Lobby.h"
#include "server/lobby/commands/LobbyCommandFactory.h"

namespace {
constexpr unsigned int OUTGOING_QUEUE_CAPACITY = 256;
}

ClientConnection::ClientConnection(Socket&& socket, const GameCommandFactory& game_factory,
                                   const LobbyCommandFactory& lobby_command_factory, Lobby& lobby,
                                   uint16_t client_id, std::function<void(uint16_t)> on_disconnect):
        protocol(std::move(socket)),
        outgoingQueue(std::make_shared<OutgoingQueue>(OUTGOING_QUEUE_CAPACITY)),
        lobby(lobby),
        receiver(protocol, outgoingQueue, game_factory, lobby_command_factory, lobby, client_id,
                 [this]() { stop(); }),
        sender(protocol, *outgoingQueue, [this]() { stop(); }),
        clientId(client_id),
        onDisconnect(std::move(on_disconnect)) {}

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

    GameLoop* gameLoop = receiver.getGameLoop();
    if (gameLoop) {
        gameLoop->onPlayerDisconnected(clientId);
    }
    lobby.removePlayer(clientId);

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

bool ClientConnection::is_alive() const { return receiver.is_alive() && sender.is_alive(); }

ClientConnection::~ClientConnection() {
    stop();
    join();
    protocol.close();
}
