#include "ClientConnection.h"

#include <utility>

#include "server/lobby/Lobby.h"
#include "server/lobby/commands/LobbyCommandFactory.h"

namespace {
constexpr unsigned int OUTGOING_QUEUE_CAPACITY = 256;
}

ClientConnection::ClientConnection(Socket&& socket, const GameCommandFactory& game_factory,
                                   const LobbyCommandFactory& lobby_command_factory, Lobby& lobby,
                                   uint16_t client_id):
        protocol(std::move(socket)),
        outgoingQueue(std::make_shared<OutgoingQueue>(OUTGOING_QUEUE_CAPACITY)),
        lobby(lobby),
        receiver(protocol, outgoingQueue, game_factory, lobby_command_factory, lobby, client_id,
                 [this]() { stop(); }),
        sender(protocol, outgoingQueue, [this]() { stop(); }),
        clientId(client_id) {}

void ClientConnection::start() {
    receiver.start();
    sender.start();
}

void ClientConnection::stop() {
    if (stopped.exchange(true)) {
        return;
    }
    receiver.stop();
    sender.stop();

    lobby.disconnectPlayer(clientId);

    outgoingQueue->close();  
    try {
        protocol.shutdown(); 
    } catch (const std::exception&) {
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
