#include "ui/game/overlays/OverlayUtils.h"

#include <QColor>

#include "common/constants/ui/UIConstants.h"

namespace OverlayUtils {

// Ventana independiente: al cerrarse no deja píxeles dibujados en el padre.
void makePopup(QWidget* widget) {
    widget->setWindowFlags(Qt::Tool | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint);
    widget->setAttribute(Qt::WA_StyledBackground, true);
}

void drawChatBackground(QPainter& painter, const QPixmap& pixmap, const QRect& rect) {
    if (pixmap.isNull()) {
        painter.fillRect(rect, QColor("#1e1414"));
        return;
    }
    constexpr int LEFT = 3;
    constexpr int RIGHT = 3;
    constexpr int TOP = 14;
    constexpr int BOTTOM = 13;
    const int srcW = pixmap.width();
    const int srcH = pixmap.height();
    const QRect dst(rect);

    painter.drawPixmap(QRect(dst.left(), dst.top(), LEFT, TOP), pixmap, QRect(0, 0, LEFT, TOP));
    painter.drawPixmap(QRect(dst.left() + LEFT, dst.top(), dst.width() - LEFT - RIGHT, TOP), pixmap,
                       QRect(LEFT, 0, srcW - LEFT - RIGHT, TOP));
    painter.drawPixmap(QRect(dst.right() - RIGHT, dst.top(), RIGHT, TOP), pixmap,
                       QRect(srcW - RIGHT, 0, RIGHT, TOP));

    painter.drawPixmap(QRect(dst.left(), dst.top() + TOP, LEFT, dst.height() - TOP - BOTTOM),
                       pixmap, QRect(0, TOP, LEFT, srcH - TOP - BOTTOM));
    painter.drawPixmap(QRect(dst.left() + LEFT, dst.top() + TOP, dst.width() - LEFT - RIGHT,
                             dst.height() - TOP - BOTTOM),
                       pixmap, QRect(LEFT, TOP, srcW - LEFT - RIGHT, srcH - TOP - BOTTOM));
    painter.drawPixmap(
            QRect(dst.right() - RIGHT, dst.top() + TOP, RIGHT, dst.height() - TOP - BOTTOM), pixmap,
            QRect(srcW - RIGHT, TOP, RIGHT, srcH - TOP - BOTTOM));

    // Saco la franja inferior para evitar repetir botones.
    const QRect bottom(dst.left(), dst.bottom() - BOTTOM + 1, dst.width(), BOTTOM);
    painter.fillRect(bottom, QColor("#1e1414"));
    painter.fillRect(QRect(bottom.left(), bottom.top(), bottom.width(), 1), QColor("#513a3a"));
}

// Recorta uno de los cuatro iconos dibujados en la franja inferior de chat_box.png y lo escala
// con transformación rápida para que el pixel-art se vea nítido en el botón.
QIcon chatButtonIcon(const QRect& crop) {
    const QPixmap sheet(UIPaths::Hud::CHAT_BOX);
    if (sheet.isNull()) {
        return QIcon();
    }
    return QIcon(sheet.copy(crop).scaled(36, 28, Qt::KeepAspectRatio, Qt::FastTransformation));
}

QString chatColor(const ChatDTO& chat) {
    if (chat.isPrivate) {
        return "#ffd54f";
    }
    return "#ffffff";
}

QString zoneColor(MapZone zone) {
    switch (zone) {
        case MapZone::FARM:
            return "#74a848";
        case MapZone::CABIN:
            return "#8b5a2b";
        case MapZone::DUNGEON_LAND:
            return "#5a5a6a";
        case MapZone::COMMUNITY_CENTER_LAND:
            return "#c9a227";
        default:
            return "#9a9a9a";
    }
}

}  // namespace OverlayUtils
