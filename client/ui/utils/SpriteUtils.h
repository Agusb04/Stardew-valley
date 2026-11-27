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

// Recorte de grilla 3x5 del sprite de Lobby (con "Retomar una partida").
// El sprite tiene márgenes y espacios entre filas, así que se usan los rectángulos reales
// en vez de dividir la altura en 5 partes iguales.
inline ButtonStateRects getGrid3x5Rects(const QPixmap&, int rowIndex) {
    constexpr int COL_X[] = {24, 526, 1027};
    constexpr int COL_W[] = {489, 489, 488};
    constexpr int ROW_Y[] = {78, 243, 407, 573, 758};
    constexpr int ROW_H[] = {147, 149, 149, 157, 167};
    const int i = rowIndex >= 0 && rowIndex < 5 ? rowIndex : 0;

    return {QRect(COL_X[0], ROW_Y[i], COL_W[0], ROW_H[i]),
            QRect(COL_X[1], ROW_Y[i], COL_W[1], ROW_H[i]),
            QRect(COL_X[2], ROW_Y[i], COL_W[2], ROW_H[i]),
            QRect(COL_X[0], ROW_Y[i], COL_W[0], ROW_H[i])};
}

// Botones del menú principal (title_buttons..png): fila 1 normal, fila 2 hover/pressed.
inline ButtonStateRects getTitleButtonRects(int index) {
    constexpr int X[] = {2, 72, 142, 212, 300};
    constexpr int W[] = {68, 68, 68, 70, 95};
    constexpr int H = 50;
    const int i = index >= 0 && index < 5 ? index : 0;
    return {QRect(X[i], 188, W[i], H), QRect(X[i], 240, W[i], H), QRect(X[i], 240, W[i], H),
            QRect(X[i], 188, W[i], H)};
}

// Recorte de grilla 2x2 (Settings icon)
inline ButtonStateRects getGrid2x2Rects(const QPixmap& sheet) {
    int w = sheet.width() / 2;
    int h = sheet.height() / 2;

    return {QRect(0, 0, w, h), QRect(w, 0, w, h), QRect(0, h, w, h), QRect(w, h, w, h)};
}

// Recorte de grilla 2x2 para cajas de texto (PlainText.png)
inline LineEditStateRects getLineEdit2x2Rects(const QPixmap& sheet) {
    // PlainText.png es una grilla 2x2 de 2048x684, pero cada casilla tiene mucho margen
    // transparente. Usamos el bbox real del cuadro para que el widget coincida con el dibujo.
    const int sw = sheet.width();
    const int sh = sheet.height();
    const double sx = static_cast<double>(sw) / 2048.0;
    const double sy = static_cast<double>(sh) / 684.0;
    const auto scaled = [sx, sy](int x, int y, int w, int h) {
        return QRect(static_cast<int>(x * sx), static_cast<int>(y * sy), static_cast<int>(w * sx),
                     static_cast<int>(h * sy));
    };

    return {
            scaled(162, 70, 700, 202),   // Arriba-Izq: Reposo (Normal)
            scaled(1186, 79, 700, 185),  // Arriba-Der: Foco (Escribiendo)
            scaled(162, 415, 700, 196),  // Abajo-Izq: Deshabilitado
            scaled(1186, 421, 700, 184)  // Abajo-Der: Error
    };
}

}  // namespace SpriteUtils

#endif  // SPRITE_UTILS_H
