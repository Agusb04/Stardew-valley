#ifndef TRADE_MESSAGES_H
#define TRADE_MESSAGES_H

#include <string>

#include "server/model/merchants/merchant.h"
#include "server/model/merchants/merchantCommandParser.h"
#include "server/model/merchants/tradePriceResolver.h"
#include "server/model/merchants/tradeResult.h"

std::string tradeResultMessage(const TradeResult& result, MerchantCommandType type);
std::string invalidCommandMessage();
std::string catalogMessage(const Merchant& merchant, const TradePriceResolver& priceResolver,
                           const std::string& product = {});

#endif  // TRADE_MESSAGES_H
