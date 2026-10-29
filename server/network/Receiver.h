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
#include "server/protocol/ServerProtocol.h"

class Receiver: public Thread {
private:
    Queue<std::unique_ptr<GameCommand>>& commandQueue;
    const GameCommandFactory& factory;
    uint16_t clientId;
    ServerProtocol& protocol;

public:
    Receiver(ServerProtocol& protocol, Queue<std::unique_ptr<GameCommand>>& commandQueue,
             const GameCommandFactory& factory, uint16_t clientId);
    void run() override;
};

#endif
