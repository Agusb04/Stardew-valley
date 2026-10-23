#ifndef RECEIVER_H
#define RECEIVER_H

#include "common/commands/GameCommand.h"
#include "common/commands/GameCommandFactory.h"
#include "common/networking/socket.h"
#include "common/queue.h"
#include "common/thread.h"

class Receiver: public Thread {
private:
    Socket& socket;
    Queue<std::unique_ptr<Command>>& command_queue;
    CommandFactory& factory;

public:
    Receiver(Socket& socket, Queue<std::unique_ptr<Command>>& command_queue,
             CommandFactory& factory);
    void run() override;

    ~Receiver();
};

#endif
