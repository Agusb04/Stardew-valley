#ifndef LOBBY_OPERATION_H
#define LOBBY_OPERATION_H
#include <cstdint>

enum class LobbyOperation : uint8_t {
    JOIN_GAME = 0x01,
    CREATE_GAME = 0x02,
    LIST_GAMES = 0x03,
    CONVERT_TO_MULTIPLAYER = 0x04,
    QUIT_GAME = 0x05,
    LIST_SAVED_GAMES = 0x06,
};
#endif
