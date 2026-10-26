#ifndef SERVER_MESSAGE_TYPE_H
#define SERVER_MESSAGE_TYPE_H

#include <cstdint>

enum class ServerMessageType : uint8_t {
    SNAPSHOT = 0x01,
    CHAT = 0x02,
};

#endif
