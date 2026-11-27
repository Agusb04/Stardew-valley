#ifndef ITEM_ICON_H
#define ITEM_ICON_H

#include <QImage>
#include <QPixmap>
#include <Qt>
#include <cstdint>

#include "CropSprite.h"
#include "DecorationSprite.h"
#include "OreSprite.h"
#include "common/constants/model/ItemId.h"

namespace ItemIcon {

// Un único lugar para elegir el sprite de cada ítem: la hotbar y los diálogos de
// regalo muestran exactamente la misma imagen.
inline QPixmap get(uint16_t itemId) {
    const char* path = nullptr;
    switch (static_cast<ItemId>(itemId)) {
        case ItemId::PICKAXE:
            path = "assets/Misc/pickaxe.png";
            break;
        case ItemId::SHOVEL:
            path = "assets/Misc/shovel.png";
            break;
        case ItemId::SWORD:
            path = "assets/Misc/sword.png";
            break;
        case ItemId::WATERING_CAN:
            path = "assets/Misc/basket.png";
            break;
        case ItemId::MILK:
            path = "assets/Farm/Animals/milk.png";
            break;
        case ItemId::EGG:
            path = "assets/Farm/Animals/egg.png";
            break;
        case ItemId::CHEST:
            path = DecorationSprite::imagePath(itemId);
            break;
        case ItemId::COW:
            return QPixmap::fromImage(
                           QImage("assets/Farm/Animals/Female Cow Brown.png").copy(0, 0, 32, 32))
                    .scaled(22, 22, Qt::KeepAspectRatio, Qt::FastTransformation);
        case ItemId::CHICKEN:
            return QPixmap::fromImage(
                           QImage("assets/Farm/Animals/Chicken Red.png").copy(0, 0, 16, 16))
                    .scaled(22, 22, Qt::KeepAspectRatio, Qt::FastTransformation);
        default:
            break;
    }

    QImage image;
    if (path != nullptr) {
        image = QImage(path);
    } else if (itemId >= static_cast<uint16_t>(ItemId::STRAWBERRY) &&
               itemId <= static_cast<uint16_t>(ItemId::PUMPKIN)) {
        image = CropSprite::cropImage(itemId - static_cast<uint16_t>(ItemId::STRAWBERRY));
    } else if (itemId >= static_cast<uint16_t>(ItemId::STRAWBERRY_SEED) &&
               itemId <= static_cast<uint16_t>(ItemId::PUMPKIN_SEED)) {
        image = CropSprite::seedImage(itemId - static_cast<uint16_t>(ItemId::STRAWBERRY_SEED));
    } else if (itemId >= static_cast<uint16_t>(ItemId::COAL) &&
               itemId <= static_cast<uint16_t>(ItemId::GOLD)) {
        const int row = itemId == static_cast<uint16_t>(ItemId::COAL)   ? 0 :
                        itemId == static_cast<uint16_t>(ItemId::SILVER) ? 1 :
                        itemId == static_cast<uint16_t>(ItemId::LAPIS)  ? 2 :
                                                                          3;
        return OreSprite::icon(row);
    } else if (itemId >= static_cast<uint16_t>(ItemId::CHAIR) &&
               itemId <= static_cast<uint16_t>(ItemId::FENCE)) {
        image = QImage(DecorationSprite::imagePath(itemId));
    }
    if (image.isNull()) {
        return QPixmap();
    }
    return QPixmap::fromImage(image).scaled(22, 22, Qt::KeepAspectRatio, Qt::FastTransformation);
}

}  // namespace ItemIcon

#endif  // ITEM_ICON_H
