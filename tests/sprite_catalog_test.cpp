#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <set>
#include <string>

#include "common/map/SpriteCatalog.h"
#include "gtest/gtest.h"
#include "tests/png_header.h"


TEST(SpriteCatalogTest, HasSpritesInEveryCategory) {
    std::set<SpriteCategory> found;
    for (const SpriteDefinition& sprite: allSprites()) {
        found.insert(sprite.category);
    }

    EXPECT_TRUE(found.count(SpriteCategory::BUILDINGS));
    EXPECT_TRUE(found.count(SpriteCategory::TREES));
    EXPECT_TRUE(found.count(SpriteCategory::BUSHES));
    EXPECT_TRUE(found.count(SpriteCategory::DECORATION));
    EXPECT_TRUE(found.count(SpriteCategory::FENCES));
    EXPECT_TRUE(found.count(SpriteCategory::NPCS));
    EXPECT_TRUE(found.count(SpriteCategory::SIGNS));
    EXPECT_TRUE(found.count(SpriteCategory::DUNGEON_OBJECTS));
    EXPECT_TRUE(found.count(SpriteCategory::DOORS));
    EXPECT_TRUE(found.count(SpriteCategory::STAIRS));
    EXPECT_TRUE(found.count(SpriteCategory::BEDS));
}

TEST(SpriteCatalogTest, EverySpriteHasAUniqueNonEmptyId) {
    std::set<std::string> ids;
    for (const SpriteDefinition& sprite: allSprites()) {
        EXPECT_FALSE(sprite.id.empty());
        EXPECT_FALSE(sprite.name.empty()) << sprite.id;
        EXPECT_TRUE(ids.insert(sprite.id).second) << "id repetido: " << sprite.id;
    }
}

TEST(SpriteCatalogTest, FindSpriteByIdAndUnknownIdIsNull) {
    const SpriteDefinition* tree = findSprite("tree_a_1");

    ASSERT_NE(tree, nullptr);
    EXPECT_EQ(tree->id, "tree_a_1");
    EXPECT_EQ(findSprite("no_existe"), nullptr);
    EXPECT_EQ(findSprite(""), nullptr);
}

TEST(SpriteCatalogTest, SizeInCellsCoversTheWholeSprite) {
    for (const SpriteDefinition& sprite: allSprites()) {
        EXPECT_GE(sprite.widthCells, 1) << sprite.id;
        EXPECT_GE(sprite.heightCells, 1) << sprite.id;
        // La huella tiene que ser al menos tan grande como la imagen (repetida, si se repite).
        EXPECT_GE(sprite.widthCells * SPRITE_CELL_PIXELS, sprite.sourceWidth * sprite.repeatX)
                << sprite.id;
        EXPECT_GE(sprite.heightCells * SPRITE_CELL_PIXELS, sprite.sourceHeight * sprite.repeatY)
                << sprite.id;
    }
}

TEST(SpriteCatalogTest, SizeInCellsRoundsUp) {
    // El árbol A mide 32 x 34 píxeles: 2 celdas de ancho y 3 de alto (34 / 16 = 2,1 -> 3).
    const SpriteDefinition* tree = findSprite("tree_a_1");
    ASSERT_NE(tree, nullptr);

    EXPECT_EQ(tree->sourceWidth, 32);
    EXPECT_EQ(tree->sourceHeight, 34);
    EXPECT_EQ(tree->widthCells, 2);
    EXPECT_EQ(tree->heightCells, 3);
}

TEST(SpriteCatalogTest, EverySpriteRectangleFitsInsideItsImage) {
    const std::filesystem::path assets = std::filesystem::path(TALLER_SOURCE_DIR) / "assets";
    for (const SpriteDefinition& sprite: allSprites()) {
        uint32_t imageWidth = 0;
        uint32_t imageHeight = 0;
        ASSERT_TRUE(readPngSize(assets / sprite.sheet, imageWidth, imageHeight))
                << "no se pudo leer " << sprite.sheet << " (sprite " << sprite.id << ")";

        EXPECT_GE(sprite.sourceX, 0) << sprite.id;
        EXPECT_GE(sprite.sourceY, 0) << sprite.id;
        EXPECT_GT(sprite.sourceWidth, 0) << sprite.id;
        EXPECT_GT(sprite.sourceHeight, 0) << sprite.id;
        EXPECT_LE(static_cast<uint32_t>(sprite.sourceX + sprite.sourceWidth), imageWidth)
                << sprite.id << " se sale de " << sprite.sheet;
        EXPECT_LE(static_cast<uint32_t>(sprite.sourceY + sprite.sourceHeight), imageHeight)
                << sprite.id << " se sale de " << sprite.sheet;
    }
}

TEST(SpriteCatalogTest, ADoorIsInsideTheFootprintOfItsBuilding) {
    const SpriteDefinition* cabin = findSprite("cabin_house");
    ASSERT_NE(cabin, nullptr);

    EXPECT_TRUE(cabin->hasDoor());
    EXPECT_GE(cabin->doorCellX, 0);
    EXPECT_LT(cabin->doorCellX, cabin->widthCells);
    EXPECT_EQ(cabin->doorCellY, cabin->heightCells - 1);  // la puerta está en la fila de abajo
    EXPECT_FALSE(findSprite("tree_a_1")->hasDoor());
}

TEST(SpriteCatalogTest, TheThreeBuildingsOfTheGameAreInTheCatalog) {
    // La cabaña (granja), el mercado y el centro comunitario (pueblo).
    for (const char* id: {"cabin_house", "market_store", "community_center"}) {
        const SpriteDefinition* building = findSprite(id);
        ASSERT_NE(building, nullptr) << id;
        EXPECT_EQ(building->category, SpriteCategory::BUILDINGS) << id;
        EXPECT_TRUE(building->hasDoor()) << id;
        EXPECT_LT(building->doorCellX, building->widthCells) << id;
        EXPECT_EQ(building->doorCellY, building->heightCells - 1) << id;  // la puerta toca el suelo
    }
}

TEST(SpriteCatalogTest, TheTwoExtraCabinsAreInTheCatalog) {
    // Salen de la hoja de cabañas (3 columnas de 80 px y filas de 112 px): la de arriba a la
    // derecha y la de la segunda fila, última columna. Miden 5 x 7 celdas.
    for (const char* id: {"cabin_log_red", "cabin_green_arch"}) {
        const SpriteDefinition* cabin = findSprite(id);
        ASSERT_NE(cabin, nullptr) << id;
        EXPECT_EQ(cabin->category, SpriteCategory::BUILDINGS) << id;
        EXPECT_EQ(cabin->sourceWidth, 80) << id;
        EXPECT_EQ(cabin->sourceHeight, 112) << id;
        EXPECT_EQ(cabin->widthCells, 5) << id;
        EXPECT_EQ(cabin->heightCells, 7) << id;
        EXPECT_TRUE(cabin->hasDoor()) << id;
        EXPECT_EQ(cabin->doorCellY, 6) << id;  // la puerta toca el suelo
    }
    EXPECT_EQ(findSprite("cabin_log_red")->sourceX, 160);
    EXPECT_EQ(findSprite("cabin_log_red")->sourceY, 0);
    EXPECT_EQ(findSprite("cabin_green_arch")->sourceX, 160);
    EXPECT_EQ(findSprite("cabin_green_arch")->sourceY, 112);
}

TEST(SpriteCatalogTest, TheMerchantsUseTheFirstFrameOfTheirSheet) {
    // Columna 0, fila 0 de cada hoja de personaje: un rectángulo de 16 x 32 en la esquina de arriba
    // a la izquierda (1 celda de ancho y 2 de alto).
    for (const char* id: {"npc_marnie", "npc_clint", "npc_pierre", "npc_robin"}) {
        const SpriteDefinition* npc = findSprite(id);
        ASSERT_NE(npc, nullptr) << id;
        EXPECT_EQ(npc->category, SpriteCategory::NPCS) << id;
        EXPECT_EQ(npc->sourceX, 0) << id;
        EXPECT_EQ(npc->sourceY, 0) << id;
        EXPECT_EQ(npc->sourceWidth, 16) << id;
        EXPECT_EQ(npc->sourceHeight, 32) << id;
        EXPECT_EQ(npc->widthCells, 1) << id;
        EXPECT_EQ(npc->heightCells, 2) << id;
        EXPECT_FALSE(npc->hasDoor()) << id;
    }
}

TEST(SpriteCatalogTest, TheHousePiecesAreSeparateSprites) {
    for (const char* id:
         {"house_window_1", "house_window_2", "house_window_round", "house_window_flowers",
          "house_door_plain", "house_door_panel", "house_door_step", "house_chimney"}) {
        const SpriteDefinition* piece = findSprite(id);
        ASSERT_NE(piece, nullptr) << id;
        EXPECT_EQ(piece->sheet, "Farm/Environment/House.png") << id;
    }
}

TEST(SpriteCatalogTest, EveryBuildingDoorLeadsToItsZone) {
    // Al colocar un edificio se crea solo el marcador de su puerta, y necesita saber a dónde lleva.
    EXPECT_EQ(findSprite("cabin_house")->doorLeadsTo, MapZone::CABIN);
    EXPECT_EQ(findSprite("cabin_log_red")->doorLeadsTo, MapZone::CABIN);
    EXPECT_EQ(findSprite("cabin_green_arch")->doorLeadsTo, MapZone::CABIN);
    EXPECT_EQ(findSprite("market_store")->doorLeadsTo, MapZone::TOWN_MARKET);
    EXPECT_EQ(findSprite("community_center")->doorLeadsTo, MapZone::COMMUNITY_CENTER);

    // Solo las cabañas marcan "acá está la cabaña de los jugadores".
    EXPECT_TRUE(findSprite("cabin_house")->isCabin);
    EXPECT_TRUE(findSprite("cabin_log_red")->isCabin);
    EXPECT_TRUE(findSprite("cabin_green_arch")->isCabin);
    EXPECT_FALSE(findSprite("market_store")->isCabin);
    EXPECT_FALSE(findSprite("community_center")->isCabin);
    EXPECT_FALSE(findSprite("tree_a_1")->doorLeadsTo.has_value());
}

TEST(SpriteCatalogTest, EveryObjectOfTheOldObjectsSheetIsNowASprite) {
    // La hoja de tiles de objetos dejó de ofrecerse en la paleta: todo lo que tenía es un sprite.
    for (const char* id: {"lamp_red", "lamp_blue", "torch_gray", "torch_orange", "torch_blue",
                          "bench", "pot_blue", "pot_green", "pot_orange", "pot_tied", "pot_brown",
                          "chest_big", "chest_medium", "chest_small", "crate_planks_big",
                          "crate_planks_medium", "crate_planks_small", "bag", "basket"}) {
        EXPECT_NE(findSprite(id), nullptr) << id;
    }
    const auto& sprites = allSprites();
    const auto signs = std::count_if(sprites.begin(), sprites.end(), [](const SpriteDefinition& s) {
        return s.category == SpriteCategory::SIGNS;
    });
    EXPECT_EQ(signs, 16);  // la hoja trae 4 x 4 carteles
}

TEST(SpriteCatalogTest, EveryObjectOfTheDungeonSheetIsASprite) {
    // De Dungeon_Tileset.png solo se ofrecen como tiles las paredes y los suelos; lo demás
    // (portones, escalera, cofres, pociones, llaves, antorchas...) es un sprite.
    for (const char* id:
         {"dungeon_chest_wood", "dungeon_chest_reinforced", "dungeon_potion_blue",
          "dungeon_key_gold", "dungeon_torch_wall_1", "dungeon_skull", "dungeon_cobweb_big"}) {
        const SpriteDefinition* sprite = findSprite(id);
        ASSERT_NE(sprite, nullptr) << id;
        EXPECT_EQ(sprite->category, SpriteCategory::DUNGEON_OBJECTS) << id;
        EXPECT_EQ(sprite->sheet, "Caverns/Environment/Dungeon_Tileset.png") << id;
    }
    // Los portones y la escalera de esa hoja son puertas y escalera: van en sus categorías.
    EXPECT_EQ(findSprite("dungeon_gate_double")->category, SpriteCategory::DOORS);
    EXPECT_EQ(findSprite("dungeon_ladder")->category, SpriteCategory::STAIRS);
    // El portón ocupa dos celdas de la hoja: 32 x 16 píxeles.
    EXPECT_EQ(findSprite("dungeon_gate_double")->widthCells, 2);
    EXPECT_EQ(findSprite("dungeon_gate_double")->heightCells, 1);
}

TEST(SpriteCatalogTest, DoorsAndStairsCreateTheirMarkerAndHaveADoorCell) {
    // Una puerta o escalera suelta crea su marcador al colocarla, y el lugar de la puerta (la celda
    // de abajo del dibujo) necesita espacio libre enfrente, igual que un edificio.
    for (const SpriteDefinition& sprite: allSprites()) {
        if (sprite.category == SpriteCategory::DOORS) {
            EXPECT_EQ(sprite.createsMarker, MarkerType::DOOR) << sprite.id;
        }
        if (sprite.category == SpriteCategory::STAIRS) {
            EXPECT_EQ(sprite.createsMarker, MarkerType::STAIRS) << sprite.id;
        }
        if (sprite.category == SpriteCategory::DOORS || sprite.category == SpriteCategory::STAIRS) {
            EXPECT_TRUE(sprite.hasDoor()) << sprite.id;
            EXPECT_EQ(sprite.doorCellY, sprite.heightCells - 1) << sprite.id;
            // Una puerta suelta no sabe a dónde lleva: se le pregunta al usuario al colocarla.
            EXPECT_FALSE(sprite.doorLeadsTo.has_value()) << sprite.id;
        }
    }
    EXPECT_NE(findSprite("interior_door"), nullptr);
    EXPECT_NE(findSprite("house_door_panel"), nullptr);
}

TEST(SpriteCatalogTest, LongLaddersAreTheLadderRepeatedVertically) {
    // La escalera de madera tiene los rieles sin cortar arriba y abajo: apilada se ve como una sola
    // escalera más larga. Hay de 1, 2 y 3 tramos, todas de 1 celda de ancho.
    const SpriteDefinition* one = findSprite("dungeon_ladder");
    const SpriteDefinition* two = findSprite("dungeon_ladder_long_2");
    const SpriteDefinition* three = findSprite("dungeon_ladder_long_3");
    ASSERT_NE(one, nullptr);
    ASSERT_NE(two, nullptr);
    ASSERT_NE(three, nullptr);

    EXPECT_EQ(one->repeatY, 1);
    EXPECT_EQ(two->repeatY, 2);
    EXPECT_EQ(three->repeatY, 3);
    for (const SpriteDefinition* ladder: {one, two, three}) {
        EXPECT_EQ(ladder->category, SpriteCategory::STAIRS) << ladder->id;
        EXPECT_EQ(ladder->createsMarker, MarkerType::STAIRS) << ladder->id;
        EXPECT_EQ(ladder->repeatX, 1) << ladder->id;
        EXPECT_EQ(ladder->widthCells, 1) << ladder->id;
        // Todas usan el mismo recorte de la hoja.
        EXPECT_EQ(ladder->sourceX, one->sourceX) << ladder->id;
        EXPECT_EQ(ladder->sourceY, one->sourceY) << ladder->id;
        // Y la puerta (el lugar de la escalera) está siempre en la fila de abajo.
        EXPECT_EQ(ladder->doorCellY, ladder->heightCells - 1) << ladder->id;
    }
    EXPECT_EQ(one->heightCells, 1);
    EXPECT_EQ(two->heightCells, 2);
    EXPECT_EQ(three->heightCells, 3);
}

TEST(SpriteCatalogTest, MostSpritesAreNotRepeated) {
    for (const SpriteDefinition& sprite: allSprites()) {
        if (sprite.id.rfind("dungeon_ladder", 0) == 0) {
            continue;
        }
        EXPECT_EQ(sprite.repeatX, 1) << sprite.id;
        EXPECT_EQ(sprite.repeatY, 1) << sprite.id;
    }
}

TEST(SpriteCatalogTest, BedsCreateABedMarker) {
    const SpriteDefinition* single = findSprite("bed_single");
    const SpriteDefinition* twin = findSprite("bed_double");
    ASSERT_NE(single, nullptr);
    ASSERT_NE(twin, nullptr);

    EXPECT_EQ(single->category, SpriteCategory::BEDS);
    EXPECT_EQ(single->createsMarker, MarkerType::BED);
    EXPECT_EQ(twin->createsMarker, MarkerType::BED);
    EXPECT_EQ(single->widthCells, 2);  // 18 x 34 píxeles
    EXPECT_EQ(single->heightCells, 3);
    EXPECT_FALSE(single->hasDoor());  // una cama no tiene puerta
}

TEST(SpriteCatalogTest, EachMerchantCreatesItsNpcMarker) {
    EXPECT_EQ(findSprite("npc_marnie")->createsMarker, MarkerType::NPC);
    EXPECT_EQ(findSprite("npc_marnie")->npcType, NpcType::MARNIE);
    EXPECT_EQ(findSprite("npc_clint")->npcType, NpcType::CLINT);
    EXPECT_EQ(findSprite("npc_pierre")->npcType, NpcType::PIERRE);
    EXPECT_EQ(findSprite("npc_robin")->npcType, NpcType::ROBIN);
    EXPECT_FALSE(findSprite("tree_a_1")->createsMarker.has_value());
}

TEST(SpriteCatalogTest, EveryTreeIsInTheTreesCategory) {
    // Los árboles (8) y los arbustos (2) reemplazan a las hojas de tiles de bosque y arbustos.
    int trees = 0;
    int bushes = 0;
    for (const SpriteDefinition& sprite: allSprites()) {
        trees += sprite.category == SpriteCategory::TREES ? 1 : 0;
        bushes += sprite.category == SpriteCategory::BUSHES ? 1 : 0;
    }
    EXPECT_EQ(trees, 8);
    EXPECT_EQ(bushes, 2);
}

TEST(SpriteCatalogTest, BuildingsHaveTheirRealSize) {
    // Medidas tomadas de las imágenes: el mercado mide 160 x 144 píxeles (10 x 9 celdas) y el
    // centro comunitario 192 x 160 (12 x 10 celdas).
    const SpriteDefinition* market = findSprite("market_store");
    const SpriteDefinition* center = findSprite("community_center");
    ASSERT_NE(market, nullptr);
    ASSERT_NE(center, nullptr);

    EXPECT_EQ(market->widthCells, 10);
    EXPECT_EQ(market->heightCells, 9);
    EXPECT_EQ(center->widthCells, 12);
    EXPECT_EQ(center->heightCells, 10);
}

TEST(SpriteCatalogTest, EveryCategoryHasASpanishName) {
    EXPECT_EQ(spriteCategoryName(SpriteCategory::BUILDINGS), "Edificios");
    EXPECT_EQ(spriteCategoryName(SpriteCategory::TREES), "Árboles");
    EXPECT_EQ(spriteCategoryName(SpriteCategory::BUSHES), "Arbustos");
    EXPECT_EQ(spriteCategoryName(SpriteCategory::DECORATION), "Decoración");
    EXPECT_EQ(spriteCategoryName(SpriteCategory::FENCES), "Vallas");
    EXPECT_EQ(spriteCategoryName(SpriteCategory::NPCS), "Comerciantes");
    EXPECT_EQ(spriteCategoryName(SpriteCategory::SIGNS), "Carteles");
    EXPECT_EQ(spriteCategoryName(SpriteCategory::DUNGEON_OBJECTS), "Objetos de mazmorra");
    EXPECT_EQ(spriteCategoryName(SpriteCategory::DOORS), "Puertas");
    EXPECT_EQ(spriteCategoryName(SpriteCategory::STAIRS), "Escaleras");
    EXPECT_EQ(spriteCategoryName(SpriteCategory::BEDS), "Camas");
}
