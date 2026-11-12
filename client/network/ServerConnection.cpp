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
                                  uint8_t maxPlayers) {
    client.createGame(gameName, playerName, maxPlayers);
}

void ServerConnection::joinGame(const std::string& inviteCode, const std::string& playerName,
                                const std::string& sessionToken) {
    client.joinGame(inviteCode, playerName, sessionToken);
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
                } else if constexpr (std::is_same_v<T, ConnectionClosedMsg>) {
                    emit connectionLost(QString::fromStdString(msg.reason));
                }
            },
            message);
}
