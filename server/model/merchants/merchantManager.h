#ifndef MERCHANT_MANAGER_H
#define MERCHANT_MANAGER_H

#include <cstdint>
#include <optional>
#include <string>

#include "common/config/game_config.h"
#include "common/constants/model/QualityLevel.h"
#include "server/model/entities/player.h"
#include "server/model/merchants/merchant.h"
#include "server/model/merchants/tradePriceResolver.h"
#include "server/model/merchants/tradeResult.h"

class MerchantManager {
private:
    TradePriceResolver priceResolver;

    TradeResult sellSingleQuality(Player& player, ItemId itemId, uint32_t quantity,
                                  QualityLevel quality) const;
    TradeResult sellAnyQuality(Player& player, ItemId itemId, uint32_t quantity) const;

public:
    explicit MerchantManager(const GameConfig& config): priceResolver(config) {}

    void setMarketModifiers(float buyModifier, float sellModifier) {
        priceResolver.setModifiers(buyModifier, sellModifier);
    }

    TradeResult buy(Player& player, const Merchant& merchant, const std::string& productKey,
                    uint32_t quantity) const;
    // Sin calidad explícita vende las unidades reales del inventario, de menor a mayor calidad.
    TradeResult sell(Player& player, const Merchant& merchant, const std::string& productKey,
                     uint32_t quantity, std::optional<QualityLevel> quality = std::nullopt) const;
};

#endif  // MERCHANT_MANAGER_H
