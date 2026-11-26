#include "server/model/items/itemFactory.h"

#include <algorithm>
#include <optional>

#include "common/constants/model/ItemId.h"
#include "server/model/farming/farm.h"      // AnimalProduct
#include "server/model/farming/farmTile.h"  // HarvestResult
#include "server/model/items/ItemCatalog.h"
#include "server/model/mining/rockTypes.h"  // MiningResult

namespace {

std::optional<ItemId> mineralItemId(MineralType mineral) {
    switch (mineral) {
        case MineralType::COAL:
            return ItemId::COAL;
        case MineralType::LAPIS:
            return ItemId::LAPIS;
        case MineralType::SILVER:
            return ItemId::SILVER;
        case MineralType::GOLD:
            return ItemId::GOLD;
        default:
            return std::nullopt;
    }
}

std::optional<ItemId> cropItemId(CropSpecies species) {
    switch (species) {
        case CropSpecies::STRAWBERRY:
            return ItemId::STRAWBERRY;
        case CropSpecies::GREEN_ONION:
            return ItemId::GREEN_ONION;
        case CropSpecies::POTATO:
            return ItemId::POTATO;
        case CropSpecies::PUMPKIN:
            return ItemId::PUMPKIN;
        default:
            return std::nullopt;
    }
}

std::optional<ItemId> seedItemId(CropSpecies species) {
    switch (species) {
        case CropSpecies::STRAWBERRY:
            return ItemId::STRAWBERRY_SEED;
        case CropSpecies::GREEN_ONION:
            return ItemId::GREEN_ONION_SEED;
        case CropSpecies::POTATO:
            return ItemId::POTATO_SEED;
        case CropSpecies::PUMPKIN:
            return ItemId::PUMPKIN_SEED;
        default:
            return std::nullopt;
    }
}

std::optional<ItemId> animalProductItemId(AnimalType producer) {
    switch (producer) {
        case AnimalType::COW:
            return ItemId::MILK;
        case AnimalType::CHICKEN:
            return ItemId::EGG;
        default:
            return std::nullopt;
    }
}

std::optional<ItemStack> stackFromCatalog(std::optional<ItemId> itemId, QualityLevel quality,
                                          uint8_t quantity) {
    if (!itemId.has_value() || quantity == 0)
        return std::nullopt;

    const auto item = ItemFactory::createFromCatalog(static_cast<uint16_t>(*itemId), quality);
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
    // La API pública sigue en uint16_t porque Item::id es uint16_t; el catálogo
    // ahora trabaja con ItemId.
    const ItemDefinition* definition =
            ItemCatalog::getInstance().getDefinition(static_cast<ItemId>(itemId));
    if (definition == nullptr)
        return std::nullopt;

    return Item{static_cast<uint16_t>(definition->id), definition->name, definition->type, false,
                quality};
}
