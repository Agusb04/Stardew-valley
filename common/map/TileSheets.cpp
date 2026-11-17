#include "common/map/TileSheets.h"

#include <algorithm>
#include <string>
#include <vector>

namespace {

// LA TABLA DE HOJAS. El primer tile de cada una (firstTile) es el siguiente al último de la
// anterior. Los tamaños (columnas y filas) son los de la imagen dividida en tiles de 16 píxeles; un
// test comprueba que coincidan con la imagen real.
std::vector<TileSheet> buildSheets() {
    std::vector<TileSheet> sheets = {
            // id, nombre, imagen, columnas, filas, primer tile
            {"ground", "Suelo", "Farm/Environment/ground_01_16x16.png", 16, 16, 1},
            {"dungeon", "Mazmorra", "Caverns/Environment/Dungeon_Tileset.png", 10, 10, 257},
    };
    return sheets;
}

}  // namespace

const std::vector<TileSheet>& groundTileSheets() {
    static const std::vector<TileSheet> sheets = buildSheets();  // se arma una sola vez
    return sheets;
}

const TileSheet* sheetOfTile(int tile) {
    const std::vector<TileSheet>& sheets = groundTileSheets();
    const auto found = std::find_if(sheets.begin(), sheets.end(), [tile](const TileSheet& sheet) {
        return tile >= sheet.firstTile && tile < sheet.firstTile + sheet.tileCount();
    });
    return found == sheets.end() ? nullptr : &*found;
}

bool isTileOffered(const TileSheet& sheet, int localIndex) {
    if (sheet.id != "dungeon") {
        return true;  // las demás hojas son solo de suelo: se ofrecen enteras
    }
    // En la hoja de la mazmorra (10 x 10 tiles) los objetos están en estas celdas (columna, fila).
    const int column = (localIndex - 1) % sheet.columns;
    const int row = (localIndex - 1) / sheet.columns;
    if (row >= 8) {
        return false;  // las dos últimas filas: cofres, monedas, pociones, llaves, antorchas...
    }
    const bool gatesLadderAndBeams = column >= 6 && row >= 3 && row <= 5;
    const bool websBonesAndOrnaments = (row == 6 && (column == 4 || column == 5 || column == 6 ||
                                                     column == 7 || column == 8)) ||
                                       (row == 7 && column >= 4 && column <= 7);
    return !(gatesLadderAndBeams || websBonesAndOrnaments);
}

int localTileIndex(const TileSheet& sheet, int tile) { return tile - sheet.firstTile + 1; }

int globalTileNumber(const TileSheet& sheet, int localIndex) {
    return sheet.firstTile + localIndex - 1;
}
