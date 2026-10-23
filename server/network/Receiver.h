#ifndef RECEIVER_H
#define RECEIVER_H

#include <cstdint>
#include <memory>

#include "common/commands/GameCommand.h"
#include "common/commands/GameCommandFactory.h"
#include "common/networking/socket.h"
#include "common/protocolo/protocol.h"
#include "common/queue.h"
#include "common/thread.h"

class Receiver: public Thread {
private:
    Queue<std::unique_ptr<GameCommand>>& command_queue;
    const GameCommandFactory& factory;
    uint16_t client_id;
    ServerProtocol protocol;

public:
    Receiver(Socket& socket, Queue<std::unique_ptr<GameCommand>>& command_queue,
             const GameCommandFactory& factory, uint16_t client_id);
    void run() override;
};

#endif