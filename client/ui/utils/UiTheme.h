#ifndef UI_THEME_H
#define UI_THEME_H
#pragma once

#include <QCheckBox>
#include <QComboBox>
#include <QFont>
#include <QLabel>
#include <QPushButton>
#include <QSlider>
#include <QSpinBox>
#include <QString>
#include <QWidget>

// Paleta y tipografía compartidas por todas las pantallas. La fuente de referencia es la de la
// pantalla de Configuración: una sola familia para títulos, etiquetas y controles.
namespace UiTheme {

inline constexpr const char* INK = "#4a1c03";
inline constexpr const char* TITLE = "#6b2f10";
inline constexpr const char* BORDER = "#8b5a2b";
inline constexpr const char* GOLD = "#C8922A";
inline constexpr const char* PARCHMENT = "#ffe9c8";
inline constexpr const char* LIGHT = "#fff2d0";
inline constexpr const char* FIELD = "#FFF8E7";
inline constexpr const char* ERROR = "#a11";
inline constexpr const char* FONT_FAMILY = "DejaVu Serif";
inline constexpr const char* COPPER = "#b87333";
inline constexpr const char* COPPER_HOVER = "#d98236";
inline constexpr const char* CREAM = "#fff2c0";
inline constexpr const char* WARNING = "#e0a24a";
inline constexpr const char* DANGER = "#e06a63";
inline constexpr const char* GIFT_ACCEPTED = "#8ed46a";
inline constexpr const char* GIFT_REJECTED = WARNING;
inline constexpr const char* GIFT_FAILED = DANGER;
inline constexpr const char* GIFT_TEXT = "#f5e6c8";

inline QFont font(int size = 14, bool bold = false) {
    QFont result(QString::fromLatin1(FONT_FAMILY), size);
    result.setBold(bold);
    return result;
}

inline QString fontDeclaration(int size = 14, bool bold = false) {
    return QString("font: %1 %2px '%3';")
            .arg(bold ? "bold" : "normal")
            .arg(size)
            .arg(QString::fromLatin1(FONT_FAMILY));
}

inline QString titleStyle() { return QString("color: %1;").arg(TITLE); }

inline QString labelStyle(int size, bool bold, const char* color = INK) {
    return QString("color: %1; %2").arg(color, fontDeclaration(size, bold));
}

inline void applyTitle(QLabel* label, int size = 18) {
    if (label == nullptr) {
        return;
    }
    label->setStyleSheet(QString("color: %1; %2").arg(TITLE, fontDeclaration(size, true)));
}

inline void applyLabel(QLabel* label, int size = 14, bool bold = false) {
    if (label == nullptr) {
        return;
    }
    label->setStyleSheet(labelStyle(size, bold));
}

inline void applySection(QLabel* label) { applyTitle(label, 18); }

inline void applyError(QLabel* label, int size = 14) {
    if (label == nullptr) {
        return;
    }
    label->setStyleSheet(labelStyle(size, true, ERROR));
}

inline void applyField(QWidget* widget) {
    if (widget == nullptr) {
        return;
    }
    widget->setStyleSheet(QString("background: %1; color: %2; border: 2px solid %3; "
                                  "border-radius: 6px; padding: 4px; %4")
                                  .arg(FIELD, INK, BORDER, fontDeclaration(14)));
}

inline void applySlider(QSlider* slider) {
    if (slider == nullptr) {
        return;
    }
    slider->setStyleSheet(
            QString("QSlider::groove:horizontal { background: %1; height: 8px; "
                    "border-radius: 4px; } "
                    "QSlider::sub-page:horizontal { background: %2; border-radius: 4px; } "
                    "QSlider::handle:horizontal { background: %3; width: 16px; "
                    "margin: -4px 0; border-radius: 6px; border: 2px solid %4; }")
                    .arg(PARCHMENT, GOLD, GOLD, BORDER));
}

inline void applyCheckBox(QCheckBox* check) {
    if (check == nullptr) {
        return;
    }
    check->setStyleSheet(
            QString("QCheckBox { color: %1; %2 spacing: 8px; } "
                    "QCheckBox::indicator { width: 20px; height: 20px; border-radius: 5px; "
                    "border: 2px solid %3; background: %4; } "
                    "QCheckBox::indicator:checked { background: %5; border-color: %6; }")
                    .arg(INK, fontDeclaration(14, true), BORDER, LIGHT, GOLD, BORDER));
}

// HUD de la partida: etiquetas sobre fondo oscuro y botón/estado de error.
inline QString hudStyle() {
    return QString("padding: 4px; color: white; background: #202020; %1").arg(fontDeclaration(13));
}

inline void applyHudLabel(QLabel* label) {
    if (label != nullptr) {
        label->setStyleSheet(hudStyle());
    }
}

inline QString dangerStyle(bool bold = false) {
    return QString("padding: 4px; color: white; background: #8B0000; %1")
            .arg(fontDeclaration(13, bold));
}

inline void applyDangerLabel(QWidget* widget, bool bold = false) {
    if (widget != nullptr) {
        widget->setStyleSheet(dangerStyle(bold));
    }
}

// Ranuras de la hotbar y del cofre, tal como se ven en la partida.
inline QString hotbarSlotStyle(bool selected) {
    return selected ? QString("background: #ffe0a0; border: 2px solid #FFD700; border-radius: 6px; "
                              "color: #5a2a12; %1")
                              .arg(fontDeclaration(13, true)) :
                      QString("background: rgba(255, 238, 200, 220); border: 2px solid #8b5a2b; "
                              "border-radius: 6px; color: #5a2a12; %1")
                              .arg(fontDeclaration(13, true));
}

inline void applyHotbarSlot(QLabel* label, bool selected) {
    if (label != nullptr) {
        label->setStyleSheet(hotbarSlotStyle(selected));
    }
}

inline QString slotStyle() {
    return QString("border: 1px solid %1; background: rgba(0, 0, 0, 30);").arg(BORDER);
}

// Encabezados de tabla: mismo fondo claro que los campos, letra marrón y altura generosa.
inline QString tableHeaderStyle() {
    return QString("QHeaderView::section { background: %1; color: %2; "
                   "border: 1px solid %3; padding: 8px; %4 }")
            .arg(FIELD, TITLE, BORDER, fontDeclaration(16, true));
}

inline QString dimStyle() { return QString("background: rgb(0, 0, 0);"); }

// Avisos flotantes: mensajes verdes arriba a la izquierda y resultados de regalo a la derecha.
inline QString messageToastStyle() {
    return QString("padding: 6px; color: white; background: rgba(40, 90, 40, 220); "
                   "border: 1px solid #8f8; %1")
            .arg(fontDeclaration(12));
}

inline QString resultToastStyle(const QString& accent) {
    return QString("background: rgba(32, 24, 18, 235); border: 2px solid %1; "
                   "border-radius: 8px; %2")
            .arg(accent, fontDeclaration(12));
}

// Flechas de los selectores circulares; dos configuraciones heredadas (14/16 px) conviven.
inline QString arrowButtonStyle(int size, const QString& textColor, const QString& padding) {
    return QString("QPushButton { background: %1; color: %2; %3 border-radius: 4px; padding: %4; } "
                   "QPushButton:hover { background: %5; }")
            .arg(COPPER, textColor, fontDeclaration(size, true), padding, COPPER_HOVER);
}

inline void applyButton(QPushButton* button, int size = 14) {
    if (button == nullptr) {
        return;
    }
    button->setStyleSheet(QString("QPushButton { background: %1; color: %2; border: 2px solid %3; "
                                  "border-radius: 6px; %4 padding: 6px; } "
                                  "QPushButton:hover { background: %5; } "
                                  "QPushButton:disabled { background: #9e9387; color: #eee; }")
                                  .arg(LIGHT, INK, BORDER)
                                  .arg(fontDeclaration(size, true))
                                  .arg(GOLD));
}

}  // namespace UiTheme

#endif  // UI_THEME_H
