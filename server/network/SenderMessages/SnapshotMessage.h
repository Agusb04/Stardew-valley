#ifndef SNAPSHOT_MESSAGE_H
#define SNAPSHOT_MESSAGE_H

#include <cstdint>
#include <utility>

#include "common/constants/ServerMessages/ServerMessageType.h"
#include "common/snapshots/Snapshot.h"
#include "server/network/OutgoingMessage.h"

class SnapshotMessage final: public OutgoingMessage {
private:
    Snapshot snapshot;

public:
    explicit SnapshotMessage(Snapshot snapshot): snapshot(std::move(snapshot)) {}

    void send(ServerProtocol& protocol) const override {
        protocol.send_byte(static_cast<uint8_t>(ServerMessageType::SNAPSHOT));
        // TODO: protocol.send_snapshot(snapshot);  (a implementar en ServerProtocol)
    }
};

#endif