#ifndef CONNECTION_H
#define CONNECTION_H

#include <atomic>
#include <cstdint>
#include <memory>

#include "Receiver.h"
#include "Sender.h"
#include "common/commands/GameCommand.h"
#include "common/commands/GameCommandFactory.h"
#include "common/networking/socket.h"
#include "common/queue.h"
#include "sys/socket.h"

class ClientConnection {
private:
    ServerProtocol protocol;
    OutgoingQueue outgoingQueue;

    Receiver receiver;
    Sender sender;
    std::atomic<bool> stopped{false};

public:
    ClientConnection(Socket&& socket, Queue<std::unique_ptr<GameCommand>>& command_queue,
                     const GameCommandFactory& factory, uint16_t client_id);

    ClientConnection(const ClientConnection&) = delete;
    ClientConnection& operator=(const ClientConnection&) = delete;

    void start();
    void stop();
    void join();
    bool is_alive() const;

    ~ClientConnection();
};
#endif
