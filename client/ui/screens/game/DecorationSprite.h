#ifndef DECORATION_SPRITE_H
#define DECORATION_SPRITE_H

#include <cstdint>

#include "common/constants/model/ItemId.h"

namespace DecorationSprite {

// Las mismas imágenes se usan para el ícono del inventario y para el objeto colocado
// en el mundo; así una decoración comprada siempre se ve igual en ambos lugares.
inline const char* imagePath(uint16_t itemId) {
    switch (static_cast<ItemId>(itemId)) {
        case ItemId::CHEST:
            return "assets/Caverns/items and trap_animation/chest/chest_1.png";
        case ItemId::CHAIR:
            return "assets/Misc/spr_deco_chair_01.png";
        case ItemId::CRATE:
            return "assets/Misc/spr_deco_crate_01.png";
        case ItemId::BARREL:
            return "assets/Misc/spr_deco_barrel_closed.png";
        case ItemId::WELL:
            return "assets/Misc/spr_deco_well.png";
        case ItemId::PAINTING:
            return "assets/Misc/spr_deco_picture_01.png";
        case ItemId::STATUE:
            return "assets/Misc/statue.png";
        case ItemId::BOX:
            return "assets/Misc/spr_deco_crate_02.png";
        case ItemId::SWORD_BARREL:
            return "assets/Misc/spr_deco_barrel_swords.png";
        case ItemId::WATER_BARREL:
            return "assets/Misc/spr_deco_barrel_water.png";
        case ItemId::FLOWERS:
            return "assets/Misc/spr_deco_flowers_house_01.png";
        case ItemId::TALL_FLOWERS:
            return "assets/Misc/spr_deco_flowers_house_02.png";
        case ItemId::LARGE_PAINTING:
            return "assets/Misc/spr_deco_picture_02.png";
        case ItemId::BEAM:
            return "assets/Misc/spr_deco_beam.png";
        case ItemId::FENCE:
            return "assets/Misc/spr_deco_fence.png";
        default:
            return "assets/Caverns/items and trap_animation/chest/chest_1.png";
    }
}

}  // namespace DecorationSprite

#endif  // DECORATION_SPRITE_H
