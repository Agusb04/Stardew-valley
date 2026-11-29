#include "WoodPanel.h"

#include <QColor>
#include <QPainter>
#include <QPen>
#include <QPixmap>

#include "common/constants/ui/UIConstants.h"

WoodPanel::WoodPanel(QWidget* parent): QFrame(parent) {}

void WoodPanel::paintEvent(QPaintEvent*) {
    static const QPixmap panel(UIPaths::MENU_PANEL_LARGE);
    static const QPixmap inner(UIPaths::MENU_PANEL_INNER);
    const QPixmap& source = innerOnly_ ? inner : panel;
    QPainter painter(this);
    if (source.isNull()) {
        return;
    }
    painter.drawPixmap(rect(),
                       source.scaled(size(), Qt::IgnoreAspectRatio, Qt::SmoothTransformation));
    if (innerOnly_) {
        painter.setPen(QPen(QColor("#8b5a2b"), 2));
        painter.drawRoundedRect(rect().adjusted(1, 1, -1, -1), 8, 8);
    }
}
