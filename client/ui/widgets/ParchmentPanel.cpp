#include "ParchmentPanel.h"

#include <QColor>
#include <QPainter>
#include <QPixmap>

#include "common/constants/ui/UIConstants.h"
#include "ui/widgets/UiTheme.h"

ParchmentPanel::ParchmentPanel(QWidget* parent): QWidget(parent) {
    content_ = new QVBoxLayout(this);
    content_->setContentsMargins(30, 24, 30, 24);
    content_->setSpacing(10);
}

void ParchmentPanel::paintEvent(QPaintEvent*) {
    static const QPixmap panel(UIPaths::Hud::MAIL_PANEL);
    QPainter painter(this);
    if (panel.isNull()) {
        painter.fillRect(rect(), QColor(UiTheme::PARCHMENT));
        return;
    }
    painter.drawPixmap(rect(),
                       panel.scaled(size(), Qt::IgnoreAspectRatio, Qt::SmoothTransformation));
}
