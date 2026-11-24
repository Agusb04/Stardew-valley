#ifndef GAME_RESULT_CODE_H
#define GAME_RESULT_CODE_H
#include <cstdint>

enum class GameResultCode : uint8_t {
    OK = 0x00,
    GAME_NOT_FOUND = 0x01,
    GAME_FULL = 0x02,
    PLAYER_NOT_FOUND = 0x03,
    INVALID_OPERATION = 0x04,
    GAME_CREATION_FAILED = 0x05,
    INVALID_SESSION = 0x06,
    INVALID_INVITE_CODE = 0x07,
    INVALID_MAP = 0x08  // el mundo pedido no existe o no es jugable
};
#endif
