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

namespace HotbarIcon {

// Compone el ícono con la cantidad en una franja propia abajo. Reservar ese espacio
// evita que el número tape ítems chicos, como los paquetes de semillas.
inline QPixmap withCount(const QPixmap& icon, uint8_t count) {
    if (count <= 1 || icon.isNull()) {
        return icon;
    }

    QPixmap result(26, 26);
    result.fill(Qt::transparent);
    QPainter painter(&result);
    const QPixmap scaled = icon.scaled(24, 18, Qt::KeepAspectRatio, Qt::FastTransformation);
    painter.drawPixmap((result.width() - scaled.width()) / 2, 0, scaled);

    QFont font = painter.font();
    font.setBold(true);
    font.setPointSize(8);
    painter.setFont(font);
    const QRect badge(3, 18, 20, 8);
    painter.fillRect(badge, QColor(0, 0, 0, 190));
    painter.setPen(Qt::white);
    painter.drawText(badge, Qt::AlignCenter, QString::number(count));
    return result;
}

}  // namespace HotbarIcon

#endif  // HOTBAR_ICON_H
