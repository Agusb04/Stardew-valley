#ifndef OVERLAY_UTILS_H
#define OVERLAY_UTILS_H

#include <QIcon>
#include <QPainter>
#include <QPixmap>
#include <QRect>
#include <QString>
#include <QWidget>

#include "common/constants/model/MapZone.h"
#include "common/messages/ChatDTO.h"

// Helpers sin estado compartido por los overlays: estilo de ventana, colores y nine-slice del chat.
namespace OverlayUtils {

void makePopup(QWidget* widget);
QIcon chatButtonIcon(const QRect& crop);
QString chatColor(const ChatDTO& chat);
QString zoneColor(MapZone zone);
void drawChatBackground(QPainter& painter, const QPixmap& pixmap, const QRect& rect);

}  // namespace OverlayUtils

#endif  // OVERLAY_UTILS_H
