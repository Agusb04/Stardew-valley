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
    CHAIR = 502,
    CRATE = 503,
    BARREL = 504,
    WELL = 505,
    PAINTING = 506,
    STATUE = 507,
    BOX = 508,
    SWORD_BARREL = 509,
    WATER_BARREL = 510,
    FLOWERS = 511,
    TALL_FLOWERS = 512,
    LARGE_PAINTING = 513,
    BEAM = 514,
    FENCE = 515,

    // 516-543: muebles de la tienda de Robin. Los define common/map/FurnitureCatalog.
    FURNITURE_FIRST = 516,
    FURNITURE_LAST = 543,
};

#endif
