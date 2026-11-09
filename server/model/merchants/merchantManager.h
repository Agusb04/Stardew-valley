#ifndef MERCHANT_MANAGER_H
#define MERCHANT_MANAGER_H

#include <cstdint>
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

public:
    explicit MerchantManager(const GameConfig& config): priceResolver(config) {}

    TradeResult buy(Player& player, const Merchant& merchant, const std::string& productKey,
                    uint32_t quantity) const;
    TradeResult sell(Player& player, const Merchant& merchant, const std::string& productKey,
                     uint32_t quantity, QualityLevel quality = QualityLevel::BASE) const;
};

#endif  // MERCHANT_MANAGER_H
