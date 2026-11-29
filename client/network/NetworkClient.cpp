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
void NetworkClient::listSavedGames() {
    send([](ClientProtocol& protocol) { protocol.sendListSavedGames(); });
}

void NetworkClient::convertToMultiplayer(uint8_t maxPlayers) {
    send([maxPlayers](ClientProtocol& protocol) { protocol.sendConvertToMultiplayer(maxPlayers); });
}

void NetworkClient::quitGame() {
    send([](ClientProtocol& protocol) { protocol.sendQuitGame(); });
}

void NetworkClient::createGame(const std::string& gameName, const std::string& playerName,
                               uint8_t maxPlayers, const CharacterAppearance& appearance,
                               const std::string& mapId, bool cheatsEnabled) {
    send([=](ClientProtocol& protocol) {
        protocol.sendCreateGame(gameName, playerName, maxPlayers, appearance, mapId, cheatsEnabled);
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
void NetworkClient::move(uint8_t direction, bool running) {
    send([direction, running](ClientProtocol& protocol) {
        protocol.sendMoveCommand(direction, running);
    });
}
void NetworkClient::face(uint8_t direction) {
    send([direction](ClientProtocol& protocol) { protocol.sendFaceDirection(direction); });
}
void NetworkClient::respawn() {
    send([](ClientProtocol& protocol) { protocol.sendRespawn(); });
}
void NetworkClient::dropItem(uint8_t slot, uint8_t quantity) {
    send([slot, quantity](ClientProtocol& protocol) { protocol.sendDropItem(slot, quantity); });
}
void NetworkClient::placeDecoration(uint8_t slot, uint32_t x, uint32_t y) {
    send([slot, x, y](ClientProtocol& protocol) { protocol.sendPlaceDecoration(slot, x, y); });
}
void NetworkClient::moveDecoration(uint16_t objectId, uint8_t objectType, uint32_t x, uint32_t y) {
    send([objectId, objectType, x, y](ClientProtocol& protocol) {
        protocol.sendMoveDecoration(objectId, objectType, x, y);
    });
}
void NetworkClient::rotateObject(uint16_t objectId) {
    send([objectId](ClientProtocol& protocol) { protocol.sendRotateObject(objectId); });
}
void NetworkClient::pickupObject(uint16_t objectId, uint8_t objectType) {
    send([objectId, objectType](ClientProtocol& protocol) {
        protocol.sendPickupObject(objectId, objectType);
    });
}
void NetworkClient::interactChest(uint16_t chestId, uint8_t playerSlot, uint8_t chestSlot,
                                  uint8_t quantity, uint8_t action) {
    send([chestId, playerSlot, chestSlot, quantity, action](ClientProtocol& protocol) {
        protocol.sendInteractChest(chestId, playerSlot, chestSlot, quantity, action);
    });
}
void NetworkClient::cheat(uint8_t code, uint8_t bundle, int32_t amount) {
    send([code, bundle, amount](ClientProtocol& protocol) {
        protocol.sendCheat(code, bundle, amount);
    });
}
void NetworkClient::selectSlot(uint8_t slot) {
    send([slot](ClientProtocol& protocol) { protocol.sendSelectSlot(slot); });
}

void NetworkClient::interactNpc(uint8_t poi) {
    send([poi](ClientProtocol& protocol) { protocol.sendInteractNPC(poi); });
}

void NetworkClient::useTool(uint8_t toolId) {
    send([toolId](ClientProtocol& protocol) { protocol.sendUseTool(toolId); });
}

void NetworkClient::plantCrop(uint8_t cropId) {
    send([cropId](ClientProtocol& protocol) { protocol.sendPlantCrop(cropId); });
}

void NetworkClient::harvestCrop() {
    send([](ClientProtocol& protocol) { protocol.sendHarvestCrop(); });
}

void NetworkClient::attack(uint8_t direction) {
    send([direction](ClientProtocol& protocol) { protocol.sendAttack(direction); });
}

void NetworkClient::collectAnimalProduct() {
    send([](ClientProtocol& protocol) { protocol.sendCollectAnimalProduct(); });
}

void NetworkClient::chatCommand(const std::string& command) {
    send([command](ClientProtocol& protocol) { protocol.sendChatCommand(command); });
}

void NetworkClient::chatBroadcast(const std::string& message) {
    send([message](ClientProtocol& protocol) { protocol.sendChatBroadcast(message); });
}

void NetworkClient::chatPrivate(const std::string& recipientName, const std::string& message) {
    send([recipientName, message](ClientProtocol& protocol) {
        protocol.sendChatPrivate(recipientName, message);
    });
}

void NetworkClient::giveGift(uint16_t recipientId, uint8_t slot, uint8_t quantity) {
    send([recipientId, slot, quantity](ClientProtocol& protocol) {
        protocol.sendGiveGift(recipientId, slot, quantity);
    });
}

void NetworkClient::respondGift(uint32_t giftId, bool accept) {
    send([giftId, accept](ClientProtocol& protocol) { protocol.sendRespondGift(giftId, accept); });
}

void NetworkClient::donateBundleItem(uint8_t bundleId, uint8_t slot, uint8_t quantity) {
    send([bundleId, slot, quantity](ClientProtocol& protocol) {
        protocol.sendDonateBundleItem(bundleId, slot, quantity);
    });
}

void NetworkClient::donateMoney(uint32_t amount) {
    send([amount](ClientProtocol& protocol) { protocol.sendDonateMoney(amount); });
}

void NetworkClient::sleep(bool sleeping) {
    send([sleeping](ClientProtocol& protocol) { protocol.sendSleep(sleeping); });
}

void NetworkClient::acceptEndDay() {
    send([](ClientProtocol& protocol) { protocol.sendAcceptEndDay(); });
}
