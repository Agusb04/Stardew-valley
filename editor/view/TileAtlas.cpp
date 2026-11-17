#include "editor/view/TileAtlas.h"

#include <memory>

#include "common/map/TileSheets.h"

TileAtlas::TileAtlas(const QString& assetsDir) {
    for (const TileSheet& sheet: groundTileSheets()) {
        // cppcheck-suppress useStlAlgorithm ; un bucle simple se entiende mejor que std::transform
        images.push_back(
                std::make_unique<Tileset>(assetsDir + "/" + QString::fromStdString(sheet.file)));
    }
}

bool TileAtlas::isLoaded() const { return !images.empty() && images.front()->isLoaded(); }

QPixmap TileAtlas::tile(int globalNumber) const {
    const TileSheet* sheet = sheetOfTile(globalNumber);
    if (sheet == nullptr) {
        return QPixmap();
    }
    // Posición de la hoja en la tabla: se calcula restando el comienzo de la lista.
    const auto sheetIndex = static_cast<std::size_t>(sheet - groundTileSheets().data());
    const Tileset& image = *images[sheetIndex];
    if (!image.isLoaded()) {
        return QPixmap();
    }
    return image.tile(localTileIndex(*sheet, globalNumber));
}

int TileAtlas::firstUsedTile() const {
    if (!isLoaded()) {
        return 1;
    }
    return globalTileNumber(groundTileSheets().front(), images.front()->firstUsedTile());
}
