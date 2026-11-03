#ifndef SPRITE_UTILS_H
#define SPRITE_UTILS_H

#include <QPixmap>
#include <QRect>

namespace SpriteUtils {

struct ButtonStateRects {
    QRect normal;
    QRect hover;
    QRect pressed;
    QRect disabled;
};

// Recorte de grilla 3x4 (MainMenu)
inline ButtonStateRects getGrid3x4Rects(const QPixmap& sheet, int rowIndex) {
    int colW = sheet.width() / 3;
    int rowH = sheet.height() / 4;
    int y = rowIndex * rowH;

    return {QRect(0, y, colW, rowH), QRect(colW, y, colW, rowH), QRect(colW * 2, y, colW, rowH),
            QRect(0, y, colW, rowH)};
}

// Recorte de grilla 2x2 (Settings icon)
inline ButtonStateRects getGrid2x2Rects(const QPixmap& sheet) {
    int w = sheet.width() / 2;
    int h = sheet.height() / 2;

    return {QRect(0, 0, w, h), QRect(w, 0, w, h), QRect(0, h, w, h), QRect(w, h, w, h)};
}

}  // namespace SpriteUtils

#endif  // SPRITE_UTILS_H
