#ifndef ITEM_SPRITE_CATALOG_H
#define ITEM_SPRITE_CATALOG_H
#pragma once

#include <QImage>
#include <cstdint>

#include "common/constants/model/ItemId.h"
#include "common/constants/ui/UIConstants.h"
#include "render/sprites/CropSprite.h"
#include "render/sprites/DecorationSprite.h"
#include "render/sprites/OreSprite.h"

// Única tabla ItemId -> sprite sin escalar. La usan la hotbar/diálogos (como QPixmap) y el
// renderer de objetos en el suelo (como QImage), así un mismo ítem se ve igual en ambos.
namespace ItemSpriteCatalog {

inline int oreRow(uint16_t itemId) {
    if (itemId == static_cast<uint16_t>(ItemId::COAL)) {
        return 0;
    }
    if (itemId == static_cast<uint16_t>(ItemId::SILVER)) {
        return 1;
    }
    if (itemId == static_cast<uint16_t>(ItemId::LAPIS)) {
        return 2;
    }
    return 3;  // oro
}

inline QImage nativeImage(uint16_t itemId) {
    switch (static_cast<ItemId>(itemId)) {
        case ItemId::PICKAXE:
            return QImage(UIPaths::Items::PICKAXE);
        case ItemId::SHOVEL:
            return QImage(UIPaths::Items::SHOVEL);
        case ItemId::SWORD:
            return QImage(UIPaths::Items::SWORD);
        case ItemId::WATERING_CAN:
            return QImage(UIPaths::Items::BASKET);
        case ItemId::MILK:
            return QImage(UIPaths::Items::MILK);
        case ItemId::EGG:
            return QImage(UIPaths::Items::EGG);
        case ItemId::CHEST:
            return QImage(DecorationSprite::imagePath(itemId));
        case ItemId::COW:
            return QImage(UIPaths::Items::COW).copy(0, 0, 32, 32);
        case ItemId::CHICKEN:
            return QImage(UIPaths::Items::CHICKEN).copy(0, 0, 16, 16);
        default:
            break;
    }
    if (itemId >= static_cast<uint16_t>(ItemId::STRAWBERRY) &&
        itemId <= static_cast<uint16_t>(ItemId::PUMPKIN)) {
        return CropSprite::cropImage(itemId - static_cast<uint16_t>(ItemId::STRAWBERRY));
    }
    if (itemId >= static_cast<uint16_t>(ItemId::STRAWBERRY_SEED) &&
        itemId <= static_cast<uint16_t>(ItemId::PUMPKIN_SEED)) {
        return CropSprite::seedImage(itemId - static_cast<uint16_t>(ItemId::STRAWBERRY_SEED));
    }
    if (itemId >= static_cast<uint16_t>(ItemId::COAL) &&
        itemId <= static_cast<uint16_t>(ItemId::GOLD)) {
        return OreSprite::iconImage(oreRow(itemId));
    }
    if (itemId >= static_cast<uint16_t>(ItemId::CHAIR) &&
        itemId <= static_cast<uint16_t>(ItemId::FENCE)) {
        return QImage(DecorationSprite::imagePath(itemId));
    }
    if (isFurniture(itemId)) {
        return DecorationSprite::furnitureImage(itemId, false);
    }
    return QImage();
}

}  // namespace ItemSpriteCatalog

#endif  // ITEM_SPRITE_CATALOG_H
