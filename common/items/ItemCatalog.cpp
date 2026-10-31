#include "ItemCatalog.h"

ItemCatalog::ItemCatalog() {
    // id's
    //  1-10: Herramientas y objetos iniciales protegidos
    catalog[1] = {1, "Pico", ItemType::TOOL_PICKAXE, "", false};
    catalog[2] = {2, "Pala", ItemType::TOOL_SHOVEL, "", false};
    catalog[3] = {3, "Regadera", ItemType::TOOL_WATERING_CAN, "", false};
    catalog[4] = {4, "Espada", ItemType::TOOL_SWORD, "", false};
    catalog[5] = {5, "Cama", ItemType::BED, "", false};

    // 100+: Minerales
    catalog[101] = {101, "Carbón", ItemType::MINERAL, "coal", true};
    catalog[102] = {102, "Lapislázuli", ItemType::MINERAL, "lapis", true};
    catalog[103] = {103, "Plata", ItemType::MINERAL, "silver", true};
    catalog[104] = {104, "Oro", ItemType::MINERAL, "gold", true};

    // 200+: Cultivos
    catalog[201] = {201, "Frutilla", ItemType::CROP, "strawberry", true};
    catalog[202] = {202, "Cebolla de verdeo", ItemType::CROP, "green_onion", true};
    catalog[203] = {203, "Papa", ItemType::CROP, "potato", true};
    catalog[204] = {204, "Calabaza", ItemType::CROP, "pumpkin", true};

    // 300+: Semillas
    catalog[301] = {301, "Semilla de Frutilla", ItemType::SEED, "strawberry_seed", true};
    catalog[302] = {302, "Semilla de Cebolla de verdeo", ItemType::SEED, "green_onion_seed", true};
    catalog[303] = {303, "Semilla de Papa", ItemType::SEED, "potato_seed", true};
    catalog[304] = {304, "Semilla de Calabaza", ItemType::SEED, "pumpkin_seed", true};

    // 400+: Animales y Productos
    catalog[401] = {401, "Leche", ItemType::ANIMAL_PRODUCT, "milk", true};
    catalog[402] = {402, "Huevo", ItemType::ANIMAL_PRODUCT, "egg", true};
    catalog[403] = {403, "Vaca", ItemType::ANIMAL, "cow", true};
    catalog[404] = {404, "Gallina", ItemType::ANIMAL, "chicken", true};

    // 500+: Muebles y Cofres
    catalog[501] = {501, "Cofre", ItemType::CHEST, "chest", true};
}

const ItemCatalog& ItemCatalog::getInstance() {
    static ItemCatalog instance;
    return instance;
}

const ItemDefinition* ItemCatalog::getDefinition(uint16_t id) const {
    auto it = catalog.find(id);
    if (it != catalog.end()) {
        return &it->second;
    }
    return nullptr;
}

bool ItemCatalog::exists(uint16_t id) const { return catalog.find(id) != catalog.end(); }
