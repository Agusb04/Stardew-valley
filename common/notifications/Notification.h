#ifndef NOTIFICATION_H
#define NOTIFICATION_H

#include <cstdint>

#include "common/constants/model/MapZone.h"
#include "common/constants/model/NotificationType.h"
#include "common/constants/model/Position.h"

// Evento de juego que el servidor envia al cliente (agua, leche, huevos, etc.).
// Lleva la zona y el nivel de mazmorra donde ocurre (por defecto, la granja) para que solo lo
// reciban los jugadores que están ahí.
struct Notification {
    NotificationType type{NotificationType::WATER_NEEDED};
    Position position{0.0f, 0.0f};
    uint8_t quantity{0};
    MapZone zone{MapZone::FARM};
    uint8_t dungeonLevel{0};

    Notification() = default;
    Notification(NotificationType type, Position position, uint8_t quantity,
                 MapZone zone = MapZone::FARM, uint8_t dungeonLevel = 0):
            type(type),
            position(position),
            quantity(quantity),
            zone(zone),
            dungeonLevel(dungeonLevel) {}
};

#endif  // NOTIFICATION_H
