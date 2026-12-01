#ifndef HOTBAR_ICON_H
#define HOTBAR_ICON_H

#include <QColor>
#include <QFont>
#include <QPainter>
#include <QPixmap>
#include <QRect>
#include <QString>
#include <Qt>
#include <cstdint>

#include "ui/widgets/UiTheme.h"

namespace HotbarIcon {

// Compone el ícono con la cantidad abajo y la calidad arriba a la derecha. Los colores son los
// mismos que el badge del suelo: plateado, dorado, violeta y contorno blanco.
inline QPixmap withCount(const QPixmap& icon, uint8_t count, uint8_t quality = 0) {
    if (icon.isNull()) {
        return icon;
    }

    QPixmap result(26, 26);
    result.fill(Qt::transparent);
    QPainter painter(&result);
    const QPixmap scaled = icon.scaled(24, 18, Qt::KeepAspectRatio, Qt::FastTransformation);
    painter.drawPixmap((result.width() - scaled.width()) / 2, 0, scaled);

    if (count > 1) {
        const QFont font = UiTheme::font(8, true);
        painter.setFont(font);
        const QRect badge(3, 18, 20, 8);
        painter.fillRect(badge, QColor(0, 0, 0, 190));
        painter.setPen(Qt::white);
        painter.drawText(badge, Qt::AlignCenter, QString::number(count));
    }

    QColor mark;
    switch (quality) {
        case 1:  // bueno: plateado
            mark = QColor(200, 200, 205);
            break;
        case 2:  // excelente: dorado
            mark = QColor(235, 190, 60);
            break;
        case 3:  // increíble: violeta
            mark = QColor(165, 90, 220);
            break;
        case 4:  // perfecta: contorno blanco
            painter.setPen(QColor(255, 255, 255));
            painter.drawRect(QRect(1, 1, 24, 24));
            break;
        default:  // base no lleva marca
            break;
    }
    if (mark.isValid()) {
        painter.fillRect(QRect(19, 2, 6, 6), mark);
    }
    return result;
}

}  // namespace HotbarIcon

#endif  // HOTBAR_ICON_H
