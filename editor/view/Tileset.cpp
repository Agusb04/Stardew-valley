#include "editor/view/Tileset.h"

Tileset::Tileset(const QString& imagePath):
        image(imagePath), sheetPixmap(QPixmap::fromImage(image)) {}

QPixmap Tileset::tile(int index) const {
    if (index < 1 || index > columns() * rows()) {
        return QPixmap();
    }
    const auto found = cache.constFind(index);
    if (found != cache.constEnd()) {
        return found.value();
    }

    // Posición del cuadradito en la imagen: el tile 1 es el primero, así que se resta 1.
    const int position = index - 1;
    const int left = (position % columns()) * TILE_SIZE;
    const int top = (position / columns()) * TILE_SIZE;
    const QPixmap cropped = sheetPixmap.copy(left, top, TILE_SIZE, TILE_SIZE);
    cache.insert(index, cropped);
    return cropped;
}

bool Tileset::isTileEmpty(int index) const {
    const int position = index - 1;
    const int left = (position % columns()) * TILE_SIZE;
    const int top = (position / columns()) * TILE_SIZE;
    for (int y = top; y < top + TILE_SIZE; ++y) {
        for (int x = left; x < left + TILE_SIZE; ++x) {
            if (qAlpha(image.pixel(x, y)) != 0) {
                return false;
            }
        }
    }
    return true;
}

int Tileset::firstUsedTile() const {
    for (int index = 1; index <= columns() * rows(); ++index) {
        if (!isTileEmpty(index)) {
            return index;
        }
    }
    return 1;
}
