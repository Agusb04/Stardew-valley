#ifndef SNAPSHOT_MESSAGE_H
#define SNAPSHOT_MESSAGE_H

#include <cstdint>
#include <utility>

#include "OutGoingMessages.h"
#include "common/constants/ServerMessages/ServerMessageType.h"
#include "common/snapshots/Snapshot.h"

class SnapshotMessage final: public OutGoingMessage {
private:
    Snapshot snapshot;

public:
    explicit SnapshotMessage(Snapshot snapshot): snapshot(std::move(snapshot)) {}

    void send(ServerProtocol& protocol) const override {
        protocol.sendByte(static_cast<uint8_t>(ServerMessageType::SNAPSHOT));
        protocol.sendSnapshot(snapshot);
    }
};

#endif
