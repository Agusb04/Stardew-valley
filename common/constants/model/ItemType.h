#ifndef ITEM_TYPE_H
#define ITEM_TYPE_H
#include <cstdint>

enum class ItemType : uint8_t {
    TOOL_PICKAXE,
    TOOL_WATERING_CAN,
    TOOL_SHOVEL,
    TOOL_SWORD,
    SEED,
    CROP,
    MINERAL,
    WOOD,
    STONE,
    ANIMAL,
    ANIMAL_PRODUCT,
    DECORATION,
    CHEST,
    BED
};
#endif
