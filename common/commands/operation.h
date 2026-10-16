#include <cstdint>

enum class Operation : uint8_t {
    // Operaciones de las partidas
    JOIN_GAME = 0x01,
    CREATE_GAME = 0x02,
    LIST_GAMES = 0x03,
    CONVERT_TO_MULTIPLAYER = 0x04,

    // Operaciones de los jugadores
    MOVE = 0x05,
    USE_TOOL = 0x06,
    INTERACT_WITH_OBJECT = 0x07,

    // Operaciones de comercio y chat
    CHAT_COMMAND    = 0x20, 
    CHAT_BROADCAST  = 0x21,
    CHAT_PRIVATE    = 0x22,
    GIVE_GIFT       = 0x23,


    CHEAT_CODE = 0x90,

    // Snapshots de renderizado
    GAME_STATE_SNAP = 0xA0,
    END_DAY_OK      = 0xA1,
    DAY_ENDED       = 0xA2

};