#ifndef SENDER_H
#define SENDER_H

#include "common/networking/socket.h"
#include "common/queue.h"
#include "common/thread.h"
#include "common/snapshots/Snapshot.h"
#include "server/network/SenderMessages/OutgoingMessage.h"

class Sender: public Thread {
private:
    ServerProtocol& protocol;
    OutgoingQueue outgoingQueue;
    void send_message();

public:
    Sender(ServerProtocol& protocol, OutgoingQueue outgoingQueue):
            protocol(protocol), outgoingQueue(std::move(outgoingQueue)) {};

    void run() override;
};

#endif