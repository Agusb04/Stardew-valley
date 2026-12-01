#ifndef UI_TOAST_H
#define UI_TOAST_H
#pragma once

#include <QPixmap>
#include <QString>
#include <QWidget>


namespace UiToast {

void showMessage(QWidget* parent, const QString& text, int sequence);

void showResult(QWidget* parent, const QString& title, const QString& detail, const QString& accent,
                const QPixmap& icon, int sequence);

}  // namespace UiToast

#endif  // UI_TOAST_H
