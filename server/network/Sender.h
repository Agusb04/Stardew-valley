#ifndef SENDER_H
#define SENDER_H

#include <functional>
#include <memory>

#include "common/networking/socket.h"
#include "common/queue.h"
#include "common/snapshots/Snapshot.h"
#include "common/thread.h"
#include "server/network/SenderMessages/OutGoingMessages.h"
#include "server/protocol/ServerProtocol.h"

class Sender: public Thread {
private:
    ServerProtocol& protocol;
    std::shared_ptr<OutgoingQueue> outgoingQueue;
    std::function<void()> onFinished;
    void sendMessage();

public:
    Sender(ServerProtocol& protocol, std::shared_ptr<OutgoingQueue> outgoingQueue,
           std::function<void()> onFinished);

    void run() override;
};

#endif
