#ifndef SENDER_H
#define SENDER_H

#include "common/networking/socket.h"
#include "common/queue.h"
#include "common/snapshots/Snapshot.h"
#include "common/thread.h"
#include "server/network/SenderMessages/OutGoingMessages.h"
#include "server/protocol/ServerProtocol.h"

class Sender: public Thread {
private:
    ServerProtocol& protocol;
    OutgoingQueue& outgoingQueue;
    void sendMessage();

public:
    Sender(ServerProtocol& protocol, OutgoingQueue& outgoingQueue);

    void run() override;
};

#endif
