#ifndef NOTIFICATION_TYPE_H
#define NOTIFICATION_TYPE_H

#include <cstdint>

enum class NotificationType : uint8_t {
    WATER_NEEDED,
    MILK_READY,
    EGGS_READY,
};

#endif  // NOTIFICATION_TYPE_H
