#include "Sender.h"

Sender::Sender(Socket& peer, Queue<Snapshot>& snapshotsQueue):
        peer(peer), SnapshotsQueue(snapshotsQueue) {}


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

void Sender::stop() { Thread::stop(); }
