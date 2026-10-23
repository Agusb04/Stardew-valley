#include "Sender.h"

#include <iostream>

Sender::Sender(Socket& peer, Queue<Snapshot>& snapshotsQueue):
        peer(peer), snapshotsQueue(snapshotsQueue) {}

void Sender::send_snapshot() {
    Snapshot snapshot = snapshotsQueue.pop();  // bloquea; lanza ClosedQueue al cerrarse
    // TODO: serializar y enviar `snapshot` por `peer`
}

void Sender::run() {
    while (should_keep_running()) {
        try {
            send_snapshot();
        } catch (const ClosedQueue& e) {
            std::cerr << "Snapshots queue is closed. Stopping sender." << std::endl;
            break;
        } catch (const std::exception& e) {
            std::cerr << "Error sending snapshot: " << e.what() << std::endl;
            break;
        }
    }
}