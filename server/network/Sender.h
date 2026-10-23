#ifndef SENDER_H
#define SENDER_H

#include "common/networking/socket.h"
#include "common/queue.h"
#include "common/thread.h"
#include "common/snapshots/Snapshot.h"

class Sender: public Thread {
private:
    Socket& peer;
    Queue<Snapshot>& snapshotsQueue;
    void send_snapshot();

public:
    Sender(Socket& peer, Queue<Snapshot>& snapshotsQueue);

    void run() override;
};

#endif