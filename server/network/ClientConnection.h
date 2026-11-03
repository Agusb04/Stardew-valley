#ifndef CONNECTION_H
#define CONNECTION_H

#include <atomic>
#include <cstdint>
#include <functional>
#include <memory>

#include "Receiver.h"
#include "Sender.h"
#include "common/commands/GameCommand.h"
#include "common/commands/GameCommandFactory.h"
#include "common/networking/socket.h"
#include "common/queue.h"
#include "sys/socket.h"

class ClientRegistry;
class Lobby;
class LobbyCommandFactory;

class ClientConnection {
private:
    ServerProtocol protocol;
    std::shared_ptr<OutgoingQueue> outgoingQueue;
    ClientRegistry& clientRegistry;

    Receiver receiver;
    Sender sender;
    std::atomic<bool> stopped{false};
    uint16_t clientId;
    std::function<void(uint16_t)> onDisconnect;

public:
    ClientConnection(Socket&& socket, Queue<std::unique_ptr<GameCommand>>& command_queue,
                     const GameCommandFactory& game_factory,
                     const LobbyCommandFactory& lobby_command_factory, Lobby& lobby,
                     ClientRegistry& client_registry, uint16_t client_id,
                     std::function<void(uint16_t)> on_disconnect = {});

    ClientConnection(const ClientConnection&) = delete;
    ClientConnection& operator=(const ClientConnection&) = delete;

    void start();
    void stop();
    void join();
    bool is_alive() const;

    ~ClientConnection();
};
#endif
