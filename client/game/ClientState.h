#ifndef CLIENT_STATE_H
#define CLIENT_STATE_H
#include <chrono>
#include <cstdint>
#include <optional>
#include <vector>

#include "common/constants/model/Direction.h"
#include "common/notifications/Notification.h"
#include "common/snapshots/Snapshot.h"
class ClientState {
private:
    Snapshot snapshot_;
    std::optional<uint16_t> ownPlayerId_;
    bool hasSnapshot_ = false;
    std::vector<Notification> alerts_;
    std::chrono::steady_clock::time_point alertsExpiry_{};

public:
    ClientState() = default;
    ~ClientState() = default;
    void apply(const Snapshot& s);
    void setOwnPlayerId(std::optional<uint16_t>);
    void applyNotifications(const std::vector<Notification>& notifications);
    void reset();
    const Snapshot& current() const;
    // Los avisos caducan solos: el servidor solo envía lotes no vacíos, entonces sin expiración
    // el último lote quedaría dibujado para siempre.
    const std::vector<Notification>& alerts() const;
    const PlayerDTO* ownPlayer() const;
    const EntityDTO* entityAt(uint16_t x, uint16_t y) const;
    // El animal cuyo sprite cubre esa celda (la vaca ocupa 2x2 celdas, la gallina 1x1).
    const EntityDTO* animalAt(uint16_t x, uint16_t y) const;
    // Otro jugador cuyo sprite cubre esa celda; excluye siempre al jugador local.
    const PlayerDTO* playerAt(uint16_t x, uint16_t y) const;
    const ItemDTO* itemInSlot(uint8_t slot) const;
    static Direction directionTo(const PlayerDTO& from, uint16_t tileX, uint16_t tileY);
    const GroundItemDTO* groundItemAt(uint16_t x, uint16_t y) const;
    const EntityDTO* entityById(uint16_t id) const;
};
#endif
