#ifndef OUTGOING_MESSAGES_H
#define OUTGOING_MESSAGES_H

#ifndef OUTGOING_MESSAGE_H
#define OUTGOING_MESSAGE_H

#include <memory>

#include "common/protocolo/ServerProtocol.h"  
#include "common/queue.h"

class OutgoingMessage {
public:
    virtual void send(ServerProtocol& protocol) const = 0;
    virtual ~OutgoingMessage() = default;
};

using OutgoingQueue = Queue<std::unique_ptr<OutgoingMessage>>;

#endif
