#ifndef SERVER_CONNECTION_H
#define SERVER_CONNECTION_H

#include <QObject>
#include <QString>
#include <QTimer>
#include <string>
#include <vector>

#include "client/network/NetworkClient.h"
#include "client/network/ServerMessage.h"
#include "common/constants/model/CharacterAppearance.h"

// Puente entre NetworkClient (hilos, sin Qt) y la UI: consulta los mensajes
// del servidor desde el hilo de Qt y los reemite como señales.
class ServerConnection: public QObject {
    Q_OBJECT

public:
    // Lanza std::exception si no puede conectarse.
    ServerConnection(const std::string& host, const std::string& service,
                     QObject* parent = nullptr);

    void listGames();
    void convertToMultiplayer();
    void quitGame();
    void createGame(const std::string& gameName, const std::string& playerName, uint8_t maxPlayers,
                    const CharacterAppearance& appearance = {},
                    const std::string& mapId = "default");
    void joinGame(const std::string& inviteCode, const std::string& playerName,
                  const std::string& sessionToken = {}, const CharacterAppearance& appearance = {});

signals:
    void lobbyResponse(const LobbyResponseMsg& response);
    void snapshotReceived(const Snapshot& snapshot);
    void notificationsReceived(const std::vector<Notification>& notifications);
    void chatReceived(const ChatDTO& chat);
    void giftOfferReceived(const GiftOfferDTO& offer);
    void giftResultReceived(const GiftResultDTO& result);
    void endDayOkReceived();
    void dayEndedReceived(uint16_t dayNumber);
    void connectionLost(const QString& reason);

private slots:
    void poll();

private:
    void dispatch(const ServerMessage& message);

    NetworkClient client;
    QTimer pollTimer;
};

#endif  // SERVER_CONNECTION_H
