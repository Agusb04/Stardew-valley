#include "common/map/FurnitureCatalog.h"

#include <algorithm>
#include <vector>

#include "common/map/SpriteCatalog.h"

namespace {
constexpr int MAX_BASE_WIDTH = 4;
constexpr int MAX_ROTATED_DEPTH = 2;

int cells(int pixels) { return (pixels + SPRITE_CELL_PIXELS - 1) / SPRITE_CELL_PIXELS; }
}  // namespace

const std::vector<FurnitureDef>& furnitureCatalog() {
    static const std::vector<FurnitureDef> catalog = {
            {516, "furn_bookcase_light", "Biblioteca clara", "bookcase_light", "biblioteca_clara",
             true, 120, 1},
            {517, "furn_bookcase_dark", "Biblioteca oscura", "bookcase_dark", "biblioteca_oscura",
             true, 120, 1},
            {518, "furn_dresser_light", "Cómoda clara", "dresser_light", "comoda_clara", false, 90,
             1},
            {519, "furn_dresser_dark", "Cómoda oscura", "dresser_dark", "comoda_oscura", false, 90,
             1},
            {520, "furn_clock_1", "Reloj de pie (1)", "grandfather_clock_1", "reloj_pie_1", false,
             150, 1},
            {521, "furn_clock_2", "Reloj de pie (2)", "grandfather_clock_2", "reloj_pie_2", false,
             150, 1},
            {522, "furn_nightstand_light", "Mesa de luz clara", "nightstand_light",
             "mesa_luz_clara", false, 40, 1},
            {523, "furn_nightstand_dark", "Mesa de luz oscura", "nightstand_dark",
             "mesa_luz_oscura", false, 40, 1},
            {524, "furn_armchair_red", "Sillón rojo", "armchair_red", "sillon_rojo", true, 110, 1},
            {525, "furn_plant_big", "Planta grande", "big_plant", "planta_grande", false, 45, 1},
            {526, "furn_desk_light", "Escritorio claro", "desk_light", "escritorio_claro", true, 95,
             1},
            {527, "furn_desk_dark", "Escritorio oscuro", "desk_dark", "escritorio_oscuro", true, 95,
             1},
            {528, "furn_sofa_red", "Sofá rojo", "sofa_red", "sofa_rojo", false, 160, 1},
            {529, "furn_armchair_blue", "Sillón azul", "armchair_blue", "sillon_azul", true, 110,
             1},
            {530, "furn_armchair_black", "Sillón negro", "armchair_black", "sillon_negro", true,
             110, 1},
            {531, "furn_table_orange", "Mesa con mantel naranja", "table_orange", "mesa_naranja",
             false, 100, 2},
            {532, "furn_table_blue", "Mesa con mantel azul", "table_blue", "mesa_azul", false, 100,
             2},
            {533, "furn_table_wood", "Mesa de madera grande", "table_wood", "mesa_madera", false,
             130, 2},
            {534, "furn_fireplace_brick", "Chimenea de ladrillo", "fireplace_brick",
             "chimenea_ladrillo", false, 250, 1},
            {535, "furn_fireplace_stone", "Chimenea de piedra", "fireplace_stone",
             "chimenea_piedra", false, 250, 1},
            {536, "furn_golden_sofa", "Sofá dorado", "golden_sofa", "sofa_dorado", true, 300, 2},
            {537, "furn_chair_cushion", "Silla con almohadón", "cushion_chair", "silla_almohadon",
             true, 45, 1},
            {538, "furn_chair_wood", "Silla de madera", "wood_chair", "silla_madera", true, 35, 1},
            {539, "furn_plant_pot_1", "Planta en maceta (1)", "potted_plant_1", "planta_maceta_1",
             false, 30, 1},
            {540, "furn_plant_pot_2", "Planta en maceta (2)", "potted_plant_2", "planta_maceta_2",
             false, 25, 1},
            {541, "furn_bookcase_small_1", "Biblioteca chica (1)", "small_bookcase_1",
             "biblioteca_chica_1", true, 70, 1},
            {542, "furn_bookcase_small_2", "Biblioteca chica (2)", "small_bookcase_2",
             "biblioteca_chica_2", true, 70, 1},
            {543, "furn_stool_red", "Banquito rojo", "red_stool", "banquito_rojo", false, 20, 1},
    };
    return catalog;
}

const FurnitureDef* findFurniture(uint16_t itemId) {
    const std::vector<FurnitureDef>& catalog = furnitureCatalog();
    const auto found = std::find_if(catalog.begin(), catalog.end(),
                                    [itemId](const FurnitureDef& f) { return f.itemId == itemId; });
    return found == catalog.end() ? nullptr : &*found;
}

bool isFurniture(uint16_t itemId) { return findFurniture(itemId) != nullptr; }

FurnitureBase furnitureBase(const FurnitureDef& furniture, bool rotated) {
    const SpriteDefinition* sprite = findSprite(furniture.spriteId);
    if (sprite == nullptr) {
        return {1, 1};
    }
    const int width = cells(sprite->sourceWidth);
    if (!rotated || !furniture.rotatable) {
        return {std::min(width, MAX_BASE_WIDTH), furniture.baseDepth};
    }
    return {std::min(cells(sprite->sourceHeight), MAX_BASE_WIDTH),
            std::min(width, MAX_ROTATED_DEPTH)};
}
