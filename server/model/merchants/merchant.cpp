#include "server/model/merchants/merchant.h"

#include <algorithm>
#include <string>
#include <utility>
#include <vector>

Merchant::Merchant(std::string name, std::vector<TradeOffer> offers):
        name(std::move(name)), offers(std::move(offers)) {}

std::optional<TradeOffer> Merchant::findOffer(const std::string& productKey) const {
    const auto offer = std::find_if(
            offers.cbegin(), offers.cend(),
            [&productKey](const auto& value) { return value.productKey == productKey; });
    return offer == offers.cend() ? std::nullopt : std::optional<TradeOffer>{*offer};
}
