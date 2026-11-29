#ifndef NOTIFICATION_TYPE_H
#define NOTIFICATION_TYPE_H

#include <cstdint>

enum class NotificationType : uint8_t {
    WATER_NEEDED,
    MILK_READY,
    EGGS_READY,
    BLOOD,  // sangre en el suelo: revive a los vampiros muertos cercanos
};

#endif  // NOTIFICATION_TYPE_H
