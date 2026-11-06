#ifndef NOTIFICATION_H
#define NOTIFICATION_H

#include <cstdint>

#include "common/constants/model/NotificationType.h"
#include "common/constants/model/Position.h"

// Evento de juego que el servidor envia al cliente (agua, leche, huevos, etc.).
struct Notification {
    NotificationType type{NotificationType::WATER_NEEDED};
    Position position{0.0f, 0.0f};
    uint8_t quantity{0};
};

#endif  // NOTIFICATION_H
