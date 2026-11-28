#ifndef CROP_SPRITE_H
#define CROP_SPRITE_H

#include <QImage>
#include <cstdint>

#include "common/constants/ui/UIConstants.h"

namespace CropSprite {

// "Spring Crops.png" tiene 14 columnas de 16x32: la 6 es el crecimiento de la planta,
// la 7 el paquete de semillas y la 8 la cosecha lista. Antes se leían la 6 y la 7,
// dejando las semillas sin ícono y mostrando paquetes como si fueran cultivos.
constexpr const char* SHEET = UIPaths::Crops::SPRING_SHEET;
constexpr int FRAME_W = 16;
constexpr int FRAME_H = 32;
constexpr int SEED_COLUMN = 7;
constexpr int CROP_COLUMN = 8;

inline QImage cropImage(int row) {
    return QImage(SHEET).copy(CROP_COLUMN * FRAME_W, row * FRAME_H, FRAME_W, FRAME_H);
}

inline QImage seedImage(int row) {
    return QImage(SHEET).copy(SEED_COLUMN * FRAME_W, row * FRAME_H, FRAME_W, FRAME_H);
}

}  // namespace CropSprite

#endif  // CROP_SPRITE_H
