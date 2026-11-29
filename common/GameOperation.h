#ifndef GAME_OPERATION_H
#define GAME_OPERATION_H
#include <cstdint>

enum class GameOperation : uint8_t {
    // Movimiento e inventario
    MOVE = 0x10,
    SELECT_SLOT = 0x11,
    DROP_ITEM = 0x12,
    PLACE_DECORATION = 0x13,
    INTERACT_CHEST = 0x14,
    INTERACT_NPC = 0x15,
    FACE_DIRECTION = 0x16,
    RESPAWN = 0x17,
    MOVE_DECORATION = 0x18,
    PICKUP_OBJECT = 0x19,
    ROTATE_OBJECT = 0x1A,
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
    // 0x35 y 0x36 quedaron libres: el comercio de animales no tiene opcode propio, se hace
    // escribiendo /comprar o /vender en el chat con Marnie (ver NpcInteractionService).

    // Centro comunitario
    DONATE_BUNDLE_ITEM = 0x40,
    DONATE_MONEY = 0x41,
    ACCEPT_END_DAY = 0x42,
    SLEEP = 0x43,

    // Cheats
    CHEAT_CODE = 0x90
};
#endif
