#ifndef NETWORK_CLIENT_H
#define NETWORK_CLIENT_H

#include <atomic>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <string>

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
    void convertToMultiplayer();
    void quitGame();
    void createGame(const std::string& gameName, const std::string& playerName, uint8_t maxPlayers,
                    const CharacterAppearance& appearance = {},
                    const std::string& mapId = "default");
    void joinGame(const std::string& inviteCode, const std::string& playerName,
                  const std::string& sessionToken = {}, const CharacterAppearance& appearance = {});

    // Encola un pedido arbitrario (lo ejecuta el hilo emisor).
    void send(Request request);

    // No bloqueante. Devuelve std::nullopt si no hay mensajes pendientes.
    std::optional<ServerMessage> tryPopMessage();
};

#endif  // NETWORK_CLIENT_H
