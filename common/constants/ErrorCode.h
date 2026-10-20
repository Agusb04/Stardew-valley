#ifndef ERROR_CODE_H
#define ERROR_CODE_H
#include <cstdint>
enum class ErrorCode : uint8_t {
    OK = 0x00,
    GAME_NOT_FOUND = 0x01,
    GAME_FULL = 0x02,
    PLAYER_NOT_FOUND = 0x03,
    INVALID_OPERATION = 0x04,
    GAME_CREATION_FAILED = 0x05
};
#endif
