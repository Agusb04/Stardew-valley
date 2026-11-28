#pragma once

#include <string>
#include <vector>

inline constexpr int TILE_SHEET_TILE_PIXELS = 16;

struct TileSheet {
    std::string id;
    std::string name;
    std::string file;
    int columns;
    int rows;
    int firstTile;

    int tileCount() const { return columns * rows; }
};

const std::vector<TileSheet>& groundTileSheets();

const TileSheet* sheetOfTile(int tile);

int localTileIndex(const TileSheet& sheet, int tile);

bool isTileOffered(const TileSheet& sheet, int localIndex);

int globalTileNumber(const TileSheet& sheet, int localIndex);
