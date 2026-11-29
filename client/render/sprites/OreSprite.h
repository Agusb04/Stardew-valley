#ifndef ORE_SPRITE_H
#define ORE_SPRITE_H

#include <QImage>
#include <QPixmap>
#include <Qt>
#include <algorithm>
#include <cstdint>

#include "common/constants/model/MineralType.h"
#include "common/constants/ui/UIConstants.h"

namespace OreSprite {

// La hoja mide 116x125: cuatro columnas con stride de 32 px (la última está recortada
// en el PNG) y cuatro filas también de 32 px. Los crops de 29 px que se usaban antes
// cortaban el borde derecho de los montones y mezclaban la columna vecina con la pepa.
constexpr int FRAME_SIZE = 32;
constexpr int STAGES = ROCK_VISUAL_STAGES;
constexpr int NUGGET_X = 4;   // dentro de la cuarta columna (96 + 4 = 100)
constexpr int NUGGET_Y = 17;  // dentro de cada fila de 32 px
constexpr int NUGGET_SIZE = 10;
constexpr int ICON_SIZE = 20;

inline int row(uint8_t subType) {
    switch (static_cast<MineralType>(subType)) {
        case MineralType::COAL:
            return 0;
        case MineralType::SILVER:
            return 1;
        case MineralType::LAPIS:
            return 2;
        case MineralType::GOLD:
            return 3;
    }
    return 0;
}

inline QImage sheet() { return QImage(UIPaths::Caverns::ORE_SHEET); }

// Etapas 0..3: montón completo, montón mediano, montón chico y pepa.
inline QImage stageImage(int rowIndex, uint8_t state) {
    const QImage ore = sheet();
    if (ore.isNull()) {
        return QImage();
    }
    const int stage = std::min<int>(state, STAGES - 1);
    const int x = stage * FRAME_SIZE;
    const int y = std::clamp(rowIndex, 0, STAGES - 1) * FRAME_SIZE;
    const int w = std::min(FRAME_SIZE, ore.width() - x);
    const int h = std::min(FRAME_SIZE, ore.height() - y);
    if (w <= 0 || h <= 0) {
        return QImage();
    }
    return ore.copy(x, y, w, h);
}

// La pepa es un sprite de 10x10 dentro de su frame; recortarla justo evita que se vea
// corrida y que se le pegue un trozo del montón anterior.
inline QImage iconImage(int rowIndex) {
    const QImage ore = sheet();
    if (ore.isNull()) {
        return QImage();
    }
    const int safeRow = std::clamp(rowIndex, 0, STAGES - 1);
    return ore.copy(3 * FRAME_SIZE + NUGGET_X, safeRow * FRAME_SIZE + NUGGET_Y, NUGGET_SIZE,
                    NUGGET_SIZE);
}

inline QPixmap icon(int rowIndex) {
    const QImage nugget = iconImage(rowIndex);
    if (nugget.isNull()) {
        return QPixmap();
    }
    return QPixmap::fromImage(nugget).scaled(ICON_SIZE, ICON_SIZE, Qt::KeepAspectRatio,
                                             Qt::FastTransformation);
}

}  // namespace OreSprite

#endif  // ORE_SPRITE_H
