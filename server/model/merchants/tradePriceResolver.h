#ifndef TRADE_PRICE_RESOLVER_H
#define TRADE_PRICE_RESOLVER_H

#include <cstdint>
#include <optional>

#include "common/config/game_config.h"
#include "common/constants/model/ItemId.h"
#include "common/constants/model/QualityLevel.h"

class TradePriceResolver {
private:
    static constexpr float DEFAULT_PRICE_MULTIPLIER = 1.0f;
    static constexpr float MIN_PRICE_MULTIPLIER = 0.0f;

    const GameConfig& config;
    float buyMultiplier{DEFAULT_PRICE_MULTIPLIER};
    float sellMultiplier{DEFAULT_PRICE_MULTIPLIER};

public:
    explicit TradePriceResolver(const GameConfig& config): config(config) {}

    void setModifiers(float buy, float sell);

    std::optional<uint32_t> getBuyPrice(ItemId itemId) const;
    std::optional<uint32_t> getSellPrice(ItemId itemId,
                                         QualityLevel quality = QualityLevel::BASE) const;
};

#endif  // TRADE_PRICE_RESOLVER_H
