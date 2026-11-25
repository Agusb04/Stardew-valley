#include "ClientState.h"

#include <algorithm>
#include <cstdlib>
#include <vector>

#include "common/constants/model/EntityType.h"
#include "common/snapshots/PositionScale.h"

void ClientState::apply(const Snapshot& s) {
    if (hasSnapshot_ && s.tickId <= snapshot_.tickId) {
        return;
    }
    snapshot_ = s;
    hasSnapshot_ = true;
}

void ClientState::reset() {
    snapshot_ = Snapshot{};
    hasSnapshot_ = false;
    ownPlayerId_.reset();
    alerts_.clear();
}

void ClientState::setOwnPlayerId(std::optional<uint16_t> id) { ownPlayerId_ = id; }

void ClientState::applyNotifications(const std::vector<Notification>& notifications) {
    alerts_ = notifications;
}

const std::vector<Notification>& ClientState::alerts() const { return alerts_; }

const Snapshot& ClientState::current() const { return snapshot_; }

const PlayerDTO* ClientState::ownPlayer() const {
    if (!ownPlayerId_.has_value()) {
        return nullptr;
    }
    const auto it =
            std::find_if(snapshot_.players.begin(), snapshot_.players.end(),
                         [this](const PlayerDTO& player) { return player.id == *ownPlayerId_; });
    return it == snapshot_.players.end() ? nullptr : &(*it);
}

const EntityDTO* ClientState::entityAt(uint16_t x, uint16_t y) const {
    const PlayerDTO* self = ownPlayer();
    if (self == nullptr) {
        return nullptr;
    }
    const auto matchesTile = [self, x, y](const EntityDTO& entity) {
        return entity.entityType != static_cast<uint8_t>(EntityType::PROJECTILE) &&
               entity.entityType != static_cast<uint8_t>(EntityType::DUNGEON_TRAP) &&
               entity.zone == self->zone && entity.dungeonLevel == self->dungeonLevel &&
               static_cast<uint16_t>(PositionScale::toCells(entity.x)) == x &&
               static_cast<uint16_t>(PositionScale::toCells(entity.y)) == y;
    };
    // Si un enemigo pasa por encima del cofre, el click derecho sigue pudiendo abrirlo.
    const auto treasure = std::find_if(
            snapshot_.entities.begin(), snapshot_.entities.end(),
            [&matchesTile](const EntityDTO& entity) {
                return entity.entityType == static_cast<uint8_t>(EntityType::DUNGEON_CHEST) &&
                       matchesTile(entity);
            });
    if (treasure != snapshot_.entities.end()) {
        return &(*treasure);
    }
    const auto it = std::find_if(snapshot_.entities.begin(), snapshot_.entities.end(), matchesTile);
    return it == snapshot_.entities.end() ? nullptr : &(*it);
}

const ItemDTO* ClientState::itemInSlot(uint8_t slot) const {
    const PlayerDTO* self = ownPlayer();
    if (self == nullptr) {
        return nullptr;
    }
    const auto it = std::find_if(self->inventory.begin(), self->inventory.end(),
                                 [slot](const ItemDTO& item) { return item.slot == slot; });
    return it == self->inventory.end() ? nullptr : &(*it);
}

Direction ClientState::directionTo(const PlayerDTO& from, uint16_t tileX, uint16_t tileY) {
    const int dx = static_cast<int>(tileX) - static_cast<int>(PositionScale::toCells(from.x));
    const int dy = static_cast<int>(tileY) - static_cast<int>(PositionScale::toCells(from.y));
    if (std::abs(dx) >= std::abs(dy)) {
        return dx < 0 ? Direction::LEFT : Direction::RIGHT;
    }
    return dy < 0 ? Direction::UP : Direction::DOWN;
}

const GroundItemDTO* ClientState::groundItemAt(uint16_t x, uint16_t y) const {
    const PlayerDTO* self = ownPlayer();
    if (self == nullptr) {
        return nullptr;
    }
    const auto it = std::find_if(
            snapshot_.items.begin(), snapshot_.items.end(),
            [self, x, y](const GroundItemDTO& item) {
                return item.zone == self->zone && item.dungeonLevel == self->dungeonLevel &&
                       static_cast<uint16_t>(PositionScale::toCells(item.x)) == x &&
                       static_cast<uint16_t>(PositionScale::toCells(item.y)) == y;
            });
    return it == snapshot_.items.end() ? nullptr : &(*it);
}

const EntityDTO* ClientState::entityById(uint16_t id) const {
    const auto it = std::find_if(snapshot_.entities.begin(), snapshot_.entities.end(),
                                 [id](const EntityDTO& entity) { return entity.id == id; });
    return it == snapshot_.entities.end() ? nullptr : &(*it);
}
