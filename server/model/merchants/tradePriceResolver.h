#ifndef TRADE_PRICE_RESOLVER_H
#define TRADE_PRICE_RESOLVER_H

#include <cstdint>
#include <optional>

#include "common/config/game_config.h"
#include "common/constants/model/QualityLevel.h"
#include "common/items/ItemId.h"

class TradePriceResolver {
private:
    const GameConfig& config;

public:
    explicit TradePriceResolver(const GameConfig& config): config(config) {}

    std::optional<uint32_t> getBuyPrice(ItemId itemId) const;
    std::optional<uint32_t> getSellPrice(ItemId itemId,
                                         QualityLevel quality = QualityLevel::BASE) const;
};

#endif  // TRADE_PRICE_RESOLVER_H
