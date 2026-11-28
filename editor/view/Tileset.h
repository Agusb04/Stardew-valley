#pragma once

#include <QHash>
#include <QImage>
#include <QPixmap>
#include <QString>
#include <cstdint>

class Tileset {
public:

    static constexpr int TILE_SIZE = 16;

    explicit Tileset(const QString& imagePath);

    bool isLoaded() const { return !image.isNull(); }

    int columns() const { return image.width() / TILE_SIZE; }
    int rows() const { return image.height() / TILE_SIZE; }

    const QPixmap& sheet() const { return sheetPixmap; }

    QPixmap tile(int index) const;

    int firstUsedTile() const;

private:

    bool isTileEmpty(int index) const;

    QImage image;
    QPixmap sheetPixmap;

    mutable QHash<int, QPixmap> cache;
};
