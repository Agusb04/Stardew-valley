#pragma once

#include <string>
#include <vector>

struct TileSheet {
    std::string id;
    std::string name;
    std::string file;
    int columns = 0;
    int rows = 0;
    int firstTile = 0;

    int tileCount() const { return columns * rows; }
};

const std::vector<TileSheet>& groundTileSheets();

const TileSheet* sheetOfTile(int tile);

int localTileIndex(const TileSheet& sheet, int tile);

bool isTileOffered(const TileSheet& sheet, int localIndex);

int globalTileNumber(const TileSheet& sheet, int localIndex);
