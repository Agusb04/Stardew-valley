#ifndef CONNECTION_H
#define CONNECTION_H

#include "common/networking/socket.h"
#include "common/queue.h"
#include "network/Receiver.h"

#include "Sender.h"

class ClientConnection {
private:
    Socket socket;
    Queue<Snapshot> snapshotsQueue;

    Receiver receiver;
    Sender sender;

public:
    ClientConnection(Socket&& socket, Queue<std::unique_ptr<Command>>& command_queue,
                     CommandFactory& factory);

    ClientConnection(const ClientConnection&) = delete;
    ClientConnection& operator=(const ClientConnection&) = delete;

    void start();
    void stop();
    void join();

    ~ClientConnection();
};
#endif;