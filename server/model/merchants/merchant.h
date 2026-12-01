#ifndef MERCHANT_H
#define MERCHANT_H

#include <optional>
#include <string>
#include <vector>

#include "server/model/merchants/tradeOffer.h"

class Merchant {
private:
    std::string name;
    std::vector<TradeOffer> offers;

public:
    Merchant(std::string name, std::vector<TradeOffer> offers);

    const std::string& getName() const { return name; }
    const std::vector<TradeOffer>& getOffers() const { return offers; }
    std::optional<TradeOffer> findOffer(const std::string& productKey) const;
};

#endif  // MERCHANT_H
