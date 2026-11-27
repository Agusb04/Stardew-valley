#ifndef GIFT_TOAST_H
#define GIFT_TOAST_H

#include <QHBoxLayout>
#include <QLabel>
#include <QPixmap>
#include <QTimer>
#include <QWidget>
#include <Qt>

#include "ItemIcon.h"
#include "common/messages/GiftDTO.h"
#include "ui/utils/UiTheme.h"

namespace GiftToast {

// Aviso flotante para cualquier resultado relacionado con regalos: el sprite del
// ítem y un color distinto para aceptado, rechazado o fallido.
inline void show(QWidget* parent, const GiftResultDTO& result, int sequence) {
    const bool accepted = result.status == GiftResultStatus::ACCEPTED;
    const bool rejected = result.status == GiftResultStatus::REJECTED;
    const QString accent = accepted ? "#8ed46a" : rejected ? "#e0a24a" : "#e06a63";
    const QString title = accepted ? "¡Regalo aceptado!" :
                          rejected ? "Regalo rechazado" :
                                     "No se pudo enviar el regalo";

    auto* toast = new QWidget(parent);
    toast->setAttribute(Qt::WA_StyledBackground, true);
    toast->setStyleSheet(QString("background: rgba(32, 24, 18, 235); border: 2px solid %1; "
                                 "border-radius: 8px; %2")
                                 .arg(accent, UiTheme::fontDeclaration(12)));
    auto* row = new QHBoxLayout(toast);
    row->setContentsMargins(10, 8, 10, 8);
    row->setSpacing(10);

    auto* icon = new QLabel(toast);
    icon->setPixmap(ItemIcon::get(result.itemId)
                            .scaled(32, 32, Qt::KeepAspectRatio, Qt::FastTransformation));
    row->addWidget(icon);

    auto* text = new QLabel(toast);
    text->setText(QString("<b style='color:%1;'>%2</b><br><span style='color:#f5e6c8;'>%3</span>")
                          .arg(accent, title, QString::fromStdString(result.message)));
    text->setWordWrap(true);
    row->addWidget(text, 1);

    // El HUD ocupa la esquina superior derecha: los avisos van debajo y se elevan
    // explícitamente para que ningún widget del reloj los tape.
    toast->setFixedSize(290, 64);
    toast->move(parent->width() - 310, 320 + (sequence % 4) * 76);
    toast->show();
    toast->raise();
    QTimer::singleShot(4000, toast, &QObject::deleteLater);
}

}  // namespace GiftToast

#endif  // GIFT_TOAST_H
