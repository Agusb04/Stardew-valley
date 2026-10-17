#ifndef OPERATION_H
#define OPERATION_H

#include <cstdint>

enum class Operation : uint8_t {
    // Lobby
    JOIN_GAME = 0x01,
    CREATE_GAME = 0x02,
    LIST_GAMES = 0x03,
    CONVERT_TO_MULTIPLAYER = 0x04,
    QUIT_GAME = 0x05,

    // Movimiento e inventario
    MOVE = 0x10,
    SELECT_SLOT = 0x11,
    DROP_ITEM = 0x12,
    PLACE_DECORATION = 0x13,
    INTERACT_CHEST = 0x14,

    // Acciones
    USE_TOOL = 0x20,
    PLANT_CROP = 0x21,
    HARVEST_CROP = 0x22,
    ATTACK = 0x23,
    COLLECT_ANIMAL_PRODUCT = 0x24,

    // Chat y social
    CHAT_COMMAND = 0x30,
    CHAT_BROADCAST = 0x31,
    CHAT_PRIVATE = 0x32,
    GIVE_GIFT = 0x33,
    RESPOND_GIFT = 0x34,
    BUY_ANIMAL = 0x35,
    SELL_ANIMAL = 0x36,

    // Centro comunitario y día
    DONATE_BUNDLE_ITEM = 0x40,
    DONATE_MONEY = 0x41,
    ACCEPT_END_DAY = 0x42,

    // Cheats
    CHEAT_CODE = 0x90,

    // Servidor → Cliente
    GAME_STATE_SNAP = 0xA0,
    END_DAY_OK = 0xA1,
    DAY_ENDED = 0xA2
};

#endif