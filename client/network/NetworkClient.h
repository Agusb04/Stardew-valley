#ifndef NETWORK_CLIENT_H
#define NETWORK_CLIENT_H

#include <atomic>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <utility>

#include "client/network/ClientProtocol.h"
#include "client/network/ServerMessage.h"
#include "common/constants/model/CharacterAppearance.h"
#include "common/queue.h"
#include "common/thread.h"

// Conexión del cliente con el servidor: un hilo emisor y un hilo receptor.
// No depende de Qt: la UI consulta los mensajes con tryPopMessage().
class NetworkClient {
public:
    using Request = std::function<void(ClientProtocol&)>;

private:
    class Sender;
    class Receiver;

    ClientProtocol protocol;
    Queue<Request> outgoing;
    Queue<ServerMessage> incoming;
    std::atomic<bool> stopped{false};
    std::unique_ptr<Sender> sender;
    std::unique_ptr<Receiver> receiver;

    void shutdownConnection();
    void notifyConnectionLost(const std::string& reason);

public:
    // Lanza si no puede conectarse.
    NetworkClient(const std::string& host, const std::string& service);
    ~NetworkClient();

    NetworkClient(const NetworkClient&) = delete;
    NetworkClient& operator=(const NetworkClient&) = delete;

    void listGames();
    void listSavedGames();
    void convertToMultiplayer(uint8_t maxPlayers);
    void quitGame();
    void createGame(const std::string& gameName, const std::string& playerName, uint8_t maxPlayers,
                    const CharacterAppearance& appearance = {},
                    const std::string& mapId = "default", bool cheatsEnabled = true);
    void joinGame(const std::string& inviteCode, const std::string& playerName,
                  const std::string& sessionToken = {}, const CharacterAppearance& appearance = {});

    // Encola un pedido arbitrario (lo ejecuta el hilo emisor).
    void send(Request request);

    // No bloqueante. Devuelve std::nullopt si no hay mensajes pendientes.
    std::optional<ServerMessage> tryPopMessage();

    // Pedidos de juego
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
};

#endif  // NETWORK_CLIENT_H
