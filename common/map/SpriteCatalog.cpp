#include "common/map/SpriteCatalog.h"

#include <algorithm>
#include <iterator>
#include <string>
#include <utility>
#include <vector>

namespace {
int cellsFor(int pixels) { return (pixels + SPRITE_CELL_PIXELS - 1) / SPRITE_CELL_PIXELS; }

SpriteDefinition makeSprite(const char* id, const char* name, SpriteCategory category,
                            const char* sheet, int x, int y, int width, int height) {
    SpriteDefinition sprite{};
    sprite.id = id;
    sprite.name = name;
    sprite.category = category;
    sprite.sheet = sheet;
    sprite.sourceX = x;
    sprite.sourceY = y;
    sprite.sourceWidth = width;
    sprite.sourceHeight = height;
    sprite.widthCells = cellsFor(width);
    sprite.heightCells = cellsFor(height);
    return sprite;
}

SpriteDefinition repeated(SpriteDefinition sprite, int columns, int rows) {
    sprite.repeatX = columns;
    sprite.repeatY = rows;
    sprite.widthCells = cellsFor(sprite.sourceWidth * columns);
    sprite.heightCells = cellsFor(sprite.sourceHeight * rows);
    return sprite;
}

SpriteDefinition asDoor(SpriteDefinition sprite, MarkerType marker) {
    sprite.createsMarker = marker;
    sprite.doorCellX = 0;
    sprite.doorCellY = sprite.heightCells - 1;
    return sprite;
}

SpriteDefinition asBed(SpriteDefinition sprite) {
    sprite.createsMarker = MarkerType::BED;
    return sprite;
}

SpriteDefinition asMerchant(SpriteDefinition sprite, NpcType npc) {
    sprite.createsMarker = MarkerType::NPC;
    sprite.npcType = npc;
    return sprite;
}

void addBuildingsAndNature(std::vector<SpriteDefinition>& sprites) {
    using C = SpriteCategory;

    using C = SpriteCategory;

    SpriteDefinition cabin = makeSprite("cabin_house", "Cabaña", C::BUILDINGS,
                                        "Farm/Environment/House.png", 148, 3, 72, 95);
    cabin.doorCellX = 3;
    cabin.doorCellY = cabin.heightCells - 1;
    cabin.leadsToBuilding = true;
    cabin.isCabin = true;
    sprites.push_back(cabin);

    SpriteDefinition market =
            makeSprite("market_store", "Mercado", C::BUILDINGS,
                       "Market/World/StradewValley/PelicanTown_Buildings.png", 80, 176, 160, 144);
    market.doorCellX = 5;
    market.doorCellY = market.heightCells - 1;
    market.leadsToBuilding = true;
    market.isCabin = true;
    sprites.push_back(market);

    SpriteDefinition center =
            makeSprite("community_center", "Centro comunitario", C::BUILDINGS,
                       "Market/World/StradewValley/PelicanTown_Buildings.png", 192, 640, 192, 160);
    center.doorCellX = 6;
    center.doorCellY = center.heightCells - 1;
    center.leadsToBuilding = true;
    center.isCabin = true;
    sprites.push_back(center);

    const char* const cabins = "Farm/Environment/Tilesets_Cabins.png";
    SpriteDefinition logCabin = makeSprite("cabin_log_red", "Cabaña de troncos roja", C::BUILDINGS,
                                           cabins, 160, 0, 80, 112);
    logCabin.doorCellX = 2;
    logCabin.doorCellY = logCabin.heightCells - 1;
    logCabin.leadsToBuilding = true;
    logCabin.isCabin = true;
    sprites.push_back(logCabin);

    SpriteDefinition greenCabin = makeSprite("cabin_green_arch", "Cabaña verde con arco",
                                             C::BUILDINGS, cabins, 160, 112, 80, 112);
    greenCabin.doorCellX = 2;
    greenCabin.doorCellY = greenCabin.heightCells - 1;
    greenCabin.leadsToBuilding = true;
    greenCabin.isCabin = true;
    sprites.push_back(greenCabin);

    const char* const town = "Market/World/StradewValley/PelicanTown_Buildings.png";
    SpriteDefinition carpenter = makeSprite("shop_carpenter", "Casa de madera (carpintería)",
                                            C::BUILDINGS, town, 0, 0, 127, 140);
    carpenter.doorCellX = 1;
    carpenter.doorCellY = carpenter.heightCells - 1;
    carpenter.leadsToBuilding = true;
    carpenter.isCabin = true;
    sprites.push_back(carpenter);

    SpriteDefinition brickHouse = makeSprite("shop_brick_house", "Casa de ladrillo (taberna)",
                                             C::BUILDINGS, town, 240, 176, 112, 140);
    brickHouse.doorCellX = 5;
    brickHouse.doorCellY = brickHouse.heightCells - 1;
    brickHouse.leadsToBuilding = true;
    brickHouse.isCabin = true;
    sprites.push_back(brickHouse);

    SpriteDefinition blacksmith = makeSprite("shop_blacksmith", "Herrería de piedra", C::BUILDINGS,
                                             town, 400, 2, 80, 128);
    blacksmith.doorCellX = 3;
    blacksmith.doorCellY = blacksmith.heightCells - 1;
    blacksmith.leadsToBuilding = true;
    blacksmith.isCabin = true;
    sprites.push_back(blacksmith);

    sprites.push_back(
            makeSprite("tree_a_1", "Árbol A (1)", C::TREES, "Misc/tree1/tree1.png", 0, 0, 32, 34));
    sprites.push_back(
            makeSprite("tree_a_2", "Árbol A (2)", C::TREES, "Misc/tree1/tree2.png", 0, 0, 32, 34));
    sprites.push_back(
            makeSprite("tree_a_3", "Árbol A (3)", C::TREES, "Misc/tree1/tree3.png", 0, 0, 32, 34));
    sprites.push_back(
            makeSprite("tree_a_4", "Árbol A (4)", C::TREES, "Misc/tree1/tree4.png", 0, 0, 32, 34));
    sprites.push_back(
            makeSprite("tree_b_1", "Árbol B (1)", C::TREES, "Misc/tree2/tree1.png", 0, 0, 28, 43));
    sprites.push_back(
            makeSprite("tree_b_2", "Árbol B (2)", C::TREES, "Misc/tree2/tree2.png", 0, 0, 28, 43));
    sprites.push_back(
            makeSprite("tree_b_3", "Árbol B (3)", C::TREES, "Misc/tree2/tree3.png", 0, 0, 28, 43));
    sprites.push_back(
            makeSprite("tree_b_4", "Árbol B (4)", C::TREES, "Misc/tree2/tree4.png", 0, 0, 28, 43));

    sprites.push_back(makeSprite("bush_round_big", "Arbusto redondo grande", C::BUSHES,
                                 "Misc/tree_01_16x16.png", 33, 18, 46, 46));
    sprites.push_back(makeSprite("bush_round_small", "Arbusto redondo chico", C::BUSHES,
                                 "Misc/tree_01_16x16.png", 1, 32, 30, 32));
}

void addDecorations(std::vector<SpriteDefinition>& sprites) {
    using C = SpriteCategory;
    const char* const objects = "Farm/Environment/objects_01_16x16.png";
    sprites.push_back(
            makeSprite("lamp_red", "Farola roja", C::DECORATION, objects, 51, 82, 11, 28));
    sprites.push_back(
            makeSprite("lamp_blue", "Farola azul doble", C::DECORATION, objects, 64, 82, 16, 28));
    sprites.push_back(
            makeSprite("torch_gray", "Antorcha gris", C::DECORATION, objects, 3, 91, 11, 20));
    sprites.push_back(
            makeSprite("torch_orange", "Antorcha naranja", C::DECORATION, objects, 19, 91, 11, 20));
    sprites.push_back(
            makeSprite("torch_blue", "Antorcha azul", C::DECORATION, objects, 35, 91, 11, 20));
    sprites.push_back(makeSprite("bench", "Banco", C::DECORATION, objects, 36, 59, 25, 19));
    sprites.push_back(
            makeSprite("well", "Pozo", C::DECORATION, "Misc/spr_deco_well.png", 0, 0, 20, 25));
    sprites.push_back(makeSprite("barrel_closed", "Barril cerrado", C::DECORATION,
                                 "Misc/spr_deco_barrel_closed.png", 0, 0, 13, 16));
    sprites.push_back(makeSprite("barrel_water", "Barril de agua", C::DECORATION,
                                 "Misc/spr_deco_barrel_water.png", 0, 0, 13, 16));
    sprites.push_back(makeSprite("crate_1", "Cajón (1)", C::DECORATION,
                                 "Misc/spr_deco_crate_01.png", 0, 0, 16, 21));
    sprites.push_back(makeSprite("crate_2", "Cajón (2)", C::DECORATION,
                                 "Misc/spr_deco_crate_02.png", 0, 0, 16, 21));
    sprites.push_back(makeSprite("chair", "Silla", C::DECORATION, "Misc/spr_deco_chair_01.png", 0,
                                 0, 10, 14));
    sprites.push_back(
            makeSprite("statue", "Estatua", C::DECORATION, "Misc/statue.png", 0, 0, 75, 60));

    sprites.push_back(makeSprite("pot_blue", "Olla azul", C::DECORATION, objects, 1, 17, 15, 15));
    sprites.push_back(
            makeSprite("pot_green", "Olla verde", C::DECORATION, objects, 17, 17, 15, 15));
    sprites.push_back(
            makeSprite("pot_orange", "Olla naranja", C::DECORATION, objects, 33, 17, 15, 15));
    sprites.push_back(makeSprite("pot_tied", "Olla atada", C::DECORATION, objects, 49, 17, 15, 15));
    sprites.push_back(
            makeSprite("pot_brown", "Olla marrón", C::DECORATION, objects, 65, 17, 15, 15));
    sprites.push_back(
            makeSprite("chest_big", "Cofre grande", C::DECORATION, objects, 0, 32, 16, 16));
    sprites.push_back(
            makeSprite("chest_medium", "Cofre mediano", C::DECORATION, objects, 16, 34, 16, 14));
    sprites.push_back(
            makeSprite("chest_small", "Cofre chico", C::DECORATION, objects, 34, 35, 13, 13));
    sprites.push_back(makeSprite("crate_planks_big", "Cajón de tablas grande", C::DECORATION,
                                 objects, 48, 32, 16, 16));
    sprites.push_back(makeSprite("crate_planks_medium", "Cajón de tablas mediano", C::DECORATION,
                                 objects, 64, 34, 16, 14));
    sprites.push_back(makeSprite("crate_planks_small", "Cajón de tablas chico", C::DECORATION,
                                 objects, 82, 35, 13, 13));
    sprites.push_back(makeSprite("bag", "Bolsa", C::DECORATION, objects, 2, 50, 12, 13));
    sprites.push_back(makeSprite("basket", "Canasto", C::DECORATION, objects, 17, 50, 14, 14));

    for (int row = 0; row < 4; ++row) {
        for (int column = 0; column < 4; ++column) {
            const std::string number = std::to_string(row * 4 + column + 1);
            SpriteDefinition sign =
                    makeSprite("", "", C::SIGNS, objects, column * 16, 112 + row * 16, 16, 15);
            sign.id = "sign_" + number;
            sign.name = "Cartel (" + number + ")";
            sprites.push_back(sign);
        }
    }

    const char* const house = "Farm/Environment/House.png";
    sprites.push_back(
            makeSprite("house_window_1", "Casa: ventana (1)", C::DECORATION, house, 81, 8, 14, 13));
    sprites.push_back(makeSprite("house_window_2", "Casa: ventana (2)", C::DECORATION, house, 81,
                                 33, 14, 14));
    sprites.push_back(makeSprite("house_window_round", "Casa: ventana redonda", C::DECORATION,
                                 house, 97, 7, 14, 14));
    sprites.push_back(makeSprite("house_window_flowers", "Casa: ventana con flores", C::DECORATION,
                                 house, 97, 33, 14, 14));
    sprites.push_back(asDoor(
            makeSprite("house_door_plain", "Puerta lisa de casa", C::DOORS, house, 112, 3, 16, 23),
            MarkerType::DOOR));
    sprites.push_back(asDoor(makeSprite("house_door_panel", "Puerta con paneles de casa", C::DOORS,
                                        house, 128, 3, 16, 23),
                             MarkerType::DOOR));
    sprites.push_back(asDoor(makeSprite("interior_door", "Puerta de interior", C::DOORS,
                                        "Farm/Environment/Interior.png", 144, 19, 16, 23),
                             MarkerType::DOOR));
    sprites.back().onWall = true;
    sprites.back().blockedRows = 1;
    sprites.push_back(
            makeSprite("house_door_step", "Casa: escalón", C::DECORATION, house, 112, 41, 16, 9));
    sprites.push_back(
            makeSprite("house_chimney", "Casa: chimenea", C::DECORATION, house, 90, 64, 13, 30));

    const char* const fence = "Farm/Environment/Fence's copiar.png";
    sprites.push_back(
            makeSprite("fence_horizontal", "Valla horizontal", C::FENCES, fence, 16, 32, 16, 16));
    sprites.push_back(
            makeSprite("fence_vertical", "Valla vertical", C::FENCES, fence, 0, 16, 16, 16));
    sprites.push_back(makeSprite("fence_post", "Poste de valla", C::FENCES, fence, 16, 64, 16, 16));
}

void addDungeonAndEntities(std::vector<SpriteDefinition>& sprites) {
    using C = SpriteCategory;
    const char* const dungeon = "Caverns/Environment/Dungeon_Tileset.png";
    using D = SpriteCategory;
    const D dc = D::DUNGEON_OBJECTS;

    sprites.push_back(asDoor(makeSprite("dungeon_gate_double", "Portón doble de mazmorra", D::DOORS,
                                        dungeon, 96, 48, 32, 16),
                             MarkerType::DOOR));
    sprites.push_back(asDoor(makeSprite("dungeon_gate_double_2", "Portón doble de mazmorra (2)",
                                        D::DOORS, dungeon, 96, 96, 32, 16),
                             MarkerType::DOOR));
    sprites.push_back(asDoor(
            makeSprite("dungeon_bars", "Reja de mazmorra", D::DOORS, dungeon, 128, 48, 16, 16),
            MarkerType::DOOR));

    sprites.push_back(asDoor(makeSprite("dungeon_ladder", "Escalera de madera (1 tramo)", D::STAIRS,
                                        dungeon, 144, 48, 16, 16),
                             MarkerType::STAIRS));
    sprites.push_back(
            asDoor(repeated(makeSprite("dungeon_ladder_long_2", "Escalera de madera (2 tramos)",
                                       D::STAIRS, dungeon, 144, 48, 16, 16),
                            1, 2),
                   MarkerType::STAIRS));
    sprites.push_back(
            asDoor(repeated(makeSprite("dungeon_ladder_long_3", "Escalera de madera (3 tramos)",
                                       D::STAIRS, dungeon, 144, 48, 16, 16),
                            1, 3),
                   MarkerType::STAIRS));
    sprites.push_back(makeSprite("dungeon_pole_1", "Viga (1)", dc, dungeon, 101, 64, 6, 32));
    sprites.push_back(makeSprite("dungeon_pole_2", "Viga (2)", dc, dungeon, 112, 64, 6, 32));
    sprites.push_back(makeSprite("dungeon_pole_3", "Viga (3)", dc, dungeon, 138, 64, 6, 32));
    sprites.push_back(
            makeSprite("dungeon_rubble_1", "Escombros (1)", dc, dungeon, 144, 67, 15, 12));
    sprites.push_back(
            makeSprite("dungeon_rubble_2", "Escombros (2)", dc, dungeon, 145, 82, 12, 12));
    sprites.push_back(
            makeSprite("dungeon_cobweb_big", "Telaraña grande", dc, dungeon, 64, 96, 13, 15));
    sprites.push_back(
            makeSprite("dungeon_cobweb_small", "Telaraña chica", dc, dungeon, 89, 96, 7, 9));
    sprites.push_back(makeSprite("dungeon_bones", "Huesos", dc, dungeon, 130, 98, 12, 12));
    sprites.push_back(makeSprite("dungeon_ornament_1", "Adorno (1)", dc, dungeon, 85, 116, 7, 9));
    sprites.push_back(makeSprite("dungeon_ornament_2", "Adorno (2)", dc, dungeon, 101, 116, 7, 10));
    sprites.push_back(makeSprite("dungeon_shield", "Escudo", dc, dungeon, 65, 115, 14, 13));
    sprites.push_back(
            makeSprite("dungeon_skull", "Calavera con hueso", dc, dungeon, 113, 113, 13, 14));
    sprites.push_back(
            makeSprite("dungeon_chest_wood", "Cofre de madera", dc, dungeon, 3, 132, 10, 10));
    sprites.push_back(
            makeSprite("dungeon_chest_iron", "Cofre de hierro", dc, dungeon, 19, 132, 10, 10));
    sprites.push_back(makeSprite("dungeon_chest_iron_big", "Cofre grande de hierro", dc, dungeon,
                                 34, 130, 12, 12));
    sprites.push_back(makeSprite("dungeon_chest_wood_big", "Cofre grande de madera", dc, dungeon,
                                 50, 130, 12, 12));
    sprites.push_back(makeSprite("dungeon_chest_reinforced", "Cofre reforzado", dc, dungeon, 65,
                                 130, 14, 12));
    sprites.push_back(makeSprite("dungeon_chest_iron_small", "Cofre chico de hierro", dc, dungeon,
                                 83, 132, 10, 10));
    sprites.push_back(makeSprite("dungeon_coin", "Moneda de oro", dc, dungeon, 99, 132, 10, 10));
    sprites.push_back(
            makeSprite("dungeon_potion_blue", "Poción azul", dc, dungeon, 116, 132, 8, 10));
    sprites.push_back(
            makeSprite("dungeon_key_iron", "Llave de hierro", dc, dungeon, 131, 133, 11, 8));
    sprites.push_back(
            makeSprite("dungeon_potion_red", "Poción roja", dc, dungeon, 147, 131, 10, 11));
    sprites.push_back(makeSprite("dungeon_torch_wall_1", "Antorcha de pared (1)", dc, dungeon, 4,
                                 146, 8, 13));
    sprites.push_back(makeSprite("dungeon_torch_wall_2", "Antorcha de pared (2)", dc, dungeon, 16,
                                 146, 6, 13));
    sprites.push_back(makeSprite("dungeon_brazier", "Brasero chico", dc, dungeon, 36, 151, 8, 8));
    sprites.push_back(
            makeSprite("dungeon_candlestick_1", "Candelabro (1)", dc, dungeon, 52, 144, 9, 16));
    sprites.push_back(makeSprite("dungeon_stand_1", "Pedestal (1)", dc, dungeon, 68, 150, 9, 10));
    sprites.push_back(
            makeSprite("dungeon_candlestick_2", "Candelabro (2)", dc, dungeon, 84, 146, 9, 14));
    sprites.push_back(makeSprite("dungeon_stand_2", "Pedestal (2)", dc, dungeon, 100, 152, 9, 8));
    sprites.push_back(makeSprite("dungeon_potion_blue_big", "Poción azul grande", dc, dungeon, 115,
                                 147, 10, 11));
    sprites.push_back(makeSprite("dungeon_potion_red_small", "Poción roja chica", dc, dungeon, 133,
                                 148, 8, 10));
    sprites.push_back(makeSprite("dungeon_key_gold", "Llave dorada", dc, dungeon, 147, 149, 11, 8));

    sprites.push_back(asMerchant(
            makeSprite("npc_marnie", "Marnie", C::NPCS, "Market/NPCs/NPC_Marnie.png", 0, 0, 16, 32),
            NpcType::MARNIE));
    sprites.push_back(asMerchant(
            makeSprite("npc_clint", "Clint", C::NPCS, "Market/NPCs/NPC_Clint.png", 0, 0, 16, 32),
            NpcType::CLINT));
    sprites.push_back(asMerchant(
            makeSprite("npc_pierre", "Pierre", C::NPCS, "Market/NPCs/NPC_Pierre.png", 0, 0, 16, 32),
            NpcType::PIERRE));
    sprites.push_back(asMerchant(
            makeSprite("npc_robin", "Robin", C::NPCS, "Market/NPCs/NPC_Robin.png", 0, 0, 16, 32),
            NpcType::ROBIN));

    const char* const interior = "Farm/Environment/Interior.png";
    sprites.push_back(
            asBed(makeSprite("bed_single", "Cama simple", C::BEDS, interior, 87, 8, 18, 34)));
    sprites.push_back(
            asBed(makeSprite("bed_double", "Cama doble", C::BEDS, interior, 80, 52, 32, 24)));

    // ---- Lanzallamas: una celda sobre una pared, tiran fuego hacia el piso de al lado ----
    const char* const nozzle = "Caverns/items and trap_animation/flamethrower/nozzle_";
    const std::pair<const char*, Direction> flamethrowers[] = {{"down", Direction::DOWN},
                                                               {"up", Direction::UP},
                                                               {"left", Direction::LEFT},
                                                               {"right", Direction::RIGHT}};
    const char* const flameNames[] = {"Lanzallamas hacia abajo", "Lanzallamas hacia arriba",
                                      "Lanzallamas hacia la izquierda",
                                      "Lanzallamas hacia la derecha"};
    int flameIndex = 0;
    for (const auto& [suffix, direction]: flamethrowers) {
        const std::string sheet = std::string(nozzle) + suffix + ".png";
        SpriteDefinition flamethrower =
                makeSprite(("flamethrower_" + std::string(suffix)).c_str(), flameNames[flameIndex],
                           C::TRAPS, sheet.c_str(), 0, 0, 16, 16);
        flamethrower.flameDirection = direction;
        sprites.push_back(flamethrower);
        ++flameIndex;
    }

    // Los pinchos del suelo: se ponen sobre piso y no bloquean el paso.
    SpriteDefinition spikes =
            makeSprite("floor_spikes", "Pinchos del suelo", C::TRAPS,
                       "Caverns/items and trap_animation/peaks/peaks_3.png", 0, 0, 16, 16);
    spikes.isSpikes = true;
    sprites.push_back(spikes);
}

// Sprites que salen de las hojas de la carpeta assets/ y todavía no estaban en el catálogo: muebles
// de interior, objetos de cueva (antorchas, estandartes, frascos, cofres).
struct ExtraSprite {
    const char* id;
    const char* name;
    SpriteCategory category;
    const char* sheet;
    int x;
    int y;
    int width;
    int height;
};

void addExtraSprites(std::vector<SpriteDefinition>& sprites) {
    static const ExtraSprite EXTRA[] = {
            {"furn_bookcase_light", "Biblioteca clara", SpriteCategory::FURNITURE,
             "Market/World/StradewValley/Tilesets_Town_Interiors.png", 16, 288, 32, 48},
            {"furn_bookcase_dark", "Biblioteca oscura", SpriteCategory::FURNITURE,
             "Market/World/StradewValley/Tilesets_Town_Interiors.png", 48, 288, 32, 48},
            {"furn_dresser_light", "Cómoda clara", SpriteCategory::FURNITURE,
             "Market/World/StradewValley/Tilesets_Town_Interiors.png", 80, 306, 32, 30},
            {"furn_dresser_dark", "Cómoda oscura", SpriteCategory::FURNITURE,
             "Market/World/StradewValley/Tilesets_Town_Interiors.png", 112, 306, 32, 30},
            {"furn_clock_1", "Reloj de pie (1)", SpriteCategory::FURNITURE,
             "Market/World/StradewValley/Tilesets_Town_Interiors.png", 82, 272, 13, 32},
            {"furn_clock_2", "Reloj de pie (2)", SpriteCategory::FURNITURE,
             "Market/World/StradewValley/Tilesets_Town_Interiors.png", 98, 272, 13, 32},
            {"furn_nightstand_light", "Mesa de luz clara", SpriteCategory::FURNITURE,
             "Market/World/StradewValley/Tilesets_Town_Interiors.png", 112, 281, 16, 23},
            {"furn_nightstand_dark", "Mesa de luz oscura", SpriteCategory::FURNITURE,
             "Market/World/StradewValley/Tilesets_Town_Interiors.png", 128, 281, 16, 23},
            {"furn_armchair_red", "Sillón rojo", SpriteCategory::FURNITURE,
             "Market/World/StradewValley/Tilesets_Town_Interiors.png", 160, 277, 32, 42},
            {"furn_plant_big", "Planta grande", SpriteCategory::FURNITURE,
             "Market/World/StradewValley/Tilesets_Town_Interiors.png", 176, 161, 16, 31},
            {"furn_desk_light", "Escritorio claro", SpriteCategory::FURNITURE,
             "Market/World/StradewValley/Tilesets_Town_Interiors.png", 81, 344, 32, 22},
            {"furn_desk_dark", "Escritorio oscuro", SpriteCategory::FURNITURE,
             "Market/World/StradewValley/Tilesets_Town_Interiors.png", 113, 344, 32, 22},
            {"furn_sofa_red", "Sofá rojo", SpriteCategory::FURNITURE,
             "Market/World/StradewValley/Tilesets_Town_Interiors.png", 193, 243, 47, 29},
            {"furn_armchair_blue", "Sillón azul", SpriteCategory::FURNITURE,
             "Market/World/StradewValley/Tilesets_Town_Interiors.png", 192, 358, 32, 41},
            {"furn_armchair_black", "Sillón negro", SpriteCategory::FURNITURE,
             "Market/World/StradewValley/Tilesets_Town_Interiors.png", 224, 358, 32, 41},
            {"furn_table_orange", "Mesa con mantel naranja", SpriteCategory::FURNITURE,
             "Market/World/StradewValley/Tilesets_Town_Interiors.png", 145, 200, 46, 40},
            {"furn_table_blue", "Mesa con mantel azul", SpriteCategory::FURNITURE,
             "Market/World/StradewValley/Tilesets_Town_Interiors.png", 193, 200, 46, 40},
            {"furn_table_wood", "Mesa de madera grande", SpriteCategory::FURNITURE,
             "Market/World/StradewValley/Tilesets_Town_Interiors.png", 385, 235, 48, 38},
            {"furn_fireplace_brick", "Chimenea de ladrillo", SpriteCategory::FURNITURE,
             "Market/World/StradewValley/Tilesets_Town_Interiors.png", 416, 320, 32, 79},
            {"furn_fireplace_stone", "Chimenea de piedra", SpriteCategory::FURNITURE,
             "Market/World/StradewValley/Tilesets_Town_Interiors.png", 448, 320, 32, 79},
            {"furn_golden_sofa", "Sofá dorado", SpriteCategory::FURNITURE,
             "Market/World/StradewValley/Tilesets_Town_Interiors.png", 259, 375, 42, 40},
            {"furn_chair_cushion", "Silla con almohadón", SpriteCategory::FURNITURE,
             "Market/World/StradewValley/Tilesets_Town_Interiors.png", 129, 178, 15, 29},
            {"furn_chair_wood", "Silla de madera", SpriteCategory::FURNITURE,
             "Market/World/StradewValley/Tilesets_Town_Interiors.png", 176, 376, 15, 22},
            {"furn_plant_pot_1", "Planta en maceta (1)", SpriteCategory::FURNITURE,
             "Market/World/StradewValley/Tilesets_Town_Interiors.png", 354, 240, 15, 30},
            {"furn_plant_pot_2", "Planta en maceta (2)", SpriteCategory::FURNITURE,
             "Market/World/StradewValley/Tilesets_Town_Interiors.png", 368, 248, 15, 23},
            {"furn_bookcase_small_1", "Biblioteca chica (1)", SpriteCategory::FURNITURE,
             "Market/World/StradewValley/Tilesets_Town_Interiors.png", 289, 260, 28, 28},
            {"furn_bookcase_small_2", "Biblioteca chica (2)", SpriteCategory::FURNITURE,
             "Market/World/StradewValley/Tilesets_Town_Interiors.png", 321, 260, 28, 28},
            {"furn_stool_red", "Banquito rojo", SpriteCategory::FURNITURE,
             "Market/World/StradewValley/Tilesets_Town_Interiors.png", 353, 432, 14, 16},
            {"cave_torch", "Antorcha de cueva", SpriteCategory::DUNGEON_OBJECTS,
             "Caverns/items and trap_animation/torch/torch_1.png", 0, 0, 16, 16},
            {"cave_torch_side", "Antorcha lateral", SpriteCategory::DUNGEON_OBJECTS,
             "Caverns/items and trap_animation/torch/side_torch_1.png", 0, 0, 16, 16},
            {"cave_candlestick_a", "Candelabro encendido (A)", SpriteCategory::DUNGEON_OBJECTS,
             "Caverns/items and trap_animation/torch/candlestick_1_1.png", 0, 0, 16, 16},
            {"cave_candlestick_b", "Candelabro encendido (B)", SpriteCategory::DUNGEON_OBJECTS,
             "Caverns/items and trap_animation/torch/candlestick_2_1.png", 0, 0, 16, 16},
            {"cave_banner", "Estandarte de escudo", SpriteCategory::DUNGEON_OBJECTS,
             "Caverns/items and trap_animation/flag/flag_1.png", 0, 0, 16, 16},
            {"cave_flask_red", "Frasco rojo", SpriteCategory::DUNGEON_OBJECTS,
             "Caverns/items and trap_animation/flasks/flasks_1_1.png", 0, 0, 16, 16},
            {"cave_flask_blue", "Frasco azul", SpriteCategory::DUNGEON_OBJECTS,
             "Caverns/items and trap_animation/flasks/flasks_2_1.png", 0, 0, 16, 16},
            {"cave_flask_cyan", "Frasco celeste", SpriteCategory::DUNGEON_OBJECTS,
             "Caverns/items and trap_animation/flasks/flasks_3_1.png", 0, 0, 16, 16},
            {"cave_flask_pink", "Frasco rosa", SpriteCategory::DUNGEON_OBJECTS,
             "Caverns/items and trap_animation/flasks/flasks_4_1.png", 0, 0, 16, 16},
            {"cave_key_gold", "Llave dorada (grande)", SpriteCategory::DUNGEON_OBJECTS,
             "Caverns/items and trap_animation/keys/keys_1_1.png", 0, 0, 16, 16},
            {"cave_chest", "Cofre de acero", SpriteCategory::DUNGEON_OBJECTS,
             "Caverns/items and trap_animation/chest/chest_1.png", 0, 0, 16, 16},
            {"cave_chest_open", "Cofre de acero abierto", SpriteCategory::DUNGEON_OBJECTS,
             "Caverns/items and trap_animation/chest/chest_open_1.png", 0, 0, 16, 16},
            {"deco_barrel_swords", "Barril con espadas", SpriteCategory::DECORATION,
             "Misc/spr_deco_barrel_swords.png", 0, 0, 13, 20},
            {"deco_flowers_1", "Flores de casa (1)", SpriteCategory::DECORATION,
             "Misc/spr_deco_flowers_house_01.png", 0, 0, 8, 18},
            {"deco_flowers_2", "Flores de casa (2)", SpriteCategory::DECORATION,
             "Misc/spr_deco_flowers_house_02.png", 0, 0, 12, 19},
            {"deco_picture_1", "Cuadro chico", SpriteCategory::DECORATION,
             "Misc/spr_deco_picture_01.png", 0, 0, 9, 9},
            {"deco_picture_2", "Cuadro mediano", SpriteCategory::DECORATION,
             "Misc/spr_deco_picture_02.png", 0, 0, 11, 11},
    };
    std::transform(std::begin(EXTRA), std::end(EXTRA), std::back_inserter(sprites),
                   [](const ExtraSprite& extra) {
                       return makeSprite(extra.id, extra.name, extra.category, extra.sheet, extra.x,
                                         extra.y, extra.width, extra.height);
                   });
}

std::vector<SpriteDefinition> buildCatalog() {
    using C = SpriteCategory;
    std::vector<SpriteDefinition> sprites;
    addBuildingsAndNature(sprites);
    addDecorations(sprites);
    addDungeonAndEntities(sprites);
    addExtraSprites(sprites);
    // Los árboles solo bloquean el tronco: la fila de abajo de la huella.
    for (SpriteDefinition& sprite: sprites) {
        if (sprite.category == C::TREES) {
            sprite.blockedRows = 1;
        }
    }

    return sprites;
}
}  // namespace

std::string spriteCategoryName(SpriteCategory category) {
    switch (category) {
        case SpriteCategory::BUILDINGS:
            return "Edificios";
        case SpriteCategory::DOORS:
            return "Puertas";
        case SpriteCategory::STAIRS:
            return "Escaleras";
        case SpriteCategory::BEDS:
            return "Camas";
        case SpriteCategory::TREES:
            return "Árboles";
        case SpriteCategory::BUSHES:
            return "Arbustos";
        case SpriteCategory::DECORATION:
            return "Decoración";
        case SpriteCategory::SIGNS:
            return "Carteles";
        case SpriteCategory::FENCES:
            return "Vallas";
        case SpriteCategory::NPCS:
            return "Comerciantes";
        case SpriteCategory::DUNGEON_OBJECTS:
            return "Objetos de mazmorra";
        case SpriteCategory::TRAPS:
            return "Trampas";
        case SpriteCategory::FURNITURE:
            return "Muebles";
    }
    return "?";
}

const std::vector<SpriteDefinition>& allSprites() {
    static const std::vector<SpriteDefinition> catalog = buildCatalog();
    return catalog;
}

const SpriteDefinition* findSprite(const std::string& id) {
    const std::vector<SpriteDefinition>& sprites = allSprites();
    const auto found =
            std::find_if(sprites.begin(), sprites.end(),
                         [&id](const SpriteDefinition& sprite) { return sprite.id == id; });
    return found == sprites.end() ? nullptr : &*found;
}
