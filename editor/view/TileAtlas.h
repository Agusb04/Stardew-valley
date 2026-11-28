#pragma once

#include <QPixmap>
#include <QString>
#include <memory>
#include <vector>

#include "editor/view/Tileset.h"

class TileAtlas {
public:

    explicit TileAtlas(const QString& assetsDir);

    bool isLoaded() const;

    const Tileset& sheetImage(std::size_t sheetIndex) const { return *images[sheetIndex]; }

    QPixmap tile(int globalNumber) const;

    int firstUsedTile() const;

private:
    std::vector<std::unique_ptr<Tileset>> images;
};
