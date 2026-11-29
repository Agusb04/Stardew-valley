#include "PixelText.h"

#include <QPainter>

#include "common/constants/ui/PixelFontMap.h"

namespace PixelText {

namespace {
constexpr int GLYPH_W = 5;
constexpr int GLYPH_H = 7;
constexpr int ADVANCE = 6;  // 5 columnas + 1 de separación

int glyphIndex(QChar character) {
    const ushort code = character.unicode();
    if (code < 32 || code > 255) {
        return '?' - 32;
    }
    return static_cast<int>(code - 32);
}
}  // namespace

QSize size(const QString& text, int scale) {
    if (text.isEmpty()) {
        return QSize(0, 0);
    }
    return QSize((text.size() * ADVANCE - 1) * scale, GLYPH_H * scale);
}

void draw(QPainter& painter, const QString& text, QPoint topLeft, const QColor& ink, int scale) {
    int x = topLeft.x();
    for (const QChar character: text) {
        const PixelGlyph& glyph = PIXEL_FONT[glyphIndex(character)];
        for (int row = 0; row < GLYPH_H; ++row) {
            for (int col = 0; col < GLYPH_W; ++col) {
                if ((glyph.rows[row] & (1 << (GLYPH_W - 1 - col))) == 0) {
                    continue;
                }
                painter.fillRect(x + col * scale, topLeft.y() + row * scale, scale, scale, ink);
            }
        }
        x += ADVANCE * scale;
    }
}

}  // namespace PixelText
