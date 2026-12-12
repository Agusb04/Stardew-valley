#ifndef TRADE_OFFER_H
#define TRADE_OFFER_H

#include <string>

#include "common/constants/model/ItemId.h"

struct TradeOffer {
    std::string productKey;
    ItemId itemId{};
    bool availableForPurchase{false};
    bool acceptedForSale{false};
};

#endif  // TRADE_OFFER_H
