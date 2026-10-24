#ifndef OUTGOING_MESSAGES_H
#define OUTGOING_MESSAGES_H

#include <memory>

#include "common/queue.h"
#include "server/protocol/ServerProtocol.h"

class OutGoingMessage {
public:
    virtual void send(ServerProtocol& protocol) const = 0;
    virtual ~OutGoingMessage() = default;
};

using OutgoingQueue = Queue<std::unique_ptr<OutGoingMessage>>;

#endif
