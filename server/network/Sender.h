#ifndef SENDER_H
#define SENDER_H

#include "common/networking/socket.h"
#include "common/queue.h"
#include "common/thread.h"

class Sender: public Thread {
private:
    Socket& peer;
    Queue<Snapshot>& SnapshotsQueue;
    void send_snapshot();

public:
    Sender(Socket& peer, Queue<Snapshot>& snapshotsQueue);

    void run() override;
    void stop() override;

    ~Sender();
};

#endif