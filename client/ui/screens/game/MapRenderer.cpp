#include "MapRenderer.h"

#include <QImage>
#include <cmath>
#include <memory>
#include <string>

#include "common/constants/model/TileMap.h"

MapRenderer::TileRegion MapRenderer::getTileRegion(int tileId) {
    // Tilesets_Farmhouse.png = 192x352, tiles de 16x16 (12 columnas x 22 filas)
    switch (tileId) {
        case TileMap::GRASS:
            return {0, 0, 16, 16};
        case TileMap::WALL:
            return {16, 0, 16, 16};
        case TileMap::DIRT:
            return {32, 0, 16, 16};
        case TileMap::WATER:
            return {48, 0, 16, 16};
        case TileMap::WOOD:
            return {64, 0, 16, 16};
    }
    return {0, 0, 16, 16};  // default: pasto
}

bool MapRenderer::load(SDL2pp::Renderer& renderer, const std::string& tilesetPath) {
    QImage image(tilesetPath.c_str());
    if (image.isNull())
        return false;

    const QImage rgba = image.convertToFormat(QImage::Format_RGBA8888);
    SDL2pp::Surface surface(const_cast<uchar*>(rgba.constBits()), rgba.width(), rgba.height(), 32,
                            rgba.bytesPerLine(), 0x000000ffu, 0x0000ff00u, 0x00ff0000u,
                            0xff000000u);
    tileset = std::make_unique<SDL2pp::Texture>(renderer, surface);
    tileset->SetBlendMode(SDL_BLENDMODE_BLEND);
    return true;
}

void MapRenderer::render(SDL2pp::Renderer& renderer, const SDL2pp::Point& viewport, float cameraX,
                         float cameraY) {
    if (!tileset)
        return;

    constexpr int TILE_PX = 32;

    const int halfCols = viewport.x / (2 * TILE_PX) + 2;
    const int halfRows = viewport.y / (2 * TILE_PX) + 2;
    const int firstX = static_cast<int>(std::floor(cameraX)) - halfCols;
    const int firstY = static_cast<int>(std::floor(cameraY)) - halfRows;

    for (int row = 0; row <= 2 * halfRows; ++row) {
        for (int col = 0; col <= 2 * halfCols; ++col) {
            const int tileX = firstX + col;
            const int tileY = firstY + row;

            int tileId = TileMap::getTileId(tileX, tileY);
            if (tileId < 0)
                continue;  // fuera del mapa

            TileRegion region = getTileRegion(tileId);
            SDL2pp::Rect source(region.x, region.y, region.w, region.h);

            const int dstX =
                    static_cast<int>(std::floor((tileX - cameraX) * TILE_PX)) + viewport.x / 2;
            const int dstY =
                    static_cast<int>(std::floor((tileY - cameraY) * TILE_PX)) + viewport.y / 2;
            renderer.Copy(*tileset, source, SDL2pp::Rect(dstX, dstY, TILE_PX, TILE_PX));
        }
    }
}

void MapRenderer::shutdown() { tileset.reset(); }
