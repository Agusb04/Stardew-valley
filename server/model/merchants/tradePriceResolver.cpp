#include "server/model/merchants/tradePriceResolver.h"

#include <algorithm>
#include <optional>

#include "common/constants/model/ItemType.h"
#include "server/constants/model/cropTypes.h"
#include "server/model/items/ItemCatalog.h"
#include "server/model/items/ItemDefinition.h"

namespace {

constexpr float NON_CROP_QUALITY_MULTIPLIER = 1.0f;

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

void TradePriceResolver::setModifiers(float buy, float sell) {
    buyMultiplier = std::max(MIN_PRICE_MULTIPLIER, buy);
    sellMultiplier = std::max(MIN_PRICE_MULTIPLIER, sell);
}

std::optional<uint32_t> TradePriceResolver::getBuyPrice(ItemId itemId) const {
    const PriceConfig* price = findPriceConfig(config, itemId);
    if (price == nullptr || !price->buy_price.has_value()) {
        return std::nullopt;
    }
    return static_cast<uint32_t>(static_cast<float>(*price->buy_price) * buyMultiplier);
}

std::optional<uint32_t> TradePriceResolver::getSellPrice(ItemId itemId,
                                                         QualityLevel quality) const {
    const PriceConfig* price = findPriceConfig(config, itemId);
    if (price == nullptr || !price->sell_price.has_value()) {
        return std::nullopt;
    }

    const float basePrice = static_cast<float>(*price->sell_price);
    const float qualityMultiplier =
            isCrop(itemId) ? getQualityMultiplier(quality) : NON_CROP_QUALITY_MULTIPLIER;
    return static_cast<uint32_t>(basePrice * qualityMultiplier * sellMultiplier);
}
