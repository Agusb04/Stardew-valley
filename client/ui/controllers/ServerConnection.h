#ifndef SERVER_CONNECTION_H
#define SERVER_CONNECTION_H

#include <QObject>
#include <QString>
#include <QTimer>
#include <cstdint>
#include <string>
#include <utility>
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
    void listSavedGames();
    void convertToMultiplayer(uint8_t maxPlayers);
    void quitGame();
    void createGame(const std::string& gameName, const std::string& playerName, uint8_t maxPlayers,
                    const CharacterAppearance& appearance = {},
                    const std::string& mapId = "default", bool cheatsEnabled = true);
    void joinGame(const std::string& inviteCode, const std::string& playerName,
                  const std::string& sessionToken = {}, const CharacterAppearance& appearance = {});

    void move(uint8_t direction, bool running = false);
    void face(uint8_t direction);
    void respawn();
    void dropItem(uint8_t slot, uint8_t quantity);
    void placeDecoration(uint8_t slot, uint32_t x, uint32_t y);
    void moveDecoration(uint16_t objectId, uint8_t objectType, uint32_t x, uint32_t y);
    void rotateObject(uint16_t objectId);
    void pickupObject(uint16_t objectId, uint8_t objectType);
    void interactChest(uint16_t chestId, uint8_t playerSlot, uint8_t chestSlot, uint8_t quantity,
                       uint8_t action);
    void cheat(uint8_t code, uint8_t bundle, int32_t amount);
    void selectSlot(uint8_t slot);
    void interactNpc(uint8_t poi);
    void useTool(uint8_t toolId);
    void plantCrop(uint8_t cropId);
    void harvestCrop();
    void attack(uint8_t direction);
    void collectAnimalProduct();
    void chatCommand(const std::string& command);
    void chatBroadcast(const std::string& message);
    void chatPrivate(const std::string& recipientName, const std::string& message);
    void giveGift(uint16_t recipientId, uint8_t slot, uint8_t quantity);
    void respondGift(uint32_t giftId, bool accept);
    void donateBundleItem(uint8_t bundleId, uint8_t slot, uint8_t quantity);
    void donateMoney(uint32_t amount);
    void acceptEndDay();
    void sleep(bool sleeping);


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
