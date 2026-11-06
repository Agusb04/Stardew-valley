#ifndef ITEM_FACTORY_H
#define ITEM_FACTORY_H

#include <cstdint>
#include <optional>

#include "common/constants/model/CropSpecies.h"
#include "common/constants/model/QualityLevel.h"
#include "server/model/entities/item.h"

struct AnimalProduct;
struct HarvestResult;
struct MiningResult;

// Traduce resultados de acciones de dominio (minería, cosecha, animales) a
// ítems del ItemCatalog.
class ItemFactory {
public:
    // MiningResult
    static std::optional<ItemStack> createFromMining(const MiningResult& result,
                                                     uint8_t quantity = 1);

    // HarvestResult
    static std::optional<ItemStack> createFromHarvest(const HarvestResult& result,
                                                      uint8_t quantity = 1);

    // AnimalProduct
    static std::optional<ItemStack> createFromAnimal(const AnimalProduct& product);

    // Semilla correspondiente a un cultivo (se consume al plantar).
    static std::optional<ItemStack> createSeed(CropSpecies species, uint8_t quantity = 1);

    // Ítem genérico del catálogo, con la calidad indicada.
    static std::optional<Item> createFromCatalog(uint16_t itemId,
                                                 QualityLevel quality = QualityLevel::BASE);
};

#endif  // ITEM_FACTORY_H
