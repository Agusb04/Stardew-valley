#include "server/model/items/itemFactory.h"

#include <algorithm>

#include "common/items/ItemCatalog.h"
#include "server/model/farming/farm.h"      // AnimalProduct
#include "server/model/farming/farmTile.h"  // HarvestResult
#include "server/model/mining/rockTypes.h"  // MiningResult

namespace {

// IDs estables del ItemCatalog.
constexpr uint16_t ITEM_COAL = 101;
constexpr uint16_t ITEM_LAPIS = 102;
constexpr uint16_t ITEM_SILVER = 103;
constexpr uint16_t ITEM_GOLD = 104;

constexpr uint16_t ITEM_STRAWBERRY = 201;
constexpr uint16_t ITEM_GREEN_ONION = 202;
constexpr uint16_t ITEM_POTATO = 203;
constexpr uint16_t ITEM_PUMPKIN = 204;

constexpr uint16_t ITEM_STRAWBERRY_SEED = 301;
constexpr uint16_t ITEM_GREEN_ONION_SEED = 302;
constexpr uint16_t ITEM_POTATO_SEED = 303;
constexpr uint16_t ITEM_PUMPKIN_SEED = 304;

constexpr uint16_t ITEM_MILK = 401;
constexpr uint16_t ITEM_EGG = 402;

// Devuelve 0 si el enum no tiene un ítem asociado en el catálogo.
uint16_t mineralItemId(MineralType mineral) {
    switch (mineral) {
        case MineralType::COAL:
            return ITEM_COAL;
        case MineralType::LAPIS:
            return ITEM_LAPIS;
        case MineralType::SILVER:
            return ITEM_SILVER;
        case MineralType::GOLD:
            return ITEM_GOLD;
        default:
            return 0;
    }
}

uint16_t cropItemId(CropSpecies species) {
    switch (species) {
        case CropSpecies::STRAWBERRY:
            return ITEM_STRAWBERRY;
        case CropSpecies::GREEN_ONION:
            return ITEM_GREEN_ONION;
        case CropSpecies::POTATO:
            return ITEM_POTATO;
        case CropSpecies::PUMPKIN:
            return ITEM_PUMPKIN;
        default:
            return 0;
    }
}

uint16_t seedItemId(CropSpecies species) {
    switch (species) {
        case CropSpecies::STRAWBERRY:
            return ITEM_STRAWBERRY_SEED;
        case CropSpecies::GREEN_ONION:
            return ITEM_GREEN_ONION_SEED;
        case CropSpecies::POTATO:
            return ITEM_POTATO_SEED;
        case CropSpecies::PUMPKIN:
            return ITEM_PUMPKIN_SEED;
        default:
            return 0;
    }
}

uint16_t animalProductItemId(AnimalType producer) {
    switch (producer) {
        case AnimalType::COW:
            return ITEM_MILK;
        case AnimalType::CHICKEN:
            return ITEM_EGG;
        default:
            return 0;
    }
}

std::optional<ItemStack> stackFromCatalog(uint16_t itemId, QualityLevel quality, uint8_t quantity) {
    if (itemId == 0 || quantity == 0)
        return std::nullopt;

    const auto item = ItemFactory::createFromCatalog(itemId, quality);
    if (!item.has_value())
        return std::nullopt;

    return ItemStack{*item, quantity};
}

}  // namespace

std::optional<ItemStack> ItemFactory::createFromMining(const MiningResult& result,
                                                       uint8_t quantity) {
    // Solo hay ítem si el golpe completó la roca y el mineral no se rompió.
    if (!result.success || result.destroyed)
        return std::nullopt;

    return stackFromCatalog(mineralItemId(result.mineral), QualityLevel::BASE, quantity);
}

std::optional<ItemStack> ItemFactory::createFromHarvest(const HarvestResult& result,
                                                        uint8_t quantity) {
    // La calidad se calculó al cosechar y viaja al ítem para que el precio
    // final pueda aplicar el multiplicador correspondiente.
    return stackFromCatalog(cropItemId(result.species), result.quality, quantity);
}

std::optional<ItemStack> ItemFactory::createFromAnimal(const AnimalProduct& product) {
    if (product.quantity == 0)
        return std::nullopt;

    // ItemStack guarda la cantidad en uint8_t; los productos reales del juego
    // son de pocas unidades, así que se satura en el máximo representable.
    const auto quantity = static_cast<uint8_t>(std::min<uint32_t>(product.quantity, 255u));
    return stackFromCatalog(animalProductItemId(product.producer), QualityLevel::BASE, quantity);
}

std::optional<ItemStack> ItemFactory::createSeed(CropSpecies species, uint8_t quantity) {
    return stackFromCatalog(seedItemId(species), QualityLevel::BASE, quantity);
}

std::optional<Item> ItemFactory::createFromCatalog(uint16_t itemId, QualityLevel quality) {
    const ItemDefinition* definition = ItemCatalog::getInstance().getDefinition(itemId);
    if (definition == nullptr)
        return std::nullopt;

    return Item{definition->id, definition->name, definition->type, false, quality};
}
