#include "ItemCatalog.h"

ItemCatalog::ItemCatalog() {
    // id's
    //  1-10: Herramientas y objetos iniciales protegidos
    catalog[ItemId::PICKAXE] = {ItemId::PICKAXE, "Pico", ItemType::TOOL_PICKAXE, "", false};
    catalog[ItemId::SHOVEL] = {ItemId::SHOVEL, "Pala", ItemType::TOOL_SHOVEL, "", false};
    catalog[ItemId::WATERING_CAN] = {ItemId::WATERING_CAN, "Regadera", ItemType::TOOL_WATERING_CAN,
                                     "", false};
    catalog[ItemId::SWORD] = {ItemId::SWORD, "Espada", ItemType::TOOL_SWORD, "", false};
    catalog[ItemId::BED] = {ItemId::BED, "Cama", ItemType::BED, "", false};

    // 100+: Minerales
    catalog[ItemId::COAL] = {ItemId::COAL, "Carbón", ItemType::MINERAL, "coal", true};
    catalog[ItemId::LAPIS] = {ItemId::LAPIS, "Lapislázuli", ItemType::MINERAL, "lapis", true};
    catalog[ItemId::SILVER] = {ItemId::SILVER, "Plata", ItemType::MINERAL, "silver", true};
    catalog[ItemId::GOLD] = {ItemId::GOLD, "Oro", ItemType::MINERAL, "gold", true};

    // 200+: Cultivos
    catalog[ItemId::STRAWBERRY] = {ItemId::STRAWBERRY, "Frutilla", ItemType::CROP, "strawberry",
                                   true};
    catalog[ItemId::GREEN_ONION] = {ItemId::GREEN_ONION, "Cebolla de verdeo", ItemType::CROP,
                                    "green_onion", true};
    catalog[ItemId::POTATO] = {ItemId::POTATO, "Papa", ItemType::CROP, "potato", true};
    catalog[ItemId::PUMPKIN] = {ItemId::PUMPKIN, "Calabaza", ItemType::CROP, "pumpkin", true};

    // 300+: Semillas
    catalog[ItemId::STRAWBERRY_SEED] = {ItemId::STRAWBERRY_SEED, "Semilla de Frutilla",
                                        ItemType::SEED, "strawberry_seed", true};
    catalog[ItemId::GREEN_ONION_SEED] = {ItemId::GREEN_ONION_SEED, "Semilla de Cebolla de verdeo",
                                         ItemType::SEED, "green_onion_seed", true};
    catalog[ItemId::POTATO_SEED] = {ItemId::POTATO_SEED, "Semilla de Papa", ItemType::SEED,
                                    "potato_seed", true};
    catalog[ItemId::PUMPKIN_SEED] = {ItemId::PUMPKIN_SEED, "Semilla de Calabaza", ItemType::SEED,
                                     "pumpkin_seed", true};

    // 400+: Animales y Productos
    catalog[ItemId::MILK] = {ItemId::MILK, "Leche", ItemType::ANIMAL_PRODUCT, "milk", true};
    catalog[ItemId::EGG] = {ItemId::EGG, "Huevo", ItemType::ANIMAL_PRODUCT, "egg", true};
    catalog[ItemId::COW] = {ItemId::COW, "Vaca", ItemType::ANIMAL, "cow", true};
    catalog[ItemId::CHICKEN] = {ItemId::CHICKEN, "Gallina", ItemType::ANIMAL, "chicken", true};

    // 500+: Muebles y Cofres
    catalog[ItemId::CHEST] = {ItemId::CHEST, "Cofre", ItemType::CHEST, "chest", true};
}

const ItemCatalog& ItemCatalog::getInstance() {
    static ItemCatalog instance;
    return instance;
}

const ItemDefinition* ItemCatalog::getDefinition(ItemId id) const {
    auto it = catalog.find(id);
    if (it != catalog.end()) {
        return &it->second;
    }
    return nullptr;
}

bool ItemCatalog::exists(ItemId id) const { return catalog.find(id) != catalog.end(); }
