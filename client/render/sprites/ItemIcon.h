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

// Sprite sin escalar de cada objeto. Es la única fuente usada por la hotbar, los diálogos y la
// mano del jugador: escalar aquí y volver a escalar en el renderer degradaba los pixel-art.
inline QPixmap native(uint16_t itemId) {
    const QImage image = ItemSpriteCatalog::nativeImage(itemId);
    if (image.isNull()) {
        return QPixmap();
    }
    return QPixmap::fromImage(image);
}

// Ícono de 22x22 para hotbar y diálogos. Una sola escala desde el sprite original.
inline QPixmap get(uint16_t itemId) {
    // Los minerales usan su propio ícono de 20x20 (antes 22x22) para no comerse la celda.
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
