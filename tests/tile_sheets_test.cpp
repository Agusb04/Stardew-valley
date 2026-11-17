#include <cstdint>
#include <filesystem>
#include <set>
#include <string>
#include <vector>

#include "common/map/TileSheets.h"
#include "gtest/gtest.h"
#include "tests/png_header.h"

TEST(TileSheetsTest, GroundSheetsKeepTheirAgreedNumbers) {
    // ESTE TEST PROTEGE LOS MAPAS YA GUARDADOS. Un mapa guarda el NÚMERO de cada tile, y ese número
    // significa "el tile tal de la hoja tal" solo mientras las hojas estén en este orden y con
    // estos tamaños. Si hace falta una hoja nueva, se agrega AL FINAL; nunca se reordenan ni se
    // sacan las que están. Si este test falla, los mapas guardados cambiarían de dibujo sin avisar.
    //
    // (Hubo dos hojas más, "bosque" y "arbustos", que se sacaron el mismo día que se agregaron,
    // cuando todavía no las usaba ningún mapa, porque los árboles y arbustos pasaron a ser
    // sprites.)
    const std::vector<TileSheet>& sheets = groundTileSheets();
    ASSERT_EQ(sheets.size(), 2u);

    EXPECT_EQ(sheets[0].id, "ground");
    EXPECT_EQ(sheets[0].firstTile, 1);  // los mapas anteriores a las otras hojas usan estos números
    EXPECT_EQ(sheets[0].tileCount(), 256);

    EXPECT_EQ(sheets[1].id, "dungeon");
    EXPECT_EQ(sheets[1].firstTile, 257);
    EXPECT_EQ(sheets[1].tileCount(), 100);
}

TEST(TileSheetsTest, NumbersAreContiguousWithoutGaps) {
    int expectedFirst = 1;
    for (const TileSheet& sheet: groundTileSheets()) {
        EXPECT_EQ(sheet.firstTile, expectedFirst) << sheet.id;
        expectedFirst += sheet.tileCount();
    }
}

TEST(TileSheetsTest, IdsAreUniqueAndNamesAreNotEmpty) {
    std::set<std::string> ids;
    for (const TileSheet& sheet: groundTileSheets()) {
        EXPECT_TRUE(ids.insert(sheet.id).second) << "id repetido: " << sheet.id;
        EXPECT_FALSE(sheet.name.empty()) << sheet.id;
        EXPECT_FALSE(sheet.file.empty()) << sheet.id;
    }
}

TEST(TileSheetsTest, TheGridMatchesTheRealImage) {
    const std::filesystem::path assets = std::filesystem::path(TALLER_SOURCE_DIR) / "assets";
    for (const TileSheet& sheet: groundTileSheets()) {
        uint32_t width = 0;
        uint32_t height = 0;
        ASSERT_TRUE(readPngSize(assets / sheet.file, width, height)) << sheet.file;

        // Los tiles miden 16 px; lo que sobre en el borde de la imagen no cuenta como tile.
        EXPECT_EQ(static_cast<uint32_t>(sheet.columns), width / TILE_SHEET_TILE_PIXELS) << sheet.id;
        EXPECT_EQ(static_cast<uint32_t>(sheet.rows), height / TILE_SHEET_TILE_PIXELS) << sheet.id;
    }
}

TEST(TileSheetsTest, SheetOfTileFindsTheRightSheetAndPosition) {
    // Tile 1: el primero de la hoja de suelo.
    const TileSheet* first = sheetOfTile(1);
    ASSERT_NE(first, nullptr);
    EXPECT_EQ(first->id, "ground");
    EXPECT_EQ(localTileIndex(*first, 1), 1);

    // Tile 256: el último de la hoja de suelo. 257: el primero de la mazmorra.
    EXPECT_EQ(sheetOfTile(256)->id, "ground");
    EXPECT_EQ(localTileIndex(*sheetOfTile(256), 256), 256);
    EXPECT_EQ(sheetOfTile(257)->id, "dungeon");
    EXPECT_EQ(localTileIndex(*sheetOfTile(257), 257), 1);
    EXPECT_EQ(localTileIndex(*sheetOfTile(300), 300), 44);  // 300 - 256

    // El último tile que existe es el último de la hoja de la mazmorra (el 356).
    const TileSheet& last = groundTileSheets().back();
    EXPECT_EQ(last.firstTile + last.tileCount() - 1, 356);
    EXPECT_EQ(sheetOfTile(356)->id, "dungeon");
}

TEST(TileSheetsTest, TheGroundSheetOffersEveryTile) {
    const TileSheet& ground = groundTileSheets()[0];

    for (int local = 1; local <= ground.tileCount(); ++local) {
        EXPECT_TRUE(isTileOffered(ground, local)) << local;
    }
}

TEST(TileSheetsTest, TheDungeonSheetOffersOnlyWallsAndFloors) {
    // La hoja de la mazmorra mezcla paredes y suelos con objetos (cofres, pociones, portones...).
    // Los objetos son sprites, así que en la paleta solo se ofrecen las paredes y los suelos. Los
    // números de los tiles no cambian: solo se esconden los que ya no se deben poder elegir.
    const TileSheet& dungeon = groundTileSheets()[1];
    // Posición dentro de la hoja (empezando en 1) de la celda (columna, fila): fila * 10 + columna
    // + 1.
    auto local = [](int column, int row) { return row * 10 + column + 1; };

    EXPECT_TRUE(isTileOffered(dungeon, local(1, 1)));  // suelo
    EXPECT_TRUE(isTileOffered(dungeon, local(1, 0)));  // pared
    EXPECT_TRUE(isTileOffered(dungeon, local(0, 0)));  // marco
    EXPECT_TRUE(
            isTileOffered(dungeon, local(7, 1)));  // suelo, de la esquina de arriba a la derecha
    EXPECT_TRUE(isTileOffered(dungeon, local(9, 7)));  // suelo

    EXPECT_FALSE(isTileOffered(dungeon, local(0, 8)));  // cofre
    EXPECT_FALSE(isTileOffered(dungeon, local(9, 3)));  // escalera
    EXPECT_FALSE(isTileOffered(dungeon, local(6, 3)));  // portón
    EXPECT_FALSE(isTileOffered(dungeon, local(7, 9)));  // poción
    EXPECT_FALSE(isTileOffered(dungeon, local(4, 6)));  // telaraña
}

TEST(TileSheetsTest, EmptyAndOutOfRangeTilesHaveNoSheet) {
    EXPECT_EQ(sheetOfTile(0), nullptr);  // 0 significa "vacío"
    EXPECT_EQ(sheetOfTile(-1), nullptr);
    const TileSheet& last = groundTileSheets().back();
    EXPECT_EQ(sheetOfTile(last.firstTile + last.tileCount()), nullptr);
    EXPECT_EQ(sheetOfTile(357), nullptr);  // ya no existen las hojas de bosque ni de arbustos
    EXPECT_EQ(sheetOfTile(65535), nullptr);
}

TEST(TileSheetsTest, GlobalNumberIsBuiltFromSheetAndPosition) {
    const TileSheet* dungeon = &groundTileSheets()[1];

    EXPECT_EQ(globalTileNumber(*dungeon, 1), 257);
    EXPECT_EQ(globalTileNumber(*dungeon, 100), 356);
    // Ida y vuelta: del número global a la posición en la hoja y de nuevo al número global.
    EXPECT_EQ(globalTileNumber(*sheetOfTile(300), localTileIndex(*sheetOfTile(300), 300)), 300);
}
