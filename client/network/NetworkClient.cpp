#include "client/network/NetworkClient.h"

#include <exception>
#include <string>
#include <utility>

namespace {

Socket connectTo(const std::string& host, const std::string& service) {
    return Socket(host.c_str(), service.c_str());
}

}  // namespace

class NetworkClient::Sender final: public Thread {
private:
    NetworkClient& owner;

public:
    explicit Sender(NetworkClient& owner): owner(owner) {}

    void run() override {
        try {
            while (should_keep_running()) {
                Request request = owner.outgoing.pop();  // bloquea; ClosedQueue al cerrar
                request(owner.protocol);
            }
        } catch (const ClosedQueue&) {
            return;  // cierre ordenado
        } catch (const std::exception& error) {
            owner.notifyConnectionLost(error.what());
        }
    }
};

class NetworkClient::Receiver final: public Thread {
private:
    NetworkClient& owner;

public:
    explicit Receiver(NetworkClient& owner): owner(owner) {}

    void run() override {
        try {
            while (should_keep_running()) {
                owner.incoming.push(owner.protocol.receiveMessage());
            }
        } catch (const ClosedQueue&) {
            return;  // cierre ordenado
        } catch (const std::exception& error) {
            owner.notifyConnectionLost(error.what());
        }
    }
};

NetworkClient::NetworkClient(const std::string& host, const std::string& service):
        protocol(connectTo(host, service)),
        sender(std::make_unique<Sender>(*this)),
        receiver(std::make_unique<Receiver>(*this)) {
    sender->start();
    receiver->start();
}

NetworkClient::~NetworkClient() {
    shutdownConnection();
    sender->join();
    receiver->join();
    protocol.close();
}

void NetworkClient::shutdownConnection() {
    if (stopped.exchange(true)) {
        return;
    }
    sender->stop();
    receiver->stop();
    outgoing.close();  // despierta al emisor bloqueado en pop()
    incoming.close();
    try {
        protocol.shutdown();  // despierta al receptor bloqueado en recv()
    } catch (const std::exception&) {
        // El servidor ya cerró el socket: no hay nada que despertar.
    }
}

void NetworkClient::notifyConnectionLost(const std::string& reason) {
    if (stopped.load()) {
        return;  // cierre pedido por nosotros, no es una pérdida de conexión
    }
    try {
        incoming.try_push(ServerMessage{ConnectionClosedMsg{reason}});
    } catch (const ClosedQueue&) {
        return;
    }
    // Libera al otro hilo si sigue bloqueado.
    try {
        protocol.shutdown();
    } catch (const std::exception&) {
        // el socket ya estaba cerrado
    }
}

void NetworkClient::send(Request request) {
    try {
        outgoing.push(std::move(request));
    } catch (const ClosedQueue&) {
        // conexión cerrada: el pedido se descarta
    }
}

void NetworkClient::listGames() {
    send([](ClientProtocol& protocol) { protocol.sendListGames(); });
}

void NetworkClient::convertToMultiplayer() {
    send([](ClientProtocol& protocol) { protocol.sendConvertToMultiplayer(); });
}

void NetworkClient::quitGame() {
    send([](ClientProtocol& protocol) { protocol.sendQuitGame(); });
}

void NetworkClient::createGame(const std::string& gameName, const std::string& playerName,
                               uint8_t maxPlayers, const CharacterAppearance& appearance,
                               const std::string& mapId) {
    send([=](ClientProtocol& protocol) {
        protocol.sendCreateGame(gameName, playerName, maxPlayers, appearance, mapId);
    });
}

void NetworkClient::joinGame(const std::string& inviteCode, const std::string& playerName,
                             const std::string& sessionToken,
                             const CharacterAppearance& appearance) {
    send([=](ClientProtocol& protocol) {
        protocol.sendJoinGame(inviteCode, playerName, sessionToken, appearance);
    });
}

std::optional<ServerMessage> NetworkClient::tryPopMessage() {
    ServerMessage message;
    try {
        if (!incoming.try_pop(message)) {
            return std::nullopt;
        }
    } catch (const ClosedQueue&) {
        return std::nullopt;
    }
    return message;
}
