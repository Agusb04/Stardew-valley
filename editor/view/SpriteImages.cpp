#include "editor/view/SpriteImages.h"

#include <QPainter>

QPixmap SpriteImages::pixmap(const SpriteDefinition& sprite) const {
    const QString id = QString::fromStdString(sprite.id);
    const auto ready = cropped.constFind(id);
    if (ready != cropped.constEnd()) {
        return ready.value();
    }

    const QString path = assetsDir + "/" + QString::fromStdString(sprite.sheet);
    if (!sheets.contains(path)) {
        sheets.insert(path, QPixmap(path));
    }
    const QPixmap& sheet = sheets[path];
    if (sheet.isNull()) {
        return QPixmap();
    }
    const QPixmap piece =
            sheet.copy(sprite.sourceX, sprite.sourceY, sprite.sourceWidth, sprite.sourceHeight);

    QPixmap result = piece;
    if (sprite.repeatX > 1 || sprite.repeatY > 1) {
        result = QPixmap(piece.width() * sprite.repeatX, piece.height() * sprite.repeatY);
        result.fill(Qt::transparent);
        QPainter painter(&result);
        for (int row = 0; row < sprite.repeatY; ++row) {
            for (int column = 0; column < sprite.repeatX; ++column) {
                painter.drawPixmap(column * piece.width(), row * piece.height(), piece);
            }
        }
    }
    cropped.insert(id, result);
    return result;
}
