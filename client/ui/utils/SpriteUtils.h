#ifndef SPRITE_UTILS_H
#define SPRITE_UTILS_H

#include <QColor>
#include <QImage>
#include <QPixmap>
#include <QRect>
#include <QString>

namespace SpriteUtils {

struct ButtonStateRects {
    QRect normal;
    QRect hover;
    QRect pressed;
    QRect disabled;
};

struct LineEditStateRects {
    QRect normal;
    QRect focused;
    QRect disabled;
    QRect error;
};

// Carga de imágenes con transparencia por Color Key (por defecto negro)
inline QPixmap loadTransparentPixmap(const QString& path, QColor keyColor = Qt::black) {
    QImage image(path);
    if (image.isNull()) {
        return QPixmap();
    }
    image = image.convertToFormat(QImage::Format_ARGB32);
    QImage mask = image.createMaskFromColor(keyColor.rgb(), Qt::MaskOutColor);
    image.setAlphaChannel(mask);
    return QPixmap::fromImage(image);
}

// Recorte de grilla 3x4 (Botones de Lobby / MainMenu)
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

// Recorte de grilla 2x2 para cajas de texto (PlainText.png)
inline LineEditStateRects getLineEdit2x2Rects(const QPixmap& sheet) {
    int w = sheet.width() / 2;
    int h = sheet.height() / 2;

    return {
            QRect(0, 0, w, h),  // Arriba-Izq: Reposo (Normal)
            QRect(w, 0, w, h),  // Arriba-Der: Foco (Escribiendo)
            QRect(0, h, w, h),  // Abajo-Izq: Deshabilitado
            QRect(w, h, w, h)   // Abajo-Der: Error
    };
}

}  // namespace SpriteUtils

#endif  // SPRITE_UTILS_H
