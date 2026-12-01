#ifndef GROUND_ITEM_DTO_H
#define GROUND_ITEM_DTO_H

#include <cstdint>

#include "ItemDTO.h"

struct GroundItemDTO {
    ItemDTO item;
    uint16_t x{0};
    uint16_t y{0};
    uint8_t zone{0};
    uint8_t dungeonLevel{0};
};

#endif  // GROUND_ITEM_DTO_H
