#ifndef CROP_SPRITE_H
#define CROP_SPRITE_H

#include <QImage>
#include <cstdint>

#include "common/constants/ui/UIConstants.h"

namespace CropSprite {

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
