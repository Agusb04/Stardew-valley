#ifndef SERVER_OPERATION_H
#define SERVER_OPERATION_H
#include <cstdint>
enum class ServerOperation : uint8_t {
    GAME_STATE_SNAP = 0xA0,
    END_DAY_OK = 0xA1,
    DAY_ENDED = 0xA2,
    LOBBY_RESPONSE = 0xA3,
    NOTIFICATION = 0xA4,
    CHAT = 0xA5,
    GIFT_OFFER = 0xA6,
    GIFT_RESULT = 0xA7
};
#endif
