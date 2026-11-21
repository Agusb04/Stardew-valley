#include "client/network/ServerConnection.h"

#include <string>
#include <type_traits>
#include <variant>

namespace {
constexpr int POLL_INTERVAL_MS = 16;
}  // namespace

ServerConnection::ServerConnection(const std::string& host, const std::string& service,
                                   QObject* parent):
        QObject(parent), client(host, service) {
    connect(&pollTimer, &QTimer::timeout, this, &ServerConnection::poll);
    pollTimer.start(POLL_INTERVAL_MS);
}

void ServerConnection::listGames() { client.listGames(); }

void ServerConnection::convertToMultiplayer() { client.convertToMultiplayer(); }

void ServerConnection::quitGame() { client.quitGame(); }

void ServerConnection::createGame(const std::string& gameName, const std::string& playerName,
                                  uint8_t maxPlayers, const CharacterAppearance& appearance,
                                  const std::string& mapId) {
    client.createGame(gameName, playerName, maxPlayers, appearance, mapId);
}

void ServerConnection::joinGame(const std::string& inviteCode, const std::string& playerName,
                                const std::string& sessionToken,
                                const CharacterAppearance& appearance) {
    client.joinGame(inviteCode, playerName, sessionToken, appearance);
}

void ServerConnection::poll() {
    while (auto message = client.tryPopMessage()) {
        dispatch(*message);
    }
}

void ServerConnection::dispatch(const ServerMessage& message) {
    std::visit(
            [this](const auto& msg) {
                using T = std::decay_t<decltype(msg)>;
                if constexpr (std::is_same_v<T, LobbyResponseMsg>) {
                    emit lobbyResponse(msg);
                } else if constexpr (std::is_same_v<T, SnapshotMsg>) {
                    emit snapshotReceived(msg.snapshot);
                } else if constexpr (std::is_same_v<T, NotificationsMsg>) {
                    emit notificationsReceived(msg.notifications);
                } else if constexpr (std::is_same_v<T, ChatMsg>) {
                    emit chatReceived(msg.chat);
                } else if constexpr (std::is_same_v<T, GiftOfferMsg>) {
                    emit giftOfferReceived(msg.offer);
                } else if constexpr (std::is_same_v<T, GiftResultMsg>) {
                    emit giftResultReceived(msg.result);
                } else if constexpr (std::is_same_v<T, EndDayOkMsg>) {
                    emit endDayOkReceived();
                } else if constexpr (std::is_same_v<T, DayEndedMsg>) {
                    emit dayEndedReceived(msg.dayNumber);
                } else if constexpr (std::is_same_v<T, ConnectionClosedMsg>) {
                    emit connectionLost(QString::fromStdString(msg.reason));
                }
            },
            message);
}

void ServerConnection::move(uint8_t direction) { client.move(direction); }
void ServerConnection::selectSlot(uint8_t slot) { client.selectSlot(slot); }
void ServerConnection::interactNpc(uint8_t poi) { client.interactNpc(poi); }
void ServerConnection::useTool(uint8_t toolId) { client.useTool(toolId); }
void ServerConnection::plantCrop(uint8_t cropId) { client.plantCrop(cropId); }
void ServerConnection::harvestCrop() { client.harvestCrop(); }
void ServerConnection::attack(uint8_t direction) { client.attack(direction); }
void ServerConnection::collectAnimalProduct() { client.collectAnimalProduct(); }
void ServerConnection::chatCommand(const std::string& command) { client.chatCommand(command); }
void ServerConnection::chatBroadcast(const std::string& message) { client.chatBroadcast(message); }
void ServerConnection::chatPrivate(const std::string& recipientName, const std::string& message) {
    client.chatPrivate(recipientName, message);
}
void ServerConnection::giveGift(uint16_t recipientId, uint8_t slot, uint8_t quantity) {
    client.giveGift(recipientId, slot, quantity);
}
void ServerConnection::respondGift(uint32_t giftId, bool accept) {
    client.respondGift(giftId, accept);
}
void ServerConnection::donateBundleItem(uint8_t bundleId, uint8_t slot, uint8_t quantity) {
    client.donateBundleItem(bundleId, slot, quantity);
}
void ServerConnection::donateMoney(uint32_t amount) { client.donateMoney(amount); }
void ServerConnection::acceptEndDay() { client.acceptEndDay(); }
