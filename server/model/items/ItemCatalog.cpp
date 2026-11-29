#include "ItemCatalog.h"

#include "common/map/FurnitureCatalog.h"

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
    catalog[ItemId::CHAIR] = {ItemId::CHAIR, "Silla", ItemType::DECORATION, "chair", true};
    catalog[ItemId::CRATE] = {ItemId::CRATE, "Cajón", ItemType::DECORATION, "crate", true};
    catalog[ItemId::BARREL] = {ItemId::BARREL, "Barril", ItemType::DECORATION, "barrel", true};
    catalog[ItemId::WELL] = {ItemId::WELL, "Pozo", ItemType::DECORATION, "well", true};
    catalog[ItemId::PAINTING] = {ItemId::PAINTING, "Cuadro", ItemType::DECORATION, "painting",
                                 true};
    catalog[ItemId::STATUE] = {ItemId::STATUE, "Estatua", ItemType::DECORATION, "statue", true};
    catalog[ItemId::BOX] = {ItemId::BOX, "Caja", ItemType::DECORATION, "box", true};
    catalog[ItemId::SWORD_BARREL] = {ItemId::SWORD_BARREL, "Barril con espadas",
                                     ItemType::DECORATION, "sword_barrel", true};
    catalog[ItemId::WATER_BARREL] = {ItemId::WATER_BARREL, "Barril con agua", ItemType::DECORATION,
                                     "water_barrel", true};
    catalog[ItemId::FLOWERS] = {ItemId::FLOWERS, "Flores", ItemType::DECORATION, "flowers", true};
    catalog[ItemId::TALL_FLOWERS] = {ItemId::TALL_FLOWERS, "Flores altas", ItemType::DECORATION,
                                     "tall_flowers", true};
    catalog[ItemId::LARGE_PAINTING] = {ItemId::LARGE_PAINTING, "Cuadro grande",
                                       ItemType::DECORATION, "large_painting", true};
    catalog[ItemId::BEAM] = {ItemId::BEAM, "Viga", ItemType::DECORATION, "beam", true};
    catalog[ItemId::FENCE] = {ItemId::FENCE, "Valla", ItemType::DECORATION, "fence", true};

    // Muebles de Robin (los define common/map/FurnitureCatalog).
    for (const FurnitureDef& furniture: furnitureCatalog()) {
        const ItemId id = static_cast<ItemId>(furniture.itemId);
        catalog[id] = {id, furniture.name, ItemType::DECORATION, furniture.key, true};
    }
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
