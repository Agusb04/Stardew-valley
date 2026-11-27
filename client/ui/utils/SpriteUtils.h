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

// LobbyButtons.png: 6 columnas (NEW, LOAD, CO-OP, EXIT, CREATE MAP, BACK) x 2 filas

inline ButtonStateRects getLobbyButtonRects(int index) {
    constexpr int COL_X[] = {32, 400, 763, 1122, 1448, 1812};
    constexpr int COL_W[] = {367, 362, 358, 309, 362, 334};
    constexpr int ROW_Y[] = {78, 379};
    constexpr int H = 265;
    const int i = index >= 0 && index < 6 ? index : 0;
    return {QRect(COL_X[i], ROW_Y[0], COL_W[i], H), QRect(COL_X[i], ROW_Y[1], COL_W[i], H),
            QRect(COL_X[i], ROW_Y[1], COL_W[i], H), QRect(COL_X[i], ROW_Y[0], COL_W[i], H)};
}

// Recorte de grilla 3x5 del sprite de Lobby (con "Retomar una partida").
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
    constexpr int X[] = {1, 75, 149, 223, 303};
    constexpr int W[] = {72, 72, 72, 72, 68};
    constexpr int Y[] = {188, 246, 252};
    constexpr int H[] = {56, 56, 56, 56, 28};
    const int i = index >= 0 && index < 5 ? index : 0;
    const int normalY = i == 4 ? Y[2] : Y[0];
    const int altY = i == 4 ? Y[2] : Y[1];
    return {QRect(X[i], normalY, W[i], H[i]), QRect(X[i], altY, W[i], H[i]),
            QRect(X[i], altY, W[i], H[i]), QRect(X[i], normalY, W[i], H[i])};
}

// Botón "CREATE MAP": dos estados apilados (normal arriba, hover/pressed abajo).
inline ButtonStateRects getCreateMapButtonRects() {
    constexpr int X = 107;
    constexpr int Y[] = {88, 731};
    constexpr int W = 906;
    constexpr int H = 591;
    return {QRect(X, Y[0], W, H), QRect(X, Y[1], W, H), QRect(X, Y[1], W, H), QRect(X, Y[0], W, H)};
}

inline ButtonStateRects getGrid2x2Rects(const QPixmap& sheet) {
    int w = sheet.width() / 2;
    int h = sheet.height() / 2;

    return {QRect(0, 0, w, h), QRect(w, 0, w, h), QRect(0, h, w, h), QRect(w, h, w, h)};
}

inline LineEditStateRects getLineEdit2x2Rects(const QPixmap&) {
    return {
            QRect(149, 97, 783, 162),    // Arriba-Izq: Reposo (Normal)
            QRect(1241, 101, 779, 155),  // Arriba-Der: Foco (Escribiendo)
            QRect(149, 457, 783, 162),   // Abajo-Izq: Deshabilitado
            QRect(1241, 460, 779, 157)   // Abajo-Der: Error
    };
}

}  // namespace SpriteUtils

#endif  // SPRITE_UTILS_H
