#ifndef ITEM_ID_H
#define ITEM_ID_H

#include <cstdint>

enum class ItemId : uint16_t {
    PICKAXE = 1,
    SHOVEL = 2,
    WATERING_CAN = 3,
    SWORD = 4,
    BED = 5,

    COAL = 101,
    LAPIS = 102,
    SILVER = 103,
    GOLD = 104,

    STRAWBERRY = 201,
    GREEN_ONION = 202,
    POTATO = 203,
    PUMPKIN = 204,

    STRAWBERRY_SEED = 301,
    GREEN_ONION_SEED = 302,
    POTATO_SEED = 303,
    PUMPKIN_SEED = 304,

    MILK = 401,
    EGG = 402,
    COW = 403,
    CHICKEN = 404,

    CHEST = 501,
};

#endif
