#include "server/model/merchants/tradePriceResolver.h"

#include <optional>

#include "common/constants/model/ItemType.h"
#include "common/constants/model/cropTypes.h"
#include "common/items/ItemCatalog.h"
#include "common/items/ItemDefinition.h"

namespace {

const PriceConfig* findPriceConfig(const GameConfig& config, ItemId itemId) {
    const ItemDefinition* definition = ItemCatalog::getInstance().getDefinition(itemId);
    if (definition == nullptr || !definition->isTradable || definition->priceConfigKey.empty()) {
        return nullptr;
    }

    const auto price = config.prices.find(definition->priceConfigKey);
    return price == config.prices.end() ? nullptr : &price->second;
}

bool isCrop(ItemId itemId) {
    const ItemDefinition* definition = ItemCatalog::getInstance().getDefinition(itemId);
    return definition != nullptr && definition->type == ItemType::CROP;
}

}  // namespace

std::optional<uint32_t> TradePriceResolver::getBuyPrice(ItemId itemId) const {
    const PriceConfig* price = findPriceConfig(config, itemId);
    if (price == nullptr || !price->buy_price.has_value()) {
        return std::nullopt;
    }
    return price->buy_price;
}

std::optional<uint32_t> TradePriceResolver::getSellPrice(ItemId itemId,
                                                         QualityLevel quality) const {
    const PriceConfig* price = findPriceConfig(config, itemId);
    if (price == nullptr || !price->sell_price.has_value()) {
        return std::nullopt;
    }

    const uint32_t basePrice = *price->sell_price;
    if (!isCrop(itemId)) {
        return basePrice;
    }

    return static_cast<uint32_t>(static_cast<float>(basePrice) * getQualityMultiplier(quality));
}
