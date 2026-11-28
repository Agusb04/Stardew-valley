#ifndef DECORATION_SPRITE_H
#define DECORATION_SPRITE_H

#include <cstdint>

#include "common/constants/model/ItemId.h"
#include "common/constants/ui/UIConstants.h"

namespace DecorationSprite {

// Las mismas imágenes se usan para el ícono del inventario y para el objeto colocado
// en el mundo; así una decoración comprada siempre se ve igual en ambos lugares.
inline const char* imagePath(uint16_t itemId) {
    switch (static_cast<ItemId>(itemId)) {
        case ItemId::CHEST:
            return UIPaths::Decorations::CHEST;
        case ItemId::CHAIR:
            return UIPaths::Decorations::CHAIR;
        case ItemId::CRATE:
            return UIPaths::Decorations::CRATE_01;
        case ItemId::BARREL:
            return UIPaths::Decorations::BARREL_CLOSED;
        case ItemId::WELL:
            return UIPaths::Decorations::WELL;
        case ItemId::PAINTING:
            return UIPaths::Decorations::PICTURE_01;
        case ItemId::STATUE:
            return UIPaths::Decorations::STATUE;
        case ItemId::BOX:
            return UIPaths::Decorations::CRATE_02;
        case ItemId::SWORD_BARREL:
            return UIPaths::Decorations::BARREL_SWORDS;
        case ItemId::WATER_BARREL:
            return UIPaths::Decorations::BARREL_WATER;
        case ItemId::FLOWERS:
            return UIPaths::Decorations::FLOWERS_01;
        case ItemId::TALL_FLOWERS:
            return UIPaths::Decorations::FLOWERS_02;
        case ItemId::LARGE_PAINTING:
            return UIPaths::Decorations::PICTURE_02;
        case ItemId::BEAM:
            return UIPaths::Decorations::BEAM;
        case ItemId::FENCE:
            return UIPaths::Decorations::FENCE;
        default:
            return UIPaths::Decorations::CHEST;
    }
}

}  // namespace DecorationSprite

#endif  // DECORATION_SPRITE_H
