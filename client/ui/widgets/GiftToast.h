#ifndef GIFT_TOAST_H
#define GIFT_TOAST_H
#pragma once

#include <QString>
#include <QWidget>

#include "common/messages/GiftDTO.h"
#include "render/sprites/ItemIcon.h"
#include "ui/widgets/UiTheme.h"
#include "ui/widgets/UiToast.h"

namespace GiftToast {

// Aviso flotante para cualquier resultado relacionado con regalos: el sprite del
// ítem y un color distinto para aceptado, rechazado o fallido.
inline void show(QWidget* parent, const GiftResultDTO& result, int sequence) {
    const bool accepted = result.status == GiftResultStatus::ACCEPTED;
    const bool rejected = result.status == GiftResultStatus::REJECTED;
    const QString accent = accepted ? QString::fromLatin1(UiTheme::GIFT_ACCEPTED) :
                           rejected ? QString::fromLatin1(UiTheme::GIFT_REJECTED) :
                                      QString::fromLatin1(UiTheme::GIFT_FAILED);
    const QString title = accepted ? "¡Regalo aceptado!" :
                          rejected ? "Regalo rechazado" :
                                     "No se pudo enviar el regalo";

    UiToast::showResult(parent, title, QString::fromStdString(result.message), accent,
                        ItemIcon::get(result.itemId), sequence);
}

}  // namespace GiftToast

#endif  // GIFT_TOAST_H
