#ifndef ITEM_ICON_H
#define ITEM_ICON_H

#include <QImage>
#include <QPixmap>
#include <Qt>
#include <cstdint>

#include "common/constants/model/ItemId.h"
#include "render/sprites/ItemSpriteCatalog.h"
#include "render/sprites/OreSprite.h"

namespace ItemIcon {

// Sprite sin escalar de cada objeto.
inline QPixmap native(uint16_t itemId) {
    const QImage image = ItemSpriteCatalog::nativeImage(itemId);
    if (image.isNull()) {
        return QPixmap();
    }
    return QPixmap::fromImage(image);
}


inline QPixmap get(uint16_t itemId) {
    if (itemId >= static_cast<uint16_t>(ItemId::COAL) &&
        itemId <= static_cast<uint16_t>(ItemId::GOLD)) {
        return OreSprite::icon(ItemSpriteCatalog::oreRow(itemId));
    }
    const QPixmap sprite = native(itemId);
    if (sprite.isNull()) {
        return QPixmap();
    }
    return sprite.scaled(22, 22, Qt::KeepAspectRatio, Qt::FastTransformation);
}

}  // namespace ItemIcon

#endif  // ITEM_ICON_H
