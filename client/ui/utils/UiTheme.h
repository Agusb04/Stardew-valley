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
inline constexpr const char* ERROR = "#a11";
inline constexpr const char* FONT_FAMILY = "DejaVu Serif";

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
    widget->setStyleSheet(QString("background: #FFF8E7; color: %1; border: 2px solid %2; "
                                  "border-radius: 6px; padding: 4px; %3")
                                  .arg(INK, BORDER, fontDeclaration(14)));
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
