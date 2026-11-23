#ifndef CLIENT_STATE_H
#define CLIENT_STATE_H
#include <cstdint>
#include <optional>

#include "common/constants/model/Direction.h"
#include "common/snapshots/Snapshot.h"
class ClientState {
private:
    Snapshot snapshot_;
    std::optional<uint16_t> ownPlayerId_;
    bool hasSnapshot_ = false;

public:
    ClientState() = default;
    ~ClientState() = default;
    void apply(const Snapshot& s);
    void setOwnPlayerId(std::optional<uint16_t>);
    void reset();
    const Snapshot& current() const;
    const PlayerDTO* ownPlayer() const;
    const EntityDTO* entityAt(uint16_t x, uint16_t y) const;
    const ItemDTO* itemInSlot(uint8_t slot) const;
    static Direction directionTo(const PlayerDTO& from, uint16_t tileX, uint16_t tileY);
    const GroundItemDTO* groundItemAt(uint16_t x, uint16_t y) const;
    const EntityDTO* entityById(uint16_t id) const;
};
#endif
