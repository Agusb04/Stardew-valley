#ifndef PIXEL_TEXT_H
#define PIXEL_TEXT_H
#pragma once

#include <QColor>
#include <QPoint>
#include <QSize>
#include <QString>

class QPainter;

// Dibuja texto con la tipografía bitmap 5x7 de PixelFontMap, teñida y escalada sin antialiasing.
namespace PixelText {

QSize size(const QString& text, int scale = 2);
void draw(QPainter& painter, const QString& text, QPoint topLeft, const QColor& ink, int scale = 2);

}  // namespace PixelText

#endif  // PIXEL_TEXT_H
