#ifndef CHEAT_CODE_H
#define CHEAT_CODE_H

#include <cstdint>

// Identificadores de cheat enviados en la operación CHEAT_CODE.
enum class CheatCode : uint8_t {
    SET_HEALTH = 0x01,
    SET_ENERGY = 0x02,
    ADD_GOLD = 0x03,
    COMPLETE_BUNDLE = 0x04,
    COMPLETE_ALL_BUNDLES = 0x05,
    NEXT_DUNGEON_LEVEL = 0x06,
    CARE_ALL_CROPS = 0x07,
    CARE_ALL_ANIMALS = 0x08
};

#endif  // CHEAT_CODE_H
