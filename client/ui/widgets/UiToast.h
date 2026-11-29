#ifndef UI_TOAST_H
#define UI_TOAST_H
#pragma once

#include <QPixmap>
#include <QString>
#include <QWidget>

// Avisos flotantes. Un solo lugar para la duración, el ancho y la posición: antes cada
// pantalla los decidía por su cuenta y dos estilos distintos convivían sin coordinación.
namespace UiToast {

// Mensaje verde arriba a la izquierda: avisos de cultivos y animales.
void showMessage(QWidget* parent, const QString& text, int sequence);

// Resultado con ícono y texto enriquecido, debajo del HUD a la derecha.
void showResult(QWidget* parent, const QString& title, const QString& detail, const QString& accent,
                const QPixmap& icon, int sequence);

}  // namespace UiToast

#endif  // UI_TOAST_H
