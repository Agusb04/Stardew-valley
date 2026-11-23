#ifndef TILE_MAP_H
#define TILE_MAP_H
#include <cstdint>

namespace TileMap {

// Dimensiones del mapa (en tiles). Debe cubrir FARM_SIZE (1000).
constexpr int MAP_WIDTH = 1001;
constexpr int MAP_HEIGHT = 1001;

// Tile IDs
enum TileId : uint8_t {
    GRASS = 0,
    WALL = 1,
    DIRT = 2,
    WATER = 3,
    WOOD = 4,
};

// Devuelve el tile ID en (tileX, tileY). Fuera del mapa = -1.
inline int getTileId(int tileX, int tileY) {
    if (tileX < 0 || tileY < 0 || tileX >= MAP_WIDTH || tileY >= MAP_HEIGHT)
        return -1;

    // Casa en (100,100) → madera
    if (tileX >= 98 && tileX <= 102 && tileY >= 98 && tileY <= 102)
        return WOOD;

    if (tileY == 105 && tileX >= 100 && tileX <= 105)
        return DIRT;

    if (tileX >= 28 && tileX <= 32 && tileY >= 28 && tileY <= 32)
        return WATER;

    // Borde del mapa
    if (tileX == 0 || tileY == 0 || tileX == MAP_WIDTH - 1 || tileY == MAP_HEIGHT - 1)
        return WALL;

    return GRASS;
}

// Un tile es caminable si no es muro, agua, ni fuera del mapa
inline bool isWalkable(int tileId) { return tileId == GRASS || tileId == DIRT || tileId == WOOD; }

}  // namespace TileMap
#endif
